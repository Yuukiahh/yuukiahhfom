// Scenario tests for GoldStraddleScalper.mq5, run against the broker simulator.
// Build: see run_tests.sh.  Exit code 0 = all scenarios passed.
#include "mql5_shim.h"
#include "ea.gen.inc"
#include "adapter.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <vector>

// ---------------------------------------------------------------- test framework
static int g_checks = 0, g_failed = 0, g_scenarioFailed = 0;
static std::string g_scenario;

#define CHECK(cond) do { ++g_checks; if(!(cond)) { ++g_failed; ++g_scenarioFailed; \
   std::printf("    FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while(0)
#define CHECK_NEAR(a,b) do { ++g_checks; double _a=(a), _b=(b); if(std::fabs(_a-_b)>1e-6) { ++g_failed; ++g_scenarioFailed; \
   std::printf("    FAIL %s:%d  %s = %.5f, expected %s = %.5f\n", __FILE__, __LINE__, #a, _a, #b, _b); } } while(0)
#define CHECK_EQ(a,b) do { ++g_checks; long long _a=(long long)(a), _b=(long long)(b); if(_a!=_b) { ++g_failed; ++g_scenarioFailed; \
   std::printf("    FAIL %s:%d  %s = %lld, expected %s = %lld\n", __FILE__, __LINE__, #a, _a, #b, _b); } } while(0)

// ---------------------------------------------------------------- input defaults
// Inputs are plain globals in the test build; every scenario starts from the
// defaults of the .mq5 file (captured once at program start).
struct Inputs
  {
   double EntryDistance, StopLoss, TakeProfit, TrailStart, TrailDistance, TrailStep;
   int    TrailMinIntervalMs;
   ENUM_GSS_LOT_MODE LotMode;
   double Lots, RiskPercent, MaxSpread;
   bool   CancelOnSpread;
   int    NoTradeBeforeEndMin, NoTradeAfterStartMin, ClosePosBeforeEndMin;
   bool   UseTimeWindow;
   string TimeStart, TimeEnd;
   int    MaxTickAgeSec;
   double DailyLossLimit, DailyProfitTarget;
   int    MaxTradesPerDay, MaxConsecLosses, CooldownMinutes;
   double MinEquity;
   int    MaxRequestsPerDay;
   bool   UseNewsFilter;
   int    NewsMinutesBefore, NewsMinutesAfter;
   long   Magic;
   string CommentText;
   int    SlippagePoints;
   bool   DeletePendingsOnRemove, ShowPanel, VerboseLog;
  };

static Inputs CaptureInputs()
  {
   Inputs i;
   i.EntryDistance=InpEntryDistance; i.StopLoss=InpStopLoss; i.TakeProfit=InpTakeProfit;
   i.TrailStart=InpTrailStart; i.TrailDistance=InpTrailDistance; i.TrailStep=InpTrailStep;
   i.TrailMinIntervalMs=InpTrailMinIntervalMs; i.LotMode=InpLotMode; i.Lots=InpLots;
   i.RiskPercent=InpRiskPercent; i.MaxSpread=InpMaxSpread; i.CancelOnSpread=InpCancelOnSpread;
   i.NoTradeBeforeEndMin=InpNoTradeBeforeEndMin; i.NoTradeAfterStartMin=InpNoTradeAfterStartMin;
   i.ClosePosBeforeEndMin=InpClosePosBeforeEndMin; i.UseTimeWindow=InpUseTimeWindow;
   i.TimeStart=InpTimeStart; i.TimeEnd=InpTimeEnd; i.MaxTickAgeSec=InpMaxTickAgeSec;
   i.DailyLossLimit=InpDailyLossLimit; i.DailyProfitTarget=InpDailyProfitTarget;
   i.MaxTradesPerDay=InpMaxTradesPerDay; i.MaxConsecLosses=InpMaxConsecLosses;
   i.CooldownMinutes=InpCooldownMinutes; i.MinEquity=InpMinEquity;
   i.MaxRequestsPerDay=InpMaxRequestsPerDay; i.UseNewsFilter=InpUseNewsFilter;
   i.NewsMinutesBefore=InpNewsMinutesBefore; i.NewsMinutesAfter=InpNewsMinutesAfter;
   i.Magic=InpMagic; i.CommentText=InpComment; i.SlippagePoints=InpSlippagePoints;
   i.DeletePendingsOnRemove=InpDeletePendingsOnRemove; i.ShowPanel=InpShowPanel;
   i.VerboseLog=InpVerboseLog;
   return i;
  }

static void ApplyInputs(const Inputs &i)
  {
   InpEntryDistance=i.EntryDistance; InpStopLoss=i.StopLoss; InpTakeProfit=i.TakeProfit;
   InpTrailStart=i.TrailStart; InpTrailDistance=i.TrailDistance; InpTrailStep=i.TrailStep;
   InpTrailMinIntervalMs=i.TrailMinIntervalMs; InpLotMode=i.LotMode; InpLots=i.Lots;
   InpRiskPercent=i.RiskPercent; InpMaxSpread=i.MaxSpread; InpCancelOnSpread=i.CancelOnSpread;
   InpNoTradeBeforeEndMin=i.NoTradeBeforeEndMin; InpNoTradeAfterStartMin=i.NoTradeAfterStartMin;
   InpClosePosBeforeEndMin=i.ClosePosBeforeEndMin; InpUseTimeWindow=i.UseTimeWindow;
   InpTimeStart=i.TimeStart; InpTimeEnd=i.TimeEnd; InpMaxTickAgeSec=i.MaxTickAgeSec;
   InpDailyLossLimit=i.DailyLossLimit; InpDailyProfitTarget=i.DailyProfitTarget;
   InpMaxTradesPerDay=i.MaxTradesPerDay; InpMaxConsecLosses=i.MaxConsecLosses;
   InpCooldownMinutes=i.CooldownMinutes; InpMinEquity=i.MinEquity;
   InpMaxRequestsPerDay=i.MaxRequestsPerDay; InpUseNewsFilter=i.UseNewsFilter;
   InpNewsMinutesBefore=i.NewsMinutesBefore; InpNewsMinutesAfter=i.NewsMinutesAfter;
   InpMagic=i.Magic; InpComment=i.CommentText; InpSlippagePoints=i.SlippagePoints;
   InpDeletePendingsOnRemove=i.DeletePendingsOnRemove; InpShowPanel=i.ShowPanel;
   InpVerboseLog=i.VerboseLog;
  }

static Inputs g_defaults;

// ---------------------------------------------------------------- scenario driver
// A small clock so scenarios read naturally: Tk(bid, ask) advances time by `stepMs`.
struct Driver
  {
   long long ms;       // current time in ms since epoch
   long long stepMs;
   Driver() : ms(0), stepMs(100) {}
   void Begin(const SimConfig &cfg, long long startSec)
     {
      ApplyInputs(g_defaults);
      A_Reset(cfg, startSec);
      ms=startSec*1000LL;
     }
   int Start() { return A_Start(); }
   void Tk(double bid, double ask)
     {
      ms+=stepMs;
      A_Tick(bid, ask, ms);
     }
   void TkAt(double bid, double ask, long long atMs)
     {
      ms=atMs;
      A_Tick(bid, ask, ms);
     }
   // repeat the same quote for `durationMs`
   void Hold(double bid, double ask, long long durationMs)
     {
      long long end=ms+durationMs;
      while(ms<end)
         Tk(bid, ask);
     }
  };

static long long g_t0 = 0;

static void RunScenario(const char *name, const std::function<void()> &fn)
  {
   g_scenario=name;
   g_scenarioFailed=0;
   int before=g_checks;
   fn();
   std::printf("%s  %-52s (%d checks)\n", g_scenarioFailed==0 ? "PASS" : "FAIL", name, g_checks-before);
  }

// convenience
static const double SP = 0.10;   // spread seen in the videos

// ================================================================ scenarios

// 1) The pair is placed exactly as measured in video 1:
//    quote 3772.93/3773.03 -> BUY STOP 3773.63 (SL 3772.63), SELL STOP 3772.33 (SL 3773.33)
static void S_VideoPairLevels()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0);
   CHECK_EQ(d.Start(), INIT_SUCCEEDED);
   d.Tk(3772.93, 3773.03);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
   PendingInfo b=A_Pending(ORDER_TYPE_BUY_STOP), s=A_Pending(ORDER_TYPE_SELL_STOP);
   CHECK_NEAR(b.price, 3773.63); CHECK_NEAR(b.sl, 3772.63); CHECK_NEAR(b.tp, 0.0); CHECK_NEAR(b.volume, 0.10);
   CHECK_NEAR(s.price, 3772.33); CHECK_NEAR(s.sl, 3773.33); CHECK_NEAR(s.tp, 0.0); CHECK_NEAR(s.volume, 0.10);
   CHECK_EQ(b.magic, InpMagic); CHECK_EQ(s.magic, InpMagic);
   CHECK_NEAR(b.price-s.price, 1.30);              // 2 x 0.60 + spread 0.10, as measured
   CHECK_EQ(A_RequestCount(), 2);
   // other measured pairs from the videos
   struct { double bid, ask, buy, sell; } v[] = {
      {3773.86, 3773.96, 3774.56, 3773.26},
      {3772.63, 3772.73, 3773.33, 3772.03},
      {3775.85, 3775.95, 3776.55, 3775.25},
      {3776.65, 3776.75, 3777.35, 3776.05},
      {3580.26, 3580.36, 3580.96, 3579.66},
   };
   for(auto &x : v)
     {
      Driver e; e.Begin(cfg, g_t0); e.Start(); e.Tk(x.bid, x.ask);
      CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).price, x.buy);
      CHECK_NEAR(A_Pending(ORDER_TYPE_SELL_STOP).price, x.sell);
      CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).sl, x.buy-1.00);
      CHECK_NEAR(A_Pending(ORDER_TYPE_SELL_STOP).sl, x.sell+1.00);
     }
  }

// 2) Pending orders are static: price wandering inside the band for 60 s changes nothing.
static void S_PendingsAreStatic()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   ulong tb=A_Pending(ORDER_TYPE_BUY_STOP).ticket, ts=A_Pending(ORDER_TYPE_SELL_STOP).ticket;
   double path[] = {0.10, 0.25, 0.40, 0.55, 0.30, 0.00, -0.20, -0.45, -0.55, -0.10, 0.20};
   for(int rep=0; rep<55; rep++)
      for(double off : path)
         d.Tk(3772.93+off, 3773.03+off);
   CHECK_EQ(A_Pending(ORDER_TYPE_BUY_STOP).ticket, tb);
   CHECK_EQ(A_Pending(ORDER_TYPE_SELL_STOP).ticket, ts);
   CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).price, 3773.63);
   CHECK_NEAR(A_Pending(ORDER_TYPE_SELL_STOP).price, 3772.33);
   CHECK_EQ(A_RequestCount(), 2);                 // nothing but the two placements
   CHECK_EQ(A_CountPositions(), 0);
  }

// 3) Video 2, first trade: BUY 3579.67, SL 3579.87 at bid 3580.37, exit 3580.26 = +5.90
static void S_Video2Trade1()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3578.97, 3579.07);                         // -> BUY STOP 3579.67 / SELL STOP 3578.37
   CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).price, 3579.67);
   d.Tk(3579.30, 3579.40);
   d.Tk(3579.57, 3579.67);                         // ask touches the buy stop -> filled at 3579.67
   CHECK_EQ(A_CountPositions(), 1);
   PositionInfo p=A_Position(0);
   CHECK_EQ(p.type, POSITION_TYPE_BUY);
   CHECK_NEAR(p.open, 3579.67); CHECK_NEAR(p.sl, 3578.67); CHECK_NEAR(p.volume, 0.10);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);   // opposite order deleted at once
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   // no trailing while profit <= 0.50
   int req=A_RequestCount();
   d.Tk(3579.90, 3580.00);
   d.Tk(3580.17, 3580.27);                         // profit exactly 0.50 -> still nothing
   CHECK_EQ(A_RequestCount(), req);
   CHECK_NEAR(A_Position(0).sl, 3578.67);
   d.Tk(3580.18, 3580.28);                         // profit 0.51 -> SL = bid - 0.50 = entry + 0.01
   CHECK_NEAR(A_Position(0).sl, 3579.68);
   d.Tk(3580.37, 3580.47);                         // measured in the video: SL 3579.87
   CHECK_NEAR(A_Position(0).sl, 3579.87);
   d.Tk(3580.30, 3580.40);                         // pullback: SL must not move
   CHECK_NEAR(A_Position(0).sl, 3579.87);
   d.Tk(3580.76, 3580.86);                         // high of the move -> SL 3580.26
   CHECK_NEAR(A_Position(0).sl, 3580.26);
   double bal=A_Balance();
   d.Tk(3580.50, 3580.60);
   d.Tk(3580.26, 3580.36);                         // SL hit at bid 3580.26
   CHECK_EQ(A_CountPositions(), 0);
   CHECK_NEAR(A_Balance()-bal, 5.90);              // +5.9 as shown in the video
   // immediately a new pair around the closing quote
   CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).price, 3580.96);   // the pair seen in video 2
   CHECK_NEAR(A_Pending(ORDER_TYPE_SELL_STOP).price, 3579.66);
  }

// 4) Video 2, second trade: BUY 3580.96, high bid 3583.36 -> final SL 3582.86
static void S_Video2Trade2()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3580.26, 3580.36);
   d.Tk(3580.86, 3580.96);                         // fill buy at 3580.96
   CHECK_EQ(A_CountPositions(), 1);
   CHECK_NEAR(A_Position(0).open, 3580.96);
   double lastSl=A_Position(0).sl;
   CHECK_NEAR(lastSl, 3579.96);
   for(double bid=3580.90; bid<=3583.3601; bid+=0.01)
     {
      d.Tk(bid, bid+SP);
      double sl=A_Position(0).sl;
      CHECK(sl>=lastSl-1e-9);                      // never loosened
      if(bid-3580.96>0.505)
         CHECK_NEAR(sl, bid-0.50);                 // follows every tick, step 0.01
      lastSl=sl;
     }
   CHECK_NEAR(A_Position(0).sl, 3582.86);          // value measured in the video
   double bal=A_Balance();
   d.Tk(3583.00, 3583.10);
   d.Tk(3582.86, 3582.96);
   CHECK_EQ(A_CountPositions(), 0);
   CHECK_NEAR(A_Balance()-bal, 19.00);
   CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).price, 3583.56);
   CHECK_NEAR(A_Pending(ORDER_TYPE_SELL_STOP).price, 3582.26);
  }

// 5) Video 1, trade C: SELL 3772.03 runs against us -> SL 3773.03 = -10.00, new pair 3773.63/3772.33
static void S_Video1LossAndRearm()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.63, 3772.73);                         // pair 3773.33 / 3772.03
   d.Tk(3772.03, 3772.13);                         // bid touches the sell stop
   CHECK_EQ(A_CountPositions(), 1);
   PositionInfo p=A_Position(0);
   CHECK_EQ(p.type, POSITION_TYPE_SELL);
   CHECK_NEAR(p.open, 3772.03); CHECK_NEAR(p.sl, 3773.03);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   double bal=A_Balance();
   d.Tk(3772.50, 3772.60);
   d.Tk(3772.93, 3773.03);                         // ask reaches the SL
   CHECK_EQ(A_CountPositions(), 0);
   CHECK_NEAR(A_Balance()-bal, -10.00);            // exactly the loss shown in the video
   CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).price, 3773.63);
   CHECK_NEAR(A_Pending(ORDER_TYPE_SELL_STOP).price, 3772.33);
  }

// 6) SELL side trailing (video 1 last trade: entry 3776.05, SL 3776.03 / 3775.98 / 3775.94)
static void S_SellTrailing()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3776.65, 3776.75);                         // pair 3777.35 / 3776.05
   d.Tk(3776.05, 3776.15);                         // sell filled at 3776.05
   CHECK_NEAR(A_Position(0).open, 3776.05); CHECK_NEAR(A_Position(0).sl, 3777.05);
   d.Tk(3775.45, 3775.55);                         // profit 0.50 (open - ask) -> nothing
   CHECK_NEAR(A_Position(0).sl, 3777.05);
   d.Tk(3775.43, 3775.53);                         // ask 3775.53 -> SL 3776.03
   CHECK_NEAR(A_Position(0).sl, 3776.03);
   d.Tk(3775.38, 3775.48);                         // -> 3775.98
   CHECK_NEAR(A_Position(0).sl, 3775.98);
   d.Tk(3775.34, 3775.44);                         // -> 3775.94
   CHECK_NEAR(A_Position(0).sl, 3775.94);
   d.Tk(3775.60, 3775.70);                         // pullback, unchanged
   CHECK_NEAR(A_Position(0).sl, 3775.94);
   double bal=A_Balance();
   d.Tk(3775.84, 3775.94);                         // stopped out in profit
   CHECK_EQ(A_CountPositions(), 0);
   CHECK_NEAR(A_Balance()-bal, 1.10);
  }

// 7) The second leg is rejected -> the first leg must be removed, retry later gives a full pair.
static void S_SecondLegRejected()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   A_FailNext(TRADE_ACTION_PENDING, TRADE_RETCODE_REJECT, 1, 1);   // skip buy, fail sell
   d.Tk(3772.93, 3773.03);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);   // never half a pair
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
   d.Tk(3772.93, 3773.03);                         // still inside the back-off (500 ms)
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   d.Hold(3772.93, 3773.03, 700);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
  }

// 8) The first leg is rejected several times -> exponential back-off, bounded request count.
static void S_FirstLegRejectedBackoff()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   A_FailNext(TRADE_ACTION_PENDING, TRADE_RETCODE_REJECT, 1000, 0);
   d.Hold(3772.93, 3773.03, 60000);                // one minute of rejections
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   CHECK(A_RequestCount()<=12);                    // 0.5,1,2,4,8,16,30,30 s ... not one per tick
   CHECK(A_RequestCount()>=5);
   A_ClearFailures();
   d.Hold(3772.93, 3773.03, 31000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
  }

// 9) Broker stops level larger than the configured distances.
static void S_StopsLevel()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.stops_level_points=80;                      // 0.80
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).price, 3773.84);   // ask + 0.80 + 1 point
   CHECK_NEAR(A_Pending(ORDER_TYPE_SELL_STOP).price, 3772.12);
   CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).sl, 3772.84);      // 1.00 is still allowed
   d.Tk(3773.74, 3773.84);                         // buy fills
   CHECK_EQ(A_CountPositions(), 1);
   d.Tk(3774.40, 3774.50);                         // profit 0.56 -> SL may only be bid - 0.80
   CHECK_NEAR(A_Position(0).sl, 3773.60);
   d.Tk(3775.00, 3775.10);
   CHECK_NEAR(A_Position(0).sl, 3774.20);
   CHECK_EQ(A_RejectedCount(), 0);                 // the EA never sent an invalid request
  }

// 10) Stops level above the stop-loss distance: SL is widened to the minimum, never omitted.
static void S_StopsLevelAboveSL()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.stops_level_points=150;
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   PendingInfo b=A_Pending(ORDER_TYPE_BUY_STOP);
   CHECK_NEAR(b.price, 3774.54);
   CHECK_NEAR(b.sl, 3773.03);                      // 1.51 below the entry
   CHECK_EQ(A_RejectedCount(), 0);
  }

// 11) Freeze level: no modification while the SL is inside the frozen zone; the opposite
//     order is deleted as soon as the freeze allows it.
static void S_FreezeLevel()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.freeze_level_points=30;
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   d.Tk(3773.53, 3773.63);                         // buy fills at 3773.63
   CHECK_EQ(A_CountPositions(), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
   d.Tk(3774.20, 3774.30);                         // SL -> 3773.70
   CHECK_NEAR(A_Position(0).sl, 3773.70);
   d.Tk(3773.95, 3774.05);                         // bid - sl = 0.25 <= freeze: hands off
   int rej=A_RejectedCount();
   d.Tk(3773.98, 3774.08);
   CHECK_EQ(A_RejectedCount(), rej);               // no 10029 provoked
   d.Tk(3774.60, 3774.70);                         // free again
   CHECK_NEAR(A_Position(0).sl, 3774.10);
  }

// 12) Spread spike: pendings are pulled, and come back 5 s after the spread is normal again.
static void S_SpreadSpike()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   d.Tk(3772.80, 3773.20);                         // spread 0.40 > 0.30
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
   d.Hold(3772.93, 3773.03, 3000);                 // normal again, but still calming down
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   d.Hold(3772.93, 3773.03, 3000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
   // an open position is NOT touched by the spread filter
   d.Tk(3773.53, 3773.63);
   CHECK_EQ(A_CountPositions(), 1);
   d.Tk(3773.40, 3773.90);
   CHECK_EQ(A_CountPositions(), 1);
   CHECK(A_Position(0).sl>0.0);
  }

// 13) Session end: no pendings in the last 10 minutes, position closed 2 minutes before the end.
static void S_SessionEnd()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   long long day=g_t0-10*3600;                     // Monday 00:00
   d.Begin(cfg, day+23*3600+40*60);                // 23:40, session ends 23:59
   d.stepMs=1000;
   d.Start();
   d.Tk(3772.93, 3773.03);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   d.Tk(3773.53, 3773.63);                         // buy fills at 23:40
   CHECK_EQ(A_CountPositions(), 1);
   d.Hold(3773.70, 3773.80, 16*60*1000);           // 23:56 - position still there
   CHECK_EQ(A_CountPositions(), 1);
   d.Hold(3773.70, 3773.80, 90*1000);              // 23:57:30 - must be flat now
   CHECK_EQ(A_CountPositions(), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
   // next morning: nothing during the first 10 minutes, then a pair
   d.TkAt(3773.70, 3773.80, (day+86400+3600+5*60)*1000LL);     // Tue 01:05
   d.Hold(3773.70, 3773.80, 5000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   d.TkAt(3773.70, 3773.80, (day+86400+3600+10*60+1)*1000LL);  // Tue 01:10:01
   d.Hold(3773.70, 3773.80, 3000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
  }

// 14) Pendings are removed 10 minutes before the session ends.
static void S_PendingsRemovedBeforeClose()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   long long day=g_t0-10*3600;
   d.Begin(cfg, day+23*3600+45*60);
   d.stepMs=1000;
   d.Start();
   d.Tk(3772.93, 3773.03);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   d.Hold(3772.93, 3773.03, 5*60*1000);            // 23:50 -> inside the last 10 minutes
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
  }

// 15) Restart: existing orders / positions are adopted, nothing is duplicated.
static void S_RestartAdoption()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   ulong tb=A_Pending(ORDER_TYPE_BUY_STOP).ticket;
   A_Restart(REASON_PARAMETERS);
   d.Hold(3772.95, 3773.05, 3000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
   CHECK_EQ(A_Pending(ORDER_TYPE_BUY_STOP).ticket, tb);
   d.Tk(3773.53, 3773.63);                         // fill
   CHECK_EQ(A_CountPositions(), 1);
   A_Restart(REASON_PARAMETERS);                   // restart while in a trade
   d.Tk(3774.30, 3774.40);
   CHECK_NEAR(A_Position(0).sl, 3773.80);          // trailing continues
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
  }

// 16) Removing the EA deletes its pendings; a chart/parameter change keeps them.
static void S_RemoveEA()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   A_Stop(REASON_CHARTCHANGE);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   A_Start();
   d.Tk(3772.93, 3773.03);
   A_Stop(REASON_REMOVE);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
  }

// 17) Both stops fill on one tick (spread explosion) on a hedging account.
static void S_DoubleFillHedging()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   d.Tk(3772.30, 3773.70);                         // bid <= sell stop AND ask >= buy stop
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
   int n=A_CountPositions();
   CHECK(n==2);
   for(int i=0; i<n; i++)
      CHECK(A_Position(i).sl>0.0);
   // back to normal: both protective stops are far behind the market -> both get closed by SL
   d.Hold(3772.93, 3773.03, 2000);
   // whatever is left, no pendings may exist while a position is open
   if(A_CountPositions()>0)
     {
      CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
      CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
     }
   d.Tk(3771.00, 3771.10);
   d.Tk(3775.00, 3775.10);
   d.Hold(3775.00, 3775.10, 8000);
   CHECK_EQ(A_CountPositions(), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
  }

// 18) Netting account.
static void S_Netting()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.hedging=false;
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   d.Tk(3773.53, 3773.63);
   CHECK_EQ(A_CountPositions(), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
   d.Tk(3774.30, 3774.40);
   CHECK_NEAR(A_Position(0).sl, 3773.80);
   d.Tk(3773.80, 3773.90);
   CHECK_EQ(A_CountPositions(), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
  }

// 19) Terminal state lags behind OrderSend: no duplicate pairs.
static void S_StateLag()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.state_lag_ms=450;
   cfg.fill_lag_ms=450;                            // server-side fills show up late as well
   d.Begin(cfg, g_t0); d.stepMs=50; d.Start();
   d.Hold(3772.93, 3773.03, 3000);
   CHECK_EQ(A_ServerPendingCount(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_ServerPendingCount(ORDER_TYPE_SELL_STOP), 1);
   CHECK_EQ(A_RequestCount(), 2);
   d.Tk(3773.53, 3773.63);                         // fill; the position is invisible for 450 ms
   d.Hold(3773.55, 3773.65, 2000);
   CHECK_EQ(A_ServerPositionCount(), 1);
   CHECK_EQ(A_ServerPendingCount(ORDER_TYPE_BUY_STOP), 0);
   CHECK_EQ(A_ServerPendingCount(ORDER_TYPE_SELL_STOP), 0);
   d.Tk(3774.30, 3774.40);
   d.Tk(3773.70, 3773.80);                         // stopped out
   d.Hold(3773.70, 3773.80, 3000);
   CHECK_EQ(A_ServerPositionCount(), 0);
   CHECK_EQ(A_ServerPendingCount(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_ServerPendingCount(ORDER_TYPE_SELL_STOP), 1);
  }

// 19b) Stale terminal AND no transactions: the filled order is known only from the history.
static void S_StateLagNoTransactions()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.state_lag_ms=300; cfg.fill_lag_ms=300; cfg.drop_transactions=true;
   d.Begin(cfg, g_t0); d.stepMs=50; d.Start();
   d.Hold(3772.93, 3773.03, 2000);
   CHECK_EQ(A_RequestCount(), 2);
   d.Tk(3773.53, 3773.63);                         // buy fills, position hidden for 300 ms
   d.Tk(3773.55, 3773.65);
   CHECK_EQ(A_ServerPendingCount(ORDER_TYPE_SELL_STOP), 0);   // opposite order already gone
   CHECK_EQ(A_ServerPendingCount(ORDER_TYPE_BUY_STOP), 0);    // and no new pair on top of the position
   d.Hold(3773.55, 3773.65, 1500);
   CHECK_EQ(A_ServerPositionCount(), 1);
   CHECK_EQ(A_ServerPendingCount(ORDER_TYPE_BUY_STOP), 0);
   CHECK_EQ(A_ServerPendingCount(ORDER_TYPE_SELL_STOP), 0);
   d.Tk(3774.30, 3774.40);
   CHECK_NEAR(A_ServerPosition(0).sl, 3773.80);
  }

// 20) OnTradeTransaction never arrives: the EA still works by polling.
static void S_NoTransactions()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.drop_transactions=true;
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   d.Tk(3773.53, 3773.63);                         // fill (seen by polling in OnTick)
   CHECK_EQ(A_CountPositions(), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
   d.Tk(3774.30, 3774.40);
   CHECK_NEAR(A_Position(0).sl, 3773.80);
   d.Tk(3773.80, 3773.90);
   d.Tk(3773.80, 3773.90);
   CHECK_EQ(A_CountPositions(), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
  }

// helper: one losing round trip (sell stop filled, price returns to the SL)
static void LoseOnce(Driver &d, double mid)
  {
   d.Tk(mid-0.05, mid+0.05);
   d.Hold(mid-0.05, mid+0.05, 600);
   PendingInfo s=A_Pending(ORDER_TYPE_SELL_STOP);
   if(!s.found)
      return;
   d.Tk(s.price, s.price+SP);                      // fill the sell
   d.Tk(s.price+1.00-SP, s.price+1.00);            // ask hits SL
  }

// 21) Loss streak pause, also when the server reports SL deals with magic 0.
static void S_LossStreakPause()
  {
   for(int variant=0; variant<2; variant++)
     {
      Driver d; SimConfig cfg=A_DefaultConfig();
      cfg.sl_deal_magic_zero=(variant==1);
      d.Begin(cfg, g_t0);
      InpMaxConsecLosses=3; InpCooldownMinutes=30;
      d.Start();
      double mid=3772.98;
      for(int i=0; i<3; i++)
        {
         LoseOnce(d, mid);
         mid=A_LastBid()+0.05;
        }
      CHECK_EQ(A_ClosedTradeCount(), 3);
      d.Hold(mid-0.05, mid+0.05, 5000);
      CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);   // paused
      CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
      d.stepMs=1000;
      d.Hold(mid-0.05, mid+0.05, 29*60*1000);
      CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);   // still inside the 30 minutes
      d.Hold(mid-0.05, mid+0.05, 2*60*1000);
      CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);   // pause over
      CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
     }
  }

// 22) Daily loss limit stops new pairs for the rest of the server day.
static void S_DailyLossLimit()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0);
   InpDailyLossLimit=20.0;
   d.Start();
   double mid=3772.98;
   LoseOnce(d, mid); mid=A_LastBid()+0.05;
   d.Hold(mid-0.05, mid+0.05, 1000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);      // -10: still trading
   LoseOnce(d, mid); mid=A_LastBid()+0.05;
   d.Hold(mid-0.05, mid+0.05, 5000);
   CHECK_EQ(A_ClosedTradeCount(), 2);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);      // -20: limit reached
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
   // next server day (Tuesday 10:00): trading resumes
   d.TkAt(mid-0.05, mid+0.05, (g_t0+86400)*1000LL);
   d.Hold(mid-0.05, mid+0.05, 3000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
  }

// 23) Max trades per day.
static void S_MaxTradesPerDay()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0);
   InpMaxTradesPerDay=2;
   d.Start();
   double mid=3772.98;
   LoseOnce(d, mid); mid=A_LastBid()+0.05;
   LoseOnce(d, mid); mid=A_LastBid()+0.05;
   d.Hold(mid-0.05, mid+0.05, 5000);
   CHECK_EQ(A_ClosedTradeCount(), 2);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
  }

// 24) Algo trading switched off in the terminal: the EA sends nothing and says why.
static void S_TradingNotAllowed()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.tester=false;
   cfg.terminal_trade_allowed=false;
   d.Begin(cfg, g_t0); d.Start();
   d.Hold(3772.93, 3773.03, 3000);
   CHECK_EQ(A_RequestCount(), 0);
   CHECK(A_LastComment().find("Algo-Trading")!=std::string::npos);
   A_SetTerminalTradeAllowed(true);
   d.Hold(3772.93, 3773.03, 2000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
  }

// 25) Live mode (not tester) uses GetTickCount64 as clock: same behaviour.
static void S_LiveClock()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.tester=false;
   d.Begin(cfg, g_t0); d.Start();
   A_FailNext(TRADE_ACTION_PENDING, TRADE_RETCODE_REJECT, 1, 1);
   d.Tk(3772.93, 3773.03);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   d.Hold(3772.93, 3773.03, 800);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
   d.Tk(3773.53, 3773.63);
   d.Tk(3774.30, 3774.40);
   CHECK_NEAR(A_Position(0).sl, 3773.80);
  }

// 26) Lot outside the broker limits: the EA refuses to trade.
static void S_LotOutOfRange()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.volume_min=1.0;
   d.Begin(cfg, g_t0); d.Start();
   d.Hold(3772.93, 3773.03, 2000);
   CHECK_EQ(A_RequestCount(), 0);
   CHECK(A_LastComment().find("STOPP")!=std::string::npos);
  }

// 27) Invalid inputs are rejected in OnInit.
static void S_BadInputs()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0);
   InpStopLoss=0.0;
   CHECK_EQ(d.Start(), INIT_PARAMETERS_INCORRECT);
   d.Begin(cfg, g_t0);
   InpLots=-1.0;
   CHECK_EQ(d.Start(), INIT_PARAMETERS_INCORRECT);
   d.Begin(cfg, g_t0);
   InpEntryDistance=0.0;
   CHECK_EQ(d.Start(), INIT_PARAMETERS_INCORRECT);
  }

// 28) Risk-percent lot sizing: 1 % of 10,000 with a 1.00 stop on a 100 oz contract = 1.00 lot.
static void S_RiskLots()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0);
   InpLotMode=GSS_LOT_RISK; InpRiskPercent=1.0;
   d.Start();
   d.Tk(3772.93, 3773.03);
   CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).volume, 1.00);
   d.Begin(cfg, g_t0);
   InpLotMode=GSS_LOT_RISK; InpRiskPercent=0.25;
   d.Start();
   d.Tk(3772.93, 3773.03);
   CHECK_NEAR(A_Pending(ORDER_TYPE_SELL_STOP).volume, 0.25);
  }

// 29) Three-digit gold quotes: identical price distances.
static void S_ThreeDigits()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.digits=3; cfg.point=0.001; cfg.tick_size=0.001; cfg.tick_value=0.1;
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.931, 3773.034);
   CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).price, 3773.634);
   CHECK_NEAR(A_Pending(ORDER_TYPE_SELL_STOP).price, 3772.331);
   CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).sl, 3772.634);
   d.Tk(3773.540, 3773.640);
   CHECK_EQ(A_CountPositions(), 1);
   d.Tk(3774.300, 3774.400);
   CHECK_NEAR(A_Position(0).sl, 3773.800);
   int req=A_RequestCount();
   d.Tk(3774.305, 3774.405);                       // + 0.005 < step 0.01 -> no request
   CHECK_EQ(A_RequestCount(), req);
   d.Tk(3774.310, 3774.410);
   CHECK_NEAR(A_Position(0).sl, 3773.810);
  }

// 30) "Too many requests" on SL modification: exponential back-off, SL still protected.
static void S_TooManyRequests()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   d.Tk(3773.53, 3773.63);
   A_FailNext(TRADE_ACTION_SLTP, TRADE_RETCODE_TOO_MANY_REQUESTS, 1000, 0);
   int req=A_RequestCount();
   double bid=3774.20;
   for(int i=0; i<300; i++)                        // 30 s of rising prices
     {
      bid+=0.01;
      d.Tk(bid, bid+SP);
     }
   CHECK(A_RequestCount()-req<=8);                 // 1,2,4,8,16 s ... instead of 300 requests
   CHECK_NEAR(A_Position(0).sl, 3772.63);          // original SL is still in place
   A_ClearFailures();
   d.Hold(bid, bid+SP, 31000);
   CHECK_NEAR(A_Position(0).sl, bid-0.50);
  }

// 31) Broker strips the SL from the filled order: the EA re-attaches it immediately.
static void S_MissingSL()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   d.Tk(3773.53, 3773.63);
   CHECK_EQ(A_CountPositions(), 1);
   A_StripPositionSL(0);
   CHECK_NEAR(A_Position(0).sl, 0.0);
   d.Tk(3773.55, 3773.65);
   CHECK_NEAR(A_Position(0).sl, 3772.63);
   // and if the level is already breached the position is closed at market
   A_StripPositionSL(0);
   d.Tk(3772.50, 3772.60);
   CHECK_EQ(A_CountPositions(), 0);
  }

// 32) Trailing options: step and minimum interval reduce the number of requests.
static void S_TrailStepAndInterval()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0);
   InpTrailStep=0.10;
   d.Start();
   d.Tk(3772.93, 3773.03);
   d.Tk(3773.53, 3773.63);
   int req=A_RequestCount();
   for(double bid=3773.60; bid<=3775.6301; bid+=0.01)
      d.Tk(bid, bid+SP);
   int mods=A_RequestCount()-req;
   CHECK(mods>=13 && mods<=16);                    // ~1.5 of travel in 0.10 steps
   CHECK(A_Position(0).sl>=3775.13-0.10-1e-9);
   // minimum interval
   d.Begin(cfg, g_t0);
   InpTrailMinIntervalMs=1000;
   d.Start();
   d.Tk(3772.93, 3773.03);
   d.Tk(3773.53, 3773.63);
   req=A_RequestCount();
   for(double bid=3773.60; bid<=3775.6301; bid+=0.01)
      d.Tk(bid, bid+SP);                           // 204 ticks = 20.4 s
   mods=A_RequestCount()-req;
   CHECK(mods>=14 && mods<=21);
  }

// 33) Take-profit option.
static void S_TakeProfit()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0);
   InpTakeProfit=2.00;
   d.Start();
   d.Tk(3772.93, 3773.03);
   CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).tp, 3775.63);
   CHECK_NEAR(A_Pending(ORDER_TYPE_SELL_STOP).tp, 3770.33);
   d.Tk(3773.53, 3773.63);
   d.Tk(3774.30, 3774.40);
   CHECK_NEAR(A_Position(0).sl, 3773.80);
   CHECK_NEAR(A_Position(0).tp, 3775.63);          // TP survives the SL modification
  }

// 34) Time window.
static void S_TimeWindow()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0);                             // 10:00
   InpUseTimeWindow=true; InpTimeStart="12:00"; InpTimeEnd="14:00";
   d.Start();
   d.Hold(3772.93, 3773.03, 3000);
   CHECK_EQ(A_RequestCount(), 0);
   d.TkAt(3772.93, 3773.03, (g_t0+2*3600+1)*1000LL);
   d.Hold(3772.93, 3773.03, 2000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   d.TkAt(3772.93, 3773.03, (g_t0+4*3600+1)*1000LL);
   d.Hold(3772.93, 3773.03, 2000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);      // window closed -> pendings pulled
   // window across midnight
   d.Begin(cfg, g_t0);
   InpUseTimeWindow=true; InpTimeStart="22:00"; InpTimeEnd="11:00";
   d.Start();
   d.Hold(3772.93, 3773.03, 2000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
  }

// 35) News pause (live only): pendings pulled around a high-impact USD event.
static void S_NewsPause()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.tester=false;
   d.Begin(cfg, g_t0);
   InpUseNewsFilter=true; InpNewsMinutesBefore=5; InpNewsMinutesAfter=5;
   A_AddNews(g_t0+20*60, true);                    // high impact at 10:20
   A_AddNews(g_t0+3*60, false);                    // low impact at 10:03 -> ignored
   d.stepMs=1000;
   d.Start();
   d.Hold(3772.93, 3773.03, 10*60*1000);           // 10:10
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   d.Hold(3772.93, 3773.03, 6*60*1000);            // 10:16 -> inside 5 min before
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
   d.Hold(3772.93, 3773.03, 8*60*1000);            // 10:24 -> still paused
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   d.Hold(3772.93, 3773.03, 2*60*1000);            // 10:26 -> over
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
  }

// 36) A manually placed duplicate stop order with our magic is cleaned up; foreign orders
//     (other magic) are never touched.
static void S_ForeignAndDuplicateOrders()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   ulong foreign=A_PlaceForeignPending(ORDER_TYPE_BUY_STOP, 3780.00, 999);
   ulong dup=A_PlaceForeignPending(ORDER_TYPE_SELL_STOP, 3770.00, (ulong)InpMagic);
   CHECK(foreign!=0); CHECK(dup!=0);
   d.Hold(3772.93, 3773.03, 2000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);      // counts only our magic
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
   CHECK(A_PendingExists(foreign));
   d.Tk(3773.53, 3773.63);                         // our buy fills
   d.Hold(3773.55, 3773.65, 1000);
   CHECK(A_PendingExists(foreign));                // still untouched
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
  }

// 37) Request budget per day.
static void S_RequestBudget()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0);
   InpMaxRequestsPerDay=6;
   d.Start();
   double mid=3772.98;
   LoseOnce(d, mid); mid=A_LastBid()+0.05;         // 2 placements + 1 removal + 2 new = 5
   LoseOnce(d, mid); mid=A_LastBid()+0.05;         // +1 removal = 6 -> budget used up
   d.Hold(mid-0.05, mid+0.05, 5000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   CHECK(A_RequestCount()<=7);
  }

// 38) Sessions that run through midnight (00:00-24:00 Mon-Fri): no pause at midnight during
//     the week, but flat before the weekend and a pause after the Monday open.
static void S_ContinuousSessions()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   for(int day=MONDAY; day<=FRIDAY; day++)
     {
      cfg.sessions[day].clear();
      cfg.sessions[day].push_back(SimSession{0, 86400});
     }
   cfg.max_events_per_step=2000000;                // the test jumps over several days (1 s timer)
   long long mon=g_t0-10*3600;                     // Monday 00:00
   d.Begin(cfg, mon+23*3600+50*60);                // Monday 23:50
   d.stepMs=1000;
   d.Start();
   d.Hold(3772.93, 3773.03, 5000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);      // session continues on Tuesday -> no pause
   d.Hold(3772.93, 3773.03, 15*60*1000);           // Tuesday 00:05
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
   CHECK_EQ(A_RequestCount(), 2);                  // untouched across midnight
   // Friday evening: nothing in the last 10 minutes, position closed 2 minutes before the end
   d.TkAt(3772.93, 3773.03, (mon+4*86400+23*3600+40*60)*1000LL);   // Friday 23:40
   d.Tk(3773.53, 3773.63);                         // buy fills
   CHECK_EQ(A_CountPositions(), 1);
   d.Hold(3773.70, 3773.80, 15*60*1000);           // 23:55
   CHECK_EQ(A_CountPositions(), 1);
   d.Hold(3773.70, 3773.80, 4*60*1000);            // 23:59
   CHECK_EQ(A_CountPositions(), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
   // Monday open: pause for the first 10 minutes
   d.TkAt(3780.00, 3780.10, (mon+7*86400+5*60)*1000LL);            // next Monday 00:05
   d.Hold(3780.00, 3780.10, 3000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   d.TkAt(3780.00, 3780.10, (mon+7*86400+10*60+2)*1000LL);
   d.Hold(3780.00, 3780.10, 3000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
  }

// 39) Broker answers 10008 (placed) instead of 10009, and insists on ORDER_FILLING_RETURN.
static void S_PlacedRetcodeAndReturnFilling()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.pending_retcode_placed=true;
   cfg.accept_any_pending_filling=false;
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
   CHECK_EQ(A_RejectedCount(), 0);
   CHECK_EQ(A_RequestCount(), 2);
  }

// 40) Broker refuses the filling type once (10030): the EA switches and still builds a full pair.
static void S_FillingFallback()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   A_FailNext(TRADE_ACTION_PENDING, TRADE_RETCODE_INVALID_FILL, 1, 0);
   d.Tk(3772.93, 3773.03);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   d.Hold(3772.93, 3773.03, 800);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
   const SimOrder *o=SM().findPending((int)ORDER_TYPE_BUY_STOP, OurMagic());
   CHECK(o!=nullptr && o->type_filling!=ORDER_FILLING_RETURN);
  }

// 41) Market close (before session end) on a symbol that only allows IOC.
static void S_CloseWithIocOnly()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.filling_mode=SYMBOL_FILLING_IOC;
   long long day=g_t0-10*3600;
   d.Begin(cfg, day+23*3600+40*60);
   d.stepMs=1000;
   d.Start();
   d.Tk(3772.93, 3773.03);
   d.Tk(3773.53, 3773.63);
   CHECK_EQ(A_CountPositions(), 1);
   d.Hold(3773.70, 3773.80, 18*60*1000);
   CHECK_EQ(A_CountPositions(), 0);
   CHECK_EQ(A_RejectedCount(), 0);
  }

// 42) Commission is part of the daily result (2 losses of 10.60 exceed a limit of 21).
static void S_CommissionInDailyLoss()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.commission_per_lot_side=3.0;                // 0.30 per side at 0.10 lot
   d.Begin(cfg, g_t0);
   InpDailyLossLimit=21.0;
   d.Start();
   double mid=3772.98;
   LoseOnce(d, mid); mid=A_LastBid()+0.05;
   LoseOnce(d, mid); mid=A_LastBid()+0.05;
   d.Hold(mid-0.05, mid+0.05, 5000);
   CHECK_EQ(A_ClosedTradeCount(), 2);
   CHECK_NEAR(A_SumDealResults(), -21.20);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 0);
  }

// 43) Account allows only one pending order: the EA must not leave half a pair.
static void S_PendingOrderLimit()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.limit_orders=1;
   d.Begin(cfg, g_t0); d.Start();
   d.Hold(3772.93, 3773.03, 5000);
   CHECK_EQ(A_ServerPendingCount(ORDER_TYPE_BUY_STOP), 0);
   CHECK_EQ(A_ServerPendingCount(ORDER_TYPE_SELL_STOP), 0);
   CHECK_EQ(A_RequestCount(), 0);
  }

// 44) Not enough free margin: nothing is placed.
static void S_NoMargin()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.balance=20.0;                               // 0.10 lot needs about 75 at leverage 500
   d.Begin(cfg, g_t0); d.Start();
   d.Hold(3772.93, 3773.03, 5000);
   CHECK_EQ(A_RequestCount(), 0);
   CHECK(A_LastComment().find("Margin")!=std::string::npos);
  }

// 45) Take-profit hit -> new pair; and the day statistics roll over at midnight server time.
static void S_TakeProfitHitAndDayRollover()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0);
   InpTakeProfit=0.40; InpMaxTradesPerDay=1;
   d.Start();
   d.Tk(3772.93, 3773.03);
   d.Tk(3773.53, 3773.63);                         // buy at 3773.63, TP 3774.03
   double bal=A_Balance();
   d.Tk(3774.03, 3774.13);                         // bid reaches the TP
   CHECK_EQ(A_CountPositions(), 0);
   CHECK_NEAR(A_Balance()-bal, 4.00);
   d.Hold(3774.03, 3774.13, 3000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 0);      // 1 trade per day reached
   d.TkAt(3774.03, 3774.13, (g_t0+86400)*1000LL);         // next day 10:00
   d.Hold(3774.03, 3774.13, 3000);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
  }

// 46) The user deletes one of the two orders by hand: the pair is rebuilt (never a single order).
static void S_ManualDelete()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   ulong tb=A_Pending(ORDER_TYPE_BUY_STOP).ticket;
   MqlTradeRequest r; ZeroMemory(r);
   r.action=TRADE_ACTION_REMOVE; r.order=tb;
   CHECK(SM().ClientSend(r));
   SM().Pump();
   d.Tk(3773.10, 3773.20);
   d.Tk(3773.10, 3773.20);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
   CHECK(A_Pending(ORDER_TYPE_BUY_STOP).ticket!=tb);
   CHECK_NEAR(A_Pending(ORDER_TYPE_BUY_STOP).price, 3773.80);    // fresh pair around the new quote
   CHECK_NEAR(A_Pending(ORDER_TYPE_SELL_STOP).price, 3772.50);
  }

// 47) The user closes the position by hand: new pair at once.
static void S_ManualClose()
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   d.Begin(cfg, g_t0); d.Start();
   d.Tk(3772.93, 3773.03);
   d.Tk(3773.53, 3773.63);
   CHECK_EQ(A_CountPositions(), 1);
   MqlTradeRequest r; ZeroMemory(r);
   r.action=TRADE_ACTION_DEAL; r.symbol=SM().cfg.symbol; r.position=A_Position(0).ticket;
   r.volume=0.10; r.type=ORDER_TYPE_SELL; r.price=3773.53; r.type_filling=ORDER_FILLING_FOK;
   CHECK(SM().ClientSend(r));
   SM().Pump();
   d.Tk(3773.53, 3773.63);
   CHECK_EQ(A_CountPositions(), 0);
   CHECK_EQ(A_CountPending(ORDER_TYPE_BUY_STOP), 1);
   CHECK_EQ(A_CountPending(ORDER_TYPE_SELL_STOP), 1);
  }

// ---------------------------------------------------------------- fuzz with invariants
struct Rng
  {
   unsigned long long s;
   explicit Rng(unsigned long long seed) : s(seed*2862933555777941757ULL+3037000493ULL) {}
   unsigned next() { s^=s<<13; s^=s>>7; s^=s<<17; return (unsigned)(s>>32); }
   double uni() { return (next()%1000000)/1000000.0; }
   int range(int n) { return (int)(next()%(unsigned)n); }
  };

struct FuzzResult { long long ticks; int trades; int requests; double pnl; };

static FuzzResult Fuzz(unsigned seed, int nTicks, bool hedging, int lagMs, bool dropTx, bool faults,
                       int stopsLevel, int freezeLevel, bool live)
  {
   Driver d; SimConfig cfg=A_DefaultConfig();
   cfg.hedging=hedging; cfg.state_lag_ms=lagMs; cfg.fill_lag_ms=lagMs; cfg.drop_transactions=dropTx;
   cfg.stops_level_points=stopsLevel; cfg.freeze_level_points=freezeLevel;
   cfg.tester=!live;
   d.Begin(cfg, g_t0);
   d.Start();
   Rng r(seed);
   double bid=3770.00+r.range(1000)/100.0;
   std::map<ulong,double> slSeen;                  // position ticket -> best SL so far
   std::map<ulong,int>    posType;
   std::map<uint,int>     rejects;
   long long pendWithPosSince=-1;
   long long lastFaultMs=-1000000000LL, lastWideMs=-1000000000LL, idleSince=-1;
   size_t logPos=0;
   double bal0=A_Balance();
   int maxPendPerSide=0;
   for(int i=0; i<nTicks; i++)
     {
      // price path: mostly small steps, sometimes bursts and spread spikes
      int kind=r.range(100);
      double step=(r.range(7)-3)*0.01;
      if(kind<6)  step=(r.range(41)-20)*0.01;
      if(kind==6) step=(r.range(301)-150)*0.01;
      bid=std::round((bid+step)*100.0)/100.0;
      if(bid<3000.0) bid=3000.0;
      double spread=0.10+(r.range(3))*0.01;
      if(kind==7) spread=0.35+r.range(200)/100.0;
      double ask=std::round((bid+spread)*100.0)/100.0;
      d.stepMs=20+r.range(400);
      // an injected fault only hits requests sent during this very tick
      A_ClearFailures();
      bool faultNow=false;
      if(faults && r.range(100)<8)
        {
         faultNow=true;
         lastFaultMs=d.ms;
         static const uint codes[]={TRADE_RETCODE_REQUOTE, TRADE_RETCODE_REJECT, TRADE_RETCODE_TIMEOUT,
                                    TRADE_RETCODE_PRICE_OFF, TRADE_RETCODE_TOO_MANY_REQUESTS,
                                    TRADE_RETCODE_INVALID_STOPS, TRADE_RETCODE_CONNECTION, TRADE_RETCODE_FROZEN};
         A_FailNext(-1, codes[r.range(8)], 1+r.range(2), r.range(2));
        }
      d.Tk(bid, ask);

      (void)faultNow;
      if(spread>0.30+1e-9) lastWideMs=d.ms;

      // ---- every request the EA sent on this tick
      double minDist=stopsLevel*0.01;
      for(; logPos<SM().requestLog.size(); logPos++)
        {
         const SimRequestLogEntry &e=SM().requestLog[logPos];
         if(e.client) continue;
         if(!e.ok && !e.injected)
           {
            rejects[e.retcode]++;
            if(!faults && lagMs==0) CHECK(e.ok);          // clean run: the broker never has to say no
           }
         if(e.ok && e.request.action==TRADE_ACTION_PENDING && !faults)
           {
            // geometry of every accepted stop order: 0.60 from the quote (or the broker minimum), SL 1.00 away
            double want=0.60; if(minDist+0.01>want) want=minDist+0.01;
            if(e.request.type==ORDER_TYPE_BUY_STOP)
              { CHECK_NEAR(e.request.price, ask+want); CHECK_NEAR(e.request.sl, e.request.price-1.00); }
            else
              { CHECK_NEAR(e.request.price, bid-want); CHECK_NEAR(e.request.sl, e.request.price+1.00); }
            CHECK_NEAR(e.request.volume, 0.10);
            CHECK_NEAR(e.request.tp, 0.0);
           }
        }

      // ---- invariants on the SERVER state
      int nb=A_ServerPendingCount(ORDER_TYPE_BUY_STOP), ns=A_ServerPendingCount(ORDER_TYPE_SELL_STOP);
      int np=A_ServerPositionCount();
      // liveness: flat + calm market + no recent fault  =>  a complete pair is resting
      if(np==0 && (nb!=1 || ns!=1))
        {
         if(idleSince<0) idleSince=d.ms;
         long long quietSince=idleSince;
         if(lastWideMs>quietSince) quietSince=lastWideMs;
         if(lastFaultMs>quietSince) quietSince=lastFaultMs;
         long long allowed=5600+lagMs*2+(faults ? 31000 : 0);
         CHECK(d.ms-quietSince<=allowed);
        }
      else
         idleSince=-1;
      if(nb>maxPendPerSide) maxPendPerSide=nb;
      if(ns>maxPendPerSide) maxPendPerSide=ns;
      CHECK(nb<=1);
      CHECK(ns<=1);
      if(!hedging) CHECK(np<=1);
      CHECK(np<=2);
      // pendings may coexist with a position only briefly (failed/frozen/lagging deletes)
      if(np>0 && nb+ns>0)
        {
         if(pendWithPosSince<0) pendWithPosSince=d.ms;
         CHECK(d.ms-pendWithPosSince<=12000+lagMs);
        }
      else
         pendWithPosSince=-1;
      // every position has an SL, and the SL only ever tightens
      std::map<ulong,double> now;
      for(int k=0; k<np; k++)
        {
         PositionInfo p=A_ServerPosition(k);
         CHECK(p.sl>0.0);
         auto it=slSeen.find(p.ticket);
         if(it!=slSeen.end() && posType[p.ticket]==(int)p.type)
           {
            if(p.type==POSITION_TYPE_BUY) CHECK(p.sl>=it->second-1e-9);
            else                          CHECK(p.sl<=it->second+1e-9);
           }
         now[p.ticket]=p.sl;
         posType[p.ticket]=(int)p.type;
         CHECK_EQ(p.magic, InpMagic);
        }
      slSeen.swap(now);
      if(g_scenarioFailed>20)
        {
         std::printf("    (fuzz seed %u aborted after tick %d)\n", seed, i);
         break;
        }
     }
   if(std::getenv("FUZZ_VERBOSE"))
      for(auto &kv : rejects)
         std::printf("      broker rejections: retcode %u x %d\n", kv.first, kv.second);
   FuzzResult res;
   res.ticks=nTicks; res.trades=A_ClosedTradeCount(); res.requests=A_RequestCount();
   res.pnl=A_Balance()-bal0;
   // accounting: balance change equals the sum of all deal results
   CHECK_NEAR(res.pnl, A_SumDealResults());
   // sanity: the bot actually traded, and requests stay bounded (no request storm)
   CHECK(res.requests<=nTicks*2+50);
   return res;
  }

static void S_Fuzz()
  {
   struct V { const char *name; bool hedging; int lag; bool drop; bool faults; int stops; int freeze; bool live; };
   V variants[]={
      {"hedging",              true,    0, false, false,  0,  0, false},
      {"netting",              false,   0, false, false,  0,  0, false},
      {"hedging+lag",          true,  300, false, false,  0,  0, false},
      {"hedging+faults",       true,    0, false, true,   0,  0, false},
      {"hedging+lag+faults",   true,  250, false, true,   0,  0, true },
      {"no transactions",      true,    0, true,  false,  0,  0, false},
      {"lag + no transactions", true,  350, true,  true,   0,  0, true },
      {"stops 30 / freeze 20", true,    0, false, true,  30, 20, false},
      {"netting+lag+faults",   false, 200, false, true,  20,  0, true },
   };
   long long totalTicks=0; int totalTrades=0;
   for(auto &v : variants)
      for(unsigned seed=1; seed<=6; seed++)
        {
         int f0=g_scenarioFailed;
         FuzzResult r=Fuzz(seed*7919u+17u, 20000, v.hedging, v.lag, v.drop, v.faults, v.stops, v.freeze, v.live);
         totalTicks+=r.ticks; totalTrades+=r.trades;
         if(g_scenarioFailed!=f0)
            std::printf("    fuzz variant '%s' seed %u: %d failed checks\n", v.name, seed, g_scenarioFailed-f0);
         if(std::getenv("FUZZ_VERBOSE"))
            std::printf("    %-22s seed %u: trades %4d  requests %5d  pnl %9.2f\n", v.name, seed, r.trades, r.requests, r.pnl);
         CHECK(r.trades>20);
        }
   std::printf("    fuzz: %lld ticks, %d closed trades\n", totalTicks, totalTrades);
  }

// ================================================================ main
int main()
  {
   g_defaults=CaptureInputs();
   g_t0=A_Time(2026,12,7,10,0,0);                  // Monday 10:00 server time

   RunScenario("video pair levels (0.60 / 1.00)",           S_VideoPairLevels);
   RunScenario("pendings stay static",                      S_PendingsAreStatic);
   RunScenario("video 2 trade 1 (+5.90)",                   S_Video2Trade1);
   RunScenario("video 2 trade 2 (final SL 3582.86)",        S_Video2Trade2);
   RunScenario("video 1 loss -10.00 and re-arm",            S_Video1LossAndRearm);
   RunScenario("sell side trailing",                        S_SellTrailing);
   RunScenario("second leg rejected -> no half pair",       S_SecondLegRejected);
   RunScenario("first leg rejected -> back-off",            S_FirstLegRejectedBackoff);
   RunScenario("stops level 0.80",                          S_StopsLevel);
   RunScenario("stops level above SL distance",             S_StopsLevelAboveSL);
   RunScenario("freeze level",                              S_FreezeLevel);
   RunScenario("spread spike",                              S_SpreadSpike);
   RunScenario("session end (flat before close)",           S_SessionEnd);
   RunScenario("pendings removed before close",             S_PendingsRemovedBeforeClose);
   RunScenario("restart adoption",                          S_RestartAdoption);
   RunScenario("EA removed -> pendings deleted",            S_RemoveEA);
   RunScenario("double fill (hedging)",                     S_DoubleFillHedging);
   RunScenario("netting account",                           S_Netting);
   RunScenario("terminal state lag",                        S_StateLag);
   RunScenario("stale terminal + no transactions",          S_StateLagNoTransactions);
   RunScenario("no OnTradeTransaction",                     S_NoTransactions);
   RunScenario("loss streak pause",                         S_LossStreakPause);
   RunScenario("daily loss limit",                          S_DailyLossLimit);
   RunScenario("max trades per day",                        S_MaxTradesPerDay);
   RunScenario("algo trading disabled",                     S_TradingNotAllowed);
   RunScenario("live clock (GetTickCount64)",               S_LiveClock);
   RunScenario("lot out of range",                          S_LotOutOfRange);
   RunScenario("bad inputs",                                S_BadInputs);
   RunScenario("risk percent lots",                         S_RiskLots);
   RunScenario("three digit quotes",                        S_ThreeDigits);
   RunScenario("too many requests back-off",                S_TooManyRequests);
   RunScenario("missing SL re-attached",                    S_MissingSL);
   RunScenario("trail step / min interval",                 S_TrailStepAndInterval);
   RunScenario("take profit option",                        S_TakeProfit);
   RunScenario("time window",                               S_TimeWindow);
   RunScenario("news pause",                                S_NewsPause);
   RunScenario("foreign and duplicate orders",              S_ForeignAndDuplicateOrders);
   RunScenario("request budget per day",                    S_RequestBudget);
   RunScenario("sessions through midnight / weekend",       S_ContinuousSessions);
   RunScenario("retcode 10008 + RETURN filling",            S_PlacedRetcodeAndReturnFilling);
   RunScenario("filling fallback on 10030",                 S_FillingFallback);
   RunScenario("market close with IOC only",                S_CloseWithIocOnly);
   RunScenario("commission in daily loss",                  S_CommissionInDailyLoss);
   RunScenario("pending order limit",                       S_PendingOrderLimit);
   RunScenario("not enough margin",                         S_NoMargin);
   RunScenario("take profit hit / day rollover",            S_TakeProfitHitAndDayRollover);
   RunScenario("manual delete of one order",                S_ManualDelete);
   RunScenario("manual close of the position",              S_ManualClose);
   RunScenario("fuzz with invariants",                      S_Fuzz);

   std::printf("\n%d checks, %d failed\n", g_checks, g_failed);
   std::printf(g_failed==0 ? "ALL TESTS PASSED\n" : "TESTS FAILED\n");
   return g_failed==0 ? 0 : 1;
  }
