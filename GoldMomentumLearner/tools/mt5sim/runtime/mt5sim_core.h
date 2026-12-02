// mt5sim_core.h - internal simulator core: terminal, broker, history, bars, files, faults.
// Not visible to the EA.
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

// the runtime (unlike the EA translation unit) sees the extended API, see mt5sim_api.h
#ifndef MT5SIM_EXTENDED_API
#define MT5SIM_EXTENDED_API 1
#endif
#include "mt5sim_ea.h"
#include "ticks.h"

namespace mt5sim {

using api::MqlRates;
using api::MqlTick;
using api::MqlTradeRequest;
using api::MqlTradeResult;

// ------------------------------------------------------------------------------------
struct SymbolSpec {
  std::string name = "XAUUSD.r";
  std::string base = "XAU", profit = "USD", margin = "XAU";
  std::string description = "Gold vs US Dollar";
  std::string path = "Metals\\XAUUSD.r";
  int digits = 2;
  double point = 0.01;
  double tickSize = 0.01;
  double contractSize = 100.0;
  double volMin = 0.01, volMax = 100.0, volStep = 0.01, volLimit = 0.0;
  int stopsLevel = 0, freezeLevel = 0;
  int fillingFlags = 3;  // SYMBOL_FILLING_FOK | SYMBOL_FILLING_IOC
  int tradeMode = 4;     // SYMBOL_TRADE_MODE_FULL
  int exeMode = 2;       // SYMBOL_TRADE_EXECUTION_MARKET
  // trade sessions per weekday (0=Sunday): list of [from,to) seconds of day
  std::vector<std::pair<int, int> > sessions[7];
  double swapLong = 0.0, swapShort = 0.0;  // account currency per lot per day
  int swapRollover3Days = 3;               // WEDNESDAY
  void setDefaultSessions(int startMin = 60, int endMin = 23 * 60 + 55);
};

struct AccountSpec {
  long login = 51234567;
  std::string name = "mt5sim user";
  std::string company = "MT5Sim Markets Ltd.";
  std::string server = "MT5Sim-Demo";
  std::string currency = "USD";
  double usdPerAccountCcy = 1.0;  // price of ACCOUNTCCY in USD (e.g. EURUSD for an EUR account)
  int leverage = 100;
  bool hedging = true;
  double deposit = 10000.0;
  double commissionPerLot = 7.0;  // round turn per lot in account currency (half charged per side)
  double stopOutLevel = 50.0;     // margin level % at which positions are stopped out
  int tradeModeAccount = 0;       // DEMO
};

struct Position {
  ulong ticket = 0;
  long identifier = 0;
  int type = 0;  // POSITION_TYPE_BUY/SELL
  double volume = 0, priceOpen = 0, sl = 0, tp = 0;
  int64_t timeMsc = 0, timeUpdateMsc = 0;
  long magic = 0;
  std::string comment;
  double swap = 0, priceCurrent = 0, profit = 0;
  int reason = 0;  // POSITION_REASON_*
  // bookkeeping for reports
  double slInitial = 0, tpInitial = 0, commission = 0, equityAtOpen = 0, volumeMax = 0;
};

struct HistOrder {
  ulong ticket = 0;
  int type = 0, state = 0, reason = 0, filling = 0, typeTime = 0;
  double volInitial = 0, volCurrent = 0, priceOpen = 0, sl = 0, tp = 0, priceCurrent = 0, priceStopLimit = 0;
  int64_t setupMsc = 0, doneMsc = 0;
  long magic = 0, positionId = 0, positionById = 0;
  std::string comment;
};

struct Deal {
  ulong ticket = 0, order = 0;
  int64_t msc = 0;
  int type = 0, entry = 0, reason = 0;
  long magic = 0, positionId = 0;
  double volume = 0, price = 0, commission = 0, swap = 0, profit = 0, fee = 0, sl = 0, tp = 0;
  std::string comment, symbol;
  double balanceAfter = 0, equityBefore = 0;
};

// closed position summary (report)
struct TradeRecord {
  long positionId = 0;
  int type = 0;
  long magic = 0;
  double volume = 0;
  int64_t openMsc = 0, closeMsc = 0;
  double openPrice = 0, closePrice = 0, slInitial = 0, tpInitial = 0;
  double profit = 0, commission = 0, swap = 0, fee = 0;
  int closeReason = 0;
  double equityAtOpen = 0;
  std::string comment;
};

// ------------------------------------------------------------------------------------
// fault injection
struct Fault {
  enum Kind { SLTP_REJECT, DEAL_REJECT, REQUOTE, TRADE_DISABLED, AUTOTRADING_OFF, FREEZE_LEVEL, STOPS_LEVEL, FOREIGN };
  Kind kind = SLTP_REJECT;
  int64_t fromMsc = INT64_MIN, toMsc = INT64_MAX;
  long count = -1;  // max number of injections (-1 unlimited)
  long used = 0;
  double prob = 1.0;
  std::vector<unsigned> retcodes;  // cycled
  size_t cycle = 0;
  bool apply = false;  // SLTP: apply the modification although an error is returned (e.g. TIMEOUT)
  int level = 0;       // freeze/stops level (points)
  // FOREIGN position
  int type = 0;
  double volume = 0.1, sl = 0, tp = 0;
  long magic = 0;
  bool done = false;
  std::string comment = "manual";
  std::string spec;
  bool activeAt(int64_t msc) const { return msc >= fromMsc && msc < toMsc && (count < 0 || used < count); }
};
bool ParseFault(const std::string& spec, Fault& f, std::string& err);

// price overlay: piecewise linear offset added to bid and ask (knots in absolute msc)
struct Overlay {
  std::vector<std::pair<int64_t, double> > knots;
  double at(int64_t msc) const;
};

// ------------------------------------------------------------------------------------
struct SimConfig {
  bool tester = true;
  std::string root = ".";   // simulated installation root (terminal/, agent/, common/)
  std::string out = ".";    // report directory
  SymbolSpec sym;
  AccountSpec acc;
  double slippage = 0.0;      // injected adverse slippage for market fills (price units)
  double slSlippage = 0.0;    // additional adverse slippage for SL fills (price units)
  bool freezeBlocksClose = false;  // market close of a position whose SL/TP is inside the freeze level -> FROZEN
  bool allowReturnFilling = true;  // ORDER_FILLING_RETURN accepted for market orders (market execution)
  bool fsyncOnFlush = false;       // FileFlush forces data to disk (fdatasync)
  long maxBars = 0;  // 0 = unlimited
  int period = api::PERIOD_M5;
  uint64_t seed = 1;
  bool echo = false;
  std::vector<Fault> faults;
  int64_t closeAtEndOfTest = 1;
};

// ------------------------------------------------------------------------------------
// Sandboxed file system
struct OpenFile {
  int fd = -1;
  std::string path;  // absolute host path
  std::string logical;
  int flags = 0;
  bool read = false, write = false, bin = false, txt = false, csv = false, unicode = false;
  int share = 0;
  bool common = false;
  int64_t pos = 0;
};
class FileSystem {
 public:
  std::string localRoot, commonRoot;
  std::map<int, OpenFile> handles;
  int nextHandle = 1;
  void setRoots(const std::string& local, const std::string& common);
  bool resolve(const std::string& name, bool common, std::string& abs, int& err) const;
  int open(const std::string& name, int flags, int& err);
  void close(int h);
  void closeAll();
  OpenFile* get(int h);
  bool isOpen(const std::string& abs) const;
};

// ------------------------------------------------------------------------------------
struct InputInfo {
  std::string name, type, label, def, effective;
};
struct InputRegistry {
  std::map<std::string, std::string> overrides;
  std::set<std::string> softKeys;  // overrides applied only if the EA declares the input
  std::vector<InputInfo> list;
  std::map<std::string, size_t> index;
  std::set<std::string> seenThisConstruction;
  bool loadSetFile(const std::string& path, std::string& err);
  bool has(const std::string& name) const { return index.count(name) != 0; }
  std::string effective(const std::string& name) const;
};
extern InputRegistry g_inputs;

// ------------------------------------------------------------------------------------
struct DaySample {
  int64_t day = 0;
  double balance = 0, equity = 0, minEquity = 0, maxEquity = 0;
};

class Terminal {
 public:
  explicit Terminal(const SimConfig& c, TickStore& store);
  ~Terminal();

  SimConfig cfg;
  TickStore& store;

  // ---- time / ticks
  size_t idx = 0;          // next tick to process
  size_t endIdx = 0;       // stop before this tick
  MqlTick cur{};           // last processed tick
  bool haveTick = false;
  int64_t nowMsc = 0;      // current server time in ms (tick time or timer time)
  int64_t timerNowMsc = 0; // time of the timer event being dispatched (0 if none)
  std::vector<Overlay> overlays;
  double overlayAt(int64_t msc) const;
  void tickAt(size_t i, double& bid, double& ask) const;
  int64_t firstMscOfRun = 0;

  // ---- bars
  struct TfBars {
    int tf;
    int sec;
    std::vector<MqlRates> bars;
  };
  std::vector<TfBars> tfs;
  TfBars* findTf(int tf);

  // ---- account / broker
  double balance = 0, equity = 0, credit = 0;
  // scenario hook: M1 series only show bars opened before this time (local history not yet synced
  // after a terminal start); 0 = off
  int64_t staleM1BeforeSec = 0;
  // scenario hook: CopyTicks returns no tick with ERR_HISTORY_TIMEOUT (tick history not yet synced after
  // a terminal start); CopyTicksRange is unaffected
  bool copyTicksTimeout = false;
  std::vector<Position> positions;
  std::vector<HistOrder> orders;
  std::vector<Deal> deals;
  std::map<ulong, size_t> dealIndex, orderIndex;
  std::vector<TradeRecord> trades;
  ulong nextOrderTicket = 5000001, nextDealTicket = 8000001;
  double commissionSum = 0, swapSum = 0;
  int currentFreeze() const;
  int currentStops() const;
  bool tradeDisabledNow() const;
  bool autoTradingOffNow() const;

  // ---- EA
  ExpertBase* ea = nullptr;
  bool eaAlive = false;
  bool eaCrashed = false;
  std::string crashMsg;
  int initResult = 0;
  int restarts = 0;
  int timerPeriodMs = 0;
  int64_t nextTimerMsc = 0;
  double onTesterValue = 0;
  bool onTesterCalled = false;

  // ---- api state
  int lastError = 0;
  bool posSelected = false;
  Position posSnap;
  std::vector<size_t> selDeals, selOrders;
  std::string comment;
  long commentCount = 0;
  FileSystem fs;
  FILE* log = nullptr;
  long printCount = 0;

  // ---- stats
  double peakEquity = 0, maxDDMoney = 0, maxDDPct = 0, ddPctAtMaxMoney = 0, ddMoneyAtMaxPct = 0, minEquity = 0;
  double peakBalance = 0, maxBalDDMoney = 0, maxBalDDPct = 0;
  std::vector<DaySample> days;
  DaySample curDay;
  bool haveDay = false;
  uint64_t ticksProcessed = 0, ticksWithEa = 0;
  uint64_t rngState;

  // ---- hooks (scenarios)
  std::function<void(Terminal&)> afterTick;

  // ---- control
  bool step();                  // process one tick, false when no more ticks
  void advanceTime(int64_t msc); // let the clock run to msc without ticks (timers fire)
  void fireTimersUntil(int64_t msc);
  void warmupUntil(int64_t msc);  // process ticks without EA up to (excl.) msc
  bool startEA();               // construct + OnInit; false if init failed / crashed
  void stopEA(int reason, bool callDeinit = true);
  double runOnTester();
  void closeAllAtEnd(const char* comment);
  void finalizeDays();

  // ---- broker operations
  bool inSession(int64_t sec) const;
  double toAccount(double usd) const;   // profit currency -> account currency
  double margin() const;
  double positionMargin(const Position& p) const;
  void updateEquity();
  void trackDrawdown();
  uint32_t orderSend(const MqlTradeRequest& rq, MqlTradeResult& res, bool fromEa);
  void closePosition(size_t pi, double price, double volume, int dealReason, int orderReason, long magic,
                     const std::string& comment, ulong orderTicket);
  bool openManualPosition(int type, double volume, double sl, double tp, long magic, const std::string& comment);
  void checkStops();
  void checkStopOut();
  void applySwaps(int64_t prevDay);
  double randU();
  double normalizePrice(double p) const;
  bool isNormalized(double p) const;

  // ---- logging
  void logLine(const std::string& text);
  void sysLog(const std::string& text);  // terminal journal line (prefixed)

 private:
  void applyTick(int64_t msc, double bid, double ask);
  void updateBars(int64_t sec, double bid, double ask);
  template <class F>
  bool runEa(const char* what, F&& f);
  void onCrash(const EaFatalError& e);
  void handleDayChange(int64_t newDay);
  void processDueFaults();
  uint32_t doDeal(const MqlTradeRequest& rq, MqlTradeResult& res, bool fromEa);
  uint32_t doSltp(const MqlTradeRequest& rq, MqlTradeResult& res);
  void recordTradeClose(const Position& p, double closePrice, double volume, int64_t msc, double profit,
                        double commission, double swap, int reason);
};

extern Terminal* g_T;
void InstallSignalHandlers();
void RegisterEaMeta();  // enums & struct sizes of the translated EA
size_t EaStructSize(const std::string& name);

}  // namespace mt5sim
