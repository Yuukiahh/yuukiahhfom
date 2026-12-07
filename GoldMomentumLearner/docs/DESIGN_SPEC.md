# GoldMomentumLearner – Binding Design Specification (v1.0)

This document is the single source of truth for all components:

* `GoldMomentumLearner.mq5` – the MetaTrader 5 Expert Advisor (EA)
* `tools/mt5sim/` – a C++ MT5 emulation layer that translates the **unmodified** `.mq5`
  into C++, compiles it and runs it against a simulated broker/terminal
* `tools/report/` – report generator for tester / simulation output
* `tester/` – MT5 Strategy Tester configurations for the real-tick evaluation

All numbers below are DEFAULTS of inputs unless stated "fixed".

---------------------------------------------------------------------------------------------
## 0. Glossary / conventions

* `dir` = +1 long, -1 short.
* Server time = `TimeCurrent()` (seconds, `datetime`). Tick time in ms = `MqlTick.time_msc`.
* M5 bar with open time `T` is *closed* at `T+300`. "Decision time" of a signal bar opened at `T`
  is `T+300` (= open time of the next bar).
* Bars are Bid-based (MT5 default for CFD/FX). Long positions are opened at Ask and closed at Bid;
  short positions opened at Bid and closed at Ask. Broker SL/TP of a long position trigger on Bid,
  of a short position on Ask. The spread is therefore paid exactly once through these prices and is
  **never** subtracted additionally.
* `price units` = quote currency per ounce (USD for XAUUSD). All price-like inputs are expressed in
  price units (not points), because gold symbols have 2 or 3 digits depending on the broker.
* `atrRef` = reference ATR of a signal (definition in §2.2). Every ATR-relative threshold and feature
  of a signal uses `atrRef`.
* 1R of a trade = `|entryPrice - initialSL|` (price units) where `entryPrice` is the ACTUAL entry
  price (real fill for real trades; modeled fill for virtual trades). Money value of 1R for a real
  position = `lots * riskDist * vpu` with `vpu` = money per 1.0 price unit per 1.0 lot (from
  `OrderCalcProfit`). Net R = net money result (profit + commission + swap + fee) / money value of 1R.

---------------------------------------------------------------------------------------------
## 1. Inputs (exact names, types, defaults)

Use `input group "..."` headers. Every input has a trailing `//` comment (shown in MT5 UI). Text in
the .mq5 must be **ASCII only** (no umlauts; write "ae/oe/ue").

```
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
```

Enums (defined in the EA before the inputs):
```
enum ENUM_GML_EXIT_MODE { GML_EXIT_TREND_RUNNER = 0, // Trend-Runner
                          GML_EXIT_FIXED_TARGET = 1  // Festes Ziel 3R
                        };
enum ENUM_GML_VARIANT   { GML_VAR_BASELINE = 0, // Basisstrategie (kein Lernfilter)
                          GML_VAR_FROZEN   = 1, // Eingefrorenes Modell
                          GML_VAR_ADAPTIVE = 2  // Weiterlernendes Modell
                        };
```

Validation in `OnInit`: invalid inputs → `INIT_PARAMETERS_INCORRECT` (e.g. RangeBars<3, risk<=0 or >5,
ValidationFrac not in [0.1,0.5], stage thresholds not increasing, MaxStopAtr<=MinStopAtr ...).

---------------------------------------------------------------------------------------------
## 2. Strategy (base rules) – "valid base signal"

### 2.1 Trigger timing
* On every tick compute `curBarOpen = tick.time - tick.time % 300`. If `curBarOpen > g_lastBarOpen`
  a new M5 bar started → evaluate the bar with open time `curBarOpen-300` as signal bar
  (decision time `D = curBarOpen`). Only evaluate if that bar exists (no gap: last closed bar open
  time must equal `D-300`); otherwise no signal.
* Never evaluate a signal bar twice: persisted `g_state.lastSignalBarEvaluated`.
* The evaluation produces at most one *pending candidate*. The candidate is checked for entry on the
  **first tradable tick** at or after `D` (normally the same tick). Tradable = bid>0, ask>bid, and the
  tick time lies inside a trade session of the symbol (`SymbolInfoSessionTrade`; if the symbol
  defines no session at all for that weekday → treat as not tradable on that day; if the broker
  defines no sessions for any day → treat as always tradable).
  If no tradable tick occurs until `D + InpMaxEntryDelaySec` → discard as `LATE` (not a valid base signal).

### 2.2 Data used at decision time `D` (no look-ahead)
* M5 bars: the `NB = InpRangeBars + InpAtrLongPeriod + 40` most recent bars with open time `<= D-300`,
  copied with `CopyRates(_Symbol, PERIOD_M5, D-300, NB, r5)` (oldest first). Discard any element with
  `time + 300 > D` (defensive). Require `r5[n-1].time == D-300` and enough bars, else no signal.
* Index names (oldest-first array, `n = ArraySize(r5)`): signal bar `s = n-1`; range bars
  `s-InpRangeBars .. s-1`; pre-range bar `p = s-InpRangeBars-1`.
* `rangeHigh = max(high)`, `rangeLow = min(low)` over the range bars, `rangeW = rangeHigh-rangeLow`.
* ATR(k) at bar `i` = simple mean of True Range over bars `i-k+1 .. i`, TR(j) =
  `max(high[j],close[j-1]) - min(low[j],close[j-1])` (needs `j-1 >= 0`). This equals the MT5 iATR
  definition (SMA of TR).
* `atrRef = ATR(InpAtrPeriod) at bar p` ("ATR before the range"). `atrLong = ATR(InpAtrLongPeriod) at p`.
  Require `atrRef > 0`.
* M15: `CopyRates(_Symbol, PERIOD_M15, D-900, NB15, r15)` with `NB15 = InpEmaPeriod*6 + 20`. Drop
  elements with `time + 900 > D`. Last element `q = n15-1` = last CLOSED M15 bar. Require
  `D - (r15[q].time+900) < 900` (fresh), else no signal.
* EMA on M15 closes: seed = SMA of the first `InpEmaPeriod` closes, then
  `ema = ema + (2/(P+1))*(close-ema)` up to `q`. Keep `ema[q]` and `ema[q-InpEmaSlopeBars]`.
  `atr15 = ATR(InpAtrPeriod) on M15 at q`.

### 2.3 Signal conditions (long; short is the exact mirror)
Signal bar `o,h,l,c` = `r5[s]`, `barRange = h-l` (>0 required), `body = |c-o|`.
1. Range tight: `rangeW <= InpMaxRangeAtr*atrRef` and `rangeW >= InpMinRangeAtr*atrRef`.
2. Breakout close: `c > rangeHigh` (short: `c < rangeLow`).
3. Distance to breakout level: `brk = (c-rangeHigh)/atrRef` in `[InpMinBreakAtr, InpMaxBreakAtr]`
   (short: `(rangeLow-c)/atrRef`).
4. Body: bullish bar (`c>o`), `body >= InpMinBodyAtr*atrRef`, `body/barRange >= InpMinBodyRatio`.
5. Close position: `(c-l)/barRange >= InpMinClosePos` (short: `(h-c)/barRange`).
6. Trend M15: `r15[q].close > ema[q]` AND `ema[q] - ema[q-InpEmaSlopeBars] > InpMinEmaSlopeAtr*atr15`
   (strictly rising; short: close below a strictly falling EMA).
7. Session hours: hour of `D` (server) in `[InpSessionStartHour, InpSessionEndHour)`.
8. One entry per breakout: the oldest range bar must have open time `> g_state.lastSignalBar[dir]`
   (= open time of the last bar that produced a valid base signal in that direction). Only one
   direction can fire per bar (a bar cannot close above the high and below the low).

If any condition fails → record "no signal" with a concrete German reason for the panel (e.g.
`"Spanne zu breit: 2.61 ATR > 2.20"`, `"Kein Ausbruch"`, `"M15-Trend nicht bestaetigt"`) – do **not**
write a CSV row for ordinary non-signals (too many).

### 2.4 Structure stop (computed at the entry tick, needs entry price)
Long: candidates are confirmed swing lows `i` in `[s-InpRangeBars, s-InpSwingStrength]`:
`low[i] < low[i-k]` and `low[i] <= low[i+k]` for `k=1..InpSwingStrength` (all indices valid and `<= s`).
Iterate from most recent (`i` large) to oldest. For each: `sl = low[i] - InpStopBufferAtr*atrRef`,
`risk = entry - sl`. Accept the first with `InpMinStopAtr*atrRef <= risk <= InpMaxStopAtr*atrRef`.
Fallback: `rangeLow` as level with the same check. None → reject `NO_STRUCT_STOP`.
Short: swing highs; `sl = high[i] + InpStopBufferAtr*atrRef + spreadAtEntry` (bars are Bid-based,
short stops trigger on Ask); `risk = sl - entry`.
SL rounding to tick size: away from price (long: floor, short: ceil). Recompute `risk` after rounding.

### 2.5 Entry checks at the first tradable tick (all part of base-signal validity)
* Entry price (virtual/reference): long `ask`, short `bid`. Modeled fill for virtual trades:
  long `ask + InpSlippagePrice`, short `bid - InpSlippagePrice`.
* Late: `tick.time - D > InpMaxEntryDelaySec` → `LATE`.
* Chase: long `(ask - c)/atrRef > InpMaxChaseAtr` → `LATE_CHASE` (short `(c - bid)/atrRef`).
* Spread: `spread = ask-bid`; reject `SPREAD` if `spread > InpMaxSpreadAtr*atrRef` or
  (`InpMaxSpreadPrice>0` and `spread > InpMaxSpreadPrice`).
* Structure stop per §2.4 → `NO_STRUCT_STOP`.
Rejected candidates get a `signals.csv` row (status `INVALID_*`) and no observation.
A candidate that passes is a **valid base signal**: set `lastSignalBar[dir] = signal bar open time`,
create an observation (virtual trade, §3), then make the trading decision (§6).

---------------------------------------------------------------------------------------------
## 3. Observation trades (virtual) – the learning data

### 3.1 Record (simple struct, no strings, persisted with StructToCharArray)
```
#define GML_NF 11
struct GMLObs {
   long     id;            // signalBarOpen*10 + (dir>0?1:2)
   int      source;        // 0=live, 1=bootstrap/backfill (history replay)
   int      dir;           // +1/-1
   int      status;        // 0=open, 1=closed
   int      exitReason;    // GML_EXIT_REASON_*
   int      stage;         // 0..3 highest stage applied (virtual stops apply instantly)
   int      executed;      // 1 if a real position was opened for this signal
   datetime signalBar;     // open time of signal bar
   long     entryMsc;      // entry tick time (ms)
   long     exitMsc;       // exit tick time (ms), 0 while open
   long     lastMsc;       // last processed tick (ms) - for catch-up after restart
   double   entry;         // modeled entry price incl. slippage
   double   sl0;           // initial stop
   double   sl;            // current virtual stop
   double   tp;            // take profit (fixed mode) else 0
   double   riskDist;      // |entry - sl0|
   double   costDist;      // commission+exit slippage expressed in price units (per §3.3)
   double   atrRef;
   double   spreadEntry;
   double   best;          // best bid (long) / best ask (short) since entry
   double   exitPrice;
   double   netR;          // learning target
   double   grossR;        // (exit-entry)*dir/riskDist (before commission)
   double   mfeR;          // max favourable excursion in R (bid/ask based)
   double   maeR;          // max adverse excursion in R
   double   f[GML_NF];     // features (§4)
   long     activeVer;     // model version active at decision (0 = none/baseline)
   double   activePred;    // prediction of active model (0 if none)
   int      activeTake;    // decision of the ADAPTIVE policy (1 take / 0 skip)
   long     frozenVer;     // frozen snapshot version (0 = none)
   double   frozenPred;
   int      frozenTake;    // decision of the FROZEN policy
   ulong    execTicket;    // real position ticket (0 if none)
};
```
`GML_EXIT_REASON_*`: 1 SL_INITIAL, 2 SL_BREAKEVEN, 3 SL_LOCK1 (stop at +1R), 4 SL_LOCK2 (stop at +2R),
5 TRAIL, 6 TP.

### 3.2 Tick update (identical rules for live position management, §5)
For each open observation, on each tick (bid/ask), in this order:
1. Exit check with the stop/TP that was in force BEFORE this tick:
   long: `bid <= sl` → exit at `bid - InpSlippagePrice` (gap-through fills at the worse bid);
   `tp>0 && bid >= tp` → exit at `bid` (no slippage). Short: `ask >= sl` → exit at
   `ask + InpSlippagePrice`; `tp>0 && ask <= tp` → exit at `ask`.
   (Both on the same tick cannot happen for a valid stop/tp pair.)
2. Update `best`, `mfeR`, `maeR` (long: from bid; short: from ask).
3. Stage/stop update via the shared pure function `GML_ComputeStop(...)` (§5.1). Virtual stops apply
   instantly (no broker), effective from the next tick.
4. `lastMsc = tick.time_msc`.
On exit: `netR = ((exitPrice - entry)*dir - commissionDist) / riskDist` where
`commissionDist = InpCommissionPerLot / vpu` (vpu = money per 1.0 price per lot, §6.3).
`grossR = (exitPrice-entry)*dir/riskDist`. status=1, append to dataset (§8), journal row, update
counters, maybe trigger training (§7).

### 3.3 Cost distance
`costDist = commissionDist + InpSlippagePrice` (price units). Used for the cost-covering break-even:
long BE stop = `entry + costDist + InpBreakEvenExtraPrice`; short BE stop = `entry - costDist - extra`.
Entry slippage is already contained in the modeled/real entry price; exit slippage and commission are
covered by `costDist`; the spread is covered because the long exit (BE stop) triggers on Bid while the
entry was at Ask.

### 3.4 Concurrency & sources
* Many observations may be open simultaneously; each is independent.
* Live observations: created by the live path. Bootstrap/backfill observations: created by replaying
  history (§9) with the very same functions, `source=1`.
* Observations are NEVER affected by real-trade outcomes (they are the unified learning basis).

---------------------------------------------------------------------------------------------
## 4. Features (fixed set FS1, all known at the entry tick)
```
f[0] range_atr   = rangeW / atrRef
f[1] break_atr   = brk (distance close-breakout level in ATR, positive)
f[2] body_atr    = body / atrRef
f[3] close_pos   = close position in bar in trade direction (0..1)
f[4] ema_slope   = (ema[q]-ema[q-k]) / atr15 * dir       (positive = with trade)
f[5] spread_atr  = spreadEntry / atrRef
f[6] stop_atr    = riskDist / atrRef
f[7] dir         = +1 / -1
f[8] tod_sin     = sin(2*pi*minuteOfDay(D)/1440)
f[9] tod_cos     = cos(2*pi*minuteOfDay(D)/1440)
f[10] vol_regime = atrRef / atrLong
```
Feature set id = 1; the names string `"range_atr,break_atr,body_atr,close_pos,ema_slope,spread_atr,
stop_atr,dir,tod_sin,tod_cos,vol_regime"` is stored with every model (fixed-size uchar array).

---------------------------------------------------------------------------------------------
## 5. Exit management

### 5.1 Shared pure function
```
void GML_ComputeStop(const int dir, const double entry, const double riskDist,
                     const double costDist, const double atrRef, const int exitMode,
                     const double best,          // best bid(long)/ask(short) since entry
                     const double priceNow,      // bid(long)/ask(short)
                     const int stageIn,          // currently confirmed/applied stage
                     int &stageOut, double &slOut)
```
* `profitR = (priceNow-entry)*dir/riskDist`; also use `bestR = (best-entry)*dir/riskDist` so a stage
  reached once is not lost (stages are reached by the best price).
* `stageOut = stageIn`, then raise: `bestR >= InpStage1R` → 1, `>= InpStage2R` → 2,
  `>= InpStage3R` → 3 (fixed-target mode caps at 2 because TP is at InpTargetR).
  Jumps (gaps) go directly to the highest reached stage.
* Stop level for a stage: 1 → `entry + dir*(costDist+InpBreakEvenExtraPrice)`; 2 → `entry + dir*1*riskDist`;
  3 → `entry + dir*2*riskDist`. Trend-runner and stage 3: `trail = best - dir*InpTrailAtrMult*atrRef`;
  `slOut = dir>0 ? max(stageStop, trail) : min(stageStop, trail)`.
* Stage 0: `slOut` = initial stop (caller keeps it).
* Caller guarantees monotonicity: the stop can only move in profit direction (long: never lower,
  short: never higher).

### 5.2 Live position (broker side)
Persisted record:
```
struct GMLPosRec {
   ulong    ticket;  long posId;  long obsId;  int dir;  int stageConfirmed;  int stagePending;
   int      reconstructed;       // 1 if rebuilt from history after state loss
   datetime openTime;  double lots;  double entry;  double sl0;  double riskDist;  double costDist;
   double   atrRef;  double tp;  double slConfirmed;  double slPending;  double best;
   double   vpu;     double riskMoney;  double entryRequested;
   long     lastModifyMsc;  int rejectCount;  int emergencyClosed;
};
```
On every tick for our position (selected via ticket; ownership = magic AND symbol):
1. If the position no longer exists → finalize from history (§5.3).
2. `best` update with bid/ask (Bid long / Ask short). Compute target via `GML_ComputeStop` with
   `stageIn = stageConfirmed`.
3. If the target stop improves the current broker SL by at least one tick size:
   * respect `SYMBOL_TRADE_STOPS_LEVEL` and `SYMBOL_TRADE_FREEZE_LEVEL` (points * _Point):
     long requires `sl <= bid - minDist`, short `sl >= ask + minDist`, with
     `minDist = max(stopsLevel, freezeLevel)*point + 1 tick`; if the current SL or TP is within the
     freeze distance of the price → do not send (frozen), retry later.
   * If the full target violates `minDist`, clamp to the allowed level if that still improves the
     current SL (partial protection) but DO NOT confirm the stage.
   * Throttle: at most one SLTP request per `InpModifyMinIntervalMs` (tick time based).
   * Send `TRADE_ACTION_SLTP` (keep TP). Stage/`slConfirmed` are updated ONLY if the request returned
     `TRADE_RETCODE_DONE` (or `DONE_PARTIAL`/`PLACED`) and then the position's `POSITION_SL` is
     re-read; `slConfirmed` = broker SL. Log `SL_MODIFY_OK` / `SL_MODIFY_REJECT` (with retcode) to
     events.csv. `stagePending/slPending` remember the not-yet-confirmed target.
4. Emergency close (`InpEmergencyClose`): if `stagePending > stageConfirmed` (a stage was reached
   but not confirmed by the broker) and the price retraces through the pending stop
   (long `bid <= slPending`, short `ask >= slPending`) → close at market immediately, log
   `EMERGENCY_CLOSE`.
5. Missing SL safety: if the broker position has no SL (0) → set `sl0` immediately; if rejected and
   price beyond `sl0` → close at market.
6. Gaps: if the price is already beyond the target stop (e.g. after a gap), the broker SL handles it;
   never send an SL on the wrong side of the price.
Fixed-target mode: TP = `entry + dir*InpTargetR*riskDist` is sent with the order (computed from the
requested price) and corrected once after the fill if the actual fill differs by >= 1 tick.

### 5.3 Close finalization
`HistorySelectByPosition(posId)`: sum `DEAL_PROFIT + DEAL_COMMISSION + DEAL_SWAP + DEAL_FEE` over all
deals of the position; exit price = price of the last `DEAL_ENTRY_OUT/OUT_BY` deal; close reason from
`DEAL_REASON`. `realR = net / riskMoney` with `riskMoney = lots*riskDist*vpu`. Write
`executions.csv` row including the matching observation's `netR` (if the observation is already
closed, else write the row when it closes — keep a pending link) and the deviation `realR - virtualR`.

---------------------------------------------------------------------------------------------
## 6. Trading decision, risk and execution

### 6.1 Decision for a valid base signal (in this order; first failing reason is reported)
1. Policy decision by variant:
   * BASELINE → take.
   * FROZEN → frozen snapshot model (if none → take).
   * ADAPTIVE → active model (if none → take = baseline until the first accepted model).
   Model take rule: `pred >= InpModelThresholdR`.
   Always store `activePred/activeTake` (adaptive policy) and `frozenPred/frozenTake` (frozen policy,
   only once the frozen snapshot exists) in the observation, regardless of the executing variant.
2. `InpTradeOnlyHoldout && InpHoldoutStart>0 && D < InpHoldoutStart` → `NOT_TRADING_PERIOD`.
3. Locks: daily/weekly loss lock → `LOCK_DAY` / `LOCK_WEEK`; trades today >= max → `MAX_TRADES_DAY`.
4. Position: own position open → `POSITION_OPEN`; netting account with any position on the symbol
   not owned by us → `FOREIGN_POSITION_NETTING`; trading not allowed (terminal/EA/account/symbol trade
   mode) → `TRADING_DISABLED`.
5. Lot size (§6.3) → `LOT_TOO_SMALL` / `NO_MARGIN`.
6. Send order → `EXECUTED` or `ORDER_FAILED(<retcode>)`.

### 6.2 Daily/weekly equity references and locks (account equity incl. floating P/L)
* Day = server calendar day; week starts Monday 00:00 server time.
* On the first tick of a new day/week store `dayStartEquity/weekStartEquity = ACCOUNT_EQUITY` and
  reset `dayLocked`/`tradesToday` (resp. `weekLocked`). Persisted in the state file, so a restart
  inside the period keeps the original references.
* Missed period start (first tick of this EA instance, the stored period is older: EA not running at
  the period start or state lost): reference = max(equity, equity - floating P/L of all positions -
  realized trading P/L of all buy/sell deals since the period start), i.e. losses while offline still
  count. The start counts as missed if this symbol traded in the period before this tick: M1 bars
  before the current minute, or buy/sell deals on this symbol (not `DEAL_REASON_ROLLOVER/VMARGIN/SPLIT`)
  before the current tick, or before the current minute if this symbol has no tick in [period start,
  current minute) (first tick of the period via `CopyTicks(sym, arr, COPY_TICKS_INFO, period start, 1)`;
  a returned tick before the current minute decides even if the call timed out; only if that call
  returns no tick, or times out without a tick before the current minute: if the symbol's trade-session
  table (broker settings; no sessions defined = always trading) has no trading time in [period start,
  current minute)) - a fill on the session-open tick is already in the equity at the first tick. The
  first minute of the period never counts as missed; otherwise the spec value above (equity now).
* `tradesToday` starts a new day at the own entries already in the broker history since the day
  start and never falls below them (restart-safe even if the state file is lost).
* On every tick: if `(dayStartEquity - equity)/dayStartEquity*100 >= InpMaxDailyLossPct` → `dayLocked=1`
  (stays until the day ends). Same for the week. Open positions are still managed.

### 6.3 Position sizing
* `riskMoney = equity * InpRiskPercent/100`.
* `OrderCalcProfit(type, _Symbol, 1.0, entryReq, slReq, p)` → `lossPerLot = |p|`; `vpu = lossPerLot/riskDist`
  (fallback if it fails: `tickValue/tickSize`).
* `costPerLot = InpCommissionPerLot + InpSlippagePrice*vpu`.
* `lots = riskMoney / (lossPerLot + costPerLot)`, floored to `SYMBOL_VOLUME_STEP`, capped by
  `SYMBOL_VOLUME_MAX` and `SYMBOL_VOLUME_LIMIT` (if >0). If `lots < SYMBOL_VOLUME_MIN` → skip
  (`LOT_TOO_SMALL`, never round up). Margin check with `OrderCalcMargin` vs `ACCOUNT_MARGIN_FREE`.
* No martingale, no grid, no averaging, never add to a position.

### 6.4 Order sending
* `TRADE_ACTION_DEAL`, type BUY/SELL, price = current ask/bid, `sl` = structure stop, `tp` (fixed mode
  only), `deviation = InpMaxDeviationPrice/_Point`, magic, comment `"GML " + short id`.
* Filling: FOK if allowed by `SYMBOL_FILLING_MODE`, else IOC, else RETURN.
* After `DONE`: find the position (hedging: `result.order`/`POSITION_IDENTIFIER`; netting: the symbol
  position with our magic), read actual `POSITION_PRICE_OPEN` and `POSITION_SL`; compute the real
  `riskDist = |fill - sl|`, `riskMoney`; persist `GMLPosRec`; `tradesToday++`; save state.
  If the position has no SL → apply §5.2 step 5.

---------------------------------------------------------------------------------------------
## 7. Learning: ridge regression, training schedule, gating

### 7.1 Model record (simple struct)
```
struct GMLModel {
   int      magic;            // 0x474D4C4D
   int      format;           // 1
   int      featureSet;       // 1
   int      nFeatures;        // GML_NF
   int      exitMode;
   int      accepted;         // 1 if passed the gate
   long     version;          // increasing per candidate (also rejected ones get a number)
   datetime trainedAt;        // server time of training
   datetime trainCutoff;      // C = entry time of the first validation observation
   datetime valStart; datetime valEnd;
   int      nTrain; int nVal; int nPurged; int reserved;
   double   lambdaRel; double lambdaAbs;
   double   intercept;
   double   mean[GML_NF]; double sd[GML_NF]; double w[GML_NF];
   double   threshold;
   double   valRPerSigCand; double valRPerSigInc; double valRPerSigBase;
   double   valDDCand;      double valDDInc;      double valDDBase;
   int      valTradesCand;  int valTradesInc;     int valTradesBase;  int hasIncumbent;
   double   tStatBase; double tStatInc;
   uchar    featureNames[160];
   char     strategyVersion[8];
};
```
Prediction: `pred = intercept + sum_j w[j]*(x[j]-mean[j])/sd[j]`.

### 7.2 Schedule
* Closed observation count `N`. First attempt when `N >= InpMinTrainObs`; afterwards when
  `N >= g_state.lastAttemptN + InpUpdateEveryObs`. `lastAttemptN` persisted (no repeated attempts after
  restarts). Variant does not matter: the learning process always runs (BASELINE still trains, so
  that all three policies can be reported from one run).

### 7.3 Data split (strictly chronological, no leakage)
1. Take all closed observations (optionally only the most recent `InpTrainWindowObs` by entry time),
   sort by `entryMsc` ascending (stable; tie-break by id).
2. `nVal = floor(N * InpValidationFrac)`; validation = the last `nVal`; `C` = entry time of the first
   validation observation.
3. Training = observations before the validation block whose `exitMsc <= C` (outcome known at the
   cutoff). The others are **purged** (count `nPurged`).
4. Require `nVal >= InpGateMinSignals` and `nTrain >= InpMinTrainSamples`, else reject with reason.

### 7.4 Fit (training data only)
* `mean`, `sd` (population sd; `sd < 1e-12 → 1`) from the training rows only. Target y = netR,
  optionally clipped to `±InpTargetClipR`. Intercept = mean(y) (unpenalized, X centered).
* Solve `(XᵀX + λ I) w = Xᵀ(y-ȳ)` with Cholesky (11×11). `λ = lambdaRel * nTrain`.
* `InpRidgeLambda == 0` → automatic: chronological inner split of the TRAINING rows (first 75% fit,
  last 25% evaluate MSE; inner scaling from the inner-fit rows only) over
  `lambdaRel ∈ {0.001, 0.01, 0.03, 0.1, 0.3, 1, 3}`; pick the minimum MSE; then refit on all training
  rows with the chosen λ. Otherwise `lambdaRel = InpRidgeLambda`.

### 7.5 Gate (acceptance) – identical rules for all compared policies
Policies on the validation block: BASE (take all), INC (current active model, if any), CAND.
Portfolio simulation `GML_PortfolioSim` (also used for the final report):
* Process observations in entry order. A taken observation becomes a trade unless blocked by:
  an earlier executed trade still open (`exitMsc > entryMsc` of this one) – max one position;
  `InpMaxTradesPerDay` per server day of entry; day lock when realized R of the day (trades closed
  before this entry) `<= -InpMaxDailyLossPct/InpRiskPercent`; week lock analogous with
  `InpMaxWeeklyLossPct`.
* Outputs: trades, totalR, `rPerSignal = totalR / nSignals` (skipped/blocked count 0R), max drawdown
  in R of the cumulative R curve (ordered by exit time), profit factor, per-signal R vector.
Acceptance (all must hold; for INC only if an incumbent exists):
1. `nVal >= InpGateMinSignals`; 2. `tradesCand >= InpGateMinTrades`;
3. `rpsCand >= rpsBase + InpGateMinImproveR` and `rpsCand >= rpsInc + InpGateMinImproveR`;
4. `InpGateRequirePositive → rpsCand > 0`;
5. `ddCand <= InpGateMaxDDRatio*ddBase + InpGateDDTolR` (and same vs INC);
6. paired t-statistic of per-signal differences (cand-base, and cand-inc) `>= InpGateMinTStat`
   (`t = mean(d)/(sd(d)/sqrt(n))`; if sd==0 → t = 0 unless mean>0 then t=+inf→ treat as pass).
Accepted → candidate becomes ACTIVE (old active → `model_prev.bin`). Rejected → keep current.
Until the first accepted model the EA trades the base strategy. The accepted model is deployed
exactly as validated (no refit on the validation data).
Every attempt writes a `models.csv` row and an events.csv `MODEL_ACCEPTED`/`MODEL_REJECTED` entry
with the concrete failing criterion. A human-readable `model_v<version>.txt` is written for every
candidate (features, scaling, weights, cutoff, metrics, decision).

### 7.6 Frozen snapshot
* If `InpHoldoutStart>0`: on the first tick with `TimeCurrent() >= InpHoldoutStart` copy the ACTIVE
  model (possibly none) to the frozen slot (`model_frozen.bin`), set `state.frozenTaken=1`.
* If `InpHoldoutStart==0` and variant FROZEN: snapshot at the first `OnInit` (if not yet taken).
* The frozen slot never changes afterwards (persisted).

---------------------------------------------------------------------------------------------
## 8. Persistence, isolation, integrity

### 8.1 Folders (relative to MQL5/Files)
* Live (not tester): `GML\<brokerTag>\<login>\<symbolSan>_<EXIT>_S<stratVer>_M<magic>\`
  `brokerTag` = sanitized first 16 chars of `ACCOUNT_COMPANY` + `_` + hex CRC32(company+"|"+server).
  `EXIT` = `TR` or `FT`. Strategy version constant `GML_STRATEGY_VERSION = "1.0"` (folder uses `10`).
  Sanitize: keep `[A-Za-z0-9._-]`, replace others by `_`.
* Tester: `GMLT\<runTag>_<nonce>\` (local agent sandbox; never FILE_COMMON) where
  `nonce = hex(GetTickCount64()) + hex(GetMicrosecondCount() & 0xFFFFFF)`. Each run therefore has its
  own empty folder. At the end of a tester run (OnTester) the summary and the CSV journals are COPIED
  to the COMMON folder `GML_Reports\<runTag>_<EXIT>_<VAR>_<nonce>\` (written with FILE_COMMON) so the
  user can find them. Live never reads `GML_Reports`.

### 8.2 Files in the data folder
* `state.bin` + `state.mir` – GMLState + open observations + position records (atomic, mirrored).
* `dataset.dat` – append-only closed observations: each record = `GMLObs` bytes + uint CRC32 of
  those bytes. On load: read records sequentially; stop at the first incomplete/CRC-bad record,
  rewrite the file without the bad tail (atomic) and log `DATASET_TRUNCATED`; drop duplicate ids
  (`OBS_DUPLICATE_SKIPPED`).
* `model_active.bin` + `model_active.mir`, `model_prev.bin`, `model_frozen.bin` + `model_frozen.mir`.
* `signals.csv`, `observations.csv`, `executions.csv`, `models.csv`, `events.csv`, `run_info.csv`,
  `model_v<N>.txt`, tester only: `summary.txt`.

### 8.3 Blob format and atomic write
Blob = header struct `{int magic; int kind; int format; int payloadLen; uint crc; int reserved;}` +
payload bytes. `crc` = CRC32 (poly 0xEDB88320) of the payload.
Atomic save: write `<name>.tmp` (FILE_BIN|FILE_WRITE), close, re-open and verify (length + CRC),
then `FileMove(tmp, 0, final, FILE_REWRITE)`; then write the mirror the same way.
Load: try `final`, then `mirror`, (models: then `model_prev.bin`); the first VALID one is used and
the broken file(s) are rewritten from it (log `*_RESTORED_*`). All invalid → state: fresh state
(`STATE_RESET`); model: no model, baseline trading (`MODEL_CORRUPT_ALL_BASELINE`).
Model save order on acceptance: active → copy to prev; write new active (tmp/verify/move); write mirror.

### 8.4 GMLState (simple struct)
```
struct GMLState {
   int magic; int format; int exitMode; int frozenTaken;
   datetime dayStart; double dayStartEquity; int dayLocked; int tradesToday;
   datetime weekStart; double weekStartEquity; int weekLocked; int bootstrapDone;
   datetime lastSignalBarEvaluated; datetime lastSignalBarLong; datetime lastSignalBarShort;
   datetime lastBarSeen;     // last M5 bar open processed by live or replay
   int lastAttemptN; int nOpenObs; int nPosRec; int reserved;
   long modelVersionCounter; long activeVersion; long frozenVersion;
   int acceptedCount; int attemptCount;
   datetime lastAttemptTime; datetime lastAcceptTime;
};
```
Payload of `state.bin` = GMLState + `nOpenObs` × GMLObs + `nPosRec` × GMLPosRec.
State is saved on events only (signal, observation open/close, stage confirmation, position
open/close, lock change, period change, model change, OnDeinit) – NOT every tick.

### 8.5 Duplicate prevention
* Observation id is deterministic. On load: dataset ids form a set; open observations whose id is in
  the dataset are dropped (crash between dataset append and state save). New observations with an
  existing id (open or closed) are never created. Replay (§9) skips bars `<= lastBarSeen`.

---------------------------------------------------------------------------------------------
## 9. Restart catch-up, backfill and first-install bootstrap (live only, never in the tester)
* Catch-up: in `OnInit` (and whenever ticks were missed) every open observation is advanced with
  `CopyTicksRange(_Symbol, ticks, COPY_TICKS_INFO, lastMsc, nowMsc)` in chunks (max 200000 ticks per
  call) through the same update function (re-processing the tick at `lastMsc` is idempotent).
  If ticks are not available yet (`-1`/0 with history loading) → retry in `OnTimer`.
* Position records: `best` is recomputed with ticks since `openTime` (or kept if unavailable).
* Backfill: bars between `lastBarSeen` and the current bar are replayed (signal evaluation at each
  historical decision time using `CopyRates` by time, entry check and virtual trade with ticks from
  `CopyTicksRange`). These observations have `source=1`, never trigger real trades.
* Bootstrap on first install: if the dataset is empty and `InpBootstrapDays>0`, start the replay at
  `now - InpBootstrapDays*86400`. Processed in `OnTimer` in chunks (≈ 1 trading day per timer call) so
  the terminal stays responsive. Training waits until the replay has caught up.
* In the tester: no bootstrap/backfill/catch-up (tester runs are continuous).

Position reconciliation in `OnInit`:
* For every live position with our magic+symbol: matching `GMLPosRec` → restore (log `POS_RESTORED`).
  No record → rebuild: `entry = POSITION_PRICE_OPEN`, `sl0 = ORDER_SL` of the opening order
  (`HistorySelectByPosition`, order with `ORDER_TICKET == POSITION_IDENTIFIER`), fallback current SL;
  stage inferred from the current SL; log `POS_RECONSTRUCTED`.
* Record without live position → finalize from history (`POS_CLOSED_OFFLINE`).

---------------------------------------------------------------------------------------------
## 10. Journals (CSV, `;`-separated? NO → comma-separated, header line, ASCII, numbers with '.')

`signals.csv`: `ts,time,dir,status,reason,obs_id,pred_active,active_ver,take_active,pred_frozen,take_frozen,entry,sl,risk_dist,spread,atr_ref,lots,f0,...,f10`
  status ∈ `INVALID_LATE, INVALID_CHASE, INVALID_SPREAD, INVALID_STOP, VALID`; for VALID the reason is the
  decision code (`EXECUTED`, `MODEL_SKIP`, `NOT_TRADING_PERIOD`, `LOCK_DAY`, `LOCK_WEEK`,
  `MAX_TRADES_DAY`, `POSITION_OPEN`, `FOREIGN_POSITION_NETTING`, `TRADING_DISABLED`, `LOT_TOO_SMALL`,
  `NO_MARGIN`, `ORDER_FAILED_<retcode>`, `REPLAY`).
`observations.csv` (row at close): `id,source,dir,signal_ts,entry_ts,exit_ts,entry,sl0,tp,risk_dist,cost_dist,atr_ref,spread,exit_price,exit_reason,stage,net_r,gross_r,mfe_r,mae_r,active_ver,active_pred,active_take,frozen_ver,frozen_pred,frozen_take,executed,exec_ticket,f0,...,f10`
  (`*_ts` = epoch seconds; `entry_ts/exit_ts` from msc/1000).
`executions.csv`: `obs_id,ticket,dir,lots,open_ts,close_ts,entry_req,entry_fill,sl0,risk_dist,risk_money,exit_fill,profit,commission,swap,fee,net_money,real_r,virtual_r,diff_r,stage_confirmed,close_reason,reconstructed`
`models.csv`: `attempt_ts,version,n_total,n_train,n_val,n_purged,cutoff_ts,lambda_rel,rps_cand,rps_inc,rps_base,dd_cand,dd_inc,dd_base,trades_cand,trades_inc,trades_base,t_base,t_inc,has_inc,accepted,reason`
`events.csv`: `ts,code,detail` (codes listed in §8/§9/§5 and `TRADE_OPEN, TRADE_CLOSE, LOCK_DAY, LOCK_WEEK, FROZEN_SNAPSHOT, BOOTSTRAP_START, BOOTSTRAP_DONE, CATCHUP_DONE, INIT, DEINIT`).
`run_info.csv`: `key,value` – all inputs, symbol properties, account currency, margin mode, tester flag,
folder, strategy version.
Every events.csv line is also `Print`ed as `GML|<code>|<detail>`.

---------------------------------------------------------------------------------------------
## 11. Tester summary (OnTester, only if InpHoldoutStart>0)
On the holdout observations (`entry time >= InpHoldoutStart`), using `GML_PortfolioSim` with the
same rules for: BASELINE (take all), FROZEN (frozenTake), ADAPTIVE (activeTake). For each: base
signals, trades, total R, R per base signal, profit factor, max DD (R), simulated net profit and max
equity drawdown (%) with compounding `equity *= (1 + risk% * R)` per trade (intra-trade low:
`1 + risk% * maeR`), skipped-by-filter counts/sum R split into winners (netR>0) / losers, and cost
sensitivity (net R with `InpReportExtraCost1/2` extra price per trade: `netR - extra/riskDist`).
Plus `TesterStatistics` of the executed variant (profit, PF, trades, equity DD %) and the number of
attempted/accepted updates within the holdout. Return value of `OnTester` = R per base signal of the
executed variant. Write `summary.txt` and copy files to `GML_Reports` (§8.1).

---------------------------------------------------------------------------------------------
## 12. Panel (Comment, refreshed at most once per second and on events)
```
GoldMomentumLearner 1.0 | <symbol> | Exit: Trend-Runner | Variante: Adaptiv | Magic 5260517
Modell: aktiv v7 (akzeptiert 2026.03.02 14:05) | oder: kein bestandenes Modell -> Basisstrategie
Lernbeispiele: 412 abgeschlossen, 3 offen | naechste Pruefung bei 500 | Replay: fertig/laeuft (xx%)
Letzte Pruefung: 2026.03.02 14:05 v7 akzeptiert (Kand +0.12R/Sig, Basis +0.03R/Sig, DD 6.1R/8.4R)
Letztes Signal: 2026.03.03 10:15 LONG | geschaetzt +0.18R | EINSTIEG
Grund: <concrete German reason for last decision or last bar rejection>
Risiko: Tag -0.30% (Sperre 1.0%) | Woche -0.80% (2.5%) | Trades heute 1/3 | Sperre: keine
Offener Trade: LONG 0.12 @ 2345.67 | +1.42R | SL 2346.10 | Stufe 1 (Break-even) bestaetigt [| ausstehend: Stufe 2]
Fill-Abweichung real-virtuell: avg -0.03R (12 Trades)
```

---------------------------------------------------------------------------------------------
## 13. MQL5 coding contract (MUST hold – the code must be valid MQL5 AND convertible by mt5sim)
1. Single file, ASCII only, no `#include`, no standard library classes (no CTrade).
2. No classes, no pointers, no `new/delete`, no templates, no operator overloading. Free functions +
   global variables (prefix `g_`) + simple structs. Structs only contain numbers, fixed-size numeric
   arrays (incl. `uchar/char` arrays); no strings, no dynamic arrays inside structs.
3. No `static` local variables, no static members. No function prototypes (MQL5 does not need them).
4. Dynamic arrays declared one per statement: `TYPE name[];` Function array parameters only as
   `TYPE &name[]` or `const TYPE &name[]`. Structs passed ONLY by reference. Functions never return
   structs or arrays.
5. Initialize every local variable at declaration; `ZeroMemory(s)` every local struct.
6. Never cast to string (`(string)x`); use `IntegerToString`, `DoubleToString`, `TimeToString`,
   `StringFormat` (always with at least one argument after the format string: MetaEditor rejects
`StringFormat("text")` with "wrong parameters count"; use the plain string). Never add two string literals with `+`. Long values in format strings: `%I64d`.
7. No `EnumToString`; write explicit name functions.
8. Guard EVERY division against zero (MQL5 aborts the EA on zero divide, also for doubles).
9. Explicit casts for narrowing conversions (`(int)`, `(long)`, `(datetime)`, `(double)`).
10. Use only the API functions in §14. Identifiers must not collide with C++ keywords
    (`and, or, not, xor, new, delete, class, this, template, typename, union, namespace, auto,
    register, default, export, operator, public, private, protected, friend, virtual, explicit,
    inline, mutable, volatile, signed, unsigned, typeid, try, catch, throw`) nor with MQL5 API names.
11. `input` variables are read-only. Event handlers: `int OnInit()`, `void OnDeinit(const int reason)`,
    `void OnTick()`, `void OnTimer()`, `double OnTester()`.
12. All tick handling must also work when `OnTick` is called with a tick whose time equals the
    previous one.

---------------------------------------------------------------------------------------------
## 14. Allowed MQL5 API (exact signatures as in MQL5; mt5sim implements exactly these)
Time: `TimeCurrent()`, `TimeTradeServer()`, `TimeLocal()`, `TimeToStruct(datetime, MqlDateTime&)`,
`StructToTime(MqlDateTime&)`, `TimeToString(datetime, int flags)`, `GetTickCount()`,
`GetTickCount64()`, `GetMicrosecondCount()`.
Program/terminal/account: `MQLInfoInteger(MQL_TESTER|MQL_OPTIMIZATION|MQL_VISUAL_MODE|MQL_TRADE_ALLOWED)`,
`TerminalInfoInteger(TERMINAL_TRADE_ALLOWED)`, `AccountInfoInteger(ACCOUNT_LOGIN|ACCOUNT_MARGIN_MODE|ACCOUNT_TRADE_ALLOWED|ACCOUNT_TRADE_EXPERT)`,
`AccountInfoDouble(ACCOUNT_EQUITY|ACCOUNT_BALANCE|ACCOUNT_MARGIN_FREE)`,
`AccountInfoString(ACCOUNT_COMPANY|ACCOUNT_SERVER|ACCOUNT_CURRENCY)`, `IsStopped()`, `_Symbol`,
`_Point`, `_Digits`, `_Period`, `Print(...)`, `PrintFormat(fmt,...)`, `Comment(...)`,
`GetLastError()`, `ResetLastError()`, `EventSetTimer(int)`, `EventKillTimer()`,
`TesterStatistics(ENUM_STATISTICS)` with `STAT_PROFIT, STAT_PROFIT_FACTOR, STAT_TRADES,
STAT_EQUITY_DD, STAT_EQUITY_DDREL_PERCENT, STAT_INITIAL_DEPOSIT`.
Symbol: `SymbolInfoDouble(sym, SYMBOL_BID|SYMBOL_ASK|SYMBOL_POINT|SYMBOL_TRADE_TICK_SIZE|SYMBOL_TRADE_TICK_VALUE|SYMBOL_TRADE_CONTRACT_SIZE|SYMBOL_VOLUME_MIN|SYMBOL_VOLUME_MAX|SYMBOL_VOLUME_STEP|SYMBOL_VOLUME_LIMIT)`,
`SymbolInfoInteger(sym, SYMBOL_DIGITS|SYMBOL_TRADE_STOPS_LEVEL|SYMBOL_TRADE_FREEZE_LEVEL|SYMBOL_TRADE_MODE|SYMBOL_FILLING_MODE|SYMBOL_TRADE_EXEMODE|SYMBOL_SPREAD)`,
`SymbolInfoString(sym, SYMBOL_CURRENCY_PROFIT|SYMBOL_DESCRIPTION)`, `SymbolInfoTick(sym, MqlTick&)`,
`SymbolInfoSessionTrade(sym, ENUM_DAY_OF_WEEK, uint, datetime&, datetime&)`.
Series: `CopyRates(sym, tf, int start_pos, int count, MqlRates &arr[])`,
`CopyRates(sym, tf, datetime start_time, int count, MqlRates &arr[])` (bars with open time
`<= start_time`, newest `count`, oldest first in the array),
`CopyTicksRange(sym, MqlTick &arr[], uint flags, ulong from_msc, ulong to_msc)`,
`CopyTicks(sym, MqlTick &arr[], uint flags, ulong from_msc, uint count)` (from_msc > 0: the first
`count` ticks at or after from_msc).
Trade: `OrderSend(MqlTradeRequest&, MqlTradeResult&)`, `OrderCalcProfit(ENUM_ORDER_TYPE, sym, double vol,
double open, double close, double &profit)`, `OrderCalcMargin(ENUM_ORDER_TYPE, sym, double vol,
double price, double &margin)`, `PositionsTotal()`, `PositionGetTicket(int)`,
`PositionSelectByTicket(ulong)`, `PositionGetDouble(POSITION_PRICE_OPEN|POSITION_SL|POSITION_TP|POSITION_VOLUME|POSITION_PROFIT|POSITION_SWAP|POSITION_PRICE_CURRENT)`,
`PositionGetInteger(POSITION_MAGIC|POSITION_TYPE|POSITION_IDENTIFIER|POSITION_TIME|POSITION_TIME_MSC|POSITION_TICKET)`,
`PositionGetString(POSITION_SYMBOL|POSITION_COMMENT)`, `HistorySelect(datetime, datetime)`,
`HistorySelectByPosition(long)`, `HistoryDealsTotal()`, `HistoryDealGetTicket(int)`,
`HistoryDealGetInteger(ulong, DEAL_ENTRY|DEAL_TYPE|DEAL_POSITION_ID|DEAL_MAGIC|DEAL_TIME|DEAL_TIME_MSC|DEAL_REASON|DEAL_ORDER)`,
`HistoryDealGetDouble(ulong, DEAL_PRICE|DEAL_PROFIT|DEAL_COMMISSION|DEAL_SWAP|DEAL_FEE|DEAL_VOLUME)`,
`HistoryDealGetString(ulong, DEAL_SYMBOL)`, `HistoryOrdersTotal()`, `HistoryOrderGetTicket(int)`,
`HistoryOrderGetDouble(ulong, ORDER_SL|ORDER_TP|ORDER_PRICE_OPEN)`,
`HistoryOrderGetInteger(ulong, ORDER_POSITION_ID|ORDER_TYPE|ORDER_MAGIC|ORDER_TIME_SETUP)`.
Files: `FileOpen(name, flags)`, `FileClose`, `FileWriteArray(h, const void&[], int start=0, int count=WHOLE_ARRAY)`,
`FileReadArray(h, void&[], int start=0, int count=WHOLE_ARRAY)`, `FileWriteString(h, string)`,
`FileReadString(h)`, `FileSeek(h, long offset, int origin)`, `FileSize(h)`, `FileTell(h)`,
`FileFlush(h)`, `FileIsEnding(h)`, `FileIsExist(name, int common_flag=0)`,
`FileDelete(name, int common_flag=0)`, `FileMove(src, int common_flag, dst, int mode_flags)`,
`FileCopy(src, int common_flag, dst, int mode_flags)`, `FolderCreate(name, int common_flag=0)`;
flags `FILE_READ, FILE_WRITE, FILE_BIN, FILE_TXT, FILE_ANSI, FILE_COMMON, FILE_SHARE_READ,
FILE_REWRITE`; `SEEK_SET, SEEK_CUR, SEEK_END`; `INVALID_HANDLE`.
Strings/conversion: `IntegerToString(long, int len=0, ushort fill=' ')`, `DoubleToString(double, int)`,
`StringToDouble`, `StringToInteger`, `StringFormat`, `StringLen`, `StringSubstr(s, start, len=-1)`,
`StringFind(s, sub, start=0)`, `StringReplace(string&, find, repl)`, `StringToUpper(string&)`,
`StringToLower(string&)`, `StringGetCharacter(s, pos)`, `StringSetCharacter(string&, pos, ushort)`,
`ShortToString(ushort)`, `StringToCharArray(s, uchar&[], int start=0, int count=-1, uint cp=CP_ACP)`,
`CharArrayToString(const uchar&[], int start=0, int count=-1, uint cp=CP_ACP)`,
`StructToCharArray(const struct&, uchar&[], uint start_pos=0)`,
`CharArrayToStruct(struct&, const uchar&[], uint start_pos=0)`, `ZeroMemory(var)`.
Math: `MathAbs, MathMax, MathMin, MathSqrt, MathPow, MathExp, MathLog, MathFloor, MathCeil,
MathRound, MathSin, MathCos, MathIsValidNumber, NormalizeDouble`, constants `M_PI, DBL_MAX,
INT_MAX, LONG_MAX, EMPTY_VALUE, WHOLE_ARRAY`.
Arrays: `ArrayResize(arr, n, reserve=0)`, `ArraySize`, `ArrayFree`, `ArrayCopy(dst, src, dst_start=0,
src_start=0, count=WHOLE_ARRAY)`, `ArrayInitialize`.
Enums/constants used: `INIT_SUCCEEDED, INIT_FAILED, INIT_PARAMETERS_INCORRECT`, `REASON_*`,
`PERIOD_M1, PERIOD_M5, PERIOD_M15`, `TRADE_ACTION_DEAL, TRADE_ACTION_SLTP`, `ORDER_TYPE_BUY, ORDER_TYPE_SELL`,
`ORDER_FILLING_FOK, ORDER_FILLING_IOC, ORDER_FILLING_RETURN`, `SYMBOL_FILLING_FOK (1), SYMBOL_FILLING_IOC (2)`,
`POSITION_TYPE_BUY, POSITION_TYPE_SELL`, `DEAL_ENTRY_IN, DEAL_ENTRY_OUT, DEAL_ENTRY_INOUT, DEAL_ENTRY_OUT_BY`,
`DEAL_TYPE_BUY, DEAL_TYPE_SELL`, `DEAL_REASON_SL, DEAL_REASON_TP, DEAL_REASON_EXPERT, DEAL_REASON_CLIENT, DEAL_REASON_SO, DEAL_REASON_ROLLOVER, DEAL_REASON_VMARGIN, DEAL_REASON_SPLIT`,
`TRADE_RETCODE_*` (REQUOTE 10004, REJECT 10006, CANCEL 10007, PLACED 10008, DONE 10009,
DONE_PARTIAL 10010, ERROR 10011, TIMEOUT 10012, INVALID 10013, INVALID_VOLUME 10014,
INVALID_PRICE 10015, INVALID_STOPS 10016, TRADE_DISABLED 10017, MARKET_CLOSED 10018, NO_MONEY 10019,
PRICE_CHANGED 10020, PRICE_OFF 10021, TOO_MANY_REQUESTS 10024, NO_CHANGES 10025, FROZEN 10029,
INVALID_FILL 10030, CONNECTION 10031, LIMIT_POSITIONS 10040),
`SYMBOL_TRADE_MODE_DISABLED, SYMBOL_TRADE_MODE_LONGONLY, SYMBOL_TRADE_MODE_SHORTONLY, SYMBOL_TRADE_MODE_CLOSEONLY, SYMBOL_TRADE_MODE_FULL`,
`ACCOUNT_MARGIN_MODE_RETAIL_NETTING, ACCOUNT_MARGIN_MODE_EXCHANGE, ACCOUNT_MARGIN_MODE_RETAIL_HEDGING`,
`COPY_TICKS_ALL, COPY_TICKS_INFO`, `TIME_DATE, TIME_MINUTES, TIME_SECONDS`,
`SUNDAY..SATURDAY` (ENUM_DAY_OF_WEEK), `CP_ACP, CP_UTF8`.
Structs: `MqlTick{time,bid,ask,last,volume,time_msc,flags,volume_real}`,
`MqlRates{time,open,high,low,close,tick_volume,spread,real_volume}`,
`MqlDateTime{year,mon,day,hour,min,sec,day_of_week,day_of_year}`,
`MqlTradeRequest{action,magic,order,symbol,volume,price,stoplimit,sl,tp,deviation,type,type_filling,type_time,expiration,comment,position,position_by}`,
`MqlTradeResult{retcode,deal,order,volume,price,bid,ask,comment,request_id,retcode_external}`.

---------------------------------------------------------------------------------------------
## 15. mt5sim (C++ emulation) – contract
* `mq5_to_cpp.py <in.mq5> <out.cpp>`: strips `#property` and `input group` lines; converts
  `input/sinput TYPE NAME = DEFAULT;` into `const TYPE NAME = mt5sim::Input<TYPE>("NAME", DEFAULT);`;
  dynamic array declarations `TYPE name[];` → `mt5sim::MqlArray<TYPE> name;`; array parameters
  `[const] TYPE &name[]` → `mt5sim::ArrRef<TYPE> name` (binds to MqlArray and fixed C arrays);
  wraps everything in `struct GMLExpert : mt5sim::ExpertBase { ... };` (globals become members so a
  restart = destroy + re-create = fresh globals; zero-initialized via value-initialization);
  emits `#line` directives; rejects (error) `static` locals, `#include`, `(string)` casts.
* Runtime: MqlString with MQL semantics; FP traps (FE_DIVBYZERO|FE_INVALID) while EA code runs
  (masked inside the shim's math functions) to emulate MQL5 "zero divide"; bounds-checked arrays.
* Simulated terminal + broker: symbol spec (name with suffix, digits, point, tick size/value,
  contract size, volume min/max/step/limit, stops/freeze level, filling modes, trade mode, sessions),
  account (currency, conversion rate, leverage, hedging/netting, deposit), commission per lot
  (half per side), bars M1/M5/M15/H1 built from Bid ticks, broker SL/TP execution on ticks before
  `OnTick` (gap fills at the tick price), positions/orders/deals history, `OrderCalcProfit` with
  currency conversion, margin, equity curve and drawdown, sandboxed file system (local/common,
  separate tester-agent sandbox), timer, `Comment` capture.
* Fault injection: reject SLTP requests (retcode, count/time window/probability), freeze level
  changes, requotes for market orders, trading disabled windows, foreign positions (manual/other
  magic), file corruption helpers, EA restart at time/condition with optional downtime (broker keeps
  processing SL/TP while the EA is down).
* Tick sources: synthetic generator (worlds `null` = no predictability, `edge` = planted
  conditional momentum after compression breakouts in liquid hours), binary file, MT5 tick CSV export.
* Runner modes: `backtest` (tester semantics), `live` (MQL_TESTER=0, restarts possible),
  `scenario <name>` with assertions (exit code != 0 on failure).
