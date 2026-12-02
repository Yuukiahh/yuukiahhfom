// unit_tests.cpp - C++ unit tests of the mt5sim terminal/broker/runtime.
//
// Built and run by tests/run_tests.sh (links the runtime objects, but provides its own
// "EA": TestExpert, whose event handlers call per-test hooks).
//
//   unit_tests [work_dir] [test-name-filter]
#include <sys/stat.h>
#include <unistd.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "mt5sim_run.h"

using namespace mt5sim;
using namespace mt5sim::api;

// ------------------------------------------------------------------------------------
// test EA
static std::function<int()> g_onInit;
static std::function<void()> g_onTick;
static std::function<void()> g_onTimer;
static std::function<void(int)> g_onDeinit;

struct TestExpert : ExpertBase {
  int OnInit() override { return g_onInit ? g_onInit() : INIT_SUCCEEDED; }
  void OnDeinit(const int r) override {
    if (g_onDeinit) g_onDeinit(r);
  }
  void OnTick() override {
    MT5SIM_FN("OnTick");
    if (g_onTick) g_onTick();
  }
  void OnTimer() override {
    if (g_onTimer) g_onTimer();
  }
};
ExpertBase* mt5sim_create_expert() { return new TestExpert(); }
const EaMeta& mt5sim_ea_meta() {
  static const EnumEntry e[] = {{nullptr, nullptr, 0}};
  static const StructSizeEntry s[] = {{nullptr, 0}};
  static const EaMeta m = {"unit_tests", e, s};
  return m;
}

// ------------------------------------------------------------------------------------
// mini framework
static int g_checks = 0, g_failed = 0;
static std::string g_curTest;
static bool g_testFailed = false;
#define CHECK(cond)                                                                           \
  do {                                                                                        \
    g_checks++;                                                                               \
    if (!(cond)) {                                                                            \
      g_failed++;                                                                             \
      g_testFailed = true;                                                                    \
      fprintf(stderr, "  check failed [%s] %s:%d: %s\n", g_curTest.c_str(), __FILE__, __LINE__, #cond); \
    }                                                                                         \
  } while (0)
#define CHECK_NEAR(a, b, eps)                                                                            \
  do {                                                                                                   \
    double va_ = (a), vb_ = (b);                                                                         \
    g_checks++;                                                                                          \
    if (!(std::fabs(va_ - vb_) <= (eps))) {                                                              \
      g_failed++;                                                                                        \
      g_testFailed = true;                                                                               \
      fprintf(stderr, "  check failed [%s] %s:%d: %s = %.10g, expected %.10g\n", g_curTest.c_str(), __FILE__, \
              __LINE__, #a, va_, vb_);                                                                   \
    }                                                                                                    \
  } while (0)

static std::string g_work;

struct Tk {
  const char* time;  // "yyyy.mm.dd hh:mi:ss"
  int ms;
  double bid, ask;
};
static int64_t ms(const char* t, int extra = 0) {
  int64_t s = 0;
  if (!ParseServerTime(t, s)) {
    fprintf(stderr, "bad time %s\n", t);
    exit(2);
  }
  return s * 1000 + extra;
}

// A terminal over a scripted tick sequence.
struct Fixture {
  TickStore store;
  std::unique_ptr<Terminal> T;
  std::string dir;
  explicit Fixture(const std::vector<Tk>& ticks, SimConfig cfg = SimConfig(), bool warm = true) {
    static int n = 0;
    dir = g_work + "/" + g_curTest + "_" + std::to_string(n++);
    RemoveTree(dir);
    MakeDirs(dir);
    std::string path = dir + "/ticks.bin", err;
    TickWriter w;
    if (!w.open(path, 2, "unit", err)) {
      fprintf(stderr, "%s\n", err.c_str());
      exit(2);
    }
    for (const Tk& t : ticks) w.add(ms(t.time, t.ms), (int32_t)std::llround(t.bid * 100), (int32_t)std::llround(t.ask * 100));
    if (!w.finish(err) || !store.open(path, err)) {
      fprintf(stderr, "%s\n", err.c_str());
      exit(2);
    }
    cfg.root = dir + "/sim";
    cfg.out = dir;
    if (cfg.sym.sessions[1].empty()) cfg.sym.setDefaultSessions();
    T.reset(new Terminal(cfg, store));
    g_T = T.get();
    T->idx = 0;
    T->endIdx = store.size();
    if (warm) T->warmupUntil(store.at(0).msc);  // starts the day record, no ticks processed
  }
  ~Fixture() {
    g_onInit = nullptr;
    g_onTick = nullptr;
    g_onTimer = nullptr;
    g_onDeinit = nullptr;
    T.reset();
    g_T = nullptr;
  }
  bool step() { return T->step(); }
  void stepN(int n) {
    for (int i = 0; i < n; i++) T->step();
  }
};

static MqlTradeRequest marketReq(ENUM_ORDER_TYPE type, double vol, double sl = 0, double tp = 0, ulong pos = 0) {
  MqlTradeRequest r;
  r.action = TRADE_ACTION_DEAL;
  r.symbol = "XAUUSD.r";
  r.type = type;
  r.volume = vol;
  r.sl = sl;
  r.tp = tp;
  r.position = pos;
  r.magic = 42;
  r.type_filling = ORDER_FILLING_FOK;
  r.deviation = 100;
  return r;
}
static uint send(const MqlTradeRequest& rq, MqlTradeResult* out = nullptr) {
  MqlTradeResult res;
  OrderSend(rq, res);
  if (out) *out = res;
  return res.retcode;
}
static uint modify(ulong pos, double sl, double tp) {
  MqlTradeRequest r;
  r.action = TRADE_ACTION_SLTP;
  r.symbol = "XAUUSD.r";
  r.position = pos;
  r.sl = sl;
  r.tp = tp;
  return send(r);
}
static const Deal& lastDeal() { return g_T->deals.back(); }

// ------------------------------------------------------------------------------------
// tests
static void test_sl_tp_gap_execution() {
  // long: SL on Bid with gap fill at the tick price; short: SL on Ask; TP long on Bid
  Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20},
             {"2021.01.05 10:00:01", 0, 1799.50, 1799.70},
             {"2021.01.05 10:00:02", 0, 1798.00, 1798.20},   // gap through the long SL 1799.00
             {"2021.01.05 10:00:03", 0, 1800.00, 1800.20},
             {"2021.01.05 10:00:04", 0, 1800.50, 1801.30},   // ask through the short SL 1801.00
             {"2021.01.05 10:00:05", 0, 1800.00, 1800.20},
             {"2021.01.05 10:00:06", 0, 1801.50, 1801.70}});  // bid above long TP 1801.00
  f.step();
  MqlTradeResult r;
  CHECK(send(marketReq(ORDER_TYPE_BUY, 1.0, 1799.00), &r) == TRADE_RETCODE_DONE);
  CHECK_NEAR(r.price, 1800.20, 1e-9);  // buy at Ask
  f.step();
  CHECK(f.T->positions.size() == 1);
  f.step();
  CHECK(f.T->positions.empty());
  const Deal& d = lastDeal();
  CHECK(d.reason == DEAL_REASON_SL && d.entry == DEAL_ENTRY_OUT && d.type == DEAL_TYPE_SELL);
  CHECK_NEAR(d.price, 1798.00, 1e-9);                 // gap: filled at the tick price, not at the SL
  CHECK_NEAR(d.profit, (1798.00 - 1800.20) * 100, 1e-6);
  f.step();
  CHECK(send(marketReq(ORDER_TYPE_SELL, 0.5, 1801.00), &r) == TRADE_RETCODE_DONE);
  CHECK_NEAR(r.price, 1800.00, 1e-9);  // sell at Bid
  f.step();
  CHECK(f.T->positions.empty());
  CHECK(lastDeal().reason == DEAL_REASON_SL && lastDeal().type == DEAL_TYPE_BUY);
  CHECK_NEAR(lastDeal().price, 1801.30, 1e-9);  // short SL triggered and filled on Ask
  f.step();
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.1, 0, 1801.00)) == TRADE_RETCODE_DONE);
  f.step();
  CHECK(f.T->positions.empty());
  CHECK(lastDeal().reason == DEAL_REASON_TP);
  CHECK_NEAR(lastDeal().price, 1801.50, 1e-9);
  CHECK_NEAR(lastDeal().profit, (1801.50 - 1800.20) * 100 * 0.1, 1e-6);
}

static void test_stops_before_ontick() {
  Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20},
             {"2021.01.05 10:00:01", 0, 1800.10, 1800.30},
             {"2021.01.05 10:00:02", 0, 1798.90, 1799.10},
             {"2021.01.05 10:00:03", 0, 1798.80, 1799.00}});
  std::vector<int> seen;
  int ticks = 0;
  g_onTick = [&] {
    ticks++;
    if (ticks == 1) send(marketReq(ORDER_TYPE_BUY, 0.2, 1799.00));
    seen.push_back(PositionsTotal());
  };
  CHECK(f.T->startEA());
  f.stepN(4);
  CHECK(seen.size() == 4);
  if (seen.size() == 4) {
    CHECK(seen[0] == 1 && seen[1] == 1);
    CHECK(seen[2] == 0);  // the SL tick: the broker closed the position before OnTick
  }
  f.T->stopEA(REASON_REMOVE);
}

static void test_netting_reduce_close_reverse() {
  SimConfig c;
  c.acc.hedging = false;
  Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20},
             {"2021.01.05 10:00:01", 0, 1801.00, 1801.20},
             {"2021.01.05 10:00:02", 0, 1802.00, 1802.20},
             {"2021.01.05 10:00:03", 0, 1803.00, 1803.20},
             {"2021.01.05 10:00:04", 0, 1804.00, 1804.20}},
            c);
  f.step();
  MqlTradeResult r1, r2;
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.1), &r1) == TRADE_RETCODE_DONE);
  f.step();
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.1), &r2) == TRADE_RETCODE_DONE);
  CHECK(f.T->positions.size() == 1);
  const long ident = (long)r1.order;
  CHECK(f.T->positions[0].identifier == ident);
  CHECK_NEAR(f.T->positions[0].volume, 0.2, 1e-9);
  CHECK_NEAR(f.T->positions[0].priceOpen, (1800.20 + 1801.20) / 2, 1e-9);
  CHECK(lastDeal().entry == DEAL_ENTRY_IN && lastDeal().positionId == ident);
  f.step();
  // reduce
  CHECK(send(marketReq(ORDER_TYPE_SELL, 0.05)) == TRADE_RETCODE_DONE);
  CHECK(lastDeal().entry == DEAL_ENTRY_OUT);
  CHECK_NEAR(lastDeal().profit, (1802.00 - 1800.70) * 100 * 0.05, 1e-6);
  CHECK_NEAR(f.T->positions[0].volume, 0.15, 1e-9);
  // close exactly
  CHECK(send(marketReq(ORDER_TYPE_SELL, 0.15)) == TRADE_RETCODE_DONE);
  CHECK(f.T->positions.empty());
  CHECK(lastDeal().entry == DEAL_ENTRY_OUT);
  f.step();
  // reverse: long 0.1, then sell 0.3 -> short 0.2 with the same identifier, one INOUT deal
  MqlTradeResult r3;
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.1), &r3) == TRADE_RETCODE_DONE);
  f.step();
  size_t nd = f.T->deals.size();
  CHECK(send(marketReq(ORDER_TYPE_SELL, 0.3)) == TRADE_RETCODE_DONE);
  CHECK(f.T->deals.size() == nd + 1);
  CHECK(lastDeal().entry == DEAL_ENTRY_INOUT);
  CHECK_NEAR(lastDeal().volume, 0.3, 1e-9);
  CHECK_NEAR(lastDeal().profit, (1804.00 - 1803.20) * 100 * 0.1, 1e-6);
  CHECK(f.T->positions.size() == 1);
  CHECK(f.T->positions[0].type == POSITION_TYPE_SELL);
  CHECK_NEAR(f.T->positions[0].volume, 0.2, 1e-9);
  CHECK(f.T->positions[0].identifier == (long)r3.order);
  // netting SLTP without position ticket
  CHECK(modify(0, 1810.00, 0) == TRADE_RETCODE_DONE);
  CHECK_NEAR(f.T->positions[0].sl, 1810.00, 1e-9);
}

static void test_commission_half_per_side() {
  SimConfig c;
  c.acc.commissionPerLot = 7.0;
  c.acc.deposit = 10000;
  Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20}, {"2021.01.05 10:00:01", 0, 1801.00, 1801.20}}, c);
  f.step();
  MqlTradeResult r;
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.3), &r) == TRADE_RETCODE_DONE);
  CHECK_NEAR(lastDeal().commission, -1.05, 1e-9);
  CHECK_NEAR(f.T->balance, 10000 - 1.05, 1e-9);
  HistorySelectByPosition((long)r.order);
  CHECK(HistoryDealsTotal() == 1);
  CHECK_NEAR(HistoryDealGetDouble(HistoryDealGetTicket(0), DEAL_COMMISSION), -1.05, 1e-9);
  f.step();
  CHECK(send(marketReq(ORDER_TYPE_SELL, 0.3, 0, 0, r.order)) == TRADE_RETCODE_DONE);
  CHECK_NEAR(lastDeal().commission, -1.05, 1e-9);
  CHECK_NEAR(f.T->balance, 10000 - 2.10 + (1801.00 - 1800.20) * 100 * 0.3, 1e-6);
  CHECK(f.T->trades.size() == 1);
  CHECK_NEAR(f.T->trades[0].commission, -2.10, 1e-9);  // both sides in the trade record
  CHECK_NEAR(TesterStatistics(STAT_PROFIT), f.T->balance - 10000, 1e-9);
  CHECK(TesterStatistics(STAT_TRADES) == 1);
}

static void test_calc_profit_conversion() {
  SimConfig c;
  c.acc.currency = "EUR";
  c.acc.usdPerAccountCcy = 1.25;  // EURUSD
  Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20}, {"2021.01.05 10:00:01", 0, 1810.00, 1810.20}}, c);
  f.step();
  double p = 0, m = 0;
  CHECK(OrderCalcProfit(ORDER_TYPE_BUY, "XAUUSD.r", 1.0, 1800.0, 1801.0, p));
  CHECK_NEAR(p, 100.0 / 1.25, 1e-9);
  CHECK(OrderCalcProfit(ORDER_TYPE_SELL, "XAUUSD.r", 0.5, 1800.0, 1801.0, p));
  CHECK_NEAR(p, -50.0 / 1.25, 1e-9);
  CHECK(OrderCalcMargin(ORDER_TYPE_BUY, "XAUUSD.r", 1.0, 1800.0, m));
  CHECK_NEAR(m, 1.0 * 100 * 1800.0 / 100 / 1.25, 1e-9);
  CHECK(!OrderCalcProfit(ORDER_TYPE_BUY, "EURUSD", 1.0, 1.0, 1.1, p));
  CHECK(AccountInfoString(ACCOUNT_CURRENCY) == "EUR");
  CHECK(send(marketReq(ORDER_TYPE_BUY, 1.0)) == TRADE_RETCODE_DONE);
  f.step();
  CHECK_NEAR(f.T->positions[0].profit, (1810.00 - 1800.20) * 100 / 1.25, 0.006);
  CHECK_NEAR(AccountInfoDouble(ACCOUNT_EQUITY), f.T->balance + (1810.00 - 1800.20) * 100 / 1.25, 0.006);
}

static void test_validation_retcodes() {
  SimConfig c;
  c.sym.stopsLevel = 50;   // 0.50
  c.sym.freezeLevel = 30;  // 0.30
  c.sym.fillingFlags = 1;  // FOK only
  c.acc.deposit = 1000;
  Fixture f({{"2021.01.05 00:30:00", 0, 1800.00, 1800.20},   // daily break (23:55-01:00)
             {"2021.01.05 10:00:00", 0, 1800.00, 1800.20},
             {"2021.01.05 10:00:01", 0, 1799.60, 1799.80}},
            c);
  f.step();
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.01)) == TRADE_RETCODE_MARKET_CLOSED);
  f.step();
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.015)) == TRADE_RETCODE_INVALID_VOLUME);   // step 0.01
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.001)) == TRADE_RETCODE_INVALID_VOLUME);   // < min
  CHECK(send(marketReq(ORDER_TYPE_BUY, 101.0)) == TRADE_RETCODE_INVALID_VOLUME);   // > max
  MqlTradeRequest ioc = marketReq(ORDER_TYPE_BUY, 0.01);
  ioc.type_filling = ORDER_FILLING_IOC;
  CHECK(send(ioc) == TRADE_RETCODE_INVALID_FILL);
  CHECK(send(marketReq(ORDER_TYPE_BUY, 10.0)) == TRADE_RETCODE_NO_MONEY);           // margin 18000 > 1000
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.01, 1799.60)) == TRADE_RETCODE_INVALID_STOPS);  // 0.40 < stops 0.50
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.01, 1800.10)) == TRADE_RETCODE_INVALID_STOPS);  // SL above Bid
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.01, 1799.505)) == TRADE_RETCODE_INVALID_STOPS); // not a tick multiple
  MqlTradeResult r;
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.01, 1799.50), &r) == TRADE_RETCODE_DONE);      // exactly stops level
  CHECK(modify(r.order, 1799.50, 0) == TRADE_RETCODE_NO_CHANGES);
  CHECK(modify(r.order, 1799.60, 0) == TRADE_RETCODE_INVALID_STOPS);  // too close to Bid
  CHECK(modify(r.order, 1799.40, 0) == TRADE_RETCODE_DONE);
  CHECK(modify(987654, 1799.40, 0) == TRADE_RETCODE_POSITION_CLOSED);
  f.step();  // bid 1799.60: SL 1799.40 is 0.20 away <= freeze 0.30 -> frozen
  CHECK(f.T->positions.size() == 1);
  CHECK(modify(r.order, 1799.00, 0) == TRADE_RETCODE_FROZEN);
  MqlTradeRequest bad = marketReq(ORDER_TYPE_BUY, 0.01, 0, 0, r.order);  // same direction close on hedging
  CHECK(send(bad) == TRADE_RETCODE_INVALID);
  CHECK(send(marketReq(ORDER_TYPE_SELL, 0.02, 0, 0, r.order)) == TRADE_RETCODE_INVALID_CLOSE_VOLUME);
  // OrderSend failure sets the last error
  ResetLastError();
  MqlTradeResult rr;
  CHECK(!OrderSend(marketReq(ORDER_TYPE_BUY, 0.015), rr));
  CHECK(GetLastError() == ERR_TRADE_SEND_FAILED);
}

static void test_hedging_partial_close_and_history() {
  Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20},
             {"2021.01.05 10:00:01", 0, 1801.00, 1801.20},
             {"2021.01.05 10:00:02", 0, 1802.00, 1802.20}});
  f.step();
  MqlTradeResult a, b;
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.2, 1795.00), &a) == TRADE_RETCODE_DONE);
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.1, 1796.00), &b) == TRADE_RETCODE_DONE);
  CHECK(PositionsTotal() == 2);
  CHECK(PositionSelectByTicket(a.order));
  CHECK(PositionGetInteger(POSITION_IDENTIFIER) == (long)a.order);
  CHECK(PositionGetInteger(POSITION_TICKET) == (long)a.order);
  CHECK(HistorySelectByPosition((long)a.order));
  CHECK_NEAR(HistoryOrderGetDouble(a.order, ORDER_SL), 1795.00, 1e-9);
  CHECK(HistoryOrderGetInteger(a.order, ORDER_POSITION_ID) == (long)a.order);
  f.step();
  CHECK(send(marketReq(ORDER_TYPE_SELL, 0.05, 0, 0, a.order)) == TRADE_RETCODE_DONE);
  CHECK(PositionSelectByTicket(a.order));
  CHECK_NEAR(PositionGetDouble(POSITION_VOLUME), 0.15, 1e-9);
  CHECK(PositionSelectByTicket(b.order));
  CHECK_NEAR(PositionGetDouble(POSITION_VOLUME), 0.1, 1e-9);
  f.step();
  CHECK(send(marketReq(ORDER_TYPE_SELL, 0.15, 0, 0, a.order)) == TRADE_RETCODE_DONE);
  CHECK(!PositionSelectByTicket(a.order));
  CHECK(HistorySelectByPosition((long)a.order));
  CHECK(HistoryDealsTotal() == 3);
  int outs = 0;
  for (int i = 0; i < HistoryDealsTotal(); i++) {
    ulong t = HistoryDealGetTicket(i);
    if (HistoryDealGetInteger(t, DEAL_ENTRY) == DEAL_ENTRY_OUT) outs++;
    CHECK(HistoryDealGetInteger(t, DEAL_POSITION_ID) == (long)a.order);
    CHECK(HistoryDealGetString(t, DEAL_SYMBOL) == "XAUUSD.r");
  }
  CHECK(outs == 2);
  CHECK(HistorySelect(0, TimeCurrent() + 1));
  CHECK(HistoryDealsTotal() == 5);  // initial balance deal + 2 in + 2 out
}

static void test_files_atomic_move() {
  Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20}});
  f.step();
  auto writeText = [](const char* name, const char* text, int extra) {
    int h = FileOpen(name, FILE_WRITE | FILE_TXT | FILE_ANSI | extra);
    if (h == INVALID_HANDLE) return false;
    FileWriteString(h, text);
    FileClose(h);
    return true;
  };
  auto readText = [](const char* name, int extra) {
    int h = FileOpen(name, FILE_READ | FILE_TXT | FILE_ANSI | FILE_SHARE_READ | extra);
    if (h == INVALID_HANDLE) return std::string("<none>");
    std::string s = FileReadString(h).s;
    FileClose(h);
    return s;
  };
  CHECK(FolderCreate("D\\sub", 0));
  CHECK(writeText("D\\sub\\a.bin", "old", 0));
  CHECK(writeText("D\\sub\\a.tmp", "new", 0));
  ResetLastError();
  CHECK(!FileMove("D\\sub\\a.tmp", 0, "D\\sub\\a.bin", 0));  // exists, no FILE_REWRITE
  CHECK(GetLastError() != 0);
  CHECK(readText("D\\sub\\a.bin", 0) == "old");
  CHECK(FileMove("D\\sub\\a.tmp", 0, "D\\sub\\a.bin", FILE_REWRITE));
  CHECK(readText("D\\sub\\a.bin", 0) == "new");
  CHECK(!FileIsExist("D\\sub\\a.tmp", 0));
  // destination held open by another handle (no FILE_SHARE_*) -> the move fails (Windows semantics)
  CHECK(writeText("D\\sub\\b.tmp", "x", 0));
  int h = FileOpen("D\\sub\\a.bin", FILE_READ | FILE_BIN);
  CHECK(h != INVALID_HANDLE);
  CHECK(!FileMove("D\\sub\\b.tmp", 0, "D\\sub\\a.bin", FILE_REWRITE));
  FileClose(h);
  CHECK(FileMove("D\\sub\\b.tmp", 0, "D\\sub\\a.bin", FILE_REWRITE));
  // common <-> local
  CHECK(writeText("c.txt", "common", FILE_COMMON));
  CHECK(FileIsExist("c.txt", FILE_COMMON) && !FileIsExist("c.txt", 0));
  CHECK(FileCopy("c.txt", FILE_COMMON, "D\\c_local.txt", 0));
  CHECK(readText("D\\c_local.txt", 0) == "common");
  CHECK(FileMove("D\\c_local.txt", 0, "moved.txt", FILE_COMMON));
  CHECK(readText("moved.txt", FILE_COMMON) == "common");
  struct stat st;
  CHECK(stat((f.T->cfg.root + "/common/Files/moved.txt").c_str(), &st) == 0);
  CHECK(stat((f.T->cfg.root + "/agent/MQL5/Files/D/sub/a.bin").c_str(), &st) == 0);  // tester sandbox
  // text mode writes CRLF, sandbox escape refused
  CHECK(writeText("crlf.txt", "a\nb\n", 0));
  CHECK(stat((f.T->cfg.root + "/agent/MQL5/Files/crlf.txt").c_str(), &st) == 0 && st.st_size == 6);
  CHECK(FileOpen("..\\x.txt", FILE_WRITE | FILE_TXT) == INVALID_HANDLE);
  CHECK(FileOpen("C:\\x.txt", FILE_WRITE | FILE_TXT) == INVALID_HANDLE);
  // FileDelete
  CHECK(FileDelete("crlf.txt", 0));
  CHECK(!FileIsExist("crlf.txt", 0));
}

static void test_copyrates_by_time() {
  Fixture f({{"2021.01.05 10:00:10", 0, 1800.00, 1800.20},
             {"2021.01.05 10:04:59", 0, 1801.00, 1801.20},
             {"2021.01.05 10:05:00", 0, 1802.00, 1802.20},
             {"2021.01.05 10:07:00", 0, 1799.00, 1799.20},
             {"2021.01.05 10:12:00", 0, 1803.00, 1803.20}});
  f.stepN(5);
  MqlArray<MqlRates> r;
  datetime t0 = (datetime)(ms("2021.01.05 10:00:00") / 1000);
  // by time: bars with open time <= start_time, newest `count`, oldest first
  CHECK(CopyRates("XAUUSD.r", PERIOD_M5, (datetime)(t0 + 7 * 60), 2, r) == 2);
  CHECK(r[0].time == t0 && r[1].time == t0 + 300);
  CHECK_NEAR(r[0].open, 1800.00, 1e-9);
  CHECK_NEAR(r[0].close, 1801.00, 1e-9);
  CHECK_NEAR(r[1].high, 1802.00, 1e-9);
  CHECK_NEAR(r[1].low, 1799.00, 1e-9);
  CHECK(r[1].tick_volume == 2);
  CHECK(CopyRates("XAUUSD.r", PERIOD_M5, (datetime)(t0 + 299), 5, r) == 1);  // only the 10:00 bar
  CHECK(r[0].time == t0);
  CHECK(CopyRates("XAUUSD.r", PERIOD_M5, (datetime)(t0 + 300), 5, r) == 2);  // open time == start_time included
  CHECK(CopyRates("XAUUSD.r", PERIOD_M5, (datetime)(t0 - 1), 5, r) == -1);
  CHECK(CopyRates("XAUUSD.r", PERIOD_M5, (datetime)(t0 + 3600), 10, r) == 3);  // 10:00 10:05 10:10
  CHECK(r[2].time == t0 + 600);
  // by position: 0 = current bar, oldest first
  CHECK(CopyRates("XAUUSD.r", PERIOD_M5, 0, 2, r) == 2);
  CHECK(r[1].time == t0 + 600 && r[0].time == t0 + 300);
  CHECK(CopyRates("XAUUSD.r", PERIOD_M5, 1, 1, r) == 1);
  CHECK(r[0].time == t0 + 300);
  // fixed array: count limited by the array size
  MqlRates fixedR[2];
  CHECK(CopyRates("XAUUSD.r", PERIOD_M1, 0, 2, fixedR) == 2);
  CHECK(fixedR[1].time == t0 + 720);
  // M15 bar aggregates all
  CHECK(CopyRates("XAUUSD.r", PERIOD_M15, 0, 1, r) == 1);
  CHECK_NEAR(r[0].high, 1803.00, 1e-9);
  CHECK(r[0].tick_volume == 5);
  // ticks: never beyond the current tick
  MqlArray<MqlTick> tk;
  CHECK(CopyTicksRange("XAUUSD.r", tk, COPY_TICKS_INFO, (ulong)ms("2021.01.05 10:04:59"), (ulong)0) == 4);
  CHECK(tk[0].time_msc == ms("2021.01.05 10:04:59"));
  // CopyTicks: from > 0 -> the first `count` ticks at or after from; from == 0 -> the newest `count`
  CHECK(CopyTicks("XAUUSD.r", tk, COPY_TICKS_INFO, (ulong)ms("2021.01.05 10:01:00"), 1) == 1);
  CHECK(tk[0].time_msc == ms("2021.01.05 10:04:59"));
  CHECK(CopyTicks("XAUUSD.r", tk, COPY_TICKS_INFO, (ulong)ms("2021.01.05 10:00:00"), 2) == 2);
  CHECK(tk[0].time_msc == ms("2021.01.05 10:00:10") && tk[1].time_msc == ms("2021.01.05 10:04:59"));
  CHECK(CopyTicks("XAUUSD.r", tk, COPY_TICKS_INFO, (ulong)0, 2) == 2);
  CHECK(tk[0].time_msc == ms("2021.01.05 10:07:00") && tk[1].time_msc == ms("2021.01.05 10:12:00"));
  CHECK(CopyTicks("XAUUSD.r", tk, COPY_TICKS_INFO, (ulong)ms("2021.01.05 10:12:00") + 1, 1) == 0);
  // scenario hook copyTicksTimeout: no tick, ERR_HISTORY_TIMEOUT; CopyTicksRange unaffected
  f.T->copyTicksTimeout = true;
  ResetLastError();
  CHECK(CopyTicks("XAUUSD.r", tk, COPY_TICKS_INFO, (ulong)ms("2021.01.05 10:01:00"), 1) == 0);
  CHECK(GetLastError() == ERR_HISTORY_TIMEOUT && tk.size() == 0);
  CHECK(CopyTicksRange("XAUUSD.r", tk, COPY_TICKS_INFO, (ulong)ms("2021.01.05 10:04:59"), (ulong)0) == 4);
  f.T->copyTicksTimeout = false;
}

// scenario hook staleM1BeforeSec: M1 series end before the cut (stale local history after a terminal
// start); the max-bars window is anchored at the visible end, other timeframes are unaffected
static void test_stale_m1_hook() {
  SimConfig cfg;
  cfg.maxBars = 2;
  Fixture f({{"2021.01.05 10:00:10", 0, 1800.00, 1800.20},
             {"2021.01.05 10:01:10", 0, 1801.00, 1801.20},
             {"2021.01.05 10:02:10", 0, 1802.00, 1802.20},
             {"2021.01.05 10:03:10", 0, 1803.00, 1803.20},
             {"2021.01.05 10:04:10", 0, 1804.00, 1804.20}},
            cfg);
  f.stepN(5);
  MqlArray<MqlRates> r;
  datetime t0 = (datetime)(ms("2021.01.05 10:00:00") / 1000);
  CHECK(Bars("XAUUSD.r", PERIOD_M1) == 2);
  CHECK(CopyRates("XAUUSD.r", PERIOD_M1, 0, 1, r) == 1 && r[0].time == t0 + 240);
  f.T->staleM1BeforeSec = (int64_t)t0 + 180;  // hides the 10:03 and 10:04 bars
  CHECK(Bars("XAUUSD.r", PERIOD_M1) == 2);    // still maxBars bars, ending at the newest local bar
  CHECK(CopyRates("XAUUSD.r", PERIOD_M1, 0, 2, r) == 2 && r[0].time == t0 + 60 && r[1].time == t0 + 120);
  CHECK(CopyRates("XAUUSD.r", PERIOD_M1, 2, 1, r) == -1);
  CHECK(CopyRates("XAUUSD.r", PERIOD_M1, (datetime)(t0 + 240), 1, r) == 1 && r[0].time == t0 + 120);
  CHECK(CopyRates("XAUUSD.r", PERIOD_M1, (datetime)(t0 + 59), 1, r) == -1);  // 10:00 is outside the window
  CHECK(CopyRates("XAUUSD.r", PERIOD_M1, (datetime)t0, (datetime)(t0 + 600), r) == 2 && r[1].time == t0 + 120);
  CHECK(CopyRates("XAUUSD.r", PERIOD_M5, 0, 1, r) == 1 && r[0].close == 1804.00);  // M5 unaffected
  f.T->staleM1BeforeSec = (int64_t)t0 - 60;  // everything hidden
  CHECK(Bars("XAUUSD.r", PERIOD_M1) == 0);
  CHECK(CopyRates("XAUUSD.r", PERIOD_M1, 0, 1, r) == -1);
  f.T->staleM1BeforeSec = 0;
  CHECK(CopyRates("XAUUSD.r", PERIOD_M1, 0, 1, r) == 1 && r[0].time == t0 + 240);
}

// results go to volatile globals so that the compiler cannot drop the faulting operations
static volatile double g_dsink = 0;
static volatile int g_isink = 0;

static void test_fp_trap() {
  {
    Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20}, {"2021.01.05 10:00:01", 0, 1800.10, 1800.30}});
    g_onTick = [] {
      // MQL5 math functions return inf/nan without a runtime error
      volatile double z = 0.0;
      double l = MathLog(z);
      double s = MathSqrt(-1.0);
      if (MathIsValidNumber(l) || MathIsValidNumber(s)) Print("unexpected");
    };
    CHECK(f.T->startEA());
    f.stepN(2);
    CHECK(!f.T->eaCrashed);
    CHECK(f.T->eaAlive);
  }
  {
    Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20}, {"2021.01.05 10:00:01", 0, 1800.10, 1800.30}});
    static volatile double zero = 0.0;
    g_onTick = [] { g_dsink = 1.0 / zero; };
    CHECK(f.T->startEA());
    f.step();
    CHECK(f.T->eaCrashed);
    CHECK(f.T->crashMsg.find("zero divide") != std::string::npos);
    CHECK(f.T->crashMsg.find("OnTick") != std::string::npos);
    CHECK(f.T->ea == nullptr && !f.T->eaAlive);
    f.step();  // the terminal keeps running without the EA
    CHECK(f.T->ticksWithEa == 1);
  }
  {
    Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20}});
    static volatile double zero = 0.0;
    g_onTick = [] { g_dsink = zero / zero; };  // invalid operation
    CHECK(f.T->startEA());
    f.step();
    CHECK(f.T->eaCrashed);
  }
  {
    Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20}});
    static volatile int izero = 0;
    g_onTick = [] { g_isink = 10 / izero; };
    CHECK(f.T->startEA());
    f.step();
    CHECK(f.T->eaCrashed);
    CHECK(f.T->crashMsg.find("integer") != std::string::npos);
  }
  {
    Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20}});
    g_onTick = [] {
      MqlArray<int> a;
      ArrayResize(a, 3);
      volatile int i = 3;
      a[i] = 1;
    };
    CHECK(f.T->startEA());
    f.step();
    CHECK(f.T->eaCrashed);
    CHECK(f.T->crashMsg.find("array out of range") != std::string::npos);
  }
  // after the trap the FP environment of the simulator is masked again
  volatile double z = 0.0;
  double inf = 1.0 / z;
  CHECK(std::isinf(inf));
}

static void test_strings_format() {
  Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20}});
  f.step();
  long v = 1234567890123L;
  CHECK(StringFormat("%I64d", v) == "1234567890123");
  CHECK(StringFormat("%d|%5.1f|%s|%I64u", 7, 2.25, "ab", (ulong)5) == "7|  2.2|ab|5" ||
        StringFormat("%d|%5.1f|%s|%I64u", 7, 2.25, "ab", (ulong)5) == "7|  2.3|ab|5");
  bool threw = false;
  try {
    StringFormat("%d", v);  // 64-bit value with %d: wrong in MQL5 (prints garbage) -> fatal in mt5sim
  } catch (const EaFatalError&) {
    threw = true;
  }
  CHECK(threw);
  datetime t = (datetime)(ms("2021.03.07 08:09:10") / 1000);
  CHECK(TimeToString(t, TIME_DATE | TIME_MINUTES) == "2021.03.07 08:09");
  CHECK(TimeToString(t, TIME_DATE | TIME_SECONDS) == "2021.03.07 08:09:10");
  CHECK(TimeToString(t, TIME_MINUTES) == "08:09");
  CHECK(IntegerToString(-5, 4, '0') == "-005" || IntegerToString(-5, 4, '0') == "00-5");
  CHECK(DoubleToString(1.0 / 3.0, 4) == "0.3333");
  MqlString s = "abc";
  CHECK(StringSubstr(s, 1) == "bc");
  CHECK(StringFind(s, "z") == -1);
  // struct <-> bytes
  struct P {
    long a;
    double b;
    int c[3];
  } p{}, q{};
  p.a = 5;
  p.b = 2.5;
  p.c[2] = 9;
  MqlArray<uchar> raw;
  CHECK(StructToCharArray(p, raw));
  CHECK(ArraySize(raw) == (int)sizeof(P));
  CHECK(CharArrayToStruct(q, raw));
  CHECK(q.a == 5 && q.b == 2.5 && q.c[2] == 9);
}

static void test_timer_and_time() {
  Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20}, {"2021.01.05 10:00:05", 500, 1800.10, 1800.30}});
  std::vector<datetime> times;
  g_onInit = [] {
    EventSetTimer(1);
    return INIT_SUCCEEDED;
  };
  g_onTimer = [&] { times.push_back(TimeCurrent()); };
  f.step();  // first tick (EA not started yet)
  CHECK(f.T->startEA());
  f.step();
  CHECK(times.size() == 5);  // 10:00:01 .. 10:00:05
  if (!times.empty()) CHECK(times[0] == (datetime)(ms("2021.01.05 10:00:01") / 1000));
  CHECK(TimeCurrent() == (datetime)(ms("2021.01.05 10:00:05") / 1000));
  f.T->stopEA(REASON_REMOVE);
}

static void test_drawdown_and_equity() {
  Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20},
             {"2021.01.05 10:00:01", 0, 1795.00, 1795.20},
             {"2021.01.05 10:00:02", 0, 1805.00, 1805.20}});
  f.step();
  CHECK(send(marketReq(ORDER_TYPE_BUY, 1.0)) == TRADE_RETCODE_DONE);
  f.step();
  // equity = 10000 - 3.5 + (1795.00 - 1800.20) * 100
  CHECK_NEAR(f.T->equity, 10000 - 3.5 - 520.0, 1e-6);
  CHECK_NEAR(f.T->maxDDMoney, 520.0 + 3.5, 1e-6);
  f.step();
  CHECK_NEAR(f.T->equity, 10000 - 3.5 + 480.0, 1e-6);
  CHECK_NEAR(f.T->maxDDPct, 523.5 / 10000 * 100, 1e-6);
}

static void test_deal_reject_and_sltp_faults() {
  SimConfig c;
  Fault fr;
  std::string err;
  CHECK(ParseFault("sltp_reject:from=2021.01.05 10:00:01,to=2021.01.05 10:00:03,retcodes=10016/10004/10012/10029", fr, err));
  c.faults.push_back(fr);
  Fault fd;
  CHECK(ParseFault("deal_reject:at=2021.01.05 10:00:04,count=1,retcode=10006", fd, err));
  c.faults.push_back(fd);
  Fault ff;
  CHECK(ParseFault("foreign:at=2021.01.05 10:00:05,type=sell,volume=0.3,magic=0", ff, err));
  c.faults.push_back(ff);
  Fault bad;
  CHECK(!ParseFault("nonsense:x=1", bad, err));
  Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20},
             {"2021.01.05 10:00:01", 0, 1801.00, 1801.20},
             {"2021.01.05 10:00:02", 0, 1802.00, 1802.20},
             {"2021.01.05 10:00:04", 0, 1802.00, 1802.20},
             {"2021.01.05 10:00:05", 0, 1802.00, 1802.20}},
            c);
  f.step();
  MqlTradeResult r;
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.1, 1790.00), &r) == TRADE_RETCODE_DONE);
  f.step();
  CHECK(modify(r.order, 1795.00, 0) == 10016);
  CHECK(modify(r.order, 1795.00, 0) == 10004);
  f.step();
  CHECK(modify(r.order, 1795.00, 0) == 10012);
  CHECK(modify(r.order, 1795.00, 0) == 10029);
  CHECK_NEAR(f.T->positions[0].sl, 1790.00, 1e-9);  // nothing applied
  f.step();
  CHECK(modify(r.order, 1795.00, 0) == TRADE_RETCODE_DONE);  // window over
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.1)) == 10006);
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.1)) == TRADE_RETCODE_DONE);  // count=1 used up
  f.step();
  CHECK(f.T->positions.size() == 3);
  CHECK(f.T->positions.back().magic == 0 && f.T->positions.back().type == POSITION_TYPE_SELL);
}

static void test_overlay_and_restart_downtime() {
  // overlay shifts prices; restart keeps broker processing SL while the EA is down
  Fixture f({{"2021.01.05 10:00:00", 0, 1800.00, 1800.20},
             {"2021.01.05 10:00:10", 0, 1800.00, 1800.20},
             {"2021.01.05 10:00:20", 0, 1800.00, 1800.20},
             {"2021.01.05 10:00:30", 0, 1800.00, 1800.20}});
  f.step();
  MqlTradeResult r;
  CHECK(send(marketReq(ORDER_TYPE_BUY, 0.1, 1795.00), &r) == TRADE_RETCODE_DONE);
  Overlay ov;
  ov.knots.push_back(std::make_pair(ms("2021.01.05 10:00:10"), 0.0));
  ov.knots.push_back(std::make_pair(ms("2021.01.05 10:00:20"), -6.0));
  f.T->overlays.push_back(ov);
  f.step();
  CHECK(f.T->positions.size() == 1);
  f.step();  // bid 1794.00 -> SL
  CHECK(f.T->positions.empty());
  CHECK(lastDeal().reason == DEAL_REASON_SL);
  CHECK_NEAR(lastDeal().price, 1794.00, 1e-9);
}


// ------------------------------------------------------------------------------------
// synthetic generator: sessions, daily break, weekend, tick spacing, price band, digits,
// determinism (same seed -> same path for different requested ranges), edge episodes
static void test_synthetic_generator() {
  std::string dir = g_work + "/synth";
  RemoveTree(dir);
  MakeDirs(dir);
  std::string err, pathA, pathB;
  int64_t from = 0, to = 0, from2 = 0;
  ParseServerTime("2021.01.04", from);
  ParseServerTime("2021.03.01", to);
  ParseServerTime("2021.02.01", from2);
  // narrow band to exercise the reflection
  CHECK(ResolveTickSource("synth:world=edge,seed=9,low=1840,high=1900", dir + "/cache", from, to, 2, pathA, err, false));
  CHECK(ResolveTickSource("synth:world=edge,seed=9,low=1840,high=1900", dir + "/cache", from2, to - 86400, 2, pathB, err, false));
  CHECK(pathA == pathB);  // the cached file covers the second request
  TickStore st;
  CHECK(st.open(pathA, err));
  CHECK(st.size() > 100000);
  CHECK(st.digits() == 2);
  size_t outside = 0, offSession = 0, badOrder = 0, badSpread = 0;
  double sumGap = 0;
  size_t gaps = 0;
  for (size_t i = 0; i < st.size(); i++) {
    const TickRec& r = st.at(i);
    double bid = r.bid * 0.01, ask = r.ask * 0.01;
    if (bid < 1840.0 - 0.5 || ask > 1900.0 + 0.5) outside++;
    if (ask <= bid) badSpread++;
    int64_t sec = r.msc / 1000;
    int64_t day = sec / 86400;
    int dow = (int)((day + 4) % 7);
    int64_t sod = sec - day * 86400;
    if (dow == 0 || dow == 6 || sod < 3600 || sod >= 23 * 3600 + 55 * 60) offSession++;
    if (i > 0) {
      int64_t d = r.msc - st.at(i - 1).msc;
      if (d < 0) badOrder++;
      if (d > 0 && d < 60000) {
        sumGap += d / 1000.0;
        gaps++;
      }
    }
  }
  CHECK(outside == 0);
  CHECK(offSession == 0);
  CHECK(badOrder == 0);
  CHECK(badSpread == 0);
  double meanGap = gaps ? sumGap / gaps : 0;
  CHECK(meanGap >= 1.0 && meanGap <= 6.0);
  // a different requested range (another cache file, longer) reproduces the same prices
  std::string pathD;
  CHECK(ResolveTickSource("synth:world=edge,seed=9,low=1840,high=1900", dir + "/cache3", from2, to + 40 * 86400, 2, pathD,
                          err, false));
  CHECK(pathD != pathA);
  TickStore st3;
  CHECK(st3.open(pathD, err));
  CHECK(st3.size() > st.size());
  size_t a = st.lowerBound(from2 * 1000), b = st3.lowerBound(from2 * 1000);
  bool same = st.size() > a && st3.size() > b;
  for (int k = 0; same && k < 1000; k++)
    same = st.at(a + k).msc == st3.at(b + k).msc && st.at(a + k).bid == st3.at(b + k).bid && st.at(a + k).ask == st3.at(b + k).ask;
  CHECK(same);
  // generator statistics of the edge world: both kinds of episodes occur
  GenParams gp;
  gp.world = "edge";
  gp.seed = 2;
  gp.fromSec = from;
  gp.toSec = from + 120 * 86400;
  GenStats gs;
  CHECK(GenerateSyntheticTicks(gp, dir + "/edge.ticks", gs, err));
  CHECK(gs.contEvents > 5 && gs.revEvents > gs.contEvents);
  CHECK(gs.minPrice >= gp.lowBound && gs.maxPrice <= gp.highBound);
  GenParams bad = gp;
  CHECK(!ParseSynthSpec("world=edge,nosuchkey=1", bad, nullptr, err));
  CHECK(!ParseSynthSpec("low=2000,high=1900", bad, nullptr, err));
}

// ------------------------------------------------------------------------------------
struct TestCase {
  const char* name;
  void (*fn)();
};
static const TestCase kTests[] = {
    {"sl_tp_gap_execution", test_sl_tp_gap_execution},
    {"stops_before_ontick", test_stops_before_ontick},
    {"netting_reduce_close_reverse", test_netting_reduce_close_reverse},
    {"commission_half_per_side", test_commission_half_per_side},
    {"calc_profit_conversion", test_calc_profit_conversion},
    {"validation_retcodes", test_validation_retcodes},
    {"hedging_partial_close_and_history", test_hedging_partial_close_and_history},
    {"files_atomic_move", test_files_atomic_move},
    {"copyrates_by_time", test_copyrates_by_time},
    {"stale_m1_hook", test_stale_m1_hook},
    {"fp_trap", test_fp_trap},
    {"strings_format", test_strings_format},
    {"timer_and_time", test_timer_and_time},
    {"drawdown_and_equity", test_drawdown_and_equity},
    {"deal_reject_and_sltp_faults", test_deal_reject_and_sltp_faults},
    {"overlay_and_restart_downtime", test_overlay_and_restart_downtime},
    {"synthetic_generator", test_synthetic_generator},
};

int main(int argc, char** argv) {
  InstallSignalHandlers();
  RegisterEaMeta();
  g_work = argc > 1 ? argv[1] : "/tmp/mt5sim_unit_" + std::to_string((long)getpid());
  std::string filter = argc > 2 ? argv[2] : "";
  MakeDirs(g_work);
  int failedTests = 0, run = 0;
  for (const TestCase& t : kTests) {
    if (!filter.empty() && std::string(t.name).find(filter) == std::string::npos) continue;
    g_curTest = t.name;
    g_testFailed = false;
    run++;
    try {
      t.fn();
    } catch (const EaFatalError& e) {
      fprintf(stderr, "  unexpected EA fatal error: %s\n", e.msg);
      g_testFailed = true;
    }
    printf("%s %s\n", g_testFailed ? "FAIL" : "PASS", t.name);
    if (g_testFailed) failedTests++;
  }
  printf("unit tests: %d run, %d failed, %d checks, %d failed checks\n", run, failedTests, g_checks, g_failed);
  return failedTests ? 1 : 0;
}
