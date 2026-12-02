// run.cpp - run harness: one simulated terminal session (ticks + terminal + EA), restarts,
// reports (account_report.json, equity_daily.csv, trades/deals/orders csv).
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>

#include "mt5sim_run.h"

namespace mt5sim {

using namespace api;

double WallSeconds() {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec + ts.tv_nsec * 1e-9;
}

bool MakeDirs(const std::string& dir) {
  if (dir.empty()) return false;
  std::string cur;
  for (size_t i = 0; i < dir.size(); i++) {
    cur.push_back(dir[i]);
    if (dir[i] == '/' && cur.size() > 1) mkdir(cur.c_str(), 0755);
  }
  mkdir(dir.c_str(), 0755);
  struct stat st;
  return stat(dir.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

bool RemoveTree(const std::string& path) {
  struct stat st;
  if (lstat(path.c_str(), &st) != 0) return errno == ENOENT;
  if (S_ISDIR(st.st_mode)) {
    DIR* d = opendir(path.c_str());
    if (!d) return false;
    struct dirent* e;
    bool ok = true;
    while ((e = readdir(d)) != nullptr) {
      std::string n = e->d_name;
      if (n == "." || n == "..") continue;
      ok = RemoveTree(path + "/" + n) && ok;
    }
    closedir(d);
    return rmdir(path.c_str()) == 0 && ok;
  }
  return unlink(path.c_str()) == 0;
}

std::string JsonEscape(const std::string& s) {
  std::string o;
  o.reserve(s.size() + 8);
  for (unsigned char c : s) {
    switch (c) {
      case '"': o += "\\\""; break;
      case '\\': o += "\\\\"; break;
      case '\n': o += "\\n"; break;
      case '\r': o += "\\r"; break;
      case '\t': o += "\\t"; break;
      default:
        if (c < 0x20) {
          char b[8];
          snprintf(b, sizeof b, "\\u%04x", c);
          o += b;
        } else {
          o.push_back((char)c);
        }
    }
  }
  return o;
}

static int64_t floorDiv(int64_t a, int64_t b) {
  int64_t q = a / b;
  if ((a % b != 0) && ((a < 0) != (b < 0))) q--;
  return q;
}

// a directory may be wiped by --clean-root only if it is (or looks like) a simulated installation
static bool looksLikeSimRoot(const std::string& root) {
  struct stat st;
  if (stat(root.c_str(), &st) != 0) return true;  // does not exist
  if (stat((root + "/.mt5sim_root").c_str(), &st) == 0) return true;
  DIR* d = opendir(root.c_str());
  if (!d) return false;
  struct dirent* e;
  bool ok = true;
  while ((e = readdir(d)) != nullptr) {
    std::string n = e->d_name;
    if (n == "." || n == ".." || n == "terminal" || n == "agent" || n == "common") continue;
    ok = false;
  }
  closedir(d);
  return ok;
}

// ------------------------------------------------------------------------------------
double Session::elapsed() const { return WallSeconds() - wallStart; }

bool Session::open(const RunOptions& o, std::string& err) {
  opt = o;
  opt.cfg.tester = !opt.live;
  wallStart = WallSeconds();
  const int wd = opt.warmupDays >= 0 ? opt.warmupDays : (opt.live ? 200 : 30);
  if (opt.toSec <= opt.fromSec && opt.toSec != 0) {
    err = "empty date range (--to must be after --from)";
    return false;
  }
  // a synthetic source needs an explicit range; file sources default to the file's range
  bool synth = opt.ticksSpec.compare(0, 6, "synth:") == 0 || opt.ticksSpec == "synth";
  if (synth && (opt.fromSec == 0 || opt.toSec == 0)) {
    err = "synthetic ticks need --from and --to";
    return false;
  }
  int64_t histFrom = opt.fromSec - (int64_t)wd * 86400;
  if (!ResolveTickSource(opt.ticksSpec, opt.cacheDir, histFrom, opt.toSec, opt.cfg.sym.digits, tickPath, err,
                         opt.verbose))
    return false;
  if (!store.open(tickPath, err)) return false;
  if (store.size() == 0) {
    err = "tick source is empty: " + tickPath;
    return false;
  }
  if (opt.fromSec == 0) {
    int64_t first = floorDiv(store.at(0).msc, 1000);
    opt.fromSec = first + (int64_t)wd * 86400;
    histFrom = first;
  }
  if (opt.toSec == 0) opt.toSec = floorDiv(store.at(store.size() - 1).msc, 1000) + 1;
  if (opt.toSec <= opt.fromSec) {
    err = "the tick source does not cover the warm-up period plus the requested range";
    return false;
  }
  if (store.digits() != opt.cfg.sym.digits && opt.verbose)
    fprintf(stderr, "mt5sim: note: tick file has %d digits, symbol has %d (prices are re-normalised)\n",
            store.digits(), opt.cfg.sym.digits);
  // simulated installation
  if (opt.cleanRoot) {
    if (!looksLikeSimRoot(opt.cfg.root)) {
      err = "refusing to clean " + opt.cfg.root + ": not a mt5sim installation (no .mt5sim_root marker)";
      return false;
    }
    RemoveTree(opt.cfg.root);
  }
  if (!MakeDirs(opt.cfg.root)) {
    err = "cannot create root directory " + opt.cfg.root;
    return false;
  }
  {
    FILE* m = fopen((opt.cfg.root + "/.mt5sim_root").c_str(), "ab");
    if (m) fclose(m);
  }
  if (!MakeDirs(opt.cfg.out)) {
    err = "cannot create output directory " + opt.cfg.out;
    return false;
  }
  term.reset(new Terminal(opt.cfg, store));
  g_T = term.get();
  Terminal& t = *term;
  t.idx = store.lowerBound(histFrom * 1000);
  t.endIdx = store.lowerBound(opt.toSec * 1000);
  size_t firstRun = store.lowerBound(opt.fromSec * 1000);
  if (firstRun >= t.endIdx) {
    err = "no ticks between " + FormatServerTime(opt.fromSec) + " and " + FormatServerTime(opt.toSec) + " in " +
          tickPath;
    return false;
  }
  if (firstRun == t.idx && wd > 0 && opt.verbose)
    fprintf(stderr, "mt5sim: warning: no history before %s in the tick source (indicators start cold)\n",
            FormatServerTime(opt.fromSec).c_str());
  t.warmupUntil(opt.fromSec * 1000);
  t.firstMscOfRun = opt.fromSec * 1000;
  setupWall = WallSeconds() - wallStart;
  wallStart = WallSeconds();  // throughput is measured from the EA start
  // the clock starts at the beginning of the run (tester: TimeCurrent() in OnInit; live: the
  // terminal is started at --from, TimeCurrent() still reports the time of the last quote)
  t.nowMsc = std::max(t.nowMsc, opt.fromSec * 1000);
  t.sysLog(std::string(opt.live ? "live" : "tester") + " session " + FormatServerTime(opt.fromSec) + " .. " +
           FormatServerTime(opt.toSec) + ", ticks " + tickPath + ", account " + opt.cfg.acc.currency + " " +
           (opt.cfg.acc.hedging ? "hedging" : "netting"));
  return true;
}

bool Session::startEA(std::string& err) {
  Terminal& t = *term;
  g_T = &t;
  bool ok = t.startEA();
  // every override must name an input of the EA (typos must not silently run defaults)
  std::string unknown;
  for (const auto& kv : g_inputs.overrides) {
    if (g_inputs.seenThisConstruction.count(kv.first) || g_inputs.softKeys.count(kv.first)) continue;
    if (!unknown.empty()) unknown += ", ";
    unknown += kv.first;
  }
  if (!unknown.empty() && !g_inputs.seenThisConstruction.empty()) {
    err = "unknown input(s): " + unknown + " (use the 'inputs' command to list the EA's inputs)";
    t.stopEA(REASON_REMOVE, false);
    return false;
  }
  if (!ok) {
    if (t.eaCrashed)
      err = "EA crashed during initialisation: " + t.crashMsg;
    else
      err = "OnInit failed (" + std::to_string(t.initResult) + ")";
    return false;
  }
  return true;
}

bool Session::runUntil(int64_t untilMsc, const std::function<bool(Terminal&)>& stop) {
  Terminal& t = *term;
  g_T = &t;
  const int64_t lim = std::min(untilMsc, endMsc());
  double nextReport = opt.progress ? WallSeconds() + 2.0 : 0;
  uint64_t n = 0;
  while (t.idx < t.endIdx && store.at(t.idx).msc < lim) {
    t.step();
    if (t.eaCrashed) return false;
    if (stop && stop(t)) return true;
    if (opt.progress && ((++n) & 0xFFFF) == 0) {
      double w = WallSeconds();
      if (w >= nextReport) {
        nextReport = w + 2.0;
        fprintf(stderr, "mt5sim: %s  ticks %llu  %.2fM ticks/s  balance %.2f  equity %.2f  positions %zu\n",
                FormatServerTime(t.nowMsc / 1000).c_str(), (unsigned long long)t.ticksProcessed,
                t.ticksProcessed / std::max(1e-9, elapsed()) / 1e6, t.balance, t.equity, t.positions.size());
      }
    }
  }
  if (t.eaCrashed) return false;
  // let the clock run to the requested time (live timers keep firing between ticks)
  if (t.idx >= t.endIdx || store.at(t.idx).msc >= lim) {
    if (t.eaAlive && t.timerPeriodMs > 0 && lim > t.nowMsc) {
      t.fireTimersUntil(lim - 1);
      if (t.eaCrashed) return false;
      if (stop && stop(t)) return true;
    }
    if (opt.live && lim > t.nowMsc && untilMsc != INT64_MAX) t.nowMsc = std::max(t.nowMsc, lim - 1);
  }
  return t.idx < t.endIdx;
}

bool Session::restart(int64_t downtimeMs, bool kill, const std::function<void()>& whileDown) {
  Terminal& t = *term;
  g_T = &t;
  t.sysLog(std::string(kill ? "terminal killed" : "terminal closed") + " (restart, downtime " +
           std::to_string(downtimeMs / 1000) + " s)");
  t.stopEA(REASON_CLOSE, !kill);
  MqlTick staleTick = t.cur;  // last quote the terminal saw before it went down
  if (whileDown) whileDown();
  // the broker keeps running: SL/TP are executed without the EA
  int64_t until = t.nowMsc + std::max<int64_t>(0, downtimeMs);
  while (t.idx < t.endIdx && store.at(t.idx).msc < until) t.step();
  if (until > t.nowMsc) t.nowMsc = until;
  t.restarts++;
  std::string err;
  // real MT5 loads experts before the terminal has reconnected: OnInit (and possibly the first timer
  // event) still see the cached quote from before the downtime; the next real tick replaces it
  if (opt.staleRestart) t.cur = staleTick;
  bool ok = startEA(err);
  if (opt.staleRestart && ok && t.eaAlive && t.timerPeriodMs > 0) {
    t.nextTimerMsc = t.nowMsc;
    t.fireTimersUntil(t.nowMsc);
  }
  if (!ok && opt.verbose) fprintf(stderr, "mt5sim: restart: %s\n", err.c_str());
  return ok;
}

bool Session::runToEnd() {
  Terminal& t = *term;
  std::vector<int64_t> sched;
  if (opt.live) {
    for (int64_t r : opt.restartAt)
      if (r * 1000 > t.nowMsc && r < opt.toSec) sched.push_back(r * 1000);
    if (opt.restartEveryDays > 0)
      for (int64_t r = opt.fromSec + (int64_t)opt.restartEveryDays * 86400; r < opt.toSec;
           r += (int64_t)opt.restartEveryDays * 86400)
        sched.push_back(r * 1000);
    std::sort(sched.begin(), sched.end());
  }
  for (int64_t r : sched) {
    runUntil(r);
    if (t.eaCrashed) return false;
    if (t.idx >= t.endIdx) break;
    if (!restart((int64_t)opt.downtimeMin * 60000, opt.killOnRestart)) return false;
  }
  runUntil(endMsc());
  return !t.eaCrashed;
}

void Session::finish() {
  Terminal& t = *term;
  g_T = &t;
  if (t.ea && t.eaAlive) {
    if (opt.live) {
      t.stopEA(REASON_CLOSE, true);
    } else {
      // MT5 tester: open positions are closed at the end of the test, then OnTester, OnDeinit
      t.closeAllAtEnd("end of test");
      t.runOnTester();
      t.stopEA(REASON_REMOVE, true);
    }
  } else if (!opt.live) {
    t.closeAllAtEnd("end of test");
  }
  t.updateEquity();
  t.trackDrawdown();
  t.finalizeDays();
  if (t.log) fflush(t.log);
}

// ------------------------------------------------------------------------------------
// reports
static std::string num(double v, int prec = 2) {
  if (!std::isfinite(v)) return "null";
  char b[64];
  snprintf(b, sizeof b, "%.*f", prec, v);
  return b;
}
static std::string tstr(int64_t msc) {
  int64_t s = floorDiv(msc, 1000);
  char b[48];
  snprintf(b, sizeof b, "%s.%03d", FormatServerTime(s, true).c_str(), (int)(msc - s * 1000));
  return b;
}
static const char* reasonName(int r) {
  switch (r) {
    case DEAL_REASON_CLIENT: return "client";
    case DEAL_REASON_MOBILE: return "mobile";
    case DEAL_REASON_WEB: return "web";
    case DEAL_REASON_EXPERT: return "expert";
    case DEAL_REASON_SL: return "sl";
    case DEAL_REASON_TP: return "tp";
    case DEAL_REASON_SO: return "so";
    default: return "other";
  }
}
static std::string csvField(const std::string& s) {
  if (s.find_first_of(",\"\n") == std::string::npos) return s;
  std::string o = "\"";
  for (char c : s) {
    if (c == '"') o += "\"\"";
    else o.push_back(c);
  }
  return o + "\"";
}

bool Session::writeReports(const std::string& dir, std::string& err) {
  Terminal& t = *term;
  if (!MakeDirs(dir)) {
    err = "cannot create " + dir;
    return false;
  }
  const double dep = t.cfg.acc.deposit;
  // ---- closed trades (positions / partial closes)
  double gp = 0, gl = 0, comm = 0;
  long wins = 0, losses = 0;
  std::map<long, std::pair<long, double> > byMagic;
  for (const TradeRecord& r : t.trades) {
    double net = r.profit + r.commission + r.swap + r.fee;
    if (net > 0) {
      gp += net;
      wins++;
    } else if (net < 0) {
      gl += net;
      losses++;
    }
    auto& bm = byMagic[r.magic];
    bm.first++;
    bm.second += net;
  }
  for (const Deal& d : t.deals)
    if (d.type != DEAL_TYPE_BALANCE) comm += d.commission;
  double floating = 0;
  for (const Position& p : t.positions) floating += p.profit + p.swap;
  std::ostringstream js;
  js << "{\n";
  js << "  \"mode\": \"" << (opt.live ? "live" : "backtest") << "\",\n";
  js << "  \"ea\": \"" << JsonEscape(mt5sim_ea_meta().sourceFile) << "\",\n";
  js << "  \"symbol\": \"" << JsonEscape(t.cfg.sym.name) << "\",\n";
  js << "  \"from\": \"" << FormatServerTime(opt.fromSec) << "\",\n";
  js << "  \"to\": \"" << FormatServerTime(opt.toSec) << "\",\n";
  js << "  \"last_time\": \"" << tstr(t.nowMsc) << "\",\n";
  js << "  \"ticks_source\": \"" << JsonEscape(opt.ticksSpec) << "\",\n";
  js << "  \"tick_file\": \"" << JsonEscape(tickPath) << "\",\n";
  js << "  \"ticks_processed\": " << t.ticksProcessed << ",\n";
  js << "  \"ticks_with_ea\": " << t.ticksWithEa << ",\n";
  js << "  \"account_currency\": \"" << JsonEscape(t.cfg.acc.currency) << "\",\n";
  js << "  \"account_rate_usd\": " << num(t.cfg.acc.usdPerAccountCcy, 6) << ",\n";
  js << "  \"margin_mode\": \"" << (t.cfg.acc.hedging ? "hedging" : "netting") << "\",\n";
  js << "  \"leverage\": " << t.cfg.acc.leverage << ",\n";
  js << "  \"deposit\": " << num(dep) << ",\n";
  js << "  \"balance\": " << num(t.balance) << ",\n";
  js << "  \"equity\": " << num(t.equity) << ",\n";
  js << "  \"net_profit\": " << num(t.balance - dep) << ",\n";
  js << "  \"floating_profit\": " << num(floating) << ",\n";
  js << "  \"trades\": " << t.trades.size() << ",\n";
  js << "  \"wins\": " << wins << ",\n";
  js << "  \"losses\": " << losses << ",\n";
  js << "  \"gross_profit\": " << num(gp) << ",\n";
  js << "  \"gross_loss\": " << num(gl) << ",\n";
  js << "  \"profit_factor\": " << (gl < 0 ? num(gp / -gl, 4) : (gp > 0 ? "null" : "0")) << ",\n";
  js << "  \"max_equity_dd_money\": " << num(t.maxDDMoney) << ",\n";
  js << "  \"max_equity_dd_pct\": " << num(t.maxDDPct, 4) << ",\n";
  js << "  \"equity_dd_pct_at_max_money\": " << num(t.ddPctAtMaxMoney, 4) << ",\n";
  js << "  \"equity_dd_money_at_max_pct\": " << num(t.ddMoneyAtMaxPct) << ",\n";
  js << "  \"max_balance_dd_money\": " << num(t.maxBalDDMoney) << ",\n";
  js << "  \"max_balance_dd_pct\": " << num(t.maxBalDDPct, 4) << ",\n";
  js << "  \"min_equity\": " << num(t.minEquity) << ",\n";
  js << "  \"commission_sum\": " << num(comm) << ",\n";
  js << "  \"swap_sum\": " << num(t.swapSum) << ",\n";
  js << "  \"open_positions\": " << t.positions.size() << ",\n";
  js << "  \"deals\": " << (t.deals.size() - 1) << ",\n";
  js << "  \"restarts\": " << t.restarts << ",\n";
  js << "  \"ea_crashed\": " << (t.eaCrashed ? "true" : "false") << ",\n";
  js << "  \"crash_message\": \"" << JsonEscape(t.crashMsg) << "\",\n";
  js << "  \"on_tester_called\": " << (t.onTesterCalled ? "true" : "false") << ",\n";
  js << "  \"on_tester\": " << num(t.onTesterValue, 6) << ",\n";
  js << "  \"prints\": " << t.printCount << ",\n";
  js << "  \"by_magic\": {";
  bool first = true;
  for (const auto& kv : byMagic) {
    js << (first ? "\n" : ",\n") << "    \"" << kv.first << "\": {\"trades\": " << kv.second.first
       << ", \"net\": " << num(kv.second.second) << "}";
    first = false;
  }
  js << (first ? "},\n" : "\n  },\n");
  double el = elapsed();
  js << "  \"setup_sec\": " << num(setupWall, 3) << ",\n";
  js << "  \"runtime_sec\": " << num(el, 3) << ",\n";
  js << "  \"ticks_per_sec\": " << num(t.ticksProcessed / std::max(1e-9, el), 0) << "\n";
  js << "}\n";
  auto writeFile = [&](const std::string& name, const std::string& content) {
    std::string p = dir + "/" + name;
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    if (!f) {
      err = "cannot write " + p;
      return false;
    }
    f << content;
    return (bool)f;
  };
  if (!writeFile("account_report.json", js.str())) return false;

  // ---- daily equity (server days of the run)
  std::ostringstream eq;
  eq << "date,balance,equity,min_equity,max_equity\n";
  int64_t firstDay = floorDiv(opt.fromSec, 86400);
  for (const DaySample& d : t.days) {
    if (d.day < firstDay) continue;
    eq << FormatServerTime(d.day * 86400, false).substr(0, 10) << "," << num(d.balance) << "," << num(d.equity)
       << "," << num(d.minEquity) << "," << num(d.maxEquity) << "\n";
  }
  if (!writeFile("equity_daily.csv", eq.str())) return false;

  // ---- trades
  std::ostringstream tr;
  tr << "position_id,type,magic,volume,open_time,close_time,open_price,close_price,sl_initial,tp_initial,profit,"
        "commission,swap,net,close_reason,equity_at_open,comment\n";
  for (const TradeRecord& r : t.trades) {
    tr << r.positionId << "," << (r.type == POSITION_TYPE_BUY ? "buy" : "sell") << "," << r.magic << ","
       << num(r.volume) << "," << tstr(r.openMsc) << "," << tstr(r.closeMsc) << ","
       << num(r.openPrice, t.cfg.sym.digits) << "," << num(r.closePrice, t.cfg.sym.digits) << ","
       << num(r.slInitial, t.cfg.sym.digits) << "," << num(r.tpInitial, t.cfg.sym.digits) << "," << num(r.profit)
       << "," << num(r.commission) << "," << num(r.swap) << "," << num(r.profit + r.commission + r.swap + r.fee)
       << "," << reasonName(r.closeReason) << "," << num(r.equityAtOpen) << "," << csvField(r.comment) << "\n";
  }
  if (!writeFile("trades.csv", tr.str())) return false;

  // ---- deals
  std::ostringstream dl;
  dl << "ticket,order,time,type,entry,reason,magic,position_id,volume,price,profit,commission,swap,fee,sl,tp,"
        "balance_after,comment\n";
  for (const Deal& d : t.deals) {
    const char* ty = d.type == DEAL_TYPE_BUY ? "buy" : d.type == DEAL_TYPE_SELL ? "sell" : "balance";
    const char* en = d.entry == DEAL_ENTRY_IN      ? "in"
                     : d.entry == DEAL_ENTRY_OUT   ? "out"
                     : d.entry == DEAL_ENTRY_INOUT ? "inout"
                                                   : "out_by";
    dl << d.ticket << "," << d.order << "," << tstr(d.msc) << "," << ty << "," << en << ","
       << reasonName(d.reason) << "," << d.magic << "," << d.positionId << "," << num(d.volume) << ","
       << num(d.price, t.cfg.sym.digits) << "," << num(d.profit) << "," << num(d.commission) << "," << num(d.swap)
       << "," << num(d.fee) << "," << num(d.sl, t.cfg.sym.digits) << "," << num(d.tp, t.cfg.sym.digits) << ","
       << num(d.balanceAfter) << "," << csvField(d.comment) << "\n";
  }
  if (!writeFile("deals.csv", dl.str())) return false;

  // ---- orders
  std::ostringstream od;
  od << "ticket,type,state,reason,time_setup,time_done,volume,price,sl,tp,magic,position_id,comment\n";
  for (const HistOrder& o : t.orders) {
    od << o.ticket << "," << (o.type == ORDER_TYPE_BUY ? "buy" : "sell") << "," << o.state << "," << o.reason << ","
       << tstr(o.setupMsc) << "," << tstr(o.doneMsc) << "," << num(o.volInitial) << ","
       << num(o.priceOpen, t.cfg.sym.digits) << "," << num(o.sl, t.cfg.sym.digits) << ","
       << num(o.tp, t.cfg.sym.digits) << "," << o.magic << "," << o.positionId << "," << csvField(o.comment) << "\n";
  }
  if (!writeFile("orders.csv", od.str())) return false;

  // ---- open positions
  std::ostringstream ps;
  ps << "ticket,type,magic,volume,open_time,price_open,sl,tp,price_current,profit,swap,comment\n";
  for (const Position& p : t.positions)
    ps << p.ticket << "," << (p.type == POSITION_TYPE_BUY ? "buy" : "sell") << "," << p.magic << ","
       << num(p.volume) << "," << tstr(p.timeMsc) << "," << num(p.priceOpen, t.cfg.sym.digits) << ","
       << num(p.sl, t.cfg.sym.digits) << "," << num(p.tp, t.cfg.sym.digits) << ","
       << num(p.priceCurrent, t.cfg.sym.digits) << "," << num(p.profit) << "," << num(p.swap) << ","
       << csvField(p.comment) << "\n";
  if (!writeFile("positions_open.csv", ps.str())) return false;

  if (!writeFile("comment_last.txt", t.comment + "\n")) return false;

  // ---- effective inputs (MT5 .set syntax, loadable with --set)
  std::ostringstream st;
  st << "; effective inputs of " << mt5sim_ea_meta().sourceFile << "\n";
  for (const InputInfo& ii : g_inputs.list) st << ii.name << "=" << ii.effective << "\n";
  if (!writeFile("inputs.set", st.str())) return false;
  return true;
}

}  // namespace mt5sim
