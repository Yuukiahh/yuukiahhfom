// api.cpp - MQL5 API shims bound to the current simulated terminal (g_T).
#include <time.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>

#include "mt5sim_core.h"

namespace mt5sim {

InputRegistry g_inputs;

// ------------------------------------------------------------------------------------
// enum / struct registries
namespace {
struct EnumReg {
  std::map<std::string, std::vector<std::pair<std::string, long> > > byEnum;
};
EnumReg& enumReg() {
  static EnumReg r;
  return r;
}
std::map<std::string, size_t>& structReg() {
  static std::map<std::string, size_t> m;
  return m;
}
void addEnum(const char* e, const char* n, long v) { enumReg().byEnum[e].push_back(std::make_pair(std::string(n), v)); }
void registerBuiltinEnums() {
  static bool done = false;
  if (done) return;
  done = true;
  using namespace api;
  const std::pair<const char*, long> tf[] = {
      {"PERIOD_CURRENT", PERIOD_CURRENT}, {"PERIOD_M1", PERIOD_M1},   {"PERIOD_M2", PERIOD_M2},
      {"PERIOD_M3", PERIOD_M3},           {"PERIOD_M4", PERIOD_M4},   {"PERIOD_M5", PERIOD_M5},
      {"PERIOD_M6", PERIOD_M6},           {"PERIOD_M10", PERIOD_M10}, {"PERIOD_M12", PERIOD_M12},
      {"PERIOD_M15", PERIOD_M15},         {"PERIOD_M20", PERIOD_M20}, {"PERIOD_M30", PERIOD_M30},
      {"PERIOD_H1", PERIOD_H1},           {"PERIOD_H2", PERIOD_H2},   {"PERIOD_H3", PERIOD_H3},
      {"PERIOD_H4", PERIOD_H4},           {"PERIOD_H6", PERIOD_H6},   {"PERIOD_H8", PERIOD_H8},
      {"PERIOD_H12", PERIOD_H12},         {"PERIOD_D1", PERIOD_D1},   {"PERIOD_W1", PERIOD_W1},
      {"PERIOD_MN1", PERIOD_MN1}};
  for (auto& p : tf) addEnum("ENUM_TIMEFRAMES", p.first, p.second);
  const char* dow[] = {"SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY"};
  for (int i = 0; i < 7; i++) addEnum("ENUM_DAY_OF_WEEK", dow[i], i);
  addEnum("ENUM_ORDER_TYPE_FILLING", "ORDER_FILLING_FOK", 0);
  addEnum("ENUM_ORDER_TYPE_FILLING", "ORDER_FILLING_IOC", 1);
  addEnum("ENUM_ORDER_TYPE_FILLING", "ORDER_FILLING_RETURN", 2);
}
}  // namespace

void RegisterEaMeta() {
  registerBuiltinEnums();
  static bool done = false;
  if (done) return;
  done = true;
  const EaMeta& m = mt5sim_ea_meta();
  for (const EnumEntry* e = m.enums; e && e->enumName; e++) addEnum(e->enumName, e->valueName, e->value);
  for (const StructSizeEntry* s = m.structs; s && s->name; s++) structReg()[s->name] = s->size;
}
size_t EaStructSize(const std::string& name) {
  auto it = structReg().find(name);
  return it == structReg().end() ? 0 : it->second;
}

bool EnumValueByName(const char* enumTypeName, const std::string& valueName, long& out) {
  registerBuiltinEnums();
  for (auto& kv : enumReg().byEnum) {
    if (enumTypeName && *enumTypeName && kv.first != enumTypeName) continue;
    for (auto& p : kv.second)
      if (p.first == valueName) {
        out = p.second;
        return true;
      }
  }
  return false;
}
bool EnumValueValid(const char* enumTypeName, long value) {
  registerBuiltinEnums();
  if (!enumTypeName || !*enumTypeName) return true;
  auto it = enumReg().byEnum.find(enumTypeName);
  if (it == enumReg().byEnum.end()) return true;  // unknown enum type: cannot validate
  for (auto& p : it->second)
    if (p.second == value) return true;
  return false;
}
std::string EnumNameByValue(const char* enumTypeName, long value) {
  registerBuiltinEnums();
  if (!enumTypeName || !*enumTypeName) return "";
  auto it = enumReg().byEnum.find(enumTypeName);
  if (it == enumReg().byEnum.end()) return "";
  for (auto& p : it->second)
    if (p.second == value) return p.first;
  return "";
}

// ------------------------------------------------------------------------------------
// inputs
bool InputLookup(const char* name, const char* typeName, const char* label, const std::string& defaultText,
                 std::string& overrideText) {
  auto it = g_inputs.index.find(name);
  if (it == g_inputs.index.end()) {
    InputInfo ii;
    ii.name = name;
    ii.type = typeName ? typeName : "";
    ii.label = label ? label : "";
    ii.def = defaultText;
    g_inputs.index[name] = g_inputs.list.size();
    g_inputs.list.push_back(ii);
  }
  g_inputs.seenThisConstruction.insert(name);
  auto o = g_inputs.overrides.find(name);
  if (o != g_inputs.overrides.end()) {
    overrideText = o->second;
    return true;
  }
  return false;
}
void InputParseError(const char* name, const char* typeName, const std::string& text, const char* why) {
  fprintf(stderr, "mt5sim: invalid value for input %s (%s): '%s' - %s\n", name, typeName, text.c_str(), why);
  exit(2);
}
void InputRecordEffective(const char* name, const std::string& effectiveText) {
  auto it = g_inputs.index.find(name);
  if (it != g_inputs.index.end()) g_inputs.list[it->second].effective = effectiveText;
}
std::string InputRegistry::effective(const std::string& name) const {
  auto it = index.find(name);
  return it == index.end() ? "" : list[it->second].effective;
}
std::string FormatDatetimeInput(long long t) { return FormatServerTime(t, true); }
bool ParseDatetimeInput(const std::string& s, long long& out) {
  int64_t v = 0;
  if (!ParseServerTime(s, v)) return false;
  out = v;
  return true;
}
std::string FormatDoubleInput(double v) {
  char b[64];
  snprintf(b, sizeof b, "%.10g", v);
  return b;
}
bool ParseBoolInput(const std::string& s0, bool& out) {
  std::string s;
  for (char c : s0) s.push_back((char)tolower((unsigned char)c));
  if (s == "true" || s == "1" || s == "yes") {
    out = true;
    return true;
  }
  if (s == "false" || s == "0" || s == "no") {
    out = false;
    return true;
  }
  return false;
}

static std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && isspace((unsigned char)s[a])) a++;
  while (b > a && isspace((unsigned char)s[b - 1])) b--;
  return s.substr(a, b - a);
}

bool InputRegistry::loadSetFile(const std::string& path, std::string& err) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    err = "cannot open set file " + path;
    return false;
  }
  std::string raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  std::string text;
  if (raw.size() >= 2 && (unsigned char)raw[0] == 0xFF && (unsigned char)raw[1] == 0xFE) {
    for (size_t i = 2; i + 1 < raw.size(); i += 2) {
      unsigned cp = (unsigned char)raw[i] | ((unsigned)(unsigned char)raw[i + 1] << 8);
      text.push_back(cp < 128 ? (char)cp : '?');
    }
  } else if (raw.size() >= 3 && (unsigned char)raw[0] == 0xEF && (unsigned char)raw[1] == 0xBB &&
             (unsigned char)raw[2] == 0xBF) {
    text = raw.substr(3);
  } else {
    text = raw;
  }
  std::stringstream ss(text);
  std::string line;
  int ln = 0;
  while (std::getline(ss, line)) {
    ln++;
    std::string t = trim(line);
    if (t.empty() || t[0] == ';' || t[0] == '#') continue;
    size_t e = t.find('=');
    if (e == std::string::npos) {
      err = path + ":" + std::to_string(ln) + ": expected KEY=VALUE";
      return false;
    }
    std::string k = trim(t.substr(0, e)), v = t.substr(e + 1);
    size_t bars = v.find("||");
    if (bars != std::string::npos) v = v.substr(0, bars);
    overrides[k] = trim(v);
  }
  return true;
}

// ------------------------------------------------------------------------------------
ExpertBase::ExpertBase()
    : _Symbol(g_T ? api::MqlString(g_T->cfg.sym.name) : api::MqlString()),
      _Point(g_T ? g_T->cfg.sym.point : 0.0),
      _Digits(g_T ? g_T->cfg.sym.digits : 0),
      _Period(g_T ? (api::ENUM_TIMEFRAMES)g_T->cfg.period : api::PERIOD_M5) {}
ExpertBase::~ExpertBase() {}

// ------------------------------------------------------------------------------------
namespace api {

static Terminal& T() { return *g_T; }

static bool symOk(const string& name) {
  if (name.s.empty() || name.s == T().cfg.sym.name) return true;
  SetLastErr(ERR_MARKET_UNKNOWN_SYMBOL);
  return false;
}

int GetLastError() { return g_T ? g_T->lastError : 0; }
void ResetLastError() {
  if (g_T) g_T->lastError = 0;
}
void SetUserError(ushort e) {
  if (g_T) g_T->lastError = ERR_USER_ERROR_FIRST + e;
}
bool IsStopped() { return false; }
void Sleep(int ms) { (void)ms; }

int MQLInfoInteger(ENUM_MQL_INFO_INTEGER id) {
  switch (id) {
    case MQL_TESTER: return T().cfg.tester ? 1 : 0;
    case MQL_OPTIMIZATION: return 0;
    case MQL_VISUAL_MODE: return 0;
    case MQL_TRADE_ALLOWED: return T().autoTradingOffNow() ? 0 : 1;
    case MQL_PROGRAM_TYPE: return 2;
    case MQL_DLLS_ALLOWED:
    case MQL_DEBUG:
    case MQL_PROFILER:
    case MQL_FRAME_MODE:
    case MQL_SIGNALS_ALLOWED:
    case MQL_FORWARD: return 0;
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return 0;
}
int TerminalInfoInteger(ENUM_TERMINAL_INFO_INTEGER id) {
  switch (id) {
    case TERMINAL_TRADE_ALLOWED: return T().autoTradingOffNow() ? 0 : 1;
    case TERMINAL_CONNECTED: return 1;
    case TERMINAL_BUILD: return 4000;
    case TERMINAL_DLLS_ALLOWED: return 0;
    case TERMINAL_MAXBARS: return T().cfg.maxBars > 0 ? (int)T().cfg.maxBars : 100000;
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return 0;
}
long AccountInfoInteger(ENUM_ACCOUNT_INFO_INTEGER id) {
  const AccountSpec& a = T().cfg.acc;
  switch (id) {
    case ACCOUNT_LOGIN: return a.login;
    case ACCOUNT_TRADE_MODE: return a.tradeModeAccount;
    case ACCOUNT_LEVERAGE: return a.leverage;
    case ACCOUNT_LIMIT_ORDERS: return 200;
    case ACCOUNT_MARGIN_SO_MODE: return 0;
    case ACCOUNT_TRADE_ALLOWED: return 1;
    case ACCOUNT_TRADE_EXPERT: return 1;
    case ACCOUNT_MARGIN_MODE: return a.hedging ? ACCOUNT_MARGIN_MODE_RETAIL_HEDGING : ACCOUNT_MARGIN_MODE_RETAIL_NETTING;
    case ACCOUNT_CURRENCY_DIGITS: return 2;
    case ACCOUNT_FIFO_CLOSE: return 0;
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return 0;
}
double AccountInfoDouble(ENUM_ACCOUNT_INFO_DOUBLE id) {
  MT5SIM_API_GUARD;
  Terminal& t = T();
  switch (id) {
    case ACCOUNT_BALANCE: return std::round(t.balance * 100) / 100;
    case ACCOUNT_CREDIT: return t.credit;
    case ACCOUNT_PROFIT: {
      double s = 0;
      for (const Position& p : t.positions) s += p.profit + p.swap;
      return std::round(s * 100) / 100;
    }
    case ACCOUNT_EQUITY: return std::round(t.equity * 100) / 100;
    case ACCOUNT_MARGIN: return t.margin();
    case ACCOUNT_MARGIN_FREE: return std::round((t.equity - t.margin()) * 100) / 100;
    case ACCOUNT_MARGIN_LEVEL: {
      double m = t.margin();
      return m > 0 ? t.equity / m * 100.0 : 0.0;
    }
    case ACCOUNT_MARGIN_SO_CALL: return 100.0;
    case ACCOUNT_MARGIN_SO_SO: return t.cfg.acc.stopOutLevel;
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return 0;
}
string AccountInfoString(ENUM_ACCOUNT_INFO_STRING id) {
  const AccountSpec& a = T().cfg.acc;
  switch (id) {
    case ACCOUNT_NAME: return string(a.name);
    case ACCOUNT_SERVER: return string(a.server);
    case ACCOUNT_CURRENCY: return string(a.currency);
    case ACCOUNT_COMPANY: return string(a.company);
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return string();
}

bool EventSetTimer(int seconds) {
  if (seconds <= 0) {
    SetLastErr(ERR_INVALID_PARAMETER);
    return false;
  }
  Terminal& t = T();
  t.timerPeriodMs = seconds * 1000;
  t.nextTimerMsc = t.nowMsc + t.timerPeriodMs;
  return true;
}
void EventKillTimer() { T().timerPeriodMs = 0; }

// ---- time
static datetime nowSec() {
  Terminal& t = T();
  return (datetime)(t.nowMsc >= 0 ? t.nowMsc / 1000 : (t.nowMsc - 999) / 1000);
}
datetime TimeCurrent() {
  Terminal& t = T();
  // tester: the simulated clock (tick time, timer time, test start in OnInit);
  // live: time of the last quote received by the terminal (MT5 semantics)
  if (t.cfg.tester) return nowSec();
  if (t.haveTick) return t.cur.time;
  return nowSec();
}
datetime TimeCurrent(MqlDateTime& s) {
  datetime v = TimeCurrent();
  TimeToStruct(v, s);
  return v;
}
datetime TimeTradeServer() { return nowSec(); }
datetime TimeTradeServer(MqlDateTime& s) {
  datetime v = TimeTradeServer();
  TimeToStruct(v, s);
  return v;
}
datetime TimeLocal() { return nowSec(); }
datetime TimeLocal(MqlDateTime& s) {
  datetime v = TimeLocal();
  TimeToStruct(v, s);
  return v;
}
datetime TimeGMT() { return nowSec() - 2 * 3600; }

static struct timespec g_startTs = [] {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts;
}();
uint GetTickCount() { return (uint)(GetTickCount64() & 0xFFFFFFFFULL); }
ulong GetTickCount64() {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (ulong)ts.tv_sec * 1000ULL + (ulong)ts.tv_nsec / 1000000ULL;
}
ulong GetMicrosecondCount() {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  long long us = (long long)(ts.tv_sec - g_startTs.tv_sec) * 1000000LL + (ts.tv_nsec - g_startTs.tv_nsec) / 1000;
  return (ulong)us;
}

// ---- print / comment
void PrintImpl(const std::string& line) {
  if (g_T) g_T->logLine(line);
}
void CommentImpl(const std::string& text) {
  if (!g_T) return;
  g_T->comment = text;
  g_T->commentCount++;
}

// ---- math (FP exceptions masked: MQL5 returns inf/nan without a runtime error)
double MathSqrt(double v) { MT5SIM_API_GUARD; return std::sqrt(v); }
double MathPow(double b, double e) { MT5SIM_API_GUARD; return std::pow(b, e); }
double MathExp(double v) { MT5SIM_API_GUARD; return std::exp(v); }
double MathLog(double v) { MT5SIM_API_GUARD; return std::log(v); }
double MathLog10(double v) { MT5SIM_API_GUARD; return std::log10(v); }
double MathFloor(double v) { MT5SIM_API_GUARD; return std::floor(v); }
double MathCeil(double v) { MT5SIM_API_GUARD; return std::ceil(v); }
double MathRound(double v) { MT5SIM_API_GUARD; return std::round(v); }
double MathSin(double v) { MT5SIM_API_GUARD; return std::sin(v); }
double MathCos(double v) { MT5SIM_API_GUARD; return std::cos(v); }
double MathTan(double v) { MT5SIM_API_GUARD; return std::tan(v); }
double MathArctan(double v) { MT5SIM_API_GUARD; return std::atan(v); }
double MathArcsin(double v) { MT5SIM_API_GUARD; return std::asin(v); }
double MathArccos(double v) { MT5SIM_API_GUARD; return std::acos(v); }
double MathTanh(double v) { MT5SIM_API_GUARD; return std::tanh(v); }
double MathMod(double a, double b) { MT5SIM_API_GUARD; return std::fmod(a, b); }
bool MathIsValidNumber(double v) { MT5SIM_API_GUARD; return std::isfinite(v); }
double NormalizeDouble(double value, int digits) {
  MT5SIM_API_GUARD;
  if (digits < 0) digits = 0;
  if (digits > 8) digits = 8;
  if (!std::isfinite(value)) return value;
  static const double p10[] = {1, 10, 100, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8};
  return std::round(value * p10[digits]) / p10[digits];
}

// ---- struct <-> char array
bool StructToCharArray_impl(const void* p, size_t sz, ArrRef<uchar> arr, uint start_pos) {
  MT5SIM_API_GUARD;
  size_t need = (size_t)start_pos + sz;
  if ((size_t)arr.size() < need) {
    if (!arr.dynamic()) {
      SetLastErr(ERR_SMALL_ARRAY);
      return false;
    }
    arr.dyn_->resize((int)need, 0);  // grow only
  }
  memcpy(arr.data() + start_pos, p, sz);
  return true;
}
bool CharArrayToStruct_impl(void* p, size_t sz, ArrRef<const uchar> arr, uint start_pos) {
  MT5SIM_API_GUARD;
  if ((size_t)start_pos + sz > (size_t)arr.size()) {
    SetLastErr(ERR_SMALL_ARRAY);
    return false;
  }
  memcpy(p, arr.data() + start_pos, sz);
  return true;
}

// ---- symbol info
double SymbolInfoDouble(const string& name, ENUM_SYMBOL_INFO_DOUBLE id) {
  double v = 0;
  SymbolInfoDouble(name, id, v);
  return v;
}
bool SymbolInfoDouble(const string& name, ENUM_SYMBOL_INFO_DOUBLE id, double& v) {
  MT5SIM_API_GUARD;
  v = 0;
  if (!symOk(name)) return false;
  Terminal& t = T();
  const SymbolSpec& s = t.cfg.sym;
  switch (id) {
    case SYMBOL_BID: v = t.cur.bid; return true;
    case SYMBOL_ASK: v = t.cur.ask; return true;
    case SYMBOL_LAST: v = 0; return true;
    case SYMBOL_BIDHIGH:
    case SYMBOL_BIDLOW:
    case SYMBOL_ASKHIGH:
    case SYMBOL_ASKLOW: {
      Terminal::TfBars* d1 = t.findTf(PERIOD_D1);
      if (!d1 || d1->bars.empty()) return true;
      const MqlRates& r = d1->bars.back();
      double sp = (id == SYMBOL_ASKHIGH || id == SYMBOL_ASKLOW) ? t.cur.ask - t.cur.bid : 0.0;
      v = ((id == SYMBOL_BIDHIGH || id == SYMBOL_ASKHIGH) ? r.high : r.low) + sp;
      return true;
    }
    case SYMBOL_POINT: v = s.point; return true;
    case SYMBOL_TRADE_TICK_VALUE:
    case SYMBOL_TRADE_TICK_VALUE_PROFIT:
    case SYMBOL_TRADE_TICK_VALUE_LOSS: v = t.toAccount(s.tickSize * s.contractSize); return true;
    case SYMBOL_TRADE_TICK_SIZE: v = s.tickSize; return true;
    case SYMBOL_TRADE_CONTRACT_SIZE: v = s.contractSize; return true;
    case SYMBOL_VOLUME_MIN: v = s.volMin; return true;
    case SYMBOL_VOLUME_MAX: v = s.volMax; return true;
    case SYMBOL_VOLUME_STEP: v = s.volStep; return true;
    case SYMBOL_VOLUME_LIMIT: v = s.volLimit; return true;
    case SYMBOL_SWAP_LONG: v = s.swapLong; return true;
    case SYMBOL_SWAP_SHORT: v = s.swapShort; return true;
    case SYMBOL_MARGIN_INITIAL:
    case SYMBOL_MARGIN_MAINTENANCE: v = 0; return true;
  }
  SetLastErr(ERR_MARKET_WRONG_PROPERTY);
  return false;
}
long SymbolInfoInteger(const string& name, ENUM_SYMBOL_INFO_INTEGER id) {
  long v = 0;
  SymbolInfoInteger(name, id, v);
  return v;
}
bool SymbolInfoInteger(const string& name, ENUM_SYMBOL_INFO_INTEGER id, long& v) {
  MT5SIM_API_GUARD;
  v = 0;
  if (!symOk(name)) return false;
  Terminal& t = T();
  const SymbolSpec& s = t.cfg.sym;
  switch (id) {
    case SYMBOL_SELECT:
    case SYMBOL_VISIBLE: v = 1; return true;
    case SYMBOL_DIGITS: v = s.digits; return true;
    case SYMBOL_SPREAD_FLOAT: v = 1; return true;
    case SYMBOL_SPREAD: v = t.haveTick ? (long)std::llround((t.cur.ask - t.cur.bid) / s.point) : 0; return true;
    case SYMBOL_TRADE_CALC_MODE: v = 0; return true;  // SYMBOL_CALC_MODE_FOREX
    case SYMBOL_TRADE_MODE: v = t.tradeDisabledNow() ? SYMBOL_TRADE_MODE_DISABLED : s.tradeMode; return true;
    case SYMBOL_TRADE_STOPS_LEVEL: v = t.currentStops(); return true;
    case SYMBOL_TRADE_FREEZE_LEVEL: v = t.currentFreeze(); return true;
    case SYMBOL_TRADE_EXEMODE: v = s.exeMode; return true;
    case SYMBOL_SWAP_MODE: v = (s.swapLong != 0 || s.swapShort != 0) ? 3 : 0; return true;
    case SYMBOL_SWAP_ROLLOVER3DAYS: v = s.swapRollover3Days; return true;
    case SYMBOL_EXPIRATION_MODE: v = 15; return true;
    case SYMBOL_FILLING_MODE: v = s.fillingFlags; return true;
    case SYMBOL_ORDER_MODE: v = 127; return true;
    case SYMBOL_TIME: v = (long)t.cur.time; return true;
  }
  SetLastErr(ERR_MARKET_WRONG_PROPERTY);
  return false;
}
string SymbolInfoString(const string& name, ENUM_SYMBOL_INFO_STRING id) {
  string v;
  SymbolInfoString(name, id, v);
  return v;
}
bool SymbolInfoString(const string& name, ENUM_SYMBOL_INFO_STRING id, string& v) {
  MT5SIM_API_GUARD;
  v = string();
  if (!symOk(name)) return false;
  const SymbolSpec& s = T().cfg.sym;
  switch (id) {
    case SYMBOL_CURRENCY_BASE: v = string(s.base); return true;
    case SYMBOL_CURRENCY_PROFIT: v = string(s.profit); return true;
    case SYMBOL_CURRENCY_MARGIN: v = string(s.margin); return true;
    case SYMBOL_DESCRIPTION: v = string(s.description); return true;
    case SYMBOL_PATH: v = string(s.path); return true;
  }
  SetLastErr(ERR_MARKET_WRONG_PROPERTY);
  return false;
}
bool SymbolInfoTick(const string& symbol, MqlTick& tick) {
  MT5SIM_API_GUARD;
  if (!symOk(symbol)) return false;
  if (!T().haveTick) {
    SetLastErr(ERR_MARKET_LASTTIME_UNKNOWN);
    return false;
  }
  tick = T().cur;
  return true;
}
static bool sessionImpl(const string& name, ENUM_DAY_OF_WEEK day, uint idx, datetime& from, datetime& to) {
  from = 0;
  to = 0;
  if (!symOk(name)) return false;
  int d = (int)day;
  if (d < 0 || d > 6) {
    SetLastErr(ERR_INVALID_PARAMETER);
    return false;
  }
  const auto& v = T().cfg.sym.sessions[d];
  if (idx >= v.size()) return false;
  from = v[idx].first;
  to = v[idx].second;
  return true;
}
bool SymbolInfoSessionTrade(const string& name, ENUM_DAY_OF_WEEK day, uint idx, datetime& from, datetime& to) {
  MT5SIM_API_GUARD;
  return sessionImpl(name, day, idx, from, to);
}
bool SymbolInfoSessionQuote(const string& name, ENUM_DAY_OF_WEEK day, uint idx, datetime& from, datetime& to) {
  MT5SIM_API_GUARD;
  return sessionImpl(name, day, idx, from, to);
}
bool SymbolSelect(const string& name, bool select) {
  (void)select;
  return symOk(name);
}

// ---- series
// end of the visible bars (exclusive): all bars, or for M1 only the bars opened before the
// staleM1BeforeSec hook
static size_t visibleEnd(const Terminal::TfBars* t) {
  const auto& b = t->bars;
  int64_t cut = T().staleM1BeforeSec;
  if (cut <= 0 || t->tf != PERIOD_M1) return b.size();
  auto it = std::lower_bound(b.begin(), b.end(), (datetime)cut,
                             [](const MqlRates& r, datetime v) { return r.time < v; });
  return (size_t)(it - b.begin());
}
// first visible bar: the newest maxBars bars up to the visible end ve (a terminal with stale local
// history still holds maxBars bars ending at its newest local bar)
static size_t firstVisible(size_t ve) {
  long mb = T().cfg.maxBars;
  if (mb > 0 && ve > (size_t)mb) return ve - (size_t)mb;
  return 0;
}
static int writeRates(const std::vector<MqlRates>& b, size_t from, size_t n, ArrRef<MqlRates>& out) {
  if (out.dynamic()) {
    out.dyn_->resize((int)n, 0);
  } else if ((size_t)out.size() < n) {
    n = (size_t)out.size();
  }
  MqlRates* d = out.data();
  for (size_t i = 0; i < n; i++) d[i] = b[from + i];
  return (int)n;
}
int Bars(const string& sym, ENUM_TIMEFRAMES tf) {
  MT5SIM_API_GUARD;
  if (!symOk(sym)) return 0;
  Terminal::TfBars* t = T().findTf(tf);
  if (!t) return 0;
  size_t ve = visibleEnd(t), fv = firstVisible(ve);
  return (int)(ve - fv);
}
int CopyRates_pos(const string& sym, ENUM_TIMEFRAMES tf, int start_pos, int count, ArrRef<MqlRates> out) {
  MT5SIM_API_GUARD;
  if (!symOk(sym)) return -1;
  Terminal::TfBars* t = T().findTf(tf);
  if (!t) {
    SetLastErr(ERR_INVALID_PARAMETER);
    return -1;
  }
  if (count <= 0 || start_pos < 0) {
    SetLastErr(ERR_INVALID_PARAMETER);
    return -1;
  }
  const auto& b = t->bars;
  size_t ve = visibleEnd(t);
  size_t fv = firstVisible(ve);
  long nb = (long)(ve - fv);
  long avail = nb - start_pos;
  if (avail <= 0) {
    SetLastErr(ERR_HISTORY_NOT_FOUND);
    return -1;
  }
  long n = std::min<long>(count, avail);
  size_t last = ve - 1 - (size_t)start_pos;
  return writeRates(b, last + 1 - (size_t)n, (size_t)n, out);
}
int CopyRates_time(const string& sym, ENUM_TIMEFRAMES tf, datetime start_time, int count, ArrRef<MqlRates> out) {
  MT5SIM_API_GUARD;
  if (!symOk(sym)) return -1;
  Terminal::TfBars* t = T().findTf(tf);
  if (!t || count <= 0) {
    SetLastErr(ERR_INVALID_PARAMETER);
    return -1;
  }
  const auto& b = t->bars;
  size_t ve = visibleEnd(t);
  size_t fv = firstVisible(ve);
  // bars with open time <= start_time
  auto it = std::upper_bound(b.begin() + (long)fv, b.begin() + (long)ve, start_time,
                             [](datetime v, const MqlRates& r) { return v < r.time; });
  size_t end = (size_t)(it - b.begin());
  if (end <= fv) {
    SetLastErr(ERR_HISTORY_NOT_FOUND);
    return -1;
  }
  size_t n = std::min<size_t>((size_t)count, end - fv);
  return writeRates(b, end - n, n, out);
}
int CopyRates_range(const string& sym, ENUM_TIMEFRAMES tf, datetime start_time, datetime stop_time,
                    ArrRef<MqlRates> out) {
  MT5SIM_API_GUARD;
  if (!symOk(sym)) return -1;
  Terminal::TfBars* t = T().findTf(tf);
  if (!t) {
    SetLastErr(ERR_INVALID_PARAMETER);
    return -1;
  }
  const auto& b = t->bars;
  size_t ve = visibleEnd(t);
  size_t fv = firstVisible(ve);
  auto lo = std::lower_bound(b.begin() + (long)fv, b.begin() + (long)ve, start_time,
                             [](const MqlRates& r, datetime v) { return r.time < v; });
  auto hi = std::upper_bound(b.begin() + (long)fv, b.begin() + (long)ve, stop_time,
                             [](datetime v, const MqlRates& r) { return v < r.time; });
  if (hi <= lo) {
    SetLastErr(ERR_HISTORY_NOT_FOUND);
    return -1;
  }
  return writeRates(b, (size_t)(lo - b.begin()), (size_t)(hi - lo), out);
}

// copies the ticks [lo, hi) of the tick store (MqlTick, flags from the bid/ask changes)
static int writeTicks(Terminal& t, size_t lo, size_t hi, ArrRef<MqlTick>& out) {
  size_t n = hi > lo ? hi - lo : 0;
  if (out.dynamic())
    out.dyn_->resize((int)n, 0);
  else if ((size_t)out.size() < n)
    n = (size_t)out.size();
  MqlTick* d = out.data();
  double pb = 0, pa = 0;
  if (n > 0 && lo > 0) t.tickAt(lo - 1, pb, pa);
  for (size_t i = 0; i < n; i++) {
    double b, a;
    t.tickAt(lo + i, b, a);
    MqlTick& k = d[i];
    k.time_msc = t.store.at(lo + i).msc;
    k.time = (datetime)(k.time_msc / 1000);
    k.bid = b;
    k.ask = a;
    k.last = 0;
    k.volume = 0;
    k.volume_real = 0;
    uint f = 0;
    if (lo + i == 0 || b != pb) f |= TICK_FLAG_BID;
    if (lo + i == 0 || a != pa) f |= TICK_FLAG_ASK;
    k.flags = f;
    pb = b;
    pa = a;
  }
  return (int)n;
}

int CopyTicksRange_impl(const string& sym, ArrRef<MqlTick> out, uint flags, ulong from_msc, ulong to_msc) {
  MT5SIM_API_GUARD;
  if (!symOk(sym)) return -1;
  Terminal& t = T();
  size_t lo = 0, hi = 0;
  if (flags != COPY_TICKS_TRADE) {
    int64_t to = to_msc == 0 ? INT64_MAX : (int64_t)to_msc;
    lo = t.store.lowerBound((int64_t)from_msc);
    hi = to == INT64_MAX ? t.store.size() : t.store.upperBound(to);
    if (hi > t.idx) hi = t.idx;  // never deliver ticks that have not happened yet
  }
  return writeTicks(t, lo, hi, out);
}

// MT5: from_msc > 0 -> the first `count` ticks at or after from_msc; from_msc == 0 -> the newest `count`
// ticks; count == 0 -> up to 2000 ticks
int CopyTicks_impl(const string& sym, ArrRef<MqlTick> out, uint flags, ulong from_msc, uint count) {
  MT5SIM_API_GUARD;
  if (!symOk(sym)) return -1;
  Terminal& t = T();
  size_t lo = 0, hi = 0;
  if (t.copyTicksTimeout) {  // scenario hook: tick history not available within the timeout
    if (out.dynamic()) out.dyn_->resize(0, 0);
    SetLastErr(ERR_HISTORY_TIMEOUT);
    return 0;
  }
  if (flags != COPY_TICKS_TRADE) {
    const size_t cnt = count == 0 ? 2000 : (size_t)count;
    const size_t end = std::min(t.idx, t.store.size());  // never deliver ticks that have not happened yet
    if (from_msc > 0) {
      lo = std::min(t.store.lowerBound((int64_t)from_msc), end);
      hi = std::min(end, lo + cnt);
    } else {
      hi = end;
      lo = hi > cnt ? hi - cnt : 0;
    }
  }
  return writeTicks(t, lo, hi, out);
}

// ---- trading
bool OrderSend(const MqlTradeRequest& request, MqlTradeResult& result) {
  MT5SIM_API_GUARD;
  Terminal& t = T();
  uint32_t rc = t.orderSend(request, result, true);
  const SymbolSpec& s = t.cfg.sym;
  char line[512];
  const char* act = request.action == TRADE_ACTION_DEAL ? (request.type == ORDER_TYPE_BUY ? "buy" : "sell")
                                                         : (request.action == TRADE_ACTION_SLTP ? "modify" : "request");
  if (request.action == TRADE_ACTION_SLTP)
    snprintf(line, sizeof line, "trade: %s #%lu sl: %.*f tp: %.*f -> %s [%u]", act, (unsigned long)request.position,
             s.digits, request.sl, s.digits, request.tp, rc == TRADE_RETCODE_DONE ? "done" : "failed", rc);
  else
    snprintf(line, sizeof line, "trade: %s %.2f %s sl: %.*f tp: %.*f pos #%lu -> %s [%u] order #%lu deal #%lu at %.*f",
             act, request.volume, s.name.c_str(), s.digits, request.sl, s.digits, request.tp,
             (unsigned long)request.position, rc == TRADE_RETCODE_DONE ? "done" : "failed", rc,
             (unsigned long)result.order, (unsigned long)result.deal, s.digits, result.price);
  t.sysLog(line);
  bool ok = rc == TRADE_RETCODE_DONE || rc == TRADE_RETCODE_PLACED || rc == TRADE_RETCODE_DONE_PARTIAL;
  if (!ok) SetLastErr(ERR_TRADE_SEND_FAILED);
  return ok;
}

bool OrderCalcProfit(ENUM_ORDER_TYPE action, const string& symbol, double volume, double price_open,
                     double price_close, double& profit) {
  MT5SIM_API_GUARD;
  profit = 0;
  if (!symOk(symbol)) return false;
  if (action != ORDER_TYPE_BUY && action != ORDER_TYPE_SELL) {
    SetLastErr(ERR_INVALID_PARAMETER);
    return false;
  }
  const SymbolSpec& s = T().cfg.sym;
  double d = action == ORDER_TYPE_BUY ? price_close - price_open : price_open - price_close;
  profit = T().toAccount(d * volume * s.contractSize);
  return true;
}
bool OrderCalcMargin(ENUM_ORDER_TYPE action, const string& symbol, double volume, double price, double& margin) {
  MT5SIM_API_GUARD;
  margin = 0;
  if (!symOk(symbol)) return false;
  if (action != ORDER_TYPE_BUY && action != ORDER_TYPE_SELL) {
    SetLastErr(ERR_INVALID_PARAMETER);
    return false;
  }
  const SymbolSpec& s = T().cfg.sym;
  margin = T().toAccount(volume * s.contractSize * price / std::max(1, T().cfg.acc.leverage));
  return true;
}

int PositionsTotal() { return (int)T().positions.size(); }
static bool selectPos(size_t i) {
  Terminal& t = T();
  t.posSnap = t.positions[i];
  t.posSelected = true;
  return true;
}
ulong PositionGetTicket(int index) {
  MT5SIM_API_GUARD;
  Terminal& t = T();
  if (index < 0 || (size_t)index >= t.positions.size()) {
    SetLastErr(ERR_TRADE_POSITION_NOT_FOUND);
    return 0;
  }
  selectPos((size_t)index);
  return t.positions[(size_t)index].ticket;
}
string PositionGetSymbol(int index) {
  if (PositionGetTicket(index) == 0) return string();
  return string(T().cfg.sym.name);
}
bool PositionSelect(const string& symbol) {
  MT5SIM_API_GUARD;
  if (!symOk(symbol)) return false;
  Terminal& t = T();
  if (t.positions.empty()) {
    SetLastErr(ERR_TRADE_POSITION_NOT_FOUND);
    t.posSelected = false;
    return false;
  }
  return selectPos(0);
}
bool PositionSelectByTicket(ulong ticket) {
  MT5SIM_API_GUARD;
  Terminal& t = T();
  for (size_t i = 0; i < t.positions.size(); i++)
    if (t.positions[i].ticket == ticket) return selectPos(i);
  t.posSelected = false;
  SetLastErr(ERR_TRADE_POSITION_NOT_FOUND);
  return false;
}
bool PositionGetDouble(ENUM_POSITION_PROPERTY_DOUBLE id, double& v) {
  MT5SIM_API_GUARD;
  Terminal& t = T();
  v = 0;
  if (!t.posSelected) {
    SetLastErr(ERR_TRADE_POSITION_NOT_FOUND);
    return false;
  }
  const Position& p = t.posSnap;
  switch (id) {
    case POSITION_VOLUME: v = p.volume; return true;
    case POSITION_PRICE_OPEN: v = p.priceOpen; return true;
    case POSITION_SL: v = p.sl; return true;
    case POSITION_TP: v = p.tp; return true;
    case POSITION_PRICE_CURRENT: v = p.priceCurrent; return true;
    case POSITION_SWAP: v = p.swap; return true;
    case POSITION_PROFIT: v = p.profit; return true;
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return false;
}
double PositionGetDouble(ENUM_POSITION_PROPERTY_DOUBLE id) {
  double v = 0;
  PositionGetDouble(id, v);
  return v;
}
bool PositionGetInteger(ENUM_POSITION_PROPERTY_INTEGER id, long& v) {
  MT5SIM_API_GUARD;
  Terminal& t = T();
  v = 0;
  if (!t.posSelected) {
    SetLastErr(ERR_TRADE_POSITION_NOT_FOUND);
    return false;
  }
  const Position& p = t.posSnap;
  switch (id) {
    case POSITION_TICKET: v = (long)p.ticket; return true;
    case POSITION_TIME: v = p.timeMsc / 1000; return true;
    case POSITION_TIME_MSC: v = p.timeMsc; return true;
    case POSITION_TIME_UPDATE: v = p.timeUpdateMsc / 1000; return true;
    case POSITION_TIME_UPDATE_MSC: v = p.timeUpdateMsc; return true;
    case POSITION_TYPE: v = p.type; return true;
    case POSITION_MAGIC: v = p.magic; return true;
    case POSITION_IDENTIFIER: v = p.identifier; return true;
    case POSITION_REASON: v = p.reason; return true;
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return false;
}
long PositionGetInteger(ENUM_POSITION_PROPERTY_INTEGER id) {
  long v = 0;
  PositionGetInteger(id, v);
  return v;
}
bool PositionGetString(ENUM_POSITION_PROPERTY_STRING id, string& v) {
  MT5SIM_API_GUARD;
  Terminal& t = T();
  v = string();
  if (!t.posSelected) {
    SetLastErr(ERR_TRADE_POSITION_NOT_FOUND);
    return false;
  }
  switch (id) {
    case POSITION_SYMBOL: v = string(t.cfg.sym.name); return true;
    case POSITION_COMMENT: v = string(t.posSnap.comment); return true;
    case POSITION_EXTERNAL_ID: return true;
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return false;
}
string PositionGetString(ENUM_POSITION_PROPERTY_STRING id) {
  string v;
  PositionGetString(id, v);
  return v;
}
int OrdersTotal() { return 0; }

// ---- history (selection snapshot semantics like MT5's program history cache)
static std::vector<uint32_t> g_dealMark, g_orderMark;
static uint32_t g_selGen = 0;
static void markSelection() {
  Terminal& t = T();
  g_selGen++;
  if (g_selGen == 0) {
    std::fill(g_dealMark.begin(), g_dealMark.end(), 0);
    std::fill(g_orderMark.begin(), g_orderMark.end(), 0);
    g_selGen = 1;
  }
  if (g_dealMark.size() < t.deals.size()) g_dealMark.resize(t.deals.size() + 1024, 0);
  if (g_orderMark.size() < t.orders.size()) g_orderMark.resize(t.orders.size() + 1024, 0);
  for (size_t i : t.selDeals) g_dealMark[i] = g_selGen;
  for (size_t i : t.selOrders) g_orderMark[i] = g_selGen;
}
bool HistorySelect(datetime from_date, datetime to_date) {
  MT5SIM_API_GUARD;
  Terminal& t = T();
  t.selDeals.clear();
  t.selOrders.clear();
  for (size_t i = 0; i < t.deals.size(); i++) {
    datetime s = (datetime)(t.deals[i].msc / 1000);
    if (s >= from_date && s <= to_date) t.selDeals.push_back(i);
  }
  for (size_t i = 0; i < t.orders.size(); i++) {
    datetime s = (datetime)(t.orders[i].setupMsc / 1000);
    if (s >= from_date && s <= to_date) t.selOrders.push_back(i);
  }
  markSelection();
  return true;
}
bool HistorySelectByPosition(long position_id) {
  MT5SIM_API_GUARD;
  Terminal& t = T();
  t.selDeals.clear();
  t.selOrders.clear();
  for (size_t i = 0; i < t.deals.size(); i++)
    if (t.deals[i].positionId == position_id && t.deals[i].type != DEAL_TYPE_BALANCE) t.selDeals.push_back(i);
  for (size_t i = 0; i < t.orders.size(); i++)
    if (t.orders[i].positionId == position_id) t.selOrders.push_back(i);
  markSelection();
  return true;
}
int HistoryDealsTotal() { return (int)T().selDeals.size(); }
ulong HistoryDealGetTicket(int index) {
  Terminal& t = T();
  if (index < 0 || (size_t)index >= t.selDeals.size()) {
    SetLastErr(ERR_TRADE_DEAL_NOT_FOUND);
    return 0;
  }
  return t.deals[t.selDeals[(size_t)index]].ticket;
}
bool HistoryDealSelect(ulong ticket) {
  Terminal& t = T();
  auto it = t.dealIndex.find(ticket);
  t.selDeals.clear();
  if (it == t.dealIndex.end()) {
    markSelection();
    SetLastErr(ERR_TRADE_DEAL_NOT_FOUND);
    return false;
  }
  t.selDeals.push_back(it->second);
  markSelection();
  return true;
}
static const Deal* selDeal(ulong ticket) {
  Terminal& t = T();
  auto it = t.dealIndex.find(ticket);
  if (it == t.dealIndex.end() || it->second >= g_dealMark.size() || g_dealMark[it->second] != g_selGen) {
    SetLastErr(ERR_TRADE_DEAL_NOT_FOUND);
    return nullptr;
  }
  return &t.deals[it->second];
}
long HistoryDealGetInteger(ulong ticket, ENUM_DEAL_PROPERTY_INTEGER id) {
  const Deal* d = selDeal(ticket);
  if (!d) return 0;
  switch (id) {
    case DEAL_TICKET: return (long)d->ticket;
    case DEAL_ORDER: return (long)d->order;
    case DEAL_TIME: return d->msc / 1000;
    case DEAL_TIME_MSC: return d->msc;
    case DEAL_TYPE: return d->type;
    case DEAL_ENTRY: return d->entry;
    case DEAL_MAGIC: return d->magic;
    case DEAL_REASON: return d->reason;
    case DEAL_POSITION_ID: return d->positionId;
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return 0;
}
double HistoryDealGetDouble(ulong ticket, ENUM_DEAL_PROPERTY_DOUBLE id) {
  const Deal* d = selDeal(ticket);
  if (!d) return 0;
  switch (id) {
    case DEAL_VOLUME: return d->volume;
    case DEAL_PRICE: return d->price;
    case DEAL_COMMISSION: return d->commission;
    case DEAL_SWAP: return d->swap;
    case DEAL_PROFIT: return d->profit;
    case DEAL_FEE: return d->fee;
    case DEAL_SL: return d->sl;
    case DEAL_TP: return d->tp;
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return 0;
}
string HistoryDealGetString(ulong ticket, ENUM_DEAL_PROPERTY_STRING id) {
  const Deal* d = selDeal(ticket);
  if (!d) return string();
  switch (id) {
    case DEAL_SYMBOL: return string(d->symbol);
    case DEAL_COMMENT: return string(d->comment);
    case DEAL_EXTERNAL_ID: return string();
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return string();
}
int HistoryOrdersTotal() { return (int)T().selOrders.size(); }
ulong HistoryOrderGetTicket(int index) {
  Terminal& t = T();
  if (index < 0 || (size_t)index >= t.selOrders.size()) {
    SetLastErr(ERR_TRADE_ORDER_NOT_FOUND);
    return 0;
  }
  return t.orders[t.selOrders[(size_t)index]].ticket;
}
bool HistoryOrderSelect(ulong ticket) {
  Terminal& t = T();
  auto it = t.orderIndex.find(ticket);
  t.selOrders.clear();
  if (it == t.orderIndex.end()) {
    markSelection();
    SetLastErr(ERR_TRADE_ORDER_NOT_FOUND);
    return false;
  }
  t.selOrders.push_back(it->second);
  markSelection();
  return true;
}
static const HistOrder* selOrder(ulong ticket) {
  Terminal& t = T();
  auto it = t.orderIndex.find(ticket);
  if (it == t.orderIndex.end() || it->second >= g_orderMark.size() || g_orderMark[it->second] != g_selGen) {
    SetLastErr(ERR_TRADE_ORDER_NOT_FOUND);
    return nullptr;
  }
  return &t.orders[it->second];
}
long HistoryOrderGetInteger(ulong ticket, ENUM_ORDER_PROPERTY_INTEGER id) {
  const HistOrder* o = selOrder(ticket);
  if (!o) return 0;
  switch (id) {
    case ORDER_TICKET: return (long)o->ticket;
    case ORDER_TIME_SETUP: return o->setupMsc / 1000;
    case ORDER_TYPE: return o->type;
    case ORDER_STATE: return o->state;
    case ORDER_TIME_EXPIRATION: return 0;
    case ORDER_TIME_DONE: return o->doneMsc / 1000;
    case ORDER_TIME_SETUP_MSC: return o->setupMsc;
    case ORDER_TIME_DONE_MSC: return o->doneMsc;
    case ORDER_TYPE_FILLING: return o->filling;
    case ORDER_TYPE_TIME: return o->typeTime;
    case ORDER_MAGIC: return o->magic;
    case ORDER_REASON: return o->reason;
    case ORDER_POSITION_ID: return o->positionId;
    case ORDER_POSITION_BY_ID: return o->positionById;
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return 0;
}
double HistoryOrderGetDouble(ulong ticket, ENUM_ORDER_PROPERTY_DOUBLE id) {
  const HistOrder* o = selOrder(ticket);
  if (!o) return 0;
  switch (id) {
    case ORDER_VOLUME_INITIAL: return o->volInitial;
    case ORDER_VOLUME_CURRENT: return o->volCurrent;
    case ORDER_PRICE_OPEN: return o->priceOpen;
    case ORDER_SL: return o->sl;
    case ORDER_TP: return o->tp;
    case ORDER_PRICE_CURRENT: return o->priceCurrent;
    case ORDER_PRICE_STOPLIMIT: return o->priceStopLimit;
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return 0;
}
string HistoryOrderGetString(ulong ticket, ENUM_ORDER_PROPERTY_STRING id) {
  const HistOrder* o = selOrder(ticket);
  if (!o) return string();
  switch (id) {
    case ORDER_SYMBOL: return string(T().cfg.sym.name);
    case ORDER_COMMENT: return string(o->comment);
    case ORDER_EXTERNAL_ID: return string();
  }
  SetLastErr(ERR_INVALID_PARAMETER);
  return string();
}

// ---- tester statistics
double TesterStatistics(ENUM_STATISTICS id) {
  MT5SIM_API_GUARD;
  Terminal& t = T();
  double gp = 0, gl = 0, maxWin = 0, maxLoss = 0;
  long tradesN = 0, dealsN = 0, winN = 0, lossN = 0, longN = 0, shortN = 0, longWin = 0, shortWin = 0;
  for (const Deal& d : t.deals) {
    if (d.type == DEAL_TYPE_BALANCE) continue;
    dealsN++;
    double r = d.profit + d.commission + d.swap + d.fee;
    if (r > 0) gp += r;
    if (r < 0) gl += r;
    if (d.entry == DEAL_ENTRY_OUT || d.entry == DEAL_ENTRY_INOUT || d.entry == DEAL_ENTRY_OUT_BY) {
      tradesN++;
      if (r > 0) winN++;
      if (r < 0) lossN++;
      if (r > maxWin) maxWin = r;
      if (r < maxLoss) maxLoss = r;
      bool closedLong = d.type == DEAL_TYPE_SELL;  // a sell deal closes a long position
      if (closedLong) {
        longN++;
        if (r > 0) longWin++;
      } else {
        shortN++;
        if (r > 0) shortWin++;
      }
    }
  }
  double profit = t.balance - t.cfg.acc.deposit;
  switch (id) {
    case STAT_INITIAL_DEPOSIT: return t.cfg.acc.deposit;
    case STAT_WITHDRAWAL: return 0;
    case STAT_PROFIT: return profit;
    case STAT_GROSS_PROFIT: return gp;
    case STAT_GROSS_LOSS: return gl;
    case STAT_MAX_PROFITTRADE: return maxWin;
    case STAT_MAX_LOSSTRADE: return maxLoss;
    case STAT_BALANCEMIN: return std::min(t.cfg.acc.deposit, t.balance);
    case STAT_BALANCE_DD: return t.maxBalDDMoney;
    case STAT_BALANCEDD_PERCENT:
    case STAT_BALANCE_DDREL_PERCENT: return t.maxBalDDPct;
    case STAT_BALANCE_DD_RELATIVE: return t.maxBalDDMoney;
    case STAT_EQUITYMIN: return t.minEquity;
    case STAT_EQUITY_DD: return t.maxDDMoney;
    case STAT_EQUITYDD_PERCENT: return t.ddPctAtMaxMoney;
    case STAT_EQUITY_DDREL_PERCENT: return t.maxDDPct;
    case STAT_EQUITY_DD_RELATIVE: return t.ddMoneyAtMaxPct;
    case STAT_EXPECTED_PAYOFF: return tradesN > 0 ? profit / tradesN : 0;
    case STAT_PROFIT_FACTOR: return gl < 0 ? gp / -gl : 0;
    case STAT_RECOVERY_FACTOR: return t.maxDDMoney > 0 ? profit / t.maxDDMoney : 0;
    case STAT_SHARPE_RATIO: return 0;
    case STAT_MIN_MARGINLEVEL: return 0;
    case STAT_CUSTOM_ONTESTER: return t.onTesterValue;
    case STAT_DEALS: return (double)dealsN;
    case STAT_TRADES: return (double)tradesN;
    case STAT_PROFIT_TRADES: return (double)winN;
    case STAT_LOSS_TRADES: return (double)lossN;
    case STAT_SHORT_TRADES: return (double)shortN;
    case STAT_LONG_TRADES: return (double)longN;
    case STAT_PROFIT_SHORTTRADES: return (double)shortWin;
    case STAT_PROFIT_LONGTRADES: return (double)longWin;
    default: return 0;
  }
}

}  // namespace api
}  // namespace mt5sim
