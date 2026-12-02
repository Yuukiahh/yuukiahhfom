// core.cpp - simulated MT5 terminal + broker.
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <sstream>

#include "mt5sim_core.h"

namespace mt5sim {

using namespace api;

Terminal* g_T = nullptr;
FnFrame g_fnStack[kFnStackMax];
int g_fnDepth = 0;
bool g_trapsActive = false;

static int64_t floorDiv(int64_t a, int64_t b) {
  int64_t q = a / b;
  if ((a % b != 0) && ((a < 0) != (b < 0))) q--;
  return q;
}
static double round2(double v) { return std::round(v * 100.0) / 100.0; }

// ------------------------------------------------------------------------------------
// fatal EA errors
std::string FnStackString() {
  std::string s;
  int n = std::min(g_fnDepth, (int)kFnStackMax);
  for (int i = 0; i < n; i++) {
    if (!s.empty()) s += " > ";
    s += g_fnStack[i].name ? g_fnStack[i].name : "?";
    if (g_fnStack[i].line > 0) s += ":" + std::to_string(g_fnStack[i].line);
  }
  if (g_fnDepth > (int)kFnStackMax) s += " > ...";
  return s;
}

static const char* innermostFn() {
  int n = std::min(g_fnDepth, (int)kFnStackMax);
  if (n <= 0) return "?";
  return g_fnStack[n - 1].name ? g_fnStack[n - 1].name : "?";
}

void ThrowEaFatal(const char* kind, const std::string& detail) {
  _mm_setcsr(0x1F80);  // mask all FP exceptions while handling the error
  EaFatalError e;
  snprintf(e.kind, sizeof e.kind, "%s", kind);
  snprintf(e.msg, sizeof e.msg, "%s in '%s' (%s) [stack: %s]", detail.c_str(), innermostFn(), kind,
           FnStackString().c_str());
  throw e;
}

void ArrayOutOfRange(long long index, long long size, int line) {
  ThrowEaFatal("array out of range", "array out of range: index " + std::to_string(index) + ", size " +
                                         std::to_string(size) + " (line " + std::to_string(line) + ")");
}

void SetLastErr(int code) {
  if (g_T) g_T->lastError = code;
}

static void sigfpeHandler(int, siginfo_t* si, void*) {
  // runs with the default (all masked) MXCSR installed by the kernel
  if (!g_trapsActive) {
    const char msg[] = "mt5sim: SIGFPE outside of EA code (simulator bug)\n";
    if (write(2, msg, sizeof msg - 1) < 0) {
    }
    _exit(70);
  }
  const char* what = "floating point exception";
  switch (si->si_code) {
    case FPE_INTDIV: what = "zero divide (integer)"; break;
    case FPE_FLTDIV: what = "zero divide (floating point)"; break;
    case FPE_FLTINV:
      what = "zero divide / invalid floating point operation (0/0, inf-inf, NaN comparison or out-of-range "
             "float->int conversion)";
      break;
    case FPE_INTOVF: what = "integer overflow"; break;
    default: break;
  }
  g_trapsActive = false;
  ThrowEaFatal("zero divide", what);
}

void InstallSignalHandlers() {
  struct sigaction sa;
  memset(&sa, 0, sizeof sa);
  sa.sa_sigaction = sigfpeHandler;
  sa.sa_flags = SA_SIGINFO | SA_NODEFER;
  sigaction(SIGFPE, &sa, nullptr);
}

// ------------------------------------------------------------------------------------
void SymbolSpec::setDefaultSessions(int startMin, int endMin) {
  for (int d = 0; d < 7; d++) sessions[d].clear();
  for (int d = 1; d <= 5; d++) sessions[d].push_back(std::make_pair(startMin * 60, endMin * 60));
}

double Overlay::at(int64_t msc) const {
  // piecewise linear; 0 before the first knot, last value after the last knot
  if (knots.empty() || msc < knots.front().first) return 0.0;
  for (size_t i = 1; i < knots.size(); i++)
    if (msc < knots[i].first) {
      int64_t span = knots[i].first - knots[i - 1].first;
      if (span <= 0) return knots[i].second;
      double a = (double)(msc - knots[i - 1].first) / (double)span;
      return knots[i - 1].second + a * (knots[i].second - knots[i - 1].second);
    }
  return knots.back().second;
}

// ------------------------------------------------------------------------------------
static void mkdirs(const std::string& dir) {
  std::string cur;
  for (size_t i = 0; i < dir.size(); i++) {
    cur.push_back(dir[i]);
    if (dir[i] == '/' && cur.size() > 1) mkdir(cur.c_str(), 0755);
  }
  mkdir(dir.c_str(), 0755);
}

Terminal::Terminal(const SimConfig& c, TickStore& st) : cfg(c), store(st) {
  rngState = cfg.seed * 0x9E3779B97F4A7C15ULL + 0x1234567;
  const int tfList[][2] = {{PERIOD_M1, 60},      {PERIOD_M5, 300},    {PERIOD_M15, 900}, {PERIOD_M30, 1800},
                           {PERIOD_H1, 3600},    {PERIOD_H4, 14400},  {PERIOD_D1, 86400}};
  for (auto& t : tfList) {
    TfBars b;
    b.tf = t[0];
    b.sec = t[1];
    tfs.push_back(b);
  }
  for (auto& t : tfs) t.bars.reserve(t.tf == PERIOD_M1 ? 1 << 20 : 1 << 16);
  balance = cfg.acc.deposit;
  equity = balance;
  peakEquity = equity;
  minEquity = equity;
  peakBalance = balance;
  std::string local = cfg.root + (cfg.tester ? "/agent/MQL5/Files" : "/terminal/MQL5/Files");
  std::string common = cfg.root + "/common/Files";
  mkdirs(local);
  mkdirs(common);
  fs.setRoots(local, common);
  mkdirs(cfg.out);
  log = fopen((cfg.out + "/experts.log").c_str(), "ab");
  // initial balance deal (like MT5)
  Deal d;
  d.ticket = nextDealTicket++;
  d.type = DEAL_TYPE_BALANCE;
  d.entry = DEAL_ENTRY_IN;
  d.profit = cfg.acc.deposit;
  d.comment = "initial deposit";
  d.balanceAfter = balance;
  deals.push_back(d);
  dealIndex[d.ticket] = 0;
  endIdx = store.size();
}

Terminal::~Terminal() {
  if (ea) {
    delete ea;
    ea = nullptr;
  }
  fs.closeAll();
  if (log) fclose(log);
  if (g_T == this) g_T = nullptr;
}

double Terminal::randU() {
  uint64_t z = (rngState += 0x9e3779b97f4a7c15ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z ^= z >> 31;
  return (double)(z >> 11) * (1.0 / 9007199254740992.0);
}

double Terminal::overlayAt(int64_t msc) const {
  double o = 0;
  for (const Overlay& ov : overlays) o += ov.at(msc);
  return o;
}

void Terminal::tickAt(size_t i, double& bid, double& ask) const {
  const TickRec& r = store.at(i);
  if (overlays.empty() && store.digits() == cfg.sym.digits && cfg.sym.digits >= 0 && cfg.sym.digits <= 8) {
    // exact: integer / 10^digits is the double nearest to the decimal price (like MT5 quotes)
    static const double p10[] = {1, 10, 100, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8};
    bid = r.bid / p10[cfg.sym.digits];
    ask = r.ask / p10[cfg.sym.digits];
    return;
  }
  double p = store.point();
  bid = r.bid * p;
  ask = r.ask * p;
  if (!overlays.empty()) {
    double o = overlayAt(r.msc);
    bid += o;
    ask += o;
  }
  bid = normalizePrice(bid);
  ask = normalizePrice(ask);
  if (ask < bid) ask = bid;
}

double Terminal::normalizePrice(double p) const {
  static const double p10[] = {1, 10, 100, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8};
  double ts = cfg.sym.tickSize > 0 ? cfg.sym.tickSize : cfg.sym.point;
  double v = std::round(p / ts) * ts;
  int d = cfg.sym.digits < 0 ? 0 : (cfg.sym.digits > 8 ? 8 : cfg.sym.digits);
  return std::round(v * p10[d]) / p10[d];
}
bool Terminal::isNormalized(double p) const {
  double ts = cfg.sym.tickSize > 0 ? cfg.sym.tickSize : cfg.sym.point;
  double q = p / ts;
  return std::fabs(q - std::round(q)) < 1e-6;
}

Terminal::TfBars* Terminal::findTf(int tf) {
  if (tf == PERIOD_CURRENT) tf = cfg.period;
  for (auto& t : tfs)
    if (t.tf == tf) return &t;
  return nullptr;
}

bool Terminal::inSession(int64_t sec) const {
  int64_t day = floorDiv(sec, 86400);
  int dow = (int)((day + 4) % 7);
  int sod = (int)(sec - day * 86400);
  bool any = false;
  for (int d = 0; d < 7; d++)
    if (!cfg.sym.sessions[d].empty()) any = true;
  if (!any) return true;  // broker defines no sessions -> always tradable
  for (const auto& s : cfg.sym.sessions[dow])
    if (sod >= s.first && sod < s.second) return true;
  return false;
}

double Terminal::toAccount(double usd) const {
  if (cfg.acc.currency == cfg.sym.profit) return usd;
  return cfg.acc.usdPerAccountCcy > 0 ? usd / cfg.acc.usdPerAccountCcy : usd;
}

double Terminal::positionMargin(const Position& p) const {
  double price = p.priceCurrent > 0 ? p.priceCurrent : p.priceOpen;
  return toAccount(p.volume * cfg.sym.contractSize * price / std::max(1, cfg.acc.leverage));
}
double Terminal::margin() const {
  double m = 0;
  for (const Position& p : positions) m += positionMargin(p);
  return round2(m);
}

int Terminal::currentFreeze() const {
  int lv = cfg.sym.freezeLevel;
  for (const Fault& f : cfg.faults)
    if (f.kind == Fault::FREEZE_LEVEL && nowMsc >= f.fromMsc && nowMsc < f.toMsc) lv = f.level;
  return lv;
}
int Terminal::currentStops() const {
  int lv = cfg.sym.stopsLevel;
  for (const Fault& f : cfg.faults)
    if (f.kind == Fault::STOPS_LEVEL && nowMsc >= f.fromMsc && nowMsc < f.toMsc) lv = f.level;
  return lv;
}
bool Terminal::tradeDisabledNow() const {
  if (cfg.sym.tradeMode == SYMBOL_TRADE_MODE_DISABLED) return true;
  for (const Fault& f : cfg.faults)
    if (f.kind == Fault::TRADE_DISABLED && nowMsc >= f.fromMsc && nowMsc < f.toMsc) return true;
  return false;
}
bool Terminal::autoTradingOffNow() const {
  for (const Fault& f : cfg.faults)
    if (f.kind == Fault::AUTOTRADING_OFF && nowMsc >= f.fromMsc && nowMsc < f.toMsc) return true;
  return false;
}

// ------------------------------------------------------------------------------------
void Terminal::updateBars(int64_t sec, double bid, double ask) {
  int spreadPts = (int)std::llround((ask - bid) / cfg.sym.point);
  for (TfBars& t : tfs) {
    int64_t open = sec - (int64_t)((sec % t.sec + t.sec) % t.sec);
    if (t.bars.empty() || open > t.bars.back().time) {
      MqlRates r;
      r.time = open;
      r.open = r.high = r.low = r.close = bid;
      r.tick_volume = 1;
      r.spread = spreadPts;
      r.real_volume = 0;
      t.bars.push_back(r);
    } else {
      MqlRates& r = t.bars.back();
      if (bid > r.high) r.high = bid;
      if (bid < r.low) r.low = bid;
      r.close = bid;
      r.tick_volume++;
      if (spreadPts < r.spread) r.spread = spreadPts;
    }
  }
}

void Terminal::applyTick(int64_t msc, double bid, double ask) {
  int64_t sec = floorDiv(msc, 1000);
  if (haveDay) {
    int64_t d = floorDiv(sec, 86400);
    if (d != curDay.day) handleDayChange(d);
  }
  uint flags = 0;
  if (!haveTick || bid != cur.bid) flags |= TICK_FLAG_BID;
  if (!haveTick || ask != cur.ask) flags |= TICK_FLAG_ASK;
  cur.time = sec;
  cur.bid = bid;
  cur.ask = ask;
  cur.last = 0;
  cur.volume = 0;
  cur.time_msc = msc;
  cur.flags = flags;
  cur.volume_real = 0;
  haveTick = true;
  nowMsc = msc;
  updateBars(sec, bid, ask);
  for (Position& p : positions) p.priceCurrent = p.type == POSITION_TYPE_BUY ? bid : ask;
}

void Terminal::handleDayChange(int64_t newDay) {
  days.push_back(curDay);
  int64_t prev = curDay.day;
  applySwaps(prev);
  curDay = DaySample();
  curDay.day = newDay;
  curDay.balance = balance;
  curDay.equity = equity;
  curDay.minEquity = equity;
  curDay.maxEquity = equity;
}

void Terminal::applySwaps(int64_t prevDay) {
  if (cfg.sym.swapLong == 0 && cfg.sym.swapShort == 0) return;
  int dow = (int)((prevDay + 4) % 7);
  if (dow == 0 || dow == 6) return;  // no rollover charged for weekend days
  int mult = dow == cfg.sym.swapRollover3Days ? 3 : 1;
  for (Position& p : positions) {
    double s = (p.type == POSITION_TYPE_BUY ? cfg.sym.swapLong : cfg.sym.swapShort) * p.volume * mult;
    p.swap = round2(p.swap + s);
  }
}

void Terminal::finalizeDays() {
  if (haveDay) {
    days.push_back(curDay);
    haveDay = false;
  }
}

void Terminal::updateEquity() {
  double fl = 0;
  const double cs = cfg.sym.contractSize;
  for (Position& p : positions) {
    double close = p.type == POSITION_TYPE_BUY ? cur.bid : cur.ask;
    p.priceCurrent = close;
    double d = p.type == POSITION_TYPE_BUY ? close - p.priceOpen : p.priceOpen - close;
    p.profit = round2(toAccount(d * p.volume * cs));
    fl += p.profit + p.swap;
  }
  equity = balance + credit + fl;
}

void Terminal::trackDrawdown() {
  if (equity > peakEquity) peakEquity = equity;
  double dd = peakEquity - equity;
  double ddPct = peakEquity > 0 ? dd / peakEquity * 100.0 : 0.0;
  if (dd > maxDDMoney) {
    maxDDMoney = dd;
    ddPctAtMaxMoney = ddPct;
  }
  if (ddPct > maxDDPct) {
    maxDDPct = ddPct;
    ddMoneyAtMaxPct = dd;
  }
  if (equity < minEquity) minEquity = equity;
  if (balance > peakBalance) peakBalance = balance;
  double bdd = peakBalance - balance;
  if (bdd > maxBalDDMoney) maxBalDDMoney = bdd;
  double bddp = peakBalance > 0 ? bdd / peakBalance * 100.0 : 0;
  if (bddp > maxBalDDPct) maxBalDDPct = bddp;
  if (haveDay) {
    curDay.balance = balance;
    curDay.equity = equity;
    if (equity < curDay.minEquity) curDay.minEquity = equity;
    if (equity > curDay.maxEquity) curDay.maxEquity = equity;
  }
}

// ------------------------------------------------------------------------------------
void Terminal::logLine(const std::string& text) {
  printCount++;
  int64_t ms = nowMsc;
  int64_t sec = floorDiv(ms, 1000);
  char ts[48];
  std::string t = FormatServerTime(sec, true);
  snprintf(ts, sizeof ts, "%s.%03d", t.c_str(), (int)(ms - sec * 1000));
  if (log) {
    fputs(ts, log);
    fputc('\t', log);
    fwrite(text.data(), 1, text.size(), log);
    fputc('\n', log);
  }
  if (cfg.echo) {
    printf("%s  %s\n", ts, text.c_str());
  }
}
void Terminal::sysLog(const std::string& text) { logLine("[mt5sim] " + text); }

// ------------------------------------------------------------------------------------
template <class F>
bool Terminal::runEa(const char* what, F&& f) {
  if (!ea) return false;
  unsigned saved = _mm_getcsr();
  g_fnDepth = 0;
  bool ok = true;
  Terminal* prev = g_T;
  g_T = this;
  {
    FnScope top(what, 0);
    g_trapsActive = true;
    _mm_setcsr((saved & ~0x3Fu) & ~(0x80u | 0x200u));  // unmask invalid (IM) and zero-divide (ZM)
    try {
      f();
    } catch (const EaFatalError& e) {
      ok = false;
      g_trapsActive = false;
      _mm_setcsr(0x1F80);
      onCrash(e);
    }
    g_trapsActive = false;
    _mm_setcsr((saved & ~0x3Fu) | 0x1F80u);
  }
  g_fnDepth = 0;
  g_T = prev ? prev : this;
  return ok;
}

void Terminal::onCrash(const EaFatalError& e) {
  eaCrashed = true;
  crashMsg = e.msg;
  logLine(std::string("critical error: ") + e.msg);
  logLine("expert removed because of a critical runtime error (MQL5 behaviour emulated)");
  fprintf(stderr, "mt5sim: EA CRITICAL ERROR (%s): %s\n", e.kind, e.msg);
  // MQL5 unloads the program immediately; OnDeinit is not called.
  if (ea) {
    ExpertBase* x = ea;
    ea = nullptr;
    eaAlive = false;
    delete x;
  }
  timerPeriodMs = 0;
  fs.closeAll();
}

bool Terminal::startEA() {
  if (ea) stopEA(REASON_CLOSE);
  eaCrashed = false;
  g_T = this;
  g_inputs.seenThisConstruction.clear();
  // construction runs member initialisers of the EA (globals) -> EA context
  {
    unsigned saved = _mm_getcsr();
    g_trapsActive = true;
    _mm_setcsr((saved & ~0x3Fu) & ~(0x80u | 0x200u));
    FnScope top("<global initialisation>", 0);
    try {
      ea = mt5sim_create_expert();
    } catch (const EaFatalError& e) {
      g_trapsActive = false;
      _mm_setcsr(0x1F80);
      eaCrashed = true;
      crashMsg = e.msg;
      logLine(std::string("critical error during global initialisation: ") + e.msg);
      fprintf(stderr, "mt5sim: EA CRITICAL ERROR: %s\n", e.msg);
      ea = nullptr;
    }
    g_trapsActive = false;
    _mm_setcsr((saved & ~0x3Fu) | 0x1F80u);
    g_fnDepth = 0;
  }
  if (!ea) return false;
  eaAlive = true;
  timerPeriodMs = 0;
  initResult = INIT_FAILED;
  logLine("expert " + std::string(mt5sim_ea_meta().sourceFile) + " (" + cfg.sym.name + ",M5) loaded successfully");
  bool ok = runEa("OnInit", [&] { initResult = ea->OnInit(); });
  if (!ok) return false;
  if (initResult != INIT_SUCCEEDED) {
    logLine("initialization failed (" + std::to_string(initResult) + ")");
    runEa("OnDeinit", [&] { ea->OnDeinit(REASON_INITFAILED); });
    if (ea) {
      delete ea;
      ea = nullptr;
    }
    eaAlive = false;
    timerPeriodMs = 0;
    fs.closeAll();
    return false;
  }
  return true;
}

void Terminal::stopEA(int reason, bool callDeinit) {
  if (!ea) {
    eaAlive = false;
    return;
  }
  if (callDeinit && eaAlive) runEa("OnDeinit", [&] { ea->OnDeinit(reason); });
  if (ea) {
    delete ea;
    ea = nullptr;
  }
  eaAlive = false;
  timerPeriodMs = 0;
  posSelected = false;
  selDeals.clear();
  selOrders.clear();
  fs.closeAll();
  logLine("expert removed (reason " + std::to_string(reason) + ")");
}

double Terminal::runOnTester() {
  onTesterValue = 0;
  if (!ea || !eaAlive) return 0;
  runEa("OnTester", [&] { onTesterValue = ea->OnTester(); });
  onTesterCalled = true;
  return onTesterValue;
}

// ------------------------------------------------------------------------------------
void Terminal::warmupUntil(int64_t msc) {
  while (idx < endIdx && store.at(idx).msc < msc) {
    double bid, ask;
    tickAt(idx, bid, ask);
    applyTick(store.at(idx).msc, bid, ask);
    idx++;
  }
  updateEquity();
  // start the daily equity record
  curDay = DaySample();
  curDay.day = floorDiv(floorDiv(nowMsc, 1000), 86400);
  curDay.balance = balance;
  curDay.equity = equity;
  curDay.minEquity = curDay.maxEquity = equity;
  haveDay = true;
}

void Terminal::processDueFaults() {
  for (Fault& f : cfg.faults) {
    if (f.kind == Fault::FOREIGN && !f.done && nowMsc >= f.fromMsc) {
      f.done = true;
      if (!openManualPosition(f.type, f.volume, f.sl, f.tp, f.magic, f.comment))
        sysLog("fault foreign: manual position could not be opened");
    }
  }
}

void Terminal::fireTimersUntil(int64_t msc) {
  // timer events due at or before msc (the clock advances to each timer time)
  while (eaAlive && timerPeriodMs > 0 && nextTimerMsc <= msc) {
    int64_t tt = nextTimerMsc;
    nextTimerMsc += timerPeriodMs;
    if (tt < nowMsc) {
      // missed while busy: like MT5, a timer event is not queued more than once
      if (nextTimerMsc < nowMsc) nextTimerMsc = nowMsc + timerPeriodMs - (nowMsc - tt) % timerPeriodMs;
      continue;
    }
    timerNowMsc = tt;
    nowMsc = tt;
    runEa("OnTimer", [&] { ea->OnTimer(); });
    timerNowMsc = 0;
    updateEquity();
    trackDrawdown();
  }
}

void Terminal::advanceTime(int64_t msc) {
  fireTimersUntil(msc);
  if (msc > nowMsc) nowMsc = msc;
}

bool Terminal::step() {
  if (idx >= endIdx) return false;
  const TickRec& rec = store.at(idx);
  const int64_t msc = rec.msc;
  if (eaAlive && timerPeriodMs > 0) fireTimersUntil(msc);
  double bid, ask;
  tickAt(idx, bid, ask);
  applyTick(msc, bid, ask);
  idx++;
  ticksProcessed++;
  processDueFaults();
  if (!positions.empty()) {
    checkStops();
    updateEquity();
    checkStopOut();
  } else {
    equity = balance + credit;
  }
  if (eaAlive) {
    ticksWithEa++;
    runEa("OnTick", [&] { ea->OnTick(); });
    if (!positions.empty()) updateEquity();
  }
  trackDrawdown();
  if (afterTick) afterTick(*this);
  return true;
}

// ------------------------------------------------------------------------------------
// broker: SL/TP execution (before OnTick), stop out
void Terminal::checkStops() {
  const double eps = cfg.sym.point * 1e-3;
  for (size_t i = 0; i < positions.size();) {
    Position& p = positions[i];
    bool closed = false;
    char cm[64];
    if (p.type == POSITION_TYPE_BUY) {
      if (p.sl > 0 && cur.bid <= p.sl + eps) {
        double px = normalizePrice(cur.bid - cfg.slSlippage);
        snprintf(cm, sizeof cm, "[sl %.*f]", cfg.sym.digits, p.sl);
        closePosition(i, px, p.volume, DEAL_REASON_SL, ORDER_REASON_SL, p.magic, cm, 0);
        closed = true;
      } else if (p.tp > 0 && cur.bid >= p.tp - eps) {
        snprintf(cm, sizeof cm, "[tp %.*f]", cfg.sym.digits, p.tp);
        closePosition(i, cur.bid, p.volume, DEAL_REASON_TP, ORDER_REASON_TP, p.magic, cm, 0);
        closed = true;
      }
    } else {
      if (p.sl > 0 && cur.ask >= p.sl - eps) {
        double px = normalizePrice(cur.ask + cfg.slSlippage);
        snprintf(cm, sizeof cm, "[sl %.*f]", cfg.sym.digits, p.sl);
        closePosition(i, px, p.volume, DEAL_REASON_SL, ORDER_REASON_SL, p.magic, cm, 0);
        closed = true;
      } else if (p.tp > 0 && cur.ask <= p.tp + eps) {
        snprintf(cm, sizeof cm, "[tp %.*f]", cfg.sym.digits, p.tp);
        closePosition(i, cur.ask, p.volume, DEAL_REASON_TP, ORDER_REASON_TP, p.magic, cm, 0);
        closed = true;
      }
    }
    if (!closed) i++;
  }
}

void Terminal::checkStopOut() {
  for (int guard = 0; guard < 1000 && !positions.empty(); guard++) {
    double m = margin();
    if (m <= 0) return;
    double level = equity / m * 100.0;
    if (level > cfg.acc.stopOutLevel) return;
    // close the position with the largest loss
    size_t worst = 0;
    for (size_t i = 1; i < positions.size(); i++)
      if (positions[i].profit < positions[worst].profit) worst = i;
    Position& p = positions[worst];
    double px = p.type == POSITION_TYPE_BUY ? cur.bid : cur.ask;
    char cm[64];
    snprintf(cm, sizeof cm, "so %.1f%%/%.2f/%.2f", level, equity, m);
    sysLog(std::string("stop out: ") + cm);
    closePosition(worst, px, p.volume, DEAL_REASON_SO, ORDER_REASON_SO, p.magic, cm, 0);
    updateEquity();
  }
}

void Terminal::recordTradeClose(const Position& p, double closePrice, double volume, int64_t msc, double profit,
                                double commission, double swap, int reason) {
  TradeRecord t;
  t.positionId = p.identifier;
  t.type = p.type;
  t.magic = p.magic;
  t.volume = volume;
  t.openMsc = p.timeMsc;
  t.closeMsc = msc;
  t.openPrice = p.priceOpen;
  t.closePrice = closePrice;
  t.slInitial = p.slInitial;
  t.tpInitial = p.tpInitial;
  t.profit = profit;
  t.commission = commission;
  t.swap = swap;
  t.closeReason = reason;
  t.equityAtOpen = p.equityAtOpen;
  t.comment = p.comment;
  trades.push_back(t);
}

void Terminal::closePosition(size_t pi, double price, double volume, int dealReason, int orderReason, long magic,
                             const std::string& comment, ulong orderTicket) {
  Position p = positions[pi];
  const bool buy = p.type == POSITION_TYPE_BUY;
  if (volume > p.volume) volume = p.volume;
  if (orderTicket == 0) {
    HistOrder o;
    o.ticket = nextOrderTicket++;
    o.type = buy ? ORDER_TYPE_SELL : ORDER_TYPE_BUY;
    o.state = ORDER_STATE_FILLED;
    o.reason = orderReason;
    o.filling = ORDER_FILLING_FOK;
    o.volInitial = volume;
    o.volCurrent = 0;
    o.priceOpen = price;
    o.priceCurrent = price;
    o.setupMsc = o.doneMsc = nowMsc;
    o.magic = magic;
    o.positionId = p.identifier;
    o.comment = comment;
    orderIndex[o.ticket] = orders.size();
    orders.push_back(o);
    orderTicket = o.ticket;
  }
  double d = buy ? price - p.priceOpen : p.priceOpen - price;
  double profit = round2(toAccount(d * volume * cfg.sym.contractSize));
  double commission = -round2(volume * cfg.acc.commissionPerLot * 0.5);
  double share = p.volume > 0 ? volume / p.volume : 1.0;
  double swap = round2(p.swap * share);
  Deal dl;
  dl.ticket = nextDealTicket++;
  dl.order = orderTicket;
  dl.msc = nowMsc;
  dl.type = buy ? DEAL_TYPE_SELL : DEAL_TYPE_BUY;
  dl.entry = DEAL_ENTRY_OUT;
  dl.reason = dealReason;
  dl.magic = magic;
  dl.positionId = p.identifier;
  dl.volume = volume;
  dl.price = price;
  dl.profit = profit;
  dl.commission = commission;
  dl.swap = swap;
  dl.sl = p.sl;
  dl.tp = p.tp;
  dl.comment = comment;
  dl.symbol = cfg.sym.name;
  dl.equityBefore = equity;
  balance += profit + commission + swap;
  dl.balanceAfter = balance;
  commissionSum += commission;
  swapSum += swap;
  dealIndex[dl.ticket] = deals.size();
  deals.push_back(dl);
  // entry commission share for the trade record
  double entryCommShare = p.volumeMax > 0 ? p.commission * (volume / p.volumeMax) : 0.0;
  recordTradeClose(p, price, volume, nowMsc, profit, commission + entryCommShare, swap, dealReason);
  Position& live = positions[pi];
  live.volume = std::round((live.volume - volume) * 1e8) / 1e8;
  live.swap = round2(live.swap - swap);
  if (live.volume <= 1e-9) positions.erase(positions.begin() + (long)pi);
}

bool Terminal::openManualPosition(int type, double volume, double sl, double tp, long magic,
                                  const std::string& comment) {
  MqlTradeRequest rq;
  rq.action = TRADE_ACTION_DEAL;
  rq.symbol = cfg.sym.name.c_str();
  rq.type = type == 0 ? ORDER_TYPE_BUY : ORDER_TYPE_SELL;
  rq.volume = volume;
  rq.sl = sl;
  rq.tp = tp;
  rq.magic = (ulong)magic;
  rq.comment = comment.c_str();
  rq.type_filling = ORDER_FILLING_FOK;
  MqlTradeResult res;
  uint32_t rc = doDeal(rq, res, false);
  sysLog("manual (client) order " + std::string(type == 0 ? "buy " : "sell ") + std::to_string(volume) +
         " retcode " + std::to_string(rc));
  updateEquity();
  return rc == TRADE_RETCODE_DONE;
}

void Terminal::closeAllAtEnd(const char* comment) {
  while (!positions.empty()) {
    Position& p = positions.back();
    double px = p.type == POSITION_TYPE_BUY ? cur.bid : cur.ask;
    closePosition(positions.size() - 1, px, p.volume, DEAL_REASON_CLIENT, ORDER_REASON_CLIENT, p.magic, comment, 0);
  }
  updateEquity();
  trackDrawdown();
}

// ------------------------------------------------------------------------------------
// OrderSend
static bool volumeStepOk(double v, double step) {
  if (step <= 0) return true;
  double q = v / step;
  return std::fabs(q - std::round(q)) < 1e-6;
}

uint32_t Terminal::orderSend(const MqlTradeRequest& rq, MqlTradeResult& res, bool fromEa) {
  res = MqlTradeResult();
  res.bid = cur.bid;
  res.ask = cur.ask;
  uint32_t rc;
  if (fromEa && autoTradingOffNow()) {
    rc = TRADE_RETCODE_CLIENT_DISABLES_AT;
    res.comment = "AutoTrading disabled by client";
  } else if (!rq.symbol.s.empty() && rq.symbol.s != cfg.sym.name) {
    rc = TRADE_RETCODE_INVALID;
    res.comment = "Invalid request (unknown symbol)";
  } else if (!haveTick) {
    rc = TRADE_RETCODE_PRICE_OFF;
    res.comment = "No prices";
  } else if (rq.action == TRADE_ACTION_DEAL) {
    rc = doDeal(rq, res, fromEa);
  } else if (rq.action == TRADE_ACTION_SLTP) {
    rc = doSltp(rq, res);
  } else {
    rc = TRADE_RETCODE_INVALID;
    res.comment = "Unsupported trade action in mt5sim";
  }
  res.retcode = rc;
  if (res.comment.s.empty()) {
    if (rc == TRADE_RETCODE_DONE)
      res.comment = "Request executed";
    else
      res.comment = ("Rejected (" + std::to_string(rc) + ")").c_str();
  }
  updateEquity();
  return rc;
}

uint32_t Terminal::doDeal(const MqlTradeRequest& rq, MqlTradeResult& res, bool fromEa) {
  const SymbolSpec& s = cfg.sym;
  const double bid = cur.bid, ask = cur.ask;
  if (rq.type != ORDER_TYPE_BUY && rq.type != ORDER_TYPE_SELL) {
    res.comment = "Invalid request (only market orders are supported)";
    return TRADE_RETCODE_INVALID;
  }
  if (tradeDisabledNow()) return TRADE_RETCODE_TRADE_DISABLED;
  if (!inSession(cur.time)) return TRADE_RETCODE_MARKET_CLOSED;
  const double v = rq.volume;
  if (!(v > 0) || v < s.volMin - 1e-9 || v > s.volMax + 1e-9 || !volumeStepOk(v, s.volStep))
    return TRADE_RETCODE_INVALID_VOLUME;
  bool fillOk = (rq.type_filling == ORDER_FILLING_FOK && (s.fillingFlags & SYMBOL_FILLING_FOK)) ||
                (rq.type_filling == ORDER_FILLING_IOC && (s.fillingFlags & SYMBOL_FILLING_IOC)) ||
                (rq.type_filling == ORDER_FILLING_RETURN && cfg.allowReturnFilling);
  if (!fillOk) return TRADE_RETCODE_INVALID_FILL;
  if (s.exeMode == SYMBOL_TRADE_EXECUTION_INSTANT && rq.price > 0) {
    double ref = rq.type == ORDER_TYPE_BUY ? ask : bid;
    if (std::fabs(rq.price - ref) > rq.deviation * s.point + 1e-9) {
      res.price = ref;
      return TRADE_RETCODE_REQUOTE;
    }
  }
  const bool buy = rq.type == ORDER_TYPE_BUY;
  const int reqPosType = buy ? POSITION_TYPE_BUY : POSITION_TYPE_SELL;
  // target position
  long target = -1;
  if (cfg.acc.hedging) {
    if (rq.position != 0) {
      for (size_t i = 0; i < positions.size(); i++)
        if (positions[i].ticket == rq.position) target = (long)i;
      if (target < 0) return TRADE_RETCODE_POSITION_CLOSED;
      if (positions[(size_t)target].type == reqPosType) {
        res.comment = "Invalid request (close order must be opposite to the position)";
        return TRADE_RETCODE_INVALID;
      }
      if (v > positions[(size_t)target].volume + 1e-9) return TRADE_RETCODE_INVALID_CLOSE_VOLUME;
    }
  } else {
    if (!positions.empty()) target = 0;
    if (rq.position != 0 && (target < 0 || positions[(size_t)target].ticket != rq.position))
      return TRADE_RETCODE_POSITION_CLOSED;
  }
  // how much of the request opens new exposure
  double openVol = v;
  if (target >= 0) {
    const Position& p = positions[(size_t)target];
    if (p.type != reqPosType) openVol = cfg.acc.hedging ? 0.0 : std::max(0.0, v - p.volume);
  }
  openVol = std::round(openVol * 1e8) / 1e8;
  const bool opening = openVol > 1e-9;
  if (target >= 0 && cfg.freezeBlocksClose && positions[(size_t)target].type != reqPosType) {
    // optional broker rule: a position whose SL/TP lies inside the freeze level cannot be closed
    const Position& p = positions[(size_t)target];
    const int freeze = currentFreeze();
    if (freeze > 0) {
      const double fz = freeze * s.point + s.point * 1e-3;
      bool frozen = p.type == POSITION_TYPE_BUY ? ((p.sl > 0 && bid - p.sl <= fz) || (p.tp > 0 && p.tp - bid <= fz))
                                                 : ((p.sl > 0 && p.sl - ask <= fz) || (p.tp > 0 && ask - p.tp <= fz));
      if (frozen) return TRADE_RETCODE_FROZEN;
    }
  }
  if (opening) {
    if (s.tradeMode == SYMBOL_TRADE_MODE_CLOSEONLY) return TRADE_RETCODE_CLOSE_ONLY;
    if (s.tradeMode == SYMBOL_TRADE_MODE_LONGONLY && !buy) return TRADE_RETCODE_LONG_ONLY;
    if (s.tradeMode == SYMBOL_TRADE_MODE_SHORTONLY && buy) return TRADE_RETCODE_SHORT_ONLY;
    // stops of the new exposure
    const int stops = currentStops();
    const double minD = stops * s.point - 1e-9;
    if ((rq.sl > 0 && !isNormalized(rq.sl)) || (rq.tp > 0 && !isNormalized(rq.tp))) return TRADE_RETCODE_INVALID_STOPS;
    if (rq.sl < 0 || rq.tp < 0) return TRADE_RETCODE_INVALID_STOPS;
    if (buy) {
      if (rq.sl > 0 && !(rq.sl < bid && bid - rq.sl >= minD)) return TRADE_RETCODE_INVALID_STOPS;
      if (rq.tp > 0 && !(rq.tp > bid && rq.tp - bid >= minD)) return TRADE_RETCODE_INVALID_STOPS;
    } else {
      if (rq.sl > 0 && !(rq.sl > ask && rq.sl - ask >= minD)) return TRADE_RETCODE_INVALID_STOPS;
      if (rq.tp > 0 && !(rq.tp < ask && ask - rq.tp >= minD)) return TRADE_RETCODE_INVALID_STOPS;
    }
    // volume limit (total volume of positions in one direction)
    if (s.volLimit > 0) {
      double tot = openVol;
      for (const Position& p : positions)
        if (p.type == reqPosType) tot += p.volume;
      if (tot > s.volLimit + 1e-9) return TRADE_RETCODE_LIMIT_VOLUME;
    }
    // margin
    double px = buy ? ask : bid;
    double need = toAccount(openVol * s.contractSize * px / std::max(1, cfg.acc.leverage));
    double freeM = equity - margin();
    double comm = v * cfg.acc.commissionPerLot * 0.5;
    if (need > freeM - comm + 1e-9) return TRADE_RETCODE_NO_MONEY;
  }
  // injected server-side rejections
  for (Fault& f : cfg.faults) {
    if ((f.kind == Fault::REQUOTE || f.kind == Fault::DEAL_REJECT) && f.activeAt(nowMsc) && randU() < f.prob) {
      f.used++;
      uint32_t rc = f.retcodes.empty() ? TRADE_RETCODE_REQUOTE : f.retcodes[f.cycle++ % f.retcodes.size()];
      res.price = buy ? ask : bid;
      sysLog("fault injection: market order rejected with " + std::to_string(rc));
      return rc;
    }
  }
  // ---- execute
  double price = normalizePrice(buy ? ask + cfg.slippage : bid - cfg.slippage);
  HistOrder o;
  o.ticket = nextOrderTicket++;
  o.type = rq.type;
  o.state = ORDER_STATE_FILLED;
  o.reason = fromEa ? ORDER_REASON_EXPERT : ORDER_REASON_CLIENT;
  o.filling = rq.type_filling;
  o.typeTime = rq.type_time;
  o.volInitial = v;
  o.volCurrent = 0;
  o.priceOpen = price;
  o.priceCurrent = price;
  o.sl = rq.sl;
  o.tp = rq.tp;
  o.setupMsc = o.doneMsc = nowMsc;
  o.magic = (long)rq.magic;
  o.comment = rq.comment.s.substr(0, 31);
  const int dealReason = fromEa ? DEAL_REASON_EXPERT : DEAL_REASON_CLIENT;
  ulong dealTicket = 0;

  auto addInDeal = [&](double vol, int entry, long posId) {
    Deal dl;
    dl.ticket = nextDealTicket++;
    dl.order = o.ticket;
    dl.msc = nowMsc;
    dl.type = buy ? DEAL_TYPE_BUY : DEAL_TYPE_SELL;
    dl.entry = entry;
    dl.reason = dealReason;
    dl.magic = (long)rq.magic;
    dl.positionId = posId;
    dl.volume = vol;
    dl.price = price;
    dl.commission = -round2(vol * cfg.acc.commissionPerLot * 0.5);
    dl.sl = rq.sl;
    dl.tp = rq.tp;
    dl.comment = o.comment;
    dl.symbol = s.name;
    dl.equityBefore = equity;
    balance += dl.commission;
    commissionSum += dl.commission;
    dl.balanceAfter = balance;
    dealIndex[dl.ticket] = deals.size();
    deals.push_back(dl);
    return dl;
  };
  auto newPosition = [&](double vol, long identifier) {
    Position p;
    p.ticket = (ulong)identifier;
    p.identifier = identifier;
    p.type = reqPosType;
    p.volume = vol;
    p.volumeMax = vol;
    p.priceOpen = price;
    p.sl = rq.sl;
    p.tp = rq.tp;
    p.slInitial = rq.sl;
    p.tpInitial = rq.tp;
    p.timeMsc = p.timeUpdateMsc = nowMsc;
    p.magic = (long)rq.magic;
    p.comment = o.comment;
    p.reason = fromEa ? POSITION_REASON_EXPERT : POSITION_REASON_CLIENT;
    p.priceCurrent = buy ? bid : ask;
    p.equityAtOpen = equity;
    return p;
  };

  orderIndex[o.ticket] = orders.size();
  orders.push_back(o);
  size_t oi = orders.size() - 1;

  if (target < 0) {
    Deal dl = addInDeal(v, DEAL_ENTRY_IN, (long)o.ticket);
    Position p = newPosition(v, (long)o.ticket);
    p.commission = dl.commission;
    positions.push_back(p);
    orders[oi].positionId = (long)o.ticket;
    dealTicket = dl.ticket;
  } else {
    Position& p = positions[(size_t)target];
    orders[oi].positionId = p.identifier;
    if (p.type == reqPosType) {
      // netting: increase
      Deal dl = addInDeal(v, DEAL_ENTRY_IN, p.identifier);
      double nv = p.volume + v;
      p.priceOpen = (p.priceOpen * p.volume + price * v) / nv;
      p.volume = std::round(nv * 1e8) / 1e8;
      p.volumeMax += v;
      p.commission += dl.commission;
      if (rq.sl > 0) p.sl = rq.sl;
      if (rq.tp > 0) p.tp = rq.tp;
      p.timeUpdateMsc = nowMsc;
      dealTicket = dl.ticket;
    } else if (!opening) {
      // close / partial close (hedging by ticket, or netting reduce/close)
      size_t before = deals.size();
      closePosition((size_t)target, price, v, dealReason, o.reason, (long)rq.magic, o.comment, o.ticket);
      dealTicket = deals[before].ticket;
    } else {
      // netting reversal: one INOUT deal
      long ident = p.identifier;
      double closeVol = p.volume;
      Position old = p;
      double d = old.type == POSITION_TYPE_BUY ? price - old.priceOpen : old.priceOpen - price;
      double profit = round2(toAccount(d * closeVol * s.contractSize));
      Deal dl;
      dl.ticket = nextDealTicket++;
      dl.order = o.ticket;
      dl.msc = nowMsc;
      dl.type = buy ? DEAL_TYPE_BUY : DEAL_TYPE_SELL;
      dl.entry = DEAL_ENTRY_INOUT;
      dl.reason = dealReason;
      dl.magic = (long)rq.magic;
      dl.positionId = ident;
      dl.volume = v;
      dl.price = price;
      dl.profit = profit;
      dl.swap = old.swap;
      dl.commission = -round2(v * cfg.acc.commissionPerLot * 0.5);
      dl.comment = o.comment;
      dl.symbol = s.name;
      dl.equityBefore = equity;
      balance += dl.profit + dl.commission + dl.swap;
      commissionSum += dl.commission;
      swapSum += dl.swap;
      dl.balanceAfter = balance;
      dealIndex[dl.ticket] = deals.size();
      deals.push_back(dl);
      double closeShareComm = -round2(closeVol * cfg.acc.commissionPerLot * 0.5);
      double entryShare = old.volumeMax > 0 ? old.commission * (closeVol / old.volumeMax) : 0;
      recordTradeClose(old, price, closeVol, nowMsc, profit, closeShareComm + entryShare, old.swap, dealReason);
      Position np = newPosition(openVol, ident);
      np.ticket = old.ticket;
      np.commission = dl.commission - closeShareComm;
      positions[(size_t)target] = np;
      dealTicket = dl.ticket;
    }
  }
  res.deal = dealTicket;
  res.order = o.ticket;
  res.volume = v;
  res.price = price;
  res.bid = bid;
  res.ask = ask;
  return TRADE_RETCODE_DONE;
}

uint32_t Terminal::doSltp(const MqlTradeRequest& rq, MqlTradeResult& res) {
  const SymbolSpec& s = cfg.sym;
  long target = -1;
  if (rq.position != 0) {
    for (size_t i = 0; i < positions.size(); i++)
      if (positions[i].ticket == rq.position) target = (long)i;
  } else if (!cfg.acc.hedging) {
    if (!positions.empty()) target = 0;
  } else {
    res.comment = "Invalid request (position ticket required on hedging accounts)";
    return TRADE_RETCODE_INVALID;
  }
  if (target < 0) return TRADE_RETCODE_POSITION_CLOSED;
  if (tradeDisabledNow()) return TRADE_RETCODE_TRADE_DISABLED;
  if (!inSession(cur.time)) return TRADE_RETCODE_MARKET_CLOSED;
  Position& p = positions[(size_t)target];
  const double sl = rq.sl, tp = rq.tp;
  if (sl < 0 || tp < 0 || (sl > 0 && !isNormalized(sl)) || (tp > 0 && !isNormalized(tp)))
    return TRADE_RETCODE_INVALID_STOPS;
  const double eps = s.point * 1e-3;
  if (std::fabs(sl - p.sl) < eps && std::fabs(tp - p.tp) < eps) return TRADE_RETCODE_NO_CHANGES;
  for (Fault& f : cfg.faults) {
    if (f.kind == Fault::SLTP_REJECT && f.activeAt(nowMsc) && randU() < f.prob) {
      f.used++;
      uint32_t rc = f.retcodes.empty() ? TRADE_RETCODE_INVALID_STOPS : f.retcodes[f.cycle++ % f.retcodes.size()];
      if (f.apply) {
        p.sl = sl;
        p.tp = tp;
        p.timeUpdateMsc = nowMsc;
      }
      sysLog("fault injection: SLTP request for #" + std::to_string(p.ticket) + " rejected with " +
             std::to_string(rc) + (f.apply ? " (but applied)" : ""));
      return rc;
    }
  }
  const double bid = cur.bid, ask = cur.ask;
  const int freeze = currentFreeze();
  if (freeze > 0) {
    const double fz = freeze * s.point + eps;
    bool frozen;
    if (p.type == POSITION_TYPE_BUY)
      frozen = (p.sl > 0 && bid - p.sl <= fz) || (p.tp > 0 && p.tp - bid <= fz);
    else
      frozen = (p.sl > 0 && p.sl - ask <= fz) || (p.tp > 0 && ask - p.tp <= fz);
    if (frozen) return TRADE_RETCODE_FROZEN;
  }
  const double minD = currentStops() * s.point - 1e-9;
  if (p.type == POSITION_TYPE_BUY) {
    if (sl > 0 && !(sl < bid && bid - sl >= minD)) return TRADE_RETCODE_INVALID_STOPS;
    if (tp > 0 && !(tp > bid && tp - bid >= minD)) return TRADE_RETCODE_INVALID_STOPS;
  } else {
    if (sl > 0 && !(sl > ask && sl - ask >= minD)) return TRADE_RETCODE_INVALID_STOPS;
    if (tp > 0 && !(tp < ask && ask - tp >= minD)) return TRADE_RETCODE_INVALID_STOPS;
  }
  p.sl = sl;
  p.tp = tp;
  p.timeUpdateMsc = nowMsc;
  res.order = 0;
  res.deal = 0;
  res.volume = p.volume;
  res.price = 0;
  return TRADE_RETCODE_DONE;
}

// ------------------------------------------------------------------------------------
// fault spec parsing:  kind:key=value,key=value
bool ParseFault(const std::string& spec, Fault& f, std::string& err) {
  f = Fault();
  f.spec = spec;
  std::string kind = spec, rest;
  size_t c = spec.find(':');
  if (c != std::string::npos) {
    kind = spec.substr(0, c);
    rest = spec.substr(c + 1);
  }
  if (kind == "sltp_reject")
    f.kind = Fault::SLTP_REJECT;
  else if (kind == "deal_reject")
    f.kind = Fault::DEAL_REJECT;
  else if (kind == "requote") {
    f.kind = Fault::REQUOTE;
    f.retcodes.push_back(TRADE_RETCODE_REQUOTE);
  } else if (kind == "trade_disabled")
    f.kind = Fault::TRADE_DISABLED;
  else if (kind == "autotrading_off")
    f.kind = Fault::AUTOTRADING_OFF;
  else if (kind == "freeze")
    f.kind = Fault::FREEZE_LEVEL;
  else if (kind == "stops")
    f.kind = Fault::STOPS_LEVEL;
  else if (kind == "foreign")
    f.kind = Fault::FOREIGN;
  else {
    err = "unknown fault kind '" + kind +
          "' (sltp_reject|deal_reject|requote|trade_disabled|autotrading_off|freeze|stops|foreign)";
    return false;
  }
  std::stringstream ss(rest);
  std::string kv;
  bool customRet = false;
  while (std::getline(ss, kv, ',')) {
    if (kv.empty()) continue;
    size_t e = kv.find('=');
    if (e == std::string::npos) {
      err = "fault '" + spec + "': expected key=value, got '" + kv + "'";
      return false;
    }
    std::string k = kv.substr(0, e), v = kv.substr(e + 1);
    int64_t t;
    if (k == "from" || k == "at") {
      if (!ParseServerTime(v, t)) {
        err = "fault: bad time '" + v + "'";
        return false;
      }
      f.fromMsc = t * 1000;
    } else if (k == "to") {
      if (!ParseServerTime(v, t)) {
        err = "fault: bad time '" + v + "'";
        return false;
      }
      f.toMsc = t * 1000;
    } else if (k == "count")
      f.count = atol(v.c_str());
    else if (k == "prob")
      f.prob = atof(v.c_str());
    else if (k == "retcode" || k == "retcodes") {
      if (!customRet) f.retcodes.clear();
      customRet = true;
      std::stringstream rs(v);
      std::string r;
      while (std::getline(rs, r, '/')) f.retcodes.push_back((unsigned)atoi(r.c_str()));
    } else if (k == "apply")
      f.apply = atoi(v.c_str()) != 0;
    else if (k == "level")
      f.level = atoi(v.c_str());
    else if (k == "type")
      f.type = (v == "sell" || v == "1") ? 1 : 0;
    else if (k == "volume")
      f.volume = atof(v.c_str());
    else if (k == "sl")
      f.sl = atof(v.c_str());
    else if (k == "tp")
      f.tp = atof(v.c_str());
    else if (k == "magic")
      f.magic = atol(v.c_str());
    else if (k == "comment")
      f.comment = v;
    else {
      err = "fault '" + spec + "': unknown key '" + k + "'";
      return false;
    }
  }
  if (f.kind == Fault::FOREIGN && f.fromMsc == INT64_MIN) f.fromMsc = 0;
  return true;
}

}  // namespace mt5sim
