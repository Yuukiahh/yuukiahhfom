//+------------------------------------------------------------------+
//| sim.h                                                            |
//| Deterministic single-symbol MetaTrader 5 broker/terminal         |
//| simulator for testing Expert Advisors compiled with g++.         |
//|                                                                  |
//| class Sim  - the simulator;  Sim& TheSim()  - the singleton.     |
//| No wall clock, no threads, no globals with dynamic initialisers  |
//| (the singleton is a function-local static).                      |
//+------------------------------------------------------------------+
#ifndef SIM_H_INCLUDED
#define SIM_H_INCLUDED

#define MQL5_SHIM_TYPES_ONLY
#include "mql5_shim.h"
#undef MQL5_SHIM_TYPES_ONLY

//--- calendar helpers (proleptic Gregorian, UTC) ---------------------
inline long long sim_days_from_civil_(long long y, int m, int d) {
  y -= m <= 2;
  const long long era = (y >= 0 ? y : y - 399) / 400;
  const long long yoe = y - era * 400;
  const long long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

inline datetime sim_epoch_(int year, int mon, int day, int hour = 0, int min = 0, int sec = 0) {
  return sim_days_from_civil_(year, mon, day) * 86400LL + hour * 3600LL + min * 60LL + sec;
}

inline void sim_split_time_(datetime t, int& year, int& mon, int& day, int& hour, int& min, int& sec,
                            int& day_of_week, int& day_of_year) {
  long long days = t / 86400;
  long long rem = t % 86400;
  if (rem < 0) { rem += 86400; days--; }
  hour = (int)(rem / 3600);
  min = (int)(rem % 3600 / 60);
  sec = (int)(rem % 60);
  day_of_week = (int)(((days % 7) + 11) % 7);   // 1970-01-01 was a Thursday (4)
  const long long z = days + 719468;
  const long long era = (z >= 0 ? z : z - 146096) / 146097;
  const long long doe = z - era * 146097;
  const long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const long long mp = (5 * doy + 2) / 153;
  day = (int)(doy - (153 * mp + 2) / 5 + 1);
  mon = (int)(mp < 10 ? mp + 3 : mp - 9);
  year = (int)(yoe + era * 400 + (mon <= 2 ? 1 : 0));
  day_of_year = (int)(days - sim_days_from_civil_(year, 1, 1));
}

//--- configuration ---------------------------------------------------
struct SimSession {
  int from;   // seconds since 00:00, inclusive
  int to;     // seconds since 00:00, exclusive
};

struct SimConfig {
  // symbol
  string symbol = "XAUUSD-ECN";
  string description = "Gold vs US Dollar";
  string currency_base = "XAU";
  string currency_profit = "USD";
  string currency_margin = "XAU";
  int    digits = 2;
  double point = 0.01;
  double tick_size = 0.01;
  double tick_value = 1.0;        // account currency per tick per 1.0 lot
  double contract_size = 100.0;   // used for margin only
  double volume_min = 0.01;
  double volume_max = 100.0;
  double volume_step = 0.01;
  double volume_limit = 0.0;      // 0 = unlimited (SYMBOL_VOLUME_LIMIT)
  int    stops_level_points = 0;
  int    freeze_level_points = 0;
  int    filling_mode = SYMBOL_FILLING_FOK | SYMBOL_FILLING_IOC;
  int    expiration_mode = SYMBOL_EXPIRATION_GTC | SYMBOL_EXPIRATION_DAY | SYMBOL_EXPIRATION_SPECIFIED |
                           SYMBOL_EXPIRATION_SPECIFIED_DAY;
  int    order_mode = 127;
  ENUM_SYMBOL_TRADE_MODE      trade_mode = SYMBOL_TRADE_MODE_FULL;
  ENUM_SYMBOL_TRADE_EXECUTION trade_exemode = SYMBOL_TRADE_EXECUTION_MARKET;
  std::vector<SimSession>     sessions[7];   // index = ENUM_DAY_OF_WEEK; default Mon..Fri 01:00-23:59

  // account
  bool   hedging = true;
  int    leverage = 500;
  double balance = 10000.0;
  int    limit_orders = 0;                 // 0 = unlimited (ACCOUNT_LIMIT_ORDERS)
  double commission_per_lot_side = 0.0;    // charged on every deal, DEAL_COMMISSION is negative
  long   login = 12345678;
  ENUM_ACCOUNT_TRADE_MODE account_trade_mode = ACCOUNT_TRADE_MODE_DEMO;
  string currency = "USD";
  string company = "Sim Broker Ltd.";
  string server = "Sim-Server";
  string account_name = "Sim Account";

  // permissions / environment
  bool terminal_trade_allowed = true;   // false -> 10027
  bool mql_trade_allowed = true;        // false -> 10027
  bool account_trade_allowed = true;    // false -> 10017
  bool account_trade_expert = true;     // false -> 10026
  bool terminal_connected = true;       // false -> 10031
  bool tester = true;                   // MQL_TESTER
  int  terminal_build = 5000;
  ENUM_TIMEFRAMES period = PERIOD_M1;
  string program_name = "EA";

  // time (server time == tick time, UTC seconds)
  datetime start_time = sim_epoch_(2026, 12, 7, 10, 0, 0);
  int gmt_offset_sec = 0;     // TimeGMT()   = server time - gmt_offset_sec
  int local_offset_sec = 0;   // TimeLocal() = TimeGMT()   + local_offset_sec

  // server behaviour switches
  bool pending_retcode_placed = false;       // true: pendings answer 10008 instead of 10009
  bool accept_any_pending_filling = true;    // false: pendings need ORDER_FILLING_RETURN (else 10030)
  bool accept_return_for_market = false;     // true: market deals also accept ORDER_FILLING_RETURN
  bool require_normalized_prices = true;     // price/sl/tp must be multiples of tick_size (10015/10016)
  bool sl_deal_magic_zero = false;           // true: SL/TP close deals carry magic 0
  bool strict_history = false;               // true: documented worst case, see README

  // fault injection / latency
  int  state_lag_ms = 0;          // OrderSend-created pendings/positions visible to the terminal API after this
  int  fill_lag_ms = 0;           // same, for positions created by a server-side pending fill
  bool drop_transactions = false; // true: OnTradeTransaction is never called

  // logging / safety
  bool echo_prints = false;       // also write Print/Alert lines to stdout
  int  max_events_per_step = 100000;   // guard against event storms (timer / transactions)
  ulong first_order_ticket = 100001;
  ulong first_deal_ticket = 500001;

  SimConfig() {
    for (int d = MONDAY; d <= FRIDAY; d++) sessions[d].push_back(SimSession{3600, 86340});
  }
};

//--- state records ---------------------------------------------------
struct SimOrder {
  ulong                   ticket = 0;
  string                  symbol;
  ENUM_ORDER_TYPE         type = ORDER_TYPE_BUY;
  ENUM_ORDER_STATE        state = ORDER_STATE_STARTED;
  ENUM_ORDER_TYPE_FILLING type_filling = ORDER_FILLING_FOK;
  ENUM_ORDER_TYPE_TIME    type_time = ORDER_TIME_GTC;
  ENUM_ORDER_REASON       reason = ORDER_REASON_CLIENT;
  double                  volume_initial = 0;
  double                  volume_current = 0;
  double                  price_open = 0;
  double                  sl = 0;
  double                  tp = 0;
  double                  price_current = 0;
  double                  price_stoplimit = 0;
  ulong                   magic = 0;
  ulong                   position_id = 0;
  ulong                   position_by_id = 0;
  datetime                time_setup = 0;
  datetime                time_done = 0;
  datetime                expiration = 0;
  long long               time_setup_msc = 0;
  long long               time_done_msc = 0;
  string                  comment;
  long long               visible_from_msc = 0;   // state_lag_ms: hidden from the terminal API before this
};

struct SimPosition {
  ulong                ticket = 0;
  ulong                identifier = 0;
  string               symbol;
  ENUM_POSITION_TYPE   type = POSITION_TYPE_BUY;
  ENUM_POSITION_REASON reason = POSITION_REASON_CLIENT;
  double               volume = 0;
  double               price_open = 0;
  double               sl = 0;
  double               tp = 0;
  double               price_current = 0;   // refreshed on every tick / request
  double               swap = 0;
  double               profit = 0;          // floating, refreshed on every tick / request
  ulong                magic = 0;
  datetime             time = 0;
  datetime             time_update = 0;
  long long            time_msc = 0;
  long long            time_update_msc = 0;
  string               comment;
  long long            visible_from_msc = 0;
};

struct SimDeal {
  ulong            ticket = 0;
  ulong            order = 0;
  ulong            position_id = 0;
  string           symbol;
  ENUM_DEAL_TYPE   type = DEAL_TYPE_BUY;
  ENUM_DEAL_ENTRY  entry = DEAL_ENTRY_IN;
  ENUM_DEAL_REASON reason = DEAL_REASON_CLIENT;
  double           volume = 0;
  double           price = 0;
  double           commission = 0;
  double           swap = 0;
  double           profit = 0;
  double           fee = 0;
  double           sl = 0;
  double           tp = 0;
  ulong            magic = 0;
  datetime         time = 0;
  long long        time_msc = 0;
  string           comment;
};

struct SimRequestLogEntry {
  MqlTradeRequest request;
  MqlTradeResult  result;
  uint            retcode = 0;
  bool            ok = false;
  bool            injected = false;   // failed by failNext() or the onRequest hook
  bool            client = false;     // sent with Sim::ClientSend (manual trading)
  long long       time_msc = 0;
  int             tick_index = 0;
  std::string     context;            // "OnTick", "OnTimer", "OnTradeTransaction", "OnInit", "OnDeinit" or "" (test code)
};

struct SimTransactionLogEntry {
  MqlTradeTransaction trans;
  MqlTradeRequest     request;
  MqlTradeResult      result;
  long long           time_msc = 0;
  int                 tick_index = 0;
  bool                delivered = false;
  bool                dropped = false;   // cfg.drop_transactions, or the EA was not running
};

struct SimCounters {
  int ticks = 0;
  int onInitCalls = 0;
  int onDeinitCalls = 0;
  int onTickCalls = 0;
  int onTimerCalls = 0;
  int onTradeTransactionCalls = 0;
  int orderSendCalls = 0;
  int orderSendOk = 0;
  int orderSendFailed = 0;
  int orderCheckCalls = 0;
  int transactionsQueued = 0;
  int transactionsDropped = 0;
  int prints = 0;
  int alerts = 0;
  int comments = 0;
  int sleepCalls = 0;
  long long sleepMs = 0;
};

struct SimCalendarItem {
  MqlCalendarValue value;
  MqlCalendarEvent event;
  string           country_code;
  string           currency;
};

//+------------------------------------------------------------------+
//| The simulator                                                    |
//+------------------------------------------------------------------+
class Sim {
public:
  typedef std::function<int()>     InitHandler;
  typedef std::function<void(int)> DeinitHandler;
  typedef std::function<void()>    VoidHandler;
  typedef std::function<void(const MqlTradeTransaction&, const MqlTradeRequest&, const MqlTradeResult&)>
      TransactionHandler;

  //=================== public data (inspect / tweak from tests) ======
  SimConfig cfg;   // may be edited between calls; symbol/point/digits/period only via Reset()

  std::vector<SimOrder>    pending;         // active pending orders (server view)
  std::vector<SimPosition> positions;       // open positions (server view)
  std::vector<SimOrder>    historyOrders;   // filled / cancelled / expired orders
  std::vector<SimDeal>     historyDeals;
  double                   balance = 0;

  std::vector<SimRequestLogEntry>     requestLog;       // every OrderSend / ClientSend
  std::vector<SimTransactionLogEntry> transactionLog;   // every generated trade transaction
  std::vector<std::string>            printLog;         // Print / PrintFormat / Alert lines
  std::vector<std::string>            alertLog;
  std::string                         lastComment;      // last Comment() text
  SimCounters                         counters;
  std::map<std::string, double>       globalVariables;  // GlobalVariableSet/Get
  std::vector<SimCalendarItem>        calendar;         // CalendarValueHistory / CalendarEventById

  // Return false to reject the request with `retcode` (preset to 10006).
  std::function<bool(const MqlTradeRequest&, uint& retcode)> onRequest;

  int initResult = 0;          // what OnInit returned in the last Start()
  int lastDeinitReason = -1;   // reason passed to the last OnDeinit
  int lastError = 0;           // GetLastError()

  // terminal-side selection state (used by mql5_shim.h)
  SimOrder           selOrder;
  bool               selOrderOk = false;
  SimPosition        selPosition;
  bool               selPositionOk = false;
  std::vector<ulong> selDeals;
  std::vector<ulong> selHistoryOrders;

  Sim() { Reset(SimConfig()); }
  Sim(const Sim&) = delete;
  Sim& operator=(const Sim&) = delete;

  //=================== time helpers ==================================
  // Epoch seconds (UTC) of a calendar date/time.
  static datetime T(int year, int mon, int day, int hour = 0, int min = 0, int sec = 0) {
    return sim_epoch_(year, mon, day, hour, min, sec);
  }
  datetime  Now() const { return nowMsc_ / 1000; }   // server time, seconds
  long long NowMsc() const { return nowMsc_; }       // sim clock, milliseconds
  long long UptimeMs() const { return 1000000 + (nowMsc_ - startMsc_); }   // GetTickCount64()
  int       TickIndex() const { return tickIndex_; }

  //=================== lifecycle =====================================
  // Clears all state (orders, positions, history, logs, counters, faults,
  // hooks, timer, calendar, global variables) and installs `c`.
  // EA handler bindings are kept. EA globals are NOT touched.
  void Reset(const SimConfig& c = SimConfig()) {
    if (depth_ > 0) throw SimFatal("Sim::Reset called from inside an EA handler");
    cfg = c;
    pending.clear();
    positions.clear();
    historyOrders.clear();
    historyDeals.clear();
    balance = cfg.balance;
    requestLog.clear();
    transactionLog.clear();
    printLog.clear();
    alertLog.clear();
    lastComment.clear();
    counters = SimCounters();
    globalVariables.clear();
    calendar.clear();
    onRequest = nullptr;
    initResult = 0;
    lastDeinitReason = -1;
    lastError = 0;
    selOrderOk = false;
    selPositionOk = false;
    selDeals.clear();
    selHistoryOrders.clear();
    startMsc_ = nowMsc_ = cfg.start_time * 1000;
    bid_ = ask_ = 0.0;
    haveTick_ = false;
    lastTick_ = MqlTick();
    tickIndex_ = 0;
    running_ = false;
    shuttingDown_ = false;
    removeRequested_ = false;
    stopFlag_ = false;
    ctx_ = "";
    timerPeriodMs_ = 0;
    timerNextMs_ = 0;
    nextOrderTicket_ = cfg.first_order_ticket;
    nextDealTicket_ = cfg.first_deal_ticket;
    nextCalendarId_ = 1;
    requestIdSeq_ = 0;
    txQueue_.clear();
    faults_.clear();
    mql5shim::Predefined& pd = mql5shim::predefined();
    pd.symbol = cfg.symbol;
    pd.point = cfg.point;
    pd.digits = cfg.digits;
    pd.period = cfg.period;
  }

  // Bind the EA's event handlers (any may be null).
  void BindEA(int (*on_init)(), void (*on_deinit)(const int), void (*on_tick)(), void (*on_timer)(),
              void (*on_trade_transaction)(const MqlTradeTransaction&, const MqlTradeRequest&,
                                           const MqlTradeResult&)) {
    BindHandlers(on_init ? InitHandler(on_init) : InitHandler(),
                 on_deinit ? DeinitHandler(on_deinit) : DeinitHandler(),
                 on_tick ? VoidHandler(on_tick) : VoidHandler(),
                 on_timer ? VoidHandler(on_timer) : VoidHandler(),
                 on_trade_transaction ? TransactionHandler(on_trade_transaction) : TransactionHandler());
  }
  // Same for an EA that declares "void OnInit()".
  void BindEA(void (*on_init)(), void (*on_deinit)(const int), void (*on_tick)(), void (*on_timer)(),
              void (*on_trade_transaction)(const MqlTradeTransaction&, const MqlTradeRequest&,
                                           const MqlTradeResult&)) {
    BindHandlers(on_init ? InitHandler([on_init]() { on_init(); return 0; }) : InitHandler(),
                 on_deinit ? DeinitHandler(on_deinit) : DeinitHandler(),
                 on_tick ? VoidHandler(on_tick) : VoidHandler(),
                 on_timer ? VoidHandler(on_timer) : VoidHandler(),
                 on_trade_transaction ? TransactionHandler(on_trade_transaction) : TransactionHandler());
  }
  void BindHandlers(InitHandler on_init, DeinitHandler on_deinit, VoidHandler on_tick, VoidHandler on_timer,
                    TransactionHandler on_trade_transaction) {
    hInit_ = std::move(on_init);
    hDeinit_ = std::move(on_deinit);
    hTick_ = std::move(on_tick);
    hTimer_ = std::move(on_timer);
    hTrans_ = std::move(on_trade_transaction);
  }

  // Calls OnInit and records its result in initResult. A non-zero result
  // triggers OnDeinit(REASON_INITFAILED) and leaves the EA stopped.
  int Start() {
    if (depth_ > 0) throw SimFatal("Sim::Start called from inside an EA handler");
    if (running_) return initResult;
    running_ = true;
    shuttingDown_ = false;
    removeRequested_ = false;
    stopFlag_ = false;
    txQueue_.clear();
    initResult = INIT_SUCCEEDED;
    counters.onInitCalls++;
    if (hInit_) invoke_("OnInit", [this]() { initResult = hInit_(); });
    if (!running_) return initResult;   // ExpertRemove() inside OnInit
    if (initResult != INIT_SUCCEEDED) {
      shutdown_(REASON_INITFAILED);
      return initResult;
    }
    deliver_();
    refresh_();
    return initResult;
  }

  // Calls OnDeinit(reason); kills the timer; orders/positions stay.
  void Stop(int reason = REASON_REMOVE) {
    if (depth_ > 0) throw SimFatal("Sim::Stop called from inside an EA handler");
    if (!running_) return;
    shutdown_(reason);
  }

  // Stop(reason) + Start(). Broker state is kept; EA globals are NOT reset.
  int Restart(int reason = REASON_PARAMETERS) {
    Stop(reason);
    return Start();
  }

  bool IsRunning() const { return running_; }

  //=================== driving the simulation ========================
  // One tick: (1) quote + clock, (2) server processing (expirations, SL/TP
  // of existing positions, pending triggers), (3) deliver transactions,
  // (4) OnTimer for every whole period elapsed, (5) OnTick, (6) deliver
  // the transactions produced by the handlers.
  void Tick(double bid, double ask, long long time_msc) {
    if (depth_ > 0) throw SimFatal("Sim::Tick called from inside an EA handler");
    if (time_msc < nowMsc_) throw SimFatal("Sim::Tick: time_msc is earlier than the sim clock");
    if (!(bid > 0.0) || !(ask >= bid)) throw SimFatal("Sim::Tick: need 0 < bid <= ask");
    nowMsc_ = time_msc;
    bid_ = bid;
    ask_ = ask;
    haveTick_ = true;
    tickIndex_++;
    counters.ticks++;
    lastTick_ = MqlTick();
    lastTick_.time = Now();
    lastTick_.time_msc = (long)nowMsc_;
    lastTick_.bid = bid;
    lastTick_.ask = ask;
    lastTick_.flags = TICK_FLAG_BID | TICK_FLAG_ASK;
    serverStep_();
    refresh_();
    deliver_();
    fireTimers_();
    if (running_ && hTick_) {
      counters.onTickCalls++;
      invoke_("OnTick", [this]() { hTick_(); });
    }
    deliver_();
    refresh_();
  }

  // Tick `delta_ms` after the current sim clock.
  void TickAfter(long long delta_ms, double bid, double ask) { Tick(bid, ask, nowMsc_ + delta_ms); }

  // Let time pass without a new quote: the clock stops at every timer
  // deadline on the way (OnTimer sees that time), order expirations are
  // processed, no OnTick.
  void AdvanceTime(long long delta_ms) {
    if (depth_ > 0) throw SimFatal("Sim::AdvanceTime called from inside an EA handler");
    if (delta_ms < 0) throw SimFatal("Sim::AdvanceTime: negative delta");
    const long long target = nowMsc_ + delta_ms;
    int guard = 0;
    while (running_ && timerPeriodMs_ > 0 && timerNextMs_ <= target) {
      if (timerNextMs_ > nowMsc_) nowMsc_ = timerNextMs_;
      timerNextMs_ += timerPeriodMs_;
      expireOrders_();
      deliver_();
      if (hTimer_) {
        counters.onTimerCalls++;
        invoke_("OnTimer", [this]() { hTimer_(); });
      }
      deliver_();
      if (++guard > cfg.max_events_per_step) throw SimFatal("Sim::AdvanceTime: timer event storm");
    }
    nowMsc_ = target;
    expireOrders_();
    deliver_();
    refresh_();
  }

  // Deliver queued trade transactions now (after test-side OrderSend /
  // ClientSend calls made outside Tick). Returns the number delivered.
  int Pump() {
    if (depth_ > 0) throw SimFatal("Sim::Pump called from inside an EA handler");
    return deliver_();
  }

  //=================== fault injection ===============================
  // The next `count` OrderSend calls whose action matches (`action` is an
  // ENUM_TRADE_REQUEST_ACTIONS value or -1 for any) fail with `retcode`
  // and change nothing. The first `skip` matching calls pass untouched.
  void failNext(int action, uint retcode, int count = 1, int skip = 0) {
    Fault f;
    f.action = action;
    f.retcode = retcode;
    f.count = count;
    f.skip = skip;
    if (count > 0) faults_.push_back(f);
  }
  void clearFaults() { faults_.clear(); }
  int  pendingFaults() const {
    int n = 0;
    for (const Fault& f : faults_) n += f.count;
    return n;
  }

  //=================== inspection helpers ============================
  // type: ENUM_ORDER_TYPE / ENUM_POSITION_TYPE value or -1 = any; magic: -1 = any
  const SimOrder* findPending(int type = -1, long long magic = -1) const {
    for (const SimOrder& o : pending)
      if ((type < 0 || (int)o.type == type) && (magic < 0 || o.magic == (ulong)magic)) return &o;
    return nullptr;
  }
  const SimOrder* findPendingByTicket(ulong ticket) const {
    for (const SimOrder& o : pending) if (o.ticket == ticket) return &o;
    return nullptr;
  }
  int countPending(int type = -1, long long magic = -1) const {
    int n = 0;
    for (const SimOrder& o : pending)
      if ((type < 0 || (int)o.type == type) && (magic < 0 || o.magic == (ulong)magic)) n++;
    return n;
  }
  const SimPosition* findPosition(long long magic = -1, int type = -1) const {
    for (const SimPosition& p : positions)
      if ((type < 0 || (int)p.type == type) && (magic < 0 || p.magic == (ulong)magic)) return &p;
    return nullptr;
  }
  const SimPosition* findPositionByTicket(ulong ticket) const {
    for (const SimPosition& p : positions) if (p.ticket == ticket) return &p;
    return nullptr;
  }
  int countPositions(long long magic = -1, int type = -1) const {
    int n = 0;
    for (const SimPosition& p : positions)
      if ((type < 0 || (int)p.type == type) && (magic < 0 || p.magic == (ulong)magic)) n++;
    return n;
  }
  const SimDeal* findDeal(ulong ticket) const {
    for (const SimDeal& d : historyDeals) if (d.ticket == ticket) return &d;
    return nullptr;
  }
  const SimOrder* findHistoryOrder(ulong ticket) const {
    for (const SimOrder& o : historyOrders) if (o.ticket == ticket) return &o;
    return nullptr;
  }
  // number of requestLog entries with this action (-1 = any) and outcome
  int countRequests(int action = -1, int ok = -1) const {
    int n = 0;
    for (const SimRequestLogEntry& e : requestLog)
      if ((action < 0 || (int)e.request.action == action) && (ok < 0 || (int)e.ok == ok)) n++;
    return n;
  }

  //=================== account / market ==============================
  double Bid() const { return bid_; }
  double Ask() const { return ask_; }
  bool   HaveTick() const { return haveTick_; }
  const MqlTick& LastTick() const { return lastTick_; }

  double ProfitFor(bool buy, double price_open, double price_close, double volume) const {
    const double ts = cfg.tick_size > 0 ? cfg.tick_size : cfg.point;
    const double p = (price_close - price_open) / ts * cfg.tick_value * volume;
    return round2_(buy ? p : -p);
  }
  double MarginFor(double volume, double price) const {
    const double notional = volume * cfg.contract_size * price;
    return round2_(cfg.leverage > 0 ? notional / cfg.leverage : notional);
  }
  double FloatingProfit() const {
    double sum = 0.0;
    if (!haveTick_) return 0.0;
    for (const SimPosition& p : positions) {
      const bool buy = p.type == POSITION_TYPE_BUY;
      sum += ProfitFor(buy, p.price_open, buy ? bid_ : ask_, p.volume) + p.swap;
    }
    return sum;
  }
  double Equity() const { return balance + FloatingProfit(); }
  double Margin() const {
    double sum = 0.0;
    for (const SimPosition& p : positions) sum += MarginFor(p.volume, p.price_open);
    return sum;
  }
  double FreeMargin() const { return Equity() - Margin(); }

  bool SymbolKnown(const std::string& name) const { return name.empty() || name == cfg.symbol; }

  // Is `t` (server seconds) inside a trade session of its weekday?
  bool SessionOpen(datetime t) const {
    int y, mo, d, h, mi, s, dow, doy;
    sim_split_time_(t, y, mo, d, h, mi, s, dow, doy);
    const int sod = h * 3600 + mi * 60 + s;
    for (const SimSession& ss : cfg.sessions[dow])
      if (sod >= ss.from && sod < ss.to) return true;
    return false;
  }

  //=================== trading =======================================
  // OrderSend(): validate + execute against the current quote. Never
  // calls an EA handler - the resulting transactions are queued.
  bool Send(const MqlTradeRequest& request, MqlTradeResult& result) { return send_(request, result, false); }

  // The same request sent "by hand" from the terminal: order/deal reason
  // CLIENT, no EA permission checks, no state lag, no fault injection.
  bool ClientSend(const MqlTradeRequest& request, MqlTradeResult& result) { return send_(request, result, true); }
  bool ClientSend(const MqlTradeRequest& request) {
    MqlTradeResult r;
    return send_(request, r, true);
  }

  // OrderCheck(): validation only.
  bool Check(const MqlTradeRequest& request, MqlTradeCheckResult& result) {
    counters.orderCheckCalls++;
    result = MqlTradeCheckResult();
    MqlTradeResult scratch;
    double extraMargin = 0.0;
    const uint rc = process_(request, scratch, false, false, &extraMargin);
    result.retcode = rc;
    result.comment = RetcodeText(rc);
    result.balance = balance;
    result.equity = Equity();
    result.profit = FloatingProfit();
    result.margin = Margin() + extraMargin;
    result.margin_free = result.equity - result.margin;
    result.margin_level = result.margin > 0 ? result.equity / result.margin * 100.0 : 0.0;
    if (rc != 0) lastError = ERR_TRADE_SEND_FAILED;
    return rc == 0;
  }

  static const char* RetcodeText(uint rc) {
    switch (rc) {
      case 0: return "Done";
      case TRADE_RETCODE_REQUOTE: return "Requote";
      case TRADE_RETCODE_REJECT: return "Request rejected";
      case TRADE_RETCODE_CANCEL: return "Request canceled by trader";
      case TRADE_RETCODE_PLACED: return "Order placed";
      case TRADE_RETCODE_DONE: return "Request completed";
      case TRADE_RETCODE_DONE_PARTIAL: return "Only part of the request was completed";
      case TRADE_RETCODE_ERROR: return "Request processing error";
      case TRADE_RETCODE_TIMEOUT: return "Request canceled by timeout";
      case TRADE_RETCODE_INVALID: return "Invalid request";
      case TRADE_RETCODE_INVALID_VOLUME: return "Invalid volume in the request";
      case TRADE_RETCODE_INVALID_PRICE: return "Invalid price in the request";
      case TRADE_RETCODE_INVALID_STOPS: return "Invalid stops in the request";
      case TRADE_RETCODE_TRADE_DISABLED: return "Trade is disabled";
      case TRADE_RETCODE_MARKET_CLOSED: return "Market is closed";
      case TRADE_RETCODE_NO_MONEY: return "There is not enough money to complete the request";
      case TRADE_RETCODE_PRICE_CHANGED: return "Prices changed";
      case TRADE_RETCODE_PRICE_OFF: return "There are no quotes to process the request";
      case TRADE_RETCODE_INVALID_EXPIRATION: return "Invalid order expiration date in the request";
      case TRADE_RETCODE_ORDER_CHANGED: return "Order state changed";
      case TRADE_RETCODE_TOO_MANY_REQUESTS: return "Too frequent requests";
      case TRADE_RETCODE_NO_CHANGES: return "No changes in request";
      case TRADE_RETCODE_SERVER_DISABLES_AT: return "Autotrading disabled by server";
      case TRADE_RETCODE_CLIENT_DISABLES_AT: return "Autotrading disabled by client terminal";
      case TRADE_RETCODE_LOCKED: return "Request locked for processing";
      case TRADE_RETCODE_FROZEN: return "Order or position frozen";
      case TRADE_RETCODE_INVALID_FILL: return "Invalid order filling type";
      case TRADE_RETCODE_CONNECTION: return "No connection with the trade server";
      case TRADE_RETCODE_ONLY_REAL: return "Operation is allowed only for live accounts";
      case TRADE_RETCODE_LIMIT_ORDERS: return "The number of pending orders has reached the limit";
      case TRADE_RETCODE_LIMIT_VOLUME: return "The volume of orders and positions has reached the limit";
      case TRADE_RETCODE_INVALID_ORDER: return "Incorrect or prohibited order type";
      case TRADE_RETCODE_POSITION_CLOSED: return "Position with the specified identifier has already been closed";
      case TRADE_RETCODE_INVALID_CLOSE_VOLUME: return "A close volume exceeds the current position volume";
      case TRADE_RETCODE_LONG_ONLY: return "Only long positions are allowed";
      case TRADE_RETCODE_SHORT_ONLY: return "Only short positions are allowed";
      case TRADE_RETCODE_CLOSE_ONLY: return "Only position closing is allowed";
      default: return "Trade server return code";
    }
  }

  //=================== economic calendar =============================
  // Inject a calendar event; returns its event id.
  ulong AddCalendarEvent(datetime time, const string& currency, ENUM_CALENDAR_EVENT_IMPORTANCE importance,
                         const string& name, const string& country_code = "") {
    SimCalendarItem it;
    it.event.id = 840000000UL + nextCalendarId_;
    it.event.type = CALENDAR_TYPE_INDICATOR;
    it.event.importance = importance;
    it.event.name = name;
    it.event.event_code = name;
    it.event.country_id = 840;
    it.value.id = nextCalendarId_;
    it.value.event_id = it.event.id;
    it.value.time = time;
    it.value.period = time;
    it.country_code = country_code;
    it.currency = currency;
    nextCalendarId_++;
    calendar.push_back(it);
    return it.event.id;
  }

  //=================== plumbing used by mql5_shim.h ==================
  void LogPrint(const std::string& line) {
    counters.prints++;
    printLog.push_back(line);
    if (cfg.echo_prints) { std::fputs(line.c_str(), stdout); std::fputc('\n', stdout); }
  }
  void LogAlert(const std::string& line) {
    counters.alerts++;
    alertLog.push_back(line);
    LogPrint("Alert: " + line);
  }
  void SetComment(const std::string& text) {
    counters.comments++;
    lastComment = text;
  }
  void NoteSleep(long long ms) {
    counters.sleepCalls++;
    counters.sleepMs += ms > 0 ? ms : 0;
  }
  void RequestRemove() { removeRequested_ = true; }
  bool StopRequested() const { return stopFlag_ || removeRequested_; }
  bool SetTimerMs(long long period_ms) {
    if (period_ms <= 0) { timerPeriodMs_ = 0; return period_ms == 0; }
    timerPeriodMs_ = period_ms;
    timerNextMs_ = nowMsc_ + period_ms;
    return true;
  }
  long long TimerPeriodMs() const { return timerPeriodMs_; }

  // terminal-side view of orders/positions (honours state_lag_ms)
  bool Visible(const SimOrder& o) const { return o.visible_from_msc <= nowMsc_; }
  bool Visible(const SimPosition& p) const { return p.visible_from_msc <= nowMsc_; }
  int  OrdersVisible() const {
    int n = 0;
    for (const SimOrder& o : pending) if (Visible(o)) n++;
    return n;
  }
  const SimOrder* OrderVisibleAt(int index) const {
    if (index < 0) return nullptr;
    for (const SimOrder& o : pending) if (Visible(o) && index-- == 0) return &o;
    return nullptr;
  }
  const SimOrder* OrderVisibleByTicket(ulong ticket) const {
    for (const SimOrder& o : pending) if (o.ticket == ticket && Visible(o)) return &o;
    return nullptr;
  }
  int PositionsVisible() const {
    int n = 0;
    for (const SimPosition& p : positions) if (Visible(p)) n++;
    return n;
  }
  const SimPosition* PositionVisibleAt(int index) const {
    if (index < 0) return nullptr;
    for (const SimPosition& p : positions) if (Visible(p) && index-- == 0) return &p;
    return nullptr;
  }
  const SimPosition* PositionVisibleByTicket(ulong ticket) const {
    for (const SimPosition& p : positions) if (p.ticket == ticket && Visible(p)) return &p;
    return nullptr;
  }
  // Selection copies the record: getters return the values as of the select call.
  bool SelectOrder(const SimOrder* o) {
    if (!o) { selOrderOk = false; lastError = ERR_TRADE_ORDER_NOT_FOUND; return false; }
    selOrder = *o;
    selOrder.price_current = orderMarketPrice_(selOrder.type);
    selOrderOk = true;
    return true;
  }
  bool SelectPosition(const SimPosition* p) {
    if (!p) { selPositionOk = false; lastError = ERR_TRADE_POSITION_NOT_FOUND; return false; }
    selPosition = *p;
    mark_(selPosition);
    selPositionOk = true;
    return true;
  }

  bool HistorySelectRange(datetime from, datetime to) {
    selDeals.clear();
    selHistoryOrders.clear();
    for (const SimDeal& d : historyDeals) if (d.time >= from && d.time <= to) selDeals.push_back(d.ticket);
    for (const SimOrder& o : historyOrders) if (o.time_done >= from && o.time_done <= to) selHistoryOrders.push_back(o.ticket);
    return true;
  }
  bool HistorySelectPosition(ulong position_id) {
    selDeals.clear();
    selHistoryOrders.clear();
    for (const SimDeal& d : historyDeals) if (d.position_id == position_id) selDeals.push_back(d.ticket);
    for (const SimOrder& o : historyOrders) if (o.position_id == position_id) selHistoryOrders.push_back(o.ticket);
    return true;
  }
  bool HistorySelectDeal(ulong ticket) {
    const bool found = findDeal(ticket) != nullptr;
    if (cfg.strict_history) {   // documented: the deal list is replaced by this one deal
      selDeals.clear();
      if (found) selDeals.push_back(ticket);
    } else if (found && std::find(selDeals.begin(), selDeals.end(), ticket) == selDeals.end()) {
      selDeals.push_back(ticket);
    }
    if (!found) lastError = ERR_TRADE_DEAL_NOT_FOUND;
    return found;
  }
  bool HistorySelectOrder(ulong ticket) {
    const bool found = findHistoryOrder(ticket) != nullptr;
    if (cfg.strict_history) {
      selHistoryOrders.clear();
      if (found) selHistoryOrders.push_back(ticket);
    } else if (found && std::find(selHistoryOrders.begin(), selHistoryOrders.end(), ticket) == selHistoryOrders.end()) {
      selHistoryOrders.push_back(ticket);
    }
    if (!found) lastError = ERR_TRADE_ORDER_NOT_FOUND;
    return found;
  }
  const SimDeal* DealForGetter(ulong ticket) {
    const SimDeal* d = findDeal(ticket);
    if (d && cfg.strict_history && std::find(selDeals.begin(), selDeals.end(), ticket) == selDeals.end()) d = nullptr;
    if (!d) lastError = ERR_TRADE_DEAL_NOT_FOUND;
    return d;
  }
  const SimOrder* HistoryOrderForGetter(ulong ticket) {
    const SimOrder* o = findHistoryOrder(ticket);
    if (o && cfg.strict_history &&
        std::find(selHistoryOrders.begin(), selHistoryOrders.end(), ticket) == selHistoryOrders.end())
      o = nullptr;
    if (!o) lastError = ERR_TRADE_ORDER_NOT_FOUND;
    return o;
  }

private:
  struct Fault {
    int  action = -1;
    uint retcode = 0;
    int  count = 0;
    int  skip = 0;
  };

  //--- small helpers -------------------------------------------------
  static double round2_(double v) {
    const double r = std::round(v * 100.0) / 100.0;
    return r == 0.0 ? 0.0 : r;   // no negative zero
  }
  static double roundVol_(double v) { return std::round(v * 1e8) / 1e8; }
  double eps_() const { return cfg.point * 1e-4; }
  double stopsDist_() const { return cfg.stops_level_points * cfg.point; }
  double freezeDist_() const { return cfg.freeze_level_points * cfg.point; }
  bool   same_(double a, double b) const { return std::fabs(a - b) <= eps_(); }
  static bool isBuyOrder_(ENUM_ORDER_TYPE t) {
    return t == ORDER_TYPE_BUY || t == ORDER_TYPE_BUY_LIMIT || t == ORDER_TYPE_BUY_STOP ||
           t == ORDER_TYPE_BUY_STOP_LIMIT;
  }
  double orderMarketPrice_(ENUM_ORDER_TYPE t) const { return isBuyOrder_(t) ? ask_ : bid_; }
  bool   normalized_(double price) const {
    if (!cfg.require_normalized_prices) return true;
    const double ts = cfg.tick_size > 0 ? cfg.tick_size : cfg.point;
    if (!(ts > 0)) return true;
    const double k = price / ts;
    return std::fabs(k - std::round(k)) < 1e-6;
  }
  void mark_(SimPosition& p) const {
    if (!haveTick_) { p.price_current = p.price_open; p.profit = 0.0; return; }
    const bool buy = p.type == POSITION_TYPE_BUY;
    p.price_current = buy ? bid_ : ask_;
    p.profit = ProfitFor(buy, p.price_open, p.price_current, p.volume);
  }
  void refresh_() {
    for (SimPosition& p : positions) mark_(p);
    for (SimOrder& o : pending) o.price_current = orderMarketPrice_(o.type);
  }
  int posIndex_(ulong ticket) const {
    for (size_t i = 0; i < positions.size(); i++) if (positions[i].ticket == ticket) return (int)i;
    return -1;
  }
  int ordIndex_(ulong ticket) const {
    for (size_t i = 0; i < pending.size(); i++) if (pending[i].ticket == ticket) return (int)i;
    return -1;
  }
  std::string stopComment_(bool isSL, double level) const {
    char buf[64];
    std::snprintf(buf, sizeof buf, "[%s %.*f]", isSL ? "sl" : "tp", cfg.digits, level);
    return buf;
  }

  //--- handler invocation --------------------------------------------
  template <class F>
  void invoke_(const char* name, F&& f) {
    struct Guard {
      Sim& s;
      const char* prev;
      Guard(Sim& sim, const char* n) : s(sim), prev(sim.ctx_) { s.ctx_ = n; s.depth_++; }
      ~Guard() { s.depth_--; s.ctx_ = prev; }
    };
    {
      Guard g(*this, name);
      f();
    }
    if (depth_ == 0 && removeRequested_ && running_ && !shuttingDown_) shutdown_(REASON_REMOVE);
  }

  void shutdown_(int reason) {
    shuttingDown_ = true;
    stopFlag_ = true;
    lastDeinitReason = reason;
    counters.onDeinitCalls++;
    if (hDeinit_) invoke_("OnDeinit", [this, reason]() { hDeinit_(reason); });
    running_ = false;
    shuttingDown_ = false;
    removeRequested_ = false;
    timerPeriodMs_ = 0;
    for (size_t idx : txQueue_) transactionLog[idx].dropped = true;
    txQueue_.clear();
  }

  //--- trade transactions --------------------------------------------
  void queueTx_(const MqlTradeTransaction& t, const MqlTradeRequest* rq = nullptr,
                const MqlTradeResult* rs = nullptr) {
    SimTransactionLogEntry e;
    e.trans = t;
    if (rq) e.request = *rq;
    if (rs) e.result = *rs;
    e.time_msc = nowMsc_;
    e.tick_index = tickIndex_;
    counters.transactionsQueued++;
    if (cfg.drop_transactions || !running_) {
      e.dropped = true;
      counters.transactionsDropped++;
      transactionLog.push_back(e);
      return;
    }
    transactionLog.push_back(e);
    txQueue_.push_back(transactionLog.size() - 1);
  }

  // Never re-entrant: only runs when no EA handler is on the stack.
  int deliver_() {
    if (depth_ > 0) return 0;
    int n = 0;
    while (!txQueue_.empty()) {
      const size_t idx = txQueue_.front();
      txQueue_.pop_front();
      if (cfg.drop_transactions || !running_ || !hTrans_) {
        transactionLog[idx].dropped = true;
        counters.transactionsDropped++;
        continue;
      }
      transactionLog[idx].delivered = true;
      const SimTransactionLogEntry e = transactionLog[idx];   // copy: the log may grow in the handler
      counters.onTradeTransactionCalls++;
      n++;
      invoke_("OnTradeTransaction", [this, &e]() { hTrans_(e.trans, e.request, e.result); });
      if (n > cfg.max_events_per_step) throw SimFatal("Sim: trade transaction storm (EA answers every transaction with a new request?)");
    }
    return n;
  }

  void fireTimers_() {
    int guard = 0;
    while (running_ && timerPeriodMs_ > 0 && timerNextMs_ <= nowMsc_) {
      timerNextMs_ += timerPeriodMs_;
      if (hTimer_) {
        counters.onTimerCalls++;
        invoke_("OnTimer", [this]() { hTimer_(); });
      }
      deliver_();
      if (++guard > cfg.max_events_per_step) throw SimFatal("Sim::Tick: timer event storm (period too small for the time step)");
    }
  }

  MqlTradeTransaction orderTx_(ENUM_TRADE_TRANSACTION_TYPE type, const SimOrder& o) const {
    MqlTradeTransaction t;
    t.type = type;
    t.order = o.ticket;
    t.symbol = o.symbol;
    t.order_type = o.type;
    t.order_state = o.state;
    t.time_type = o.type_time;
    t.time_expiration = o.expiration;
    t.price = o.price_open;
    t.price_sl = o.sl;
    t.price_tp = o.tp;
    t.volume = o.volume_current;
    t.position = o.position_id;
    t.position_by = o.position_by_id;
    return t;
  }
  MqlTradeTransaction dealTx_(const SimDeal& d) const {
    MqlTradeTransaction t;
    t.type = TRADE_TRANSACTION_DEAL_ADD;
    t.deal = d.ticket;
    t.order = d.order;
    t.symbol = d.symbol;
    t.deal_type = d.type;
    t.price = d.price;
    t.price_sl = d.sl;
    t.price_tp = d.tp;
    t.volume = d.volume;
    t.position = d.position_id;
    return t;
  }
  MqlTradeTransaction positionTx_(const SimPosition& p) const {
    MqlTradeTransaction t;
    t.type = TRADE_TRANSACTION_POSITION;
    t.symbol = p.symbol;
    t.deal_type = p.type == POSITION_TYPE_BUY ? DEAL_TYPE_BUY : DEAL_TYPE_SELL;
    t.price = p.price_open;
    t.price_sl = p.sl;
    t.price_tp = p.tp;
    t.volume = p.volume;
    t.position = p.ticket;
    return t;
  }

  //--- deals / positions ---------------------------------------------
  SimDeal newDeal_(const SimOrder& o, double volume, double price, ENUM_DEAL_REASON reason) {
    SimDeal d;
    d.ticket = nextDealTicket_++;
    d.order = o.ticket;
    d.symbol = cfg.symbol;
    d.type = isBuyOrder_(o.type) ? DEAL_TYPE_BUY : DEAL_TYPE_SELL;
    d.reason = reason;
    d.volume = volume;
    d.price = price;
    const double c = round2_(cfg.commission_per_lot_side * volume);
    d.commission = c == 0.0 ? 0.0 : -c;
    d.magic = o.magic;
    d.time = Now();
    d.time_msc = nowMsc_;
    d.comment = o.comment;
    return d;
  }
  void bookDeal_(const SimDeal& d) {
    balance = round2_(balance + d.profit + d.commission + d.swap + d.fee);
    historyDeals.push_back(d);
  }

  // Close `volume` of positions[idx] at `price` on behalf of order `o`.
  SimDeal closeVolume_(size_t idx, double volume, double price, const SimOrder& o, ENUM_DEAL_REASON reason) {
    SimPosition& p = positions[idx];
    SimDeal d = newDeal_(o, volume, price, reason);
    d.entry = DEAL_ENTRY_OUT;
    d.position_id = p.identifier;
    d.sl = p.sl;
    d.tp = p.tp;
    d.profit = ProfitFor(p.type == POSITION_TYPE_BUY, p.price_open, price, volume);
    bookDeal_(d);
    if (volume >= p.volume - 1e-9) {
      positions.erase(positions.begin() + (long)idx);
    } else {
      p.volume = roundVol_(p.volume - volume);
      p.time_update = Now();
      p.time_update_msc = nowMsc_;
    }
    return d;
  }

  // Execute order `o` (market order or triggered pending) as an opening /
  // netting fill at `price`. Sets o.position_id; returns the deal.
  SimDeal openOrNet_(SimOrder& o, double price, ENUM_DEAL_REASON reason, long long lag_ms) {
    const bool buy = isBuyOrder_(o.type);
    const double vol = o.volume_initial;
    SimPosition* np = (!cfg.hedging && !positions.empty()) ? &positions[0] : nullptr;
    SimDeal d = newDeal_(o, vol, price, reason);
    d.sl = o.sl;
    d.tp = o.tp;
    if (!np) {
      SimPosition p;
      p.ticket = o.ticket;
      p.identifier = o.ticket;
      p.symbol = cfg.symbol;
      p.type = buy ? POSITION_TYPE_BUY : POSITION_TYPE_SELL;
      p.reason = o.reason == ORDER_REASON_EXPERT ? POSITION_REASON_EXPERT : POSITION_REASON_CLIENT;
      p.volume = vol;
      p.price_open = price;
      p.sl = o.sl;
      p.tp = o.tp;
      p.magic = o.magic;
      p.time = p.time_update = Now();
      p.time_msc = p.time_update_msc = nowMsc_;
      p.comment = o.comment;
      p.visible_from_msc = lag_ms > 0 ? nowMsc_ + lag_ms : 0;
      mark_(p);
      positions.push_back(p);
      d.entry = DEAL_ENTRY_IN;
      d.position_id = p.identifier;
    } else if ((np->type == POSITION_TYPE_BUY) == buy) {   // netting: add to the position
      np->price_open = (np->price_open * np->volume + price * vol) / (np->volume + vol);
      np->volume = roundVol_(np->volume + vol);
      if (o.sl != 0.0) np->sl = o.sl;
      if (o.tp != 0.0) np->tp = o.tp;
      np->time_update = Now();
      np->time_update_msc = nowMsc_;
      d.entry = DEAL_ENTRY_IN;
      d.position_id = np->identifier;
    } else {   // netting: reduce / close / reverse
      const double closed = std::min(vol, np->volume);
      d.profit = ProfitFor(np->type == POSITION_TYPE_BUY, np->price_open, price, closed);
      d.position_id = np->identifier;
      if (vol < np->volume - 1e-9) {
        d.entry = DEAL_ENTRY_OUT;
        np->volume = roundVol_(np->volume - vol);
        np->time_update = Now();
        np->time_update_msc = nowMsc_;
      } else if (vol <= np->volume + 1e-9) {
        d.entry = DEAL_ENTRY_OUT;
        positions.erase(positions.begin());
      } else {
        d.entry = DEAL_ENTRY_INOUT;
        np->type = buy ? POSITION_TYPE_BUY : POSITION_TYPE_SELL;
        np->volume = roundVol_(vol - np->volume);
        np->price_open = price;
        np->sl = o.sl;
        np->tp = o.tp;
        np->magic = o.magic;
        np->comment = o.comment;
        np->ticket = o.ticket;   // identifier stays
        np->time = np->time_update = Now();
        np->time_msc = np->time_update_msc = nowMsc_;
        np->visible_from_msc = lag_ms > 0 ? nowMsc_ + lag_ms : 0;
      }
    }
    o.position_id = d.position_id;
    bookDeal_(d);
    return d;
  }

  //--- server-side processing ----------------------------------------
  void expireOrders_() {
    const datetime now = Now();
    std::vector<ulong> tickets;
    for (const SimOrder& o : pending) {
      bool expired = false;
      if (o.type_time == ORDER_TIME_SPECIFIED) expired = o.expiration > 0 && now >= o.expiration;
      else if (o.type_time == ORDER_TIME_DAY) expired = now / 86400 > o.time_setup / 86400;
      else if (o.type_time == ORDER_TIME_SPECIFIED_DAY) expired = o.expiration > 0 && now >= (o.expiration / 86400 + 1) * 86400;
      if (expired) tickets.push_back(o.ticket);
    }
    for (ulong t : tickets) retireOrder_(ordIndex_(t), ORDER_STATE_EXPIRED);
  }

  // Move pending[idx] to history as cancelled/expired; ORDER_DELETE + HISTORY_ADD.
  void retireOrder_(int idx, ENUM_ORDER_STATE state) {
    if (idx < 0) return;
    SimOrder o = pending[(size_t)idx];
    pending.erase(pending.begin() + idx);
    o.state = state;
    o.time_done = Now();
    o.time_done_msc = nowMsc_;
    o.price_current = orderMarketPrice_(o.type);
    historyOrders.push_back(o);
    queueTx_(orderTx_(TRADE_TRANSACTION_ORDER_DELETE, o));
    queueTx_(orderTx_(TRADE_TRANSACTION_HISTORY_ADD, o));
  }

  void stopOut_(size_t idx, double price, bool isSL) {
    const SimPosition p = positions[idx];
    SimOrder o;
    o.ticket = nextOrderTicket_++;
    o.symbol = cfg.symbol;
    o.type = p.type == POSITION_TYPE_BUY ? ORDER_TYPE_SELL : ORDER_TYPE_BUY;
    o.state = ORDER_STATE_FILLED;
    o.reason = isSL ? ORDER_REASON_SL : ORDER_REASON_TP;
    o.volume_initial = p.volume;
    o.volume_current = 0.0;
    o.price_open = isSL ? p.sl : p.tp;
    o.price_current = price;
    o.magic = cfg.sl_deal_magic_zero ? 0 : p.magic;
    o.position_id = p.identifier;
    o.time_setup = o.time_done = Now();
    o.time_setup_msc = o.time_done_msc = nowMsc_;
    o.comment = stopComment_(isSL, isSL ? p.sl : p.tp);
    const SimDeal d = closeVolume_(idx, p.volume, price, o, isSL ? DEAL_REASON_SL : DEAL_REASON_TP);
    historyOrders.push_back(o);
    queueTx_(orderTx_(TRADE_TRANSACTION_HISTORY_ADD, o));
    queueTx_(dealTx_(d));
  }

  void fillPending_(int idx, double price) {
    SimOrder o = pending[(size_t)idx];
    pending.erase(pending.begin() + idx);
    o.state = ORDER_STATE_FILLED;
    o.time_done = Now();
    o.time_done_msc = nowMsc_;
    o.price_current = price;
    const SimDeal d = openOrNet_(o, price,
                                 o.reason == ORDER_REASON_EXPERT ? DEAL_REASON_EXPERT : DEAL_REASON_CLIENT,
                                 cfg.fill_lag_ms);
    o.volume_current = 0.0;
    historyOrders.push_back(o);
    queueTx_(orderTx_(TRADE_TRANSACTION_ORDER_DELETE, o));
    queueTx_(orderTx_(TRADE_TRANSACTION_HISTORY_ADD, o));
    queueTx_(dealTx_(d));
  }

  void serverStep_() {
    expireOrders_();
    const double e = eps_();
    // SL / TP of the positions that existed before this tick's fills
    std::vector<ulong> tickets;
    for (const SimPosition& p : positions) tickets.push_back(p.ticket);
    for (ulong t : tickets) {
      const int idx = posIndex_(t);
      if (idx < 0) continue;
      const SimPosition& p = positions[(size_t)idx];
      if (p.type == POSITION_TYPE_BUY) {
        if (p.sl > 0.0 && bid_ <= p.sl + e) stopOut_((size_t)idx, bid_, true);
        else if (p.tp > 0.0 && bid_ >= p.tp - e) stopOut_((size_t)idx, bid_, false);
      } else {
        if (p.sl > 0.0 && ask_ >= p.sl - e) stopOut_((size_t)idx, ask_, true);
        else if (p.tp > 0.0 && ask_ <= p.tp + e) stopOut_((size_t)idx, ask_, false);
      }
    }
    // pending triggers
    tickets.clear();
    for (const SimOrder& o : pending) tickets.push_back(o.ticket);
    for (ulong t : tickets) {
      const int idx = ordIndex_(t);
      if (idx < 0) continue;
      const SimOrder& o = pending[(size_t)idx];
      switch (o.type) {
        case ORDER_TYPE_BUY_STOP:   if (ask_ >= o.price_open - e) fillPending_(idx, ask_); break;
        case ORDER_TYPE_SELL_STOP:  if (bid_ <= o.price_open + e) fillPending_(idx, bid_); break;
        case ORDER_TYPE_BUY_LIMIT:  if (ask_ <= o.price_open + e) fillPending_(idx, o.price_open); break;
        case ORDER_TYPE_SELL_LIMIT: if (bid_ >= o.price_open - e) fillPending_(idx, o.price_open); break;
        default: break;
      }
    }
  }

  //--- request validation --------------------------------------------
  uint precheck_(bool client) const {
    if (!client) {
      if (!cfg.terminal_connected) return TRADE_RETCODE_CONNECTION;
      if (!cfg.terminal_trade_allowed || !cfg.mql_trade_allowed) return TRADE_RETCODE_CLIENT_DISABLES_AT;
      if (!cfg.account_trade_expert) return TRADE_RETCODE_SERVER_DISABLES_AT;
    }
    if (!cfg.account_trade_allowed || cfg.trade_mode == SYMBOL_TRADE_MODE_DISABLED) return TRADE_RETCODE_TRADE_DISABLED;
    if (!haveTick_) return TRADE_RETCODE_PRICE_OFF;
    if (!SessionOpen(Now())) return TRADE_RETCODE_MARKET_CLOSED;
    return 0;
  }

  uint checkVolume_(double v) const {
    if (!(v > 0.0) || v < cfg.volume_min - 1e-9 || v > cfg.volume_max + 1e-9) return TRADE_RETCODE_INVALID_VOLUME;
    if (cfg.volume_step > 0.0) {
      const double k = v / cfg.volume_step;
      if (std::fabs(k - std::round(k)) > 1e-6) return TRADE_RETCODE_INVALID_VOLUME;
    }
    return 0;
  }

  uint checkOpenDirection_(bool buy) const {
    if (cfg.trade_mode == SYMBOL_TRADE_MODE_CLOSEONLY) return TRADE_RETCODE_CLOSE_ONLY;
    if (cfg.trade_mode == SYMBOL_TRADE_MODE_LONGONLY && !buy) return TRADE_RETCODE_LONG_ONLY;
    if (cfg.trade_mode == SYMBOL_TRADE_MODE_SHORTONLY && buy) return TRADE_RETCODE_SHORT_ONLY;
    return 0;
  }

  uint checkVolumeLimit_(bool buy, double add) const {
    if (cfg.volume_limit <= 0.0) return 0;
    double sum = add;
    for (const SimPosition& p : positions) if ((p.type == POSITION_TYPE_BUY) == buy) sum += p.volume;
    for (const SimOrder& o : pending) if (isBuyOrder_(o.type) == buy) sum += o.volume_current;
    return sum > cfg.volume_limit + 1e-9 ? (uint)TRADE_RETCODE_LIMIT_VOLUME : 0u;
  }

  uint checkExpiration_(ENUM_ORDER_TYPE_TIME tt, datetime expiration) const {
    switch (tt) {
      case ORDER_TIME_GTC:
        return (cfg.expiration_mode & SYMBOL_EXPIRATION_GTC) ? 0u : (uint)TRADE_RETCODE_INVALID_EXPIRATION;
      case ORDER_TIME_DAY:
        return (cfg.expiration_mode & SYMBOL_EXPIRATION_DAY) ? 0u : (uint)TRADE_RETCODE_INVALID_EXPIRATION;
      case ORDER_TIME_SPECIFIED:
        if (!(cfg.expiration_mode & SYMBOL_EXPIRATION_SPECIFIED) || expiration <= Now()) return TRADE_RETCODE_INVALID_EXPIRATION;
        return 0;
      case ORDER_TIME_SPECIFIED_DAY:
        if (!(cfg.expiration_mode & SYMBOL_EXPIRATION_SPECIFIED_DAY) || expiration / 86400 < Now() / 86400) return TRADE_RETCODE_INVALID_EXPIRATION;
        return 0;
    }
    return TRADE_RETCODE_INVALID_EXPIRATION;
  }

  // activation price vs market, and sl/tp vs activation price
  uint checkPendingLevels_(ENUM_ORDER_TYPE type, double price, double sl, double tp) const {
    const double e = eps_(), sd = stopsDist_();
    if (!(price > 0.0) || !normalized_(price)) return TRADE_RETCODE_INVALID_PRICE;
    bool ok = false;
    switch (type) {
      case ORDER_TYPE_BUY_STOP:   ok = price > ask_ + e && price - ask_ >= sd - e; break;
      case ORDER_TYPE_SELL_STOP:  ok = price < bid_ - e && bid_ - price >= sd - e; break;
      case ORDER_TYPE_BUY_LIMIT:  ok = price < ask_ - e && ask_ - price >= sd - e; break;
      case ORDER_TYPE_SELL_LIMIT: ok = price > bid_ + e && price - bid_ >= sd - e; break;
      default: return TRADE_RETCODE_INVALID_ORDER;
    }
    if (!ok) return TRADE_RETCODE_INVALID_PRICE;
    const bool buy = isBuyOrder_(type);
    if (sl != 0.0) {
      if (!(cfg.order_mode & SYMBOL_ORDER_SL) || sl < 0.0 || !normalized_(sl)) return TRADE_RETCODE_INVALID_STOPS;
      if (buy ? !(sl < price - e && price - sl >= sd - e) : !(sl > price + e && sl - price >= sd - e)) return TRADE_RETCODE_INVALID_STOPS;
    }
    if (tp != 0.0) {
      if (!(cfg.order_mode & SYMBOL_ORDER_TP) || tp < 0.0 || !normalized_(tp)) return TRADE_RETCODE_INVALID_STOPS;
      if (buy ? !(tp > price + e && tp - price >= sd - e) : !(tp < price - e && price - tp >= sd - e)) return TRADE_RETCODE_INVALID_STOPS;
    }
    return 0;
  }

  // sl/tp of a position vs the price it would be closed at (BUY: bid, SELL: ask)
  uint checkPositionStops_(bool buy, double sl, bool check_sl, double tp, bool check_tp) const {
    const double e = eps_(), sd = stopsDist_();
    if (check_sl && sl != 0.0) {
      if (!(cfg.order_mode & SYMBOL_ORDER_SL) || sl < 0.0 || !normalized_(sl)) return TRADE_RETCODE_INVALID_STOPS;
      if (buy ? !(sl < bid_ - e && bid_ - sl >= sd - e) : !(sl > ask_ + e && sl - ask_ >= sd - e)) return TRADE_RETCODE_INVALID_STOPS;
    }
    if (check_tp && tp != 0.0) {
      if (!(cfg.order_mode & SYMBOL_ORDER_TP) || tp < 0.0 || !normalized_(tp)) return TRADE_RETCODE_INVALID_STOPS;
      if (buy ? !(tp > bid_ + e && tp - bid_ >= sd - e) : !(tp < ask_ - e && ask_ - tp >= sd - e)) return TRADE_RETCODE_INVALID_STOPS;
    }
    return 0;
  }

  bool pendingFrozen_(const SimOrder& o) const {
    if (cfg.freeze_level_points <= 0) return false;
    double dist = 0.0;
    switch (o.type) {
      case ORDER_TYPE_BUY_STOP:   dist = o.price_open - ask_; break;
      case ORDER_TYPE_SELL_STOP:  dist = bid_ - o.price_open; break;
      case ORDER_TYPE_BUY_LIMIT:  dist = ask_ - o.price_open; break;
      case ORDER_TYPE_SELL_LIMIT: dist = o.price_open - bid_; break;
      default: return false;
    }
    return dist <= freezeDist_() + eps_();
  }

  bool positionFrozen_(const SimPosition& p) const {
    if (cfg.freeze_level_points <= 0) return false;
    const double fd = freezeDist_() + eps_();
    if (p.type == POSITION_TYPE_BUY) {
      if (p.sl > 0.0 && bid_ - p.sl <= fd) return true;
      if (p.tp > 0.0 && p.tp - bid_ <= fd) return true;
    } else {
      if (p.sl > 0.0 && p.sl - ask_ <= fd) return true;
      if (p.tp > 0.0 && ask_ - p.tp <= fd) return true;
    }
    return false;
  }

  //--- request execution ---------------------------------------------
  bool send_(const MqlTradeRequest& rq, MqlTradeResult& rs, bool client) {
    rs = MqlTradeResult();
    rs.request_id = ++requestIdSeq_;
    rs.bid = bid_;
    rs.ask = ask_;
    uint rc = 0;
    bool injected = false;
    if (!client) {
      counters.orderSendCalls++;
      for (Fault& f : faults_) {
        if (f.count <= 0 || (f.action >= 0 && f.action != (int)rq.action)) continue;
        if (f.skip > 0) { f.skip--; continue; }
        if (!injected) { rc = f.retcode; f.count--; injected = true; }
      }
      faults_.erase(std::remove_if(faults_.begin(), faults_.end(), [](const Fault& f) { return f.count <= 0; }),
                    faults_.end());
      if (!injected && onRequest) {
        uint hook_rc = TRADE_RETCODE_REJECT;
        if (!onRequest(rq, hook_rc)) { rc = hook_rc ? hook_rc : (uint)TRADE_RETCODE_REJECT; injected = true; }
      }
    }
    if (!injected) rc = process_(rq, rs, client, true, nullptr);
    const bool ok = rc == TRADE_RETCODE_DONE || rc == TRADE_RETCODE_PLACED;
    rs.retcode = rc;
    rs.comment = RetcodeText(rc);
    if (!ok) {
      rs.deal = 0;
      rs.order = 0;
      rs.volume = 0.0;
      rs.price = 0.0;
      lastError = ERR_TRADE_SEND_FAILED;
    }
    if (!client) { if (ok) counters.orderSendOk++; else counters.orderSendFailed++; }
    SimRequestLogEntry e;
    e.request = rq;
    e.result = rs;
    e.retcode = rc;
    e.ok = ok;
    e.injected = injected;
    e.client = client;
    e.time_msc = nowMsc_;
    e.tick_index = tickIndex_;
    e.context = ctx_;
    requestLog.push_back(e);
    if (ok) {
      MqlTradeTransaction t;
      t.type = TRADE_TRANSACTION_REQUEST;
      queueTx_(t, &rq, &rs);
    }
    refresh_();
    return ok;
  }

  // apply=false: validation only, returns 0 when the request would be accepted.
  // apply=true : executes, returns TRADE_RETCODE_DONE / TRADE_RETCODE_PLACED.
  uint process_(const MqlTradeRequest& rq, MqlTradeResult& rs, bool client, bool apply, double* extraMargin) {
    const uint pre = precheck_(client);
    if (pre) return pre;
    switch (rq.action) {
      case TRADE_ACTION_PENDING: return doPending_(rq, rs, client, apply);
      case TRADE_ACTION_DEAL:    return doDeal_(rq, rs, client, apply, extraMargin);
      case TRADE_ACTION_SLTP:    return doSltp_(rq, rs, apply);
      case TRADE_ACTION_MODIFY:  return doModify_(rq, rs, apply);
      case TRADE_ACTION_REMOVE:  return doRemove_(rq, rs, apply);
      default: return TRADE_RETCODE_INVALID;   // incl. TRADE_ACTION_CLOSE_BY (not simulated)
    }
  }

  uint doPending_(const MqlTradeRequest& rq, MqlTradeResult& rs, bool client, bool apply) {
    if (rq.symbol != cfg.symbol) return TRADE_RETCODE_INVALID;
    const ENUM_ORDER_TYPE t = rq.type;
    const bool stop = t == ORDER_TYPE_BUY_STOP || t == ORDER_TYPE_SELL_STOP;
    const bool limit = t == ORDER_TYPE_BUY_LIMIT || t == ORDER_TYPE_SELL_LIMIT;
    if (!stop && !limit) return TRADE_RETCODE_INVALID_ORDER;   // stop-limit orders are not simulated
    if (stop && !(cfg.order_mode & SYMBOL_ORDER_STOP)) return TRADE_RETCODE_INVALID_ORDER;
    if (limit && !(cfg.order_mode & SYMBOL_ORDER_LIMIT)) return TRADE_RETCODE_INVALID_ORDER;
    const bool buy = isBuyOrder_(t);
    uint rc = checkOpenDirection_(buy);
    if (rc) return rc;
    rc = checkVolume_(rq.volume);
    if (rc) return rc;
    if (!cfg.accept_any_pending_filling && rq.type_filling != ORDER_FILLING_RETURN) return TRADE_RETCODE_INVALID_FILL;
    rc = checkExpiration_(rq.type_time, rq.expiration);
    if (rc) return rc;
    rc = checkPendingLevels_(t, rq.price, rq.sl, rq.tp);
    if (rc) return rc;
    if (cfg.limit_orders > 0 && (int)pending.size() >= cfg.limit_orders) return TRADE_RETCODE_LIMIT_ORDERS;
    rc = checkVolumeLimit_(buy, rq.volume);
    if (rc) return rc;
    if (!apply) return 0;   // no margin check for pendings

    SimOrder o;
    o.ticket = nextOrderTicket_++;
    o.symbol = cfg.symbol;
    o.type = t;
    o.state = ORDER_STATE_PLACED;
    o.type_filling = rq.type_filling;
    o.type_time = rq.type_time;
    o.expiration = rq.expiration;
    o.reason = client ? ORDER_REASON_CLIENT : ORDER_REASON_EXPERT;
    o.volume_initial = o.volume_current = rq.volume;
    o.price_open = rq.price;
    o.sl = rq.sl;
    o.tp = rq.tp;
    o.price_current = orderMarketPrice_(t);
    o.magic = rq.magic;
    o.time_setup = Now();
    o.time_setup_msc = nowMsc_;
    o.comment = rq.comment;
    o.visible_from_msc = (!client && cfg.state_lag_ms > 0) ? nowMsc_ + cfg.state_lag_ms : 0;
    pending.push_back(o);
    queueTx_(orderTx_(TRADE_TRANSACTION_ORDER_ADD, o));
    rs.order = o.ticket;
    rs.volume = rq.volume;
    rs.price = rq.price;
    return cfg.pending_retcode_placed ? TRADE_RETCODE_PLACED : TRADE_RETCODE_DONE;
  }

  SimOrder marketOrder_(const MqlTradeRequest& rq, double price, bool client) {
    SimOrder o;
    o.ticket = nextOrderTicket_++;
    o.symbol = cfg.symbol;
    o.type = rq.type;
    o.state = ORDER_STATE_FILLED;
    o.type_filling = rq.type_filling;
    o.reason = client ? ORDER_REASON_CLIENT : ORDER_REASON_EXPERT;
    o.volume_initial = rq.volume;
    o.volume_current = 0.0;
    o.price_open = price;
    o.price_current = price;
    o.sl = rq.sl;
    o.tp = rq.tp;
    o.magic = rq.magic;
    o.time_setup = o.time_done = Now();
    o.time_setup_msc = o.time_done_msc = nowMsc_;
    o.comment = rq.comment;
    return o;
  }

  uint doDeal_(const MqlTradeRequest& rq, MqlTradeResult& rs, bool client, bool apply, double* extraMargin) {
    const ENUM_ORDER_TYPE t = rq.type;
    if (t != ORDER_TYPE_BUY && t != ORDER_TYPE_SELL) return TRADE_RETCODE_INVALID_ORDER;
    if (!(cfg.order_mode & SYMBOL_ORDER_MARKET)) return TRADE_RETCODE_INVALID_ORDER;
    const bool buy = t == ORDER_TYPE_BUY;
    const double price = buy ? ask_ : bid_;   // market execution: request price and deviation are ignored
    bool fill_ok = false;
    switch (rq.type_filling) {
      case ORDER_FILLING_FOK: fill_ok = (cfg.filling_mode & SYMBOL_FILLING_FOK) != 0; break;
      case ORDER_FILLING_IOC: fill_ok = (cfg.filling_mode & SYMBOL_FILLING_IOC) != 0; break;
      case ORDER_FILLING_RETURN:
        fill_ok = cfg.accept_return_for_market || (cfg.filling_mode & (SYMBOL_FILLING_FOK | SYMBOL_FILLING_IOC)) == 0;
        break;
      default: fill_ok = false; break;
    }

    if (rq.position != 0) {   // close / partially close one position
      const int idx = posIndex_(rq.position);
      if (idx < 0) return TRADE_RETCODE_POSITION_CLOSED;
      if (!SymbolKnown(rq.symbol)) return TRADE_RETCODE_INVALID;
      const SimPosition& p = positions[(size_t)idx];
      if ((p.type == POSITION_TYPE_BUY) == buy) return TRADE_RETCODE_INVALID;   // must be the opposite direction
      if (!fill_ok) return TRADE_RETCODE_INVALID_FILL;
      const uint rcv = checkVolume_(rq.volume);
      if (rcv) return rcv;
      if (rq.volume > p.volume + 1e-9) return TRADE_RETCODE_INVALID_CLOSE_VOLUME;
      if (!apply) return 0;
      SimOrder o = marketOrder_(rq, price, client);
      o.sl = o.tp = 0.0;
      o.position_id = p.identifier;
      const SimDeal d = closeVolume_((size_t)idx, rq.volume, price, o,
                                     client ? DEAL_REASON_CLIENT : DEAL_REASON_EXPERT);
      historyOrders.push_back(o);
      queueTx_(orderTx_(TRADE_TRANSACTION_HISTORY_ADD, o));
      queueTx_(dealTx_(d));
      rs.order = o.ticket;
      rs.deal = d.ticket;
      rs.volume = rq.volume;
      rs.price = price;
      return TRADE_RETCODE_DONE;
    }

    // open (hedging) or net (netting)
    if (rq.symbol != cfg.symbol) return TRADE_RETCODE_INVALID;
    if (!fill_ok) return TRADE_RETCODE_INVALID_FILL;
    uint rc = checkVolume_(rq.volume);
    if (rc) return rc;
    const SimPosition* np = (!cfg.hedging && !positions.empty()) ? &positions[0] : nullptr;
    const bool opposite = np && (np->type == POSITION_TYPE_BUY) != buy;
    double newExposure = rq.volume;                       // volume that needs fresh margin
    if (opposite) newExposure = std::max(0.0, rq.volume - np->volume);
    if (newExposure > 1e-9) {
      rc = checkOpenDirection_(buy);
      if (rc) return rc;
      rc = checkPositionStops_(buy, rq.sl, true, rq.tp, true);
      if (rc) return rc;
      rc = checkVolumeLimit_(buy, opposite ? newExposure : rq.volume);
      if (rc) return rc;
      const double need = MarginFor(newExposure, price);
      const double freed = opposite ? MarginFor(np->volume, np->price_open) : 0.0;
      if (extraMargin) *extraMargin = need - freed;
      if (Margin() - freed + need > Equity() + 1e-9) return TRADE_RETCODE_NO_MONEY;
    }
    if (!apply) return 0;
    SimOrder o = marketOrder_(rq, price, client);
    const SimDeal d = openOrNet_(o, price, client ? DEAL_REASON_CLIENT : DEAL_REASON_EXPERT,
                                 client ? 0 : cfg.state_lag_ms);
    historyOrders.push_back(o);
    queueTx_(orderTx_(TRADE_TRANSACTION_HISTORY_ADD, o));
    queueTx_(dealTx_(d));
    rs.order = o.ticket;
    rs.deal = d.ticket;
    rs.volume = rq.volume;
    rs.price = price;
    return TRADE_RETCODE_DONE;
  }

  uint doSltp_(const MqlTradeRequest& rq, MqlTradeResult& rs, bool apply) {
    int idx = -1;
    if (rq.position != 0) idx = posIndex_(rq.position);
    else if (!cfg.hedging) idx = (positions.empty() || rq.symbol != cfg.symbol) ? -1 : 0;
    else return TRADE_RETCODE_INVALID;   // hedging accounts need the position ticket
    if (idx < 0) return TRADE_RETCODE_POSITION_CLOSED;
    if (!SymbolKnown(rq.symbol)) return TRADE_RETCODE_INVALID;
    SimPosition& p = positions[(size_t)idx];
    const bool sl_same = same_(rq.sl, p.sl), tp_same = same_(rq.tp, p.tp);
    if (sl_same && tp_same) return TRADE_RETCODE_NO_CHANGES;
    if (positionFrozen_(p)) return TRADE_RETCODE_FROZEN;
    const uint rc = checkPositionStops_(p.type == POSITION_TYPE_BUY, rq.sl, !sl_same, rq.tp, !tp_same);
    if (rc) return rc;
    if (!apply) return 0;
    p.sl = rq.sl;
    p.tp = rq.tp;
    p.time_update = Now();
    p.time_update_msc = nowMsc_;
    queueTx_(positionTx_(p));
    rs.volume = p.volume;
    return TRADE_RETCODE_DONE;
  }

  uint doModify_(const MqlTradeRequest& rq, MqlTradeResult& rs, bool apply) {
    const int idx = ordIndex_(rq.order);
    if (idx < 0) return TRADE_RETCODE_INVALID;
    SimOrder& o = pending[(size_t)idx];
    if (same_(rq.price, o.price_open) && same_(rq.sl, o.sl) && same_(rq.tp, o.tp) && rq.type_time == o.type_time &&
        rq.expiration == o.expiration)
      return TRADE_RETCODE_NO_CHANGES;
    if (pendingFrozen_(o)) return TRADE_RETCODE_FROZEN;
    uint rc = checkExpiration_(rq.type_time, rq.expiration);
    if (rc) return rc;
    rc = checkPendingLevels_(o.type, rq.price, rq.sl, rq.tp);
    if (rc) return rc;
    if (!apply) return 0;
    o.price_open = rq.price;
    o.sl = rq.sl;
    o.tp = rq.tp;
    o.type_time = rq.type_time;
    o.expiration = rq.expiration;
    queueTx_(orderTx_(TRADE_TRANSACTION_ORDER_UPDATE, o));
    rs.order = o.ticket;
    rs.volume = o.volume_current;
    rs.price = o.price_open;
    return TRADE_RETCODE_DONE;
  }

  uint doRemove_(const MqlTradeRequest& rq, MqlTradeResult& rs, bool apply) {
    const int idx = ordIndex_(rq.order);
    if (idx < 0) return TRADE_RETCODE_INVALID;
    if (pendingFrozen_(pending[(size_t)idx])) return TRADE_RETCODE_FROZEN;
    if (!apply) return 0;
    rs.order = rq.order;
    retireOrder_(idx, ORDER_STATE_CANCELED);
    return TRADE_RETCODE_DONE;
  }

  //--- private state --------------------------------------------------
  InitHandler        hInit_;
  DeinitHandler      hDeinit_;
  VoidHandler        hTick_;
  VoidHandler        hTimer_;
  TransactionHandler hTrans_;

  long long nowMsc_ = 0;
  long long startMsc_ = 0;
  double    bid_ = 0;
  double    ask_ = 0;
  bool      haveTick_ = false;
  MqlTick   lastTick_;
  int       tickIndex_ = 0;

  bool        running_ = false;
  bool        shuttingDown_ = false;
  bool        removeRequested_ = false;
  bool        stopFlag_ = false;
  int         depth_ = 0;
  const char* ctx_ = "";

  long long timerPeriodMs_ = 0;
  long long timerNextMs_ = 0;

  ulong nextOrderTicket_ = 0;
  ulong nextDealTicket_ = 0;
  ulong nextCalendarId_ = 1;
  uint  requestIdSeq_ = 0;

  std::deque<size_t> txQueue_;   // indices into transactionLog
  std::vector<Fault> faults_;
};

inline Sim& TheSim() {
  static Sim sim;
  return sim;
}

//+------------------------------------------------------------------+
//| SIM_BIND_EA(sim): bind whichever of OnInit / OnDeinit / OnTick / |
//| OnTimer / OnTradeTransaction the EA defines ("int OnInit()" and  |
//| "void OnInit()" both work). Use at function scope, after the EA  |
//| has been included.                                               |
//+------------------------------------------------------------------+
namespace sim_bind_fallback_ {
struct absent {};
template <class... A> absent OnInit(const A&...) { return absent(); }
template <class... A> absent OnDeinit(const A&...) { return absent(); }
template <class... A> absent OnTick(const A&...) { return absent(); }
template <class... A> absent OnTimer(const A&...) { return absent(); }
template <class... A> absent OnTradeTransaction(const A&...) { return absent(); }

template <class F>
Sim::InitHandler wrap_init(F f) {
  typedef decltype(f()) R;
  if constexpr (std::is_same<R, absent>::value) return Sim::InitHandler();
  else if constexpr (std::is_void<R>::value) return [f]() -> int { f(); return 0; };
  else return [f]() -> int { return (int)f(); };
}
template <class F>
Sim::DeinitHandler wrap_deinit(F f) {
  if constexpr (std::is_same<decltype(f(0)), absent>::value) return Sim::DeinitHandler();
  else return [f](int reason) { f(reason); };
}
template <class F>
Sim::VoidHandler wrap_void(F f) {
  if constexpr (std::is_same<decltype(f()), absent>::value) return Sim::VoidHandler();
  else return [f]() { f(); };
}
template <class F>
Sim::TransactionHandler wrap_trans(F f) {
  typedef decltype(f(std::declval<const MqlTradeTransaction&>(), std::declval<const MqlTradeRequest&>(),
                     std::declval<const MqlTradeResult&>())) R;
  if constexpr (std::is_same<R, absent>::value) return Sim::TransactionHandler();
  else return [f](const MqlTradeTransaction& t, const MqlTradeRequest& rq, const MqlTradeResult& rs) { f(t, rq, rs); };
}
}  // namespace sim_bind_fallback_

#define SIM_BIND_EA(sim_)                                                                          \
  do {                                                                                             \
    using namespace sim_bind_fallback_;                                                            \
    (sim_).BindHandlers(                                                                           \
        wrap_init([]() { return OnInit(); }),                                                      \
        wrap_deinit([](int sim_reason_) { return OnDeinit(sim_reason_); }),                        \
        wrap_void([]() { return OnTick(); }),                                                      \
        wrap_void([]() { return OnTimer(); }),                                                     \
        wrap_trans([](const MqlTradeTransaction& sim_t_, const MqlTradeRequest& sim_rq_,           \
                      const MqlTradeResult& sim_rs_) {                                             \
          return OnTradeTransaction(sim_t_, sim_rq_, sim_rs_);                                     \
        }));                                                                                       \
  } while (0)

#endif  // SIM_H_INCLUDED
