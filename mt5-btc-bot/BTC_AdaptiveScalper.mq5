//+------------------------------------------------------------------+
//|                                          BTC_AdaptiveScalper.mq5 |
//|                                                                  |
//|  Adaptive Bitcoin (BTCUSD) scalper for MetaTrader 5, 24/7.      |
//|                                                                  |
//|  Three strategy families run permanently as SHADOW trades        |
//|  (virtual trades, no money at risk):                             |
//|    1) Squeeze straddle : Buy-Stop + Sell-Stop around a tight     |
//|                          M1 consolidation.                       |
//|    2) Tick impulse     : catches fast moves.                     |
//|    3) Trend pullback   : M15 trend + M1 RSI pullback.            |
//|  Each family has several parameter sets ("arms"). The learning   |
//|  engine scores every arm on its recent shadow results (in R,     |
//|  net of spread, commission and slippage). Only an arm whose      |
//|  cautious (lower-bound) estimate is positive may trade live.     |
//|  The learned statistics are saved to a file, so the EA keeps     |
//|  learning across restarts.                                       |
//|                                                                  |
//|  Optional "news straddle" (video style): Buy-Stop and Sell-Stop  |
//|  shortly before high-impact US news, with sane risk.             |
//|                                                                  |
//|  No profit is guaranteed. Test on a demo account first.          |
//+------------------------------------------------------------------+
#property copyright   "BTC Adaptive Scalper - personal use"
#property version     "1.21"
#property description "Bitcoin-Version, handelt 24/7 auch am Wochenende. Adaptiver Scalper: Squeeze-Straddle, Tick-Impuls, Trend-Pullback, News-Straddle."
#property description "Alle Strategien laufen als Schatten-Trades mit; live handelt nur eine Strategie mit"
#property description "nachgewiesenem aktuellem Vorteil. Kein Gewinn garantiert - zuerst auf Demo testen."

//--------------------------------------------------------------------
// Constants
//--------------------------------------------------------------------
#define EA_NAME        "BTC Adaptive Scalper"
#define EA_VERSION     "1.21"
#define NUM_ARMS       8            // learning arms
#define NEWS_ARM       8            // index of the news-straddle definition
#define NUM_DEFS       9            // learning arms + news straddle
#define NUM_FAMILIES   3
#define FAM_SQUEEZE    0
#define FAM_IMPULSE    1
#define FAM_PULLBACK   2
#define FAM_NEWS       3
#define NUM_SESS       6
#define TICKBUF        4096
#define MATCHN         32
#define MAXTRACK       16
#define REQBUF         64
#define FILE_SIG       1480676146
#define FILE_VER       5
#define PRIOR_W        20.0         // pseudo-trades of the skeptical prior
#define PRIOR_MU       -0.05        // prior expectation in R (slightly negative)
#define SD_FLOOR       0.5          // minimum standard deviation in R
#define R_MIN          -3.0
#define R_MAX          10.0
#define SESS_MIN_W     40.0         // min. effective trades before a session can be blocked
#define EXEC_MIN_N     5            // min. live/shadow pairs before the execution penalty is used
#define MAX_LOAD_AGE   259200       // learning file: age it by at most 3 days when loading
#define RC_POSITION_CLOSED 10036
#define PANEL_PREFIX   "XAS_PANEL_"

//--------------------------------------------------------------------
// Input enums (comments are shown in the MT5 input dialog)
//--------------------------------------------------------------------
enum ENUM_XAS_NEWS
  {
   XAS_NEWS_IGNORE = 0, // News ignorieren
   XAS_NEWS_AVOID  = 1  // Pause um wichtige USD-News (empfohlen)
  };

enum ENUM_XAS_IMPEXEC
  {
   XAS_IMP_MARKET  = 0, // Market-Order bei Impuls (empfohlen)
   XAS_IMP_PENDING = 1  // Nachgezogene Stop-Orders beim Broker
  };

//--------------------------------------------------------------------
// Inputs (comments max. 63 characters)
//--------------------------------------------------------------------
input group "=== Risiko-Management ==="
input double InpRiskPercent        = 3.0;    // Risiko pro Trade in % vom Kapital
input double InpMaxLot             = 1.00;   // Maximale Lotgroesse (harte Obergrenze)
input double InpDailyLossPercent   = 0.0;    // Tagesverlust-Limit in % (Pause bis morgen)
input double InpDailyProfitPercent = 0.0;    // Tagesgewinn-Ziel in % (0 = aus)
input double InpMaxDrawdownPercent = 30.0;   // Not-Stopp: Drawdown vom Hoechststand in %
input bool   InpResetDrawdownLock  = false;  // Not-Stopp beim Start zuruecksetzen
input bool   InpCloseOnLimit       = true;   // Offene Trades schliessen wenn Limit erreicht
input int    InpMaxTradesPerDay    = 100000;     // Max. Live-Trades pro Tag
input int    InpMaxConsecLosses    = 0;      // Verluste in Folge bis zur Pause
input int    InpLossPauseMinutes   = 120;    // Pause nach Verlustserie (Minuten)
input bool   InpDrawdownThrottle   = true;   // Risiko im Drawdown automatisch senken
input bool   InpConfidenceSizing   = true;   // Lotgroesse nach statistischer Sicherheit
input double InpCommissionPerLot   = -1.0;   // Kommission/Lot hin+zurueck (-1 = automatisch)
input double InpMaxMarginPct       = 90.0;   // Max. Margin pro Trade in % vom Kapital
input bool   InpAllowRealAccount   = true;  // Auf Echtgeld-Konto handeln erlauben

input group "=== Ausfuehrung & Kosten ==="
input double InpMaxSpreadUSD       = 60.0;   // Max. Spread in USD
input double InpMaxSpreadToStop    = 0.25;   // Max. Spread als Anteil vom Stop-Abstand
input double InpMaxSpreadToAvg     = 2.5;    // Max. Spread als Vielfaches vom Durchschnitt
input double InpMinStopUSD         = 30.0;   // Minimaler Stop-Loss-Abstand in USD
input int    InpDeviationPoints    = 3000;     // Max. Slippage fuer Market-Orders (Points)
input double InpShadowSlipUSD      = 3.0;   // Angenommene Slippage je Schatten-Einstieg
input int    InpMaxPendingReqPerMin= 20;     // Max. Order-Aenderungen pro Minute
input int    InpMaxRequestsPerDay  = 3000;   // Max. Order-Anfragen pro Tag (Broker-Limit)
input long   InpMagic              = 7702402;// Magic Number
input bool   InpTradeLog           = true;   // Live-Trades als CSV speichern (Common/Files)

input group "=== Handelszeiten (GMT) ==="
input int    InpSessionStartGMT    = 0;      // Handelsbeginn (Stunde GMT)
input int    InpSessionEndGMT      = 0;     // Handelsende (Stunde GMT, exklusiv)
input bool   InpTradeWeekend       = true;   // Auch am Wochenende handeln (Krypto)
input int    InpFridayStopGMT      = 21;     // Freitag: keine neuen Trades ab (Stunde GMT)
input int    InpFridayCloseGMT     = 21;     // Freitag: alles schliessen ab (Stunde GMT)
input int    InpRolloverPauseMin   = 0;     // Pause um Tageswechsel 17:00 New York (Min.)
input int    InpTesterGMTOffset    = -1;     // Server-GMT-Offset im Tester (-1 = auto)

input group "=== News-Filter (MT5-Wirtschaftskalender) ==="
input ENUM_XAS_NEWS InpNewsMode    = XAS_NEWS_AVOID; // News-Filter
input int    InpNewsMinBefore      = 2;     // Pause: Minuten vor wichtigen USD-News
input int    InpNewsMinAfter       = 5;     // Pause: Minuten nach wichtigen USD-News
input bool   InpNewsMedium         = false;  // Auch mittelwichtige USD-News beachten

input group "=== News-Straddle (Video-Stil, nur Demo empfohlen) ==="
input bool   InpNewsStraddle       = false;  // News-Straddle an (Buy+Sell-Stop vor News)
input double InpStraddleRiskPct    = 0.25;   // Risiko pro News-Trade in %
input int    InpStraddleLeadSec    = 60;     // Orders x Sekunden vor der News platzieren
input int    InpStraddleExpireSec  = 90;     // Offene Orders x Sekunden nach News loeschen
input double InpStraddleDistUSD    = 60.0;   // Abstand der Stop-Orders zum Kurs (USD)
input double InpStraddleSLUSD      = 150.0;   // Stop-Loss News-Trade (USD)
input double InpStraddleTPUSD      = 400.0;   // Take-Profit News-Trade (USD, 0 = aus)
input double InpStraddleTrailStart = 100.0;   // Trailing ab Gewinn von (USD)
input double InpStraddleTrailDist  = 80.0;   // Trailing-Abstand (USD)
input int    InpStraddleMaxHoldMin = 15;     // Max. Haltedauer News-Trade (Minuten)

input group "=== Lern-Engine ==="
input bool   InpLearningGate       = false;   // Live nur Strategien mit nachgewiesenem Vorteil
input bool   InpWarmupMinLot       = false;  // Lernphase: mit Mindest-Lot live handeln (kostet Geld!)
input int    InpWarmupMaxPerDay    = 3;      // Lernphase: max. Mindest-Lot-Trades pro Tag
input int    InpMinShadowTrades    = 100;    // Min. Schatten-Trades vor Live-Freigabe
input double InpMinEdgeR           = 0.02;   // Min. vorsichtig geschaetzter Vorteil (in R)
input double InpConfidenceZ        = 1.5;    // Vorsichts-Faktor (hoeher = vorsichtiger)
input double InpHalfLifeDays       = 10.0;   // Gedaechtnis: Halbwertszeit in Tagen
input bool   InpSessionFilter      = false;   // Sitzungen mit negativer Statistik sperren
input bool   InpSaveLearning       = true;   // Gelerntes speichern (bleibt nach Neustart)
input bool   InpTesterUseFile      = false;  // Tester: Lerndatei laden+speichern (Vortraining)
input bool   InpResetLearning      = false;  // Gelerntes beim Start loeschen

input group "=== Strategien ==="
input bool   InpUseSqueeze         = true;   // Squeeze-Straddle (Buy-Stop + Sell-Stop)
input bool   InpUseImpulse         = true;   // Tick-Impuls (schnelle Bewegungen)
input bool   InpUsePullback        = true;   // Trend-Pullback
input ENUM_XAS_IMPEXEC InpImpulseExec = XAS_IMP_MARKET; // Ausfuehrung Tick-Impuls
input double InpStopScale          = 2.0;    // Faktor fuer alle Stops/Ziele (groesser = weniger Kosten)
input int    InpAtrPeriod          = 14;     // ATR-Periode (M1)
input int    InpTrendEmaPeriod     = 50;     // Trend-EMA-Periode (M15)
input int    InpRsiPeriod          = 7;      // RSI-Periode fuer Pullback (M1)
input double InpMinAtrUSD          = 5.0;   // Min. ATR(M1) in USD zum Handeln
input double InpMaxAtrUSD          = 3000.0;   // Max. ATR(M1) in USD zum Handeln

input group "=== Anzeige ==="
input bool   InpShowPanel          = true;   // Info-Panel im Chart anzeigen
input bool   InpVerbose            = false;  // Ausfuehrliches Logging

//--------------------------------------------------------------------
// Data structures
//--------------------------------------------------------------------
struct ArmDef
  {
   string            name;
   int               family;
   int               lookback;     // squeeze: M1 bars, impulse: window in seconds
   double            entryK;       // squeeze: max squeeze ratio, impulse: trigger distance (x ATR)
   double            bufferK;      // squeeze: breakout buffer (x ATR)
   double            slK;          // stop-loss distance (x unit)
   double            tpK;          // take-profit distance (x unit)
   double            beR;          // break-even trigger in R (0 = off)
   double            trailStartK;  // trailing start (x unit, 0 = off)
   double            trailDistK;   // trailing distance (x unit)
   int               maxHoldMin;   // time stop in minutes
   bool              trend;        // only trade in M15 trend direction
  };

struct ArmState
  {
   // shadow position
   bool              vActive;
   int               vDir;
   double            vEntry;
   double            vSL;
   double            vTP;
   double            vRisk;
   double            vUnit;
   double            vCost;
   datetime          vOpen;
   bool              vBE;
   long              vSignal;
   int               vSess;
   // shadow pending straddle (squeeze family)
   bool              pActive;
   double            pBuy;
   double            pSell;
   double            pSlDist;
   double            pTpDist;
   double            pUnit;
   // timing
   long              anchorMsc;
   datetime          cooldownUntil;
   // time-discounted statistics of the net result in R
   double            sW;
   double            sR;
   double            sR2;
   int               nTotal;
   int               nWins;
   double            lastR;
  };

struct TrackedPos
  {
   bool              used;
   long              posId;
   int               arm;
   int               dir;
   long              signal;
   double            unit;
   double            risk;
   double            riskMoney;
   double            volume;
   double            entryCost;
   double            slip;
   double            spread;
   bool              adopted;
   bool              forced;       // closed by a risk rule -> no execution pair
   int               slFail;       // failed attempts to attach a stop-loss
   datetime          openTime;
   datetime          lastModify;
   datetime          lastClose;
  };

//--------------------------------------------------------------------
// Globals
//--------------------------------------------------------------------
ArmDef     g_def[NUM_DEFS];
ArmState   g_st[NUM_ARMS];
TrackedPos g_track[MAXTRACK];

// family x session statistics
double     g_ssW[NUM_FAMILIES][NUM_SESS];
double     g_ssR[NUM_FAMILIES][NUM_SESS];
double     g_ssR2[NUM_FAMILIES][NUM_SESS];
datetime   g_lastDecay = 0;

// tick ring buffer
long       g_tbMsc[TICKBUF];
double     g_tbBid[TICKBUF];
double     g_tbAsk[TICKBUF];
int        g_tbHead  = 0;
int        g_tbCount = 0;

// shadow/live result matching (execution penalty)
long       g_mvSig[MATCHN];
double     g_mvR[MATCHN];
int        g_mvPos = 0;
long       g_mlSig[MATCHN];
double     g_mlR[MATCHN];
int        g_mlPos = 0;
double     g_execPen = 0.0;
int        g_execN   = 0;

// request throttling
datetime   g_reqTimes[REQBUF];
int        g_reqHead = 0;
int        g_reqToday = 0;
datetime   g_backoffUntil = 0;
datetime   g_pendFailUntil = 0;
bool       g_mayHaveDropped = false;  // a blocking call may have hidden ticks
datetime   g_lastSweep = 0;

// environment
bool       g_isTester  = false;
bool       g_isOptim   = false;
bool       g_isVisual  = false;
bool       g_isForward = false;
bool       g_hedging   = true;
bool       g_isDemo    = true;
bool       g_stopOrdersAllowed = true;
int        g_hATR = INVALID_HANDLE;
int        g_hEMA = INVALID_HANDLE;
int        g_hRSI = INVALID_HANDLE;
ENUM_ORDER_TYPE_FILLING g_fillMarket  = ORDER_FILLING_FOK;
ENUM_ORDER_TYPE_FILLING g_fillPending = ORDER_FILLING_RETURN;
bool       g_fillPendingKnown = false;
ENUM_ORDER_TYPE_TIME    g_pendTimeType = ORDER_TIME_GTC;

// market data
datetime   g_lastBar  = 0;
int        g_barCount = 0;
bool       g_dataOK   = false;
double     g_V        = 0.0;   // ATR(M1) of the last closed bar
int        g_trend    = 0;     // +1 up, -1 down, 0 none (M15)
double     g_rsi1     = 50.0;
double     g_rsi2     = 50.0;
int        g_gmtOffset = 0;
datetime   g_gmtOffsetCheck = 0;
int        g_hourGMT = 0;
int        g_minGMT  = 0;
int        g_sess    = 0;

// filters / state
bool       g_virtOK    = false;
bool       g_liveOK    = false;
bool       g_forceFlat = false;
bool       g_inNews    = false;
bool       g_newsFlat  = false;   // AVOID mode: news is due within 2 minutes -> be flat
bool       g_rollFlat  = false;   // daily rollover (spreads explode) -> be flat
string     g_reason    = "";
int        g_liveArm   = -1;
bool       g_warmup    = false;   // live arm is not proven yet -> minimum lot only
double     g_spreadAvg = 0.0;     // slow average of the spread
bool       g_statsChanged = true;
int        g_posCount  = 0;
datetime   g_lastDupClose = 0;

// live pending orders of the learning arms
ulong      g_lpBuy  = 0;
ulong      g_lpSell = 0;
int        g_lpBuyArm  = -1;   // arm that placed the order (an order is never reused by another arm)
int        g_lpSellArm = -1;
datetime   g_lpBuyMod  = 0;
datetime   g_lpSellMod = 0;

// news straddle
datetime   g_stEvent  = 0;
string     g_stName   = "";
bool       g_stPlaced = false;
bool       g_stDone   = false;
bool       g_stRetry  = false;   // one leg was only throttled: place both again once the lone leg is gone
ulong      g_stBuy    = 0;
ulong      g_stSell   = 0;
datetime   g_stLastDel = 0;
int        g_newsN    = 0;
double     g_newsNet  = 0.0;

// last sent order info (used when adopting a fresh position)
int        g_lastSentArm  = -1;
double     g_lastSentUnit = 0.0;
double     g_lastSentRisk = 0.0;

// money management state
double     g_commissionPerLot = 7.0;
bool       g_commMeasured = false;
// values of the learning file that only a live account can measure: a tester run passes them on unchanged
double     g_fileExecPen = 0.0;
int        g_fileExecN = 0;
double     g_fileComm = 7.0;
bool       g_fileCommMeasured = false;
bool       g_fileBlocked = false;   // tester run that ignored a newer file: never overwrite it
double     g_peak = 0.0;
double     g_peakWritten = 0.0;
bool       g_ddLocked = false;
bool       g_dayLocked = false;
int        g_dayKey = 0;
double     g_dayStartEq = 0.0;
int        g_tradesToday = 0;
int        g_warmTradesToday = 0;
int        g_consecLoss = 0;
datetime   g_lossPauseUntil = 0;

// live statistics (this session)
int        g_liveN = 0;
int        g_liveWins = 0;
double     g_liveNet = 0.0;
double     g_liveSumR = 0.0;

// misc
long       g_signalSeq = 0;
bool       g_dirty = false;
datetime   g_lastSave = 0;
uint       g_lastPanel = 0;

// news
datetime   g_newsTime[];
string     g_newsName[];
datetime   g_newsLastLoad = 0;
bool       g_newsLoaded = false;

//+------------------------------------------------------------------+
//| Arm table                                                        |
//+------------------------------------------------------------------+
void SetArm(const int i, const string nm, const int fam, const int lb,
            const double ek, const double bk, const double sl, const double tp,
            const double be, const double ts, const double td, const int hold, const bool withTrend)
  {
   g_def[i].name        = nm;
   g_def[i].family      = fam;
   g_def[i].lookback    = lb;
   g_def[i].entryK      = ek;
   g_def[i].bufferK     = bk;
   g_def[i].slK         = sl;
   g_def[i].tpK         = tp;
   g_def[i].beR         = be;
   g_def[i].trailStartK = ts;
   g_def[i].trailDistK  = td;
   g_def[i].maxHoldMin  = hold;
   g_def[i].trend       = withTrend;
  }

void InitArms()
  {
   //      idx name      family        lb    entry buf   SL   TP   BE(R) trSt trDi hold trend
   SetArm(0, "SQZ15",  FAM_SQUEEZE,  15,  0.80, 0.15, 1.0, 1.6, 0.6, 1.0, 0.6,  30, false);
   SetArm(1, "SQZ30T", FAM_SQUEEZE,  30,  0.80, 0.20, 1.4, 3.0, 0.5, 1.4, 0.9,  60, true);
   SetArm(2, "SQZ10",  FAM_SQUEEZE,  10,  0.78, 0.10, 0.8, 1.0, 0.0, 0.0, 0.0,  15, false);
   SetArm(3, "IMP20",  FAM_IMPULSE,  20,  1.00, 0.00, 0.8, 1.2, 0.5, 0.6, 0.4,   5, false);
   SetArm(4, "IMP60",  FAM_IMPULSE,  60,  1.80, 0.00, 1.0, 2.5, 0.5, 1.0, 0.6,  10, false);
   SetArm(5, "IMP30T", FAM_IMPULSE,  30,  1.30, 0.00, 0.9, 1.8, 0.5, 0.8, 0.5,   8, true);
   SetArm(6, "PB-Q",   FAM_PULLBACK,  0,  0.00, 0.00, 1.2, 1.2, 0.0, 0.0, 0.0,  20, true);
   SetArm(7, "PB-R",   FAM_PULLBACK,  0,  0.00, 0.00, 1.5, 3.0, 0.5, 1.5, 1.0,  60, true);
   // news straddle: distances in USD (unit = 1.0)
   SetArm(NEWS_ARM, "NEWS", FAM_NEWS, 0, 0.0, 0.0,
          MathMax(0.1, InpStraddleSLUSD), MathMax(0.0, InpStraddleTPUSD), 0.5,
          MathMax(0.0, InpStraddleTrailStart), MathMax(0.1, InpStraddleTrailDist),
          (int)MathMax(1, InpStraddleMaxHoldMin), false);
  }

void ResetArmStats(const int k)
  {
   g_st[k].sW = 0.0;
   g_st[k].sR = 0.0;
   g_st[k].sR2 = 0.0;
   g_st[k].nTotal = 0;
   g_st[k].nWins = 0;
   g_st[k].lastR = 0.0;
  }

void ResetArmRuntime(const int k)
  {
   g_st[k].vActive = false;
   g_st[k].vDir = 0;
   g_st[k].vEntry = 0.0;
   g_st[k].vSL = 0.0;
   g_st[k].vTP = 0.0;
   g_st[k].vRisk = 0.0;
   g_st[k].vUnit = 0.0;
   g_st[k].vCost = 0.0;
   g_st[k].vOpen = 0;
   g_st[k].vBE = false;
   g_st[k].vSignal = 0;
   g_st[k].vSess = 0;
   g_st[k].pActive = false;
   g_st[k].pBuy = 0.0;
   g_st[k].pSell = 0.0;
   g_st[k].pSlDist = 0.0;
   g_st[k].pTpDist = 0.0;
   g_st[k].pUnit = 0.0;
   g_st[k].anchorMsc = 0;
   g_st[k].cooldownUntil = 0;
  }

void ResetSessionStats()
  {
   for(int f = 0; f < NUM_FAMILIES; f++)
      for(int s = 0; s < NUM_SESS; s++)
        {
         g_ssW[f][s] = 0.0;
         g_ssR[f][s] = 0.0;
         g_ssR2[f][s] = 0.0;
        }
  }

void ResetAllLearning()
  {
   for(int k = 0; k < NUM_ARMS; k++)
      ResetArmStats(k);
   ResetSessionStats();
   g_execPen = 0.0;
   g_execN = 0;
   g_lastDecay = 0;
  }

bool ArmEnabled(const int k)
  {
   if(k < 0 || k >= NUM_ARMS)
      return(false);
   int fam = g_def[k].family;
   if(fam == FAM_SQUEEZE)
      return(InpUseSqueeze && g_stopOrdersAllowed);
   if(fam == FAM_IMPULSE)
      return(InpUseImpulse && (InpImpulseExec == XAS_IMP_MARKET || g_stopOrdersAllowed));
   if(fam == FAM_PULLBACK)
      return(InpUsePullback);
   return(false);
  }

bool IsPendingArm(const int k)
  {
   if(k < 0 || k >= NUM_ARMS)
      return(false);
   if(g_def[k].family == FAM_SQUEEZE)
      return(true);
   if(g_def[k].family == FAM_IMPULSE && InpImpulseExec == XAS_IMP_PENDING)
      return(true);
   return(false);
  }

//+------------------------------------------------------------------+
//| Symbol / price helpers                                           |
//+------------------------------------------------------------------+
double Pt()
  {
   return(SymbolInfoDouble(_Symbol, SYMBOL_POINT));
  }

int Dg()
  {
   return((int)SymbolInfoInteger(_Symbol, SYMBOL_DIGITS));
  }

double TickSize()
  {
   double ts = SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_SIZE);
   if(ts <= 0.0)
      ts = Pt();
   return(ts);
  }

double RoundPrice(const double p)
  {
   double ts = TickSize();
   if(ts <= 0.0)
      return(NormalizeDouble(p, Dg()));
   return(NormalizeDouble(MathRound(p / ts) * ts, Dg()));
  }

double StopsLevelDist()
  {
   return((double)SymbolInfoInteger(_Symbol, SYMBOL_TRADE_STOPS_LEVEL) * Pt());
  }

double FreezeLevelDist()
  {
   return((double)SymbolInfoInteger(_Symbol, SYMBOL_TRADE_FREEZE_LEVEL) * Pt());
  }

// minimum distance between the market price and pending / stop prices
double MinStopDist()
  {
   double lv = MathMax(StopsLevelDist(), FreezeLevelDist());
   MqlTick t;
   if(SymbolInfoTick(_Symbol, t))
      lv = MathMax(lv, t.ask - t.bid);   // floating stop level safety
   return(lv + 2.0 * TickSize());
  }

// account money per 1.0 price move per 1.0 lot
double ValuePerPrice()
  {
   double ts = SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_SIZE);
   double tv = SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_VALUE_LOSS);
   if(tv <= 0.0)
      tv = SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_VALUE);
   if(ts <= 0.0 || tv <= 0.0)
      return(0.0);
   return(tv / ts);
  }

// commission expressed in price units
double CommissionPrice()
  {
   double vpp = ValuePerPrice();
   if(vpp <= 0.0)
      return(0.0);
   return(MathMax(0.0, g_commissionPerLot) / vpp);
  }

int VolumeDigits(const double step)
  {
   int d = 0;
   double s = step;
   while(d < 8 && MathAbs(s - MathRound(s)) > 1e-9)
     {
      s *= 10.0;
      d++;
     }
   return(d);
  }

// "unit" of an arm = ATR, scaled so that the stop is never below InpMinStopUSD
double ArmUnit(const int k)
  {
   if(k == NEWS_ARM)
      return(1.0);
   if(k < 0 || k >= NUM_ARMS)
      return(MathMax(g_V, InpMinStopUSD));
   double scale = MathMax(0.1, InpStopScale);
   double slK = MathMax(0.1, g_def[k].slK);
   double v = MathMax(g_V, InpMinStopUSD / (slK * scale));
   return(v * scale);
  }

//+------------------------------------------------------------------+
//| Time helpers                                                     |
//+------------------------------------------------------------------+
datetime NthSunday(const int year, const int month, const int n)
  {
   MqlDateTime d;
   d.year = year;
   d.mon = month;
   d.day = 1;
   d.hour = 0;
   d.min = 0;
   d.sec = 0;
   d.day_of_week = 0;
   d.day_of_year = 0;
   datetime first = StructToTime(d);
   MqlDateTime f;
   TimeToStruct(first, f);
   int add = (7 - f.day_of_week) % 7;
   return(first + (add + 7 * (n - 1)) * 86400);
  }

// US daylight saving time (2nd Sunday of March .. 1st Sunday of November)
bool IsUsDst(const datetime gmt)
  {
   MqlDateTime d;
   TimeToStruct(gmt, d);
   datetime start = NthSunday(d.year, 3, 2) + 7 * 3600;
   datetime stop  = NthSunday(d.year, 11, 1) + 6 * 3600;
   return(gmt >= start && gmt < stop);
  }

int CalcGmtOffset(const datetime serverTime)
  {
   if(!g_isTester)
     {
      long diff = (long)TimeTradeServer() - (long)TimeGMT();
      return((int)MathRound((double)diff / 3600.0));
     }
   if(InpTesterGMTOffset != -1)
      return(InpTesterGMTOffset);
   // typical "New York close" broker: GMT+2 in winter, GMT+3 during US DST
   datetime guess = serverTime - 2 * 3600;
   return(IsUsDst(guess) ? 3 : 2);
  }

bool InSessionHour(const int h)
  {
   if(InpSessionStartGMT == InpSessionEndGMT)
      return(true);
   if(InpSessionStartGMT < InpSessionEndGMT)
      return(h >= InpSessionStartGMT && h < InpSessionEndGMT);
   return(h >= InpSessionStartGMT || h < InpSessionEndGMT);
  }

int SessionOf(const int hourGMT)
  {
   if(hourGMT < 7)
      return(0);
   if(hourGMT < 10)
      return(1);
   if(hourGMT < 12)
      return(2);
   if(hourGMT < 15)
      return(3);
   if(hourGMT < 17)
      return(4);
   return(5);
  }

string SessionName(const int s)
  {
   switch(s)
     {
      case 0:
         return("Asien 00-07");
      case 1:
         return("London-Open 07-10");
      case 2:
         return("London 10-12");
      case 3:
         return("NY-Open 12-15");
      case 4:
         return("NY 15-17");
     }
   return("Spaet 17-24");
  }

long SecondsBetween(const datetime later, const datetime earlier)
  {
   return((long)later - (long)earlier);
  }

string GV(const string key)
  {
   return("XAS_" + IntegerToString(AccountInfoInteger(ACCOUNT_LOGIN)) + "_" + IntegerToString(InpMagic) + "_" + key);
  }

//+------------------------------------------------------------------+
//| Tick ring buffer                                                 |
//+------------------------------------------------------------------+
void PushTick(const MqlTick &t)
  {
   g_tbMsc[g_tbHead] = t.time_msc;
   g_tbBid[g_tbHead] = t.bid;
   g_tbAsk[g_tbHead] = t.ask;
   g_tbHead = (g_tbHead + 1) % TICKBUF;
   if(g_tbCount < TICKBUF)
      g_tbCount++;
  }

bool WindowExtremes(const long fromMsc, double &minAsk, double &maxBid)
  {
   minAsk = DBL_MAX;
   maxBid = -DBL_MAX;
   int n = 0;
   int idx = g_tbHead;
   for(int i = 0; i < g_tbCount; i++)
     {
      idx = (idx - 1 + TICKBUF) % TICKBUF;
      if(g_tbMsc[idx] < fromMsc)
         break;
      if(g_tbAsk[idx] < minAsk)
         minAsk = g_tbAsk[idx];
      if(g_tbBid[idx] > maxBid)
         maxBid = g_tbBid[idx];
      n++;
     }
   return(n > 0);
  }

//+------------------------------------------------------------------+
//| Indicator data (once per new M1 bar)                             |
//+------------------------------------------------------------------+
bool UpdateBarData()
  {
   double a[];
   ArraySetAsSeries(a, true);
   if(CopyBuffer(g_hATR, 0, 1, 1, a) != 1)
      return(false);
   g_V = a[0];

   g_trend = 0;
   double e[];
   double c[];
   ArraySetAsSeries(e, true);
   ArraySetAsSeries(c, true);
   if(CopyBuffer(g_hEMA, 0, 1, 4, e) == 4 && CopyClose(_Symbol, PERIOD_M15, 1, 1, c) == 1)
     {
      if(c[0] > e[0] && e[0] > e[3])
         g_trend = 1;
      else
         if(c[0] < e[0] && e[0] < e[3])
            g_trend = -1;
     }

   double r[];
   ArraySetAsSeries(r, true);
   if(CopyBuffer(g_hRSI, 0, 1, 2, r) == 2)
     {
      g_rsi1 = r[0];
      g_rsi2 = r[1];
     }
   else
     {
      g_rsi1 = 50.0;
      g_rsi2 = 50.0;
     }
   return(g_V > 0.0);
  }

//+------------------------------------------------------------------+
//| Statistics / learning                                            |
//+------------------------------------------------------------------+
// time based forgetting: every statistic loses half its weight per half-life
void DecayAll(const datetime now)
  {
   if(g_lastDecay == 0)
     {
      g_lastDecay = now;
      return;
     }
   long dt = SecondsBetween(now, g_lastDecay);
   if(dt <= 0)
     {
      if(dt < 0)
         g_lastDecay = now;   // e.g. tester time before the time of a loaded file
      return;
     }
   double hl = MathMax(0.5, InpHalfLifeDays) * 86400.0;
   double f = MathPow(0.5, (double)dt / hl);
   for(int k = 0; k < NUM_ARMS; k++)
     {
      g_st[k].sW  *= f;
      g_st[k].sR  *= f;
      g_st[k].sR2 *= f;
     }
   for(int fm = 0; fm < NUM_FAMILIES; fm++)
      for(int s = 0; s < NUM_SESS; s++)
        {
         g_ssW[fm][s]  *= f;
         g_ssR[fm][s]  *= f;
         g_ssR2[fm][s] *= f;
        }
   g_lastDecay = now;
  }

double ExecPenalty()
  {
   if(g_execN < EXEC_MIN_N)
      return(0.0);
   return(MathMax(0.0, g_execPen));
  }

// shrunk mean: the skeptical prior counts as PRIOR_W trades of PRIOR_MU
double ArmMean(const int k)
  {
   return((g_st[k].sR + PRIOR_W * PRIOR_MU) / (g_st[k].sW + PRIOR_W));
  }

// standard error of the shrunk mean; the prior also carries a variance of 1 R^2,
// so a handful of lucky trades cannot produce a tiny error estimate
double ArmSE(const int k)
  {
   double w = g_st[k].sW;
   double m = ArmMean(k);
   double ex2 = (g_st[k].sR2 + PRIOR_W * (1.0 + PRIOR_MU * PRIOR_MU)) / (w + PRIOR_W);
   double var = MathMax(ex2 - m * m, SD_FLOOR * SD_FLOOR);
   return(MathSqrt(var) / MathSqrt(w + PRIOR_W));
  }

// cautious score = lower confidence bound of the expected net R per trade
double ArmScore(const int k)
  {
   return(ArmMean(k) - InpConfidenceZ * ArmSE(k) - ExecPenalty());
  }

// minimum time-weighted (recent) trade count for a release: half the minimum trade count,
// at most 80 % of the weekly average that 2 trades per weekday keep up, and never more than
// the low point that average reaches after a weekend of decay (the decay runs over weekends).
// A whole number, so the gate, the arm rows, the status line and the footer agree.
double RecentNeeded()
  {
   double hl  = MathMax(0.5, InpHalfLifeDays);
   double avg = 2.0 * (5.0 / 7.0) * hl / MathLog(2.0);
   // at least 1, so the recent-count gate never turns into "sW >= 0" for very short half-lives
   return(MathMax(1.0, MathMin(MathCeil(MathMin(0.5 * InpMinShadowTrades, 0.8 * avg)),
                               MathFloor(MathPow(0.5, 2.0 / hl) * avg))));
  }

bool ArmGated(const int k)
  {
   if(!ArmEnabled(k))
      return(false);
   if(!InpLearningGate)
      return(true);
   // nTotal counts all trades ever, sW only the recent (time-weighted) ones:
   // both must be large enough, so an old sample cannot unlock an arm alone
   return(g_st[k].nTotal >= InpMinShadowTrades &&
          g_st[k].sW >= RecentNeeded() &&
          ArmScore(k) >= InpMinEdgeR);
  }

// may arm k be the warm-up arm? (not confidently losing)
bool WarmupCandidate(const int k)
  {
   if(!ArmEnabled(k) || g_st[k].nTotal < 10)
      return(false);
   return(ArmMean(k) + InpConfidenceZ * ArmSE(k) - ExecPenalty() >= 0.0);
  }

bool SessionBlocked(const int fam, const int s)
  {
   if(!InpSessionFilter || fam < 0 || fam >= NUM_FAMILIES || s < 0 || s >= NUM_SESS)
      return(false);
   double w = g_ssW[fam][s];
   if(w < SESS_MIN_W)
      return(false);
   double m = g_ssR[fam][s] / w;
   double var = g_ssR2[fam][s] / w - m * m;
   double sd = MathSqrt(MathMax(var, SD_FLOOR * SD_FLOOR));
   double se = sd / MathSqrt(w);
   // block only if the session is confidently negative (upper bound below zero)
   return(m + InpConfidenceZ * se < 0.0);
  }

bool ArmLiveOK(const int k)
  {
   if(k < 0 || k >= NUM_ARMS)
      return(false);
   if(!ArmGated(k))
      return(false);
   if(SessionBlocked(g_def[k].family, g_sess))
      return(false);
   return(true);
  }

// may arm k place live orders now? (proven arm, or the warm-up arm with minimum lot)
bool ArmTradeOK(const int k)
  {
   if(ArmLiveOK(k))
      return(true);
   return(g_warmup && k == g_liveArm && WarmupCandidate(k) &&
          g_warmTradesToday < MathMax(0, InpWarmupMaxPerDay) &&
          !SessionBlocked(g_def[k].family, g_sess));
  }

// position-size multiplier that grows with the statistical confidence of the arm
double ConfidenceFactor(const int k)
  {
   if(!InpConfidenceSizing || !InpLearningGate || k < 0 || k >= NUM_ARMS)
      return(1.0);
   double sc = ArmScore(k);
   return(MathMax(0.25, MathMin(1.0, sc / 0.10)));
  }

void UpdateStats(const int k, const double r, const int sess, const datetime now)
  {
   DecayAll(now);
   g_st[k].sW  += 1.0;
   g_st[k].sR  += r;
   g_st[k].sR2 += r * r;
   g_st[k].nTotal++;
   if(r > 0.0)
      g_st[k].nWins++;
   g_st[k].lastR = r;

   int fam = g_def[k].family;
   if(fam >= 0 && fam < NUM_FAMILIES && sess >= 0 && sess < NUM_SESS)
     {
      g_ssW[fam][sess]  += 1.0;
      g_ssR[fam][sess]  += r;
      g_ssR2[fam][sess] += r * r;
     }
   g_statsChanged = true;
   g_dirty = true;
  }

void ApplyExecPair(const double rVirtual, const double rLive)
  {
   double d = rVirtual - rLive;
   d = MathMax(-1.0, MathMin(2.0, d));
   if(g_execN == 0)
      g_execPen = d;
   else
      g_execPen = 0.9 * g_execPen + 0.1 * d;
   g_execN++;
   g_dirty = true;
   if(InpVerbose)
      PrintFormat("%s: Abgleich Schatten %.2fR / live %.2fR -> Ausfuehrungs-Abzug %.3fR",
                  EA_NAME, rVirtual, rLive, g_execPen);
  }

void RecordVirtualResult(const long sig, const double r)
  {
   if(sig <= 0)
      return;
   for(int j = 0; j < MATCHN; j++)
     {
      if(g_mlSig[j] == sig)
        {
         ApplyExecPair(r, g_mlR[j]);
         g_mlSig[j] = -1;
         return;
        }
     }
   g_mvSig[g_mvPos] = sig;
   g_mvR[g_mvPos] = r;
   g_mvPos = (g_mvPos + 1) % MATCHN;
  }

void RecordLiveResult(const long sig, const double r)
  {
   if(sig <= 0)
      return;
   for(int j = 0; j < MATCHN; j++)
     {
      if(g_mvSig[j] == sig)
        {
         ApplyExecPair(g_mvR[j], r);
         g_mvSig[j] = -1;
         return;
        }
     }
   g_mlSig[g_mlPos] = sig;
   g_mlR[g_mlPos] = r;
   g_mlPos = (g_mlPos + 1) % MATCHN;
  }

//+------------------------------------------------------------------+
//| Persistence of learned statistics                                |
//+------------------------------------------------------------------+
string LearnFileName()
  {
   return("XAS_" + _Symbol + "_" + IntegerToString(InpMagic) + ".bin");
  }

bool FileAllowed()
  {
   if(!InpSaveLearning || g_isOptim || g_isForward)
      return(false);
   if(g_isTester && !InpTesterUseFile)
      return(false);
   if(g_fileBlocked)
      return(false);
   return(true);
  }

double ParamHash()
  {
   double h = 0.0;
   for(int k = 0; k < NUM_ARMS; k++)
     {
      double x = g_def[k].family * 7.0 + g_def[k].lookback * 0.13 + g_def[k].entryK * 3.1 +
                 g_def[k].bufferK * 5.3 + g_def[k].slK * 11.7 + g_def[k].tpK * 13.9 +
                 g_def[k].beR * 2.3 + g_def[k].trailStartK * 17.1 + g_def[k].trailDistK * 19.3 +
                 g_def[k].maxHoldMin * 0.07 + (g_def[k].trend ? 1.9 : 0.0);
      h += (k + 1) * x;
     }
   h += InpStopScale * 23.0 + InpAtrPeriod * 0.31 + InpTrendEmaPeriod * 0.011 + InpRsiPeriod * 0.29 +
        InpMinStopUSD * 3.7 + (InpImpulseExec == XAS_IMP_PENDING ? 0.5 : 0.0);
   return(NormalizeDouble(h, 6));
  }

void WriteD(const int h, const double v, double &cs)
  {
   FileWriteDouble(h, v);
   cs += v;
  }

void WriteI(const int h, const int v, double &cs)
  {
   FileWriteInteger(h, v);
   cs += (double)v;
  }

double ReadD(const int h, double &cs)
  {
   double v = FileReadDouble(h);
   cs += v;
   return(v);
  }

int ReadI(const int h, double &cs)
  {
   int v = FileReadInteger(h);
   cs += (double)v;
   return(v);
  }

void SaveLearning()
  {
   if(!FileAllowed())
      return;
   string fn  = LearnFileName();
   string tmp = fn + ".tmp";
   ResetLastError();
   int h = FileOpen(tmp, FILE_WRITE | FILE_BIN | FILE_COMMON);
   if(h == INVALID_HANDLE)
     {
      PrintFormat("%s: Lerndatei konnte nicht geschrieben werden (Fehler %d)", EA_NAME, GetLastError());
      return;
     }
   double cs = 0.0;
   WriteI(h, FILE_SIG, cs);
   WriteI(h, FILE_VER, cs);
   WriteI(h, NUM_ARMS, cs);
   WriteI(h, NUM_SESS, cs);
   WriteD(h, ParamHash(), cs);
   WriteD(h, (double)g_lastDecay, cs);
   for(int k = 0; k < NUM_ARMS; k++)
     {
      WriteD(h, g_st[k].sW, cs);
      WriteD(h, g_st[k].sR, cs);
      WriteD(h, g_st[k].sR2, cs);
      WriteI(h, g_st[k].nTotal, cs);
      WriteI(h, g_st[k].nWins, cs);
     }
   for(int f = 0; f < NUM_FAMILIES; f++)
      for(int s = 0; s < NUM_SESS; s++)
        {
         WriteD(h, g_ssW[f][s], cs);
         WriteD(h, g_ssR[f][s], cs);
         WriteD(h, g_ssR2[f][s], cs);
        }
   // the tester cannot measure real execution or commission: it writes back what the
   // file held (measured on the live account), never its own simulated values
   WriteD(h, g_isTester ? g_fileExecPen : g_execPen, cs);
   WriteI(h, g_isTester ? g_fileExecN : g_execN, cs);
   WriteD(h, g_isTester ? g_fileComm : g_commissionPerLot, cs);
   WriteI(h, (g_isTester ? g_fileCommMeasured : g_commMeasured) ? 1 : 0, cs);
   FileWriteDouble(h, cs);
   FileClose(h);
   // replace the old file in one step, so a crash never leaves a half-written file
   if(!FileMove(tmp, FILE_COMMON, fn, FILE_REWRITE | FILE_COMMON))
     {
      PrintFormat("%s: Lerndatei konnte nicht ersetzt werden (Fehler %d)", EA_NAME, GetLastError());
      return;
     }
   g_dirty = false;
   g_lastSave = TimeCurrent();
  }

bool LoadLearning()
  {
   if(!FileAllowed())
      return(false);
   string fn = LearnFileName();
   if(!FileIsExist(fn, FILE_COMMON))
      return(false);
   int h = FileOpen(fn, FILE_READ | FILE_BIN | FILE_COMMON);
   if(h == INVALID_HANDLE)
      return(false);
   bool ok = true;
   double cs = 0.0;
   int sig = ReadI(h, cs);
   int ver = ReadI(h, cs);
   int na  = ReadI(h, cs);
   int ns  = ReadI(h, cs);
   double ph = ReadD(h, cs);
   if(sig != FILE_SIG || ver != FILE_VER || na != NUM_ARMS || ns != NUM_SESS || MathAbs(ph - ParamHash()) > 1e-6)
      ok = false;
   double comm = -1.0;
   int cm = 0;
   if(ok)
     {
      g_lastDecay = (datetime)(long)ReadD(h, cs);
      for(int k = 0; k < NUM_ARMS; k++)
        {
         g_st[k].sW = ReadD(h, cs);
         g_st[k].sR = ReadD(h, cs);
         g_st[k].sR2 = ReadD(h, cs);
         g_st[k].nTotal = ReadI(h, cs);
         g_st[k].nWins = ReadI(h, cs);
        }
      for(int f = 0; f < NUM_FAMILIES; f++)
         for(int s = 0; s < NUM_SESS; s++)
           {
            g_ssW[f][s] = ReadD(h, cs);
            g_ssR[f][s] = ReadD(h, cs);
            g_ssR2[f][s] = ReadD(h, cs);
           }
      g_execPen = ReadD(h, cs);
      g_execN = ReadI(h, cs);
      comm = ReadD(h, cs);
      cm = ReadI(h, cs);
      double stored = FileReadDouble(h);
      if(MathAbs(stored - cs) > 1e-6 * (1.0 + MathAbs(cs)))
         ok = false;
      for(int k = 0; k < NUM_ARMS && ok; k++)
        {
         if(!MathIsValidNumber(g_st[k].sW) || !MathIsValidNumber(g_st[k].sR) || !MathIsValidNumber(g_st[k].sR2) ||
            g_st[k].sW < 0.0 || g_st[k].nTotal < 0)
            ok = false;
        }
      if(!MathIsValidNumber(g_execPen))
         ok = false;
     }
   FileClose(h);
   if(!ok)
     {
      ResetAllLearning();
      PrintFormat("%s: Lerndatei passt nicht zu dieser Version/Einstellung - Lernen startet neu.", EA_NAME);
      return(false);
     }
   g_fileExecPen = g_execPen;
   g_fileExecN = g_execN;
   if(cm == 1 && comm >= 0.0 && comm < 1000.0)
     {
      g_commissionPerLot = comm;
      g_commMeasured = true;
      g_fileComm = comm;
      g_fileCommMeasured = true;
     }
   datetime now = TimeCurrent();
   // a tester run that starts before the time stored in the file would replay
   // the same period with knowledge from its future: start fresh instead
   if(g_isTester && g_lastDecay > now)
     {
      ResetAllLearning();
      g_fileBlocked = true;   // and do not overwrite the newer (e.g. live) file at the end of the test
      g_fileExecPen = 0.0;
      g_fileExecN = 0;
      g_fileComm = 7.0;
      g_fileCommMeasured = false;
      g_commissionPerLot = 7.0;
      g_commMeasured = false;
      PrintFormat("%s: Lerndatei stammt aus einem spaeteren Zeitraum - im Tester nicht verwendet und am Ende NICHT ueberschrieben. " +
                  "Fuer ein neues Vortraining 'Gelerntes beim Start loeschen' = true setzen oder die Datei loeschen.", EA_NAME);
      return(false);
     }
   // knowledge from a tester pre-training (or a long break) is aged by at most 3 days
   if(g_lastDecay > 0 && SecondsBetween(now, g_lastDecay) > MAX_LOAD_AGE)
      g_lastDecay = now - MAX_LOAD_AGE;
   PrintFormat("%s: Gelerntes geladen (Common\\Files\\%s)", EA_NAME, fn);
   return(true);
  }

//+------------------------------------------------------------------+
//| News: MT5 economic calendar (live) / simple schedule (tester)    |
//+------------------------------------------------------------------+
bool NewsNeeded()
  {
   return(InpNewsMode != XAS_NEWS_IGNORE || InpNewsStraddle);
  }

void AddNewsEvent(const datetime tm, const string nm)
  {
   int cnt = ArraySize(g_newsTime);
   for(int j = 0; j < cnt; j++)
      if(g_newsTime[j] == tm)
         return;
   ArrayResize(g_newsTime, cnt + 1);
   ArrayResize(g_newsName, cnt + 1);
   int pos = cnt;
   while(pos > 0 && g_newsTime[pos - 1] > tm)
     {
      g_newsTime[pos] = g_newsTime[pos - 1];
      g_newsName[pos] = g_newsName[pos - 1];
      pos--;
     }
   g_newsTime[pos] = tm;
   g_newsName[pos] = nm;
  }

void LoadNews()
  {
   if(!NewsNeeded() || g_isTester)
      return;
   datetime now = TimeTradeServer();
   MqlCalendarValue vals[];
   ResetLastError();
   int got = CalendarValueHistory(vals, now - 6 * 3600, now + 36 * 3600, NULL, "USD");
   int err = GetLastError();
   if(got < 0 || (got == 0 && err != 0))
     {
      // keep the previous list and try again in about 5 minutes
      if(InpVerbose || !g_newsLoaded)
         PrintFormat("%s: Wirtschaftskalender nicht verfuegbar (Fehler %d) - neuer Versuch in 5 Min.", EA_NAME, err);
      g_newsLastLoad = now - 600;
      return;
     }
   ArrayResize(g_newsTime, 0);
   ArrayResize(g_newsName, 0);
   int n = ArraySize(vals);
   for(int i = 0; i < n; i++)
     {
      MqlCalendarEvent ev;
      if(!CalendarEventById(vals[i].event_id, ev))
         continue;
      bool relevant = (ev.importance == CALENDAR_IMPORTANCE_HIGH) ||
                      (InpNewsMedium && ev.importance == CALENDAR_IMPORTANCE_MODERATE);
      if(relevant)
         AddNewsEvent(vals[i].time, ev.name);
     }
   g_newsLoaded = true;
   g_newsLastLoad = now;
   if(InpVerbose)
      PrintFormat("%s: %d relevante USD-News geladen", EA_NAME, ArraySize(g_newsTime));
  }

// the calendar does not work in the strategy tester: approximate the two most regular
// US releases at 08:30 New York (weekly jobless claims on Thursday, NFP on the first Friday)
void BuildTesterNews(const datetime now)
  {
   if(!NewsNeeded() || !g_isTester)
      return;
   ArrayResize(g_newsTime, 0);
   ArrayResize(g_newsName, 0);
   MqlDateTime d;
   TimeToStruct(now, d);
   datetime day0 = now - (d.hour * 3600 + d.min * 60 + d.sec);
   for(int i = -1; i <= 3; i++)
     {
      datetime day = day0 + i * 86400;
      MqlDateTime dd;
      TimeToStruct(day, dd);
      bool claims = (dd.day_of_week == 4);
      bool nfp    = (dd.day_of_week == 5 && dd.day <= 7);
      if(!claims && !nfp)
         continue;
      datetime approxGmt = day + 12 * 3600 - g_gmtOffset * 3600;
      int etToGmt = IsUsDst(approxGmt) ? 4 : 5;
      datetime ev = day + (8 * 3600 + 30 * 60) + etToGmt * 3600 + g_gmtOffset * 3600;
      AddNewsEvent(ev, nfp ? "NFP (Tester)" : "Jobless Claims (Tester)");
     }
   g_newsLoaded = true;
  }

bool NewsWindow(const datetime now)
  {
   if(InpNewsMode == XAS_NEWS_IGNORE)
      return(false);
   int n = ArraySize(g_newsTime);
   for(int i = 0; i < n; i++)
     {
      if(now >= g_newsTime[i] - InpNewsMinBefore * 60 && now <= g_newsTime[i] + InpNewsMinAfter * 60)
         return(true);
     }
   return(false);
  }

// is a relevant news release due within the next sec seconds?
bool NewsImminent(const datetime now, const int sec)
  {
   int n = ArraySize(g_newsTime);
   for(int i = 0; i < n; i++)
      if(now >= g_newsTime[i] - sec && now <= g_newsTime[i])
         return(true);
   return(false);
  }

int NextNewsIndex(const datetime now, const int afterSec)
  {
   int n = ArraySize(g_newsTime);
   for(int i = 0; i < n; i++)
      if(g_newsTime[i] + afterSec >= now)
         return(i);
   return(-1);
  }

//+------------------------------------------------------------------+
//| Request budget (brokers flag "hyperactive" accounts)             |
//+------------------------------------------------------------------+
bool ReqBudgetOK(const datetime now)
  {
   if(now < g_backoffUntil)
      return(false);
   return(g_reqToday < InpMaxRequestsPerDay);
  }

void ReqCount(const uint retcode)
  {
   g_mayHaveDropped = true;
   // requests the terminal refused locally never reached the broker
   if(retcode == 0 || retcode == TRADE_RETCODE_CLIENT_DISABLES_AT)
      return;
   g_reqToday++;
   if(retcode == TRADE_RETCODE_TOO_MANY_REQUESTS)
      g_backoffUntil = TimeCurrent() + 10;
   if(g_reqToday % 25 == 0)
      GlobalVariableSet(GV("req"), (double)g_reqToday);
   if(g_reqToday == InpMaxRequestsPerDay)
      PrintFormat("%s: Tageslimit fuer Order-Anfragen (%d) erreicht - keine neuen Pending-Orders mehr heute.",
                  EA_NAME, InpMaxRequestsPerDay);
  }

bool PendingRateOK(const datetime now)
  {
   int lim = MathMin(InpMaxPendingReqPerMin, REQBUF - 1);
   int cnt = 0;
   for(int i = 0; i < REQBUF; i++)
      if(g_reqTimes[i] > now - 60)
         cnt++;
   return(cnt < lim);
  }

void PendingRateMark(const datetime now)
  {
   g_reqTimes[g_reqHead] = now;
   g_reqHead = (g_reqHead + 1) % REQBUF;
  }

//+------------------------------------------------------------------+
//| Trading primitives                                               |
//+------------------------------------------------------------------+
void DetectFilling()
  {
   long fm = SymbolInfoInteger(_Symbol, SYMBOL_FILLING_MODE);
   ENUM_SYMBOL_TRADE_EXECUTION exe = (ENUM_SYMBOL_TRADE_EXECUTION)SymbolInfoInteger(_Symbol, SYMBOL_TRADE_EXEMODE);
   if((fm & SYMBOL_FILLING_FOK) != 0)
      g_fillMarket = ORDER_FILLING_FOK;
   else
      if((fm & SYMBOL_FILLING_IOC) != 0)
         g_fillMarket = ORDER_FILLING_IOC;
      else
         if(exe != SYMBOL_TRADE_EXECUTION_MARKET)
            g_fillMarket = ORDER_FILLING_RETURN;
         else
            g_fillMarket = ORDER_FILLING_FOK;

   long em = SymbolInfoInteger(_Symbol, SYMBOL_EXPIRATION_MODE);
   if((em & SYMBOL_EXPIRATION_GTC) != 0)
      g_pendTimeType = ORDER_TIME_GTC;
   else
      g_pendTimeType = ORDER_TIME_DAY;

   long om = SymbolInfoInteger(_Symbol, SYMBOL_ORDER_MODE);
   g_stopOrdersAllowed = ((om & SYMBOL_ORDER_STOP) != 0);
  }

// may this EA send orders right now? (Algo Trading button, EA setting, account)
bool AlgoOn()
  {
   return(TerminalInfoInteger(TERMINAL_TRADE_ALLOWED) != 0 &&
          MQLInfoInteger(MQL_TRADE_ALLOWED) != 0 &&
          AccountInfoInteger(ACCOUNT_TRADE_EXPERT) != 0);
  }

bool RetcodeOK(const uint rc)
  {
   return(rc == TRADE_RETCODE_DONE || rc == TRADE_RETCODE_PLACED || rc == TRADE_RETCODE_DONE_PARTIAL ||
          rc == TRADE_RETCODE_NO_CHANGES);
  }

// sends a market or pending request, trying alternative filling modes if needed
bool SendWithFilling(MqlTradeRequest &req, MqlTradeResult &res, const bool isPending)
  {
   ENUM_ORDER_TYPE_FILLING fills[4];
   int nf = 0;
   if(isPending)
     {
      if(g_fillPendingKnown)
         fills[nf++] = g_fillPending;
      else
        {
         fills[nf++] = ORDER_FILLING_RETURN;
         fills[nf++] = ORDER_FILLING_FOK;
         fills[nf++] = ORDER_FILLING_IOC;
        }
     }
   else
     {
      fills[nf++] = g_fillMarket;
      if(g_fillMarket != ORDER_FILLING_FOK)
         fills[nf++] = ORDER_FILLING_FOK;
      if(g_fillMarket != ORDER_FILLING_IOC)
         fills[nf++] = ORDER_FILLING_IOC;
      if(g_fillMarket != ORDER_FILLING_RETURN)
         fills[nf++] = ORDER_FILLING_RETURN;
     }
   for(int i = 0; i < nf; i++)
     {
      req.type_filling = fills[i];
      ZeroMemory(res);
      ResetLastError();
      bool sent = OrderSend(req, res);
      ReqCount(res.retcode);
      if(res.retcode == TRADE_RETCODE_INVALID_FILL)
         continue;
      if(sent && RetcodeOK(res.retcode))
        {
         if(isPending)
           {
            g_fillPending = fills[i];
            g_fillPendingKnown = true;
           }
         else
            g_fillMarket = fills[i];
         return(true);
        }
      return(false);
     }
   return(false);
  }

void LogFail(const string what, const MqlTradeResult &res)
  {
   PrintFormat("%s: %s fehlgeschlagen - retcode %u (%s), Fehler %d", EA_NAME, what, res.retcode, res.comment, GetLastError());
  }

bool SendMarket(const int dir, const double lots, const double slDist, const double tpDist, const string comment)
  {
   MqlTradeRequest req;
   MqlTradeResult  res;
   for(int attempt = 0; attempt < 3; attempt++)
     {
      MqlTick t;
      if(!SymbolInfoTick(_Symbol, t))
         return(false);
      double price = (dir > 0) ? t.ask : t.bid;
      ZeroMemory(req);
      ZeroMemory(res);
      req.action    = TRADE_ACTION_DEAL;
      req.symbol    = _Symbol;
      req.volume    = lots;
      req.type      = (dir > 0) ? ORDER_TYPE_BUY : ORDER_TYPE_SELL;
      req.price     = price;
      req.sl        = (slDist > 0.0) ? RoundPrice(price - dir * slDist) : 0.0;
      req.tp        = (tpDist > 0.0) ? RoundPrice(price + dir * tpDist) : 0.0;
      req.deviation = (ulong)InpDeviationPoints;
      req.magic     = (ulong)InpMagic;
      req.comment   = comment;
      if(SendWithFilling(req, res, false))
         return(true);
      if(res.retcode == TRADE_RETCODE_INVALID_STOPS)
        {
         // some servers refuse SL/TP on market orders: open without, the stop is attached right after
         req.sl = 0.0;
         req.tp = 0.0;
         if(SendWithFilling(req, res, false))
            return(true);
        }
      if(res.retcode == TRADE_RETCODE_REQUOTE || res.retcode == TRADE_RETCODE_PRICE_CHANGED ||
         res.retcode == TRADE_RETCODE_PRICE_OFF)
         continue;
      LogFail("Market-Order", res);
      return(false);
     }
   return(false);
  }

bool ClosePosition(const ulong ticket, const string why)
  {
   if(!PositionSelectByTicket(ticket))
      return(false);
   double vol = PositionGetDouble(POSITION_VOLUME);
   int dir = ((ENUM_POSITION_TYPE)PositionGetInteger(POSITION_TYPE) == POSITION_TYPE_BUY) ? 1 : -1;
   MqlTradeRequest req;
   MqlTradeResult  res;
   for(int attempt = 0; attempt < 3; attempt++)
     {
      MqlTick t;
      if(!SymbolInfoTick(_Symbol, t))
         return(false);
      ZeroMemory(req);
      ZeroMemory(res);
      req.action    = TRADE_ACTION_DEAL;
      req.symbol    = _Symbol;
      req.position  = ticket;
      req.volume    = vol;
      req.type      = (dir > 0) ? ORDER_TYPE_SELL : ORDER_TYPE_BUY;
      req.price     = (dir > 0) ? t.bid : t.ask;
      req.deviation = (ulong)InpDeviationPoints;
      req.magic     = (ulong)InpMagic;
      req.comment   = "XAS close " + why;
      if(SendWithFilling(req, res, false))
        {
         PrintFormat("%s: Position %I64u geschlossen (%s)", EA_NAME, ticket, why);
         return(true);
        }
      if(res.retcode == RC_POSITION_CLOSED)
         return(true);
      if(res.retcode == TRADE_RETCODE_REQUOTE || res.retcode == TRADE_RETCODE_PRICE_CHANGED ||
         res.retcode == TRADE_RETCODE_PRICE_OFF)
         continue;
      LogFail("Schliessen", res);
      return(false);
     }
   return(false);
  }

bool ModifySLTP(const ulong ticket, const double sl, const double tp)
  {
   MqlTradeRequest req;
   MqlTradeResult  res;
   ZeroMemory(req);
   ZeroMemory(res);
   req.action   = TRADE_ACTION_SLTP;
   req.symbol   = _Symbol;
   req.position = ticket;
   req.sl       = sl;
   req.tp       = tp;
   req.magic    = (ulong)InpMagic;
   ResetLastError();
   bool sent = OrderSend(req, res);
   ReqCount(res.retcode);
   if(sent && RetcodeOK(res.retcode))
      return(true);
   if(InpVerbose)
      LogFail("SL/TP aendern", res);
   return(false);
  }

ulong PlacePending(const int dir, const double price, const double lots, const double slDist,
                   const double tpDist, const int arm)
  {
   MqlTradeRequest req;
   MqlTradeResult  res;
   ZeroMemory(req);
   ZeroMemory(res);
   double p = RoundPrice(price);
   req.action     = TRADE_ACTION_PENDING;
   req.symbol     = _Symbol;
   req.volume     = lots;
   req.type       = (dir > 0) ? ORDER_TYPE_BUY_STOP : ORDER_TYPE_SELL_STOP;
   req.price      = p;
   req.sl         = RoundPrice(p - dir * slDist);
   req.tp         = (tpDist > 0.0) ? RoundPrice(p + dir * tpDist) : 0.0;
   req.type_time  = g_pendTimeType;
   req.expiration = 0;
   req.magic      = (ulong)InpMagic;
   req.comment    = "XAS|" + IntegerToString(arm);
   if(SendWithFilling(req, res, true))
      return(res.order);
   LogFail((dir > 0) ? "Buy-Stop platzieren" : "Sell-Stop platzieren", res);
   return(0);
  }

bool ModifyPending(const ulong ticket, const int dir, const double price, const double slDist, const double tpDist)
  {
   MqlTradeRequest req;
   MqlTradeResult  res;
   ZeroMemory(req);
   ZeroMemory(res);
   double p = RoundPrice(price);
   req.action     = TRADE_ACTION_MODIFY;
   req.order      = ticket;
   req.symbol     = _Symbol;
   req.price      = p;
   req.sl         = RoundPrice(p - dir * slDist);
   req.tp         = (tpDist > 0.0) ? RoundPrice(p + dir * tpDist) : 0.0;
   req.type_time  = g_pendTimeType;
   req.expiration = 0;
   ResetLastError();
   bool sent = OrderSend(req, res);
   ReqCount(res.retcode);
   if(sent && RetcodeOK(res.retcode))
      return(true);
   if(InpVerbose)
      LogFail("Pending aendern", res);
   return(false);
  }

bool DeletePending(const ulong ticket)
  {
   MqlTradeRequest req;
   MqlTradeResult  res;
   ZeroMemory(req);
   ZeroMemory(res);
   req.action = TRADE_ACTION_REMOVE;
   req.order  = ticket;
   ResetLastError();
   bool sent = OrderSend(req, res);
   ReqCount(res.retcode);
   if(sent && RetcodeOK(res.retcode))
      return(true);
   if(InpVerbose)
      LogFail("Pending loeschen", res);
   return(false);
  }

int CountOurPendings()
  {
   int n = 0;
   for(int i = OrdersTotal() - 1; i >= 0; i--)
     {
      ulong tk = OrderGetTicket(i);
      if(tk == 0)
         continue;
      if(OrderGetString(ORDER_SYMBOL) != _Symbol)
         continue;
      if(OrderGetInteger(ORDER_MAGIC) != InpMagic)
         continue;
      n++;
     }
   return(n);
  }

void DeleteAllOurPendings()
  {
   for(int i = OrdersTotal() - 1; i >= 0; i--)
     {
      ulong tk = OrderGetTicket(i);
      if(tk == 0)
         continue;
      if(OrderGetString(ORDER_SYMBOL) != _Symbol)
         continue;
      if(OrderGetInteger(ORDER_MAGIC) != InpMagic)
         continue;
      ENUM_ORDER_TYPE ty = (ENUM_ORDER_TYPE)OrderGetInteger(ORDER_TYPE);
      if(ty == ORDER_TYPE_BUY_STOP || ty == ORDER_TYPE_SELL_STOP ||
         ty == ORDER_TYPE_BUY_LIMIT || ty == ORDER_TYPE_SELL_LIMIT)
         DeletePending(tk);
     }
   // forget a ticket only when the order is really gone (a failed delete is retried later)
   if(g_lpBuy != 0 && !OrderSelect(g_lpBuy))
      g_lpBuy = 0;
   if(g_lpSell != 0 && !OrderSelect(g_lpSell))
      g_lpSell = 0;
   if(g_stBuy != 0 && !OrderSelect(g_stBuy))
      g_stBuy = 0;
   if(g_stSell != 0 && !OrderSelect(g_stSell))
      g_stSell = 0;
  }

//+------------------------------------------------------------------+
//| Money management                                                 |
//+------------------------------------------------------------------+
double RiskMoneyBase(const double riskPct)
  {
   double eq = AccountInfoDouble(ACCOUNT_EQUITY);
   double r = eq * riskPct / 100.0;
   if(InpDrawdownThrottle && g_peak > 0.0 && InpMaxDrawdownPercent > 0.0)
     {
      double dd = (g_peak - eq) / g_peak * 100.0;
      double f = 1.0 - dd / InpMaxDrawdownPercent;
      f = MathMax(0.25, MathMin(1.0, f));
      r *= f;
     }
   if(g_consecLoss >= 3)
      r *= 0.5;   // anti-martingale: smaller size after a losing streak
   return(r);
  }

double RiskMoney(const int k)
  {
   return(RiskMoneyBase(InpRiskPercent) * ConfidenceFactor(k));
  }

// lot size for a live entry of arm k (minimum lot while the arm is not proven yet)
double LotsFor(const int k, const double slDist)
  {
   if(!g_warmup)
      return(CalcLots(slDist, RiskMoney(k)));
   double vmin = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_MIN);
   double minRisk = vmin * (slDist * ValuePerPrice() + MathMax(0.0, g_commissionPerLot));
   return(CalcLots(slDist, MathMin(RiskMoneyBase(InpRiskPercent), minRisk * 1.0001)));
  }

double CalcLots(const double slDist, const double riskMoney)
  {
   double vpp = ValuePerPrice();
   if(vpp <= 0.0 || slDist <= 0.0 || riskMoney <= 0.0)
      return(0.0);
   double lossPerLot = slDist * vpp + MathMax(0.0, g_commissionPerLot);
   double lots = riskMoney / lossPerLot;
   double step = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_STEP);
   double vmin = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_MIN);
   double vmax = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_MAX);
   if(step <= 0.0)
      step = 0.01;
   if(vmin <= 0.0)
      vmin = step;
   lots = MathMin(lots, MathMin(vmax, InpMaxLot));
   lots = MathFloor(lots / step + 1e-7) * step;   // after the cap, so the result stays on the step grid
   if(lots < vmin - 1e-9)
     {
      // the minimum lot is allowed only if it does not exceed the risk budget by more than 25 %
      if(vmin * lossPerLot <= riskMoney * 1.25 && vmin <= InpMaxLot)
         lots = vmin;
      else
         return(0.0);
     }
   // margin check: at most InpMaxMarginPct of the equity and at most 50 % of the free margin
   // (important with low leverage, e.g. 1:20 for gold in the EU)
   MqlTick t;
   if(SymbolInfoTick(_Symbol, t))
     {
      double freeM = AccountInfoDouble(ACCOUNT_MARGIN_FREE);
      double eq = AccountInfoDouble(ACCOUNT_EQUITY);
      double cap = MathMin(freeM * 0.5, eq * MathMax(1.0, InpMaxMarginPct) / 100.0);
      double m = 0.0;
      while(lots >= vmin - 1e-9)
        {
         if(!OrderCalcMargin(ORDER_TYPE_BUY, _Symbol, lots, t.ask, m))
            break;
         if(m <= cap)
            break;
         lots -= step;
        }
      if(lots < vmin - 1e-9)
         return(0.0);
     }
   return(NormalizeDouble(lots, VolumeDigits(step)));
  }

//+------------------------------------------------------------------+
//| Day / drawdown state                                             |
//+------------------------------------------------------------------+
void PrintLearningReport()
  {
   PrintFormat("%s: ---- Lern-Report ----", EA_NAME);
   for(int k = 0; k < NUM_ARMS; k++)
     {
      PrintFormat("%-7s n=%5d  Treffer=%5.1f%%  E[R]=%+.3f  Score=%+.3f  %s",
                  g_def[k].name, g_st[k].nTotal,
                  (g_st[k].nTotal > 0 ? 100.0 * g_st[k].nWins / g_st[k].nTotal : 0.0),
                  ArmMean(k), ArmScore(k), (ArmGated(k) ? "FREIGEGEBEN" : "gesperrt"));
     }
   PrintFormat("%s: Live: %d Trades, Netto %.2f | News: %d Trades, Netto %.2f | Ausfuehrungs-Abzug %.3fR | Kommission %.2f/Lot",
               EA_NAME, g_liveN, g_liveNet, g_newsN, g_newsNet, ExecPenalty(), g_commissionPerLot);
  }

void CheckNewDay(const datetime now)
  {
   MqlDateTime d;
   TimeToStruct(now, d);
   int key = d.year * 10000 + d.mon * 100 + d.day;
   if(key == g_dayKey)
      return;
   bool firstCall = (g_dayKey == 0);
   g_dayKey = key;
   double eq = AccountInfoDouble(ACCOUNT_EQUITY);
   int storedKey = GlobalVariableCheck(GV("day")) ? (int)GlobalVariableGet(GV("day")) : 0;
   if(storedKey == key && GlobalVariableCheck(GV("dayEq")))
     {
      g_dayStartEq  = GlobalVariableGet(GV("dayEq"));
      g_tradesToday = GlobalVariableCheck(GV("trades")) ? (int)GlobalVariableGet(GV("trades")) : 0;
      g_reqToday    = GlobalVariableCheck(GV("req")) ? (int)GlobalVariableGet(GV("req")) : 0;
      g_warmTradesToday = GlobalVariableCheck(GV("wtrades")) ? (int)GlobalVariableGet(GV("wtrades")) : 0;
      g_dayLocked   = GlobalVariableCheck(GV("dlock")) && (int)GlobalVariableGet(GV("dlock")) == key;
      // a stored day lock only stays if the CURRENT settings still call for it
      // (e.g. after switching to a version with a different or no daily limit)
      if(g_dayLocked)
        {
         double dPL = eq - g_dayStartEq;
         bool stillLoss = (InpDailyLossPercent > 0.0 && dPL <= -g_dayStartEq * InpDailyLossPercent / 100.0);
         bool stillGain = (InpDailyProfitPercent > 0.0 && dPL >= g_dayStartEq * InpDailyProfitPercent / 100.0);
         if(!stillLoss && !stillGain)
           {
            g_dayLocked = false;
            GlobalVariableDel(GV("dlock"));
           }
        }
     }
   else
     {
      g_dayStartEq  = eq;
      g_tradesToday = 0;
      g_reqToday    = 0;
      g_warmTradesToday = 0;
      g_dayLocked   = false;
      // the losing-streak halving only applies within one day; otherwise a deep drawdown
      // (throttle 0.25 x halving 0.5) can push even the minimum lot over the risk budget
      // and the EA would never trade again (no trade -> no win -> no reset)
      g_consecLoss = 0;
      GlobalVariableSet(GV("closs"), 0.0);
      GlobalVariableSet(GV("day"), (double)key);
      GlobalVariableSet(GV("dayEq"), eq);
      GlobalVariableSet(GV("trades"), 0.0);
      GlobalVariableSet(GV("wtrades"), 0.0);
      GlobalVariableSet(GV("req"), 0.0);
      GlobalVariablesFlush();
      if(!firstCall)
         PrintLearningReport();
     }
   if(g_dayStartEq <= 0.0)
      g_dayStartEq = eq;
   if(g_isTester)
      BuildTesterNews(now);
  }

void UpdateRiskState()
  {
   double eq = AccountInfoDouble(ACCOUNT_EQUITY);
   if(eq > g_peak)
     {
      g_peak = eq;
      if(g_peak > g_peakWritten * 1.001)
        {
         GlobalVariableSet(GV("peak"), g_peak);
         GlobalVariablesFlush();
         g_peakWritten = g_peak;
        }
     }
   if(!g_ddLocked && InpMaxDrawdownPercent > 0.0 && g_peak > 0.0 &&
      eq <= g_peak * (1.0 - InpMaxDrawdownPercent / 100.0))
     {
      g_ddLocked = true;
      GlobalVariableSet(GV("ddlock"), 1.0);
      GlobalVariablesFlush();
      PrintFormat("%s: NOT-STOPP - maximaler Drawdown von %.1f%% erreicht. Handel gestoppt.", EA_NAME, InpMaxDrawdownPercent);
      if(!g_isTester)
         Alert(EA_NAME, ": NOT-STOPP - maximaler Drawdown erreicht. Handel gestoppt.");
     }
   if(!g_dayLocked && g_dayStartEq > 0.0)
     {
      double dayPL = eq - g_dayStartEq;
      bool hitLoss = (InpDailyLossPercent > 0.0 && dayPL <= -g_dayStartEq * InpDailyLossPercent / 100.0);
      bool hitGain = (InpDailyProfitPercent > 0.0 && dayPL >= g_dayStartEq * InpDailyProfitPercent / 100.0);
      if(hitLoss || hitGain)
        {
         g_dayLocked = true;
         GlobalVariableSet(GV("dlock"), (double)g_dayKey);
         GlobalVariablesFlush();
         PrintFormat("%s: Tageslimit erreicht (%s, Tages-P/L %.2f). Pause bis morgen.",
                     EA_NAME, (hitLoss ? "Verlust" : "Gewinnziel"), dayPL);
        }
     }
  }

//+------------------------------------------------------------------+
//| Filters                                                          |
//+------------------------------------------------------------------+
bool TerminalTradingAllowed()
  {
   if(TerminalInfoInteger(TERMINAL_TRADE_ALLOWED) == 0)
      return(false);
   if(MQLInfoInteger(MQL_TRADE_ALLOWED) == 0)
      return(false);
   if(AccountInfoInteger(ACCOUNT_TRADE_EXPERT) == 0)
      return(false);
   if(AccountInfoInteger(ACCOUNT_TRADE_ALLOWED) == 0)
      return(false);
   if((ENUM_SYMBOL_TRADE_MODE)SymbolInfoInteger(_Symbol, SYMBOL_TRADE_MODE) != SYMBOL_TRADE_MODE_FULL)
      return(false);
   return(true);
  }

bool StraddleBusy(const datetime now)
  {
   if(!InpNewsStraddle || g_stEvent == 0)
      return(false);
   if(g_stPlaced && !g_stDone)
      return(true);
   // keep the regular arms away from the minutes right before a straddle
   if(now >= g_stEvent - InpStraddleLeadSec - 120 && now <= g_stEvent + InpStraddleExpireSec)
      return(true);
   return(false);
  }

void EvaluateFilters(const MqlTick &t, const datetime gmt)
  {
   MqlDateTime g;
   TimeToStruct(gmt, g);
   g_hourGMT = g.hour;
   g_minGMT  = g.min;
   g_sess    = SessionOf(g.hour);
   int hm = g.hour * 60 + g.min;

   // Bitcoin trades 7 days a week: the weekend rules only apply if weekend trading is off
   bool weekend  = !InpTradeWeekend && (g.day_of_week == 6 || g.day_of_week == 0);
   bool session  = InSessionHour(g.hour);
   bool friStop  = !InpTradeWeekend && (g.day_of_week == 5 && g.hour >= InpFridayStopGMT);
   bool friClose = !InpTradeWeekend && (g.day_of_week == 5 && g.hour >= InpFridayCloseGMT);

   // daily rollover 17:00 New York: from InpRolloverPauseMin before to 2x + 15 min after
   int roll = IsUsDst(gmt) ? 21 * 60 : 22 * 60;
   int diff = hm - roll;
   if(diff > 720)
      diff -= 1440;
   if(diff < -720)
      diff += 1440;
   bool rollover = (InpRolloverPauseMin > 0 && diff >= -InpRolloverPauseMin && diff <= 2 * InpRolloverPauseMin + 15);
   // open learning-arm trades are closed 5 minutes before the rollover (spread spikes hit the stops)
   g_rollFlat = (InpRolloverPauseMin > 0 && diff >= -5 && diff <= 2 * InpRolloverPauseMin + 15);
   rollover = rollover || g_rollFlat;   // never open what would be closed a moment later

   double spread = t.ask - t.bid;
   // the absolute cap grows with the gold price (0.012 % of the price, e.g. 0.60 at 5000)
   bool spreadOK = (spread <= MathMax(InpMaxSpreadUSD, 0.00012 * t.bid));
   // relative filter: a sudden spread spike (news, rollover, thin market) blocks new trades
   if(InpMaxSpreadToAvg > 0.0 && g_spreadAvg > 0.0 && spread > InpMaxSpreadToAvg * g_spreadAvg)
      spreadOK = false;
   bool atrOK    = (g_V >= InpMinAtrUSD && g_V <= InpMaxAtrUSD);

   g_inNews = NewsWindow(t.time);
   g_newsFlat = (InpNewsMode == XAS_NEWS_AVOID && NewsImminent(t.time, 120));
   bool newsOK = !(InpNewsMode == XAS_NEWS_AVOID && (g_inNews || g_newsFlat));

   g_forceFlat = friClose || weekend || ((g_dayLocked || g_ddLocked) && InpCloseOnLimit);

   g_reason = "";
   if(!g_dataOK)
      g_reason = "warte auf Kursdaten";
   else if(weekend)
      g_reason = "Wochenende";
   else if(friStop)
      g_reason = "Freitag-Abend";
   else if(!session)
      g_reason = "ausserhalb Handelszeit";
   else if(rollover)
      g_reason = "Tageswechsel (Spreads)";
   else if(!spreadOK)
      g_reason = "Spread zu hoch (" + DoubleToString(spread, 2) + ")";
   else if(!atrOK)
      g_reason = "Volatilitaet ausserhalb Bereich";
   else if(!newsOK)
      g_reason = "News-Pause";

   g_virtOK = (g_reason == "");

   bool tradeAllowed = TerminalTradingAllowed();
   bool accountOK = (g_isDemo || g_isTester || InpAllowRealAccount);
   bool busy = StraddleBusy(t.time);
   g_liveOK = g_virtOK && tradeAllowed && accountOK && !g_dayLocked && !g_ddLocked && !g_forceFlat && !busy &&
              t.time >= g_lossPauseUntil && g_tradesToday < InpMaxTradesPerDay;
   if(g_virtOK && !g_liveOK)
     {
      if(g_ddLocked)
         g_reason = "NOT-STOPP (Drawdown)";
      else if(g_dayLocked)
         g_reason = "Tageslimit erreicht";
      else if(!tradeAllowed)
         g_reason = "Algo-Trading ist AUS";
      else if(!accountOK)
         g_reason = "Echtgeld-Konto gesperrt (Einstellung)";
      else if(busy)
         g_reason = "News-Straddle aktiv";
      else if(t.time < g_lossPauseUntil)
         g_reason = "Pause nach Verlustserie";
      else if(g_tradesToday >= InpMaxTradesPerDay)
         g_reason = "max. Trades heute";
     }
  }

//+------------------------------------------------------------------+
//| Shadow (virtual) trading engine                                  |
//+------------------------------------------------------------------+
void ShadowClose(const int k, const double exitPrice, const MqlTick &t)
  {
   // same definition as live: R = net result / (stop distance + commission)
   double risk = MathMax(g_st[k].vRisk + g_st[k].vCost, TickSize());
   double r = (g_st[k].vDir * (exitPrice - g_st[k].vEntry) - g_st[k].vCost) / risk;
   r = MathMax(R_MIN, MathMin(R_MAX, r));
   UpdateStats(k, r, g_st[k].vSess, t.time);
   RecordVirtualResult(g_st[k].vSignal, r);
   if(InpVerbose)
      PrintFormat("%s: Schatten %s %s geschlossen: %+.2fR", EA_NAME, g_def[k].name,
                  (g_st[k].vDir > 0 ? "BUY" : "SELL"), r);
   g_st[k].vActive = false;
   g_st[k].anchorMsc = t.time_msc;
   if(g_def[k].family == FAM_IMPULSE)
      g_st[k].cooldownUntil = t.time + 5;
  }

void ShadowManage(const int k, const MqlTick &t)
  {
   int dir = g_st[k].vDir;
   double unit = g_st[k].vUnit;
   double px = (dir > 0) ? t.bid : t.ask;

   // news is due (AVOID mode) or the rollover is near: the live trade is closed, so the shadow trade is too
   if(g_newsFlat || g_rollFlat)
     {
      ShadowClose(k, px, t);
      return;
     }

   // stop-loss: filled at the current price (includes gap slippage)
   if((dir > 0 && px <= g_st[k].vSL) || (dir < 0 && px >= g_st[k].vSL))
     {
      ShadowClose(k, px, t);
      return;
     }
   // take-profit: limit order, filled at the target
   if(g_st[k].vTP > 0.0 && ((dir > 0 && px >= g_st[k].vTP) || (dir < 0 && px <= g_st[k].vTP)))
     {
      ShadowClose(k, g_st[k].vTP, t);
      return;
     }
   // time stop
   if(g_def[k].maxHoldMin > 0 && SecondsBetween(t.time, g_st[k].vOpen) >= g_def[k].maxHoldMin * 60)
     {
      ShadowClose(k, px, t);
      return;
     }
   double move = dir * (px - g_st[k].vEntry);
   // break-even
   if(g_def[k].beR > 0.0 && !g_st[k].vBE && move >= g_def[k].beR * g_st[k].vRisk)
     {
      double be = g_st[k].vEntry + dir * (g_st[k].vCost + TickSize());
      if(dir * (be - g_st[k].vSL) > 0.0)
         g_st[k].vSL = be;
      g_st[k].vBE = true;
     }
   // trailing stop
   if(g_def[k].trailStartK > 0.0 && move >= g_def[k].trailStartK * unit)
     {
      double tr = px - dir * g_def[k].trailDistK * unit;
      if(dir * (tr - g_st[k].vSL) > 0.0)
         g_st[k].vSL = tr;
     }
  }

void ShadowOpen(const int k, const int dir, const double fill, const double sl, const double tp,
                const double unit, const MqlTick &t)
  {
   g_st[k].vActive = true;
   g_st[k].vDir    = dir;
   g_st[k].vEntry  = fill;
   g_st[k].vSL     = sl;
   g_st[k].vTP     = tp;
   g_st[k].vRisk   = MathMax(MathAbs(fill - sl), TickSize());
   g_st[k].vUnit   = unit;
   g_st[k].vCost   = CommissionPrice();
   g_st[k].vOpen   = t.time;
   g_st[k].vBE     = false;
   g_signalSeq++;
   g_st[k].vSignal = g_signalSeq;
   g_st[k].vSess   = g_sess;
   if(InpVerbose)
      PrintFormat("%s: Schatten %s %s @ %.2f SL %.2f TP %.2f", EA_NAME, g_def[k].name,
                  (dir > 0 ? "BUY" : "SELL"), fill, sl, tp);

   // arms executed with market orders are mirrored to the account immediately
   if(k == g_liveArm && !IsPendingArm(k))
      LiveMarketEntry(k, dir, g_def[k].slK * unit, g_def[k].tpK * unit, unit);
  }

void ShadowPendingCheck(const int k, const MqlTick &t)
  {
   if(g_st[k].pBuy > 0.0 && t.ask >= g_st[k].pBuy)
     {
      double fill = t.ask + InpShadowSlipUSD;
      double p = g_st[k].pBuy;
      double sl = p - g_st[k].pSlDist;
      if(fill - sl > 1.2 * g_st[k].pSlDist)     // same slippage rule as AdoptPosition
         sl = fill - g_st[k].pSlDist;
      g_st[k].pActive = false;
      ShadowOpen(k, 1, fill, sl, p + g_st[k].pTpDist, g_st[k].pUnit, t);
      return;
     }
   if(g_st[k].pSell > 0.0 && t.bid <= g_st[k].pSell)
     {
      double fill = t.bid - InpShadowSlipUSD;
      double p = g_st[k].pSell;
      double sl = p + g_st[k].pSlDist;
      if(sl - fill > 1.2 * g_st[k].pSlDist)
         sl = fill + g_st[k].pSlDist;
      g_st[k].pActive = false;
      ShadowOpen(k, -1, fill, sl, p - g_st[k].pTpDist, g_st[k].pUnit, t);
     }
  }

void ShadowSqueezeSetup(const int k, const MqlTick &t)
  {
   double oldBuy  = g_st[k].pActive ? g_st[k].pBuy : 0.0;
   double oldSell = g_st[k].pActive ? g_st[k].pSell : 0.0;
   double oldSl   = g_st[k].pActive ? g_st[k].pSlDist : 0.0;
   double oldUnit = g_st[k].pUnit;
   g_st[k].pActive = false;
   g_st[k].pBuy = 0.0;
   g_st[k].pSell = 0.0;
   int n = g_def[k].lookback;
   if(n < 2 || g_V <= 0.0)
      return;
   double hi[];
   double lo[];
   if(CopyHigh(_Symbol, PERIOD_M1, 1, n, hi) != n || CopyLow(_Symbol, PERIOD_M1, 1, n, lo) != n)
      return;
   double hh = hi[ArrayMaximum(hi)];
   double ll = lo[ArrayMinimum(lo)];
   double ratio = (hh - ll) / (g_V * MathSqrt((double)n));
   if(ratio > g_def[k].entryK)
      return;
   double unit = ArmUnit(k);
   double slDist = g_def[k].slK * unit;
   // hysteresis for the stop distance as well: the ATR moves every bar, and every
   // changed SL/TP of a resting order is a broker request
   if(oldSl > 0.0 && oldUnit > 0.0 && MathAbs(slDist - oldSl) < MathMax(0.10 * oldSl, 2.0 * TickSize()))
     {
      slDist = oldSl;
      unit = oldUnit;
     }
   if(t.ask - t.bid > InpMaxSpreadToStop * slDist)
      return;
   double buf  = g_def[k].bufferK * g_V;
   // bar highs/lows are bid prices, a buy-stop triggers on the ask: add the spread
   double buy  = hh + buf + MathMax(t.ask - t.bid, g_spreadAvg);
   double sell = ll - buf;
   if(g_def[k].trend)
     {
      if(g_trend > 0)
         sell = 0.0;
      else
         if(g_trend < 0)
            buy = 0.0;
         else
            return;
     }
   double minD = MinStopDist();
   // hysteresis: tiny level changes from bar to bar do not move the order
   // (every change is a broker request)
   double hyst = MathMax(0.10 * slDist, 2.0 * TickSize());
   if(buy > 0.0 && oldBuy > t.ask && MathAbs(buy - oldBuy) < hyst)
      buy = oldBuy;
   if(sell > 0.0 && oldSell > 0.0 && oldSell < t.bid && MathAbs(sell - oldSell) < hyst)
      sell = oldSell;
   // level already crossed: the breakout happened without us - do not chase.
   // Closer than the broker minimum: a new order is not possible, but an order that is
   // already waiting stays (the broker keeps it; the stops level only limits placing/moving)
   if(buy > 0.0 && buy != oldBuy && buy < t.ask + minD)
      buy = (buy > t.ask && oldBuy > t.ask) ? oldBuy : 0.0;
   if(sell > 0.0 && sell != oldSell && sell > t.bid - minD)
      sell = (sell < t.bid && oldSell > 0.0 && oldSell < t.bid) ? oldSell : 0.0;
   if(buy <= 0.0 && sell <= 0.0)
      return;
   // a kept order inside the broker minimum cannot be modified at the broker:
   // keep its stop distance and volume too, so shadow and live order stay identical
   if(oldSl > 0.0 && oldUnit > 0.0 &&
      ((buy > 0.0 && buy == oldBuy && buy < t.ask + minD) ||
       (sell > 0.0 && sell == oldSell && sell > t.bid - minD)))
     {
      slDist = oldSl;
      unit   = oldUnit;
     }
   g_st[k].pActive = true;
   g_st[k].pBuy    = (buy > 0.0) ? RoundPrice(buy) : 0.0;
   g_st[k].pSell   = (sell > 0.0) ? RoundPrice(sell) : 0.0;
   g_st[k].pSlDist = slDist;
   g_st[k].pTpDist = g_def[k].tpK * unit;
   g_st[k].pUnit   = unit;
  }

void ShadowImpulseCheck(const int k, const MqlTick &t)
  {
   if(g_V <= 0.0)
      return;
   if(InpImpulseExec == XAS_IMP_PENDING)
     {
      // pending mode: the shadow keeps a virtual stop order that moves with exactly the
      // rule the live order follows; ShadowPendingCheck handles the trigger
      double wb, ws, sd, td, u;
      ImpulseDesired(k, t, wb, ws, sd, td, u);
      double step = MathMax(0.5 * g_def[k].entryK * g_V, 2.0 * TickSize());
      if(wb <= 0.0)
         g_st[k].pBuy = 0.0;
      else
         if(g_st[k].pBuy <= 0.0 || MathAbs(wb - g_st[k].pBuy) >= step)
            g_st[k].pBuy = RoundPrice(wb);
      if(ws <= 0.0)
         g_st[k].pSell = 0.0;
      else
         if(g_st[k].pSell <= 0.0 || MathAbs(ws - g_st[k].pSell) >= step)
            g_st[k].pSell = RoundPrice(ws);
      // the stop distance follows the ATR only in steps of 10 % (fewer order changes),
      // and not while a waiting order sits inside the broker minimum (the live order
      // cannot be modified there, so the shadow must not change it either)
      double mD = MinStopDist();
      bool locked = (g_st[k].pBuy > 0.0 && g_st[k].pBuy < t.ask + mD) ||
                    (g_st[k].pSell > 0.0 && g_st[k].pSell > t.bid - mD);
      if(g_st[k].pSlDist <= 0.0 ||
         (!locked && MathAbs(sd - g_st[k].pSlDist) >= MathMax(0.10 * sd, 2.0 * TickSize())))
        {
         g_st[k].pSlDist = sd;
         g_st[k].pTpDist = td;
         g_st[k].pUnit   = u;
        }
      g_st[k].pActive = (g_st[k].pBuy > 0.0 || g_st[k].pSell > 0.0);
      return;
     }
   long from = t.time_msc - (long)g_def[k].lookback * 1000;
   if(g_st[k].anchorMsc > from)
      from = g_st[k].anchorMsc;
   double minAsk, maxBid;
   if(!WindowExtremes(from, minAsk, maxBid))
      return;
   double D = g_def[k].entryK * g_V;
   double unit = ArmUnit(k);
   double slDist = g_def[k].slK * unit;
   double tpDist = g_def[k].tpK * unit;
   if(t.ask - t.bid > InpMaxSpreadToStop * slDist)
      return;
   int dir = 0;
   double lvl = 0.0;
   if(t.ask - minAsk >= D)
     {
      dir = 1;
      lvl = minAsk + D;
     }
   else
      if(maxBid - t.bid >= D)
        {
         dir = -1;
         lvl = maxBid - D;
        }
   if(dir == 0)
      return;
   if(g_def[k].trend && dir != g_trend)
      return;
   double fill = (dir > 0) ? t.ask + InpShadowSlipUSD : t.bid - InpShadowSlipUSD;
   // stops relative to the order price (pending mode) or to the market price (market mode)
   double basePx = (dir > 0) ? t.ask : t.bid;
   if(InpImpulseExec == XAS_IMP_PENDING)
      basePx = lvl;
   ShadowOpen(k, dir, fill, basePx - dir * slDist, basePx + dir * tpDist, unit, t);
  }

void ShadowPullbackCheck(const int k, const MqlTick &t)
  {
   if(g_trend == 0 || g_V <= 0.0)
      return;
   int dir = 0;
   if(g_trend > 0 && g_rsi2 < 30.0 && g_rsi1 >= 30.0)
      dir = 1;
   else
      if(g_trend < 0 && g_rsi2 > 70.0 && g_rsi1 <= 70.0)
         dir = -1;
   if(dir == 0)
      return;
   double unit = ArmUnit(k);
   double slDist = g_def[k].slK * unit;
   double tpDist = g_def[k].tpK * unit;
   if(t.ask - t.bid > InpMaxSpreadToStop * slDist)
      return;
   double px = (dir > 0) ? t.ask : t.bid;
   double fill = px + dir * InpShadowSlipUSD;
   ShadowOpen(k, dir, fill, px - dir * slDist, px + dir * tpDist, unit, t);
  }

void ShadowTick(const MqlTick &t, const bool newBar)
  {
   for(int k = 0; k < NUM_ARMS; k++)
     {
      if(!ArmEnabled(k))
         continue;
      // open shadow trades are always managed to the end
      if(g_st[k].vActive)
        {
         ShadowManage(k, t);
         if(g_st[k].vActive)
            continue;
        }
      // no new shadow entries while the filters say "do not trade"
      if(!g_virtOK || g_barCount < 2)
        {
         g_st[k].pActive = false;
         continue;
        }
      if(g_st[k].pActive)
        {
         ShadowPendingCheck(k, t);
         if(g_st[k].vActive)
            continue;
        }
      if(t.time < g_st[k].cooldownUntil)
         continue;
      int fam = g_def[k].family;
      if(fam == FAM_SQUEEZE)
        {
         if(newBar)
            ShadowSqueezeSetup(k, t);
        }
      else
         if(fam == FAM_IMPULSE)
            ShadowImpulseCheck(k, t);
         else
            if(fam == FAM_PULLBACK && newBar)
               ShadowPullbackCheck(k, t);
     }
  }

//+------------------------------------------------------------------+
//| Live engine                                                      |
//+------------------------------------------------------------------+
int TrackGet(const long posId, const bool create)
  {
   for(int i = 0; i < MAXTRACK; i++)
      if(g_track[i].used && g_track[i].posId == posId)
         return(i);
   if(!create)
      return(-1);
   int slot = -1;
   for(int i = 0; i < MAXTRACK; i++)
      if(!g_track[i].used)
        {
         slot = i;
         break;
        }
   if(slot < 0)
     {
      // table full: drop the oldest entry
      slot = 0;
      for(int i = 1; i < MAXTRACK; i++)
         if(g_track[i].openTime < g_track[slot].openTime)
            slot = i;
     }
   g_track[slot].used       = true;
   g_track[slot].posId      = posId;
   g_track[slot].arm        = -1;
   g_track[slot].dir        = 0;
   g_track[slot].signal     = -1;
   g_track[slot].unit       = 0.0;
   g_track[slot].risk       = 0.0;
   g_track[slot].riskMoney  = 0.0;
   g_track[slot].volume     = 0.0;
   g_track[slot].entryCost  = 0.0;
   g_track[slot].slip       = 0.0;
   g_track[slot].spread     = 0.0;
   g_track[slot].adopted    = false;
   g_track[slot].forced     = false;
   g_track[slot].slFail     = 0;
   g_track[slot].openTime   = TimeCurrent();
   g_track[slot].lastModify = 0;
   g_track[slot].lastClose  = 0;
   return(slot);
  }

void AdoptPosition(const int j, const ulong ticket, const MqlTick &t)
  {
   if(!PositionSelectByTicket(ticket))
      return;
   string cm = PositionGetString(POSITION_COMMENT);
   int arm = -1;
   string parts[];
   if(StringSplit(cm, '|', parts) >= 2 && parts[0] == "XAS")
      arm = (int)StringToInteger(parts[1]);
   if(arm < 0 || arm >= NUM_DEFS)
      arm = g_track[j].arm;
   if(arm < 0 || arm >= NUM_DEFS)
      arm = g_lastSentArm;
   if(arm < 0 || arm >= NUM_DEFS)
      arm = 0;
   int dir = ((ENUM_POSITION_TYPE)PositionGetInteger(POSITION_TYPE) == POSITION_TYPE_BUY) ? 1 : -1;
   double open = PositionGetDouble(POSITION_PRICE_OPEN);
   double sl   = PositionGetDouble(POSITION_SL);
   double tp   = PositionGetDouble(POSITION_TP);
   double vol  = PositionGetDouble(POSITION_VOLUME);
   datetime posTime = (datetime)PositionGetInteger(POSITION_TIME);
   // "fresh" = opened by this EA a moment ago (not an old position found after a restart)
   bool fresh = (SecondsBetween(TimeCurrent(), posTime) <= 60);
   bool fromLast = (fresh && arm == g_lastSentArm);

   double unit = (fromLast && g_lastSentUnit > 0.0) ? g_lastSentUnit : ArmUnit(arm);
   double intended = (fromLast && g_lastSentRisk > 0.0) ? g_lastSentRisk : g_def[arm].slK * unit;
   double lossDist = (sl > 0.0) ? dir * (open - sl) : 0.0;   // > 0 only if the stop is on the loss side
   double risk = (lossDist > 0.0) ? lossDist : intended;
   double slip = (fresh && lossDist > 0.0) ? MathMax(0.0, lossDist - intended) : 0.0;

   // slippage control: a stop order filled far away from its price would risk more than planned.
   // Re-anchor the stop to the real fill price so the loss stays at the planned distance.
   if(fresh && lossDist > 0.0 && intended > 0.0 && lossDist > 1.2 * intended)
     {
      double nsl = RoundPrice(open - dir * intended);
      double px = (dir > 0) ? t.bid : t.ask;
      if(dir * (px - nsl) >= MinStopDist())
        {
         if(ModifySLTP(ticket, nsl, tp))
           {
            PrintFormat("%s: Slippage %.2f USD beim Einstieg - Stop auf geplanten Abstand gesetzt.", EA_NAME, slip);
            risk = intended;
           }
        }
     }
   risk = MathMax(risk, TickSize());

   g_track[j].arm       = arm;
   g_track[j].dir       = dir;
   g_track[j].unit      = unit;
   g_track[j].risk      = risk;
   g_track[j].volume    = vol;
   g_track[j].riskMoney = risk * ValuePerPrice() * vol + MathMax(0.0, g_commissionPerLot) * vol;
   g_track[j].openTime  = posTime;
   g_track[j].slip      = slip;
   g_track[j].spread    = t.ask - t.bid;
   g_track[j].signal    = -1;
   if(arm < NUM_ARMS && g_st[arm].vActive && g_st[arm].vDir == dir)
      g_track[j].signal = g_st[arm].vSignal;
   g_track[j].adopted   = true;
   PrintFormat("%s: LIVE %s %s %.2f Lot @ %.2f (SL %.2f, Risiko %.2f %s)", EA_NAME, g_def[arm].name,
               (dir > 0 ? "BUY" : "SELL"), vol, open, sl, g_track[j].riskMoney,
               AccountInfoString(ACCOUNT_CURRENCY));
  }

// positions opened by a broker-side stop order are often seen before the shadow trade of the
// same signal; link them afterwards so live and shadow results can be compared
void LinkSignals(const MqlTick &t)
  {
   for(int j = 0; j < MAXTRACK; j++)
     {
      if(!g_track[j].used || !g_track[j].adopted || g_track[j].signal > 0)
         continue;
      int arm = g_track[j].arm;
      if(arm < 0 || arm >= NUM_ARMS)
         continue;
      if(SecondsBetween(t.time, g_track[j].openTime) > 60)
         continue;
      if(g_st[arm].vActive && g_st[arm].vDir == g_track[j].dir)
         g_track[j].signal = g_st[arm].vSignal;
     }
  }

void ManagePosition(const int j, const ulong ticket, const MqlTick &t)
  {
   if(!PositionSelectByTicket(ticket))
      return;
   // nothing can be sent while Algo Trading is off: do not burn requests
   if(!g_isTester && !AlgoOn())
      return;
   int dir = ((ENUM_POSITION_TYPE)PositionGetInteger(POSITION_TYPE) == POSITION_TYPE_BUY) ? 1 : -1;
   g_track[j].dir = dir;
   int arm = g_track[j].arm;
   double open = PositionGetDouble(POSITION_PRICE_OPEN);
   double sl = PositionGetDouble(POSITION_SL);
   double tp = PositionGetDouble(POSITION_TP);
   double px = (dir > 0) ? t.bid : t.ask;
   double unit = g_track[j].unit;
   double minD = MinStopDist();

   // 1) forced exit (Friday close, weekend, limits) and - for the learning arms - before news
   bool newsExit = ((g_newsFlat || g_rollFlat) && arm >= 0 && arm < NUM_ARMS);
   if(g_forceFlat || newsExit)
     {
      if(SecondsBetween(t.time, g_track[j].lastClose) >= 2)
        {
         g_track[j].lastClose = t.time;
         // a risk-rule exit is not an execution difference: no live/shadow pair
         // (the news exit is part of the strategy, the shadow closes at the same moment)
         if(!newsExit)
            g_track[j].forced = true;
         ClosePosition(ticket, newsExit ? (g_newsFlat ? "vor News" : "vor Tageswechsel") : "Limit/Wochenende");
        }
      return;
     }
   // 2) time stop
   if(arm >= 0 && g_def[arm].maxHoldMin > 0 && SecondsBetween(t.time, g_track[j].openTime) >= g_def[arm].maxHoldMin * 60)
     {
      if(SecondsBetween(t.time, g_track[j].lastClose) >= 2)
        {
         g_track[j].lastClose = t.time;
         ClosePosition(ticket, "Zeit-Stopp");
        }
      return;
     }
   // 3) every live position must have a stop-loss
   if(sl <= 0.0)
     {
      double nsl = open - dir * g_track[j].risk;
      // price is already beyond the intended stop, or the stop was refused three times: exit now
      if(dir * (px - nsl) <= minD || g_track[j].slFail >= 3)
        {
         if(SecondsBetween(t.time, g_track[j].lastClose) >= 2)
           {
            g_track[j].lastClose = t.time;
            g_track[j].forced = true;
            ClosePosition(ticket, (g_track[j].slFail >= 3) ? "SL nicht setzbar" : "Stop ohne SL");
           }
         return;
        }
      double ntp = tp;
      if(ntp <= 0.0 && arm >= 0 && g_def[arm].tpK > 0.0)
         ntp = RoundPrice(open + dir * g_def[arm].tpK * unit);
      if(ntp > 0.0 && dir * (ntp - px) <= minD)
         ntp = 0.0;
      if(SecondsBetween(t.time, g_track[j].lastModify) >= 2)
        {
         g_track[j].lastModify = t.time;
         if(!ModifySLTP(ticket, RoundPrice(nsl), ntp))
            g_track[j].slFail++;
        }
      return;
     }
   if(arm < 0)
      return;
   // 4) break-even and trailing stop (no request if the daily request budget is used up)
   if(!ReqBudgetOK(t.time))
      return;
   double move = dir * (px - open);
   double newSL = sl;
   if(g_def[arm].beR > 0.0 && move >= g_def[arm].beR * g_track[j].risk)
     {
      double be = open + dir * (CommissionPrice() + TickSize());
      if(dir * (be - newSL) > 0.0)
         newSL = be;
     }
   if(g_def[arm].trailStartK > 0.0 && move >= g_def[arm].trailStartK * unit)
     {
      double tr = px - dir * g_def[arm].trailDistK * unit;
      if(dir * (tr - newSL) > 0.0)
         newSL = tr;
     }
   newSL = RoundPrice(newSL);
   double step = MathMax(0.1 * unit, 2.0 * TickSize());
   if(dir * (newSL - sl) >= step && dir * (px - newSL) >= minD && SecondsBetween(t.time, g_track[j].lastModify) >= 1)
     {
      double fz = FreezeLevelDist();
      bool frozen = (fz > 0.0) && (MathAbs(px - sl) <= fz || (tp > 0.0 && MathAbs(tp - px) <= fz));
      if(!frozen)
        {
         g_track[j].lastModify = t.time;
         if(!ModifySLTP(ticket, newSL, tp))
            g_track[j].lastModify = t.time + 10;   // rejected: wait about 10 s before the next try
        }
     }
  }

void LiveManage(const MqlTick &t)
  {
   int cnt = 0;
   for(int i = PositionsTotal() - 1; i >= 0; i--)
     {
      ulong tk = PositionGetTicket(i);
      if(tk == 0)
         continue;
      if(PositionGetString(POSITION_SYMBOL) != _Symbol)
         continue;
      if(PositionGetInteger(POSITION_MAGIC) != InpMagic)
         continue;
      cnt++;
      long posId = PositionGetInteger(POSITION_IDENTIFIER);
      int j = TrackGet(posId, true);
      if(!g_track[j].adopted)
         AdoptPosition(j, tk, t);
      ManagePosition(j, tk, t);
     }
   g_posCount = cnt;

   // both legs of a straddle filled in a whipsaw (hedging account): close the losing leg at once
   if(cnt >= 2 && g_hedging && SecondsBetween(t.time, g_lastDupClose) >= 2)
     {
      ulong worst = 0;
      double worstP = DBL_MAX;
      for(int i = PositionsTotal() - 1; i >= 0; i--)
        {
         ulong tk = PositionGetTicket(i);
         if(tk == 0)
            continue;
         if(PositionGetString(POSITION_SYMBOL) != _Symbol || PositionGetInteger(POSITION_MAGIC) != InpMagic)
            continue;
         double p = PositionGetDouble(POSITION_PROFIT);
         if(p < worstP)
           {
            worstP = p;
            worst = tk;
           }
        }
      if(worst != 0 && (g_isTester || AlgoOn()))
        {
         g_lastDupClose = t.time;
         if(PositionSelectByTicket(worst))
           {
            int jw = TrackGet(PositionGetInteger(POSITION_IDENTIFIER), false);
            if(jw >= 0)
               g_track[jw].forced = true;
           }
         ClosePosition(worst, "Doppel-Ausloesung");
        }
     }
  }

void LiveMarketEntry(const int k, const int dir, const double slDist, const double tpDist, const double unit)
  {
   if(!g_liveOK || !ArmTradeOK(k) || g_posCount > 0)
      return;
   if(!ReqBudgetOK(TimeCurrent()))
      return;   // backoff after "too many requests" or the daily request budget is used up
   if(g_lpBuy != 0 || g_lpSell != 0 || g_stBuy != 0 || g_stSell != 0)
      return;
   double lots = LotsFor(k, slDist);
   if(lots <= 0.0)
     {
      if(InpVerbose)
         PrintFormat("%s: Lotgroesse 0 (Risiko-Budget zu klein fuer Mindest-Lot) - kein Trade", EA_NAME);
      return;
     }
   g_lastSentArm  = k;
   g_lastSentUnit = unit;
   g_lastSentRisk = slDist;
   if(SendMarket(dir, lots, slDist, tpDist, "XAS|" + IntegerToString(k)))
      g_posCount++;
  }

// desired trailing stop-order prices for the impulse family in pending mode
void ImpulseDesired(const int k, const MqlTick &t, double &buy, double &sell, double &slDist, double &tpDist, double &unit)
  {
   buy = 0.0;
   sell = 0.0;
   slDist = 0.0;
   tpDist = 0.0;
   unit = 0.0;
   if(g_st[k].vActive || t.time < g_st[k].cooldownUntil || g_V <= 0.0)
      return;
   long from = t.time_msc - (long)g_def[k].lookback * 1000;
   if(g_st[k].anchorMsc > from)
      from = g_st[k].anchorMsc;
   double minAsk, maxBid;
   if(!WindowExtremes(from, minAsk, maxBid))
      return;
   double D = g_def[k].entryK * g_V;
   unit = ArmUnit(k);
   slDist = g_def[k].slK * unit;
   tpDist = g_def[k].tpK * unit;
   if(t.ask - t.bid > InpMaxSpreadToStop * slDist)
      return;
   double minD = MinStopDist();
   // the order sits at the trigger level. Closer than the broker minimum, a NEW order is not
   // possible (wait, do not chase with a worse price); an order already waiting there stays
   // until the market crosses it (the stops level only limits placing/moving, not keeping)
   buy  = minAsk + D;
   sell = maxBid - D;
   if(buy < t.ask + minD)
      buy = (g_st[k].pActive && g_st[k].pBuy > t.ask) ? g_st[k].pBuy : 0.0;
   if(sell > t.bid - minD)
      sell = (g_st[k].pActive && g_st[k].pSell > 0.0 && g_st[k].pSell < t.bid) ? g_st[k].pSell : 0.0;
   if(g_def[k].trend)
     {
      if(g_trend > 0)
         sell = 0.0;
      else
         if(g_trend < 0)
            buy = 0.0;
         else
           {
            buy = 0.0;
            sell = 0.0;
           }
     }
  }

void ClearPendingTicket(const int dir)
  {
   if(dir > 0)
      g_lpBuy = 0;
   else
      g_lpSell = 0;
  }

void SyncSide(const int dir, const double want, const double slDist, const double tpDist,
              const double unit, const double step, const int arm, const MqlTick &t)
  {
   ulong ticket = (dir > 0) ? g_lpBuy : g_lpSell;
   double fz = FreezeLevelDist();
   // nothing can be sent while Algo Trading is off: do not burn requests
   if(!g_isTester && !AlgoOn())
      return;
   // daily request budget used up: an order that can no longer follow the shadow is removed
   bool budgetGone = (g_reqToday >= InpMaxRequestsPerDay);
   datetime lastTouch = (dir > 0) ? g_lpBuyMod : g_lpSellMod;
   // an order placed for another arm is removed, never modified for the new arm
   // (its comment, stop rules and the live/shadow pairing belong to the old arm)
   bool wrongArm = (ticket != 0 && ((dir > 0) ? g_lpBuyArm : g_lpSellArm) != arm);

   if(want <= 0.0 || budgetGone || wrongArm)
     {
      if(ticket == 0)
         return;
      if(!OrderSelect(ticket))
        {
         ClearPendingTicket(dir);
         return;
        }
      if(SecondsBetween(t.time, lastTouch) < 2 || t.time < g_backoffUntil)
         return;   // at most one delete attempt every 2 seconds
      double cur = OrderGetDouble(ORDER_PRICE_OPEN);
      double distToMarket = (dir > 0) ? cur - t.ask : t.bid - cur;
      if(fz > 0.0 && distToMarket <= fz)
         return;   // frozen, cannot be deleted right now
      if(dir > 0)
         g_lpBuyMod = t.time;
      else
         g_lpSellMod = t.time;
      if(DeletePending(ticket))
         ClearPendingTicket(dir);
      return;
     }

   if(!ReqBudgetOK(t.time))
      return;
   double minD = MinStopDist();
   if(dir > 0 && want < t.ask + minD)
      return;
   if(dir < 0 && want > t.bid - minD)
      return;

   double lots = LotsFor(arm, slDist);
   if(lots <= 0.0)
      return;

   if(ticket == 0)
     {
      if(t.time < g_pendFailUntil || !PendingRateOK(t.time))
         return;
      PendingRateMark(t.time);
      g_lastSentArm  = arm;
      g_lastSentRisk = slDist;
      g_lastSentUnit = unit;
      ulong tk = PlacePending(dir, want, lots, slDist, tpDist, arm);
      if(tk == 0)
         g_pendFailUntil = t.time + 30;   // do not hammer the server after a rejection
      if(dir > 0)
        {
         g_lpBuy = tk;
         g_lpBuyArm = arm;
         g_lpBuyMod = t.time;
        }
      else
        {
         g_lpSell = tk;
         g_lpSellArm = arm;
         g_lpSellMod = t.time;
        }
      return;
     }

   if(!OrderSelect(ticket))
     {
      ClearPendingTicket(dir);
      return;
     }
   double cur = OrderGetDouble(ORDER_PRICE_OPEN);
   double vol = OrderGetDouble(ORDER_VOLUME_CURRENT);
   double curSL = OrderGetDouble(ORDER_SL);
   bool priceChanged = MathAbs(cur - want) >= step;
   bool slChanged = MathAbs(MathAbs(cur - curSL) - slDist) >= step;
   if(!priceChanged && !slChanged)
      return;
   datetime lastMod = (dir > 0) ? g_lpBuyMod : g_lpSellMod;
   if(SecondsBetween(t.time, lastMod) < 1 || t.time < g_pendFailUntil)
      return;
   double distToMarket = (dir > 0) ? cur - t.ask : t.bid - cur;
   if(fz > 0.0 && distToMarket <= fz)
      return;
   if(!PendingRateOK(t.time))
      return;
   PendingRateMark(t.time);
   if(dir > 0)
      g_lpBuyMod = t.time;
   else
      g_lpSellMod = t.time;

   g_lastSentArm  = arm;
   g_lastSentRisk = slDist;
   g_lastSentUnit = unit;
   double vstep = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_STEP);
   if(MathAbs(vol - lots) > MathMax(vstep, 0.25 * vol))
     {
      // the risk changed a lot -> replace the order with the correct volume
      if(DeletePending(ticket))
         ClearPendingTicket(dir);
      return;
     }
   if(!ModifyPending(ticket, dir, want, slDist, tpDist))
      g_pendFailUntil = t.time + 30;   // back off after a rejected change
  }

void LivePendingSync(const MqlTick &t)
  {
   if(g_lpBuy != 0 && !OrderSelect(g_lpBuy))
      g_lpBuy = 0;
   if(g_lpSell != 0 && !OrderSelect(g_lpSell))
      g_lpSell = 0;

   int k = g_liveArm;
   double wantBuy = 0.0, wantSell = 0.0, slDist = 0.0, tpDist = 0.0, unit = 0.0;
   double step = 2.0 * TickSize();
   bool armActive = (g_posCount == 0 && k >= 0 && g_liveOK && IsPendingArm(k) && ArmTradeOK(k));
   // the shadow trade of this arm was just triggered: the broker-side order at the same price is
   // being filled right now - leave the live orders untouched for a moment
   if(armActive && g_st[k].vActive && (g_lpBuy != 0 || g_lpSell != 0) &&
      SecondsBetween(t.time, g_st[k].vOpen) < 30)
      return;
   // live orders copy the virtual (shadow) orders exactly, for both families
   if(armActive && g_st[k].pActive && !g_st[k].vActive)
     {
      wantBuy  = g_st[k].pBuy;
      wantSell = g_st[k].pSell;
      slDist   = g_st[k].pSlDist;
      tpDist   = g_st[k].pTpDist;
      unit     = g_st[k].pUnit;
     }
   int armForOrders = (k >= 0) ? k : 0;
   SyncSide(1, wantBuy, slDist, tpDist, unit, step, armForOrders, t);
   SyncSide(-1, wantSell, slDist, tpDist, unit, step, armForOrders, t);
  }

//+------------------------------------------------------------------+
//| News straddle (video style)                                      |
//+------------------------------------------------------------------+
void StraddleDeleteOrders(const MqlTick &t)
  {
   if(SecondsBetween(t.time, g_stLastDel) < 2)
      return;
   if(!g_isTester && !AlgoOn())
      return;
   g_stLastDel = t.time;
   if(g_stBuy != 0 && DeletePending(g_stBuy))
      g_stBuy = 0;
   if(g_stSell != 0 && DeletePending(g_stSell))
      g_stSell = 0;
  }

void NewsStraddleTick(const MqlTick &t)
  {
   if(!InpNewsStraddle)
      return;
   if(g_stBuy != 0 && !OrderSelect(g_stBuy))
      g_stBuy = 0;
   if(g_stSell != 0 && !OrderSelect(g_stSell))
      g_stSell = 0;
   // the orders vanished without a fill (deleted by hand, EA re-initialised): this release is over
   if(g_stPlaced && !g_stDone && g_stBuy == 0 && g_stSell == 0 &&
      SecondsBetween(t.time, g_stEvent) >= InpStraddleExpireSec)
      g_stDone = true;

   // limits / weekend: remove straddle orders that are still waiting
   if((g_forceFlat || g_ddLocked || g_dayLocked) && (g_stBuy != 0 || g_stSell != 0))
     {
      StraddleDeleteOrders(t);
      if(g_stBuy == 0 && g_stSell == 0)
        {
         g_stDone  = true;
         g_stRetry = false;
        }
      return;
     }

   // remove orders that were not triggered shortly after the release
   // (checked before looking at the next event, which may not be in the list yet)
   if(g_stPlaced && (g_stBuy != 0 || g_stSell != 0) &&
      (g_stDone || SecondsBetween(t.time, g_stEvent) >= InpStraddleExpireSec))
     {
      StraddleDeleteOrders(t);
      if(g_stBuy == 0 && g_stSell == 0)
        {
         g_stDone = true;
         if(g_stRetry && SecondsBetween(t.time, g_stEvent) < InpStraddleExpireSec)
           {
            g_stPlaced = false;   // lone leg gone: both sides again after the backoff
            g_stDone   = false;   // (the backoff check waits; toEvent < 5 still ends it)
           }
         g_stRetry = false;
        }
      return;
     }

   int ni = NextNewsIndex(t.time, InpStraddleExpireSec);
   if(ni < 0)
      return;
   datetime ev = g_newsTime[ni];
   if(ev != g_stEvent && (g_stBuy == 0 && g_stSell == 0))
     {
      g_stEvent  = ev;
      g_stName   = g_newsName[ni];
      g_stPlaced = false;
      g_stDone   = false;
      g_stRetry  = false;
     }
   ev = g_stEvent;
   if(g_stPlaced || g_stDone)
      return;
   long toEvent = SecondsBetween(ev, t.time);
   if(toEvent > InpStraddleLeadSec)
      return;
   if(toEvent < 5)
     {
      g_stDone = true;   // too late for this release
      return;
     }
   if(t.time < g_backoffUntil)
      return;   // short backoff after "too many requests": try again (toEvent < 5 still ends it)
   if(!TerminalTradingAllowed() || !(g_isDemo || g_isTester || InpAllowRealAccount) || !g_stopOrdersAllowed ||
      g_reqToday >= InpMaxRequestsPerDay || t.time < g_lossPauseUntil ||
      g_dayLocked || g_ddLocked || g_forceFlat || g_posCount > 0 || g_tradesToday >= InpMaxTradesPerDay)
     {
      g_stDone = true;
      return;
     }
   double spread = t.ask - t.bid;
   if(spread > InpMaxSpreadUSD)
      return;   // wait, the spread may normalise before the release
   double minD = MinStopDist();
   double dist = MathMax(MathMax(InpStraddleDistUSD, 3.0 * spread), minD);
   double sl = MathMax(InpStraddleSLUSD, minD + spread);
   double tp = InpStraddleTPUSD;
   double lots = CalcLots(sl, RiskMoneyBase(InpStraddleRiskPct));
   if(lots <= 0.0)
     {
      PrintFormat("%s: News-Straddle uebersprungen - Risiko-Budget zu klein fuer Mindest-Lot.", EA_NAME);
      g_stDone = true;
      return;
     }
   if(g_lpBuy != 0 || g_lpSell != 0)
      DeleteAllOurPendings();
   if(TimeCurrent() < g_backoffUntil)
      return;   // throttled while clearing: nothing placed yet -> try again after the backoff
   g_lastSentArm  = NEWS_ARM;
   g_lastSentUnit = 1.0;
   g_lastSentRisk = sl;
   g_stBuy = PlacePending(1, t.ask + dist, lots, sl, tp, NEWS_ARM);
   if(g_stBuy == 0 && TimeCurrent() < g_backoffUntil)
      return;   // Buy-Stop throttled, nothing placed -> try both sides again after the backoff
   g_stSell = PlacePending(-1, t.bid - dist, lots, sl, tp, NEWS_ARM);
   g_stPlaced = true;
   if((g_stBuy == 0) != (g_stSell == 0))
     {
      // only one side was accepted: that is a one-way bet, not a straddle -> remove it.
      // Throttled or not is read BEFORE the delete (a throttled delete also moves the backoff);
      // the clearing and the Buy-Stop were checked above, so a backoff here comes from the missing leg
      bool thr = (TimeCurrent() < g_backoffUntil);
      PrintFormat("%s: News-Straddle: nur eine Seite angenommen - Order wird geloescht.", EA_NAME);
      if(g_stBuy != 0 && DeletePending(g_stBuy))
         g_stBuy = 0;
      if(g_stSell != 0 && DeletePending(g_stSell))
         g_stSell = 0;
      if(g_stBuy == 0 && g_stSell == 0 && thr)
        {
         g_stPlaced = false;   // removed, only throttled: try both again (toEvent < 5 still ends it)
         return;
        }
      g_stRetry = thr;         // lone leg still at the broker: the done path removes it, then retry
      g_stDone  = true;
      return;
     }
   if(g_stBuy == 0 && g_stSell == 0)
     {
      if(TimeCurrent() < g_backoffUntil)
         g_stPlaced = false;   // throttled: try again after the backoff
      else
         g_stDone = true;
      return;
     }
   PrintFormat("%s: News-Straddle fuer '%s' um %s: Buy-Stop %.2f / Sell-Stop %.2f, %.2f Lot, SL %.2f USD",
               EA_NAME, g_stName, TimeToString(ev, TIME_MINUTES), t.ask + dist, t.bid - dist, lots, sl);
  }

//+------------------------------------------------------------------+
//| Arm selection                                                    |
//+------------------------------------------------------------------+
void SelectLiveArm()
  {
   int best = -1;
   double bestScore = -1e9;
   for(int k = 0; k < NUM_ARMS; k++)
     {
      if(!ArmLiveOK(k))
         continue;
      double sc = ArmScore(k);
      if(sc > bestScore)
        {
         bestScore = sc;
         best = k;
        }
     }
   // hysteresis: keep the current proven arm unless the new one is clearly better
   if(best >= 0 && !g_warmup && g_liveArm >= 0 && best != g_liveArm && ArmLiveOK(g_liveArm) &&
      ArmScore(g_liveArm) + 0.03 >= bestScore)
      best = g_liveArm;

   // warm-up: no arm is proven yet -> trade the most promising one with the minimum lot,
   // so the account sees activity and the live/shadow execution comparison starts early
   // arms whose statistics already say "losing" are never used for the warm-up
   bool warm = false;
   if(best < 0 && InpLearningGate && InpWarmupMinLot)
     {
      for(int k = 0; k < NUM_ARMS; k++)
        {
         if(!WarmupCandidate(k) || SessionBlocked(g_def[k].family, g_sess))
            continue;
         double sc = ArmScore(k);
         if(sc > bestScore)
           {
            bestScore = sc;
            best = k;
           }
        }
      // hysteresis for the warm-up arm as well
      if(best >= 0 && g_warmup && g_liveArm >= 0 && best != g_liveArm && WarmupCandidate(g_liveArm) &&
         !SessionBlocked(g_def[g_liveArm].family, g_sess) && ArmScore(g_liveArm) + 0.03 >= bestScore)
         best = g_liveArm;
      warm = (best >= 0);
     }

   if(best != g_liveArm || warm != g_warmup)
     {
      if(g_isTester || AlgoOn())
        {
         if(g_lpBuy != 0 && DeletePending(g_lpBuy))
            g_lpBuy = 0;
         if(g_lpSell != 0 && DeletePending(g_lpSell))
            g_lpSell = 0;
        }
      PrintFormat("%s: Live-Strategie: %s -> %s%s", EA_NAME,
                  (g_liveArm >= 0 ? g_def[g_liveArm].name : "keine"),
                  (best >= 0 ? g_def[best].name : "keine (lernt)"),
                  (warm ? " (Lernphase, Mindest-Lot)" : ""));
      g_liveArm = best;
      g_warmup = warm;
     }
  }

//+------------------------------------------------------------------+
//| Trade log (CSV in Terminal\Common\Files)                         |
//+------------------------------------------------------------------+
void LogTradeCSV(const int arm, const int dir, const double vol, const double net, const double r,
                 const double cost, const double slip, const double spread)
  {
   if(!InpTradeLog || g_isTester)
      return;
   string fn = "XAS_trades_" + _Symbol + "_" + IntegerToString(InpMagic) + ".csv";
   int h = FileOpen(fn, FILE_READ | FILE_WRITE | FILE_CSV | FILE_ANSI | FILE_COMMON, ';');
   if(h == INVALID_HANDLE)
      return;
   if(FileSize(h) == 0)
      FileWrite(h, "Zeit", "Strategie", "Richtung", "Lot", "Netto", "R", "Kosten", "Einstiegs-Slippage", "Spread");
   FileSeek(h, 0, SEEK_END);
   string nm = (arm >= 0 && arm < NUM_DEFS) ? g_def[arm].name : "?";
   FileWrite(h, TimeToString(TimeCurrent(), TIME_DATE | TIME_SECONDS), nm, (dir > 0 ? "BUY" : "SELL"),
             DoubleToString(vol, 2), DoubleToString(net, 2), DoubleToString(r, 3),
             DoubleToString(cost, 2), DoubleToString(slip, 2), DoubleToString(spread, 2));
   FileClose(h);
  }

//+------------------------------------------------------------------+
//| Info panel                                                       |
//+------------------------------------------------------------------+
void PanelLine(const int i, const string text, const color c)
  {
   string name = PANEL_PREFIX + IntegerToString(i);
   if(ObjectFind(0, name) < 0)
     {
      ObjectCreate(0, name, OBJ_LABEL, 0, 0, 0);
      ObjectSetInteger(0, name, OBJPROP_CORNER, CORNER_LEFT_UPPER);
      ObjectSetInteger(0, name, OBJPROP_XDISTANCE, 14);
      ObjectSetInteger(0, name, OBJPROP_YDISTANCE, 22 + i * 15);
      ObjectSetString(0, name, OBJPROP_FONT, "Consolas");
      ObjectSetInteger(0, name, OBJPROP_FONTSIZE, 9);
      ObjectSetInteger(0, name, OBJPROP_SELECTABLE, false);
      ObjectSetInteger(0, name, OBJPROP_HIDDEN, true);
      ObjectSetInteger(0, name, OBJPROP_BACK, false);
     }
   ObjectSetString(0, name, OBJPROP_TEXT, text);
   ObjectSetInteger(0, name, OBJPROP_COLOR, c);
  }

void PanelBackground(const int lines)
  {
   string name = PANEL_PREFIX + "BG";
   if(ObjectFind(0, name) < 0)
     {
      ObjectCreate(0, name, OBJ_RECTANGLE_LABEL, 0, 0, 0);
      ObjectSetInteger(0, name, OBJPROP_CORNER, CORNER_LEFT_UPPER);
      ObjectSetInteger(0, name, OBJPROP_XDISTANCE, 6);
      ObjectSetInteger(0, name, OBJPROP_YDISTANCE, 16);
      ObjectSetInteger(0, name, OBJPROP_BGCOLOR, C'16,20,28');
      ObjectSetInteger(0, name, OBJPROP_BORDER_TYPE, BORDER_FLAT);
      ObjectSetInteger(0, name, OBJPROP_COLOR, C'60,70,90');
      ObjectSetInteger(0, name, OBJPROP_SELECTABLE, false);
      ObjectSetInteger(0, name, OBJPROP_HIDDEN, true);
      ObjectSetInteger(0, name, OBJPROP_BACK, false);
     }
   ObjectSetInteger(0, name, OBJPROP_XSIZE, 440);
   ObjectSetInteger(0, name, OBJPROP_YSIZE, 12 + lines * 15);
  }

string ArmStatusText(const int k)
  {
   if(!ArmEnabled(k))
      return("aus");
   if(k == g_liveArm)
      return(g_warmup ? "LIVE (Mindest-Lot)" : "LIVE");
   if(InpLearningGate && (g_st[k].nTotal < InpMinShadowTrades || g_st[k].sW < RecentNeeded()))
      return("lernt");
   if(ArmGated(k))
     {
      if(SessionBlocked(g_def[k].family, g_sess))
         return("bereit (Sitzung gesperrt)");
      return("bereit");
     }
   return("kein Vorteil");
  }

void UpdatePanel(const MqlTick &t)
  {
   if(!InpShowPanel || g_isOptim || (g_isTester && !g_isVisual))
      return;
   uint nowMs = GetTickCount();
   if(nowMs - g_lastPanel < 500)
      return;
   g_lastPanel = nowMs;

   double eq = AccountInfoDouble(ACCOUNT_EQUITY);
   double dayPL = eq - g_dayStartEq;
   double dayPct = (g_dayStartEq > 0.0) ? dayPL / g_dayStartEq * 100.0 : 0.0;
   double dd = (g_peak > 0.0) ? (g_peak - eq) / g_peak * 100.0 : 0.0;
   bool demo = (AccountInfoInteger(ACCOUNT_TRADE_MODE) == ACCOUNT_TRADE_MODE_DEMO);

   string status;
   color sc = clrGold;
   if(g_ddLocked)
     {
      status = "NOT-STOPP: max. Drawdown erreicht";
      sc = clrRed;
     }
   else
      if(!g_liveOK)
        {
         status = "Wartet: " + g_reason;
         sc = clrOrange;
        }
      else
         if(g_liveArm < 0)
           {
            // decided per arm; the counts shown come from the one arm closest to release
            int most = 0;
            double mostW = 0.0, bestProg = -1.0;
            bool enough = false, blocked = false, choosing = false;
            double need = RecentNeeded();
            for(int k = 0; k < NUM_ARMS; k++)
              {
               if(!ArmEnabled(k))
                  continue;
               double fn = MathMin(1.0, g_st[k].nTotal / MathMax(1.0, (double)InpMinShadowTrades));
               double fw = MathMin(1.0, g_st[k].sW / MathMax(1.0, need));
               double prog = MathMin(fn, fw) + 0.001 * (fn + fw);   // weakest condition first
               if(prog > bestProg)
                 {
                  bestProg = prog;
                  most     = g_st[k].nTotal;
                  mostW    = g_st[k].sW;
                 }
               if(g_st[k].nTotal >= InpMinShadowTrades && g_st[k].sW >= need)
                  enough = true;
               if(ArmGated(k))
                 {
                  if(SessionBlocked(g_def[k].family, g_sess))
                     blocked = true;
                  else
                     choosing = true;   // statistics changed after this tick's arm selection
                 }
              }
            if(choosing)
               status = "BEREIT - Strategie wird gewaehlt";
            else
               if(blocked)
                  status = "BEREIT - aber Sitzung gesperrt, kein Live-Handel";
               else
                  if(InpLearningGate && enough)
                     status = "KEIN VORTEIL nach Kosten - beobachtet nur";
                  else
                     status = StringFormat("LERNT (%d/%d, aktuell %.0f/%.0f) - kein Live-Handel",
                                           (most < InpMinShadowTrades ? most : InpMinShadowTrades), InpMinShadowTrades,
                                           MathMin(MathFloor(mostW), need), need);
            sc = clrDeepSkyBlue;
           }
         else
            if(g_warmup)
              {
               status = "LERNPHASE: " + g_def[g_liveArm].name + " mit Mindest-Lot";
               sc = clrDeepSkyBlue;
              }
            else
              {
               status = "LIVE mit " + g_def[g_liveArm].name;
               sc = clrLime;
              }

   // the background must exist before the labels, otherwise it is drawn on top of them
   if(ObjectFind(0, PANEL_PREFIX + "BG") < 0)
     {
      ObjectsDeleteAll(0, PANEL_PREFIX);
      PanelBackground(NUM_ARMS + 14);
     }
   int li = 0;
   PanelLine(li++, EA_NAME + " v" + EA_VERSION + (demo ? "   [DEMO]" : "   [ECHTGELD!]") +
             (g_hedging ? "  Hedging" : "  Netting"), clrWhite);
   PanelLine(li++, "Status : " + status, sc);
   PanelLine(li++, StringFormat("Konto  : Equity %.2f   Heute %+.2f (%+.2f%%)", eq, dayPL, dayPct),
             (dayPL >= 0.0 ? clrLime : clrTomato));
   if(g_warmup)
      PanelLine(li++, StringFormat("Risiko : Mindest-Lot (Lernphase)   DD %.1f%% (Stopp %.1f%%)",
                                   dd, InpMaxDrawdownPercent), clrSilver);
   else
      PanelLine(li++, StringFormat("Risiko : %.2f%%/Trade x%.2f   DD %.1f%% (Stopp %.1f%%)",
                                   InpRiskPercent, (g_liveArm >= 0 ? ConfidenceFactor(g_liveArm) : 1.0),
                                   dd, InpMaxDrawdownPercent), clrSilver);
   string tr = (g_trend > 0) ? "AUF" : ((g_trend < 0) ? "AB" : "seitw.");
   PanelLine(li++, StringFormat("Markt  : Spread %.2f (Schnitt %.2f)  ATR(M1) %.2f  Trend %s",
                                t.ask - t.bid, g_spreadAvg, g_V, tr), clrSilver);
   PanelLine(li++, StringFormat("Zeit   : GMT %02d:%02d (Server GMT%+d)  %s", g_hourGMT, g_minGMT, g_gmtOffset,
                                SessionName(g_sess)), clrSilver);
   PanelLine(li++, StringFormat("Heute  : %d/%d Trades  %d/%d Anfragen", g_tradesToday, InpMaxTradesPerDay,
                                g_reqToday, InpMaxRequestsPerDay), clrSilver);
   string ns;
   if(!NewsNeeded())
      ns = "aus";
   else
     {
      int ni = NextNewsIndex(t.time, InpNewsMinAfter * 60);
      if(ni < 0)
         ns = g_newsLoaded ? "keine wichtigen USD-News" : "Kalender laedt...";
      else
        {
         long mins = SecondsBetween(g_newsTime[ni], t.time) / 60;
         string nm = g_newsName[ni];
         if(StringLen(nm) > 20)
            nm = StringSubstr(nm, 0, 20);
         ns = TimeToString(g_newsTime[ni], TIME_MINUTES) + " " + nm + " (" + IntegerToString(mins) + "m)";
        }
     }
   PanelLine(li++, "News   : " + ns, g_inNews ? clrOrange : clrSilver);
   PanelLine(li++, StringFormat("Straddle: %s  %d Trades  Netto %+.2f",
                                (InpNewsStraddle ? (g_stPlaced && !g_stDone ? "ORDERS AKTIV" : "an") : "aus"),
                                g_newsN, g_newsNet), InpNewsStraddle ? clrGold : clrDimGray);
   double avgR = (g_liveN > 0) ? g_liveSumR / g_liveN : 0.0;
   PanelLine(li++, StringFormat("Live   : %d Trades  %d Gew.  Netto %+.2f  avg %+.2fR",
                                g_liveN, g_liveWins, g_liveNet, avgR), clrSilver);
   PanelLine(li++, StringFormat("Kosten : Komm. %.2f/Lot%s  Ausfuehrung -%.2fR",
                                g_commissionPerLot, (g_commMeasured ? " (gemessen)" : " (Annahme)"), ExecPenalty()), clrSilver);
   PanelLine(li++, "Strategie     n    E[R]   Score  Status", clrWhite);
   for(int k = 0; k < NUM_ARMS; k++)
     {
      color c = clrSilver;
      string st = ArmStatusText(k);
      if(StringFind(st, "LIVE") == 0)
         c = clrLime;
      else
         if(StringFind(st, "bereit") == 0)
            c = clrPaleGreen;
         else
            if(st == "aus")
               c = clrDimGray;
      PanelLine(li++, StringFormat("%-8s %7d  %+.2f  %+.2f  %s", g_def[k].name, g_st[k].nTotal,
                                   ArmMean(k), ArmScore(k), st), c);
     }
   PanelLine(li++, StringFormat("Freigabe: >= %d Trades (aktuell >= %.0f) und Score >= %+.2fR",
                                InpMinShadowTrades, RecentNeeded(), InpMinEdgeR), clrDimGray);
   PanelBackground(li);
   ChartRedraw(0);
  }

//+------------------------------------------------------------------+
//| Closed live position -> statistics                               |
//+------------------------------------------------------------------+
// sums all deals of a position (entry commission included)
bool PositionStats(const long posId, double &net, double &cost, double &volIn)
  {
   net = 0.0;
   cost = 0.0;
   volIn = 0.0;
   if(!HistorySelectByPosition((ulong)posId))
      return(false);
   int n = HistoryDealsTotal();
   for(int i = 0; i < n; i++)
     {
      ulong d = HistoryDealGetTicket(i);
      if(d == 0)
         continue;
      double c = HistoryDealGetDouble(d, DEAL_COMMISSION) + HistoryDealGetDouble(d, DEAL_FEE);
      net  += HistoryDealGetDouble(d, DEAL_PROFIT) + HistoryDealGetDouble(d, DEAL_SWAP) + c;
      cost += c;
      if((ENUM_DEAL_ENTRY)HistoryDealGetInteger(d, DEAL_ENTRY) == DEAL_ENTRY_IN)
         volIn += HistoryDealGetDouble(d, DEAL_VOLUME);
     }
   return(n > 0);
  }

bool PositionStillOpen(const long posId)
  {
   for(int i = PositionsTotal() - 1; i >= 0; i--)
     {
      ulong tk = PositionGetTicket(i);
      if(tk == 0)
         continue;
      if(PositionGetInteger(POSITION_IDENTIFIER) == posId)
         return(true);
     }
   return(false);
  }

void OnLiveClosed(const int i, const double net, const double totalCost, const double vol)
  {
   double riskMoney = g_track[i].riskMoney;
   if(riskMoney <= 0.0)
      riskMoney = AccountInfoDouble(ACCOUNT_EQUITY) * InpRiskPercent / 100.0;
   double r = (riskMoney > 0.0) ? net / riskMoney : 0.0;
   r = MathMax(R_MIN, MathMin(R_MAX, r));
   int arm = g_track[i].arm;

   if(arm == NEWS_ARM)
     {
      g_newsN++;
      g_newsNet += net;
     }
   else
     {
      g_liveN++;
      g_liveNet += net;
      g_liveSumR += r;
      if(net > 0.0)
         g_liveWins++;
      // exits forced by a risk rule measure the rule, not the execution: no live/shadow pair
      if(!g_track[i].forced)
         RecordLiveResult(g_track[i].signal, r);
     }

   if(net > 0.0)
      g_consecLoss = 0;
   else
     {
      g_consecLoss++;
      if(InpMaxConsecLosses > 0 && g_consecLoss >= InpMaxConsecLosses)
        {
         g_lossPauseUntil = TimeCurrent() + InpLossPauseMinutes * 60;
         g_consecLoss = 0;
         GlobalVariableSet(GV("lpause"), (double)g_lossPauseUntil);
         PrintFormat("%s: %d Verluste in Folge - Pause fuer %d Minuten.", EA_NAME, InpMaxConsecLosses, InpLossPauseMinutes);
        }
     }
   // the losing streak and the pause survive a restart of the EA
   GlobalVariableSet(GV("closs"), (double)g_consecLoss);

   // measure the real commission of this account
   if(InpCommissionPerLot < 0.0 && vol > 0.0)
     {
      double perLot = MathMax(0.0, -totalCost / vol);
      g_commissionPerLot = g_commMeasured ? 0.7 * g_commissionPerLot + 0.3 * perLot : perLot;
      g_commMeasured = true;
      g_dirty = true;
     }

   LogTradeCSV(arm, g_track[i].dir, vol, net, r, totalCost, g_track[i].slip, g_track[i].spread);
   PrintFormat("%s: LIVE geschlossen %s Netto %.2f %s (%+.2fR) | Session: %d Trades, Netto %.2f",
               EA_NAME, (arm >= 0 && arm < NUM_DEFS ? g_def[arm].name : "?"), net,
               AccountInfoString(ACCOUNT_CURRENCY), r, g_liveN + g_newsN, g_liveNet + g_newsNet);
   g_track[i].used = false;
  }

//+------------------------------------------------------------------+
//| Expert initialization                                            |
//+------------------------------------------------------------------+
int OnInit()
  {
   g_isTester  = (MQLInfoInteger(MQL_TESTER) != 0);
   g_isOptim   = (MQLInfoInteger(MQL_OPTIMIZATION) != 0);
   g_isVisual  = (MQLInfoInteger(MQL_VISUAL_MODE) != 0);
   g_isForward = (MQLInfoInteger(MQL_FORWARD) != 0);

   if(InpRiskPercent <= 0.0 || InpRiskPercent > 5.0 || InpStraddleRiskPct < 0.0 || InpStraddleRiskPct > 5.0)
     {
      Print(EA_NAME, ": Risiko pro Trade muss zwischen 0 und 5 % liegen.");
      return(INIT_PARAMETERS_INCORRECT);
     }
   if(InpHalfLifeDays <= 0.0)
     {
      Print(EA_NAME, ": Halbwertszeit muss groesser als 0 sein.");
      return(INIT_PARAMETERS_INCORRECT);
     }
   if(InpSessionStartGMT < 0 || InpSessionStartGMT > 23 || InpSessionEndGMT < 0 || InpSessionEndGMT > 24)
     {
      Print(EA_NAME, ": Handelszeiten muessen zwischen 0 und 24 liegen.");
      return(INIT_PARAMETERS_INCORRECT);
     }

   string sym = _Symbol;
   StringToUpper(sym);
   if(StringFind(sym, "BTC") < 0 && StringFind(sym, "XBT") < 0 && StringFind(sym, "BITCOIN") < 0)
      PrintFormat("%s: WARNUNG - dieser EA ist fuer Bitcoin (BTCUSD) eingestellt, Symbol ist %s", EA_NAME, _Symbol);

   InitArms();
   for(int k = 0; k < NUM_ARMS; k++)
      ResetArmRuntime(k);
   ResetAllLearning();
   for(int i = 0; i < MAXTRACK; i++)
      g_track[i].used = false;
   for(int i = 0; i < MATCHN; i++)
     {
      g_mvSig[i] = -1;
      g_mlSig[i] = -1;
     }
   for(int i = 0; i < REQBUF; i++)
      g_reqTimes[i] = 0;

   g_hATR = iATR(_Symbol, PERIOD_M1, InpAtrPeriod);
   g_hEMA = iMA(_Symbol, PERIOD_M15, InpTrendEmaPeriod, 0, MODE_EMA, PRICE_CLOSE);
   g_hRSI = iRSI(_Symbol, PERIOD_M1, InpRsiPeriod, PRICE_CLOSE);
   if(g_hATR == INVALID_HANDLE || g_hEMA == INVALID_HANDLE || g_hRSI == INVALID_HANDLE)
     {
      PrintFormat("%s: Indikatoren konnten nicht erstellt werden (Fehler %d)", EA_NAME, GetLastError());
      return(INIT_FAILED);
     }

   DetectFilling();
   g_isDemo = ((ENUM_ACCOUNT_TRADE_MODE)AccountInfoInteger(ACCOUNT_TRADE_MODE) != ACCOUNT_TRADE_MODE_REAL);
   if(!g_isDemo && !g_isTester && !InpAllowRealAccount)
      PrintFormat("%s: ECHTGELD-Konto erkannt - der EA lernt nur (Schatten-Trades), handelt aber nicht. "
                  "Zum Handeln 'Auf Echtgeld-Konto handeln erlauben' = true setzen.", EA_NAME);
   PrintFormat("%s: Hebel 1:%I64d, Kontowaehrung %s", EA_NAME, AccountInfoInteger(ACCOUNT_LEVERAGE),
               AccountInfoString(ACCOUNT_CURRENCY));
   g_hedging = ((ENUM_ACCOUNT_MARGIN_MODE)AccountInfoInteger(ACCOUNT_MARGIN_MODE) == ACCOUNT_MARGIN_MODE_RETAIL_HEDGING);
   if(!g_hedging)
      PrintFormat("%s: Netting-Konto erkannt - bitte keine manuellen %s-Trades parallel zum EA.", EA_NAME, _Symbol);
   if(!g_stopOrdersAllowed)
      PrintFormat("%s: Broker erlaubt keine Stop-Orders auf %s - Squeeze-Straddle deaktiviert.", EA_NAME, _Symbol);

   g_commissionPerLot = (InpCommissionPerLot >= 0.0) ? InpCommissionPerLot : 7.0;
   g_commMeasured = false;
   g_fileBlocked = false;
   g_fileExecPen = 0.0;
   g_fileExecN = 0;
   g_fileComm = 7.0;
   g_fileCommMeasured = false;
   if(InpResetLearning)
     {
      SaveLearning();
      Print(EA_NAME, ": Gelerntes wurde zurueckgesetzt.");
     }
   else
      LoadLearning();
   if(InpCommissionPerLot >= 0.0)
     {
      g_commissionPerLot = InpCommissionPerLot;
      g_commMeasured = false;
     }

   // an EA whose inputs change stays in memory and keeps its globals: start the selection fresh
   g_liveArm      = -1;
   g_warmup       = false;
   g_statsChanged = true;
   g_lpBuy = 0;
   g_lpSell = 0;
   g_stBuy = 0;
   g_stSell = 0;
   g_stPlaced = false;
   g_stDone = false;
   g_stRetry = false;
   g_stEvent = 0;
   g_dayKey = 0;

   // equity peak and drawdown lock survive restarts (terminal global variables)
   double eq = AccountInfoDouble(ACCOUNT_EQUITY);
   if(InpResetDrawdownLock)
     {
      // acts once: otherwise every restart (e.g. a terminal reboot) would silently clear a new lock
      if(!GlobalVariableCheck(GV("ddack")))
        {
         GlobalVariableDel(GV("ddlock"));
         GlobalVariableSet(GV("peak"), eq);
         GlobalVariableSet(GV("ddack"), 1.0);
         GlobalVariablesFlush();
         PrintFormat("%s: Not-Stopp zurueckgesetzt. Bitte die Einstellung wieder auf false stellen.", EA_NAME);
        }
     }
   else
      if(GlobalVariableCheck(GV("ddack")))
         GlobalVariableDel(GV("ddack"));
   g_consecLoss = GlobalVariableCheck(GV("closs")) ? (int)GlobalVariableGet(GV("closs")) : 0;
   g_lossPauseUntil = GlobalVariableCheck(GV("lpause")) ? (datetime)(long)GlobalVariableGet(GV("lpause")) : 0;
   if(g_isTester || InpMaxConsecLosses <= 0)
     {
      g_consecLoss = 0;
      g_lossPauseUntil = 0;
     }
   g_peak = GlobalVariableCheck(GV("peak")) ? GlobalVariableGet(GV("peak")) : eq;
   if(g_peak <= 0.0)
      g_peak = eq;
   g_peakWritten = g_peak;
   g_ddLocked = GlobalVariableCheck(GV("ddlock")) && GlobalVariableGet(GV("ddlock")) > 0.5;
   // a stored emergency stop only stays if the CURRENT drawdown limit is still exceeded
   if(g_ddLocked && (InpMaxDrawdownPercent <= 0.0 ||
                     AccountInfoDouble(ACCOUNT_EQUITY) > g_peak * (1.0 - InpMaxDrawdownPercent / 100.0)))
     {
      g_ddLocked = false;
      GlobalVariableDel(GV("ddlock"));
      PrintFormat("%s: Gespeicherter Not-Stopp passt nicht zu den aktuellen Einstellungen - aufgehoben.", EA_NAME);
     }
   if(g_ddLocked)
      PrintFormat("%s: NOT-STOPP ist aktiv (max. Drawdown). Zum Zuruecksetzen 'Not-Stopp beim Start zuruecksetzen' = true.", EA_NAME);

   DeleteAllOurPendings();
   g_gmtOffset = CalcGmtOffset(TimeCurrent());
   g_gmtOffsetCheck = TimeCurrent();
   LoadNews();
   EventSetTimer(30);

   if(InpNewsStraddle && !g_hedging)
      PrintFormat("%s: HINWEIS - News-Straddle auf Netting-Konto: die zweite Order wird sofort nach Ausloesung geloescht.", EA_NAME);
   if(g_isTester)
      PrintFormat("%s: Tester-Hinweis: Modell 'Jeder Tick basierend auf echten Ticks' verwenden. News im Tester nur angenaehert (Donnerstag/NFP 08:30 New York).", EA_NAME);

   PrintFormat("%s v%s gestartet auf %s | %s | Risiko %.2f%% | Fuellung %s | Lernen: %s | Straddle: %s",
               EA_NAME, EA_VERSION, _Symbol, (g_hedging ? "Hedging" : "Netting"), InpRiskPercent,
               EnumToString(g_fillMarket), (InpLearningGate ? "Freigabe nur mit Vorteil" : "aus (Demo-Modus)"),
               (InpNewsStraddle ? "an" : "aus"));
   return(INIT_SUCCEEDED);
  }

//+------------------------------------------------------------------+
//| Expert deinitialization                                          |
//+------------------------------------------------------------------+
void OnDeinit(const int reason)
  {
   EventKillTimer();
   DeleteAllOurPendings();
   SaveLearning();
   if(g_isTester && g_fileBlocked)
      PrintFormat("%s: Ergebnis dieses Tests wurde NICHT gespeichert (neuere Lerndatei vorhanden).", EA_NAME);
   if(!g_isOptim)
      PrintLearningReport();
   ObjectsDeleteAll(0, PANEL_PREFIX);
   if(g_hATR != INVALID_HANDLE)
      IndicatorRelease(g_hATR);
   if(g_hEMA != INVALID_HANDLE)
      IndicatorRelease(g_hEMA);
   if(g_hRSI != INVALID_HANDLE)
      IndicatorRelease(g_hRSI);
   ChartRedraw(0);
  }

//+------------------------------------------------------------------+
//| Timer: news refresh and periodic save                            |
//+------------------------------------------------------------------+
void OnTimer()
  {
   g_mayHaveDropped = true;   // the calendar and file calls below can take a while
   if(!g_isTester && NewsNeeded() && SecondsBetween(TimeTradeServer(), g_newsLastLoad) >= 900)
      LoadNews();
   if(g_dirty && SecondsBetween(TimeCurrent(), g_lastSave) >= 300)
      SaveLearning();
   // terminal global variables are deleted after 4 weeks without access: touch them daily
   static datetime s_lastTouch = 0;
   if(!g_isTester && SecondsBetween(TimeCurrent(), s_lastTouch) >= 86400)
     {
      s_lastTouch = TimeCurrent();
      string keys[] = {"peak", "ddlock", "ddack", "day", "dayEq", "trades", "wtrades", "req", "dlock", "closs", "lpause"};
      for(int i = 0; i < ArraySize(keys); i++)
         if(GlobalVariableCheck(GV(keys[i])))
            GlobalVariableSet(GV(keys[i]), GlobalVariableGet(GV(keys[i])));
      GlobalVariablesFlush();
     }
  }

// removes pending orders of this EA that nothing tracks any more (a failed delete, a restart)
// and - as a second OCO safety net - every pending order while a position is open
void SweepOrphans(const MqlTick &t)
  {
   if(SecondsBetween(t.time, g_lastSweep) < 10)
      return;
   g_lastSweep = t.time;
   if(!g_isTester && !AlgoOn())
      return;
   for(int i = OrdersTotal() - 1; i >= 0; i--)
     {
      ulong tk = OrderGetTicket(i);
      if(tk == 0)
         continue;
      if(OrderGetString(ORDER_SYMBOL) != _Symbol || OrderGetInteger(ORDER_MAGIC) != InpMagic)
         continue;
      ENUM_ORDER_TYPE ty = (ENUM_ORDER_TYPE)OrderGetInteger(ORDER_TYPE);
      if(ty != ORDER_TYPE_BUY_STOP && ty != ORDER_TYPE_SELL_STOP &&
         ty != ORDER_TYPE_BUY_LIMIT && ty != ORDER_TYPE_SELL_LIMIT)
         continue;
      bool tracked = (tk == g_lpBuy || tk == g_lpSell || tk == g_stBuy || tk == g_stSell);
      if(tracked && g_posCount == 0)
         continue;
      if(DeletePending(tk))
        {
         if(tk == g_lpBuy)
            g_lpBuy = 0;
         if(tk == g_lpSell)
            g_lpSell = 0;
         if(tk == g_stBuy)
            g_stBuy = 0;
         if(tk == g_stSell)
            g_stSell = 0;
        }
     }
  }

//+------------------------------------------------------------------+
//| Main tick handler                                                |
//+------------------------------------------------------------------+
void OnTick()
  {
   MqlTick t;
   if(!SymbolInfoTick(_Symbol, t))
      return;
   if(t.bid <= 0.0 || t.ask <= 0.0 || t.ask < t.bid)
      return;
   // live terminal: ticks that arrive while OnTick/OnTimer is busy (e.g. waiting for the broker)
   // are never delivered as events; replay them for the shadow engine after such a call
   static long s_lastMsc = 0;
   // only short gaps (a busy handler, not a disconnect): those come from the local tick cache
   // without a long synchronisation wait that would delay the risk management below
   if(!g_isTester && g_mayHaveDropped && s_lastMsc > 0 && t.time_msc > s_lastMsc + 1 &&
      t.time_msc - s_lastMsc <= 60000)
     {
      MqlTick mis[];
      int n = CopyTicksRange(_Symbol, mis, COPY_TICKS_INFO, (ulong)(s_lastMsc + 1), (ulong)(t.time_msc - 1));
      for(int i = 0; i < n && i < 2000; i++)
        {
         if(mis[i].bid <= 0.0 || mis[i].ask <= 0.0 || mis[i].ask < mis[i].bid)
            continue;
         PushTick(mis[i]);
         for(int k = 0; k < NUM_ARMS; k++)
           {
            if(!ArmEnabled(k))
               continue;
            if(g_st[k].vActive)
               ShadowManage(k, mis[i]);
            else
               if(g_st[k].pActive && g_virtOK)
                  ShadowPendingCheck(k, mis[i]);   // pending arms only: no live action here
           }
        }
     }
   g_mayHaveDropped = false;
   s_lastMsc = t.time_msc;
   PushTick(t);
   double sp = t.ask - t.bid;
   if(g_spreadAvg <= 0.0)
      g_spreadAvg = sp;
   else
      g_spreadAvg += 0.005 * (sp - g_spreadAvg);

   if(g_gmtOffsetCheck == 0 || SecondsBetween(t.time, g_gmtOffsetCheck) >= 600)
     {
      g_gmtOffset = CalcGmtOffset(t.time);
      g_gmtOffsetCheck = t.time;
     }
   datetime gmt = t.time - g_gmtOffset * 3600;

   CheckNewDay(t.time);

   // a new bar is "due" until its data could be read (a failed first read does not lose the bar)
   static bool s_barDue = false;
   datetime bt = iTime(_Symbol, PERIOD_M1, 0);
   if(bt != 0 && bt != g_lastBar)
     {
      g_lastBar = bt;
      g_barCount++;
      s_barDue = true;
      g_dataOK = UpdateBarData();
      DecayAll(t.time);
     }
   else
      if(!g_dataOK && bt != 0)
         g_dataOK = UpdateBarData();
   bool newBar = (s_barDue && g_dataOK);
   if(newBar)
      s_barDue = false;

   UpdateRiskState();
   EvaluateFilters(t, gmt);

   LiveManage(t);
   SweepOrphans(t);

   if(newBar || g_statsChanged)
     {
      SelectLiveArm();
      g_statsChanged = false;
     }

   if(g_dataOK)
      ShadowTick(t, newBar);

   LinkSignals(t);
   LivePendingSync(t);
   NewsStraddleTick(t);
   UpdatePanel(t);
  }

//+------------------------------------------------------------------+
//| Trade transactions: OCO and live results                         |
//+------------------------------------------------------------------+
void OnTradeTransaction(const MqlTradeTransaction &trans,
                        const MqlTradeRequest &request,
                        const MqlTradeResult &result)
  {
   if(trans.type != TRADE_TRANSACTION_DEAL_ADD)
      return;
   ulong deal = trans.deal;
   if(deal == 0 || !HistoryDealSelect(deal))
      return;
   if(HistoryDealGetString(deal, DEAL_SYMBOL) != _Symbol)
      return;
   ENUM_DEAL_TYPE dtype = (ENUM_DEAL_TYPE)HistoryDealGetInteger(deal, DEAL_TYPE);
   if(dtype != DEAL_TYPE_BUY && dtype != DEAL_TYPE_SELL)
      return;
   long posId  = HistoryDealGetInteger(deal, DEAL_POSITION_ID);
   long magic  = HistoryDealGetInteger(deal, DEAL_MAGIC);
   ENUM_DEAL_ENTRY entry = (ENUM_DEAL_ENTRY)HistoryDealGetInteger(deal, DEAL_ENTRY);
   double cost   = HistoryDealGetDouble(deal, DEAL_COMMISSION) + HistoryDealGetDouble(deal, DEAL_FEE);
   double profit = HistoryDealGetDouble(deal, DEAL_PROFIT);
   double swap   = HistoryDealGetDouble(deal, DEAL_SWAP);
   double vol    = HistoryDealGetDouble(deal, DEAL_VOLUME);

   if(entry == DEAL_ENTRY_IN)
     {
      if(magic != InpMagic)
         return;
      int i = TrackGet(posId, true);
      g_track[i].entryCost += cost;
      if(g_track[i].volume <= 0.0)
         g_track[i].volume = vol;
      if(g_track[i].arm < 0)
         g_track[i].arm = g_lastSentArm;
      g_tradesToday++;
      GlobalVariableSet(GV("trades"), (double)g_tradesToday);
      int ta = g_track[i].arm;
      if(g_warmup && ta >= 0 && ta < NUM_ARMS && !ArmLiveOK(ta))
        {
         g_warmTradesToday++;
         GlobalVariableSet(GV("wtrades"), (double)g_warmTradesToday);
        }
      // OCO: a stop order was filled -> remove every other pending order of this EA at once
      if(CountOurPendings() > 0)
         DeleteAllOurPendings();
      if(g_stPlaced)
        {
         g_stDone  = true;
         g_stRetry = false;
        }
      return;
     }

   if(entry == DEAL_ENTRY_OUT || entry == DEAL_ENTRY_OUT_BY || entry == DEAL_ENTRY_INOUT)
     {
      int i = TrackGet(posId, false);
      if(i < 0)
        {
         if(magic != InpMagic)
            return;
         i = TrackGet(posId, true);
        }
      if(PositionStillOpen(posId))
        {
         // netting account: a reversal keeps the position id but flips the direction
         if(entry == DEAL_ENTRY_INOUT)
            g_track[i].adopted = false;
         return;   // partial close - wait for the final deal
        }
      double net = 0.0, totalCost = 0.0, volIn = 0.0;
      if(!PositionStats(posId, net, totalCost, volIn))
        {
         totalCost = cost + g_track[i].entryCost;
         net = profit + swap + totalCost;
         volIn = (g_track[i].volume > 0.0) ? g_track[i].volume : vol;
        }
      if(volIn <= 0.0)
         volIn = vol;
      OnLiveClosed(i, net, totalCost, volIn);
     }
  }

//+------------------------------------------------------------------+
//| Custom optimisation criterion for the strategy tester            |
//+------------------------------------------------------------------+
double OnTester()
  {
   double trades = TesterStatistics(STAT_TRADES);
   double profit = TesterStatistics(STAT_PROFIT);
   double pf     = TesterStatistics(STAT_PROFIT_FACTOR);
   double ddPct  = TesterStatistics(STAT_EQUITY_DDREL_PERCENT);
   if(trades < 30.0 || profit <= 0.0)
      return(0.0);
   return(pf * MathSqrt(trades) * MathMax(0.0, 1.0 - ddPct / 100.0));
  }
//+------------------------------------------------------------------+
