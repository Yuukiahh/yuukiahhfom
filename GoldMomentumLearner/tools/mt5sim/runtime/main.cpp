// main.cpp - mt5sim runner CLI (linked together with the translated EA).
//
//   mt5sim_<ea> backtest [options]          tester semantics (MQL_TESTER=1, agent sandbox)
//   mt5sim_<ea> live [options]              live semantics (MQL_TESTER=0, terminal sandbox, restarts)
//   mt5sim_<ea> scenario <name>|all [opts]  scripted fault scenarios with assertions
//   mt5sim_<ea> list-scenarios | inputs | gen-ticks | import-csv | export-csv | tick-info
//
// Run with --help for the option list.
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "mt5sim_run.h"

#if defined(__SANITIZE_ADDRESS__)
#define MT5SIM_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define MT5SIM_ASAN 1
#endif
#endif
#ifdef MT5SIM_ASAN
// the simulator handles SIGFPE itself (MQL5 "zero divide" emulation)
extern "C" const char* __asan_default_options() { return "handle_sigfpe=0:allow_user_segv_handler=1"; }
#endif

using namespace mt5sim;

static const char* kUsage =
    "usage: %s <command> [options]\n"
    "\n"
    "commands:\n"
    "  backtest                 strategy-tester run (MQL_TESTER=1, files in <root>/agent/MQL5/Files)\n"
    "  live                     live-terminal run (MQL_TESTER=0, files in <root>/terminal/MQL5/Files)\n"
    "  scenario <name>|all      run a fault scenario (PASS/FAIL lines, exit code != 0 on failure)\n"
    "  list-scenarios           list the scenario names\n"
    "  inputs                   list the EA inputs (name, type, default)\n"
    "  gen-ticks                generate a synthetic tick file   (--world --seed or --ticks synth:...; --from --to --out FILE)\n"
    "  import-csv               MT5 tick CSV export -> tick file (--csv FILE --out FILE [--digits N])\n"
    "  export-csv               tick source -> MT5 tick CSV      (--ticks SPEC --out FILE [--from --to])\n"
    "  tick-info                describe a tick source           (--ticks SPEC)\n"
    "\n"
    "data / run:\n"
    "  --from TIME --to TIME    test range, server time 'yyyy.mm.dd[ hh:mi[:ss]]' (to is exclusive)\n"
    "  --ticks SPEC             synth:world=null|edge,seed=N[,key=val..] | file:PATH | csv:PATH\n"
    "  --world W --seed N       shorthand for --ticks synth:world=W,seed=N (default world null, seed 1)\n"
    "  --cache DIR              tick cache (default $MT5SIM_CACHE or ~/.cache/mt5sim)\n"
    "  --out DIR                report directory (default mt5sim_runs/<command>_<timestamp>)\n"
    "  --root DIR               simulated installation (terminal/, agent/, common/; default <out>/sim)\n"
    "  --clean-root             delete the simulated installation before the run\n"
    "  --warmup-days N          history before --from (default 30 backtest / 200 live)\n"
    "  --max-bars N             bars per timeframe visible to the EA (default 100000 like MT5)\n"
    "  --period M1|M5|...       chart period (_Period, default M5)\n"
    "  --echo                   echo the experts journal to stdout\n"
    "  --progress               progress lines on stderr     --quiet  less output\n"
    "inputs:\n"
    "  --set FILE               MT5 .set file (KEY=VALUE[||...])\n"
    "  --input KEY=VALUE        override one input (repeatable; datetime as \"yyyy.mm.dd hh:mi\")\n"
    "live:\n"
    "  --restart-every-days N   restart the terminal every N days\n"
    "  --restart-at TIME        restart at a server time (repeatable)\n"
    "  --downtime-min N         terminal downtime per restart (broker keeps executing SL/TP)\n"
    "  --kill-restart           restart without OnDeinit (terminal crash)\n"
    "  --stale-restart          OnInit + first timer after a restart see the cached pre-downtime quote\n"
    "symbol:\n"
    "  --symbol NAME (XAUUSD.r) --digits N (2) --tick-size X --contract-size X (100)\n"
    "  --stops-level PTS --freeze-level PTS --volume-min X --volume-step X --volume-max X --volume-limit X\n"
    "  --filling fok|ioc|fok,ioc|N  --allow-return 0|1  --trade-mode full|disabled|longonly|shortonly|closeonly\n"
    "  --exec-mode market|instant|request|exchange  --sessions HH:MM-HH:MM|always (Mon..Fri)\n"
    "  --swap-long X --swap-short X (account currency per lot and day)\n"
    "account / broker:\n"
    "  --currency USD|EUR|..  --rate X (USD per unit of account currency, e.g. EURUSD)\n"
    "  --hedging | --netting  --deposit X (10000)  --leverage N (100)  --commission X (per lot round turn, 7)\n"
    "  --stop-out PCT (50)  --login N  --slippage X  --sl-slippage X (price units, adverse)\n"
    "  --freeze-blocks-close  --fsync  --broker-seed N\n"
    "  --fault SPEC             kind:key=val,..  kinds sltp_reject deal_reject requote trade_disabled\n"
    "                           autotrading_off freeze stops foreign; keys from to count prob retcodes\n"
    "                           (a/b/c) apply level type volume sl tp magic comment\n";

struct Cli {
  std::string cmd, arg;
  std::map<std::string, std::vector<std::string> > opts;
  bool has(const std::string& k) const { return opts.count(k) != 0; }
  std::string get(const std::string& k, const std::string& def = "") const {
    auto it = opts.find(k);
    return it == opts.end() || it->second.empty() ? def : it->second.back();
  }
  const std::vector<std::string>& all(const std::string& k) const {
    static const std::vector<std::string> none;
    auto it = opts.find(k);
    return it == opts.end() ? none : it->second;
  }
};

static const char* kFlags[] = {"clean-root", "echo", "progress", "quiet", "hedging", "netting", "kill-restart", "stale-restart",
                               "freeze-blocks-close", "fsync", "help", "keep-going", nullptr};
static bool isFlag(const std::string& k) {
  for (int i = 0; kFlags[i]; i++)
    if (k == kFlags[i]) return true;
  return false;
}

static bool parseCli(int argc, char** argv, Cli& c, std::string& err) {
  int i = 1;
  if (i < argc && argv[i][0] != '-') c.cmd = argv[i++];
  if (c.cmd == "scenario" && i < argc && argv[i][0] != '-') c.arg = argv[i++];
  for (; i < argc; i++) {
    std::string a = argv[i];
    if (a == "-h") a = "--help";
    if (a.compare(0, 2, "--") != 0) {
      err = "unexpected argument '" + a + "'";
      return false;
    }
    std::string k = a.substr(2), v;
    size_t e = k.find('=');
    if (e != std::string::npos) {
      v = k.substr(e + 1);
      k = k.substr(0, e);
    } else if (!isFlag(k)) {
      if (i + 1 >= argc) {
        err = "option --" + k + " needs a value";
        return false;
      }
      v = argv[++i];
    } else {
      v = "1";
    }
    c.opts[k].push_back(v);
  }
  return true;
}

static bool toDouble(const std::string& s, double& v) {
  char* e = nullptr;
  v = strtod(s.c_str(), &e);
  return !s.empty() && e && *e == 0 && std::isfinite(v);
}
static bool toLong(const std::string& s, long& v) {
  char* e = nullptr;
  v = strtol(s.c_str(), &e, 10);
  return !s.empty() && e && *e == 0;
}

static std::string defaultCache() {
  const char* c = getenv("MT5SIM_CACHE");
  if (c && *c) return c;
  const char* h = getenv("HOME");
  return std::string(h && *h ? h : "/tmp") + "/.cache/mt5sim";
}

static int periodFromName(const std::string& s) {
  static const std::pair<const char*, int> m[] = {{"M1", api::PERIOD_M1},   {"M5", api::PERIOD_M5},
                                                  {"M15", api::PERIOD_M15}, {"M30", api::PERIOD_M30},
                                                  {"H1", api::PERIOD_H1},   {"H4", api::PERIOD_H4},
                                                  {"D1", api::PERIOD_D1}};
  for (const auto& p : m)
    if (s == p.first) return p.second;
  return -1;
}

static std::string timestampNow() {
  time_t now = time(nullptr);
  struct tm tmv;
  localtime_r(&now, &tmv);
  char b[32];
  strftime(b, sizeof b, "%Y%m%d_%H%M%S", &tmv);
  return b;
}

// Builds RunOptions from the command line.  Returns false (with err) on invalid options.
static bool buildOptions(const Cli& c, RunOptions& o, std::string& err) {
  SimConfig& cfg = o.cfg;
  SymbolSpec& s = cfg.sym;
  AccountSpec& a = cfg.acc;
  s.setDefaultSessions();
  cfg.maxBars = 100000;
  double d;
  long l;
  auto num = [&](const char* k, double& dst) -> bool {
    if (!c.has(k)) return true;
    if (!toDouble(c.get(k), d)) {
      err = std::string("--") + k + ": expected a number, got '" + c.get(k) + "'";
      return false;
    }
    dst = d;
    return true;
  };
  auto integer = [&](const char* k, long& dst) -> bool {
    if (!c.has(k)) return true;
    if (!toLong(c.get(k), l)) {
      err = std::string("--") + k + ": expected an integer, got '" + c.get(k) + "'";
      return false;
    }
    dst = l;
    return true;
  };
  // ---- symbol
  if (c.has("symbol")) s.name = c.get("symbol");
  long digits = s.digits;
  if (!integer("digits", digits)) return false;
  if (digits < 0 || digits > 8) {
    err = "--digits must be 0..8";
    return false;
  }
  if (digits != s.digits) {
    s.digits = (int)digits;
    s.point = std::pow(10.0, -digits);
    s.tickSize = s.point;
  }
  if (!num("tick-size", s.tickSize) || !num("contract-size", s.contractSize) || !num("volume-min", s.volMin) ||
      !num("volume-step", s.volStep) || !num("volume-max", s.volMax) || !num("volume-limit", s.volLimit) ||
      !num("swap-long", s.swapLong) || !num("swap-short", s.swapShort))
    return false;
  long lv = s.stopsLevel;
  if (!integer("stops-level", lv)) return false;
  s.stopsLevel = (int)lv;
  lv = s.freezeLevel;
  if (!integer("freeze-level", lv)) return false;
  s.freezeLevel = (int)lv;
  if (c.has("filling")) {
    std::string f = c.get("filling");
    if (f == "fok")
      s.fillingFlags = 1;
    else if (f == "ioc")
      s.fillingFlags = 2;
    else if (f == "fok,ioc" || f == "ioc,fok" || f == "both")
      s.fillingFlags = 3;
    else if (toLong(f, l) && l >= 0 && l <= 3)
      s.fillingFlags = (int)l;
    else {
      err = "--filling: fok|ioc|fok,ioc|0..3";
      return false;
    }
  }
  if (c.has("allow-return")) cfg.allowReturnFilling = c.get("allow-return") != "0";
  if (c.has("trade-mode")) {
    std::string m = c.get("trade-mode");
    const char* names[] = {"disabled", "longonly", "shortonly", "closeonly", "full"};
    int v = -1;
    for (int i = 0; i < 5; i++)
      if (m == names[i]) v = i;
    if (v < 0) {
      err = "--trade-mode: full|disabled|longonly|shortonly|closeonly";
      return false;
    }
    s.tradeMode = v;
  }
  if (c.has("exec-mode")) {
    std::string m = c.get("exec-mode");
    const char* names[] = {"request", "instant", "market", "exchange"};
    int v = -1;
    for (int i = 0; i < 4; i++)
      if (m == names[i]) v = i;
    if (v < 0) {
      err = "--exec-mode: market|instant|request|exchange";
      return false;
    }
    s.exeMode = v;
  }
  if (c.has("sessions")) {
    std::string m = c.get("sessions");
    if (m == "always" || m == "24/7") {
      for (int dd = 0; dd < 7; dd++) {
        s.sessions[dd].clear();
        s.sessions[dd].push_back(std::make_pair(0, 86400));
      }
    } else {
      int h1, m1, h2, m2;
      if (sscanf(m.c_str(), "%d:%d-%d:%d", &h1, &m1, &h2, &m2) != 4 || h1 < 0 || h2 > 24 ||
          h1 * 60 + m1 >= h2 * 60 + m2) {
        err = "--sessions: HH:MM-HH:MM or always";
        return false;
      }
      s.setDefaultSessions(h1 * 60 + m1, h2 * 60 + m2);
    }
  }
  // ---- account
  if (c.has("currency")) a.currency = c.get("currency");
  if (!num("rate", a.usdPerAccountCcy) || !num("deposit", a.deposit) || !num("commission", a.commissionPerLot) ||
      !num("stop-out", a.stopOutLevel) || !num("slippage", cfg.slippage) || !num("sl-slippage", cfg.slSlippage))
    return false;
  if (a.currency != "USD" && !c.has("rate")) {
    err = "--currency " + a.currency + " needs --rate (USD per 1 " + a.currency + ", e.g. --rate 1.10 for EURUSD)";
    return false;
  }
  if (a.usdPerAccountCcy <= 0) {
    err = "--rate must be > 0";
    return false;
  }
  long lev = a.leverage;
  if (!integer("leverage", lev)) return false;
  a.leverage = (int)std::max(1L, lev);
  long login = a.login;
  if (!integer("login", login)) return false;
  a.login = login;
  if (c.has("hedging") && c.has("netting")) {
    err = "--hedging and --netting are exclusive";
    return false;
  }
  if (c.has("netting")) a.hedging = false;
  if (c.has("company")) a.company = c.get("company");
  if (c.has("server")) a.server = c.get("server");
  cfg.freezeBlocksClose = c.has("freeze-blocks-close");
  cfg.fsyncOnFlush = c.has("fsync");
  long mb = cfg.maxBars;
  if (!integer("max-bars", mb)) return false;
  cfg.maxBars = mb;
  if (c.has("period")) {
    int p = periodFromName(c.get("period"));
    if (p < 0) {
      err = "--period: M1|M5|M15|M30|H1|H4|D1";
      return false;
    }
    cfg.period = p;
  }
  long bseed = 1;
  if (!integer("broker-seed", bseed)) return false;
  cfg.seed = (uint64_t)bseed;
  cfg.echo = c.has("echo");
  for (const std::string& fs : c.all("fault")) {
    Fault f;
    if (!ParseFault(fs, f, err)) return false;
    cfg.faults.push_back(f);
  }
  // ---- ticks / range
  o.cacheDir = c.get("cache", defaultCache());
  o.ticksExplicit = c.has("ticks") || c.has("world") || c.has("seed");
  o.rangeExplicit = c.has("from") || c.has("to");
  if (c.has("ticks")) {
    o.ticksSpec = c.get("ticks");
  } else {
    o.ticksSpec = "synth:world=" + c.get("world", "null") + ",seed=" + c.get("seed", "1");
  }
  int64_t t;
  if (c.has("from")) {
    if (!ParseServerTime(c.get("from"), t)) {
      err = "--from: bad time '" + c.get("from") + "'";
      return false;
    }
    o.fromSec = t;
  }
  if (c.has("to")) {
    if (!ParseServerTime(c.get("to"), t)) {
      err = "--to: bad time '" + c.get("to") + "'";
      return false;
    }
    o.toSec = t;
  }
  bool synth = o.ticksSpec.compare(0, 6, "synth:") == 0;
  if (synth && o.fromSec == 0) ParseServerTime("2021.01.04", o.fromSec);
  if (synth && o.toSec == 0) o.toSec = o.fromSec + 91 * 86400;
  long wd = -1;
  if (!integer("warmup-days", wd)) return false;
  o.warmupDays = (int)wd;
  long rd = 0;
  if (!integer("restart-every-days", rd)) return false;
  o.restartEveryDays = (int)rd;
  for (const std::string& r : c.all("restart-at")) {
    if (!ParseServerTime(r, t)) {
      err = "--restart-at: bad time '" + r + "'";
      return false;
    }
    o.restartAt.push_back(t);
  }
  long dm = 0;
  if (!integer("downtime-min", dm)) return false;
  o.downtimeMin = (int)dm;
  o.killOnRestart = c.has("kill-restart");
  o.staleRestart = c.has("stale-restart");
  o.cleanRoot = c.has("clean-root");
  o.verbose = !c.has("quiet");
  o.progress = c.has("progress");
  // ---- output
  std::string out = c.get("out");
  if (out.empty()) out = "mt5sim_runs/" + (c.cmd == "scenario" ? "scenario_" + c.arg : c.cmd) + "_" + timestampNow();
  cfg.out = out;
  cfg.root = c.get("root", out + "/sim");
  // ---- inputs
  for (const std::string& f : c.all("set"))
    if (!g_inputs.loadSetFile(f, err)) return false;
  for (const std::string& kv : c.all("input")) {
    size_t e = kv.find('=');
    if (e == std::string::npos || e == 0) {
      err = "--input expects KEY=VALUE, got '" + kv + "'";
      return false;
    }
    g_inputs.overrides[kv.substr(0, e)] = kv.substr(e + 1);
  }
  return true;
}

static void printSummary(Session& s) {
  Terminal& t = *s.term;
  double gp = 0, gl = 0;
  for (const TradeRecord& r : t.trades) {
    double n = r.profit + r.commission + r.swap + r.fee;
    if (n > 0) gp += n;
    if (n < 0) gl += n;
  }
  printf("mt5sim %s %s .. %s: trades %zu  net profit %.2f %s  PF %s  max equity DD %.2f (%.2f%%)  commission %.2f\n",
         s.opt.live ? "live" : "backtest", FormatServerTime(s.opt.fromSec, false).c_str(),
         FormatServerTime(s.opt.toSec, false).c_str(), t.trades.size(), t.balance - t.cfg.acc.deposit,
         t.cfg.acc.currency.c_str(), gl < 0 ? std::to_string(gp / -gl).c_str() : "-", t.maxDDMoney, t.maxDDPct,
         t.commissionSum);
  printf("mt5sim ticks %llu in %.2f s (%.2fM ticks/s), restarts %d, reports in %s\n",
         (unsigned long long)t.ticksProcessed, s.elapsed(), t.ticksProcessed / std::max(1e-9, s.elapsed()) / 1e6,
         t.restarts, t.cfg.out.c_str());
}

static int cmdRun(const Cli& c, bool live) {
  RunOptions o;
  std::string err;
  o.live = live;
  if (!buildOptions(c, o, err)) {
    fprintf(stderr, "mt5sim: %s\n", err.c_str());
    return 1;
  }
  Session s;
  if (!s.open(o, err)) {
    fprintf(stderr, "mt5sim: %s\n", err.c_str());
    return 1;
  }
  int rc = 0;
  if (!s.startEA(err)) {
    fprintf(stderr, "mt5sim: %s\n", err.c_str());
    rc = s.term->eaCrashed ? 3 : (err.compare(0, 7, "unknown") == 0 ? 1 : 4);
  } else if (!s.runToEnd()) {
    if (s.term->eaCrashed) {
      fprintf(stderr, "mt5sim: run stopped: EA critical error: %s\n", s.term->crashMsg.c_str());
      rc = 3;
    } else {
      fprintf(stderr, "mt5sim: run stopped: EA could not be restarted\n");
      rc = 4;
    }
  }
  s.finish();
  if (!s.writeReports(s.term->cfg.out, err)) {
    fprintf(stderr, "mt5sim: %s\n", err.c_str());
    return 1;
  }
  printSummary(s);
  return rc;
}

static int cmdInputs() {
  RegisterEaMeta();
  ExpertBase* e = mt5sim_create_expert();
  delete e;
  printf("%-28s %-22s %-24s %s\n", "name", "type", "default", "label");
  for (const InputInfo& ii : g_inputs.list)
    printf("%-28s %-22s %-24s %s\n", ii.name.c_str(), ii.type.c_str(), ii.def.c_str(), ii.label.c_str());
  return 0;
}

static int cmdGenTicks(const Cli& c) {
  GenParams gp;
  std::string err;
  gp.world = c.get("world", "null");
  gp.seed = strtoull(c.get("seed", "1").c_str(), nullptr, 10);
  if (c.has("ticks")) {
    // full generator parameters: --ticks synth:world=edge,seed=3,edge_very_tight_atr=1.8,...
    std::string sp = c.get("ticks");
    if (sp.compare(0, 6, "synth:") != 0) {
      fprintf(stderr, "mt5sim: gen-ticks --ticks expects a synth:key=value,... spec\n");
      return 1;
    }
    if (!ParseSynthSpec(sp.substr(6), gp, nullptr, err)) {
      fprintf(stderr, "mt5sim: %s\n", err.c_str());
      return 1;
    }
  }
  long digits = 2;
  if (c.has("digits") && !toLong(c.get("digits"), digits)) {
    fprintf(stderr, "mt5sim: --digits\n");
    return 1;
  }
  gp.digits = (int)digits;
  int64_t t;
  if (!c.has("from") || !ParseServerTime(c.get("from"), t)) {
    fprintf(stderr, "mt5sim: gen-ticks needs --from\n");
    return 1;
  }
  gp.fromSec = t;
  if (!c.has("to") || !ParseServerTime(c.get("to"), t)) {
    fprintf(stderr, "mt5sim: gen-ticks needs --to\n");
    return 1;
  }
  gp.toSec = t;
  std::string out = c.get("out");
  if (out.empty()) {
    fprintf(stderr, "mt5sim: gen-ticks needs --out FILE\n");
    return 1;
  }
  double w0 = WallSeconds();
  GenStats st;
  if (!GenerateSyntheticTicks(gp, out, st, err)) {
    fprintf(stderr, "mt5sim: %s\n", err.c_str());
    return 1;
  }
  printf("generated %llu ticks (%s .. %s) in %.2f s, price %.2f..%.2f, edge events %llu (cont %llu, rev %llu) -> %s\n",
         (unsigned long long)st.ticks, FormatServerTime(gp.fromSec).c_str(), FormatServerTime(gp.toSec).c_str(),
         WallSeconds() - w0, st.minPrice, st.maxPrice, (unsigned long long)st.edgeEvents,
         (unsigned long long)st.contEvents, (unsigned long long)st.revEvents, out.c_str());
  return 0;
}

static int cmdImportCsv(const Cli& c) {
  std::string err;
  long digits = 2;
  if (c.has("digits") && !toLong(c.get("digits"), digits)) {
    fprintf(stderr, "mt5sim: --digits\n");
    return 1;
  }
  if (!c.has("csv") || !c.has("out")) {
    fprintf(stderr, "mt5sim: import-csv needs --csv FILE --out FILE\n");
    return 1;
  }
  uint64_t rows = 0;
  if (!ConvertMt5TickCsv(c.get("csv"), c.get("out"), (int)digits, err, &rows)) {
    fprintf(stderr, "mt5sim: %s\n", err.c_str());
    return 1;
  }
  printf("imported %llu ticks -> %s\n", (unsigned long long)rows, c.get("out").c_str());
  return 0;
}

static bool openSpec(const Cli& c, TickStore& st, std::string& path, std::string& err) {
  std::string spec = c.get("ticks");
  if (spec.empty()) spec = "synth:world=" + c.get("world", "null") + ",seed=" + c.get("seed", "1");
  int64_t from = 0, to = 0;
  if (c.has("from")) ParseServerTime(c.get("from"), from);
  if (c.has("to")) ParseServerTime(c.get("to"), to);
  if (spec.compare(0, 6, "synth:") == 0 && (from == 0 || to == 0)) {
    err = "synthetic tick source needs --from and --to";
    return false;
  }
  long digits = 2;
  if (c.has("digits")) toLong(c.get("digits"), digits);
  if (!ResolveTickSource(spec, c.get("cache", defaultCache()), from, to, (int)digits, path, err, true)) return false;
  return st.open(path, err);
}

static int cmdTickInfo(const Cli& c) {
  TickStore st;
  std::string path, err;
  if (!openSpec(c, st, path, err)) {
    fprintf(stderr, "mt5sim: %s\n", err.c_str());
    return 1;
  }
  printf("file        %s\n", path.c_str());
  printf("ticks       %zu\n", st.size());
  printf("digits      %d\n", st.digits());
  if (st.size()) {
    printf("first       %s\n", FormatServerTime(st.at(0).msc / 1000).c_str());
    printf("last        %s\n", FormatServerTime(st.at(st.size() - 1).msc / 1000).c_str());
  }
  printf("description %s\n", st.description().c_str());
  return 0;
}

static int cmdExportCsv(const Cli& c) {
  TickStore st;
  std::string path, err;
  if (!openSpec(c, st, path, err)) {
    fprintf(stderr, "mt5sim: %s\n", err.c_str());
    return 1;
  }
  std::string out = c.get("out");
  if (out.empty()) {
    fprintf(stderr, "mt5sim: export-csv needs --out FILE\n");
    return 1;
  }
  int64_t from = INT64_MIN / 4, to = INT64_MAX / 4;
  if (c.has("from")) ParseServerTime(c.get("from"), from);
  if (c.has("to")) ParseServerTime(c.get("to"), to);
  FILE* f = fopen(out.c_str(), "wb");
  if (!f) {
    fprintf(stderr, "mt5sim: cannot create %s\n", out.c_str());
    return 1;
  }
  fputs("<DATE>\t<TIME>\t<BID>\t<ASK>\t<LAST>\t<VOLUME>\t<FLAGS>\n", f);
  size_t lo = c.has("from") ? st.lowerBound(from * 1000) : 0;
  size_t hi = c.has("to") ? st.lowerBound(to * 1000) : st.size();
  const int dg = st.digits();
  int32_t pb = INT32_MIN, pa = INT32_MIN;
  uint64_t n = 0;
  for (size_t i = lo; i < hi; i++) {
    const TickRec& r = st.at(i);
    int64_t s = r.msc >= 0 ? r.msc / 1000 : (r.msc - 999) / 1000;
    std::string ts = FormatServerTime(s, true);  // yyyy.mm.dd hh:mi:ss
    char bid[32] = "", ask[32] = "";
    int flags = 0;
    if (r.bid != pb) {
      snprintf(bid, sizeof bid, "%.*f", dg, r.bid * st.point());
      flags |= 2;
    }
    if (r.ask != pa) {
      snprintf(ask, sizeof ask, "%.*f", dg, r.ask * st.point());
      flags |= 4;
    }
    pb = r.bid;
    pa = r.ask;
    fprintf(f, "%s\t%s.%03d\t%s\t%s\t\t\t%d\n", ts.substr(0, 10).c_str(), ts.substr(11).c_str(),
            (int)(r.msc - s * 1000), bid, ask, flags);
    n++;
  }
  fclose(f);
  printf("exported %llu ticks -> %s\n", (unsigned long long)n, out.c_str());
  return 0;
}

static int cmdScenario(const Cli& c, const char* argv0) {
  if (c.arg.empty()) {
    fprintf(stderr, "mt5sim: scenario needs a name (or 'all'); see list-scenarios\n");
    return 1;
  }
  RunOptions base;
  std::string err;
  if (!buildOptions(c, base, err)) {
    fprintf(stderr, "mt5sim: %s\n", err.c_str());
    return 1;
  }
  (void)argv0;
  std::vector<std::string> names;
  if (c.arg == "all")
    names = ScenarioNames();
  else
    names.push_back(c.arg);
  if (names.size() == 1) return RunScenario(names[0], base, base.cfg.out);
  // all: each scenario in its own process (fresh global state, crash isolation)
  int failed = 0;
  std::string summary;
  for (const std::string& n : names) {
    fflush(stdout);
    fflush(stderr);
    pid_t pid = fork();
    if (pid == 0) {
      int rc = RunScenario(n, base, base.cfg.out + "/" + n);
      fflush(stdout);
      fflush(stderr);
      _exit(rc);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    int rc = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + (WIFSIGNALED(status) ? WTERMSIG(status) : 0);
    summary += (rc == 0 ? "PASS " : "FAIL ") + n + (rc == 0 ? "" : " (exit " + std::to_string(rc) + ")") + "\n";
    if (rc != 0) failed++;
  }
  printf("\n==== scenario summary ====\n%s%d of %zu scenarios failed\n", summary.c_str(), failed, names.size());
  return failed ? 1 : 0;
}

int main(int argc, char** argv) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  InstallSignalHandlers();
  RegisterEaMeta();
  Cli c;
  std::string err;
  if (!parseCli(argc, argv, c, err)) {
    fprintf(stderr, "mt5sim: %s\n", err.c_str());
    fprintf(stderr, kUsage, argv[0]);
    return 1;
  }
  if (c.cmd.empty() || c.has("help") || c.cmd == "help") {
    printf(kUsage, argv[0]);
    return c.cmd.empty() && !c.has("help") ? 1 : 0;
  }
  if (c.cmd == "backtest") return cmdRun(c, false);
  if (c.cmd == "live") return cmdRun(c, true);
  if (c.cmd == "scenario") return cmdScenario(c, argv[0]);
  if (c.cmd == "list-scenarios") {
    for (const std::string& n : ScenarioNames()) printf("%s\n", n.c_str());
    return 0;
  }
  if (c.cmd == "inputs") return cmdInputs();
  if (c.cmd == "gen-ticks") return cmdGenTicks(c);
  if (c.cmd == "import-csv") return cmdImportCsv(c);
  if (c.cmd == "export-csv") return cmdExportCsv(c);
  if (c.cmd == "tick-info") return cmdTickInfo(c);
  fprintf(stderr, "mt5sim: unknown command '%s'\n", c.cmd.c_str());
  fprintf(stderr, kUsage, argv[0]);
  return 1;
}
