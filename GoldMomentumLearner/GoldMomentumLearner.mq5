//+------------------------------------------------------------------+
//|                                       GoldMomentumLearner.mq5    |
//|   Lernender Ausbruchs-EA fuer Gold (XAUUSD) auf M5               |
//|   Basisstrategie: Ausbruch aus enger Spanne mit M15-Trendfilter  |
//|   Lernfilter: Ridge-Regression auf virtuellen Beobachtungstrades |
//|   Binding design: docs/DESIGN_SPEC.md (v1.0)                     |
//+------------------------------------------------------------------+
#property copyright "GoldMomentumLearner"
#property version   "1.00"
#property description "Lernender Ausbruchs-EA fuer Gold M5 (Ridge-Filter, virtuelle Beobachtungen)"

//==================================================================
// CONSTANTS
//==================================================================
#define GML_NF                   11
#define GML_STRATEGY_VERSION     "1.0"
#define GML_STRAT_TAG            "10"
#define GML_MAX_RANGE            100
#define GML_MAX_SESS             16
#define GML_FEATURE_SET          1
#define GML_FEATURE_NAMES        "range_atr,break_atr,body_atr,close_pos,ema_slope,spread_atr,stop_atr,dir,tod_sin,tod_cos,vol_regime"

#define GML_BLOB_MAGIC           0x474D4C42      // "GMLB" blob header
#define GML_STATE_MAGIC          0x474D4C53      // "GMLS" GMLState.magic
#define GML_MODEL_MAGIC          0x474D4C4D      // "GMLM" GMLModel.magic (spec 7.1)
#define GML_KIND_STATE           1
#define GML_KIND_MODEL           2
#define GML_FORMAT               1

#define GML_EXIT_REASON_SL_INITIAL    1
#define GML_EXIT_REASON_SL_BREAKEVEN  2
#define GML_EXIT_REASON_SL_LOCK1      3
#define GML_EXIT_REASON_SL_LOCK2      4
#define GML_EXIT_REASON_TRAIL         5
#define GML_EXIT_REASON_TP            6

// result codes of GML_TryEntry
#define GML_ENTRY_VALID          0
#define GML_ENTRY_WAIT           1
#define GML_ENTRY_LATE           2
#define GML_ENTRY_CHASE          3
#define GML_ENTRY_SPREAD         4
#define GML_ENTRY_STOP           5

// marker in GMLPosRec.stagePending: position closed, execution row waits for observation close
#define GML_POS_CLOSED_WAIT      (-1)

#define GML_MAX_TICKS_CHUNK      200000
#define GML_REPLAY_WINDOW_MS     86400000
#define GML_MIN_WINDOW_MS        60000
#define GML_LIVE_GAP_MS          1000
#define GML_LIVE_GAP_MAX_MS      600000
#define GML_ERR_HISTORY_TIMEOUT  4403     // CopyTicks*: history not synchronized within the timeout
#define GML_TICK_TIMEOUT_RETRIES 5        // replay window retries after ERR_HISTORY_TIMEOUT
#define GML_HIST_WAIT_MS         60000
#define GML_TSTAT_INF            999999.0

//==================================================================
// ENUMS (before inputs)
//==================================================================
enum ENUM_GML_EXIT_MODE { GML_EXIT_TREND_RUNNER = 0, // Trend-Runner
                          GML_EXIT_FIXED_TARGET = 1  // Festes Ziel 3R
                        };
enum ENUM_GML_VARIANT   { GML_VAR_BASELINE = 0, // Basisstrategie (kein Lernfilter)
                          GML_VAR_FROZEN   = 1, // Eingefrorenes Modell
                          GML_VAR_ADAPTIVE = 2  // Weiterlernendes Modell
                        };

//==================================================================
// INPUTS (exact names / types / defaults per spec section 1)
//==================================================================
input group "Allgemein"
input long      InpMagic              = 5260517;      // Magic Number
input ENUM_GML_EXIT_MODE InpExitMode  = GML_EXIT_TREND_RUNNER; // Exit-Modus
input ENUM_GML_VARIANT   InpVariant   = GML_VAR_BASELINE;      // Handelsvariante (Basis/Eingefroren/Adaptiv)
input bool      InpRequireGoldSymbol  = true;         // Nur Goldsymbole (XAU/GOLD) zulassen

input group "Ausbruch / Signal"
input int       InpRangeBars          = 12;           // Anzahl M5-Kerzen der Spanne
input int       InpAtrPeriod          = 14;           // ATR-Periode (M5 und M15)
input int       InpAtrLongPeriod      = 96;           // Lange ATR fuer Volatilitaetsregime
input double    InpMaxRangeAtr        = 2.2;          // Max. Spannenbreite in ATR (eng)
input double    InpMinRangeAtr        = 0.0;          // Min. Spannenbreite in ATR (0=aus)
input double    InpMinBodyAtr         = 0.40;         // Min. Koerper der Signalkerze in ATR
input double    InpMinBodyRatio       = 0.50;         // Min. Koerper/Kerzenspanne
input double    InpMinClosePos        = 0.60;         // Min. Schlussposition in Kerze (Richtung)
input double    InpMinBreakAtr        = 0.05;         // Min. Abstand Schluss-Ausbruchsniveau in ATR
input double    InpMaxBreakAtr        = 1.50;         // Max. Abstand Schluss-Ausbruchsniveau in ATR
input int       InpEmaPeriod          = 50;           // EMA-Periode M15
input int       InpEmaSlopeBars       = 3;            // EMA-Steigung ueber n M15-Kerzen
input double    InpMinEmaSlopeAtr     = 0.0;          // Min. EMA-Steigung in M15-ATR
input int       InpSessionStartHour   = 0;            // Signale ab Stunde (Serverzeit)
input int       InpSessionEndHour     = 24;           // Signale bis Stunde (exkl., Serverzeit)

input group "Einstieg"
input int       InpMaxEntryDelaySec   = 60;           // Max. Verzoegerung erster handelbarer Tick (s)
input double    InpMaxChaseAtr        = 0.25;         // Max. Kursverschiebung seit Signalschluss in ATR
input double    InpMaxSpreadAtr       = 0.20;         // Max. Spread in ATR
input double    InpMaxSpreadPrice     = 0.0;          // Max. Spread absolut in Preis (0=aus)
input int       InpSwingStrength      = 2;            // Bestaetigung Swing (Kerzen je Seite)
input double    InpStopBufferAtr      = 0.15;         // ATR-Puffer hinter Strukturniveau
input double    InpMinStopAtr         = 0.60;         // Min. Stopdistanz in ATR
input double    InpMaxStopAtr         = 3.00;         // Max. Stopdistanz in ATR

input group "Ausstieg"
input double    InpTargetR            = 3.0;          // Ziel in R (Festes Ziel)
input double    InpStage1R            = 1.0;          // Ab +R: Stop auf kostendeckenden Break-even
input double    InpStage2R            = 2.0;          // Ab +R: Stop auf +1R
input double    InpStage3R            = 3.0;          // Ab +R: Stop auf +2R (danach Trailing)
input double    InpTrailAtrMult       = 1.5;          // Trailing-Abstand in ATR (Trend-Runner)
input double    InpBreakEvenExtraPrice= 0.0;          // Zusatzpuffer Break-even (Preis)
input int       InpModifyMinIntervalMs= 500;          // Mindestabstand Stop-Aenderungsversuche (ms)
input bool      InpEmergencyClose     = true;         // Notschliessung, wenn Stop-Update abgelehnt und Kurs Sollstop kreuzt

input group "Kosten"
input double    InpCommissionPerLot   = 7.0;          // Kommission pro Lot Round-Turn (Kontowaehrung)
input double    InpSlippagePrice      = 0.05;         // Modellierte Slippage je Market/Stop-Fill (Preis)
input double    InpMaxDeviationPrice  = 0.30;         // Max. Abweichung Market-Order (Preis)

input group "Risiko"
input double    InpRiskPercent        = 0.25;         // Risiko pro Trade in % der Equity
input int       InpMaxTradesPerDay    = 3;            // Max. neue Trades pro Handelstag
input double    InpMaxDailyLossPct    = 1.0;          // Tagesverlust-Sperre in %
input double    InpMaxWeeklyLossPct   = 2.5;          // Wochenverlust-Sperre in %

input group "Lernen"
input int       InpMinTrainObs        = 300;          // Erstes Training ab n abgeschlossenen Beobachtungen
input int       InpUpdateEveryObs     = 100;          // Update-Pruefung alle n neuen Beobachtungen
input double    InpValidationFrac     = 0.30;         // Juengster Anteil als Pruefdaten
input int       InpMinTrainSamples    = 150;          // Min. Trainingsbeispiele nach Bereinigung
input int       InpTrainWindowObs     = 0;            // Nur juengste n Beobachtungen (0=alle)
input double    InpRidgeLambda        = 0.0;          // Ridge-Lambda relativ (0=automatisch)
input double    InpTargetClipR        = 0.0;          // Lernziel kappen bei +-R (0=aus)
input double    InpModelThresholdR    = 0.0;          // Einstieg wenn erwartetes Netto-R >= Wert
input int       InpGateMinSignals     = 80;           // Pruefung: min. Basissignale
input int       InpGateMinTrades      = 20;           // Pruefung: min. Trades des Kandidaten
input double    InpGateMinImproveR    = 0.02;         // Pruefung: min. Verbesserung R/Signal
input bool      InpGateRequirePositive= true;         // Pruefung: Kandidat R/Signal > 0
input double    InpGateMaxDDRatio     = 1.0;          // Pruefung: DD <= Ratio * Referenz-DD + Toleranz
input double    InpGateDDTolR         = 2.0;          // Pruefung: DD-Toleranz in R
input double    InpGateMinTStat       = 1.0;          // Pruefung: min. t-Wert der Differenz je Signal
input int       InpBootstrapDays      = 180;          // Erstinstallation: Historie nachsimulieren (Tage, 0=aus, nur live)

input group "Test / Bewertung"
input datetime  InpHoldoutStart       = 0;            // Beginn Abschlusstest (0=aus)
input bool      InpTradeOnlyHoldout   = true;         // Echte Trades erst ab Abschlusstest
input string    InpRunTag             = "";           // Kennung des Testerlaufs
input double    InpReportExtraCost1   = 0.10;         // Report: Zusatzkosten Stufe 1 (Preis je Trade)
input double    InpReportExtraCost2   = 0.30;         // Report: Zusatzkosten Stufe 2 (Preis je Trade)

input group "Anzeige"
input bool      InpShowPanel          = true;         // Statuspanel anzeigen
input bool      InpVerboseLog         = false;        // Ausfuehrliches Protokoll

//==================================================================
// STRUCTS (numbers and fixed numeric arrays only)
//==================================================================
// Observation = virtual trade of a valid base signal (spec 3.1)
struct GMLObs
  {
   long     id;            // signalBarOpen*10 + (dir>0?1:2)
   int      source;        // 0=live, 1=bootstrap/backfill (history replay)
   int      dir;           // +1/-1
   int      status;        // 0=open, 1=closed
   int      exitReason;    // GML_EXIT_REASON_*
   int      stage;         // 0..3 highest stage applied
   int      executed;      // 1 if a real position was opened for this signal
   datetime signalBar;     // open time of signal bar
   long     entryMsc;      // entry tick time (ms)
   long     exitMsc;       // exit tick time (ms), 0 while open
   long     lastMsc;       // last processed tick (ms)
   double   entry;         // modeled entry price incl. slippage
   double   sl0;           // initial stop
   double   sl;            // current virtual stop
   double   tp;            // take profit (fixed mode) else 0
   double   riskDist;      // |entry - sl0|
   double   costDist;      // commission + exit slippage in price units
   double   atrRef;
   double   spreadEntry;
   double   best;          // best bid (long) / best ask (short) since entry
   double   exitPrice;
   double   netR;          // learning target
   double   grossR;        // (exit-entry)*dir/riskDist
   double   mfeR;          // max favourable excursion in R (>= 0)
   double   maeR;          // max adverse excursion in R (<= 0)
   double   f[GML_NF];     // features (spec 4)
   long     activeVer;     // model version active at decision (0 = none)
   double   activePred;    // prediction of active model (0 if none)
   int      activeTake;    // decision of the ADAPTIVE policy
   long     frozenVer;     // frozen snapshot version (0 = none)
   double   frozenPred;
   int      frozenTake;    // decision of the FROZEN policy
   ulong    execTicket;    // real position ticket (0 if none)
  };

// Persisted record of a real position (spec 5.2)
struct GMLPosRec
  {
   ulong    ticket;
   long     posId;
   long     obsId;
   int      dir;
   int      stageConfirmed;
   int      stagePending;        // GML_POS_CLOSED_WAIT (-1): closed, waiting for observation
   int      reconstructed;       // 1 if rebuilt from history after state loss
   datetime openTime;
   double   lots;
   double   entry;
   double   sl0;
   double   riskDist;
   double   costDist;
   double   atrRef;
   double   tp;
   double   slConfirmed;
   double   slPending;
   double   best;
   double   vpu;
   double   riskMoney;
   double   entryRequested;
   long     lastModifyMsc;
   int      rejectCount;
   int      emergencyClosed;
  };

// Ridge model (spec 7.1)
struct GMLModel
  {
   int      magic;            // 0x474D4C4D
   int      format;           // 1
   int      featureSet;       // 1
   int      nFeatures;        // GML_NF
   int      exitMode;
   int      accepted;         // 1 if passed the gate
   long     version;
   datetime trainedAt;
   datetime trainCutoff;      // C = entry time of the first validation observation
   datetime valStart;
   datetime valEnd;
   int      nTrain;
   int      nVal;
   int      nPurged;
   int      reserved;
   double   lambdaRel;
   double   lambdaAbs;
   double   intercept;
   double   mean[GML_NF];
   double   sd[GML_NF];
   double   w[GML_NF];
   double   threshold;
   double   valRPerSigCand;
   double   valRPerSigInc;
   double   valRPerSigBase;
   double   valDDCand;
   double   valDDInc;
   double   valDDBase;
   int      valTradesCand;
   int      valTradesInc;
   int      valTradesBase;
   int      hasIncumbent;
   double   tStatBase;
   double   tStatInc;
   uchar    featureNames[160];
   char     strategyVersion[8];
  };

// Persistent EA state (spec 8.4)
struct GMLState
  {
   int      magic;
   int      format;
   int      exitMode;
   int      frozenTaken;
   datetime dayStart;
   double   dayStartEquity;
   int      dayLocked;
   int      tradesToday;
   datetime weekStart;
   double   weekStartEquity;
   int      weekLocked;
   int      bootstrapDone;
   datetime lastSignalBarEvaluated;
   datetime lastSignalBarLong;
   datetime lastSignalBarShort;
   datetime lastBarSeen;     // last M5 bar open processed by live or replay
   int      lastAttemptN;
   int      nOpenObs;
   int      nPosRec;
   int      reserved;
   long     modelVersionCounter;
   long     activeVersion;
   long     frozenVersion;
   int      acceptedCount;
   int      attemptCount;
   datetime lastAttemptTime;
   datetime lastAcceptTime;
  };

// Blob header (spec 8.3)
struct GMLBlobHdr
  {
   int      magic;
   int      kind;
   int      format;
   int      payloadLen;
   uint     crc;
   int      reserved;
  };

// Pending candidate after signal evaluation (all values known at decision time D)
struct GMLCand
  {
   int      dir;
   int      nLevels;          // number of swing levels in lvl[] (most recent first)
   int      reserved1;
   int      reserved2;
   datetime signalBar;        // open time of signal bar
   datetime decision;         // D = signalBar + 300
   double   o;
   double   h;
   double   l;
   double   c;
   double   rangeHigh;
   double   rangeLow;
   double   rangeW;
   double   atrRef;
   double   atrLong;
   double   atr15;
   double   brk;              // distance close - breakout level in ATR (positive)
   double   body;
   double   closePos;         // 0..1 in trade direction
   double   emaSlope;         // (ema[q]-ema[q-k])/atr15*dir
   double   lvl[GML_MAX_RANGE];
  };

// Result of the portfolio simulation (spec 7.5 / 11)
struct GMLSimRes
  {
   int      nSignals;
   int      taken;
   int      trades;
   int      blocked;
   int      skipped;
   int      skipWin;
   int      skipLoss;
   int      reserved;
   double   totalR;
   double   rps;
   double   maxDD;
   double   pf;
   double   grossWin;
   double   grossLoss;
   double   skipWinR;
   double   skipLossR;
   double   eqFinal;          // compounded equity factor (start 1.0)
   double   eqMaxDDPct;       // max equity drawdown in percent (compounded, intra-trade low)
  };

// History summary of a real position (spec 5.3)
struct GMLPosHist
  {
   int      found;            // 1 if any deal of the position was found
   int      closed;           // 1 if an OUT/OUT_BY deal exists
   int      closeReason;      // DEAL_REASON of the last OUT deal
   int      reserved;
   datetime openTime;
   datetime closeTime;
   double   inPrice;
   double   inVolume;
   double   exitPrice;
   double   profit;
   double   commission;
   double   swap;
   double   fee;
   double   net;
  };

//==================================================================
// GLOBALS
//==================================================================
// symbol / environment
double    g_point;
int       g_digits;
double    g_tickSize;
double    g_tickValue;
double    g_volMin;
double    g_volMax;
double    g_volStep;
double    g_volLimit;
bool      g_isTester;
bool      g_isOptim;
bool      g_isVisual;
bool      g_isNetting;
bool      g_folderReady;
bool      g_initDone;
string    g_folder;            // data folder incl. trailing backslash
string    g_nonce;
string    g_reportDir;         // common folder for tester reports

// persistent data
GMLState  g_state;
GMLObs    g_obs[];             // open observations
int       g_obsSync[];         // parallel to g_obs: 1 = synced with live ticks
GMLObs    g_ds[];              // closed observations (dataset, in append order)
long      g_dsIds[];           // sorted ids of g_ds
GMLPosRec g_pos[];             // real position records
ulong     g_missTicket[];      // positions not found (history latency tracking)
long      g_missSince[];

// models
GMLModel  g_mActive;
bool      g_hasActive;
GMLModel  g_mFrozen;
bool      g_hasFrozen;

// live signal processing
datetime  g_lastBarOpen;
GMLCand   g_cand;
bool      g_hasCand;
long      g_lastLiveMsc;
bool      g_liveGapCheck;      // a long handler ran (training / replay step): fetch skipped ticks
datetime  g_lastPosScan;

// replay / catch-up engine (live only)
bool      g_rpActive;
bool      g_rpSetupPending;
bool      g_rpIsBootstrap;
bool      g_rpEvalBars;
datetime  g_rpMinBar;
datetime  g_rpEnd;             // replay evaluates decisions D <= g_rpEnd (extended while live bars arrive)
datetime  g_rpEnd0;            // g_rpEnd at replay start: later decisions are live-era bars
int       g_rpTickRetries;     // partial / timed out CopyTicksRange results of the current window
long      g_rpStartMsc;
long      g_rpCursorMsc;
long      g_rpWindowMs;
datetime  g_rpLastBarOpen;
GMLCand   g_rpCand;
bool      g_rpHasCand;
datetime  g_rpLastSigLong;
datetime  g_rpLastSigShort;
int       g_rpRetries;
int       g_rpObsCreated;
int       g_rpSignals;

// session table (seconds of day), per weekday 0=Sunday
int       g_sessCnt[7];
int       g_sessFrom[112];
int       g_sessTo[112];
bool      g_sessAny;

// crc32 table
uint      g_crcTable[256];
bool      g_crcReady;

// panel / info
datetime  g_lastPanelTime;
datetime  g_lastSigTime;
int       g_lastSigDir;
double    g_lastSigPred;
bool      g_lastSigHasPred;
string    g_lastSigDecision;
string    g_lastReason;
string    g_lastAttemptText;
double    g_fillDevSum;
int       g_fillDevCount;
int       g_hoAttempts;
int       g_hoAccepts;

//==================================================================
// BASIC UTILITIES
//==================================================================
// Division with guard (MQL5 aborts on zero divide, also for doubles)
double GML_Div(const double a, const double b, const double def)
  {
   if(b == 0.0)
      return def;
   double r = a / b;
   if(!MathIsValidNumber(r))
      return def;
   return r;
  }

double GML_Clamp(const double v, const double lo, const double hi)
  {
   if(v < lo)
      return lo;
   if(v > hi)
      return hi;
   return v;
  }

string GML_D(const double v, const int digits)
  {
   if(!MathIsValidNumber(v))
      return "0";
   return DoubleToString(v, digits);
  }

string GML_P(const double price)
  {
   return GML_D(price, g_digits);
  }

string GML_L(const long v)
  {
   return IntegerToString(v);
  }

string GML_TS(const datetime t)
  {
   return TimeToString(t, TIME_DATE | TIME_MINUTES);
  }

string GML_TSS(const datetime t)
  {
   return TimeToString(t, TIME_DATE | TIME_SECONDS);
  }

string GML_DirName(const int dir)
  {
   if(dir > 0)
      return "LONG";
   return "SHORT";
  }

string GML_ExitModeTag()
  {
   if((int)InpExitMode == (int)GML_EXIT_FIXED_TARGET)
      return "FT";
   return "TR";
  }

string GML_ExitModeName()
  {
   if((int)InpExitMode == (int)GML_EXIT_FIXED_TARGET)
      return "Festes Ziel";
   return "Trend-Runner";
  }

string GML_VariantTag()
  {
   if((int)InpVariant == (int)GML_VAR_BASELINE)
      return "BASE";
   if((int)InpVariant == (int)GML_VAR_FROZEN)
      return "FROZEN";
   return "ADAPT";
  }

string GML_VariantName()
  {
   if((int)InpVariant == (int)GML_VAR_BASELINE)
      return "Basis";
   if((int)InpVariant == (int)GML_VAR_FROZEN)
      return "Eingefroren";
   return "Adaptiv";
  }

string GML_ExitReasonName(const int r)
  {
   if(r == GML_EXIT_REASON_SL_INITIAL)
      return "SL_INITIAL";
   if(r == GML_EXIT_REASON_SL_BREAKEVEN)
      return "SL_BREAKEVEN";
   if(r == GML_EXIT_REASON_SL_LOCK1)
      return "SL_LOCK1";
   if(r == GML_EXIT_REASON_SL_LOCK2)
      return "SL_LOCK2";
   if(r == GML_EXIT_REASON_TRAIL)
      return "TRAIL";
   if(r == GML_EXIT_REASON_TP)
      return "TP";
   return "NONE";
  }

string GML_StageName(const int st)
  {
   if(st <= 0)
      return "Initial";
   if(st == 1)
      return "Break-even";
   if(st == 2)
      return "+1R";
   if((int)InpExitMode == (int)GML_EXIT_TREND_RUNNER)
      return "+2R/Trailing";
   return "+2R";
  }

string GML_DealReasonName(const long r)
  {
   if(r == (long)DEAL_REASON_SL)
      return "SL";
   if(r == (long)DEAL_REASON_TP)
      return "TP";
   if(r == (long)DEAL_REASON_EXPERT)
      return "EXPERT";
   if(r == (long)DEAL_REASON_CLIENT)
      return "CLIENT";
   if(r == (long)DEAL_REASON_SO)
      return "SO";
   return "OTHER";
  }

// CSV-safe text: no commas, no line breaks
string GML_Clean(const string s)
  {
   string r = s;
   StringReplace(r, ",", ";");
   StringReplace(r, "\r", " ");
   StringReplace(r, "\n", " ");
   return r;
  }

// keep [A-Za-z0-9._-], replace everything else by '_'
string GML_Sanitize(const string s)
  {
   string r = s;
   int n = StringLen(r);
   for(int i = 0; i < n; i++)
     {
      ushort ch = StringGetCharacter(r, i);
      bool ok = false;
      if(ch >= 'A' && ch <= 'Z')
         ok = true;
      if(ch >= 'a' && ch <= 'z')
         ok = true;
      if(ch >= '0' && ch <= '9')
         ok = true;
      if(ch == '.' || ch == '_' || ch == '-')
         ok = true;
      if(!ok)
         StringSetCharacter(r, i, '_');
     }
   return r;
  }

string GML_Hex(const ulong v)
  {
   string digits = "0123456789ABCDEF";
   string r = "";
   ulong x = v;
   if(x == 0)
      return "0";
   while(x > 0)
     {
      int d = (int)(x % 16);
      r = StringSubstr(digits, d, 1) + r;
      x = x / 16;
     }
   return r;
  }

bool GML_IsGoldSymbol(const string sym)
  {
   string u = sym;
   StringToUpper(u);
   if(StringFind(u, "XAU", 0) >= 0)
      return true;
   if(StringFind(u, "GOLD", 0) >= 0)
      return true;
   return false;
  }

// time helpers (server time arithmetic)
datetime GML_DayStart(const datetime t)
  {
   long x = (long)t;
   if(x < 0)
      x = 0;
   return (datetime)(x - x % 86400);
  }

// week starts Monday 00:00 (1970-01-01 was a Thursday)
datetime GML_WeekStart(const datetime t)
  {
   long x = (long)t;
   if(x < 0)
      x = 0;
   long days = x / 86400;
   long offs = (days + 3) % 7;
   return (datetime)((days - offs) * 86400);
  }

int GML_DayOfWeek(const datetime t)
  {
   long x = (long)t;
   if(x < 0)
      x = 0;
   long days = x / 86400;
   return (int)((days + 4) % 7);    // 0 = Sunday
  }

int GML_SecOfDay(const datetime t)
  {
   long x = (long)t;
   if(x < 0)
      x = 0;
   return (int)(x % 86400);
  }

datetime GML_BarOpen(const datetime t)
  {
   long x = (long)t;
   if(x < 0)
      x = 0;
   return (datetime)(x - x % 300);
  }

// price rounding to tick size
double GML_FloorTick(const double price)
  {
   if(g_tickSize <= 0.0)
      return NormalizeDouble(price, g_digits);
   double k = MathFloor(price / g_tickSize + 1e-7);
   return NormalizeDouble(k * g_tickSize, g_digits);
  }

double GML_CeilTick(const double price)
  {
   if(g_tickSize <= 0.0)
      return NormalizeDouble(price, g_digits);
   double k = MathCeil(price / g_tickSize - 1e-7);
   return NormalizeDouble(k * g_tickSize, g_digits);
  }

double GML_RoundTick(const double price)
  {
   if(g_tickSize <= 0.0)
      return NormalizeDouble(price, g_digits);
   double k = MathRound(price / g_tickSize);
   return NormalizeDouble(k * g_tickSize, g_digits);
  }

// stop rounding away from price: long floor, short ceil
double GML_StopRound(const int dir, const double price)
  {
   if(dir > 0)
      return GML_FloorTick(price);
   return GML_CeilTick(price);
  }

// number of decimals of the volume step
int GML_VolDigits()
  {
   double step = g_volStep;
   int d = 0;
   while(d < 8 && step > 0.0 && MathAbs(step - MathRound(step)) > 1e-9)
     {
      step = step * 10.0;
      d++;
     }
   return d;
  }

//==================================================================
// CRC32 (poly 0xEDB88320)
//==================================================================
void GML_CrcInit()
  {
   uint poly = (uint)0xEDB88320;
   for(int i = 0; i < 256; i++)
     {
      uint c = (uint)i;
      for(int k = 0; k < 8; k++)
        {
         if((c & 1) != 0)
            c = poly ^ (c >> 1);
         else
            c = c >> 1;
        }
      g_crcTable[i] = c;
     }
   g_crcReady = true;
  }

uint GML_Crc32(const uchar &a[], const int start, const int len)
  {
   if(!g_crcReady)
      GML_CrcInit();
   uint c = (uint)0xFFFFFFFF;
   int n = ArraySize(a);
   int endPos = start + len;
   if(endPos > n)
      endPos = n;
   for(int i = start; i < endPos; i++)
     {
      uint idx = (c ^ (uint)a[i]) & 255;
      c = g_crcTable[idx] ^ (c >> 8);
     }
   return c ^ (uint)0xFFFFFFFF;
  }

uint GML_CrcString(const string s)
  {
   uchar buf[];
   int n = StringToCharArray(s, buf, 0, -1, CP_UTF8);
   int len = n - 1;              // without terminating zero
   if(len < 0)
      len = 0;
   return GML_Crc32(buf, 0, len);
  }

void GML_PutUInt(uchar &buf[], const int pos, const uint v)
  {
   buf[pos]     = (uchar)(v & 255);
   buf[pos + 1] = (uchar)((v >> 8) & 255);
   buf[pos + 2] = (uchar)((v >> 16) & 255);
   buf[pos + 3] = (uchar)((v >> 24) & 255);
  }

uint GML_GetUInt(const uchar &buf[], const int pos)
  {
   uint v = (uint)buf[pos];
   v = v | ((uint)buf[pos + 1] << 8);
   v = v | ((uint)buf[pos + 2] << 16);
   v = v | ((uint)buf[pos + 3] << 24);
   return v;
  }

//==================================================================
// CSV JOURNALS AND EVENTS (spec 10)
//==================================================================
string GML_FeatHeader()
  {
   string s = "";
   for(int j = 0; j < GML_NF; j++)
      s = s + StringFormat(",f%d", j);
   return s;
  }

string GML_HdrSignals()
  {
   return "ts,time,dir,status,reason,obs_id,pred_active,active_ver,take_active,pred_frozen,take_frozen,entry,sl,risk_dist,spread,atr_ref,lots" + GML_FeatHeader();
  }

string GML_HdrObservations()
  {
   return "id,source,dir,signal_ts,entry_ts,exit_ts,entry,sl0,tp,risk_dist,cost_dist,atr_ref,spread,exit_price,exit_reason,stage,net_r,gross_r,mfe_r,mae_r,active_ver,active_pred,active_take,frozen_ver,frozen_pred,frozen_take,executed,exec_ticket" + GML_FeatHeader();
  }

string GML_HdrExecutions()
  {
   return "obs_id,ticket,dir,lots,open_ts,close_ts,entry_req,entry_fill,sl0,risk_dist,risk_money,exit_fill,profit,commission,swap,fee,net_money,real_r,virtual_r,diff_r,stage_confirmed,close_reason,reconstructed";
  }

string GML_HdrModels()
  {
   return "attempt_ts,version,n_total,n_train,n_val,n_purged,cutoff_ts,lambda_rel,rps_cand,rps_inc,rps_base,dd_cand,dd_inc,dd_base,trades_cand,trades_inc,trades_base,t_base,t_inc,has_inc,accepted,reason";
  }

string GML_HdrEvents()
  {
   return "ts,code,detail";
  }

// append one line (header first if the file is new/empty)
bool GML_CsvAppend(const string name, const string header, const string line)
  {
   if(!g_folderReady)
      return false;
   string path = g_folder + name;
   int h = FileOpen(path, FILE_READ | FILE_WRITE | FILE_TXT | FILE_ANSI | FILE_SHARE_READ);
   if(h == INVALID_HANDLE)
     {
      PrintFormat("GML|FILE_ERROR|cannot open %s err=%d", path, GetLastError());
      return false;
     }
   ulong sz = FileSize(h);
   FileSeek(h, 0, SEEK_END);
   if(sz == 0)
      FileWriteString(h, header + "\r\n");
   FileWriteString(h, line + "\r\n");
   FileClose(h);
   return true;
  }

// event log: events.csv + Print "GML|<code>|<detail>"
void GML_Event(const string code, const string detail)
  {
   string d = GML_Clean(detail);
   Print("GML|" + code + "|" + d);
   if(!g_folderReady)
      return;
   datetime now = TimeCurrent();
   string line = StringFormat("%I64d,%s,%s", (long)now, code, d);
   GML_CsvAppend("events.csv", GML_HdrEvents(), line);
  }

void GML_Verbose(const string text)
  {
   if(InpVerboseLog)
      Print("GML|VERBOSE|" + text);
  }

// i-th comma separated field of a CSV line
string GML_CsvField(const string line, const int idx)
  {
   int start = 0;
   for(int k = 0; k < idx; k++)
     {
      int p = StringFind(line, ",", start);
      if(p < 0)
         return "";
      start = p + 1;
     }
   int e = StringFind(line, ",", start);
   if(e < 0)
      return StringSubstr(line, start);
   return StringSubstr(line, start, e - start);
  }

//==================================================================
// ID SET (sorted ids of closed observations, spec 8.5)
//==================================================================
int GML_IdLowerBound(const long id)
  {
   int lo = 0;
   int hi = ArraySize(g_dsIds);
   while(lo < hi)
     {
      int mid = (lo + hi) / 2;
      if(g_dsIds[mid] < id)
         lo = mid + 1;
      else
         hi = mid;
     }
   return lo;
  }

bool GML_IdContains(const long id)
  {
   int p = GML_IdLowerBound(id);
   if(p < ArraySize(g_dsIds) && g_dsIds[p] == id)
      return true;
   return false;
  }

void GML_IdInsert(const long id)
  {
   int n = ArraySize(g_dsIds);
   int p = GML_IdLowerBound(id);
   if(p < n && g_dsIds[p] == id)
      return;
   ArrayResize(g_dsIds, n + 1, 4096);
   for(int i = n; i > p; i--)
      g_dsIds[i] = g_dsIds[i - 1];
   g_dsIds[p] = id;
  }

//==================================================================
// LIST HELPERS (open observations, dataset, position records)
//==================================================================
int GML_ObsFindOpen(const long id)
  {
   int n = ArraySize(g_obs);
   for(int i = 0; i < n; i++)
     {
      if(g_obs[i].id == id)
         return i;
     }
   return -1;
  }

// an observation id is known if it is open or already in the dataset
bool GML_ObsIdKnown(const long id)
  {
   if(GML_ObsFindOpen(id) >= 0)
      return true;
   return GML_IdContains(id);
  }

int GML_ObsAdd(const GMLObs &o, const int synced)
  {
   int n = ArraySize(g_obs);
   ArrayResize(g_obs, n + 1, 64);
   ArrayResize(g_obsSync, n + 1, 64);
   g_obs[n] = o;
   g_obsSync[n] = synced;
   // a position record of this signal already exists (reconstructed after a state loss and the
   // observation re-created by the backfill): keep the link so the execution row gets its virtual R
   if(g_obs[n].executed == 0)
     {
      int np = ArraySize(g_pos);
      for(int i = 0; i < np; i++)
        {
         if(g_pos[i].obsId != 0 && g_pos[i].obsId == o.id)
           {
            g_obs[n].executed = 1;
            g_obs[n].execTicket = g_pos[i].ticket;
            break;
           }
        }
     }
   return n;
  }

void GML_ObsRemoveAt(const int idx)
  {
   int n = ArraySize(g_obs);
   if(idx < 0 || idx >= n)
      return;
   for(int i = idx; i < n - 1; i++)
     {
      g_obs[i] = g_obs[i + 1];
      g_obsSync[i] = g_obsSync[i + 1];
     }
   ArrayResize(g_obs, n - 1, 64);
   ArrayResize(g_obsSync, n - 1, 64);
  }

int GML_DsFind(const long id)
  {
   if(!GML_IdContains(id))
      return -1;
   for(int i = ArraySize(g_ds) - 1; i >= 0; i--)
     {
      if(g_ds[i].id == id)
         return i;
     }
   return -1;
  }

int GML_PosFindTicket(const ulong ticket)
  {
   int n = ArraySize(g_pos);
   for(int i = 0; i < n; i++)
     {
      if(g_pos[i].ticket == ticket)
         return i;
     }
   return -1;
  }

int GML_PosAdd(const GMLPosRec &p)
  {
   int n = ArraySize(g_pos);
   ArrayResize(g_pos, n + 1, 8);
   g_pos[n] = p;
   return n;
  }

void GML_PosRemoveAt(const int idx)
  {
   int n = ArraySize(g_pos);
   if(idx < 0 || idx >= n)
      return;
   for(int i = idx; i < n - 1; i++)
      g_pos[i] = g_pos[i + 1];
   ArrayResize(g_pos, n - 1, 8);
  }

// number of position records that are still active (not closed-wait)
int GML_PosActiveCount()
  {
   int c = 0;
   int n = ArraySize(g_pos);
   for(int i = 0; i < n; i++)
     {
      if(g_pos[i].stagePending != GML_POS_CLOSED_WAIT)
         c++;
     }
   return c;
  }

// tracking of positions that disappeared but have no exit deal yet
long GML_MissGet(const ulong ticket)
  {
   int n = ArraySize(g_missTicket);
   for(int i = 0; i < n; i++)
     {
      if(g_missTicket[i] == ticket)
         return g_missSince[i];
     }
   return 0;
  }

void GML_MissSet(const ulong ticket, const long msc)
  {
   int n = ArraySize(g_missTicket);
   for(int i = 0; i < n; i++)
     {
      if(g_missTicket[i] == ticket)
         return;
     }
   ArrayResize(g_missTicket, n + 1);
   ArrayResize(g_missSince, n + 1);
   g_missTicket[n] = ticket;
   g_missSince[n] = msc;
  }

void GML_MissClear(const ulong ticket)
  {
   int n = ArraySize(g_missTicket);
   for(int i = 0; i < n; i++)
     {
      if(g_missTicket[i] == ticket)
        {
         for(int k = i; k < n - 1; k++)
           {
            g_missTicket[k] = g_missTicket[k + 1];
            g_missSince[k] = g_missSince[k + 1];
           }
         ArrayResize(g_missTicket, n - 1);
         ArrayResize(g_missSince, n - 1);
         return;
        }
     }
  }

//==================================================================
// FILE / BLOB LAYER (spec 8.3): header + payload, CRC32, atomic write
//==================================================================
// returns -1 if missing, -2 if not openable, else number of bytes read
int GML_ReadFileBytes(const string path, uchar &buf[])
  {
   ArrayResize(buf, 0);
   if(!FileIsExist(path, 0))
      return -1;
   int h = FileOpen(path, FILE_READ | FILE_BIN | FILE_SHARE_READ);
   if(h == INVALID_HANDLE)
      return -2;
   long sz = (long)FileSize(h);
   int n = 0;
   if(sz > 0 && sz < 1000000000)
     {
      ArrayResize(buf, (int)sz);
      n = (int)FileReadArray(h, buf, 0, (int)sz);
      if(n < 0)
         n = 0;
      if(n != (int)sz)
         ArrayResize(buf, n);
     }
   FileClose(h);
   return n;
  }

bool GML_WriteFileBytes(const string path, const uchar &buf[])
  {
   int h = FileOpen(path, FILE_WRITE | FILE_BIN);
   if(h == INVALID_HANDLE)
      return false;
   int n = ArraySize(buf);
   uint w = 0;
   if(n > 0)
      w = FileWriteArray(h, buf, 0, n);
   FileClose(h);
   return ((int)w == n);
  }

// write <path>.tmp, close, re-open and verify (length + CRC), then move over <path>
bool GML_AtomicWrite(const string path, const uchar &buf[])
  {
   string tmp = path + ".tmp";
   if(!GML_WriteFileBytes(tmp, buf))
     {
      GML_Event("FILE_ERROR", StringFormat("write failed %s err=%d", tmp, GetLastError()));
      return false;
     }
   uchar chk[];
   int n = GML_ReadFileBytes(tmp, chk);
   int want = ArraySize(buf);
   bool ok = (n == want);
   if(ok && want > 0)
     {
      if(GML_Crc32(chk, 0, n) != GML_Crc32(buf, 0, want))
         ok = false;
     }
   if(!ok)
     {
      FileDelete(tmp, 0);
      GML_Event("FILE_ERROR", StringFormat("verify failed %s (%d/%d bytes)", tmp, n, want));
      return false;
     }
   if(!FileMove(tmp, 0, path, FILE_REWRITE))
     {
      GML_Event("FILE_ERROR", StringFormat("move failed %s err=%d", tmp, GetLastError()));
      return false;
     }
   return true;
  }

void GML_BlobBuild(const int kind, const uchar &payload[], uchar &out[])
  {
   GMLBlobHdr hd;
   ZeroMemory(hd);
   int plen = ArraySize(payload);
   hd.magic = GML_BLOB_MAGIC;
   hd.kind = kind;
   hd.format = GML_FORMAT;
   hd.payloadLen = plen;
   hd.crc = GML_Crc32(payload, 0, plen);
   hd.reserved = 0;
   int hlen = (int)sizeof(GMLBlobHdr);
   ArrayResize(out, hlen + plen);
   StructToCharArray(hd, out, 0);
   if(ArraySize(out) != hlen + plen)
      ArrayResize(out, hlen + plen);
   if(plen > 0)
      ArrayCopy(out, payload, hlen, 0, plen);
  }

// 0 = ok, 2 = invalid
int GML_BlobParse(const uchar &buf[], const int kind, uchar &payload[])
  {
   ArrayResize(payload, 0);
   int hlen = (int)sizeof(GMLBlobHdr);
   int n = ArraySize(buf);
   if(n < hlen)
      return 2;
   GMLBlobHdr hd;
   ZeroMemory(hd);
   if(!CharArrayToStruct(hd, buf, 0))
      return 2;
   if(hd.magic != GML_BLOB_MAGIC || hd.kind != kind || hd.format != GML_FORMAT)
      return 2;
   if(hd.payloadLen < 0 || hd.payloadLen != n - hlen)
      return 2;
   uint crc = GML_Crc32(buf, hlen, hd.payloadLen);
   if(crc != hd.crc)
      return 2;
   ArrayResize(payload, hd.payloadLen);
   if(hd.payloadLen > 0)
      ArrayCopy(payload, buf, 0, hlen, hd.payloadLen);
   return 0;
  }

// 0 = ok, 1 = missing, 2 = invalid
int GML_BlobLoadFile(const string path, const int kind, uchar &payload[])
  {
   ArrayResize(payload, 0);
   uchar buf[];
   int n = GML_ReadFileBytes(path, buf);
   if(n == -1)
      return 1;
   if(n < 0)
      return 2;
   return GML_BlobParse(buf, kind, payload);
  }

bool GML_BytesEqual(const uchar &a[], const uchar &b[])
  {
   int n = ArraySize(a);
   if(n != ArraySize(b))
      return false;
   for(int i = 0; i < n; i++)
     {
      if(a[i] != b[i])
         return false;
     }
   return true;
  }

//==================================================================
// STATE PERSISTENCE (state.bin + state.mir)
//==================================================================
void GML_StateFresh()
  {
   ZeroMemory(g_state);
   g_state.magic = GML_STATE_MAGIC;
   g_state.format = GML_FORMAT;
   g_state.exitMode = (int)InpExitMode;
   ArrayResize(g_obs, 0);
   ArrayResize(g_obsSync, 0);
   ArrayResize(g_pos, 0);
  }

void GML_StateSerialize(uchar &buf[])
  {
   int nO = ArraySize(g_obs);
   int nP = ArraySize(g_pos);
   g_state.nOpenObs = nO;
   g_state.nPosRec = nP;
   int ss = (int)sizeof(GMLState);
   int so = (int)sizeof(GMLObs);
   int sp = (int)sizeof(GMLPosRec);
   int total = ss + nO * so + nP * sp;
   ArrayResize(buf, total);
   StructToCharArray(g_state, buf, 0);
   int pos = ss;
   for(int i = 0; i < nO; i++)
     {
      StructToCharArray(g_obs[i], buf, (uint)pos);
      pos += so;
     }
   for(int k = 0; k < nP; k++)
     {
      StructToCharArray(g_pos[k], buf, (uint)pos);
      pos += sp;
     }
   if(ArraySize(buf) != total)
      ArrayResize(buf, total);
  }

// validates (and with commit=true applies) a state payload
bool GML_StateApply(const uchar &pay[], const bool commit)
  {
   int ss = (int)sizeof(GMLState);
   int so = (int)sizeof(GMLObs);
   int sp = (int)sizeof(GMLPosRec);
   int n = ArraySize(pay);
   if(n < ss)
      return false;
   GMLState st;
   ZeroMemory(st);
   if(!CharArrayToStruct(st, pay, 0))
      return false;
   if(st.magic != GML_STATE_MAGIC || st.format != GML_FORMAT)
      return false;
   if(st.exitMode != (int)InpExitMode)
      return false;
   if(st.nOpenObs < 0 || st.nOpenObs > 1000000 || st.nPosRec < 0 || st.nPosRec > 10000)
      return false;
   long want = (long)ss + (long)st.nOpenObs * so + (long)st.nPosRec * sp;
   if(want != (long)n)
      return false;
   if(!commit)
      return true;
   g_state = st;
   ArrayResize(g_obs, st.nOpenObs);
   ArrayResize(g_obsSync, st.nOpenObs);
   int pos = ss;
   for(int i = 0; i < st.nOpenObs; i++)
     {
      GMLObs o;
      ZeroMemory(o);
      CharArrayToStruct(o, pay, (uint)pos);
      g_obs[i] = o;
      g_obsSync[i] = 0;          // must be caught up before live ticks apply
      pos += so;
     }
   ArrayResize(g_pos, st.nPosRec);
   for(int k = 0; k < st.nPosRec; k++)
     {
      GMLPosRec p;
      ZeroMemory(p);
      CharArrayToStruct(p, pay, (uint)pos);
      g_pos[k] = p;
      pos += sp;
     }
   return true;
  }

bool GML_SaveState()
  {
   if(!g_folderReady)
      return false;
   uchar pay[];
   GML_StateSerialize(pay);
   uchar buf[];
   GML_BlobBuild(GML_KIND_STATE, pay, buf);
   bool ok1 = GML_AtomicWrite(g_folder + "state.bin", buf);
   bool ok2 = GML_AtomicWrite(g_folder + "state.mir", buf);
   return (ok1 && ok2);
  }

// load order: state.bin, state.mir; broken copies are rewritten from the valid one
void GML_LoadState()
  {
   string pMain = g_folder + "state.bin";
   string pMir = g_folder + "state.mir";
   uchar payMain[];
   uchar payMir[];
   int sMain = GML_BlobLoadFile(pMain, GML_KIND_STATE, payMain);
   int sMir = GML_BlobLoadFile(pMir, GML_KIND_STATE, payMir);
   bool okMain = (sMain == 0 && GML_StateApply(payMain, false));
   bool okMir = (sMir == 0 && GML_StateApply(payMir, false));
   if(okMain)
     {
      GML_StateApply(payMain, true);
      if(!okMir || !GML_BytesEqual(payMain, payMir))
        {
         uchar buf[];
         GML_BlobBuild(GML_KIND_STATE, payMain, buf);
         if(GML_AtomicWrite(pMir, buf))
            GML_Event("STATE_MIRROR_RESTORED_FROM_MAIN", StringFormat("mirror status=%d", sMir));
        }
      return;
     }
   if(okMir)
     {
      GML_StateApply(payMir, true);
      uchar buf2[];
      GML_BlobBuild(GML_KIND_STATE, payMir, buf2);
      GML_AtomicWrite(pMain, buf2);
      GML_Event("STATE_RESTORED_FROM_MIRROR", StringFormat("main status=%d", sMain));
      return;
     }
   GML_StateFresh();
   if(sMain == 1 && sMir == 1)
      GML_Event("STATE_NEW", "no state file - fresh state");
   else
      GML_Event("STATE_RESET", StringFormat("state files invalid (main=%d mirror=%d) - fresh state", sMain, sMir));
  }

//==================================================================
// MODEL PERSISTENCE (model_active.bin/.mir, model_prev.bin, model_frozen.bin/.mir)
//==================================================================
void GML_ModelInitHeader(GMLModel &m)
  {
   m.magic = GML_MODEL_MAGIC;
   m.format = GML_FORMAT;
   m.featureSet = GML_FEATURE_SET;
   m.nFeatures = GML_NF;
   m.exitMode = (int)InpExitMode;
   uchar tmp[];
   int n = StringToCharArray(GML_FEATURE_NAMES, tmp, 0, -1, CP_ACP);
   for(int i = 0; i < 160; i++)
     {
      if(i < n && i < 159)
         m.featureNames[i] = tmp[i];
      else
         m.featureNames[i] = 0;
     }
   uchar sv[];
   int k = StringToCharArray(GML_STRATEGY_VERSION, sv, 0, -1, CP_ACP);
   for(int j = 0; j < 8; j++)
     {
      if(j < k && j < 7)
         m.strategyVersion[j] = (char)sv[j];
      else
         m.strategyVersion[j] = 0;
     }
  }

bool GML_ModelValid(const GMLModel &m)
  {
   if(m.magic != GML_MODEL_MAGIC || m.format != GML_FORMAT)
      return false;
   if(m.featureSet != GML_FEATURE_SET || m.nFeatures != GML_NF)
      return false;
   if(m.exitMode != (int)InpExitMode)
      return false;
   if(m.version < 0)
      return false;
   if(!MathIsValidNumber(m.intercept))
      return false;
   for(int j = 0; j < GML_NF; j++)
     {
      if(!MathIsValidNumber(m.mean[j]) || !MathIsValidNumber(m.sd[j]) || !MathIsValidNumber(m.w[j]))
         return false;
      if(m.sd[j] <= 0.0)
         return false;
     }
   return true;
  }

void GML_ModelToBytes(const GMLModel &m, uchar &pay[])
  {
   int sm = (int)sizeof(GMLModel);
   ArrayResize(pay, sm);
   StructToCharArray(m, pay, 0);
   if(ArraySize(pay) != sm)
      ArrayResize(pay, sm);
  }

bool GML_ModelFromBytes(const uchar &pay[], GMLModel &m)
  {
   ZeroMemory(m);
   if(ArraySize(pay) != (int)sizeof(GMLModel))
      return false;
   if(!CharArrayToStruct(m, pay, 0))
      return false;
   return GML_ModelValid(m);
  }

bool GML_SaveModelFile(const GMLModel &m, const string name)
  {
   if(!g_folderReady)
      return false;
   uchar pay[];
   GML_ModelToBytes(m, pay);
   uchar buf[];
   GML_BlobBuild(GML_KIND_MODEL, pay, buf);
   return GML_AtomicWrite(g_folder + name, buf);
  }

// 0 = loaded, 1 = no file existed, 2 = all copies invalid
int GML_LoadModelSlot(const string mainName, const string mirName, const string prevName,
                      const string label, GMLModel &m)
  {
   ZeroMemory(m);
   uchar p1[];
   uchar p2[];
   uchar p3[];
   GMLModel m1;
   GMLModel m2;
   GMLModel m3;
   ZeroMemory(m1);
   ZeroMemory(m2);
   ZeroMemory(m3);
   int s1 = GML_BlobLoadFile(g_folder + mainName, GML_KIND_MODEL, p1);
   int s2 = GML_BlobLoadFile(g_folder + mirName, GML_KIND_MODEL, p2);
   int s3 = 1;
   if(prevName != "")
      s3 = GML_BlobLoadFile(g_folder + prevName, GML_KIND_MODEL, p3);
   bool ok1 = (s1 == 0 && GML_ModelFromBytes(p1, m1));
   bool ok2 = (s2 == 0 && GML_ModelFromBytes(p2, m2));
   bool ok3 = (s3 == 0 && GML_ModelFromBytes(p3, m3));
   if(ok1)
     {
      m = m1;
      if(!ok2 || !GML_BytesEqual(p1, p2))
        {
         if(GML_SaveModelFile(m1, mirName))
            GML_Event(label + "_MIRROR_RESTORED_FROM_MAIN", StringFormat("v%I64d", m1.version));
        }
      return 0;
     }
   if(ok2)
     {
      m = m2;
      GML_SaveModelFile(m2, mainName);
      GML_Event(label + "_RESTORED_FROM_MIRROR", StringFormat("v%I64d main status=%d", m2.version, s1));
      return 0;
     }
   if(ok3)
     {
      m = m3;
      GML_SaveModelFile(m3, mainName);
      GML_SaveModelFile(m3, mirName);
      GML_Event(label + "_RESTORED_FROM_PREV", StringFormat("v%I64d main=%d mirror=%d", m3.version, s1, s2));
      return 0;
     }
   if(s1 == 1 && s2 == 1 && (prevName == "" || s3 == 1))
      return 1;
   return 2;
  }

//==================================================================
// DATASET (dataset.dat: append-only GMLObs bytes + uint CRC32)
//==================================================================
void GML_DatasetAddMemory(const GMLObs &o)
  {
   int n = ArraySize(g_ds);
   ArrayResize(g_ds, n + 1, 4096);
   g_ds[n] = o;
   GML_IdInsert(o.id);
  }

bool GML_ObsRecordSane(const GMLObs &o)
  {
   if(o.status != 1)
      return false;
   if(o.dir != 1 && o.dir != -1)
      return false;
   if(!MathIsValidNumber(o.netR) || !MathIsValidNumber(o.riskDist) || o.riskDist <= 0.0)
      return false;
   if(o.entryMsc <= 0 || o.exitMsc < o.entryMsc)
      return false;
   for(int j = 0; j < GML_NF; j++)
     {
      if(!MathIsValidNumber(o.f[j]))
         return false;
     }
   return true;
  }

void GML_DatasetLoad()
  {
   ArrayResize(g_ds, 0);
   ArrayResize(g_dsIds, 0);
   string path = g_folder + "dataset.dat";
   uchar buf[];
   int n = GML_ReadFileBytes(path, buf);
   if(n <= 0)
     {
      if(n == -2)
         GML_Event("FILE_ERROR", "cannot open dataset.dat");
      return;
     }
   int rs = (int)sizeof(GMLObs);
   int rec = rs + 4;
   uchar clean[];
   ArrayResize(clean, n);
   int cleanLen = 0;
   int pos = 0;
   bool bad = false;
   int dups = 0;
   while(pos + rec <= n)
     {
      uint crcStored = GML_GetUInt(buf, pos + rs);
      uint crcCalc = GML_Crc32(buf, pos, rs);
      if(crcStored != crcCalc)
        {
         bad = true;
         break;
        }
      GMLObs o;
      ZeroMemory(o);
      if(!CharArrayToStruct(o, buf, (uint)pos) || !GML_ObsRecordSane(o))
        {
         bad = true;
         break;
        }
      if(GML_IdContains(o.id))
        {
         dups++;
         GML_Event("OBS_DUPLICATE_SKIPPED", StringFormat("dataset id=%I64d", o.id));
        }
      else
        {
         GML_DatasetAddMemory(o);
         ArrayCopy(clean, buf, cleanLen, pos, rec);
         cleanLen += rec;
        }
      pos += rec;
     }
   if(pos < n)
      bad = true;
   if(bad || dups > 0)
     {
      ArrayResize(clean, cleanLen);
      bool ok = GML_AtomicWrite(path, clean);
      if(bad)
         GML_Event("DATASET_TRUNCATED", StringFormat("kept %d records, dropped %d bytes from offset %d, rewrite=%s",
                   ArraySize(g_ds), n - pos, pos, (ok ? "ok" : "failed")));
     }
  }

bool GML_DatasetAppend(const GMLObs &o)
  {
   int rs = (int)sizeof(GMLObs);
   uchar rec[];
   ArrayResize(rec, rs + 4);
   StructToCharArray(o, rec, 0);
   if(ArraySize(rec) != rs + 4)
      ArrayResize(rec, rs + 4);
   uint crc = GML_Crc32(rec, 0, rs);
   GML_PutUInt(rec, rs, crc);
   bool ok = false;
   if(g_folderReady)
     {
      int h = FileOpen(g_folder + "dataset.dat", FILE_READ | FILE_WRITE | FILE_BIN);
      if(h != INVALID_HANDLE)
        {
         FileSeek(h, 0, SEEK_END);
         uint w = FileWriteArray(h, rec, 0, rs + 4);
         FileClose(h);
         ok = ((int)w == rs + 4);
        }
     }
   if(!ok)
      GML_Event("FILE_ERROR", StringFormat("dataset append failed id=%I64d err=%d", o.id, GetLastError()));
   GML_DatasetAddMemory(o);
   return ok;
  }

//==================================================================
// MARKET DATA HELPERS
//==================================================================
long GML_TickMsc(const MqlTick &t)
  {
   if(t.time_msc > 0)
      return t.time_msc;
   return (long)t.time * 1000;
  }

// ATR(k) at bar i = SMA of True Range over i-k+1..i (needs j-1 >= 0)
double GML_ATR(const MqlRates &r[], const int i, const int k)
  {
   int n = ArraySize(r);
   if(k <= 0 || i < 0 || i >= n || i - k + 1 < 1)
      return 0.0;
   double sum = 0.0;
   for(int j = i - k + 1; j <= i; j++)
     {
      double hi = MathMax(r[j].high, r[j - 1].close);
      double lo = MathMin(r[j].low, r[j - 1].close);
      sum += hi - lo;
     }
   return GML_Div(sum, (double)k, 0.0);
  }

// trade sessions of the symbol (seconds of day) per weekday
void GML_InitSessions()
  {
   g_sessAny = false;
   for(int d = 0; d < 7; d++)
     {
      g_sessCnt[d] = 0;
      for(int k = 0; k < GML_MAX_SESS; k++)
        {
         datetime f = 0;
         datetime t = 0;
         if(!SymbolInfoSessionTrade(_Symbol, (ENUM_DAY_OF_WEEK)d, (uint)k, f, t))
            break;
         g_sessFrom[d * GML_MAX_SESS + k] = (int)((long)f);
         g_sessTo[d * GML_MAX_SESS + k] = (int)((long)t);
         g_sessCnt[d] = k + 1;
         g_sessAny = true;
        }
     }
  }

// tradable = bid>0, ask>bid, inside a trade session of the symbol
bool GML_IsTradableTick(const MqlTick &t)
  {
   if(t.bid <= 0.0 || t.ask <= t.bid)
      return false;
   if(!g_sessAny)
      return true;
   int d = GML_DayOfWeek(t.time);
   int cnt = g_sessCnt[d];
   if(cnt <= 0)
      return false;
   int sod = GML_SecOfDay(t.time);
   for(int k = 0; k < cnt; k++)
     {
      int f = g_sessFrom[d * GML_MAX_SESS + k];
      int e = g_sessTo[d * GML_MAX_SESS + k];
      if(e > f)
        {
         if(sod >= f && sod < e)
            return true;
        }
      else
        {
         if(sod >= f || sod < e)
            return true;
        }
     }
   return false;
  }

// money per 1.0 price unit per 1.0 lot (OrderCalcProfit, fallback tickValue/tickSize)
double GML_Vpu(const int dir, const double priceOpen, const double priceClose)
  {
   double dist = MathAbs(priceOpen - priceClose);
   double vpu = 0.0;
   if(dist > 0.0)
     {
      double prof = 0.0;
      ENUM_ORDER_TYPE ot = ORDER_TYPE_BUY;
      if(dir < 0)
         ot = ORDER_TYPE_SELL;
      if(OrderCalcProfit(ot, _Symbol, 1.0, priceOpen, priceClose, prof))
         vpu = GML_Div(MathAbs(prof), dist, 0.0);
     }
   if(vpu <= 0.0 || !MathIsValidNumber(vpu))
     {
      double tv = SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_VALUE);
      double ts = SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_SIZE);
      vpu = GML_Div(tv, ts, 0.0);
     }
   return vpu;
  }

double GML_CommissionDist(const double vpu)
  {
   return GML_Div(InpCommissionPerLot, vpu, 0.0);
  }

//==================================================================
// SIGNAL EVALUATION AT DECISION TIME D (spec 2.1-2.3) - live AND replay
//==================================================================
// D = open time of the bar following the signal bar. Uses only bars with
// open time <= D-300 (M5) and M15 bars closed at or before D.
bool GML_EvaluateSignalAt(const datetime D, const datetime lastSigLong, const datetime lastSigShort,
                          GMLCand &cand, string &reason)
  {
   ZeroMemory(cand);
   reason = "";
   long dl = (long)D;
   int nb = InpRangeBars + InpAtrLongPeriod + 40;
   MqlRates r5[];
   ResetLastError();
   int got = CopyRates(_Symbol, PERIOD_M5, (datetime)(dl - 300), nb, r5);
   if(got <= 0)
     {
      reason = StringFormat("Keine M5-Daten (Fehler %d)", GetLastError());
      return false;
     }
   int n = ArraySize(r5);
   if(got < n)
      n = got;
   while(n > 0 && (long)r5[n - 1].time + 300 > dl)
      n--;
   if(n <= 0)
     {
      reason = "Keine abgeschlossene M5-Kerze";
      return false;
     }
   if((long)r5[n - 1].time != dl - 300)
     {
      reason = "Signalkerze fehlt (Datenluecke)";
      return false;
     }
   int s = n - 1;
   int p = s - InpRangeBars - 1;
   int needBars = MathMax(InpAtrPeriod, InpAtrLongPeriod);
   if(p < needBars)
     {
      reason = StringFormat("Zu wenig M5-Historie (%d Kerzen)", n);
      return false;
     }
   double atrRef = GML_ATR(r5, p, InpAtrPeriod);
   double atrLong = GML_ATR(r5, p, InpAtrLongPeriod);
   if(atrRef <= 0.0 || atrLong <= 0.0)
     {
      reason = "ATR ist null";
      return false;
     }
   double rangeHigh = r5[s - InpRangeBars].high;
   double rangeLow = r5[s - InpRangeBars].low;
   for(int i = s - InpRangeBars; i <= s - 1; i++)
     {
      if(r5[i].high > rangeHigh)
         rangeHigh = r5[i].high;
      if(r5[i].low < rangeLow)
         rangeLow = r5[i].low;
     }
   double rangeW = rangeHigh - rangeLow;
   double o = r5[s].open;
   double h = r5[s].high;
   double l = r5[s].low;
   double c = r5[s].close;
   double barRange = h - l;
   if(barRange <= 0.0)
     {
      reason = "Signalkerze ohne Spanne";
      return false;
     }
   double body = MathAbs(c - o);
   // 1. range tight
   double rangeAtr = GML_Div(rangeW, atrRef, 0.0);
   if(rangeW > InpMaxRangeAtr * atrRef)
     {
      reason = StringFormat("Spanne zu breit: %.2f ATR > %.2f", rangeAtr, InpMaxRangeAtr);
      return false;
     }
   if(rangeW < InpMinRangeAtr * atrRef)
     {
      reason = StringFormat("Spanne zu eng: %.2f ATR < %.2f", rangeAtr, InpMinRangeAtr);
      return false;
     }
   // 2. breakout close
   int dir = 0;
   if(c > rangeHigh)
      dir = 1;
   else
      if(c < rangeLow)
         dir = -1;
   if(dir == 0)
     {
      reason = "Kein Ausbruch";
      return false;
     }
   // 3. distance to breakout level
   double brk = 0.0;
   if(dir > 0)
      brk = GML_Div(c - rangeHigh, atrRef, 0.0);
   else
      brk = GML_Div(rangeLow - c, atrRef, 0.0);
   if(brk < InpMinBreakAtr)
     {
      reason = StringFormat("Ausbruch zu knapp: %.2f ATR < %.2f", brk, InpMinBreakAtr);
      return false;
     }
   if(brk > InpMaxBreakAtr)
     {
      reason = StringFormat("Ausbruch zu weit: %.2f ATR > %.2f", brk, InpMaxBreakAtr);
      return false;
     }
   // 4. body
   if(dir > 0 && !(c > o))
     {
      reason = "Signalkerze nicht bullisch";
      return false;
     }
   if(dir < 0 && !(c < o))
     {
      reason = "Signalkerze nicht baerisch";
      return false;
     }
   if(body < InpMinBodyAtr * atrRef)
     {
      reason = StringFormat("Koerper zu klein: %.2f ATR < %.2f", GML_Div(body, atrRef, 0.0), InpMinBodyAtr);
      return false;
     }
   double bodyRatio = GML_Div(body, barRange, 0.0);
   if(bodyRatio < InpMinBodyRatio)
     {
      reason = StringFormat("Koerperanteil zu klein: %.2f < %.2f", bodyRatio, InpMinBodyRatio);
      return false;
     }
   // 5. close position
   double closePos = 0.0;
   if(dir > 0)
      closePos = GML_Div(c - l, barRange, 0.0);
   else
      closePos = GML_Div(h - c, barRange, 0.0);
   if(closePos < InpMinClosePos)
     {
      reason = StringFormat("Schlussposition zu schwach: %.2f < %.2f", closePos, InpMinClosePos);
      return false;
     }
   // 6. M15 trend (only closed M15 bars)
   int nb15 = InpEmaPeriod * 6 + 20;
   MqlRates r15[];
   ResetLastError();
   int got15 = CopyRates(_Symbol, PERIOD_M15, (datetime)(dl - 900), nb15, r15);
   if(got15 <= 0)
     {
      reason = StringFormat("Keine M15-Daten (Fehler %d)", GetLastError());
      return false;
     }
   int n15 = ArraySize(r15);
   if(got15 < n15)
      n15 = got15;
   while(n15 > 0 && (long)r15[n15 - 1].time + 900 > dl)
      n15--;
   if(n15 <= 0)
     {
      reason = "Keine abgeschlossene M15-Kerze";
      return false;
     }
   int q = n15 - 1;
   if(dl - ((long)r15[q].time + 900) >= 900)
     {
      reason = "M15-Daten nicht aktuell";
      return false;
     }
   if(q - InpEmaSlopeBars < InpEmaPeriod - 1 || q < InpAtrPeriod)
     {
      reason = StringFormat("Zu wenig M15-Historie (%d Kerzen)", n15);
      return false;
     }
   double seed = 0.0;
   for(int k = 0; k < InpEmaPeriod; k++)
      seed += r15[k].close;
   double ema = GML_Div(seed, (double)InpEmaPeriod, 0.0);
   double alpha = GML_Div(2.0, (double)(InpEmaPeriod + 1), 0.0);
   double emaPrev = ema;
   int kPrev = q - InpEmaSlopeBars;
   for(int i2 = InpEmaPeriod; i2 <= q; i2++)
     {
      ema = ema + alpha * (r15[i2].close - ema);
      if(i2 == kPrev)
         emaPrev = ema;
     }
   double atr15 = GML_ATR(r15, q, InpAtrPeriod);
   if(atr15 <= 0.0)
     {
      reason = "M15-ATR ist null";
      return false;
     }
   double slope = ema - emaPrev;
   double close15 = r15[q].close;
   bool trendOk = false;
   if(dir > 0)
      trendOk = (close15 > ema && slope > InpMinEmaSlopeAtr * atr15);
   else
      trendOk = (close15 < ema && -slope > InpMinEmaSlopeAtr * atr15);
   if(!trendOk)
     {
      reason = StringFormat("M15-Trend nicht bestaetigt (%s, Steigung %.2f ATR)", GML_DirName(dir), GML_Div(slope, atr15, 0.0));
      return false;
     }
   // 7. session hours of D
   int hourD = GML_SecOfDay(D) / 3600;
   if(hourD < InpSessionStartHour || hourD >= InpSessionEndHour)
     {
      reason = StringFormat("Ausserhalb der Signalzeit (Stunde %d)", hourD);
      return false;
     }
   // 8. one entry per breakout
   datetime oldest = r5[s - InpRangeBars].time;
   datetime lastSig = lastSigShort;
   if(dir > 0)
      lastSig = lastSigLong;
   if((long)oldest <= (long)lastSig)
     {
      reason = StringFormat("Ausbruch dieser Spanne bereits signalisiert (%s)", GML_DirName(dir));
      return false;
     }
   // candidate
   cand.dir = dir;
   cand.signalBar = r5[s].time;
   cand.decision = D;
   cand.o = o;
   cand.h = h;
   cand.l = l;
   cand.c = c;
   cand.rangeHigh = rangeHigh;
   cand.rangeLow = rangeLow;
   cand.rangeW = rangeW;
   cand.atrRef = atrRef;
   cand.atrLong = atrLong;
   cand.atr15 = atr15;
   cand.brk = brk;
   cand.body = body;
   cand.closePos = closePos;
   cand.emaSlope = GML_Div(slope, atr15, 0.0) * dir;
   // confirmed swing levels in [s-RangeBars, s-SwingStrength], most recent first
   int cnt = 0;
   for(int i3 = s - InpSwingStrength; i3 >= s - InpRangeBars; i3--)
     {
      bool isSwing = true;
      for(int k3 = 1; k3 <= InpSwingStrength; k3++)
        {
         if(i3 - k3 < 0 || i3 + k3 > s)
           {
            isSwing = false;
            break;
           }
         if(dir > 0)
           {
            if(!(r5[i3].low < r5[i3 - k3].low) || !(r5[i3].low <= r5[i3 + k3].low))
              {
               isSwing = false;
               break;
              }
           }
         else
           {
            if(!(r5[i3].high > r5[i3 - k3].high) || !(r5[i3].high >= r5[i3 + k3].high))
              {
               isSwing = false;
               break;
              }
           }
        }
      if(isSwing && cnt < GML_MAX_RANGE)
        {
         if(dir > 0)
            cand.lvl[cnt] = r5[i3].low;
         else
            cand.lvl[cnt] = r5[i3].high;
         cnt++;
        }
     }
   cand.nLevels = cnt;
   reason = StringFormat("Ausbruch %s (Spanne %.2f ATR, Abstand %.2f ATR)", GML_DirName(dir), rangeAtr, brk);
   return true;
  }

//==================================================================
// STRUCTURE STOP AND ENTRY CHECK (spec 2.4 / 2.5) - live AND replay
//==================================================================
bool GML_StructStop(const GMLCand &cand, const double refPrice, const double spread,
                    double &slOut, double &riskOut)
  {
   slOut = 0.0;
   riskOut = 0.0;
   double bufDist = InpStopBufferAtr * cand.atrRef;
   double minR = InpMinStopAtr * cand.atrRef;
   double maxR = InpMaxStopAtr * cand.atrRef;
   for(int k = 0; k <= cand.nLevels; k++)
     {
      double lvl = 0.0;
      if(k < cand.nLevels)
         lvl = cand.lvl[k];
      else
        {
         if(cand.dir > 0)
            lvl = cand.rangeLow;
         else
            lvl = cand.rangeHigh;
        }
      double sl = 0.0;
      double risk = 0.0;
      if(cand.dir > 0)
        {
         sl = GML_FloorTick(lvl - bufDist);
         risk = refPrice - sl;
        }
      else
        {
         sl = GML_CeilTick(lvl + bufDist + spread);
         risk = sl - refPrice;
        }
      if(risk >= minR - 1e-9 && risk <= maxR + 1e-9 && risk > 0.0)
        {
         slOut = sl;
         riskOut = risk;
         return true;
        }
     }
   return false;
  }

// fills id, timing and all features known before the stop
void GML_ObsFromCand(const GMLCand &cand, const MqlTick &t, const int source, GMLObs &obs)
  {
   ZeroMemory(obs);
   int dir = cand.dir;
   obs.id = (long)cand.signalBar * 10 + (dir > 0 ? 1 : 2);
   obs.source = source;
   obs.dir = dir;
   obs.status = 0;
   obs.exitReason = 0;
   obs.stage = 0;
   obs.executed = 0;
   obs.signalBar = cand.signalBar;
   obs.entryMsc = GML_TickMsc(t);
   obs.exitMsc = 0;
   obs.lastMsc = obs.entryMsc;
   obs.atrRef = cand.atrRef;
   obs.spreadEntry = t.ask - t.bid;
   if(dir > 0)
     {
      obs.entry = t.ask;
      obs.best = t.bid;
     }
   else
     {
      obs.entry = t.bid;
      obs.best = t.ask;
     }
   int mod = GML_SecOfDay(cand.decision) / 60;
   double ang = 2.0 * M_PI * (double)mod / 1440.0;
   obs.f[0] = GML_Div(cand.rangeW, cand.atrRef, 0.0);
   obs.f[1] = cand.brk;
   obs.f[2] = GML_Div(cand.body, cand.atrRef, 0.0);
   obs.f[3] = cand.closePos;
   obs.f[4] = cand.emaSlope;
   obs.f[5] = GML_Div(obs.spreadEntry, cand.atrRef, 0.0);
   obs.f[6] = 0.0;
   obs.f[7] = (double)dir;
   obs.f[8] = MathSin(ang);
   obs.f[9] = MathCos(ang);
   obs.f[10] = GML_Div(cand.atrRef, cand.atrLong, 0.0);
   obs.activeTake = 1;
   obs.frozenTake = 1;
  }

// Entry check at a tick at/after D. Returns GML_ENTRY_* code.
// VALID: obs holds the complete virtual trade (modeled fill incl. slippage).
// INVALID_*: obs holds the reference values for the journal row.
int GML_TryEntry(const GMLCand &cand, const MqlTick &t, const int source, GMLObs &obs, string &reason)
  {
   reason = "";
   GML_ObsFromCand(cand, t, source, obs);
   long delay = (long)t.time - (long)cand.decision;
   if(delay > (long)InpMaxEntryDelaySec)
     {
      reason = StringFormat("Verspaetet: erster handelbarer Tick nach %I64d s (max %d s)", delay, InpMaxEntryDelaySec);
      return GML_ENTRY_LATE;
     }
   if(delay < 0)
      return GML_ENTRY_WAIT;
   if(!GML_IsTradableTick(t))
      return GML_ENTRY_WAIT;
   int dir = cand.dir;
   double atr = cand.atrRef;
   double refPrice = t.bid;
   if(dir > 0)
      refPrice = t.ask;
   double spread = t.ask - t.bid;
   double chase = 0.0;
   if(dir > 0)
      chase = GML_Div(t.ask - cand.c, atr, 0.0);
   else
      chase = GML_Div(cand.c - t.bid, atr, 0.0);
   if(chase > InpMaxChaseAtr)
     {
      reason = StringFormat("Kurs zu weit gelaufen: %.2f ATR > %.2f", chase, InpMaxChaseAtr);
      return GML_ENTRY_CHASE;
     }
   if(spread > InpMaxSpreadAtr * atr || (InpMaxSpreadPrice > 0.0 && spread > InpMaxSpreadPrice))
     {
      reason = StringFormat("Spread zu hoch: %s (%.2f ATR)", GML_P(spread), GML_Div(spread, atr, 0.0));
      return GML_ENTRY_SPREAD;
     }
   double sl = 0.0;
   double risk = 0.0;
   if(!GML_StructStop(cand, refPrice, spread, sl, risk))
     {
      reason = "Kein Strukturstop im Bereich Min/Max-ATR";
      return GML_ENTRY_STOP;
     }
   // valid base signal: modeled fill
   if(dir > 0)
      obs.entry = refPrice + InpSlippagePrice;
   else
      obs.entry = refPrice - InpSlippagePrice;
   obs.sl0 = sl;
   obs.sl = sl;
   obs.riskDist = MathAbs(obs.entry - sl);
   double vpu = GML_Vpu(dir, refPrice, sl);
   obs.costDist = GML_CommissionDist(vpu) + InpSlippagePrice;
   obs.tp = 0.0;
   if((int)InpExitMode == (int)GML_EXIT_FIXED_TARGET)
      obs.tp = GML_RoundTick(obs.entry + dir * InpTargetR * obs.riskDist);
   obs.f[6] = GML_Div(obs.riskDist, atr, 0.0);
   reason = StringFormat("Gueltiges Basissignal %s, Stop %s (%.2f ATR)", GML_DirName(dir), GML_P(sl), obs.f[6]);
   return GML_ENTRY_VALID;
  }

string GML_EntryStatusName(const int code)
  {
   if(code == GML_ENTRY_LATE)
      return "INVALID_LATE";
   if(code == GML_ENTRY_CHASE)
      return "INVALID_CHASE";
   if(code == GML_ENTRY_SPREAD)
      return "INVALID_SPREAD";
   if(code == GML_ENTRY_STOP)
      return "INVALID_STOP";
   return "VALID";
  }

string GML_EntryReasonCode(const int code)
  {
   if(code == GML_ENTRY_LATE)
      return "LATE";
   if(code == GML_ENTRY_CHASE)
      return "LATE_CHASE";
   if(code == GML_ENTRY_SPREAD)
      return "SPREAD";
   if(code == GML_ENTRY_STOP)
      return "NO_STRUCT_STOP";
   return "VALID";
  }

//==================================================================
// SHARED PURE STOP FUNCTION (spec 5.1) - virtual AND real
//==================================================================
void GML_ComputeStop(const int dir, const double entry, const double riskDist,
                     const double costDist, const double atrRef, const int exitMode,
                     const double best,          // best bid(long)/ask(short) since entry
                     const double priceNow,      // bid(long)/ask(short)
                     const int stageIn,          // currently confirmed/applied stage
                     int &stageOut, double &slOut)
  {
   stageOut = stageIn;
   slOut = 0.0;
   if(riskDist <= 0.0 || (dir != 1 && dir != -1))
      return;
   double bestEff = best;
   if(dir > 0 && priceNow > bestEff)
      bestEff = priceNow;
   if(dir < 0 && priceNow < bestEff)
      bestEff = priceNow;
   double profitR = GML_Div((priceNow - entry) * dir, riskDist, 0.0);
   double bestR = GML_Div((bestEff - entry) * dir, riskDist, 0.0);
   double reachR = MathMax(profitR, bestR);
   int st = stageIn;
   if(st < 0)
      st = 0;
   if(reachR >= InpStage1R && st < 1)
      st = 1;
   if(reachR >= InpStage2R && st < 2)
      st = 2;
   if(reachR >= InpStage3R && st < 3)
      st = 3;
   if(exitMode == (int)GML_EXIT_FIXED_TARGET && st > 2)
      st = 2;
   stageOut = st;
   if(st <= 0)
      return;                      // stage 0: caller keeps the initial stop
   double stageStop = 0.0;
   if(st == 1)
      stageStop = entry + dir * (costDist + InpBreakEvenExtraPrice);
   else
      if(st == 2)
         stageStop = entry + dir * 1.0 * riskDist;
      else
         stageStop = entry + dir * 2.0 * riskDist;
   slOut = stageStop;
   if(st >= 3 && exitMode == (int)GML_EXIT_TREND_RUNNER && atrRef > 0.0)   // finding NUM-2: no trail without ATR
     {
      double trail = bestEff - dir * InpTrailAtrMult * atrRef;
      if(dir > 0)
         slOut = MathMax(stageStop, trail);
      else
         slOut = MathMin(stageStop, trail);
     }
  }

// true if 'a' is a better (more protective) stop than 'b' for direction dir
bool GML_StopBetter(const int dir, const double a, const double b)
  {
   if(dir > 0)
      return (a > b);
   return (a < b);
  }

//==================================================================
// OBSERVATION TICK UPDATE (spec 3.2) - live, catch-up AND replay
//==================================================================
int GML_ObsStopReason(const GMLObs &o)
  {
   if(o.stage <= 0)
      return GML_EXIT_REASON_SL_INITIAL;
   if(o.stage == 1)
      return GML_EXIT_REASON_SL_BREAKEVEN;
   if(o.stage == 2)
      return GML_EXIT_REASON_SL_LOCK1;
   double lock2 = GML_StopRound(o.dir, o.entry + o.dir * 2.0 * o.riskDist);
   double tol = g_tickSize * 0.5;
   if(tol <= 0.0)
      tol = g_point * 0.5;
   if((int)InpExitMode == (int)GML_EXIT_TREND_RUNNER && (o.sl - lock2) * o.dir > tol)
      return GML_EXIT_REASON_TRAIL;
   return GML_EXIT_REASON_SL_LOCK2;
  }

// returns true if the observation was closed by this tick
bool GML_ObsOnTick(GMLObs &o, const MqlTick &t)
  {
   if(o.status != 0)
      return false;
   long msc = GML_TickMsc(t);
   if(msc < o.lastMsc)
      return false;               // older tick: already processed
   if(t.bid <= 0.0 || t.ask <= 0.0 || t.ask < t.bid)
      return false;
   int dir = o.dir;
   double pxNow = t.bid;
   if(dir < 0)
      pxNow = t.ask;
   // 1. exit check with the stop/TP in force before this tick
   bool exitNow = false;
   double px = 0.0;
   int why = 0;
   if(dir > 0)
     {
      if(t.bid <= o.sl)
        {
         exitNow = true;
         px = t.bid - InpSlippagePrice;
         why = GML_ObsStopReason(o);
        }
      else
         if(o.tp > 0.0 && t.bid >= o.tp)
           {
            exitNow = true;
            px = t.bid;
            why = GML_EXIT_REASON_TP;
           }
     }
   else
     {
      if(t.ask >= o.sl)
        {
         exitNow = true;
         px = t.ask + InpSlippagePrice;
         why = GML_ObsStopReason(o);
        }
      else
         if(o.tp > 0.0 && t.ask <= o.tp)
           {
            exitNow = true;
            px = t.ask;
            why = GML_EXIT_REASON_TP;
           }
     }
   double curR = GML_Div((pxNow - o.entry) * dir, o.riskDist, 0.0);
   if(exitNow)
     {
      if(curR < o.maeR)
         o.maeR = curR;
      if(curR > o.mfeR)
         o.mfeR = curR;
      double commDist = o.costDist - InpSlippagePrice;
      if(commDist < 0.0)
         commDist = 0.0;
      o.exitPrice = px;
      o.exitMsc = msc;
      o.lastMsc = msc;
      o.exitReason = why;
      o.status = 1;
      o.grossR = GML_Div((px - o.entry) * dir, o.riskDist, 0.0);
      o.netR = GML_Div((px - o.entry) * dir - commDist, o.riskDist, 0.0);
      return true;
     }
   // 2. best / excursions
   if(dir > 0)
     {
      if(pxNow > o.best)
         o.best = pxNow;
     }
   else
     {
      if(pxNow < o.best)
         o.best = pxNow;
     }
   if(curR > o.mfeR)
      o.mfeR = curR;
   if(curR < o.maeR)
      o.maeR = curR;
   // 3. stage / stop (effective from the next tick)
   int st = 0;
   double slNew = 0.0;
   GML_ComputeStop(dir, o.entry, o.riskDist, o.costDist, o.atrRef, (int)InpExitMode,
                   o.best, pxNow, o.stage, st, slNew);
   if(st > 0)
     {
      slNew = GML_StopRound(dir, slNew);
      if(GML_StopBetter(dir, slNew, o.sl))
         o.sl = slNew;
     }
   if(st > o.stage)
      o.stage = st;
   // 4. progress marker
   o.lastMsc = msc;
   return false;
  }

//==================================================================
// POLICIES (spec 6.1 step 1)
//==================================================================
double GML_Predict(const GMLModel &m, const double &x[])
  {
   double p = m.intercept;
   for(int j = 0; j < GML_NF; j++)
     {
      double sd = m.sd[j];
      if(sd <= 0.0)
         sd = 1.0;
      p += m.w[j] * GML_Div(x[j] - m.mean[j], sd, 0.0);
     }
   return p;
  }

// fills activePred/activeTake and frozenPred/frozenTake regardless of the executed variant.
// In replay a model is only used if it already existed at decision time D.
void GML_ApplyPolicies(GMLObs &o, const datetime D, const bool replay)
  {
   o.activeVer = 0;
   o.activePred = 0.0;
   o.activeTake = 1;
   if(g_hasActive && (!replay || (long)g_mActive.trainedAt <= (long)D))
     {
      o.activeVer = g_mActive.version;
      o.activePred = GML_Predict(g_mActive, o.f);
      o.activeTake = (o.activePred >= InpModelThresholdR) ? 1 : 0;
     }
   o.frozenVer = 0;
   o.frozenPred = 0.0;
   o.frozenTake = 1;
   if(g_state.frozenTaken != 0 && g_hasFrozen && (!replay || (long)g_mFrozen.trainedAt <= (long)D))
     {
      o.frozenVer = g_mFrozen.version;
      o.frozenPred = GML_Predict(g_mFrozen, o.f);
      o.frozenTake = (o.frozenPred >= InpModelThresholdR) ? 1 : 0;
     }
  }

int GML_VariantTake(const GMLObs &o)
  {
   if((int)InpVariant == (int)GML_VAR_BASELINE)
      return 1;
   if((int)InpVariant == (int)GML_VAR_FROZEN)
      return o.frozenTake;
   return o.activeTake;
  }

// prediction relevant for the executed variant; has=false if the variant uses no model
double GML_VariantPred(const GMLObs &o, bool &has)
  {
   has = false;
   if((int)InpVariant == (int)GML_VAR_FROZEN && o.frozenVer > 0)
     {
      has = true;
      return o.frozenPred;
     }
   if((int)InpVariant == (int)GML_VAR_ADAPTIVE && o.activeVer > 0)
     {
      has = true;
      return o.activePred;
     }
   if(o.activeVer > 0)
     {
      has = true;
      return o.activePred;
     }
   return 0.0;
  }

//==================================================================
// JOURNAL ROWS (spec 10)
//==================================================================
string GML_FeatCsv(const GMLObs &o)
  {
   string s = "";
   for(int j = 0; j < GML_NF; j++)
      s = s + "," + GML_D(o.f[j], 6);
   return s;
  }

// signals.csv: one row per candidate that reached the entry check (valid or invalid)
void GML_JournalSignal(const datetime ts, const string status, const string reason,
                       const GMLObs &o, const double sl, const double lots, const bool valid)
  {
   string line = StringFormat("%I64d,%s,%s,%s,%s,%I64d", (long)ts, GML_TSS(ts), GML_DirName(o.dir),
                              status, GML_Clean(reason), o.id);
   if(valid)
      line = line + StringFormat(",%s,%I64d,%d,%s,%d", GML_D(o.activePred, 4), o.activeVer, o.activeTake,
                                 GML_D(o.frozenPred, 4), o.frozenTake);
   else
      line = line + ",0,0,0,0,0";
   line = line + StringFormat(",%s,%s,%s,%s,%s,%s", GML_P(o.entry), GML_P(sl), GML_D(o.riskDist, g_digits + 2),
                              GML_D(o.spreadEntry, g_digits + 1), GML_D(o.atrRef, g_digits + 2), GML_D(lots, 2));
   line = line + GML_FeatCsv(o);
   GML_CsvAppend("signals.csv", GML_HdrSignals(), line);
  }

// observations.csv: row at close
void GML_JournalObservation(const GMLObs &o)
  {
   string line = StringFormat("%I64d,%d,%d,%I64d,%I64d,%I64d", o.id, o.source, o.dir, (long)o.signalBar,
                              o.entryMsc / 1000, o.exitMsc / 1000);
   line = line + StringFormat(",%s,%s,%s,%s,%s,%s,%s,%s", GML_D(o.entry, g_digits + 2), GML_P(o.sl0), GML_P(o.tp),
                              GML_D(o.riskDist, g_digits + 2), GML_D(o.costDist, g_digits + 3),
                              GML_D(o.atrRef, g_digits + 2), GML_D(o.spreadEntry, g_digits + 1),
                              GML_D(o.exitPrice, g_digits + 2));
   line = line + StringFormat(",%s,%d,%s,%s,%s,%s", GML_ExitReasonName(o.exitReason), o.stage, GML_D(o.netR, 4),
                              GML_D(o.grossR, 4), GML_D(o.mfeR, 4), GML_D(o.maeR, 4));
   line = line + StringFormat(",%I64d,%s,%d,%I64d,%s,%d,%d,%I64d", o.activeVer, GML_D(o.activePred, 4), o.activeTake,
                              o.frozenVer, GML_D(o.frozenPred, 4), o.frozenTake, o.executed, (long)o.execTicket);
   line = line + GML_FeatCsv(o);
   GML_CsvAppend("observations.csv", GML_HdrObservations(), line);
  }

//==================================================================
// OBSERVATION LIFECYCLE
//==================================================================
// closed observation at index idx: dataset append, journal, execution link, training trigger
void GML_HandleObsClosed(const int idx, const bool replayMode)
  {
   GMLObs o;
   ZeroMemory(o);
   o = g_obs[idx];
   GML_ObsRemoveAt(idx);
   if(GML_IdContains(o.id))
     {
      GML_Event("OBS_DUPLICATE_SKIPPED", StringFormat("close of id=%I64d already in dataset", o.id));
     }
   else
     {
      GML_DatasetAppend(o);
      GML_JournalObservation(o);
     }
   if(InpVerboseLog)
      GML_Verbose(StringFormat("OBS_CLOSE id=%I64d src=%d %s netR=%.3f reason=%s", o.id, o.source,
                               GML_DirName(o.dir), o.netR, GML_ExitReasonName(o.exitReason)));
   GML_LinkExecOnObsClose(o);         // closed-wait records of this id (no-op if there are none)
   if(!replayMode)
     {
      GML_SaveState();
      GML_MaybeTrain();
     }
  }

// process one tick for open observations; syncFilter 1 = live-synced ones, 0 = not yet synced
void GML_ObsProcessTick(const MqlTick &t, const int syncFilter, const bool replayMode)
  {
   bool stageChanged = false;
   for(int i = ArraySize(g_obs) - 1; i >= 0; i--)
     {
      if(i >= ArraySize(g_obs))
         continue;
      if(g_obsSync[i] != syncFilter)
         continue;
      int oldStage = g_obs[i].stage;
      if(GML_ObsOnTick(g_obs[i], t))
         GML_HandleObsClosed(i, replayMode);
      else
         if(g_obs[i].stage != oldStage)
            stageChanged = true;
     }
   if(stageChanged && !replayMode)
      GML_SaveState();
  }

//==================================================================
// DAILY / WEEKLY REFERENCES AND LOCKS (spec 6.2)
//==================================================================
// Findings PERS-4 / BRK-3: broker history since 'from' - realized trading P/L of the account
// (buy/sell deals of all symbols) and the number of own entries (distinct positions opened by
// this EA on this symbol). Returns false if the history is not available.
bool GML_HistorySince(const datetime from, double &tradingPl, int &ownEntries)
  {
   tradingPl = 0.0;
   ownEntries = 0;
   if((long)from <= 0)
      return false;
   datetime to = (datetime)((long)TimeCurrent() + 86400);
   if(!HistorySelect(from, to))
      return false;
   long seen[];
   int ns = 0;
   int nd = HistoryDealsTotal();
   for(int k = 0; k < nd; k++)
     {
      ulong dt = HistoryDealGetTicket(k);
      if(dt == 0)
         continue;
      if((long)HistoryDealGetInteger(dt, DEAL_TIME) < (long)from)
         continue;
      long typ = HistoryDealGetInteger(dt, DEAL_TYPE);
      if(typ != (long)DEAL_TYPE_BUY && typ != (long)DEAL_TYPE_SELL)
         continue;
      tradingPl += HistoryDealGetDouble(dt, DEAL_PROFIT) + HistoryDealGetDouble(dt, DEAL_COMMISSION) +
                   HistoryDealGetDouble(dt, DEAL_SWAP) + HistoryDealGetDouble(dt, DEAL_FEE);
      if(HistoryDealGetInteger(dt, DEAL_ENTRY) != (long)DEAL_ENTRY_IN)
         continue;
      if(HistoryDealGetInteger(dt, DEAL_MAGIC) != InpMagic || HistoryDealGetString(dt, DEAL_SYMBOL) != _Symbol)
         continue;
      long pid = HistoryDealGetInteger(dt, DEAL_POSITION_ID);
      bool dup = false;
      for(int j = 0; j < ns; j++)
        {
         if(seen[j] == pid)
           {
            dup = true;
            break;
           }
        }
      if(dup)
         continue;
      ArrayResize(seen, ns + 1);
      seen[ns] = pid;
      ns++;
     }
   ownEntries = ns;
   return true;
  }

// the trade counter of the day never falls below the own entries in the broker history
void GML_SyncTradesToday()
  {
   if((long)g_state.dayStart <= 0)
      return;
   double pl = 0.0;
   int own = 0;
   if(!GML_HistorySince(g_state.dayStart, pl, own))
      return;
   if(own > g_state.tradesToday)
     {
      GML_Event("TRADES_TODAY_SYNC", StringFormat("trades today %d -> %d (broker history)", g_state.tradesToday, own));
      g_state.tradesToday = own;
      GML_SaveState();
     }
  }

// floating P/L of all positions of the account (equity = balance + credit + floating)
double GML_FloatingPl()
  {
   double f = 0.0;
   int total = PositionsTotal();
   for(int k = 0; k < total; k++)
     {
      ulong tk = PositionGetTicket(k);
      if(tk == 0)
         continue;
      f += PositionGetDouble(POSITION_PROFIT) + PositionGetDouble(POSITION_SWAP);
     }
   return f;
  }

// true if the account history holds a buy/sell deal on this symbol with time >= from and
// time_msc < beforeMsc. Deals on other symbols do not count: they can trade while this symbol is
// still closed (daily break, Monday open). Broker bookkeeping deals (swap by reopening, variation
// margin, split) do not count either: they are booked at the rollover/clearing time, also while
// this symbol is closed, and are no evidence that the symbol traded.
bool GML_DealSince(const datetime from, const long beforeMsc)
  {
   if((long)from <= 0)
      return false;
   if(!HistorySelect(from, (datetime)((long)TimeCurrent() + 86400)))
      return false;
   int nd = HistoryDealsTotal();
   for(int k = 0; k < nd; k++)
     {
      ulong dt = HistoryDealGetTicket(k);
      if(dt == 0)
         continue;
      long tm = HistoryDealGetInteger(dt, DEAL_TIME);
      long tmsc = HistoryDealGetInteger(dt, DEAL_TIME_MSC);
      if(tmsc <= 0)
         tmsc = tm * 1000;
      if(tm < (long)from || tmsc >= beforeMsc)
         continue;
      if(HistoryDealGetString(dt, DEAL_SYMBOL) != _Symbol)
         continue;
      long typ = HistoryDealGetInteger(dt, DEAL_TYPE);
      if(typ != (long)DEAL_TYPE_BUY && typ != (long)DEAL_TYPE_SELL)
         continue;
      long rsn = HistoryDealGetInteger(dt, DEAL_REASON);
      if(rsn == (long)DEAL_REASON_ROLLOVER || rsn == (long)DEAL_REASON_VMARGIN || rsn == (long)DEAL_REASON_SPLIT)
         continue;
      return true;
     }
   return false;
  }

// true if the trade sessions of this symbol (broker settings, known even while the local history is
// still stale) have trading time in [from, to). No sessions defined: true.
bool GML_SessionBetween(const datetime from, const datetime to)
  {
   long a = (long)from;
   long b = (long)to;
   if(b <= a)
      return false;
   if(!g_sessAny)
      return true;
   for(long day = a - (a % 86400); day < b; day += 86400)
     {
      int d = GML_DayOfWeek((datetime)day);
      for(int k = 0; k < g_sessCnt[d]; k++)
        {
         long f = day + g_sessFrom[d * GML_MAX_SESS + k];
         long e = day + g_sessTo[d * GML_MAX_SESS + k];
         if(e > f)
           {
            if(f < b && e > a)
               return true;
           }
         else
           {
            // session over midnight: [day, e) and [f, day + 86400)
            if((day < b && e > a) || (f < b && day + 86400 > a))
               return true;
           }
        }
     }
   return false;
  }

// true if this EA instance did not see the start of the period [ps, now): this symbol already traded
// in the period before this tick - M1 bars before the current minute, or deals on this symbol before
// the current tick (the M1 history can still be stale right after a terminal start: newest local bar
// older than ps). If this symbol had no tick in [ps, current minute) (its first tick of the period via
// CopyTicks; the session table decides only if the tick history is not available now), the current
// minute is its first
// trading minute of the period and only deals before this minute count: a fill on the session-open
// tick is already in the equity at the first tick, as for a running EA. The first minute of the
// period never counts as missed. Unknown (no bars yet) counts as missed.
// Stale history and no such deal still count as 'not missed', so a loss while the EA was offline
// that is only floating (position still open), on other symbols, or realized in the opening minute
// of the session is not added to the reference.
bool GML_PeriodMissed(const datetime ps, const datetime now, const long nowMsc)
  {
   long cur = (long)now - ((long)now % 60);
   if(cur - 1 < (long)ps)
      return false;                 // the current minute is the first minute of the period
   // whether this symbol already traded in the period before the current minute is decided by its
   // first real tick of the period (one tick, not the whole period), not by the session table (the
   // table can open earlier than the first real tick: 24h table, holiday or late open); the table only
   // if the tick history is not available now
   long beforeMsc = cur * 1000;
   MqlTick pt[];
   ResetLastError();
   int nt = CopyTicks(_Symbol, pt, COPY_TICKS_INFO, (ulong)((long)ps * 1000), 1);
   int te = GetLastError();
   if(nt > 0 && pt[0].time_msc < cur * 1000)
      beforeMsc = nowMsc;           // this symbol had a tick in the period before the current minute
   else if((nt <= 0 || te == GML_ERR_HISTORY_TIMEOUT) && GML_SessionBetween(ps, (datetime)cur))
      beforeMsc = nowMsc;           // tick history not available now: the session table decides
   if(GML_DealSince(ps, beforeMsc))
      return true;                  // this symbol traded in the period before this tick
   MqlRates pr[];
   int got = CopyRates(_Symbol, PERIOD_M1, (datetime)(cur - 1), 1, pr);
   if(got != 1)
      return true;
   return ((long)pr[0].time >= (long)ps);
  }

void GML_UpdatePeriods(const datetime now, const long nowMsc)
  {
   if((long)now <= 0)
      return;
   double eq = AccountInfoDouble(ACCOUNT_EQUITY);
   bool changed = false;
   datetime ds = GML_DayStart(now);
   datetime ws = GML_WeekStart(now);
   // First tick of this EA instance and the period started before it (EA not running, state
   // lost): the start equity is estimated as current equity minus floating P/L minus the realized
   // trading P/L since the period start (= balance + credit at the start; the floating P/L at the
   // period start is unknown and left out). The higher of estimate and current equity is used, so
   // losses while offline still count. A restart while the market is closed (weekend, daily break)
   // sees the first tick of the period and keeps the spec value: the equity at that tick.
   bool firstTick = (g_lastLiveMsc <= 0);
   if((long)ds != (long)g_state.dayStart)
     {
      double ref = eq;
      double pl = 0.0;
      int own = 0;
      bool hist = GML_HistorySince(ds, pl, own);
      if(hist && firstTick && GML_PeriodMissed(ds, now, nowMsc))
        {
         double est = eq - GML_FloatingPl() - pl;
         if(est > ref)
            ref = est;
        }
      g_state.dayStart = ds;
      g_state.dayStartEquity = ref;
      g_state.dayLocked = 0;
      g_state.tradesToday = 0;
      if(hist)
         g_state.tradesToday = own;
      changed = true;
      GML_Event("NEW_DAY", StringFormat("day=%s equity=%.2f reference=%.2f trades=%d", GML_TS(ds), eq, ref, g_state.tradesToday));
     }
   if((long)ws != (long)g_state.weekStart)
     {
      double refW = eq;
      double plW = 0.0;
      int ownW = 0;
      if(firstTick && GML_PeriodMissed(ws, now, nowMsc) && GML_HistorySince(ws, plW, ownW))
        {
         double estW = eq - GML_FloatingPl() - plW;
         if(estW > refW)
            refW = estW;
        }
      g_state.weekStart = ws;
      g_state.weekStartEquity = refW;
      g_state.weekLocked = 0;
      changed = true;
      GML_Event("NEW_WEEK", StringFormat("week=%s equity=%.2f reference=%.2f", GML_TS(ws), eq, refW));
     }
   if(g_state.dayLocked == 0 && g_state.dayStartEquity > 0.0)
     {
      double lossPct = GML_Div(g_state.dayStartEquity - eq, g_state.dayStartEquity, 0.0) * 100.0;
      if(lossPct >= InpMaxDailyLossPct)
        {
         g_state.dayLocked = 1;
         changed = true;
         GML_Event("LOCK_DAY", StringFormat("loss %.2f%% >= %.2f%% (start %.2f equity %.2f)", lossPct,
                                            InpMaxDailyLossPct, g_state.dayStartEquity, eq));
        }
     }
   if(g_state.weekLocked == 0 && g_state.weekStartEquity > 0.0)
     {
      double lossW = GML_Div(g_state.weekStartEquity - eq, g_state.weekStartEquity, 0.0) * 100.0;
      if(lossW >= InpMaxWeeklyLossPct)
        {
         g_state.weekLocked = 1;
         changed = true;
         GML_Event("LOCK_WEEK", StringFormat("loss %.2f%% >= %.2f%% (start %.2f equity %.2f)", lossW,
                                             InpMaxWeeklyLossPct, g_state.weekStartEquity, eq));
        }
     }
   if(changed)
      GML_SaveState();
  }

//==================================================================
// TRADE ENVIRONMENT CHECKS
//==================================================================
bool GML_TradingAllowed(const int dir, string &why)
  {
   why = "";
   if(TerminalInfoInteger(TERMINAL_TRADE_ALLOWED) == 0)
     {
      why = "Algo-Trading im Terminal deaktiviert";
      return false;
     }
   if(MQLInfoInteger(MQL_TRADE_ALLOWED) == 0)
     {
      why = "Algo-Trading fuer den EA nicht erlaubt";
      return false;
     }
   if(AccountInfoInteger(ACCOUNT_TRADE_ALLOWED) == 0)
     {
      why = "Handel auf dem Konto nicht erlaubt";
      return false;
     }
   if(AccountInfoInteger(ACCOUNT_TRADE_EXPERT) == 0)
     {
      why = "Expertenhandel auf dem Konto nicht erlaubt";
      return false;
     }
   long mode = SymbolInfoInteger(_Symbol, SYMBOL_TRADE_MODE);
   if(mode == (long)SYMBOL_TRADE_MODE_DISABLED || mode == (long)SYMBOL_TRADE_MODE_CLOSEONLY)
     {
      why = "Symbol: Handel deaktiviert oder nur Schliessen";
      return false;
     }
   if(mode == (long)SYMBOL_TRADE_MODE_LONGONLY && dir < 0)
     {
      why = "Symbol: nur Long erlaubt";
      return false;
     }
   if(mode == (long)SYMBOL_TRADE_MODE_SHORTONLY && dir > 0)
     {
      why = "Symbol: nur Short erlaubt";
      return false;
     }
   return true;
  }

// currently selected position belongs to this EA (magic AND symbol)
bool GML_SelectedIsOwn()
  {
   if(PositionGetString(POSITION_SYMBOL) != _Symbol)
      return false;
   return (PositionGetInteger(POSITION_MAGIC) == InpMagic);
  }

// counts positions on our symbol: own (magic) and foreign
void GML_CountSymbolPositions(int &own, int &foreign)
  {
   own = 0;
   foreign = 0;
   int total = PositionsTotal();
   for(int k = 0; k < total; k++)
     {
      ulong tk = PositionGetTicket(k);
      if(tk == 0)
         continue;
      if(PositionGetString(POSITION_SYMBOL) != _Symbol)
         continue;
      if(PositionGetInteger(POSITION_MAGIC) == InpMagic)
         own++;
      else
         foreign++;
     }
  }

ENUM_ORDER_TYPE_FILLING GML_Filling()
  {
   long fm = SymbolInfoInteger(_Symbol, SYMBOL_FILLING_MODE);
   if((fm & SYMBOL_FILLING_FOK) != 0)
      return ORDER_FILLING_FOK;
   if((fm & SYMBOL_FILLING_IOC) != 0)
      return ORDER_FILLING_IOC;
   return ORDER_FILLING_RETURN;
  }

ulong GML_DeviationPoints()
  {
   double d = GML_Div(InpMaxDeviationPrice, g_point, 0.0);
   if(d < 0.0)
      d = 0.0;
   return (ulong)MathRound(d);
  }

bool GML_RetcodeOk(const uint rc)
  {
   return (rc == TRADE_RETCODE_DONE || rc == TRADE_RETCODE_DONE_PARTIAL || rc == TRADE_RETCODE_PLACED);
  }

//==================================================================
// POSITION SIZING (spec 6.3)
//==================================================================
// returns "" if ok, else LOT_TOO_SMALL / NO_MARGIN
string GML_ComputeLots(const int dir, const double entryReq, const double slReq,
                       double &lots, double &vpu, string &why)
  {
   lots = 0.0;
   vpu = 0.0;
   why = "";
   double eq = AccountInfoDouble(ACCOUNT_EQUITY);
   double riskMoney = eq * InpRiskPercent / 100.0;
   double riskDist = MathAbs(entryReq - slReq);
   ENUM_ORDER_TYPE ot = ORDER_TYPE_BUY;
   if(dir < 0)
      ot = ORDER_TYPE_SELL;
   double lossPerLot = 0.0;
   double prof = 0.0;
   if(riskDist > 0.0 && OrderCalcProfit(ot, _Symbol, 1.0, entryReq, slReq, prof))
      lossPerLot = MathAbs(prof);
   if(lossPerLot > 0.0 && riskDist > 0.0)
      vpu = GML_Div(lossPerLot, riskDist, 0.0);
   else
     {
      double tv = SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_VALUE);
      double ts = SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_SIZE);
      vpu = GML_Div(tv, ts, 0.0);
      lossPerLot = vpu * riskDist;
     }
   // finding NUM-1: without a value per price unit the loss per lot is unknown - the size would
   // only be limited by the commission and the volume cap
   if(vpu <= 0.0 || !MathIsValidNumber(vpu) || lossPerLot <= 0.0 || !MathIsValidNumber(lossPerLot))
     {
      vpu = 0.0;
      why = "Wert je Preiseinheit unbekannt (OrderCalcProfit/TickValue)";
      return "NO_MARGIN";
     }
   double costPerLot = InpCommissionPerLot + InpSlippagePrice * vpu;
   double raw = GML_Div(riskMoney, lossPerLot + costPerLot, 0.0);
   double step = g_volStep;
   if(step <= 0.0)
      step = 0.01;
   double v = MathFloor(GML_Div(raw, step, 0.0) + 1e-9) * step;
   double cap = g_volMax;
   if(g_volLimit > 0.0 && (cap <= 0.0 || g_volLimit < cap))
      cap = g_volLimit;
   if(cap > 0.0 && v > cap)
      v = MathFloor(GML_Div(cap, step, 0.0) + 1e-9) * step;
   v = NormalizeDouble(v, GML_VolDigits());
   lots = v;
   if(v <= 0.0 || v < g_volMin - 1e-12)
     {
      why = StringFormat("Lot zu klein: %.4f < Min %.2f (Risiko %.2f, Verlust/Lot %.2f)", raw, g_volMin, riskMoney,
                         lossPerLot + costPerLot);
      return "LOT_TOO_SMALL";
     }
   double margin = 0.0;
   if(!OrderCalcMargin(ot, _Symbol, v, entryReq, margin))
     {
      why = StringFormat("Margin-Berechnung fehlgeschlagen (Fehler %d)", GetLastError());
      return "NO_MARGIN";
     }
   double freeM = AccountInfoDouble(ACCOUNT_MARGIN_FREE);
   if(margin > freeM)
     {
      why = StringFormat("Margin %.2f > frei %.2f", margin, freeM);
      return "NO_MARGIN";
     }
   return "";
  }

//==================================================================
// ORDER SENDING (spec 6.4)
//==================================================================
bool GML_SendMarket(const int dir, const double lots, const double price, const double sl, const double tp,
                    const long obsId, MqlTradeResult &res)
  {
   MqlTradeRequest req;
   ZeroMemory(req);
   ZeroMemory(res);
   req.action = TRADE_ACTION_DEAL;
   req.symbol = _Symbol;
   req.volume = lots;
   req.type = ORDER_TYPE_BUY;
   if(dir < 0)
      req.type = ORDER_TYPE_SELL;
   req.price = price;
   req.sl = sl;
   req.tp = tp;
   req.deviation = GML_DeviationPoints();
   req.magic = (ulong)InpMagic;
   req.comment = StringFormat("GML %I64d", obsId);
   req.type_filling = GML_Filling();
   ResetLastError();
   bool sent = OrderSend(req, res);
   if(!sent && res.retcode == 0)
      res.retcode = TRADE_RETCODE_ERROR;
   return GML_RetcodeOk(res.retcode);
  }

// send SLTP for a position; returns retcode (0 if not sent)
uint GML_SendSLTP(const ulong ticket, const double sl, const double tp)
  {
   MqlTradeRequest req;
   MqlTradeResult res;
   ZeroMemory(req);
   ZeroMemory(res);
   req.action = TRADE_ACTION_SLTP;
   req.position = ticket;
   req.symbol = _Symbol;
   req.sl = sl;
   req.tp = tp;
   req.magic = (ulong)InpMagic;
   ResetLastError();
   bool sent = OrderSend(req, res);
   if(!sent && res.retcode == 0)
      res.retcode = TRADE_RETCODE_ERROR;
   return res.retcode;
  }

// find our position after a successful market order
ulong GML_FindPositionAfterFill(const ulong orderTicket)
  {
   int total = PositionsTotal();
   for(int k = 0; k < total; k++)
     {
      ulong tk = PositionGetTicket(k);
      if(tk == 0)
         continue;
      if(!GML_SelectedIsOwn())
         continue;
      if(g_isNetting)
         return tk;
      if(PositionGetInteger(POSITION_IDENTIFIER) == (long)orderTicket || tk == orderTicket)
         return tk;
     }
   if(!g_isNetting && orderTicket > 0 && PositionSelectByTicket(orderTicket))
     {
      if(GML_SelectedIsOwn())
         return orderTicket;
     }
   return 0;
  }

// executes the market order for observation at index oi; returns decision code
string GML_Execute(const int oi, const MqlTick &t, double &lotsOut, string &why)
  {
   lotsOut = 0.0;
   why = "";
   int dir = g_obs[oi].dir;
   double entryReq = t.bid;
   if(dir > 0)
      entryReq = t.ask;
   double slReq = g_obs[oi].sl0;
   double lots = 0.0;
   double vpu = 0.0;
   string sz = GML_ComputeLots(dir, entryReq, slReq, lots, vpu, why);
   if(sz != "")
      return sz;
   double tp = 0.0;
   if((int)InpExitMode == (int)GML_EXIT_FIXED_TARGET)
      tp = GML_RoundTick(entryReq + dir * InpTargetR * MathAbs(entryReq - slReq));
   MqlTradeResult res;
   ZeroMemory(res);
   bool ok = GML_SendMarket(dir, lots, entryReq, slReq, tp, g_obs[oi].id, res);
   if(!ok && (res.retcode == TRADE_RETCODE_REQUOTE || res.retcode == TRADE_RETCODE_PRICE_CHANGED ||
              res.retcode == TRADE_RETCODE_PRICE_OFF))
     {
      // one retry with a fresh price if it is still within the allowed deviation
      MqlTick t2;
      ZeroMemory(t2);
      if(SymbolInfoTick(_Symbol, t2))
        {
         double p2 = t2.bid;
         if(dir > 0)
            p2 = t2.ask;
         if(p2 > 0.0 && MathAbs(p2 - entryReq) <= InpMaxDeviationPrice)
           {
            GML_Event("ORDER_RETRY", StringFormat("obs=%I64d retcode=%d new price %s", g_obs[oi].id, res.retcode, GML_P(p2)));
            entryReq = p2;
            if((int)InpExitMode == (int)GML_EXIT_FIXED_TARGET)
               tp = GML_RoundTick(entryReq + dir * InpTargetR * MathAbs(entryReq - slReq));
            ZeroMemory(res);
            ok = GML_SendMarket(dir, lots, entryReq, slReq, tp, g_obs[oi].id, res);
           }
        }
     }
   ulong posTicket = 0;
   if(ok)
      posTicket = GML_FindPositionAfterFill(res.order);
   else
     {
      // ambiguous outcomes: adopt a position that may have been opened anyway
      if(res.retcode == TRADE_RETCODE_TIMEOUT || res.retcode == TRADE_RETCODE_CONNECTION ||
         res.retcode == TRADE_RETCODE_ERROR)
        {
         int own = 0;
         int foreign = 0;
         GML_CountSymbolPositions(own, foreign);
         if(own > 0)
           {
            posTicket = GML_FindPositionAfterFill(res.order);
            if(posTicket > 0 && GML_PosFindTicket(posTicket) < 0)
              {
               GML_Event("ORDER_AMBIGUOUS_ADOPT", StringFormat("obs=%I64d retcode=%d ticket=%I64d", g_obs[oi].id, res.retcode, (long)posTicket));
               ok = true;
              }
            else
               posTicket = 0;
           }
        }
      if(!ok)
        {
         why = StringFormat("Order abgelehnt: retcode %d (%s)", res.retcode, res.comment);
         GML_Event("ORDER_FAILED", StringFormat("obs=%I64d retcode=%d lots=%.2f price=%s sl=%s comment=%s",
                                                g_obs[oi].id, res.retcode, lots, GML_P(entryReq), GML_P(slReq), res.comment));
         return StringFormat("ORDER_FAILED_%d", res.retcode);
        }
     }
   // build the position record from the broker position
   GMLPosRec p;
   ZeroMemory(p);
   p.obsId = g_obs[oi].id;
   p.dir = dir;
   p.entryRequested = entryReq;
   p.atrRef = g_obs[oi].atrRef;
   p.vpu = vpu;
   double slB = 0.0;
   double tpB = 0.0;
   if(posTicket > 0 && PositionSelectByTicket(posTicket))
     {
      p.ticket = posTicket;
      p.posId = PositionGetInteger(POSITION_IDENTIFIER);
      p.entry = PositionGetDouble(POSITION_PRICE_OPEN);
      p.lots = PositionGetDouble(POSITION_VOLUME);
      p.openTime = (datetime)PositionGetInteger(POSITION_TIME);
      slB = PositionGetDouble(POSITION_SL);
      tpB = PositionGetDouble(POSITION_TP);
     }
   else
     {
      p.ticket = res.order;
      p.posId = (long)res.order;
      p.entry = res.price;
      if(p.entry <= 0.0)
         p.entry = entryReq;
      p.lots = res.volume;
      if(p.lots <= 0.0)
         p.lots = lots;
      p.openTime = t.time;
      slB = slReq;
      tpB = tp;
      GML_Event("POS_NOT_FOUND_AFTER_FILL", StringFormat("obs=%I64d order=%I64d retcode=%d", p.obsId, (long)res.order, res.retcode));
     }
   p.sl0 = slReq;
   if(slB > 0.0)
      p.sl0 = slB;
   p.riskDist = MathAbs(p.entry - p.sl0);
   if(p.riskDist <= 0.0)
      p.riskDist = MathAbs(entryReq - slReq);
   p.costDist = GML_CommissionDist(vpu) + InpSlippagePrice;
   p.riskMoney = p.lots * p.riskDist * vpu;
   p.tp = tpB;
   p.slConfirmed = slB;
   p.slPending = slB;
   p.stageConfirmed = 0;
   p.stagePending = 0;
   p.reconstructed = 0;
   p.best = t.bid;
   if(dir < 0)
      p.best = t.ask;
   p.lastModifyMsc = 0;
   p.rejectCount = 0;
   p.emergencyClosed = 0;
   int pi = GML_PosAdd(p);
   g_state.tradesToday++;
   g_obs[oi].executed = 1;
   g_obs[oi].execTicket = p.ticket;
   lotsOut = p.lots;
   GML_Event("TRADE_OPEN", StringFormat("obs=%I64d ticket=%I64d %s lots=%.2f req=%s fill=%s sl=%s tp=%s risk=%.2f",
                                        p.obsId, (long)p.ticket, GML_DirName(dir), p.lots, GML_P(entryReq), GML_P(p.entry),
                                        GML_P(p.sl0), GML_P(p.tp), p.riskMoney));
   // fixed target: correct TP once if the fill differs from the requested price by >= 1 tick
   if((int)InpExitMode == (int)GML_EXIT_FIXED_TARGET && posTicket > 0)
     {
      double tpReal = GML_RoundTick(p.entry + dir * InpTargetR * p.riskDist);
      double tol = g_tickSize;
      if(tol <= 0.0)
         tol = g_point;
      if(MathAbs(p.entry - entryReq) >= tol - 1e-12 && MathAbs(tpReal - tpB) >= tol - 1e-12 && slB > 0.0)
        {
         uint rc = GML_SendSLTP(posTicket, slB, tpReal);
         if(GML_RetcodeOk(rc) && PositionSelectByTicket(posTicket))
           {
            g_pos[pi].tp = PositionGetDouble(POSITION_TP);
            GML_Event("TP_CORRECTED", StringFormat("ticket=%I64d tp %s -> %s", (long)posTicket, GML_P(tpB), GML_P(g_pos[pi].tp)));
           }
         else
            GML_Event("TP_CORRECT_REJECT", StringFormat("ticket=%I64d retcode=%d", (long)posTicket, rc));
        }
     }
   if(slB <= 0.0 && posTicket > 0)
      GML_EnsureStopLoss(pi, t);
   why = StringFormat("Einstieg %s %.2f Lot @ %s, SL %s", GML_DirName(dir), p.lots, GML_P(p.entry), GML_P(p.sl0));
   return "EXECUTED";
  }

// trading decision for a valid base signal (spec 6.1); returns the decision code
string GML_Decide(const int oi, const MqlTick &t, const datetime D, double &lotsOut, string &why)
  {
   lotsOut = 0.0;
   why = "";
   int dir = g_obs[oi].dir;
   // 1. policy
   if(GML_VariantTake(g_obs[oi]) == 0)
     {
      bool has = false;
      double pr = GML_VariantPred(g_obs[oi], has);
      why = StringFormat("Modell lehnt ab: erwartet %+.2fR < Schwelle %+.2fR", pr, InpModelThresholdR);
      return "MODEL_SKIP";
     }
   // 2. trading period
   if(InpTradeOnlyHoldout && (long)InpHoldoutStart > 0 && (long)D < (long)InpHoldoutStart)
     {
      why = StringFormat("Echte Trades erst ab Abschlusstest %s", GML_TS(InpHoldoutStart));
      return "NOT_TRADING_PERIOD";
     }
   // 3. locks
   if(g_state.dayLocked != 0)
     {
      why = "Tagesverlust-Sperre aktiv";
      return "LOCK_DAY";
     }
   if(g_state.weekLocked != 0)
     {
      why = "Wochenverlust-Sperre aktiv";
      return "LOCK_WEEK";
     }
   if(g_state.tradesToday >= InpMaxTradesPerDay)
     {
      why = StringFormat("Max. Trades heute erreicht (%d/%d)", g_state.tradesToday, InpMaxTradesPerDay);
      return "MAX_TRADES_DAY";
     }
   // 4. positions / permissions
   int own = 0;
   int foreign = 0;
   GML_CountSymbolPositions(own, foreign);
   if(own > 0 || GML_PosActiveCount() > 0)
     {
      why = "Eigene Position bereits offen";
      return "POSITION_OPEN";
     }
   if(g_isNetting && foreign > 0)
     {
      why = "Netting-Konto: fremde Position auf dem Symbol";
      return "FOREIGN_POSITION_NETTING";
     }
   string perm = "";
   if(!GML_TradingAllowed(dir, perm))
     {
      why = perm;
      return "TRADING_DISABLED";
     }
   // 5./6. sizing and order
   return GML_Execute(oi, t, lotsOut, why);
  }

string GML_DecisionText(const string code)
  {
   if(code == "EXECUTED")
      return "EINSTIEG";
   if(code == "MODEL_SKIP")
      return "AUSGELASSEN (Modell)";
   if(code == "NOT_TRADING_PERIOD")
      return "KEIN ECHTER TRADE (vor Abschlusstest)";
   if(code == "LOCK_DAY")
      return "GESPERRT (Tag)";
   if(code == "LOCK_WEEK")
      return "GESPERRT (Woche)";
   if(code == "MAX_TRADES_DAY")
      return "MAX. TRADES HEUTE";
   if(code == "POSITION_OPEN")
      return "POSITION OFFEN";
   if(code == "FOREIGN_POSITION_NETTING")
      return "FREMDE POSITION (Netting)";
   if(code == "TRADING_DISABLED")
      return "HANDEL DEAKTIVIERT";
   if(code == "LOT_TOO_SMALL")
      return "LOT ZU KLEIN";
   if(code == "NO_MARGIN")
      return "KEINE MARGIN";
   if(code == "REPLAY")
      return "REPLAY";
   if(StringFind(code, "ORDER_FAILED", 0) == 0)
      return "ORDER FEHLGESCHLAGEN";
   if(StringFind(code, "INVALID", 0) == 0)
      return "UNGUELTIG";
   return code;
  }

//==================================================================
// POSITION HISTORY AND CLOSE FINALIZATION (spec 5.3)
//==================================================================
bool GML_ReadPosHistory(const long posId, GMLPosHist &hh)
  {
   ZeroMemory(hh);
   if(posId <= 0)
      return false;
   if(!HistorySelectByPosition(posId))
      return false;
   int nd = HistoryDealsTotal();
   long lastOutMsc = -1;
   long firstInMsc = -1;
   double inVolPrice = 0.0;
   for(int k = 0; k < nd; k++)
     {
      ulong dt = HistoryDealGetTicket(k);
      if(dt == 0)
         continue;
      if(HistoryDealGetInteger(dt, DEAL_POSITION_ID) != posId)
         continue;
      hh.found = 1;
      long ent = HistoryDealGetInteger(dt, DEAL_ENTRY);
      double pr = HistoryDealGetDouble(dt, DEAL_PRICE);
      double vol = HistoryDealGetDouble(dt, DEAL_VOLUME);
      long tmsc = HistoryDealGetInteger(dt, DEAL_TIME_MSC);
      if(tmsc <= 0)
         tmsc = HistoryDealGetInteger(dt, DEAL_TIME) * 1000;
      hh.profit += HistoryDealGetDouble(dt, DEAL_PROFIT);
      hh.commission += HistoryDealGetDouble(dt, DEAL_COMMISSION);
      hh.swap += HistoryDealGetDouble(dt, DEAL_SWAP);
      hh.fee += HistoryDealGetDouble(dt, DEAL_FEE);
      if(ent == (long)DEAL_ENTRY_IN)
        {
         hh.inVolume += vol;
         inVolPrice += vol * pr;
         if(firstInMsc < 0 || tmsc < firstInMsc)
           {
            firstInMsc = tmsc;
            hh.openTime = (datetime)HistoryDealGetInteger(dt, DEAL_TIME);
           }
        }
      if(ent == (long)DEAL_ENTRY_OUT || ent == (long)DEAL_ENTRY_OUT_BY || ent == (long)DEAL_ENTRY_INOUT)
        {
         if(tmsc >= lastOutMsc)
           {
            lastOutMsc = tmsc;
            hh.exitPrice = pr;
            hh.closeTime = (datetime)HistoryDealGetInteger(dt, DEAL_TIME);
            hh.closeReason = (int)HistoryDealGetInteger(dt, DEAL_REASON);
           }
         hh.closed = 1;
        }
     }
   hh.inPrice = GML_Div(inVolPrice, hh.inVolume, 0.0);
   hh.net = hh.profit + hh.commission + hh.swap + hh.fee;
   return true;
  }

void GML_WriteExecRow(const GMLPosRec &p, const GMLPosHist &hh, const bool hasVirtual, const double virtualR)
  {
   double realR = GML_Div(hh.net, p.riskMoney, 0.0);
   string vr = "";
   string dr = "";
   if(hasVirtual)
     {
      vr = GML_D(virtualR, 4);
      dr = GML_D(realR - virtualR, 4);
      g_fillDevSum += realR - virtualR;
      g_fillDevCount++;
     }
   string reason = "UNKNOWN";
   if(hh.closed != 0)
      reason = GML_DealReasonName(hh.closeReason);
   long openTs = (long)p.openTime;
   if(hh.found != 0 && (long)hh.openTime > 0)
      openTs = (long)hh.openTime;
   double fill = p.entry;
   if(hh.inPrice > 0.0)
      fill = hh.inPrice;
   string line = StringFormat("%I64d,%I64d,%d,%s,%I64d,%I64d", p.obsId, (long)p.ticket, p.dir, GML_D(p.lots, 2),
                              openTs, (long)hh.closeTime);
   line = line + StringFormat(",%s,%s,%s,%s,%s,%s", GML_P(p.entryRequested), GML_P(fill), GML_P(p.sl0),
                              GML_D(p.riskDist, g_digits + 2), GML_D(p.riskMoney, 2), GML_P(hh.exitPrice));
   line = line + StringFormat(",%s,%s,%s,%s,%s,%s,%s,%s", GML_D(hh.profit, 2), GML_D(hh.commission, 2), GML_D(hh.swap, 2),
                              GML_D(hh.fee, 2), GML_D(hh.net, 2), GML_D(realR, 4), vr, dr);
   line = line + StringFormat(",%d,%s,%d", p.stageConfirmed, reason, p.reconstructed);
   GML_CsvAppend("executions.csv", GML_HdrExecutions(), line);
  }

// observation closed: write the pending execution row of an already closed position
void GML_LinkExecOnObsClose(const GMLObs &o)
  {
   for(int i = ArraySize(g_pos) - 1; i >= 0; i--)
     {
      if(g_pos[i].obsId != o.id || g_pos[i].stagePending != GML_POS_CLOSED_WAIT)
         continue;
      GMLPosHist hh;
      ZeroMemory(hh);
      GML_ReadPosHistory(g_pos[i].posId, hh);
      if(!GML_ExecRowExists(g_pos[i].obsId, g_pos[i].ticket))
         GML_WriteExecRow(g_pos[i], hh, true, o.netR);
      GML_PosRemoveAt(i);
     }
  }

// position closed at the broker: log, then write execution row or keep a pending link
void GML_FinalizePos(const int i, const GMLPosHist &hh, const string code)
  {
   GMLPosRec p;
   ZeroMemory(p);
   p = g_pos[i];
   double realR = GML_Div(hh.net, p.riskMoney, 0.0);
   string reason = "UNKNOWN";
   if(hh.closed != 0)
      reason = GML_DealReasonName(hh.closeReason);
   GML_Event(code, StringFormat("ticket=%I64d obs=%I64d %s exit=%s net=%.2f realR=%.3f reason=%s stage=%d",
                                (long)p.ticket, p.obsId, GML_DirName(p.dir), GML_P(hh.exitPrice), hh.net, realR,
                                reason, p.stageConfirmed));
   GML_MissClear(p.ticket);
   int oi = -1;
   if(p.obsId != 0)
      oi = GML_ObsFindOpen(p.obsId);
   if(oi >= 0)
     {
      g_pos[i].stagePending = GML_POS_CLOSED_WAIT;     // row is written when the observation closes
      GML_SaveState();
      return;
     }
   int di = -1;
   if(p.obsId != 0)
      di = GML_DsFind(p.obsId);
   double vr = 0.0;
   if(di >= 0)
      vr = g_ds[di].netR;
   // finding PERS-5: a restart between the row and the state save must not write the row twice
   if(!GML_ExecRowExists(p.obsId, p.ticket))
      GML_WriteExecRow(p, hh, (di >= 0), vr);
   GML_PosRemoveAt(i);
   GML_SaveState();
  }

void GML_OnPositionGone(const int i, const MqlTick &t)
  {
   ulong tk = g_pos[i].ticket;
   GMLPosHist hh;
   ZeroMemory(hh);
   bool okH = GML_ReadPosHistory(g_pos[i].posId, hh);
   if(okH && hh.closed != 0)
     {
      GML_FinalizePos(i, hh, "TRADE_CLOSE");
      return;
     }
   long msc = GML_TickMsc(t);
   long first = GML_MissGet(tk);
   if(first == 0)
     {
      GML_MissSet(tk, msc);
      return;
     }
   if(msc - first >= GML_HIST_WAIT_MS)
      GML_FinalizePos(i, hh, "POS_LOST");
  }

//==================================================================
// MARKET CLOSE AND STOP SAFETY (spec 5.2 steps 4-6)
//==================================================================
bool GML_ClosePosition(const int i, const MqlTick &t, const string code)
  {
   long msc = GML_TickMsc(t);
   if(g_pos[i].lastModifyMsc > 0 && msc - g_pos[i].lastModifyMsc < (long)InpModifyMinIntervalMs &&
      g_pos[i].emergencyClosed != 0)
      return false;
   if(!PositionSelectByTicket(g_pos[i].ticket))
      return false;
   double vol = PositionGetDouble(POSITION_VOLUME);
   // finding BRK-2 (netting): a foreign order may have been merged into this position after the
   // entry. The broker SL is position-level and already protects the merged volume, so the safety
   // close follows the SL semantics and closes the position; a partial close would leave a remainder
   // with this EA's magic that the next scan would adopt and close again. Logged for transparency.
   string volNote = "";
   if(g_pos[i].lots > 0.0 && MathAbs(vol - g_pos[i].lots) > 1e-9)
      volNote = StringFormat(" (FOREIGN_MERGE: position volume %.2f, own %.2f)", vol, g_pos[i].lots);
   int dir = g_pos[i].dir;
   MqlTradeRequest req;
   MqlTradeResult res;
   ZeroMemory(req);
   ZeroMemory(res);
   req.action = TRADE_ACTION_DEAL;
   req.position = g_pos[i].ticket;
   req.symbol = _Symbol;
   req.volume = vol;
   req.type = ORDER_TYPE_SELL;
   req.price = t.bid;
   if(dir < 0)
     {
      req.type = ORDER_TYPE_BUY;
      req.price = t.ask;
     }
   req.deviation = GML_DeviationPoints();
   req.magic = (ulong)InpMagic;
   req.comment = "GML close";
   req.type_filling = GML_Filling();
   ResetLastError();
   bool sent = OrderSend(req, res);
   if(!sent && res.retcode == 0)
      res.retcode = TRADE_RETCODE_ERROR;
   g_pos[i].lastModifyMsc = msc;
   g_pos[i].emergencyClosed = 1;
   bool ok = GML_RetcodeOk(res.retcode);
   GML_Event(code, StringFormat("ticket=%I64d %s price=%s slPending=%s slConfirmed=%s stage %d/%d retcode=%d%s%s",
                                (long)g_pos[i].ticket, GML_DirName(dir), GML_P(req.price), GML_P(g_pos[i].slPending),
                                GML_P(g_pos[i].slConfirmed), g_pos[i].stageConfirmed, g_pos[i].stagePending,
                                res.retcode, (ok ? "" : " FAILED"), volNote));
   GML_SaveState();
   return ok;
  }

double GML_MinStopDist()
  {
   long stopsL = SymbolInfoInteger(_Symbol, SYMBOL_TRADE_STOPS_LEVEL);
   long freezeL = SymbolInfoInteger(_Symbol, SYMBOL_TRADE_FREEZE_LEVEL);
   long lv = stopsL;
   if(freezeL > lv)
      lv = freezeL;
   double tick = g_tickSize;
   if(tick <= 0.0)
      tick = g_point;
   return (double)lv * g_point + tick;
  }

// Fixed target (finding BRK-1): TP the broker position should carry, entry + dir*InpTargetR*riskDist
// from the real fill. Returns 0 if nothing is to be changed: other exit mode, TP already right, or a TP
// that is neither missing nor the one the EA requested at entry (a manual TP is kept).
double GML_TpWanted(const int i, const double tpB)
  {
   if((int)InpExitMode != (int)GML_EXIT_FIXED_TARGET || g_pos[i].riskDist <= 0.0 || g_pos[i].entry <= 0.0)
      return 0.0;
   double tick = g_tickSize;
   if(tick <= 0.0)
      tick = g_point;
   int dir = g_pos[i].dir;
   double tpWant = GML_RoundTick(g_pos[i].entry + dir * InpTargetR * g_pos[i].riskDist);
   if(tpWant <= 0.0)
      return 0.0;
   if(tpB > 0.0 && MathAbs(tpB - tpWant) < tick * 0.5)
      return 0.0;
   if(g_pos[i].reconstructed != 0)
     {
      // restored without state: 1R may be inferred from a moved SL - only a missing TP is set,
      // and only if the reconstructed risk distance is a plausible initial stop
      if(tpB > 0.0 || g_pos[i].atrRef <= 0.0 || g_pos[i].riskDist < InpMinStopAtr * g_pos[i].atrRef - tick)
         return 0.0;
      return tpWant;
     }
   if(tpB > 0.0)
     {
      double er = g_pos[i].entryRequested;
      if(er <= 0.0 || g_pos[i].sl0 <= 0.0)
         return 0.0;
      double tpReq = GML_RoundTick(er + dir * InpTargetR * MathAbs(er - g_pos[i].sl0));
      if(MathAbs(tpB - tpReq) >= tick * 0.5)
         return 0.0;
     }
   return tpWant;
  }

// true if a TP at 'tp' may be placed now (stops level / freeze level from the current price)
bool GML_TpPlaceable(const int dir, const double tp, const MqlTick &t)
  {
   double minDist = GML_MinStopDist();
   if(dir > 0)
      return (tp >= t.bid + minDist);
   return (tp <= t.ask - minDist);
  }

// true if the broker refuses any modification now: SL or TP inside the freeze level
bool GML_PosFrozen(const int dir, const MqlTick &t, const double slB, const double tpB)
  {
   long freezeL = SymbolInfoInteger(_Symbol, SYMBOL_TRADE_FREEZE_LEVEL);
   double freezeDist = (double)freezeL * g_point;
   if(freezeDist <= 0.0)
      return false;
   if(dir > 0)
      return ((slB > 0.0 && t.bid - slB <= freezeDist) || (tpB > 0.0 && tpB - t.bid <= freezeDist));
   return ((slB > 0.0 && slB - t.ask <= freezeDist) || (tpB > 0.0 && t.ask - tpB <= freezeDist));
  }

// Fixed target: keep the broker TP at the target from the real fill until the broker confirms it.
// Returns false if the position was closed (TP level already passed) and must not be managed further.
bool GML_MaintainTp(const int i, const MqlTick &t, const double slB, double &tpB)
  {
   double tpWant = GML_TpWanted(i, tpB);
   if(tpWant <= 0.0)
      return true;
   int dir = g_pos[i].dir;
   bool hit = false;
   if(dir > 0)
      hit = (t.bid >= tpWant);
   else
      hit = (t.ask <= tpWant);
   if(hit)
     {
      GML_ClosePosition(i, t, "TP_REACHED_CLOSE");
      return false;
     }
   long msc = GML_TickMsc(t);
   bool throttled = (g_pos[i].lastModifyMsc > 0 && msc - g_pos[i].lastModifyMsc < (long)InpModifyMinIntervalMs);
   if(throttled || !GML_TpPlaceable(dir, tpWant, t) || GML_PosFrozen(dir, t, slB, tpB))
      return true;                  // retry at a later tick
   g_pos[i].lastModifyMsc = msc;
   uint rc = GML_SendSLTP(g_pos[i].ticket, slB, tpWant);
   if(GML_RetcodeOk(rc) && PositionSelectByTicket(g_pos[i].ticket))
     {
      double tpNew = PositionGetDouble(POSITION_TP);
      GML_Event("TP_CORRECTED", StringFormat("ticket=%I64d tp %s -> %s (target %s) retcode=%d", (long)g_pos[i].ticket,
                                             GML_P(tpB), GML_P(tpNew), GML_P(tpWant), rc));
      tpB = tpNew;
      g_pos[i].tp = tpNew;
      GML_SaveState();
     }
   else
     {
      g_pos[i].rejectCount++;
      GML_Event("TP_CORRECT_REJECT", StringFormat("ticket=%I64d tp %s -> %s retcode=%d rejects=%d", (long)g_pos[i].ticket,
                                                  GML_P(tpB), GML_P(tpWant), rc, g_pos[i].rejectCount));
     }
   return true;
  }

// broker position without SL: set sl0 immediately; close if price is already beyond sl0
void GML_EnsureStopLoss(const int i, const MqlTick &t)
  {
   if(!PositionSelectByTicket(g_pos[i].ticket))
      return;
   int dir = g_pos[i].dir;
   double sl0 = g_pos[i].sl0;
   double tpB = PositionGetDouble(POSITION_TP);
   double tpW = GML_TpWanted(i, tpB);
   if(tpW > 0.0 && GML_TpPlaceable(dir, tpW, t))
      tpB = tpW;                    // fixed target from the real fill travels with the missing SL
   long msc = GML_TickMsc(t);
   bool beyond = false;
   if(dir > 0)
      beyond = (t.bid <= sl0);
   else
      beyond = (t.ask >= sl0);
   if(beyond || sl0 <= 0.0)
     {
      GML_ClosePosition(i, t, "SL_MISSING_CLOSE");
      return;
     }
   if(g_pos[i].lastModifyMsc > 0 && msc - g_pos[i].lastModifyMsc < (long)InpModifyMinIntervalMs)
      return;
   double minDist = GML_MinStopDist();
   bool allowed = false;
   if(dir > 0)
      allowed = (sl0 <= t.bid - minDist);
   else
      allowed = (sl0 >= t.ask + minDist);
   if(!allowed)
      return;                       // too close: wait; close happens when price crosses sl0
   g_pos[i].lastModifyMsc = msc;
   uint rc = GML_SendSLTP(g_pos[i].ticket, sl0, tpB);
   if(GML_RetcodeOk(rc))
     {
      double slNew = sl0;
      if(PositionSelectByTicket(g_pos[i].ticket))
         slNew = PositionGetDouble(POSITION_SL);
      g_pos[i].slConfirmed = slNew;
      g_pos[i].slPending = slNew;
      if(PositionSelectByTicket(g_pos[i].ticket))
         g_pos[i].tp = PositionGetDouble(POSITION_TP);
      GML_Event("SL_MISSING_SET", StringFormat("ticket=%I64d sl=%s retcode=%d", (long)g_pos[i].ticket, GML_P(slNew), rc));
      GML_SaveState();
     }
   else
     {
      g_pos[i].rejectCount++;
      GML_Event("SL_MODIFY_REJECT", StringFormat("ticket=%I64d missing SL, sl0=%s retcode=%d", (long)g_pos[i].ticket, GML_P(sl0), rc));
     }
  }

//==================================================================
// LIVE POSITION MANAGEMENT ON EVERY TICK (spec 5.2)
//==================================================================
void GML_ManageOne(const int i, const MqlTick &t)
  {
   if(t.bid <= 0.0 || t.ask <= 0.0 || t.ask < t.bid)
      return;
   int dir = g_pos[i].dir;
   long msc = GML_TickMsc(t);
   double tick = g_tickSize;
   if(tick <= 0.0)
      tick = g_point;
   double pxNow = t.bid;
   if(dir < 0)
      pxNow = t.ask;
   double slB = PositionGetDouble(POSITION_SL);
   double tpB = PositionGetDouble(POSITION_TP);
   // pending market close (emergency / safety) -> retry throttled
   if(g_pos[i].emergencyClosed != 0)
     {
      GML_ClosePosition(i, t, "CLOSE_RETRY");
      return;
     }
   // best price since entry
   if(GML_StopBetter(dir, pxNow, g_pos[i].best))
      g_pos[i].best = pxNow;
   // follow the broker SL/TP (manual changes, restored state)
   if(slB > 0.0 && MathAbs(slB - g_pos[i].slConfirmed) > tick * 0.5)
      g_pos[i].slConfirmed = slB;
   g_pos[i].tp = tpB;
   // step 5: missing SL safety
   if(slB <= 0.0)
     {
      GML_EnsureStopLoss(i, t);
      return;
     }
   // fixed target: TP from the real fill (also after a rejected correction at entry)
   if(!GML_MaintainTp(i, t, slB, tpB))
      return;
   // finding NUM-2: a position without reference ATR (restored / reconstructed) gets the current ATR
   if(g_pos[i].atrRef <= 0.0)
     {
      double a = GML_CurrentAtr();
      if(a > 0.0)
        {
         g_pos[i].atrRef = a;
         GML_Event("POS_ATR_REFRESHED", StringFormat("ticket=%I64d atrRef=%s", (long)g_pos[i].ticket, GML_P(a)));
         GML_SaveState();
        }
     }
   // step 2: target stop via the shared function
   int st = 0;
   double slT = 0.0;
   GML_ComputeStop(dir, g_pos[i].entry, g_pos[i].riskDist, g_pos[i].costDist, g_pos[i].atrRef, (int)InpExitMode,
                   g_pos[i].best, pxNow, g_pos[i].stageConfirmed, st, slT);
   double target = slB;
   double stageTarget = 0.0;
   if(st > 0)
     {
      stageTarget = GML_StopRound(dir, slT);
      if(GML_StopBetter(dir, stageTarget, target))
         target = stageTarget;
     }
   bool dirty = false;
   if(st > g_pos[i].stageConfirmed)
     {
      if(!GML_StopBetter(dir, stageTarget, slB))
        {
         // broker SL already protects this stage
         g_pos[i].stageConfirmed = st;
         g_pos[i].stagePending = st;
         g_pos[i].slPending = slB;
         dirty = true;
         GML_Event("SL_STAGE_CONFIRMED", StringFormat("ticket=%I64d stage %d already protected by SL %s",
                                                      (long)g_pos[i].ticket, st, GML_P(slB)));
        }
      else
        {
         g_pos[i].stagePending = st;
         g_pos[i].slPending = stageTarget;
        }
     }
   else
     {
      g_pos[i].stagePending = g_pos[i].stageConfirmed;
      g_pos[i].slPending = target;
     }
   // step 4: emergency close when a reached but unconfirmed stage stop is crossed
   if(InpEmergencyClose && g_pos[i].stagePending > g_pos[i].stageConfirmed)
     {
      bool through = false;
      if(dir > 0)
         through = (t.bid <= g_pos[i].slPending);
      else
         through = (t.ask >= g_pos[i].slPending);
      if(through)
        {
         GML_ClosePosition(i, t, "EMERGENCY_CLOSE");
         return;
        }
     }
   // step 3: improve the broker SL (never on the wrong side of the price)
   if(GML_StopBetter(dir, target, slB) && MathAbs(target - slB) >= tick - 1e-12)
     {
      long freezeL = SymbolInfoInteger(_Symbol, SYMBOL_TRADE_FREEZE_LEVEL);
      double freezeDist = (double)freezeL * g_point;
      bool frozen = false;
      if(freezeDist > 0.0)
        {
         if(dir > 0)
           {
            if(t.bid - slB <= freezeDist)
               frozen = true;
            if(tpB > 0.0 && tpB - t.bid <= freezeDist)
               frozen = true;
           }
         else
           {
            if(slB - t.ask <= freezeDist)
               frozen = true;
            if(tpB > 0.0 && t.ask - tpB <= freezeDist)
               frozen = true;
           }
        }
      if(!frozen)
        {
         double minDist = GML_MinStopDist();
         double allowedLvl = 0.0;
         if(dir > 0)
            allowedLvl = GML_FloorTick(t.bid - minDist);
         else
            allowedLvl = GML_CeilTick(t.ask + minDist);
         double sendSl = target;
         bool full = true;
         if(GML_StopBetter(dir, target, allowedLvl))
           {
            sendSl = allowedLvl;            // partial protection, stage not confirmed
            full = false;
           }
         bool throttled = (g_pos[i].lastModifyMsc > 0 && msc - g_pos[i].lastModifyMsc < (long)InpModifyMinIntervalMs);
         if(GML_StopBetter(dir, sendSl, slB) && MathAbs(sendSl - slB) >= tick - 1e-12 && !throttled)
           {
            g_pos[i].lastModifyMsc = msc;
            uint rc = GML_SendSLTP(g_pos[i].ticket, sendSl, tpB);
            if(GML_RetcodeOk(rc))
              {
               double slNew = sendSl;
               if(PositionSelectByTicket(g_pos[i].ticket))
                  slNew = PositionGetDouble(POSITION_SL);
               g_pos[i].slConfirmed = slNew;
               int oldStage = g_pos[i].stageConfirmed;
               bool reached = !GML_StopBetter(dir, target, slNew + 0.0) || MathAbs(target - slNew) < tick * 0.5;
               if(full && reached && st > g_pos[i].stageConfirmed)
                  g_pos[i].stageConfirmed = st;
               if(g_pos[i].stageConfirmed >= g_pos[i].stagePending)
                 {
                  g_pos[i].stagePending = g_pos[i].stageConfirmed;
                  g_pos[i].slPending = slNew;
                 }
               GML_Event("SL_MODIFY_OK", StringFormat("ticket=%I64d sl %s -> %s target %s stage %d->%d%s retcode=%d",
                                                      (long)g_pos[i].ticket, GML_P(slB), GML_P(slNew), GML_P(target),
                                                      oldStage, g_pos[i].stageConfirmed, (full ? "" : " (partial)"), rc));
               if(g_pos[i].stageConfirmed != oldStage)
                  dirty = true;
              }
            else
              {
               g_pos[i].rejectCount++;
               GML_Event("SL_MODIFY_REJECT", StringFormat("ticket=%I64d sl %s -> %s stage %d pending %d retcode=%d rejects=%d",
                                                          (long)g_pos[i].ticket, GML_P(slB), GML_P(sendSl),
                                                          g_pos[i].stageConfirmed, g_pos[i].stagePending, rc,
                                                          g_pos[i].rejectCount));
              }
           }
        }
      else
         if(InpVerboseLog)
            GML_Verbose(StringFormat("SL frozen ticket=%I64d", (long)g_pos[i].ticket));
     }
   if(dirty)
      GML_SaveState();
  }

void GML_ManagePositions(const MqlTick &t)
  {
   for(int i = ArraySize(g_pos) - 1; i >= 0; i--)
     {
      if(i >= ArraySize(g_pos))
         continue;
      if(g_pos[i].stagePending == GML_POS_CLOSED_WAIT)
         continue;
      if(!PositionSelectByTicket(g_pos[i].ticket))
        {
         GML_OnPositionGone(i, t);
         continue;
        }
      if(ArraySize(g_missTicket) > 0)
         GML_MissClear(g_pos[i].ticket);
      GML_ManageOne(i, t);
     }
  }

//==================================================================
// POSITION RECONSTRUCTION / RECONCILIATION (spec 9)
//==================================================================
long GML_ParseObsId(const string cmt)
  {
   if(StringFind(cmt, "GML ", 0) != 0)
      return 0;
   string rest = StringSubstr(cmt, 4);
   long v = StringToInteger(rest);
   if(v <= 10)
      return 0;
   long dcode = v % 10;
   if(dcode != 1 && dcode != 2)
      return 0;
   return v;
  }

double GML_CurrentAtr()
  {
   MqlRates r[];
   int got = CopyRates(_Symbol, PERIOD_M5, 1, InpAtrPeriod + 1, r);
   if(got <= InpAtrPeriod)
      return 0.0;
   return GML_ATR(r, ArraySize(r) - 1, InpAtrPeriod);
  }

int GML_InferStage(const int dir, const double entry, const double riskDist, const double costDist, const double sl)
  {
   if(sl <= 0.0 || riskDist <= 0.0)
      return 0;
   double tol = g_tickSize * 0.5;
   if(tol <= 0.0)
      tol = g_point * 0.5;
   double l1 = GML_StopRound(dir, entry + dir * (costDist + InpBreakEvenExtraPrice));
   double l2 = GML_StopRound(dir, entry + dir * riskDist);
   double l3 = GML_StopRound(dir, entry + dir * 2.0 * riskDist);
   int st = 0;
   if((sl - l1) * dir >= -tol)
      st = 1;
   if((sl - l2) * dir >= -tol)
      st = 2;
   if((sl - l3) * dir >= -tol && (int)InpExitMode == (int)GML_EXIT_TREND_RUNNER)
      st = 3;
   return st;
  }

// best bid (long) / ask (short) from history ticks; false if not available
bool GML_BestFromTicks(const int dir, const long fromMsc, const long toMsc, double &best)
  {
   if(toMsc <= fromMsc || fromMsc <= 0)
      return false;
   if(toMsc - fromMsc > (long)7 * 86400000)
      return false;
   bool any = false;
   long cur = fromMsc;
   long win = (long)6 * 3600000;
   while(cur <= toMsc && !IsStopped())
     {
      long wEnd = cur + win - 1;
      if(wEnd > toMsc)
         wEnd = toMsc;
      MqlTick tk[];
      int n = CopyTicksRange(_Symbol, tk, COPY_TICKS_INFO, (ulong)cur, (ulong)wEnd);
      if(n < 0)
         return any;
      for(int j = 0; j < n; j++)
        {
         double px = tk[j].bid;
         if(dir < 0)
            px = tk[j].ask;
         if(px <= 0.0)
            continue;
         if(GML_StopBetter(dir, px, best))
            best = px;
         any = true;
        }
      cur = wEnd + 1;
     }
   return any;
  }

// rebuild a record for an own broker position without record (selected by ticket)
void GML_ReconstructPosition(const ulong ticket)
  {
   if(!PositionSelectByTicket(ticket))
      return;
   GMLPosRec p;
   ZeroMemory(p);
   p.ticket = ticket;
   p.posId = PositionGetInteger(POSITION_IDENTIFIER);
   p.dir = 1;
   if(PositionGetInteger(POSITION_TYPE) == (long)POSITION_TYPE_SELL)
      p.dir = -1;
   p.openTime = (datetime)PositionGetInteger(POSITION_TIME);
   long openMsc = PositionGetInteger(POSITION_TIME_MSC);
   p.lots = PositionGetDouble(POSITION_VOLUME);
   p.entry = PositionGetDouble(POSITION_PRICE_OPEN);
   double slNow = PositionGetDouble(POSITION_SL);
   double tpNow = PositionGetDouble(POSITION_TP);
   double curPx = PositionGetDouble(POSITION_PRICE_CURRENT);
   string cmt = PositionGetString(POSITION_COMMENT);
   p.obsId = GML_ParseObsId(cmt);
   // initial stop from the opening order
   double sl0 = 0.0;
   double entryReq = p.entry;
   if(HistorySelectByPosition(p.posId))
     {
      int no = HistoryOrdersTotal();
      for(int k = 0; k < no; k++)
        {
         ulong ot = HistoryOrderGetTicket(k);
         if(ot == 0)
            continue;
         if((long)ot == p.posId)
           {
            sl0 = HistoryOrderGetDouble(ot, ORDER_SL);
            double po = HistoryOrderGetDouble(ot, ORDER_PRICE_OPEN);
            if(po > 0.0)
               entryReq = po;
           }
        }
     }
   if(sl0 <= 0.0)
      sl0 = slNow;
   int oi = -1;
   if(p.obsId != 0)
      oi = GML_ObsFindOpen(p.obsId);
   double atr = 0.0;
   if(oi >= 0)
      atr = g_obs[oi].atrRef;
   if(atr <= 0.0)
      atr = GML_CurrentAtr();
   if(sl0 <= 0.0 && atr > 0.0)
     {
      sl0 = GML_StopRound(p.dir, p.entry - p.dir * InpMaxStopAtr * atr);
      GML_Event("POS_SL0_ESTIMATED", StringFormat("ticket=%I64d sl0=%s (no SL known)", (long)ticket, GML_P(sl0)));
     }
   p.sl0 = sl0;
   p.riskDist = MathAbs(p.entry - sl0);
   if(p.riskDist <= 0.0)
      p.riskDist = MathMax(atr, g_tickSize);
   p.atrRef = atr;
   p.vpu = GML_Vpu(p.dir, p.entry, sl0);
   p.costDist = GML_CommissionDist(p.vpu) + InpSlippagePrice;
   p.riskMoney = p.lots * p.riskDist * p.vpu;
   p.entryRequested = entryReq;
   p.tp = tpNow;
   p.slConfirmed = slNow;
   p.slPending = slNow;
   p.stageConfirmed = GML_InferStage(p.dir, p.entry, p.riskDist, p.costDist, slNow);
   p.stagePending = p.stageConfirmed;
   p.reconstructed = 1;
   p.best = curPx;
   if(p.best <= 0.0)
      p.best = p.entry;
   if(oi >= 0 && GML_StopBetter(p.dir, g_obs[oi].best, p.best))
      p.best = g_obs[oi].best;
   if(!g_isTester)
     {
      long nowMsc = (long)TimeCurrent() * 1000 + 999;
      double b = p.best;
      if(GML_BestFromTicks(p.dir, openMsc, nowMsc, b))
         p.best = b;
     }
   GML_PosAdd(p);
   if(oi >= 0)
     {
      g_obs[oi].executed = 1;
      g_obs[oi].execTicket = ticket;
     }
   GML_Event("POS_RECONSTRUCTED", StringFormat("ticket=%I64d obs=%I64d %s lots=%.2f entry=%s sl0=%s sl=%s stage=%d",
                                               (long)ticket, p.obsId, GML_DirName(p.dir), p.lots, GML_P(p.entry),
                                               GML_P(sl0), GML_P(slNow), p.stageConfirmed));
  }

// adopt own positions without record (ambiguous order results, lost state)
void GML_ScanUnknownPositions()
  {
   int total = PositionsTotal();
   ulong found[];
   int nf = 0;
   for(int k = 0; k < total; k++)
     {
      ulong tk = PositionGetTicket(k);
      if(tk == 0)
         continue;
      if(!GML_SelectedIsOwn())
         continue;
      if(GML_PosFindTicket(tk) >= 0)
         continue;
      ArrayResize(found, nf + 1);
      found[nf] = tk;
      nf++;
     }
   for(int j = 0; j < nf; j++)
      GML_ReconstructPosition(found[j]);
   if(nf > 0)
     {
      GML_SaveState();
      GML_SyncTradesToday();
     }
  }

// OnInit: match broker positions and records
void GML_ReconcilePositions()
  {
   int total = PositionsTotal();
   ulong unknown[];
   int nu = 0;
   for(int k = 0; k < total; k++)
     {
      ulong tk = PositionGetTicket(k);
      if(tk == 0)
         continue;
      if(!GML_SelectedIsOwn())
         continue;
      int idx = GML_PosFindTicket(tk);
      if(idx < 0)
        {
         ArrayResize(unknown, nu + 1);
         unknown[nu] = tk;
         nu++;
         continue;
        }
      if(g_pos[idx].stagePending == GML_POS_CLOSED_WAIT)
         g_pos[idx].stagePending = g_pos[idx].stageConfirmed;
      double slNow = PositionGetDouble(POSITION_SL);
      long openMsc = PositionGetInteger(POSITION_TIME_MSC);
      if(slNow > 0.0)
         g_pos[idx].slConfirmed = slNow;
      if(!g_isTester)
        {
         double b = g_pos[idx].best;
         long nowMsc = (long)TimeCurrent() * 1000 + 999;
         if(GML_BestFromTicks(g_pos[idx].dir, openMsc, nowMsc, b))
            g_pos[idx].best = b;
        }
      GML_Event("POS_RESTORED", StringFormat("ticket=%I64d obs=%I64d stage=%d sl=%s best=%s", (long)tk,
                                             g_pos[idx].obsId, g_pos[idx].stageConfirmed, GML_P(slNow),
                                             GML_P(g_pos[idx].best)));
     }
   for(int j = 0; j < nu; j++)
      GML_ReconstructPosition(unknown[j]);
   // records without a live position -> finalize from history
   for(int i = ArraySize(g_pos) - 1; i >= 0; i--)
     {
      if(i >= ArraySize(g_pos))
         continue;
      if(g_pos[i].stagePending == GML_POS_CLOSED_WAIT)
         continue;
      if(PositionSelectByTicket(g_pos[i].ticket))
         continue;
      GMLPosHist hh;
      ZeroMemory(hh);
      if(GML_ReadPosHistory(g_pos[i].posId, hh) && hh.closed != 0)
         GML_FinalizePos(i, hh, "POS_CLOSED_OFFLINE");
      else
         GML_Event("POS_HISTORY_PENDING", StringFormat("ticket=%I64d no live position and no exit deal yet", (long)g_pos[i].ticket));
     }
   GML_ResolveOrphanClosedWait();
  }

// executions.csv already holds the row of (obsId, ticket)?
bool GML_ExecRowExists(const long obsId, const ulong ticket)
  {
   string path = g_folder + "executions.csv";
   if(!g_folderReady || !FileIsExist(path, 0))
      return false;
   int h = FileOpen(path, FILE_READ | FILE_TXT | FILE_ANSI | FILE_SHARE_READ);
   if(h == INVALID_HANDLE)
      return false;
   string prefix = StringFormat("%I64d,%I64d,", obsId, (long)ticket);
   int plen = StringLen(prefix);
   bool found = false;
   int lineNo = 0;
   while(!FileIsEnding(h) && lineNo < 1000000)
     {
      string line = FileReadString(h);
      lineNo++;
      if(StringLen(line) >= plen && StringSubstr(line, 0, plen) == prefix)
        {
         found = true;
         break;
        }
     }
   FileClose(h);
   return found;
  }

// a crash between the dataset append and the state save leaves a closed-wait record whose
// observation is no longer open (it was dropped as "already in dataset"): write the missing
// execution row now instead of keeping the record forever
void GML_ResolveOrphanClosedWait()
  {
   bool dirty = false;
   for(int i = ArraySize(g_pos) - 1; i >= 0; i--)
     {
      if(i >= ArraySize(g_pos))
         continue;
      if(g_pos[i].stagePending != GML_POS_CLOSED_WAIT)
         continue;
      if(g_pos[i].obsId != 0 && GML_ObsFindOpen(g_pos[i].obsId) >= 0)
         continue;                      // observation still open: row follows at its close
      bool written = GML_ExecRowExists(g_pos[i].obsId, g_pos[i].ticket);
      if(!written)
        {
         GMLPosHist hh;
         ZeroMemory(hh);
         bool okH = (GML_ReadPosHistory(g_pos[i].posId, hh) && hh.closed != 0);
         int di = -1;
         if(g_pos[i].obsId != 0)
            di = GML_DsFind(g_pos[i].obsId);
         double vr = 0.0;
         if(di >= 0)
            vr = g_ds[di].netR;
         // without the exit deal the real R is unknown: no real-virtual deviation is recorded
         GML_WriteExecRow(g_pos[i], hh, (di >= 0 && okH), vr);
        }
      GML_Event("POS_CLOSED_WAIT_RESOLVED", StringFormat("ticket=%I64d obs=%I64d execution row %s", (long)g_pos[i].ticket,
                                                         g_pos[i].obsId, (written ? "already written" : "written now")));
      GML_PosRemoveAt(i);
      dirty = true;
     }
   if(dirty)
      GML_SaveState();
  }

//==================================================================
// LEARNING HELPERS: ordering, targets, feature names
//==================================================================
int GML_MinI(const int a, const int b)
  {
   if(a < b)
      return a;
   return b;
  }

bool GML_ObsLess(const GMLObs &a, const GMLObs &b)
  {
   if(a.entryMsc != b.entryMsc)
      return (a.entryMsc < b.entryMsc);
   return (a.id < b.id);
  }

// stable bottom-up merge sort of indices by (entryMsc, id)
void GML_SortIdx(const GMLObs &arr[], int &idx[], const int n)
  {
   if(n < 2)
      return;
   int tmp[];
   ArrayResize(tmp, n);
   int width = 1;
   while(width < n)
     {
      int lo = 0;
      while(lo < n)
        {
         int mid = GML_MinI(lo + width, n);
         int hi = GML_MinI(lo + 2 * width, n);
         int a = lo;
         int b = mid;
         int k = lo;
         while(a < mid && b < hi)
           {
            if(GML_ObsLess(arr[idx[b]], arr[idx[a]]))
              {
               tmp[k] = idx[b];
               b++;
              }
            else
              {
               tmp[k] = idx[a];
               a++;
              }
            k++;
           }
         while(a < mid)
           {
            tmp[k] = idx[a];
            a++;
            k++;
           }
         while(b < hi)
           {
            tmp[k] = idx[b];
            b++;
            k++;
           }
         lo += 2 * width;
        }
      for(int i = 0; i < n; i++)
         idx[i] = tmp[i];
      width *= 2;
     }
  }

double GML_Target(const GMLObs &o)
  {
   double y = o.netR;
   if(InpTargetClipR > 0.0)
      y = GML_Clamp(y, -InpTargetClipR, InpTargetClipR);
   return y;
  }

string GML_FeatureName(const int j)
  {
   switch(j)
     {
      case 0:
         return "range_atr";
      case 1:
         return "break_atr";
      case 2:
         return "body_atr";
      case 3:
         return "close_pos";
      case 4:
         return "ema_slope";
      case 5:
         return "spread_atr";
      case 6:
         return "stop_atr";
      case 7:
         return "dir";
      case 8:
         return "tod_sin";
      case 9:
         return "tod_cos";
      case 10:
         return "vol_regime";
     }
   return "f";
  }

double GML_LambdaGrid(const int k)
  {
   switch(k)
     {
      case 0:
         return 0.001;
      case 1:
         return 0.01;
      case 2:
         return 0.03;
      case 3:
         return 0.1;
      case 4:
         return 0.3;
      case 5:
         return 1.0;
      case 6:
         return 3.0;
     }
   return 0.1;
  }

long GML_WeekStartDay(const long day)
  {
   long offs = (day + 3) % 7;
   if(offs < 0)
      offs += 7;
   return day - offs;
  }

//==================================================================
// PORTFOLIO SIMULATION (spec 7.5) - gate AND final report
//==================================================================
// idx: observation indices in entry order; take[k] decision for idx[k];
// extraCost: extra price per trade (report cost sensitivity), 0 for the gate
void GML_PortfolioSim(const GMLObs &arr[], const int &idx[], const int n, const int &take[],
                      const double extraCost, GMLSimRes &res, double &perSig[])
  {
   ZeroMemory(res);
   ArrayResize(perSig, n);
   res.nSignals = n;
   res.eqFinal = 1.0;
   double riskFrac = InpRiskPercent / 100.0;
   double dayLim = -GML_Div(InpMaxDailyLossPct, InpRiskPercent, 0.0);
   double weekLim = -GML_Div(InpMaxWeeklyLossPct, InpRiskPercent, 0.0);
   long trExit[];
   long trEntryDay[];
   double trR[];
   int nt = 0;
   double cum = 0.0;
   double peak = 0.0;
   double eq = 1.0;
   double eqPeak = 1.0;
   for(int k = 0; k < n; k++)
     {
      perSig[k] = 0.0;
      int oi = idx[k];
      double r = arr[oi].netR - GML_Div(extraCost, arr[oi].riskDist, 0.0);
      if(take[k] == 0)
        {
         res.skipped++;
         if(arr[oi].netR > 0.0)
           {
            res.skipWin++;
            res.skipWinR += r;
           }
         else
           {
            res.skipLoss++;
            res.skipLossR += r;
           }
         continue;
        }
      res.taken++;
      long eMsc = arr[oi].entryMsc;
      long eDay = (eMsc / 1000) / 86400;
      long eWeek = GML_WeekStartDay(eDay);
      // max one position: previous executed trade still open
      if(nt > 0 && trExit[nt - 1] > eMsc)
        {
         res.blocked++;
         continue;
        }
      int dayTrades = 0;
      double dayR = 0.0;
      double weekR = 0.0;
      for(int j = nt - 1; j >= 0; j--)
        {
         long xDay = (trExit[j] / 1000) / 86400;
         if(trEntryDay[j] == eDay)
            dayTrades++;
         if(trExit[j] <= eMsc)
           {
            if(xDay == eDay)
               dayR += trR[j];
            if(GML_WeekStartDay(xDay) == eWeek)
               weekR += trR[j];
           }
         if(xDay < eWeek && trEntryDay[j] < eDay)
            break;
        }
      if(dayTrades >= InpMaxTradesPerDay || dayR <= dayLim || weekR <= weekLim)
        {
         res.blocked++;
         continue;
        }
      ArrayResize(trExit, nt + 1, 256);
      ArrayResize(trEntryDay, nt + 1, 256);
      ArrayResize(trR, nt + 1, 256);
      trExit[nt] = arr[oi].exitMsc;
      trEntryDay[nt] = eDay;
      trR[nt] = r;
      nt++;
      perSig[k] = r;
      res.trades++;
      res.totalR += r;
      if(r > 0.0)
         res.grossWin += r;
      else
         res.grossLoss += -r;
      cum += r;
      if(cum > peak)
         peak = cum;
      if(peak - cum > res.maxDD)
         res.maxDD = peak - cum;
      // compounding with intra-trade low
      double low = eq * (1.0 + riskFrac * MathMin(arr[oi].maeR, 0.0));
      if(low < 0.0)
         low = 0.0;
      double ddLow = GML_Div(eqPeak - low, eqPeak, 0.0) * 100.0;
      if(ddLow > res.eqMaxDDPct)
         res.eqMaxDDPct = ddLow;
      eq = eq * (1.0 + riskFrac * r);
      if(eq < 0.0)
         eq = 0.0;
      if(eq > eqPeak)
         eqPeak = eq;
      double ddEnd = GML_Div(eqPeak - eq, eqPeak, 0.0) * 100.0;
      if(ddEnd > res.eqMaxDDPct)
         res.eqMaxDDPct = ddEnd;
     }
   res.rps = GML_Div(res.totalR, (double)n, 0.0);
   if(res.grossLoss > 0.0)
      res.pf = GML_Div(res.grossWin, res.grossLoss, 0.0);
   else
      res.pf = (res.grossWin > 0.0) ? 999.0 : 0.0;
   res.eqFinal = eq;
  }

// paired t-statistic of per-signal differences a-b
double GML_TStat(const double &a[], const double &b[], const int n)
  {
   if(n < 2)
      return 0.0;
   double sum = 0.0;
   for(int i = 0; i < n; i++)
      sum += a[i] - b[i];
   double mean = GML_Div(sum, (double)n, 0.0);
   double ss = 0.0;
   for(int k = 0; k < n; k++)
     {
      double d = a[k] - b[k] - mean;
      ss += d * d;
     }
   double var = GML_Div(ss, (double)(n - 1), 0.0);
   double sd = MathSqrt(MathMax(var, 0.0));
   if(sd <= 1e-12)
     {
      if(mean > 0.0)
         return GML_TSTAT_INF;
      return 0.0;
     }
   double se = GML_Div(sd, MathSqrt((double)n), 0.0);
   return GML_Div(mean, se, 0.0);
  }

//==================================================================
// RIDGE REGRESSION WITH CHOLESKY (spec 7.4)
//==================================================================
// solves A x = b for symmetric positive definite A (n x n, row-major)
bool GML_CholeskySolve(const double &A[], const double &b[], double &x[], const int n)
  {
   double L[];
   ArrayResize(L, n * n);
   ArrayInitialize(L, 0.0);
   for(int i = 0; i < n; i++)
     {
      for(int j = 0; j <= i; j++)
        {
         double s = A[i * n + j];
         for(int k = 0; k < j; k++)
            s -= L[i * n + k] * L[j * n + k];
         if(i == j)
           {
            if(s <= 1e-14 || !MathIsValidNumber(s))
               return false;
            L[i * n + i] = MathSqrt(s);
           }
         else
           {
            double dd = L[j * n + j];
            if(dd <= 0.0)
               return false;
            L[i * n + j] = s / dd;
           }
        }
     }
   double yv[];
   ArrayResize(yv, n);
   for(int i2 = 0; i2 < n; i2++)
     {
      double s2 = b[i2];
      for(int k2 = 0; k2 < i2; k2++)
         s2 -= L[i2 * n + k2] * yv[k2];
      yv[i2] = GML_Div(s2, L[i2 * n + i2], 0.0);
     }
   ArrayResize(x, n);
   for(int i3 = n - 1; i3 >= 0; i3--)
     {
      double s3 = yv[i3];
      for(int k3 = i3 + 1; k3 < n; k3++)
         s3 -= L[k3 * n + i3] * x[k3];
      x[i3] = GML_Div(s3, L[i3 * n + i3], 0.0);
     }
   for(int i4 = 0; i4 < n; i4++)
     {
      if(!MathIsValidNumber(x[i4]))
         return false;
     }
   return true;
  }

// fit on rows[from..to-1] (indices into arr): scaling from these rows only, centered X, unpenalized intercept
bool GML_RidgeFit(const GMLObs &arr[], const int &rows[], const int from, const int to, const double lambdaRel,
                  double &mean[], double &sd[], double &w[], double &intercept, double &lambdaAbs)
  {
   ArrayResize(mean, GML_NF);
   ArrayResize(sd, GML_NF);
   ArrayResize(w, GML_NF);
   ArrayInitialize(mean, 0.0);
   ArrayInitialize(sd, 1.0);
   ArrayInitialize(w, 0.0);
   intercept = 0.0;
   lambdaAbs = 0.0;
   int m = to - from;
   if(m < 2)
      return false;
   double ysum = 0.0;
   for(int r = from; r < to; r++)
     {
      for(int j = 0; j < GML_NF; j++)
         mean[j] += arr[rows[r]].f[j];
      ysum += GML_Target(arr[rows[r]]);
     }
   for(int j1 = 0; j1 < GML_NF; j1++)
      mean[j1] = GML_Div(mean[j1], (double)m, 0.0);
   double ybar = GML_Div(ysum, (double)m, 0.0);
   double var[];
   ArrayResize(var, GML_NF);
   ArrayInitialize(var, 0.0);
   for(int r2 = from; r2 < to; r2++)
     {
      for(int j2 = 0; j2 < GML_NF; j2++)
        {
         double d = arr[rows[r2]].f[j2] - mean[j2];
         var[j2] += d * d;
        }
     }
   for(int j3 = 0; j3 < GML_NF; j3++)
     {
      double s = MathSqrt(MathMax(GML_Div(var[j3], (double)m, 0.0), 0.0));
      if(s < 1e-12)
         s = 1.0;
      sd[j3] = s;
     }
   double A[];
   double bv[];
   double z[];
   ArrayResize(A, GML_NF * GML_NF);
   ArrayResize(bv, GML_NF);
   ArrayResize(z, GML_NF);
   ArrayInitialize(A, 0.0);
   ArrayInitialize(bv, 0.0);
   ArrayInitialize(z, 0.0);
   for(int r3 = from; r3 < to; r3++)
     {
      int oi = rows[r3];
      for(int j4 = 0; j4 < GML_NF; j4++)
         z[j4] = GML_Div(arr[oi].f[j4] - mean[j4], sd[j4], 0.0);
      double yc = GML_Target(arr[oi]) - ybar;
      for(int a = 0; a < GML_NF; a++)
        {
         bv[a] += z[a] * yc;
         for(int b = a; b < GML_NF; b++)
            A[a * GML_NF + b] += z[a] * z[b];
        }
     }
   for(int a2 = 0; a2 < GML_NF; a2++)
     {
      for(int b2 = 0; b2 < a2; b2++)
         A[a2 * GML_NF + b2] = A[b2 * GML_NF + a2];
     }
   lambdaAbs = lambdaRel * (double)m;
   for(int d2 = 0; d2 < GML_NF; d2++)
      A[d2 * GML_NF + d2] += lambdaAbs;
   intercept = ybar;
   return GML_CholeskySolve(A, bv, w, GML_NF);
  }

double GML_PredictArr(const double &x[], const double &mean[], const double &sd[], const double &w[], const double intercept)
  {
   double p = intercept;
   for(int j = 0; j < GML_NF; j++)
     {
      double s = sd[j];
      if(s <= 0.0)
         s = 1.0;
      p += w[j] * GML_Div(x[j] - mean[j], s, 0.0);
     }
   return p;
  }

// automatic lambda: chronological inner split of the training rows (75% fit / 25% evaluate)
double GML_SelectLambda(const GMLObs &arr[], const int &rows[], const int nTrain, string &info)
  {
   info = "";
   int nFit = (int)MathFloor((double)nTrain * 0.75);
   int nEv = nTrain - nFit;
   if(nFit < GML_NF + 2 || nEv < 5)
     {
      info = "inner split too small -> 0.1";
      return 0.1;
     }
   double bestLam = 0.1;
   double bestMse = DBL_MAX;
   double mean[];
   double sd[];
   double w[];
   for(int g = 0; g < 7; g++)
     {
      double lam = GML_LambdaGrid(g);
      double icpt = 0.0;
      double labs = 0.0;
      if(!GML_RidgeFit(arr, rows, 0, nFit, lam, mean, sd, w, icpt, labs))
         continue;
      double se = 0.0;
      for(int r = nFit; r < nTrain; r++)
        {
         int oi = rows[r];
         double pr = GML_PredictArr(arr[oi].f, mean, sd, w, icpt);
         double e = pr - GML_Target(arr[oi]);
         se += e * e;
        }
      double mse = GML_Div(se, (double)nEv, 0.0);
      info = info + StringFormat("%s%.3f:%.4f", (g == 0 ? "" : " "), lam, mse);
      if(mse < bestMse)
        {
         bestMse = mse;
         bestLam = lam;
        }
     }
   return bestLam;
  }

//==================================================================
// TRAINING SCHEDULE, SPLIT, GATE (spec 7.2 / 7.3 / 7.5)
//==================================================================
void GML_MaybeTrain()
  {
   if(g_rpActive || g_rpSetupPending)
      return;                    // training waits until the replay has caught up
   int nClosed = ArraySize(g_ds);
   if(g_state.lastAttemptN <= 0)
     {
      if(nClosed < InpMinTrainObs)
         return;
     }
   else
     {
      if(nClosed < g_state.lastAttemptN + InpUpdateEveryObs)
         return;
     }
   GML_TrainAttempt(nClosed);
  }

void GML_TrainAttempt(const int nClosed)
  {
   datetime now = TimeCurrent();
   g_state.modelVersionCounter++;
   long ver = g_state.modelVersionCounter;
   g_state.attemptCount++;
   g_state.lastAttemptN = nClosed;
   g_state.lastAttemptTime = now;
   if((long)InpHoldoutStart > 0 && (long)now >= (long)InpHoldoutStart)
      g_hoAttempts++;
   GMLModel m;
   ZeroMemory(m);
   GML_ModelInitHeader(m);
   m.version = ver;
   m.trainedAt = now;
   m.threshold = InpModelThresholdR;
   for(int j0 = 0; j0 < GML_NF; j0++)
      m.sd[j0] = 1.0;
   // 1. chronological order (optionally only the most recent window)
   int all[];
   ArrayResize(all, nClosed);
   for(int i = 0; i < nClosed; i++)
      all[i] = i;
   GML_SortIdx(g_ds, all, nClosed);
   int start = 0;
   if(InpTrainWindowObs > 0 && nClosed > InpTrainWindowObs)
      start = nClosed - InpTrainWindowObs;
   int nTot = nClosed - start;
   int ord[];
   ArrayResize(ord, nTot);
   for(int k = 0; k < nTot; k++)
      ord[k] = all[start + k];
   // 2./3. validation block and purged training set
   int nVal = (int)MathFloor((double)nTot * InpValidationFrac);
   int nBefore = nTot - nVal;
   int trainRows[];
   int nTrain = 0;
   int nPurged = 0;
   long cutMsc = 0;
   if(nVal > 0 && nBefore >= 0)
     {
      cutMsc = g_ds[ord[nBefore]].entryMsc;
      ArrayResize(trainRows, nBefore);
      for(int k2 = 0; k2 < nBefore; k2++)
        {
         if(g_ds[ord[k2]].exitMsc <= cutMsc)
           {
            trainRows[nTrain] = ord[k2];
            nTrain++;
           }
         else
            nPurged++;
        }
      ArrayResize(trainRows, nTrain);
      m.trainCutoff = (datetime)(cutMsc / 1000);
      m.valStart = (datetime)(cutMsc / 1000);
      m.valEnd = (datetime)(g_ds[ord[nTot - 1]].entryMsc / 1000);
     }
   m.nTrain = nTrain;
   m.nVal = nVal;
   m.nPurged = nPurged;
   string reason = "";
   bool accepted = false;
   string lamInfo = "";
   // 4. minimum sizes
   if(nVal < InpGateMinSignals)
      reason = StringFormat("N_VAL %d < %d", nVal, InpGateMinSignals);
   else
      if(nTrain < InpMinTrainSamples)
         reason = StringFormat("N_TRAIN %d < %d (purged %d)", nTrain, InpMinTrainSamples, nPurged);
   if(reason == "")
     {
      // fit on training rows only
      double lamRel = InpRidgeLambda;
      if(InpRidgeLambda <= 0.0)
         lamRel = GML_SelectLambda(g_ds, trainRows, nTrain, lamInfo);
      double mean[];
      double sd[];
      double w[];
      double icpt = 0.0;
      double labs = 0.0;
      if(!GML_RidgeFit(g_ds, trainRows, 0, nTrain, lamRel, mean, sd, w, icpt, labs))
         reason = "FIT_FAILED (Cholesky)";
      else
        {
         m.lambdaRel = lamRel;
         m.lambdaAbs = labs;
         m.intercept = icpt;
         for(int j = 0; j < GML_NF; j++)
           {
            m.mean[j] = mean[j];
            m.sd[j] = sd[j];
            m.w[j] = w[j];
           }
         // policies on the validation block
         int valIdx[];
         int tBase[];
         int tCand[];
         int tInc[];
         ArrayResize(valIdx, nVal);
         ArrayResize(tBase, nVal);
         ArrayResize(tCand, nVal);
         ArrayResize(tInc, nVal);
         for(int v = 0; v < nVal; v++)
           {
            int oi = ord[nBefore + v];
            valIdx[v] = oi;
            tBase[v] = 1;
            double pc = GML_Predict(m, g_ds[oi].f);
            tCand[v] = (pc >= InpModelThresholdR) ? 1 : 0;
            tInc[v] = 1;
            if(g_hasActive)
              {
               double pi = GML_Predict(g_mActive, g_ds[oi].f);
               tInc[v] = (pi >= InpModelThresholdR) ? 1 : 0;
              }
           }
         GMLSimRes rB;
         GMLSimRes rC;
         GMLSimRes rI;
         ZeroMemory(rB);
         ZeroMemory(rC);
         ZeroMemory(rI);
         double psB[];
         double psC[];
         double psI[];
         GML_PortfolioSim(g_ds, valIdx, nVal, tBase, 0.0, rB, psB);
         GML_PortfolioSim(g_ds, valIdx, nVal, tCand, 0.0, rC, psC);
         bool hasInc = g_hasActive;
         if(hasInc)
            GML_PortfolioSim(g_ds, valIdx, nVal, tInc, 0.0, rI, psI);
         double tB = GML_TStat(psC, psB, nVal);
         double tI = 0.0;
         if(hasInc)
            tI = GML_TStat(psC, psI, nVal);
         m.valRPerSigCand = rC.rps;
         m.valRPerSigBase = rB.rps;
         m.valRPerSigInc = rI.rps;
         m.valDDCand = rC.maxDD;
         m.valDDBase = rB.maxDD;
         m.valDDInc = rI.maxDD;
         m.valTradesCand = rC.trades;
         m.valTradesBase = rB.trades;
         m.valTradesInc = rI.trades;
         m.hasIncumbent = hasInc ? 1 : 0;
         m.tStatBase = tB;
         m.tStatInc = tI;
         // acceptance criteria (first failing one is reported)
         if(rC.trades < InpGateMinTrades)
            reason = StringFormat("TRADES_CAND %d < %d", rC.trades, InpGateMinTrades);
         else
            if(rC.rps < rB.rps + InpGateMinImproveR)
               reason = StringFormat("RPS_VS_BASE %.4f < %.4f + %.4f", rC.rps, rB.rps, InpGateMinImproveR);
            else
               if(hasInc && rC.rps < rI.rps + InpGateMinImproveR)
                  reason = StringFormat("RPS_VS_INC %.4f < %.4f + %.4f", rC.rps, rI.rps, InpGateMinImproveR);
               else
                  if(InpGateRequirePositive && !(rC.rps > 0.0))
                     reason = StringFormat("RPS_NOT_POSITIVE %.4f", rC.rps);
                  else
                     if(rC.maxDD > InpGateMaxDDRatio * rB.maxDD + InpGateDDTolR)
                        reason = StringFormat("DD_VS_BASE %.2f > %.2f*%.2f + %.2f", rC.maxDD, InpGateMaxDDRatio, rB.maxDD, InpGateDDTolR);
                     else
                        if(hasInc && rC.maxDD > InpGateMaxDDRatio * rI.maxDD + InpGateDDTolR)
                           reason = StringFormat("DD_VS_INC %.2f > %.2f*%.2f + %.2f", rC.maxDD, InpGateMaxDDRatio, rI.maxDD, InpGateDDTolR);
                        else
                           if(tB < InpGateMinTStat)
                              reason = StringFormat("TSTAT_VS_BASE %.3f < %.3f", tB, InpGateMinTStat);
                           else
                              if(hasInc && tI < InpGateMinTStat)
                                 reason = StringFormat("TSTAT_VS_INC %.3f < %.3f", tI, InpGateMinTStat);
         if(reason == "")
            accepted = true;
        }
     }
   m.accepted = accepted ? 1 : 0;
   if(accepted)
     {
      // save order: active -> prev, new active (tmp/verify/move), mirror
      if(g_hasActive)
         GML_SaveModelFile(g_mActive, "model_prev.bin");
      bool okA = GML_SaveModelFile(m, "model_active.bin");
      bool okM = GML_SaveModelFile(m, "model_active.mir");
      if(!okA || !okM)
         GML_Event("FILE_ERROR", StringFormat("model v%I64d save main=%d mirror=%d", ver, (okA ? 1 : 0), (okM ? 1 : 0)));
      g_mActive = m;
      g_hasActive = true;
      g_state.activeVersion = ver;
      g_state.acceptedCount++;
      g_state.lastAcceptTime = now;
      if((long)InpHoldoutStart > 0 && (long)now >= (long)InpHoldoutStart)
         g_hoAccepts++;
      reason = "ACCEPTED";
      GML_Event("MODEL_ACCEPTED", StringFormat("v%I64d n=%d train=%d val=%d purged=%d lambda=%.3f cand %.4f base %.4f inc %.4f dd %.2f/%.2f t=%.2f/%.2f",
                                               ver, nTot, nTrain, nVal, nPurged, m.lambdaRel, m.valRPerSigCand, m.valRPerSigBase,
                                               m.valRPerSigInc, m.valDDCand, m.valDDBase, m.tStatBase, m.tStatInc));
     }
   else
      GML_Event("MODEL_REJECTED", StringFormat("v%I64d %s (n=%d train=%d val=%d purged=%d)", ver, reason, nTot, nTrain, nVal, nPurged));
   // models.csv
   string line = StringFormat("%I64d,%I64d,%d,%d,%d,%d,%I64d,%s", (long)now, ver, nTot, nTrain, nVal, nPurged,
                              (long)m.trainCutoff, GML_D(m.lambdaRel, 4));
   line = line + StringFormat(",%s,%s,%s,%s,%s,%s,%d,%d,%d,%s,%s,%d,%d,%s",
                              GML_D(m.valRPerSigCand, 4), GML_D(m.valRPerSigInc, 4), GML_D(m.valRPerSigBase, 4),
                              GML_D(m.valDDCand, 3), GML_D(m.valDDInc, 3), GML_D(m.valDDBase, 3),
                              m.valTradesCand, m.valTradesInc, m.valTradesBase,
                              GML_D(m.tStatBase, 3), GML_D(m.tStatInc, 3), m.hasIncumbent, m.accepted, GML_Clean(reason));
   GML_CsvAppend("models.csv", GML_HdrModels(), line);
   GML_WriteModelText(m, nTot, reason, lamInfo);
   g_lastAttemptText = StringFormat("%s v%I64d %s (Kand %+.2fR/Sig, Basis %+.2fR/Sig, DD %.1fR/%.1fR)",
                                    GML_TS(now), ver, (accepted ? "akzeptiert" : "abgelehnt"), m.valRPerSigCand,
                                    m.valRPerSigBase, m.valDDCand, m.valDDBase);
   if(!accepted)
      g_lastAttemptText = g_lastAttemptText + " - " + reason;
   g_liveGapCheck = true;            // training may take a while: check for skipped ticks
   GML_SaveState();
  }

// human readable model_v<N>.txt for every candidate
void GML_WriteModelText(const GMLModel &m, const int nTot, const string decision, const string lamInfo)
  {
   if(!g_folderReady)
      return;
   string name = g_folder + StringFormat("model_v%I64d.txt", m.version);
   int h = FileOpen(name, FILE_WRITE | FILE_TXT | FILE_ANSI);
   if(h == INVALID_HANDLE)
     {
      GML_Event("FILE_ERROR", StringFormat("cannot write %s err=%d", name, GetLastError()));
      return;
     }
   FileWriteString(h, StringFormat("GoldMomentumLearner %s - Modellkandidat v%I64d\r\n", GML_STRATEGY_VERSION, m.version));
   FileWriteString(h, StringFormat("Symbol: %s  Exit: %s  Feature-Set: %d (%d Merkmale)\r\n", _Symbol, GML_ExitModeName(), m.featureSet, m.nFeatures));
   FileWriteString(h, StringFormat("Trainiert: %s\r\n", GML_TSS(m.trainedAt)));
   FileWriteString(h, StringFormat("Cutoff C (Beginn Pruefdaten): %s  Pruefdaten bis: %s\r\n", GML_TSS(m.trainCutoff), GML_TSS(m.valEnd)));
   FileWriteString(h, StringFormat("Beobachtungen: gesamt %d, Training %d, Pruefung %d, entfernt (Purging) %d\r\n", nTot, m.nTrain, m.nVal, m.nPurged));
   FileWriteString(h, StringFormat("Lambda relativ %.4f, absolut %.4f %s\r\n", m.lambdaRel, m.lambdaAbs,
                                   (InpRidgeLambda <= 0.0 ? "(automatisch)" : "(fest)")));
   if(lamInfo != "")
      FileWriteString(h, "Lambda-Suche (lambda:MSE): " + lamInfo + "\r\n");
   FileWriteString(h, StringFormat("Achsenabschnitt (mittleres Ziel-R): %.6f\r\n", m.intercept));
   FileWriteString(h, StringFormat("Lernziel-Kappung: %.2f R (0=aus)  Schwelle: %.3f R\r\n", InpTargetClipR, m.threshold));
   FileWriteString(h, "Merkmal, Mittelwert, Std-Abw., Gewicht (standardisiert)\r\n");
   for(int j = 0; j < GML_NF; j++)
      FileWriteString(h, StringFormat("  %-11s %12.6f %12.6f %12.6f\r\n", GML_FeatureName(j), m.mean[j], m.sd[j], m.w[j]));
   FileWriteString(h, "Pruefung (Portfolio-Simulation, R je Basissignal):\r\n");
   FileWriteString(h, StringFormat("  Kandidat:   R/Sig %+.4f  DD %.2f R  Trades %d\r\n", m.valRPerSigCand, m.valDDCand, m.valTradesCand));
   FileWriteString(h, StringFormat("  Basis:      R/Sig %+.4f  DD %.2f R  Trades %d  t=%.3f\r\n", m.valRPerSigBase, m.valDDBase, m.valTradesBase, m.tStatBase));
   if(m.hasIncumbent != 0)
      FileWriteString(h, StringFormat("  Amtierend:  R/Sig %+.4f  DD %.2f R  Trades %d  t=%.3f\r\n", m.valRPerSigInc, m.valDDInc, m.valTradesInc, m.tStatInc));
   else
      FileWriteString(h, "  Amtierend:  keins\r\n");
   FileWriteString(h, StringFormat("Entscheidung: %s\r\n", decision));
   FileClose(h);
  }

//==================================================================
// FROZEN SNAPSHOT (spec 7.6)
//==================================================================
void GML_TakeFrozenSnapshot(const string why)
  {
   GMLModel fm;
   ZeroMemory(fm);
   if(g_hasActive)
      fm = g_mActive;
   else
     {
      GML_ModelInitHeader(fm);
      fm.version = 0;
      fm.accepted = 0;
      fm.trainedAt = TimeCurrent();
      for(int j = 0; j < GML_NF; j++)
         fm.sd[j] = 1.0;
     }
   bool ok1 = GML_SaveModelFile(fm, "model_frozen.bin");
   bool ok2 = GML_SaveModelFile(fm, "model_frozen.mir");
   g_mFrozen = fm;
   g_hasFrozen = g_hasActive;
   g_state.frozenTaken = 1;
   g_state.frozenVersion = fm.version;
   GML_Event("FROZEN_SNAPSHOT", StringFormat("%s: frozen model v%I64d%s files=%d/%d", why, fm.version,
                                             (g_hasActive ? "" : " (kein Modell -> Basisstrategie)"), (ok1 ? 1 : 0), (ok2 ? 1 : 0)));
   GML_SaveState();
  }

void GML_CheckFrozenSnapshot(const datetime now)
  {
   if(g_state.frozenTaken != 0)
      return;
   if((long)InpHoldoutStart > 0 && (long)now >= (long)InpHoldoutStart)
      GML_TakeFrozenSnapshot("holdout start reached");
  }

//==================================================================
// REPLAY ENGINE: BOOTSTRAP / BACKFILL / CATCH-UP (spec 9, live only)
//==================================================================
// Historical ticks (CopyTicksRange) go through the SAME functions as live:
// GML_EvaluateSignalAt, GML_TryEntry, GML_ObsOnTick. Replay observations get
// source=1 and never trigger real trades. Open observations that are not yet
// synced with the live tick stream (g_obsSync=0) are advanced only here.

// last valid base signal bar per direction before 'beforeBar' (from known observations)
datetime GML_LastSignalBarFromObs(const int dir, const datetime beforeBar)
  {
   long best = 0;
   int n = ArraySize(g_ds);
   for(int i = 0; i < n; i++)
     {
      if(g_ds[i].dir == dir && (long)g_ds[i].signalBar < (long)beforeBar && (long)g_ds[i].signalBar > best)
         best = (long)g_ds[i].signalBar;
     }
   int m = ArraySize(g_obs);
   for(int k = 0; k < m; k++)
     {
      if(g_obs[k].dir == dir && (long)g_obs[k].signalBar < (long)beforeBar && (long)g_obs[k].signalBar > best)
         best = (long)g_obs[k].signalBar;
     }
   return (datetime)best;
  }

long GML_MinUnsyncedMsc()
  {
   long mn = LONG_MAX;
   int n = ArraySize(g_obs);
   for(int i = 0; i < n; i++)
     {
      if(g_obsSync[i] == 0 && g_obs[i].lastMsc < mn)
         mn = g_obs[i].lastMsc;
     }
   return mn;
  }

void GML_MarkAllSynced()
  {
   int n = ArraySize(g_obsSync);
   for(int i = 0; i < n; i++)
      g_obsSync[i] = 1;
  }

// Replay/live boundary (spec 2.1): the replay owns decisions D <= g_rpEnd (= bar open at start,
// extended to the live bar open while the replay still evaluates bars; it never reads ticks beyond
// the last tick the live path processed).
// A bar is only evaluated when a tick of the following bar is seen. If no tick of the bar g_rpEnd
// had arrived when the replay finished, the signal bar g_rpEnd-300 was never evaluated and the live
// path would skip it (g_lastBarOpen already equals g_rpEnd). Re-arm the live new-bar detection so the
// first live tick of that bar evaluates it exactly like an uninterrupted live run.
void GML_LiveTakeOverLastBar()
  {
   long lastBar = (long)g_rpEnd - 300;
   if((long)g_rpEnd <= 0 || lastBar <= 0)
      return;
   if((long)g_state.lastBarSeen >= lastBar || (long)g_state.lastSignalBarEvaluated >= lastBar)
      return;
   if((long)g_lastBarOpen != (long)g_rpEnd)
      return;                       // live already moved to a later bar
   g_lastBarOpen = (datetime)lastBar;
   GML_Verbose(StringFormat("bar %s handed over to the live path", GML_TS((datetime)lastBar)));
  }

// Called from OnTick with the first fresh tick after OnInit (finding PERS-1): at OnInit the
// terminal may still show the cached quote of the last session, which would fix the replay horizon
// and the catch-up of open observations at a stale time.
void GML_ReplaySetup(const datetime tickTime)
  {
   g_rpSetupPending = false;
   datetime now = TimeCurrent();
   if((long)tickTime > (long)now)
      now = tickTime;
   if((long)now <= 0)
     {
      g_rpSetupPending = true;      // not connected yet: retry at the next tick
      return;
     }
   if((long)g_lastBarOpen <= 0)
      g_lastBarOpen = GML_BarOpen(now);
   g_rpEnd = g_lastBarOpen;          // replay: decisions D <= g_rpEnd, live: D > g_rpEnd
   g_rpEnd0 = g_rpEnd;
   datetime lastSeen = g_state.lastBarSeen;
   if((long)lastSeen <= 0)
     {
      // state lost but observations known: continue after the newest known signal bar
      datetime a = GML_LastSignalBarFromObs(1, (datetime)LONG_MAX);
      datetime b = GML_LastSignalBarFromObs(-1, (datetime)LONG_MAX);
      if((long)b > (long)a)
         a = b;
      lastSeen = a;
     }
   datetime fromBar = 0;
   bool boot = false;
   if((long)lastSeen > 0)
      fromBar = (datetime)((long)lastSeen + 300);
   else
      if(ArraySize(g_ds) == 0 && InpBootstrapDays > 0 && g_state.bootstrapDone == 0)
        {
         fromBar = GML_BarOpen((datetime)((long)now - (long)InpBootstrapDays * 86400));
         boot = true;
        }
   // safety cap: never replay more than 366 days
   long capFrom = (long)now - (long)366 * 86400;
   if((long)fromBar > 0 && (long)fromBar < capFrom)
      fromBar = GML_BarOpen((datetime)capFrom);
   g_rpEvalBars = ((long)fromBar > 0 && (long)fromBar + 300 <= (long)g_rpEnd);
   long startMsc = LONG_MAX;
   if(g_rpEvalBars)
      startMsc = ((long)fromBar + 300) * 1000;
   long mo = GML_MinUnsyncedMsc();
   if(mo < startMsc)
      startMsc = mo;
   if(startMsc == LONG_MAX)
     {
      GML_MarkAllSynced();
      if(g_state.bootstrapDone == 0 && ArraySize(g_ds) > 0)
         g_state.bootstrapDone = 1;
      GML_LiveTakeOverLastBar();     // nothing to replay: the current decision belongs to the live path
      GML_MaybeTrain();              // an attempt that was due at OnInit waited for the setup
      return;
     }
   g_rpActive = true;
   g_rpIsBootstrap = boot;
   g_rpMinBar = fromBar;
   g_rpStartMsc = startMsc;
   g_rpCursorMsc = startMsc;
   g_rpWindowMs = GML_REPLAY_WINDOW_MS;
   g_rpLastBarOpen = fromBar;
   g_rpHasCand = false;
   ZeroMemory(g_rpCand);
   g_rpRetries = 0;
   g_rpTickRetries = 0;
   g_rpObsCreated = 0;
   g_rpSignals = 0;
   g_rpLastSigLong = GML_LastSignalBarFromObs(1, fromBar);
   g_rpLastSigShort = GML_LastSignalBarFromObs(-1, fromBar);
   string what = "CATCHUP_START";
   if(boot)
      what = "BOOTSTRAP_START";
   else
      if(g_rpEvalBars)
         what = "BACKFILL_START";
   GML_Event(what, StringFormat("ticks from %s, bars %s .. %s, open obs to catch up %d",
                                GML_TSS((datetime)(startMsc / 1000)), (g_rpEvalBars ? GML_TS(fromBar) : "-"),
                                (g_rpEvalBars ? GML_TS((datetime)((long)g_rpEnd - 300)) : "-"), ArraySize(g_obs)));
  }

// catch-up only (no bar evaluation) for observations that missed ticks
void GML_StartCatchup()
  {
   if(g_rpActive)
      return;
   long startMsc = GML_MinUnsyncedMsc();
   if(startMsc == LONG_MAX)
      return;
   g_rpActive = true;
   g_rpEvalBars = false;
   g_rpIsBootstrap = false;
   g_rpStartMsc = startMsc;
   g_rpCursorMsc = startMsc;
   g_rpWindowMs = GML_REPLAY_WINDOW_MS;
   g_rpRetries = 0;
   g_rpTickRetries = 0;
   g_rpHasCand = false;
   GML_Event("CATCHUP_START", StringFormat("ticks from %s", GML_TSS((datetime)(startMsc / 1000))));
  }

void GML_ReplayTryCandidate(const MqlTick &t)
  {
   GMLObs ob;
   ZeroMemory(ob);
   string why = "";
   int code = GML_TryEntry(g_rpCand, t, 1, ob, why);
   if(code == GML_ENTRY_WAIT)
      return;
   g_rpHasCand = false;
   if(code != GML_ENTRY_VALID)
     {
      GML_JournalSignal(t.time, GML_EntryStatusName(code), GML_EntryReasonCode(code), ob, 0.0, 0.0, false);
      return;
     }
   if(ob.dir > 0)
      g_rpLastSigLong = g_rpCand.signalBar;
   else
      g_rpLastSigShort = g_rpCand.signalBar;
   if(GML_ObsIdKnown(ob.id))
      return;                         // already known (live or earlier replay)
   GML_ApplyPolicies(ob, g_rpCand.decision, true);
   GML_ObsAdd(ob, 0);
   g_rpObsCreated++;
   if((long)g_rpCand.decision > (long)g_rpEnd0)
      GML_Event("REPLAY_LIVE_SIGNAL_VIRTUAL", StringFormat("signal bar %s %s arrived during the catch-up: observed virtually, no order",
                GML_TS(g_rpCand.signalBar), GML_DirName(ob.dir)));
   GML_JournalSignal(t.time, "VALID", "REPLAY", ob, ob.sl0, 0.0, true);
  }

void GML_ReplayTick(const MqlTick &t)
  {
   if(t.bid <= 0.0 || t.ask <= 0.0)
      return;
   // observations not yet synced with live ticks
   GML_ObsProcessTick(t, 0, true);
   if(!g_rpEvalBars)
      return;
   datetime curBar = GML_BarOpen(t.time);
   if((long)curBar > (long)g_rpLastBarOpen)
     {
      g_rpLastBarOpen = curBar;
      if(g_rpHasCand)
         GML_ReplayTryCandidate(t);   // resolves as LATE
      datetime D = curBar;
      datetime B = (datetime)((long)D - 300);
      if((long)D <= (long)g_rpEnd && (long)B >= (long)g_rpMinBar && (long)B > (long)g_state.lastBarSeen)
        {
         g_state.lastBarSeen = B;
         GMLCand c;
         ZeroMemory(c);
         string why = "";
         if(GML_EvaluateSignalAt(D, g_rpLastSigLong, g_rpLastSigShort, c, why))
           {
            g_rpCand = c;
            g_rpHasCand = true;
            g_rpSignals++;
           }
        }
     }
   if(g_rpHasCand)
      GML_ReplayTryCandidate(t);
  }

void GML_ReplayFinish()
  {
   GML_MarkAllSynced();
   g_rpActive = false;
   g_liveGapCheck = true;            // live observations may have missed ticks during the replay steps
   if((long)g_rpLastSigLong > (long)g_state.lastSignalBarLong)
      g_state.lastSignalBarLong = g_rpLastSigLong;
   if((long)g_rpLastSigShort > (long)g_state.lastSignalBarShort)
      g_state.lastSignalBarShort = g_rpLastSigShort;
   // A replay candidate that has not seen a tradable tick yet: its first tradable tick at or
   // after D will be a live tick, so the live path resolves it (spec 2.1). A live candidate of a
   // later bar exists only if a newer bar started, so the replay candidate is late by now.
   if(g_rpHasCand)
     {
      if(!g_hasCand)
        {
         g_cand = g_rpCand;
         g_hasCand = true;
         GML_Event("REPLAY_CANDIDATE_HANDOVER", StringFormat("signal bar %s %s waits for its first tradable tick (live)",
                   GML_TS(g_rpCand.signalBar), GML_DirName(g_rpCand.dir)));
        }
      else
        {
         MqlTick lt;
         ZeroMemory(lt);
         if(SymbolInfoTick(_Symbol, lt) && (long)lt.time - (long)g_rpCand.decision > (long)InpMaxEntryDelaySec)
            GML_ReplayTryCandidate(lt);
        }
     }
   g_rpHasCand = false;
   if(g_rpEvalBars)
      GML_LiveTakeOverLastBar();
   if((long)g_state.lastSignalBarEvaluated > (long)g_state.lastBarSeen)
      g_state.lastBarSeen = g_state.lastSignalBarEvaluated;
   if((long)g_state.lastBarSeen > (long)g_state.lastSignalBarEvaluated)
      g_state.lastSignalBarEvaluated = g_state.lastBarSeen;
   if(g_rpEvalBars)
     {
      g_state.bootstrapDone = 1;
      if(g_rpIsBootstrap)
         GML_Event("BOOTSTRAP_DONE", StringFormat("signals %d, new observations %d, dataset %d", g_rpSignals, g_rpObsCreated, ArraySize(g_ds)));
      else
         GML_Event("BACKFILL_DONE", StringFormat("signals %d, new observations %d, dataset %d", g_rpSignals, g_rpObsCreated, ArraySize(g_ds)));
     }
   GML_Event("CATCHUP_DONE", StringFormat("open observations %d, dataset %d", ArraySize(g_obs), ArraySize(g_ds)));
   g_rpEvalBars = false;
   GML_SaveState();
   GML_MaybeTrain();
   GML_UpdatePanel(true);
  }

bool GML_ReplayDataReady(const datetime t)
  {
   MqlRates r[];
   int nb = InpRangeBars + InpAtrLongPeriod + 40;
   int a = CopyRates(_Symbol, PERIOD_M5, t, nb, r);
   if(a <= 0)
      return false;
   MqlRates r2[];
   int b = CopyRates(_Symbol, PERIOD_M15, t, InpEmaPeriod * 6 + 20, r2);
   return (b > 0);
  }

// one replay chunk (about one trading day of ticks) per timer call
void GML_ReplayStep()
  {
   if(!g_rpActive)
      return;
   // Findings PERS-6 / LRN-1: while the replay evaluates bars it owns every bar up to the live
   // position, so one-entry-per-breakout (rule 8) sees all earlier signals in chronological order.
   // The live path only records the new bar opens (GML_LiveSignalStep) until the replay has caught up.
   if(g_rpEvalBars && (long)g_lastBarOpen > (long)g_rpEnd)
      g_rpEnd = g_lastBarOpen;
   if((long)g_state.lastSignalBarLong > (long)g_rpLastSigLong)
      g_rpLastSigLong = g_state.lastSignalBarLong;
   if((long)g_state.lastSignalBarShort > (long)g_rpLastSigShort)
      g_rpLastSigShort = g_state.lastSignalBarShort;
   MqlTick cur;
   ZeroMemory(cur);
   long endMsc = (long)TimeCurrent() * 1000 + 999;
   if(SymbolInfoTick(_Symbol, cur) && GML_TickMsc(cur) > 0)
      endMsc = GML_TickMsc(cur);
   // never beyond the last tick the live path has processed: later ticks belong to the live path
   // (and to GML_LiveGapCatchup for ticks OnTick did not see)
   if(g_lastLiveMsc > 0 && g_lastLiveMsc < endMsc)
      endMsc = g_lastLiveMsc;
   if(g_rpCursorMsc > endMsc)
     {
      GML_ReplayFinish();
      return;
     }
   long wEnd = g_rpCursorMsc + g_rpWindowMs - 1;
   if(wEnd > endMsc)
      wEnd = endMsc;
   if(g_rpEvalBars && (long)(wEnd / 1000) <= (long)g_rpEnd + 300 && !GML_ReplayDataReady((datetime)(wEnd / 1000)))
     {
      g_rpRetries++;
      if(g_rpRetries <= 30)
         return;                       // bars still loading: retry next timer call
      GML_Event("REPLAY_DATA_MISSING", StringFormat("no bars for %s - continuing", GML_TSS((datetime)(wEnd / 1000))));
     }
   MqlTick ticks[];
   ResetLastError();
   int n = CopyTicksRange(_Symbol, ticks, COPY_TICKS_INFO, (ulong)g_rpCursorMsc, (ulong)wEnd);
   int tickErr = GetLastError();
   if(n < 0)
     {
      g_rpRetries++;
      if(g_rpRetries > 30)
        {
         GML_Event("REPLAY_TICKS_MISSING", StringFormat("%s .. %s err=%d - window skipped",
                   GML_TSS((datetime)(g_rpCursorMsc / 1000)), GML_TSS((datetime)(wEnd / 1000)), tickErr));
         g_rpCursorMsc = wEnd + 1;
         g_rpRetries = 0;
         g_rpTickRetries = 0;
        }
      return;
     }
   // findings PERS-2 / LRN-2: tick history not synchronized within the timeout - the result may be
   // incomplete. Retry the window a few times (each call may block for a while) before using it.
   if(tickErr == GML_ERR_HISTORY_TIMEOUT)
     {
      g_rpTickRetries++;
      if(g_rpTickRetries <= GML_TICK_TIMEOUT_RETRIES)
         return;
      GML_Event("REPLAY_TICKS_MISSING", StringFormat("%s .. %s: tick history incomplete after %d timeouts - continuing with %d ticks",
                GML_TSS((datetime)(g_rpCursorMsc / 1000)), GML_TSS((datetime)(wEnd / 1000)), GML_TICK_TIMEOUT_RETRIES, n));
     }
   if(n > GML_MAX_TICKS_CHUNK && g_rpWindowMs > GML_MIN_WINDOW_MS)
     {
      g_rpWindowMs = g_rpWindowMs / 2;   // too many ticks for one call: smaller window
      return;
     }
   g_rpRetries = 0;
   g_rpTickRetries = 0;
   g_liveGapCheck = true;            // OnTick events are dropped while this chunk is processed
   for(int j = 0; j < n; j++)
     {
      if(IsStopped())
         return;
      long m = GML_TickMsc(ticks[j]);
      if(m < g_rpCursorMsc || m > wEnd)
         continue;
      GML_ReplayTick(ticks[j]);
     }
   g_rpCursorMsc = wEnd + 1;
   if(n < GML_MAX_TICKS_CHUNK / 4 && g_rpWindowMs < GML_REPLAY_WINDOW_MS)
      g_rpWindowMs = g_rpWindowMs * 2;
   GML_SaveState();
   if(g_rpCursorMsc > endMsc)
      GML_ReplayFinish();
  }

double GML_ReplayProgress()
  {
   if(!g_rpActive)
      return 100.0;
   long nowMsc = (long)TimeCurrent() * 1000;
   double total = (double)(nowMsc - g_rpStartMsc);
   double done = (double)(g_rpCursorMsc - g_rpStartMsc);
   return GML_Clamp(GML_Div(done, total, 0.0) * 100.0, 0.0, 100.0);
  }

//==================================================================
// LIVE TICK PIPELINE (live AND tester)
//==================================================================
// live only: ticks skipped between two OnTick calls are fetched for the synced observations
void GML_LiveGapCatchup(const MqlTick &t)
  {
   long msc = GML_TickMsc(t);
   if(g_lastLiveMsc <= 0)
      return;
   long gap = msc - g_lastLiveMsc;
   // OnTick is not called for ticks that arrive while a handler runs: fetch them after a gap
   // or after a long handler (training, replay step), whatever the gap size
   if(gap <= 0 || (gap <= GML_LIVE_GAP_MS && !g_liveGapCheck))
      return;
   g_liveGapCheck = false;
   bool anySynced = false;
   int n = ArraySize(g_obs);
   for(int i = 0; i < n; i++)
     {
      if(g_obsSync[i] == 1)
         anySynced = true;
     }
   if(!anySynced)
      return;
   if(gap > GML_LIVE_GAP_MAX_MS)
     {
      // long interruption: the timer-driven catch-up engine advances these observations
      for(int k = 0; k < n; k++)
         g_obsSync[k] = 0;
      if(!g_rpActive)
         GML_StartCatchup();
      return;
     }
   MqlTick tk[];
   ResetLastError();
   int got = CopyTicksRange(_Symbol, tk, COPY_TICKS_INFO, (ulong)g_lastLiveMsc, (ulong)(msc - 1));
   int gotErr = GetLastError();
   if(got < 0 || gotErr == GML_ERR_HISTORY_TIMEOUT)
     {
      // findings PERS-2 / LRN-2: the skipped ticks could not be fetched (completely) now - the
      // timer-driven catch-up engine advances these observations instead of silently skipping ticks
      for(int k = 0; k < n; k++)
         g_obsSync[k] = 0;
      if(!g_rpActive)
         GML_StartCatchup();
      GML_Event("LIVE_GAP_DEFERRED", StringFormat("ticks %s .. %s not available now (n=%d err=%d) - catch-up engine",
                GML_TSS((datetime)(g_lastLiveMsc / 1000)), GML_TSS((datetime)(msc / 1000)), got, gotErr));
      return;
     }
   if(got == 0)
      return;
   for(int j = 0; j < got; j++)
     {
      long m = GML_TickMsc(tk[j]);
      if(m >= msc)
         break;
      GML_ObsProcessTick(tk[j], 1, false);
     }
  }

void GML_LiveTryCandidate(const MqlTick &t)
  {
   GMLObs ob;
   ZeroMemory(ob);
   string why = "";
   int code = GML_TryEntry(g_cand, t, 0, ob, why);
   if(code == GML_ENTRY_WAIT)
      return;
   g_hasCand = false;
   g_lastSigTime = g_cand.signalBar;
   g_lastSigDir = g_cand.dir;
   g_lastSigHasPred = false;
   g_lastSigPred = 0.0;
   if(code != GML_ENTRY_VALID)
     {
      GML_JournalSignal(t.time, GML_EntryStatusName(code), GML_EntryReasonCode(code), ob, 0.0, 0.0, false);
      g_lastSigDecision = "UNGUELTIG (" + GML_EntryReasonCode(code) + ")";
      g_lastReason = why;
      GML_Verbose(StringFormat("signal %s %s invalid: %s", GML_TS(g_cand.signalBar), GML_DirName(g_cand.dir), why));
      GML_SaveState();               // signal event: persist lastSignalBarEvaluated / lastBarSeen
      GML_UpdatePanel(true);
      return;
     }
   if(ob.dir > 0)
      g_state.lastSignalBarLong = g_cand.signalBar;
   else
      g_state.lastSignalBarShort = g_cand.signalBar;
   if(GML_ObsIdKnown(ob.id))
     {
      GML_Event("OBS_DUPLICATE_SKIPPED", StringFormat("live signal id=%I64d already known", ob.id));
      GML_SaveState();
      return;
     }
   GML_ApplyPolicies(ob, g_cand.decision, false);
   int oi = GML_ObsAdd(ob, 1);
   double lots = 0.0;
   string dwhy = "";
   string code2 = GML_Decide(oi, t, g_cand.decision, lots, dwhy);
   GML_JournalSignal(t.time, "VALID", code2, g_obs[oi], g_obs[oi].sl0, lots, true);
   bool has = false;
   g_lastSigPred = GML_VariantPred(g_obs[oi], has);
   g_lastSigHasPred = has;
   g_lastSigDecision = GML_DecisionText(code2);
   g_lastReason = dwhy;
   if(InpVerboseLog)
      GML_Verbose(StringFormat("VALID %s %s id=%I64d decision=%s (%s)", GML_TS(g_cand.signalBar), GML_DirName(ob.dir),
                               ob.id, code2, dwhy));
   GML_SaveState();
   GML_UpdatePanel(true);
  }

void GML_LiveSignalStep(const MqlTick &t)
  {
   datetime curBar = GML_BarOpen(t.time);
   if((long)g_lastBarOpen <= 0)
     {
      g_lastBarOpen = curBar;        // first tick: only initialize
      return;
     }
   if((long)curBar > (long)g_lastBarOpen)
     {
      g_lastBarOpen = curBar;
      if(g_hasCand)
         GML_LiveTryCandidate(t);     // a candidate of an earlier bar is late by now
      datetime D = curBar;
      datetime B = (datetime)((long)D - 300);
      bool replayOwns = (g_rpActive && g_rpEvalBars);   // the replay evaluates it once it has caught up
      if((long)B > (long)g_state.lastSignalBarEvaluated && !replayOwns && !g_rpSetupPending)
        {
         g_state.lastSignalBarEvaluated = B;
         g_state.lastBarSeen = B;     // finding BND-2: also during a catch-up-only replay
         GMLCand c;
         ZeroMemory(c);
         string why = "";
         if(GML_EvaluateSignalAt(D, g_state.lastSignalBarLong, g_state.lastSignalBarShort, c, why))
           {
            g_cand = c;
            g_hasCand = true;
            g_lastReason = why;
            GML_Verbose(StringFormat("candidate %s: %s", GML_TS(B), why));
           }
         else
           {
            g_lastReason = StringFormat("Kerze %s: %s", GML_TS(B), why);
            GML_Verbose(g_lastReason);
           }
        }
     }
   if(g_hasCand)
      GML_LiveTryCandidate(t);
  }

void GML_ProcessLiveTick(const MqlTick &t)
  {
   if(t.bid <= 0.0 || t.ask <= 0.0)
      return;
   long msc = GML_TickMsc(t);
   GML_UpdatePeriods(t.time, msc);
   GML_CheckFrozenSnapshot(t.time);
   GML_ManagePositions(t);
   if((long)t.time != (long)g_lastPosScan)
     {
      g_lastPosScan = t.time;
      GML_ScanUnknownPositions();
     }
   if(!g_isTester)
      GML_LiveGapCatchup(t);
   GML_ObsProcessTick(t, 1, false);
   if(msc > g_lastLiveMsc)
      g_lastLiveMsc = msc;
   GML_LiveSignalStep(t);
   GML_UpdatePanel(false);
  }

//==================================================================
// PANEL (spec 12)
//==================================================================
void GML_UpdatePanel(const bool force)
  {
   if(!InpShowPanel)
      return;
   if(g_isTester && !g_isVisual)
      return;
   datetime now = TimeCurrent();
   if(!force && (long)now == (long)g_lastPanelTime)
      return;
   g_lastPanelTime = now;
   string nl = "\n";
   string s = StringFormat("GoldMomentumLearner %s | %s | Exit: %s | Variante: %s | Magic %I64d",
                           GML_STRATEGY_VERSION, _Symbol, GML_ExitModeName(), GML_VariantName(), InpMagic);
   // model
   string ms = "Modell: kein bestandenes Modell -> Basisstrategie";
   if(g_hasActive)
      ms = StringFormat("Modell: aktiv v%I64d (akzeptiert %s)", g_mActive.version, GML_TS(g_state.lastAcceptTime));
   if((int)InpVariant == (int)GML_VAR_FROZEN)
     {
      if(g_state.frozenTaken == 0)
         ms = ms + " | eingefroren: noch nicht";
      else
         if(g_hasFrozen)
            ms = ms + StringFormat(" | eingefroren v%I64d", g_mFrozen.version);
         else
            ms = ms + " | eingefroren: kein Modell -> Basisstrategie";
     }
   if((int)InpVariant == (int)GML_VAR_BASELINE)
      ms = ms + " (Variante Basis: Modell nur protokolliert)";
   s = s + nl + ms;
   // learning
   int nextN = InpMinTrainObs;
   if(g_state.lastAttemptN > 0)
      nextN = g_state.lastAttemptN + InpUpdateEveryObs;
   string rp = "fertig";
   if(g_rpActive)
      rp = StringFormat("laeuft (%.0f%%)", GML_ReplayProgress());
   else
      if(g_rpSetupPending)
         rp = "wartet auf den ersten Tick";
   if(g_isTester)
      rp = "aus (Tester)";
   s = s + nl + StringFormat("Lernbeispiele: %d abgeschlossen, %d offen | naechste Pruefung bei %d | Replay: %s",
                             ArraySize(g_ds), ArraySize(g_obs), nextN, rp);
   string la = g_lastAttemptText;
   if(la == "")
      la = "noch keine";
   s = s + nl + "Letzte Pruefung: " + la;
   // last signal
   if((long)g_lastSigTime > 0)
     {
      string pr = "kein Modell";
      if(g_lastSigHasPred)
         pr = StringFormat("geschaetzt %+.2fR", g_lastSigPred);
      s = s + nl + StringFormat("Letztes Signal: %s %s | %s | %s", GML_TS(g_lastSigTime), GML_DirName(g_lastSigDir), pr, g_lastSigDecision);
     }
   else
      s = s + nl + "Letztes Signal: keins";
   string rs = g_lastReason;
   if(rs == "")
      rs = "-";
   s = s + nl + "Grund: " + rs;
   // risk
   double eq = AccountInfoDouble(ACCOUNT_EQUITY);
   double dPct = GML_Div(eq - g_state.dayStartEquity, g_state.dayStartEquity, 0.0) * 100.0;
   double wPct = GML_Div(eq - g_state.weekStartEquity, g_state.weekStartEquity, 0.0) * 100.0;
   string lk = "keine";
   if(g_state.dayLocked != 0 && g_state.weekLocked != 0)
      lk = "Tag+Woche";
   else
      if(g_state.dayLocked != 0)
         lk = "Tag";
      else
         if(g_state.weekLocked != 0)
            lk = "Woche";
   s = s + nl + StringFormat("Risiko: Tag %+.2f%% (Sperre %.1f%%) | Woche %+.2f%% (%.1f%%) | Trades heute %d/%d | Sperre: %s",
                             dPct, InpMaxDailyLossPct, wPct, InpMaxWeeklyLossPct, g_state.tradesToday, InpMaxTradesPerDay, lk);
   // open trade
   string ot = "Offener Trade: keiner";
   int np = ArraySize(g_pos);
   for(int i = 0; i < np; i++)
     {
      if(g_pos[i].stagePending == GML_POS_CLOSED_WAIT)
         continue;
      double px = 0.0;
      double slCur = g_pos[i].slConfirmed;
      if(PositionSelectByTicket(g_pos[i].ticket))
        {
         px = PositionGetDouble(POSITION_PRICE_CURRENT);
         slCur = PositionGetDouble(POSITION_SL);
        }
      double curR = GML_Div((px - g_pos[i].entry) * g_pos[i].dir, g_pos[i].riskDist, 0.0);
      ot = StringFormat("Offener Trade: %s %.2f @ %s | %+.2fR | SL %s | Stufe %d (%s) bestaetigt",
                        GML_DirName(g_pos[i].dir), g_pos[i].lots, GML_P(g_pos[i].entry), curR, GML_P(slCur),
                        g_pos[i].stageConfirmed, GML_StageName(g_pos[i].stageConfirmed));
      if(g_pos[i].stagePending > g_pos[i].stageConfirmed)
         ot = ot + StringFormat(" | ausstehend: Stufe %d", g_pos[i].stagePending);
      break;
     }
   s = s + nl + ot;
   if(g_fillDevCount > 0)
      s = s + nl + StringFormat("Fill-Abweichung real-virtuell: avg %+.2fR (%d Trades)",
                                GML_Div(g_fillDevSum, (double)g_fillDevCount, 0.0), g_fillDevCount);
   else
      s = s + nl + "Fill-Abweichung real-virtuell: noch keine Trades";
   Comment(s);
  }

//==================================================================
// RUN INFO (run_info.csv: key,value)
//==================================================================
void GML_KV(const int h, const string key, const string value)
  {
   FileWriteString(h, key + "," + GML_Clean(value) + "\r\n");
  }

void GML_WriteRunInfo()
  {
   if(!g_folderReady)
      return;
   int h = FileOpen(g_folder + "run_info.csv", FILE_WRITE | FILE_TXT | FILE_ANSI);
   if(h == INVALID_HANDLE)
     {
      GML_Event("FILE_ERROR", StringFormat("cannot write run_info.csv err=%d", GetLastError()));
      return;
     }
   FileWriteString(h, "key,value\r\n");
   GML_KV(h, "strategy_version", GML_STRATEGY_VERSION);
   GML_KV(h, "feature_set", IntegerToString(GML_FEATURE_SET));
   GML_KV(h, "feature_names", StringFormat("%s", GML_FEATURE_NAMES));
   GML_KV(h, "start_time", GML_TSS(TimeCurrent()));
   GML_KV(h, "tester", IntegerToString(g_isTester ? 1 : 0));
   GML_KV(h, "optimization", IntegerToString(g_isOptim ? 1 : 0));
   GML_KV(h, "visual", IntegerToString(g_isVisual ? 1 : 0));
   GML_KV(h, "folder", g_folder);
   GML_KV(h, "nonce", g_nonce);
   // inputs
   GML_KV(h, "InpMagic", IntegerToString(InpMagic));
   GML_KV(h, "InpExitMode", GML_ExitModeTag());
   GML_KV(h, "InpVariant", GML_VariantTag());
   GML_KV(h, "InpRequireGoldSymbol", IntegerToString(InpRequireGoldSymbol ? 1 : 0));
   GML_KV(h, "InpRangeBars", IntegerToString(InpRangeBars));
   GML_KV(h, "InpAtrPeriod", IntegerToString(InpAtrPeriod));
   GML_KV(h, "InpAtrLongPeriod", IntegerToString(InpAtrLongPeriod));
   GML_KV(h, "InpMaxRangeAtr", GML_D(InpMaxRangeAtr, 4));
   GML_KV(h, "InpMinRangeAtr", GML_D(InpMinRangeAtr, 4));
   GML_KV(h, "InpMinBodyAtr", GML_D(InpMinBodyAtr, 4));
   GML_KV(h, "InpMinBodyRatio", GML_D(InpMinBodyRatio, 4));
   GML_KV(h, "InpMinClosePos", GML_D(InpMinClosePos, 4));
   GML_KV(h, "InpMinBreakAtr", GML_D(InpMinBreakAtr, 4));
   GML_KV(h, "InpMaxBreakAtr", GML_D(InpMaxBreakAtr, 4));
   GML_KV(h, "InpEmaPeriod", IntegerToString(InpEmaPeriod));
   GML_KV(h, "InpEmaSlopeBars", IntegerToString(InpEmaSlopeBars));
   GML_KV(h, "InpMinEmaSlopeAtr", GML_D(InpMinEmaSlopeAtr, 4));
   GML_KV(h, "InpSessionStartHour", IntegerToString(InpSessionStartHour));
   GML_KV(h, "InpSessionEndHour", IntegerToString(InpSessionEndHour));
   GML_KV(h, "InpMaxEntryDelaySec", IntegerToString(InpMaxEntryDelaySec));
   GML_KV(h, "InpMaxChaseAtr", GML_D(InpMaxChaseAtr, 4));
   GML_KV(h, "InpMaxSpreadAtr", GML_D(InpMaxSpreadAtr, 4));
   GML_KV(h, "InpMaxSpreadPrice", GML_D(InpMaxSpreadPrice, 4));
   GML_KV(h, "InpSwingStrength", IntegerToString(InpSwingStrength));
   GML_KV(h, "InpStopBufferAtr", GML_D(InpStopBufferAtr, 4));
   GML_KV(h, "InpMinStopAtr", GML_D(InpMinStopAtr, 4));
   GML_KV(h, "InpMaxStopAtr", GML_D(InpMaxStopAtr, 4));
   GML_KV(h, "InpTargetR", GML_D(InpTargetR, 4));
   GML_KV(h, "InpStage1R", GML_D(InpStage1R, 4));
   GML_KV(h, "InpStage2R", GML_D(InpStage2R, 4));
   GML_KV(h, "InpStage3R", GML_D(InpStage3R, 4));
   GML_KV(h, "InpTrailAtrMult", GML_D(InpTrailAtrMult, 4));
   GML_KV(h, "InpBreakEvenExtraPrice", GML_D(InpBreakEvenExtraPrice, 4));
   GML_KV(h, "InpModifyMinIntervalMs", IntegerToString(InpModifyMinIntervalMs));
   GML_KV(h, "InpEmergencyClose", IntegerToString(InpEmergencyClose ? 1 : 0));
   GML_KV(h, "InpCommissionPerLot", GML_D(InpCommissionPerLot, 4));
   GML_KV(h, "InpSlippagePrice", GML_D(InpSlippagePrice, 4));
   GML_KV(h, "InpMaxDeviationPrice", GML_D(InpMaxDeviationPrice, 4));
   GML_KV(h, "InpRiskPercent", GML_D(InpRiskPercent, 4));
   GML_KV(h, "InpMaxTradesPerDay", IntegerToString(InpMaxTradesPerDay));
   GML_KV(h, "InpMaxDailyLossPct", GML_D(InpMaxDailyLossPct, 4));
   GML_KV(h, "InpMaxWeeklyLossPct", GML_D(InpMaxWeeklyLossPct, 4));
   GML_KV(h, "InpMinTrainObs", IntegerToString(InpMinTrainObs));
   GML_KV(h, "InpUpdateEveryObs", IntegerToString(InpUpdateEveryObs));
   GML_KV(h, "InpValidationFrac", GML_D(InpValidationFrac, 4));
   GML_KV(h, "InpMinTrainSamples", IntegerToString(InpMinTrainSamples));
   GML_KV(h, "InpTrainWindowObs", IntegerToString(InpTrainWindowObs));
   GML_KV(h, "InpRidgeLambda", GML_D(InpRidgeLambda, 6));
   GML_KV(h, "InpTargetClipR", GML_D(InpTargetClipR, 4));
   GML_KV(h, "InpModelThresholdR", GML_D(InpModelThresholdR, 4));
   GML_KV(h, "InpGateMinSignals", IntegerToString(InpGateMinSignals));
   GML_KV(h, "InpGateMinTrades", IntegerToString(InpGateMinTrades));
   GML_KV(h, "InpGateMinImproveR", GML_D(InpGateMinImproveR, 4));
   GML_KV(h, "InpGateRequirePositive", IntegerToString(InpGateRequirePositive ? 1 : 0));
   GML_KV(h, "InpGateMaxDDRatio", GML_D(InpGateMaxDDRatio, 4));
   GML_KV(h, "InpGateDDTolR", GML_D(InpGateDDTolR, 4));
   GML_KV(h, "InpGateMinTStat", GML_D(InpGateMinTStat, 4));
   GML_KV(h, "InpBootstrapDays", IntegerToString(InpBootstrapDays));
   GML_KV(h, "InpHoldoutStart", StringFormat("%I64d", (long)InpHoldoutStart));
   GML_KV(h, "InpHoldoutStartText", GML_TSS(InpHoldoutStart));
   GML_KV(h, "InpTradeOnlyHoldout", IntegerToString(InpTradeOnlyHoldout ? 1 : 0));
   GML_KV(h, "InpRunTag", InpRunTag);
   GML_KV(h, "InpReportExtraCost1", GML_D(InpReportExtraCost1, 4));
   GML_KV(h, "InpReportExtraCost2", GML_D(InpReportExtraCost2, 4));
   GML_KV(h, "InpShowPanel", IntegerToString(InpShowPanel ? 1 : 0));
   GML_KV(h, "InpVerboseLog", IntegerToString(InpVerboseLog ? 1 : 0));
   // symbol
   GML_KV(h, "symbol", _Symbol);
   GML_KV(h, "symbol_description", SymbolInfoString(_Symbol, SYMBOL_DESCRIPTION));
   GML_KV(h, "symbol_currency_profit", SymbolInfoString(_Symbol, SYMBOL_CURRENCY_PROFIT));
   GML_KV(h, "digits", IntegerToString(g_digits));
   GML_KV(h, "point", GML_D(g_point, 8));
   GML_KV(h, "tick_size", GML_D(g_tickSize, 8));
   GML_KV(h, "tick_value", GML_D(SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_VALUE), 8));
   GML_KV(h, "contract_size", GML_D(SymbolInfoDouble(_Symbol, SYMBOL_TRADE_CONTRACT_SIZE), 4));
   GML_KV(h, "volume_min", GML_D(g_volMin, 4));
   GML_KV(h, "volume_max", GML_D(g_volMax, 4));
   GML_KV(h, "volume_step", GML_D(g_volStep, 4));
   GML_KV(h, "volume_limit", GML_D(g_volLimit, 4));
   GML_KV(h, "stops_level", IntegerToString(SymbolInfoInteger(_Symbol, SYMBOL_TRADE_STOPS_LEVEL)));
   GML_KV(h, "freeze_level", IntegerToString(SymbolInfoInteger(_Symbol, SYMBOL_TRADE_FREEZE_LEVEL)));
   GML_KV(h, "trade_mode", IntegerToString(SymbolInfoInteger(_Symbol, SYMBOL_TRADE_MODE)));
   GML_KV(h, "filling_mode", IntegerToString(SymbolInfoInteger(_Symbol, SYMBOL_FILLING_MODE)));
   GML_KV(h, "execution_mode", IntegerToString(SymbolInfoInteger(_Symbol, SYMBOL_TRADE_EXEMODE)));
   GML_KV(h, "spread_points", IntegerToString(SymbolInfoInteger(_Symbol, SYMBOL_SPREAD)));
   GML_KV(h, "sessions_defined", IntegerToString(g_sessAny ? 1 : 0));
   // account
   GML_KV(h, "account_currency", AccountInfoString(ACCOUNT_CURRENCY));
   GML_KV(h, "margin_mode", IntegerToString(AccountInfoInteger(ACCOUNT_MARGIN_MODE)));
   GML_KV(h, "netting", IntegerToString(g_isNetting ? 1 : 0));
   if(!g_isTester)
     {
      GML_KV(h, "account_login", IntegerToString(AccountInfoInteger(ACCOUNT_LOGIN)));
      GML_KV(h, "account_server", AccountInfoString(ACCOUNT_SERVER));
     }
   GML_KV(h, "equity_at_start", GML_D(AccountInfoDouble(ACCOUNT_EQUITY), 2));
   FileClose(h);
  }

//==================================================================
// TESTER SUMMARY (spec 11) AND REPORT COPY (spec 8.1)
//==================================================================
string GML_SimLine(const string name, const GMLSimRes &r)
  {
   return StringFormat("%-10s Signale %5d | Trades %5d | Summe %+9.2fR | R/Sig %+.4f | PF %6.2f | MaxDD %7.2fR | Equity-DD %6.2f%% | Endkapital x%.4f",
                       name, r.nSignals, r.trades, r.totalR, r.rps, r.pf, r.maxDD, r.eqMaxDDPct, r.eqFinal);
  }

string GML_SimKV(const string p, const GMLSimRes &r, const double deposit)
  {
   string s = "";
   s = s + StringFormat("%s.signals=%d\r\n", p, r.nSignals);
   s = s + StringFormat("%s.taken=%d\r\n", p, r.taken);
   s = s + StringFormat("%s.trades=%d\r\n", p, r.trades);
   s = s + StringFormat("%s.blocked=%d\r\n", p, r.blocked);
   s = s + StringFormat("%s.total_r=%.6f\r\n", p, r.totalR);
   s = s + StringFormat("%s.r_per_signal=%.6f\r\n", p, r.rps);
   s = s + StringFormat("%s.profit_factor=%.6f\r\n", p, r.pf);
   s = s + StringFormat("%s.max_dd_r=%.6f\r\n", p, r.maxDD);
   s = s + StringFormat("%s.sim_net_profit=%.2f\r\n", p, deposit * (r.eqFinal - 1.0));
   s = s + StringFormat("%s.sim_equity_factor=%.6f\r\n", p, r.eqFinal);
   s = s + StringFormat("%s.sim_max_equity_dd_pct=%.4f\r\n", p, r.eqMaxDDPct);
   s = s + StringFormat("%s.skipped=%d\r\n", p, r.skipped);
   s = s + StringFormat("%s.skipped_winners=%d\r\n", p, r.skipWin);
   s = s + StringFormat("%s.skipped_winners_r=%.6f\r\n", p, r.skipWinR);
   s = s + StringFormat("%s.skipped_losers=%d\r\n", p, r.skipLoss);
   s = s + StringFormat("%s.skipped_losers_r=%.6f\r\n", p, r.skipLossR);
   return s;
  }

void GML_CopyReports()
  {
   if(!g_isTester || g_isOptim || !g_folderReady)
      return;
   string tag = GML_Sanitize(InpRunTag);
   if(tag == "")
      tag = "run";
   string dir = "GML_Reports\\" + tag + "_" + GML_ExitModeTag() + "_" + GML_VariantTag() + "_" + g_nonce;
   FolderCreate("GML_Reports", FILE_COMMON);
   FolderCreate(dir, FILE_COMMON);
   g_reportDir = dir;
   GML_Event("REPORT_COPY", "common folder " + dir);
   string files[];
   int nf = 0;
   ArrayResize(files, 8);
   files[0] = "summary.txt";
   files[1] = "signals.csv";
   files[2] = "observations.csv";
   files[3] = "executions.csv";
   files[4] = "models.csv";
   files[5] = "run_info.csv";
   files[6] = "events.csv";
   nf = 7;
   long maxVer = g_state.modelVersionCounter;
   if(maxVer > 5000)
      maxVer = 5000;
   for(long v = 1; v <= maxVer; v++)
     {
      ArrayResize(files, nf + 1);
      files[nf] = StringFormat("model_v%I64d.txt", v);
      nf++;
     }
   int copied = 0;
   for(int i = 0; i < nf; i++)
     {
      string src = g_folder + files[i];
      if(!FileIsExist(src, 0))
         continue;
      if(FileCopy(src, 0, dir + "\\" + files[i], FILE_COMMON | FILE_REWRITE))
         copied++;
      else
         PrintFormat("GML|FILE_ERROR|copy %s failed err=%d", files[i], GetLastError());
     }
   PrintFormat("GML|REPORT_COPY|%d files -> Common\\Files\\%s", copied, dir);
  }

double OnTester()
  {
   if(!g_initDone)
      return 0.0;
   // holdout observations (all closed observations if no holdout is defined)
   int n = ArraySize(g_ds);
   int idx[];
   ArrayResize(idx, n);
   int m = 0;
   for(int i = 0; i < n; i++)
     {
      if((long)InpHoldoutStart > 0 && g_ds[i].entryMsc / 1000 < (long)InpHoldoutStart)
         continue;
      idx[m] = i;
      m++;
     }
   ArrayResize(idx, m);
   GML_SortIdx(g_ds, idx, m);
   int tB[];
   int tF[];
   int tA[];
   ArrayResize(tB, m);
   ArrayResize(tF, m);
   ArrayResize(tA, m);
   for(int k = 0; k < m; k++)
     {
      tB[k] = 1;
      tF[k] = g_ds[idx[k]].frozenTake;
      tA[k] = g_ds[idx[k]].activeTake;
     }
   GMLSimRes rB;
   GMLSimRes rF;
   GMLSimRes rA;
   GMLSimRes rB1;
   GMLSimRes rF1;
   GMLSimRes rA1;
   GMLSimRes rB2;
   GMLSimRes rF2;
   GMLSimRes rA2;
   ZeroMemory(rB);
   ZeroMemory(rF);
   ZeroMemory(rA);
   ZeroMemory(rB1);
   ZeroMemory(rF1);
   ZeroMemory(rA1);
   ZeroMemory(rB2);
   ZeroMemory(rF2);
   ZeroMemory(rA2);
   double ps[];
   GML_PortfolioSim(g_ds, idx, m, tB, 0.0, rB, ps);
   GML_PortfolioSim(g_ds, idx, m, tF, 0.0, rF, ps);
   GML_PortfolioSim(g_ds, idx, m, tA, 0.0, rA, ps);
   GML_PortfolioSim(g_ds, idx, m, tB, InpReportExtraCost1, rB1, ps);
   GML_PortfolioSim(g_ds, idx, m, tF, InpReportExtraCost1, rF1, ps);
   GML_PortfolioSim(g_ds, idx, m, tA, InpReportExtraCost1, rA1, ps);
   GML_PortfolioSim(g_ds, idx, m, tB, InpReportExtraCost2, rB2, ps);
   GML_PortfolioSim(g_ds, idx, m, tF, InpReportExtraCost2, rF2, ps);
   GML_PortfolioSim(g_ds, idx, m, tA, InpReportExtraCost2, rA2, ps);
   double ret = rA.rps;
   if((int)InpVariant == (int)GML_VAR_BASELINE)
      ret = rB.rps;
   if((int)InpVariant == (int)GML_VAR_FROZEN)
      ret = rF.rps;
   double deposit = TesterStatistics(STAT_INITIAL_DEPOSIT);
   if((long)InpHoldoutStart > 0 && g_folderReady)
     {
      int h = FileOpen(g_folder + "summary.txt", FILE_WRITE | FILE_TXT | FILE_ANSI);
      if(h != INVALID_HANDLE)
        {
         FileWriteString(h, StringFormat("GoldMomentumLearner %s - Testerzusammenfassung\r\n", GML_STRATEGY_VERSION));
         FileWriteString(h, StringFormat("Lauf: %s | Symbol %s | Exit %s | ausgefuehrte Variante %s | Nonce %s\r\n",
                                         InpRunTag, _Symbol, GML_ExitModeName(), GML_VariantName(), g_nonce));
         FileWriteString(h, StringFormat("Abschlusstest ab %s | Beobachtungen im Abschlusstest: %d abgeschlossen, %d am Ende offen (nicht bewertet)\r\n",
                                         GML_TSS(InpHoldoutStart), m, ArraySize(g_obs)));
         FileWriteString(h, StringFormat("Risiko je Trade %.2f%% | Kosten: Kommission %.2f/Lot, Slippage %.3f\r\n",
                                         InpRiskPercent, InpCommissionPerLot, InpSlippagePrice));
         FileWriteString(h, "\r\nPortfolio-Simulation (gleiche Regeln fuer alle Varianten):\r\n");
         FileWriteString(h, GML_SimLine("BASIS", rB) + "\r\n");
         FileWriteString(h, GML_SimLine("EINGEFR.", rF) + "\r\n");
         FileWriteString(h, GML_SimLine("ADAPTIV", rA) + "\r\n");
         FileWriteString(h, StringFormat("Simulierter Nettogewinn (Start %.2f): Basis %.2f | Eingefroren %.2f | Adaptiv %.2f\r\n", deposit,
                                         deposit * (rB.eqFinal - 1.0), deposit * (rF.eqFinal - 1.0), deposit * (rA.eqFinal - 1.0)));
         FileWriteString(h, "\r\nVom Filter ausgelassene Basissignale (Gewinner / Verlierer, Summe R):\r\n");
         FileWriteString(h, StringFormat("EINGEFR.  %d ausgelassen: %d Gewinner (%+.2fR) / %d Verlierer (%+.2fR)\r\n",
                                         rF.skipped, rF.skipWin, rF.skipWinR, rF.skipLoss, rF.skipLossR));
         FileWriteString(h, StringFormat("ADAPTIV   %d ausgelassen: %d Gewinner (%+.2fR) / %d Verlierer (%+.2fR)\r\n",
                                         rA.skipped, rA.skipWin, rA.skipWinR, rA.skipLoss, rA.skipLossR));
         FileWriteString(h, StringFormat("\r\nKostensensitivitaet (Zusatzkosten je Trade in Preis):\r\n"));
         FileWriteString(h, StringFormat("+%.2f: Basis %+.2fR (%+.4f/Sig) | Eingefroren %+.2fR (%+.4f/Sig) | Adaptiv %+.2fR (%+.4f/Sig)\r\n",
                                         InpReportExtraCost1, rB1.totalR, rB1.rps, rF1.totalR, rF1.rps, rA1.totalR, rA1.rps));
         FileWriteString(h, StringFormat("+%.2f: Basis %+.2fR (%+.4f/Sig) | Eingefroren %+.2fR (%+.4f/Sig) | Adaptiv %+.2fR (%+.4f/Sig)\r\n",
                                         InpReportExtraCost2, rB2.totalR, rB2.rps, rF2.totalR, rF2.rps, rA2.totalR, rA2.rps));
         FileWriteString(h, "\r\nMT5-Tester (ausgefuehrte Variante, echte Trades):\r\n");
         FileWriteString(h, StringFormat("Gewinn %.2f | PF %.2f | Trades %.0f | Equity-DD %.2f%% (%.2f) | Startkapital %.2f\r\n",
                                         TesterStatistics(STAT_PROFIT), TesterStatistics(STAT_PROFIT_FACTOR), TesterStatistics(STAT_TRADES),
                                         TesterStatistics(STAT_EQUITY_DDREL_PERCENT), TesterStatistics(STAT_EQUITY_DD), deposit));
         FileWriteString(h, StringFormat("Modell-Updates im Abschlusstest: %d Pruefungen, %d akzeptiert | gesamt %d/%d | eingefroren v%I64d\r\n",
                                         g_hoAttempts, g_hoAccepts, g_state.attemptCount, g_state.acceptedCount, g_state.frozenVersion));
         FileWriteString(h, StringFormat("OnTester-Rueckgabe (R je Basissignal der ausgefuehrten Variante): %.6f\r\n", ret));
         // machine readable block
         FileWriteString(h, "\r\n[data]\r\n");
         FileWriteString(h, StringFormat("run_tag=%s\r\nexit_mode=%s\r\nvariant=%s\r\nholdout_start=%I64d\r\nholdout_signals=%d\r\nopen_at_end=%d\r\n",
                                         InpRunTag, GML_ExitModeTag(), GML_VariantTag(), (long)InpHoldoutStart, m, ArraySize(g_obs)));
         FileWriteString(h, GML_SimKV("BASELINE", rB, deposit));
         FileWriteString(h, GML_SimKV("FROZEN", rF, deposit));
         FileWriteString(h, GML_SimKV("ADAPTIVE", rA, deposit));
         FileWriteString(h, StringFormat("cost1=%.4f\r\nBASELINE.cost1_total_r=%.6f\r\nBASELINE.cost1_rps=%.6f\r\nFROZEN.cost1_total_r=%.6f\r\nFROZEN.cost1_rps=%.6f\r\nADAPTIVE.cost1_total_r=%.6f\r\nADAPTIVE.cost1_rps=%.6f\r\n",
                                         InpReportExtraCost1, rB1.totalR, rB1.rps, rF1.totalR, rF1.rps, rA1.totalR, rA1.rps));
         FileWriteString(h, StringFormat("cost2=%.4f\r\nBASELINE.cost2_total_r=%.6f\r\nBASELINE.cost2_rps=%.6f\r\nFROZEN.cost2_total_r=%.6f\r\nFROZEN.cost2_rps=%.6f\r\nADAPTIVE.cost2_total_r=%.6f\r\nADAPTIVE.cost2_rps=%.6f\r\n",
                                         InpReportExtraCost2, rB2.totalR, rB2.rps, rF2.totalR, rF2.rps, rA2.totalR, rA2.rps));
         FileWriteString(h, StringFormat("tester.profit=%.2f\r\ntester.profit_factor=%.4f\r\ntester.trades=%.0f\r\ntester.equity_dd_pct=%.4f\r\ntester.equity_dd=%.2f\r\ntester.initial_deposit=%.2f\r\n",
                                         TesterStatistics(STAT_PROFIT), TesterStatistics(STAT_PROFIT_FACTOR), TesterStatistics(STAT_TRADES),
                                         TesterStatistics(STAT_EQUITY_DDREL_PERCENT), TesterStatistics(STAT_EQUITY_DD), deposit));
         FileWriteString(h, StringFormat("holdout_attempts=%d\r\nholdout_accepted=%d\r\ntotal_attempts=%d\r\ntotal_accepted=%d\r\nfrozen_version=%I64d\r\nontester_return=%.6f\r\n",
                                         g_hoAttempts, g_hoAccepts, g_state.attemptCount, g_state.acceptedCount, g_state.frozenVersion, ret));
         FileClose(h);
        }
      else
         GML_Event("FILE_ERROR", StringFormat("cannot write summary.txt err=%d", GetLastError()));
      GML_Event("TESTER_SUMMARY", StringFormat("holdout signals %d: base %+.4f frozen %+.4f adaptive %+.4f R/Sig, return %.4f",
                                               m, rB.rps, rF.rps, rA.rps, ret));
     }
   GML_SaveState();
   GML_CopyReports();
   return ret;
  }

//==================================================================
// INITIALIZATION HELPERS
//==================================================================
string GML_ValidateInputs()
  {
   if(InpMagic <= 0)
      return "InpMagic muss > 0 sein";
   if(InpRangeBars < 3 || InpRangeBars > GML_MAX_RANGE)
      return StringFormat("InpRangeBars muss in [3,%d] liegen", GML_MAX_RANGE);
   if(InpAtrPeriod < 1 || InpAtrPeriod > 1000)
      return "InpAtrPeriod ungueltig";
   if(InpAtrLongPeriod < 1 || InpAtrLongPeriod > 5000)
      return "InpAtrLongPeriod ungueltig";
   if(InpMaxRangeAtr <= 0.0 || InpMinRangeAtr < 0.0 || InpMinRangeAtr >= InpMaxRangeAtr)
      return "Spannengrenzen ungueltig (0 <= Min < Max)";
   if(InpMinBodyAtr < 0.0 || InpMinBodyRatio < 0.0 || InpMinBodyRatio > 1.0)
      return "Koerperbedingungen ungueltig";
   if(InpMinClosePos < 0.0 || InpMinClosePos > 1.0)
      return "InpMinClosePos muss in [0,1] liegen";
   if(InpMinBreakAtr < 0.0 || InpMaxBreakAtr <= InpMinBreakAtr)
      return "Ausbruchsgrenzen ungueltig (0 <= Min < Max)";
   if(InpEmaPeriod < 2 || InpEmaPeriod > 1000)
      return "InpEmaPeriod ungueltig";
   if(InpEmaSlopeBars < 1 || InpEmaSlopeBars > InpEmaPeriod * 5)
      return "InpEmaSlopeBars ungueltig";
   if(InpMinEmaSlopeAtr < 0.0)
      return "InpMinEmaSlopeAtr muss >= 0 sein";
   if(InpSessionStartHour < 0 || InpSessionStartHour > 23 || InpSessionEndHour < 1 || InpSessionEndHour > 24 ||
      InpSessionStartHour >= InpSessionEndHour)
      return "Signalzeit ungueltig (0 <= Start < Ende <= 24)";
   if(InpMaxEntryDelaySec < 0 || InpMaxEntryDelaySec > 240)
      return "InpMaxEntryDelaySec muss in [0,240] liegen";
   if(InpMaxChaseAtr < 0.0 || InpMaxSpreadAtr <= 0.0 || InpMaxSpreadPrice < 0.0)
      return "Einstiegsgrenzen ungueltig";
   if(InpSwingStrength < 1 || InpSwingStrength >= InpRangeBars)
      return "InpSwingStrength muss in [1, RangeBars-1] liegen";
   if(InpStopBufferAtr < 0.0 || InpMinStopAtr <= 0.0 || InpMaxStopAtr <= InpMinStopAtr)
      return "Stopgrenzen ungueltig (Puffer >= 0, 0 < Min < Max)";
   if(InpTargetR <= 0.0)
      return "InpTargetR muss > 0 sein";
   if(InpStage1R <= 0.0 || InpStage2R <= InpStage1R || InpStage3R <= InpStage2R)
      return "Stufen muessen steigend sein (0 < Stufe1 < Stufe2 < Stufe3)";
   if(InpTrailAtrMult <= 0.0 || InpBreakEvenExtraPrice < 0.0 || InpModifyMinIntervalMs < 0)
      return "Ausstiegsparameter ungueltig";
   if(InpCommissionPerLot < 0.0 || InpSlippagePrice < 0.0 || InpMaxDeviationPrice < 0.0)
      return "Kostenparameter ungueltig";
   if(InpRiskPercent <= 0.0 || InpRiskPercent > 5.0)
      return "InpRiskPercent muss in (0,5] liegen";
   if(InpMaxTradesPerDay < 1 || InpMaxDailyLossPct <= 0.0 || InpMaxWeeklyLossPct <= 0.0)
      return "Risikogrenzen ungueltig";
   if(InpMinTrainObs < 20 || InpUpdateEveryObs < 1)
      return "Trainingsplan ungueltig";
   if(InpValidationFrac < 0.1 || InpValidationFrac > 0.5)
      return "InpValidationFrac muss in [0.1,0.5] liegen";
   if(InpMinTrainSamples < 2 * GML_NF)
      return StringFormat("InpMinTrainSamples muss >= %d sein", 2 * GML_NF);
   if(InpTrainWindowObs < 0 || (InpTrainWindowObs > 0 && InpTrainWindowObs < InpMinTrainSamples))
      return "InpTrainWindowObs muss 0 oder >= InpMinTrainSamples sein";
   if(InpRidgeLambda < 0.0 || InpTargetClipR < 0.0)
      return "Lambda/Kappung muessen >= 0 sein";
   if(InpGateMinSignals < 1 || InpGateMinTrades < 1 || InpGateMaxDDRatio <= 0.0 || InpGateDDTolR < 0.0)
      return "Pruefparameter ungueltig";
   if(InpBootstrapDays < 0 || InpBootstrapDays > 3650)
      return "InpBootstrapDays muss in [0,3650] liegen";
   if((long)InpHoldoutStart < 0)
      return "InpHoldoutStart ungueltig";
   if(InpReportExtraCost1 < 0.0 || InpReportExtraCost2 < 0.0)
      return "Report-Zusatzkosten muessen >= 0 sein";
   return "";
  }

void GML_ResetGlobals()
  {
   g_folderReady = false;
   g_initDone = false;
   g_folder = "";
   g_nonce = "";
   g_reportDir = "";
   ArrayResize(g_obs, 0);
   ArrayResize(g_obsSync, 0);
   ArrayResize(g_ds, 0);
   ArrayResize(g_dsIds, 0);
   ArrayResize(g_pos, 0);
   ArrayResize(g_missTicket, 0);
   ArrayResize(g_missSince, 0);
   ZeroMemory(g_state);
   ZeroMemory(g_mActive);
   ZeroMemory(g_mFrozen);
   g_hasActive = false;
   g_hasFrozen = false;
   g_lastBarOpen = 0;
   ZeroMemory(g_cand);
   g_hasCand = false;
   g_lastLiveMsc = 0;
   g_liveGapCheck = false;
   g_lastPosScan = 0;
   g_rpActive = false;
   g_rpSetupPending = false;
   g_rpIsBootstrap = false;
   g_rpEvalBars = false;
   g_rpMinBar = 0;
   g_rpEnd = 0;
   g_rpEnd0 = 0;
   g_rpTickRetries = 0;
   g_rpStartMsc = 0;
   g_rpCursorMsc = 0;
   g_rpWindowMs = GML_REPLAY_WINDOW_MS;
   g_rpLastBarOpen = 0;
   ZeroMemory(g_rpCand);
   g_rpHasCand = false;
   g_rpLastSigLong = 0;
   g_rpLastSigShort = 0;
   g_rpRetries = 0;
   g_rpObsCreated = 0;
   g_rpSignals = 0;
   g_lastPanelTime = 0;
   g_lastSigTime = 0;
   g_lastSigDir = 0;
   g_lastSigPred = 0.0;
   g_lastSigHasPred = false;
   g_lastSigDecision = "";
   g_lastReason = "";
   g_lastAttemptText = "";
   g_fillDevSum = 0.0;
   g_fillDevCount = 0;
   g_hoAttempts = 0;
   g_hoAccepts = 0;
  }

void GML_CreateFolderPath(const string path)
  {
   string cur = "";
   int start = 0;
   int guard = 0;
   while(guard < 32)
     {
      guard++;
      int p = StringFind(path, "\\", start);
      string part = "";
      if(p < 0)
         part = StringSubstr(path, start);
      else
         part = StringSubstr(path, start, p - start);
      if(part != "")
        {
         if(cur == "")
            cur = part;
         else
            cur = cur + "\\" + part;
         FolderCreate(cur, 0);
        }
      if(p < 0)
         break;
      start = p + 1;
     }
  }

bool GML_SetupFolder()
  {
   string base = "";
   if(g_isTester)
     {
      g_nonce = GML_Hex(GetTickCount64()) + GML_Hex(GetMicrosecondCount() & 0xFFFFFF);
      string tag = GML_Sanitize(InpRunTag);
      if(tag == "")
         tag = "run";
      base = "GMLT\\" + tag + "_" + g_nonce;
     }
   else
     {
      g_nonce = "";
      string company = AccountInfoString(ACCOUNT_COMPANY);
      string server = AccountInfoString(ACCOUNT_SERVER);
      string brokerTag = GML_Sanitize(StringSubstr(company, 0, 16)) + "_" + GML_Hex((ulong)GML_CrcString(company + "|" + server));
      string login = IntegerToString(AccountInfoInteger(ACCOUNT_LOGIN));
      string key = StringFormat("%s_%s_S%s_M%I64d", GML_Sanitize(_Symbol), GML_ExitModeTag(), GML_STRAT_TAG, InpMagic);
      base = "GML\\" + brokerTag + "\\" + login + "\\" + key;
     }
   GML_CreateFolderPath(base);
   g_folder = base + "\\";
   g_folderReady = true;
   // probe write access
   string probe = g_folder + "probe.tmp";
   int h = FileOpen(probe, FILE_WRITE | FILE_BIN);
   if(h == INVALID_HANDLE)
     {
      g_folderReady = false;
      PrintFormat("GML|FILE_ERROR|data folder %s not writable err=%d", g_folder, GetLastError());
      return false;
     }
   FileClose(h);
   FileDelete(probe, 0);
   return true;
  }

// remove open observations that are already in the dataset or duplicated / corrupt
void GML_CleanOpenObservations()
  {
   for(int i = ArraySize(g_obs) - 1; i >= 0; i--)
     {
      bool drop = false;
      string why = "";
      if(GML_IdContains(g_obs[i].id))
        {
         drop = true;
         why = "already in dataset";
        }
      else
         if(g_obs[i].status != 0 || g_obs[i].riskDist <= 0.0 || (g_obs[i].dir != 1 && g_obs[i].dir != -1) ||
            !MathIsValidNumber(g_obs[i].sl) || !MathIsValidNumber(g_obs[i].entry))
           {
            drop = true;
            why = "invalid record";
           }
         else
           {
            for(int k = 0; k < i; k++)
              {
               if(g_obs[k].id == g_obs[i].id)
                 {
                  drop = true;
                  why = "duplicate open observation";
                  break;
                 }
              }
           }
      if(drop)
        {
         GML_Event("OBS_DUPLICATE_SKIPPED", StringFormat("open id=%I64d dropped: %s", g_obs[i].id, why));
         GML_ObsRemoveAt(i);
        }
     }
  }

void GML_LoadModels()
  {
   g_hasActive = false;
   ZeroMemory(g_mActive);
   GMLModel ma;
   ZeroMemory(ma);
   int ra = GML_LoadModelSlot("model_active.bin", "model_active.mir", "model_prev.bin", "MODEL_ACTIVE", ma);
   if(ra == 0 && ma.version > 0 && ma.accepted != 0)
     {
      g_mActive = ma;
      g_hasActive = true;
      if(ma.version != g_state.activeVersion)
        {
         GML_Event("MODEL_ACTIVE_VERSION_SYNC", StringFormat("state v%I64d -> file v%I64d", g_state.activeVersion, ma.version));
         g_state.activeVersion = ma.version;
        }
     }
   else
      if(ra == 2 || (ra == 1 && g_state.activeVersion > 0) || (ra == 0 && g_state.activeVersion > 0))
        {
         GML_Event("MODEL_CORRUPT_ALL_BASELINE", StringFormat("active model v%I64d not loadable (status %d) -> base strategy",
                                                              g_state.activeVersion, ra));
         g_state.activeVersion = 0;
        }
   g_hasFrozen = false;
   ZeroMemory(g_mFrozen);
   // finding PERS-3: state lost (state.bin and mirror unreadable) but the frozen snapshot files exist:
   // the snapshot is taken once and must never be replaced by a later model
   if(g_state.frozenTaken == 0 && g_folderReady &&
      (FileIsExist(g_folder + "model_frozen.bin", 0) || FileIsExist(g_folder + "model_frozen.mir", 0)))
     {
      g_state.frozenTaken = 1;
      GML_Event("FROZEN_SLOT_KEPT", "state without frozen flag but model_frozen.* exists: snapshot kept, not retaken");
     }
   if(g_state.frozenTaken != 0)
     {
      GMLModel mf;
      ZeroMemory(mf);
      int rf = GML_LoadModelSlot("model_frozen.bin", "model_frozen.mir", "", "MODEL_FROZEN", mf);
      if(rf == 0)
        {
         g_mFrozen = mf;
         g_hasFrozen = (mf.version > 0 && mf.accepted != 0);
         g_state.frozenVersion = mf.version;
        }
      else
         GML_Event("MODEL_CORRUPT_ALL_BASELINE", StringFormat("frozen snapshot not loadable (status %d) -> frozen policy = base strategy", rf));
     }
   // version counter must never reuse numbers
   if(g_state.modelVersionCounter < g_state.activeVersion)
      g_state.modelVersionCounter = g_state.activeVersion;
   if(g_hasFrozen && g_state.modelVersionCounter < g_mFrozen.version)
      g_state.modelVersionCounter = g_mFrozen.version;
   // a lost state must not reuse the numbers of rejected candidates either (model_v<N>.txt exists)
   if(g_folderReady)
     {
      int guard = 0;
      while(guard < 100000 && FileIsExist(g_folder + StringFormat("model_v%I64d.txt", g_state.modelVersionCounter + 1), 0))
        {
         g_state.modelVersionCounter++;
         guard++;
        }
     }
  }

// average real-virtual deviation from executions.csv (panel statistic)
void GML_LoadFillStats()
  {
   g_fillDevSum = 0.0;
   g_fillDevCount = 0;
   string path = g_folder + "executions.csv";
   if(!FileIsExist(path, 0))
      return;
   int h = FileOpen(path, FILE_READ | FILE_TXT | FILE_ANSI | FILE_SHARE_READ);
   if(h == INVALID_HANDLE)
      return;
   int lineNo = 0;
   while(!FileIsEnding(h) && lineNo < 1000000)
     {
      string line = FileReadString(h);
      lineNo++;
      if(lineNo == 1 || line == "")
         continue;
      string f = GML_CsvField(line, 19);
      StringReplace(f, "\r", "");
      if(f == "")
         continue;
      g_fillDevSum += StringToDouble(f);
      g_fillDevCount++;
     }
   FileClose(h);
  }

void GML_InitAttemptText()
  {
   g_lastAttemptText = "";
   if(g_hasActive)
      g_lastAttemptText = StringFormat("%s v%I64d akzeptiert (Kand %+.2fR/Sig, Basis %+.2fR/Sig, DD %.1fR/%.1fR)",
                                       GML_TS(g_state.lastAcceptTime), g_mActive.version, g_mActive.valRPerSigCand,
                                       g_mActive.valRPerSigBase, g_mActive.valDDCand, g_mActive.valDDBase);
   if(g_state.attemptCount > 0 && (long)g_state.lastAttemptTime > (long)g_state.lastAcceptTime)
      g_lastAttemptText = StringFormat("%s v%I64d abgelehnt (Details in models.csv)", GML_TS(g_state.lastAttemptTime),
                                       g_state.modelVersionCounter);
  }

//==================================================================
// EVENT HANDLERS
//==================================================================
int OnInit()
  {
   GML_ResetGlobals();
   string bad = GML_ValidateInputs();
   if(bad != "")
     {
      Print("GML|INIT_PARAMETERS_INCORRECT|" + bad);
      return INIT_PARAMETERS_INCORRECT;
     }
   if(InpRequireGoldSymbol && !GML_IsGoldSymbol(_Symbol))
     {
      Print("GML|INIT_FAILED|Symbol " + _Symbol + " ist kein Goldsymbol (XAU/GOLD)");
      return INIT_FAILED;
     }
   GML_CrcInit();
   g_isTester = (MQLInfoInteger(MQL_TESTER) != 0);
   g_isOptim = (MQLInfoInteger(MQL_OPTIMIZATION) != 0);
   g_isVisual = (MQLInfoInteger(MQL_VISUAL_MODE) != 0);
   // symbol properties
   g_point = SymbolInfoDouble(_Symbol, SYMBOL_POINT);
   if(g_point <= 0.0)
      g_point = _Point;
   g_digits = (int)SymbolInfoInteger(_Symbol, SYMBOL_DIGITS);
   g_tickSize = SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_SIZE);
   if(g_tickSize <= 0.0)
      g_tickSize = g_point;
   g_tickValue = SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_VALUE);
   g_volMin = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_MIN);
   g_volMax = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_MAX);
   g_volStep = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_STEP);
   g_volLimit = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_LIMIT);
   if(g_point <= 0.0 || g_volStep <= 0.0)
     {
      Print("GML|INIT_FAILED|Symboleigenschaften ungueltig (Point/Volumenschritt)");
      return INIT_FAILED;
     }
   long mm = AccountInfoInteger(ACCOUNT_MARGIN_MODE);
   g_isNetting = (mm == (long)ACCOUNT_MARGIN_MODE_RETAIL_NETTING || mm == (long)ACCOUNT_MARGIN_MODE_EXCHANGE);
   GML_InitSessions();
   if(!GML_SetupFolder())
      return INIT_FAILED;
   // persistent data
   GML_DatasetLoad();
   GML_LoadState();
   GML_LoadModels();
   GML_CleanOpenObservations();
   if(g_isTester)
      GML_MarkAllSynced();
   // frozen snapshot at the first OnInit (no holdout, FROZEN variant)
   if(g_state.frozenTaken == 0 && (long)InpHoldoutStart == 0 && (int)InpVariant == (int)GML_VAR_FROZEN)
      GML_TakeFrozenSnapshot("first OnInit (no holdout)");
   GML_ReconcilePositions();
   GML_SyncTradesToday();
   if(g_isTester)
     {
      datetime now = TimeCurrent();
      if((long)now > 0)
         g_lastBarOpen = GML_BarOpen(now);
     }
   else
      g_rpSetupPending = true;       // replay horizon from the first fresh tick (OnTick), not from a cached quote
   GML_LoadFillStats();
   GML_InitAttemptText();
   GML_WriteRunInfo();
   g_initDone = true;
   GML_Event("INIT", StringFormat("v%s %s exit=%s variant=%s tester=%d netting=%d folder=%s dataset=%d open=%d positions=%d model=v%I64d frozen=%d",
                                  GML_STRATEGY_VERSION, _Symbol, GML_ExitModeTag(), GML_VariantTag(), (g_isTester ? 1 : 0),
                                  (g_isNetting ? 1 : 0), g_folder, ArraySize(g_ds), ArraySize(g_obs), ArraySize(g_pos),
                                  g_state.activeVersion, g_state.frozenTaken));
   if(!g_isTester)
      EventSetTimer(1);
   GML_SaveState();
   GML_MaybeTrain();
   GML_UpdatePanel(true);
   return INIT_SUCCEEDED;
  }

void OnDeinit(const int reason)
  {
   EventKillTimer();
   if(g_initDone && g_folderReady)
     {
      GML_SaveState();
      GML_Event("DEINIT", StringFormat("reason=%d open obs=%d dataset=%d", reason, ArraySize(g_obs), ArraySize(g_ds)));
     }
   g_initDone = false;
   Comment("");
  }

void OnTick()
  {
   if(!g_initDone)
      return;
   MqlTick t;
   ZeroMemory(t);
   if(!SymbolInfoTick(_Symbol, t))
      return;
   if(g_rpSetupPending && t.bid > 0.0 && t.ask > 0.0)
      GML_ReplaySetup(t.time);
   GML_ProcessLiveTick(t);
  }

void OnTimer()
  {
   if(!g_initDone)
      return;
   if(g_rpActive)
      GML_ReplayStep();
   GML_UpdatePanel(false);
  }
//+------------------------------------------------------------------+
