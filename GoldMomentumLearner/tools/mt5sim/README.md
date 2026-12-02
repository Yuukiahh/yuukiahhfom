# mt5sim - MT5 terminal + broker emulation for GoldMomentumLearner

mt5sim translates the **unmodified** `GoldMomentumLearner.mq5` to C++, links it against a runtime
that implements the MQL5 API subset of DESIGN_SPEC sec 14 plus a simulated terminal/broker, and
runs it on simulated ticks: strategy-tester backtests, live runs with terminal restarts, and
scripted fault scenarios with assertions (DESIGN_SPEC sec 15).

```
tools/mt5sim/
  build.sh              translate + compile + link  ->  build/<release|debug>[-clang]/mt5sim_<EA>
  mq5_to_cpp.py         MQL5 -> C++ translator
  runtime/              mt5sim_api.h (MQL5 API, sec 14), mt5sim_ea.h (ExpertBase, inputs),
                        mt5sim_core.h/core.cpp (terminal, broker, history, bars, faults),
                        api.cpp, strings.cpp, files.cpp (sandboxed files), ticks.* (tick sources),
                        run.cpp (session, reports), scenarios.cpp, main.cpp (CLI)
  tests/                run_tests.sh, unit_tests.cpp, test_translator.py, sample_ea.mq5, trivial_ea.mq5
```

Requirements: Linux x86-64, g++ >= 11 (or clang++ >= 14, `--clang`), python3.

## Quick start

```bash
cd tools/mt5sim
./build.sh ../../GoldMomentumLearner.mq5            # ~20 s, prints the binary path
B=build/release/mt5sim_GoldMomentumLearner

# 3-month backtest on the "edge" world (tester semantics)
$B backtest --world edge --seed 1 --from 2021.01.04 --to 2021.04.05 --out runs/bt
# hold-out test with a run tag
$B backtest --world edge --seed 1 --from 2020.03.02 --to 2023.09.01 \
   --input InpHoldoutStart="2022.09.01 00:00" --input InpRunTag=HO --out runs/ho
# live run (MQL_TESTER=0) with a terminal crash + 30 min downtime every 5 days
$B live --world edge --seed 1 --from 2021.01.04 --to 2021.04.05 \
   --restart-every-days 5 --downtime-min 30 --kill-restart --out runs/live
# all fault scenarios (PASS/FAIL lines, exit code != 0 if one fails)
$B scenario all --out runs/scn
$B inputs                                            # list the EA inputs
```

`./build.sh X.mq5 --debug` builds with `-O1 -g -fsanitize=address,undefined` (into `build/debug/`).
Runtime objects are cached per mode in `build/<mode>/rt/` and rebuilt when a runtime file changes.

Tests: `tests/run_tests.sh [--debug] [--scenarios] [--work DIR]` (translator tests, 16 C++ unit
tests of the broker/runtime/tick generator, the sample EA in backtest / live-with-restart / EUR-netting, input
parsing, throughput >= 2M ticks/s of a trivial EA; `--scenarios` additionally builds the real EA and
runs every scenario).

## Commands and options

Run `$B --help` for the complete list. Most important:

| option | meaning |
|---|---|
| `--from/--to "yyyy.mm.dd[ hh:mi]"` | test range in server time (`--to` exclusive). Synthetic default 2021.01.04 + 91 days |
| `--ticks SPEC` | `synth:world=null\|edge,seed=N[,key=val..]`, `file:PATH` (binary tick file), `csv:PATH` (MT5 tick export) |
| `--world W --seed N` | shorthand for `--ticks synth:world=W,seed=N` |
| `--cache DIR` | generated/converted tick files (default `$MT5SIM_CACHE` or `~/.cache/mt5sim`) |
| `--out DIR` | reports (default `mt5sim_runs/<cmd>_<timestamp>`); `--root DIR` simulated installation (default `<out>/sim`), `--clean-root` |
| `--input K=V`, `--set FILE` | input overrides (`.set` format `K=V[\|\|...]`); an unknown input name is an error (exit 1) |
| `--warmup-days N` | tick history before `--from` (bars/ticks visible to the EA; default 30 backtest, 200 live) |
| `--restart-every-days N`, `--restart-at T`, `--downtime-min N`, `--kill-restart`, `--stale-restart` | live restarts (broker keeps executing SL/TP during the downtime; `--kill-restart` = no OnDeinit; `--stale-restart` = OnInit and the first timer event still see the cached quote from before the downtime, as when MT5 starts before it has reconnected) |
| `--currency EUR --rate 1.10` | account currency and its USD price (needed for any non-USD account) |
| `--hedging` / `--netting`, `--deposit`, `--leverage`, `--commission` (per lot round turn, half per side), `--stop-out` | account |
| `--symbol`, `--digits`, `--tick-size`, `--contract-size`, `--volume-min/step/max/limit`, `--stops-level`, `--freeze-level`, `--filling`, `--trade-mode`, `--sessions`, `--swap-long/short` | symbol |
| `--fault kind:key=val,...` | fault injection, see below |

Exit codes: 0 ok, 1 usage/config error or failed scenario, 2 input value parse error, 3 EA crashed
(critical runtime error), 4 OnInit failed.

Other commands: `gen-ticks` (`--world/--seed` or `--ticks synth:...`, `--from --to --out FILE`),
`import-csv --csv FILE --out FILE`, `export-csv --ticks SPEC --out FILE`, `tick-info --ticks SPEC`,
`list-scenarios`, `inputs`.

### Reports (`--out`)
* `account_report.json` - balance/equity, net profit, trades/wins/losses, profit factor (per closed
  position, net of commission/swap), max equity/balance drawdown (money and %), commission/swap sums,
  per-magic summary, restarts, crash message, OnTester value, setup/run time and ticks/s.
* `equity_daily.csv` (`date,balance,equity,min_equity,max_equity`), `trades.csv` (closed positions),
  `deals.csv`, `orders.csv`, `positions_open.csv`, `comment_last.txt`, `inputs.set` (effective inputs).
* `experts.log` - Print/journal output with simulated timestamps (`--echo` mirrors it to stdout).
* `sim/` - the simulated installation: `terminal/MQL5/Files` (live sandbox), `agent/MQL5/Files`
  (tester agent sandbox), `common/Files` (FILE_COMMON). The EA's own journals live there.

### Tick sources
* **Binary tick file** (`file:`): 256-byte header + `{int64 msc; int32 bid; int32 ask}` records in
  points, memory mapped. `import-csv` converts an MT5 tick export (`<DATE> <TIME> <BID> <ASK> ...`,
  tab separated, rows without bid/ask change carry the previous value).
* **Synthetic** (`synth:`): sessions Mon 01:00 - Fri 23:55 with a daily break 23:55 - 01:00, ~1 tick
  every 1-6 s (intraday seasonality), mid price kept inside the band 1800 - 2700 (reflection near the
  bounds), stochastic volatility regimes, jumps, weekend gaps, spread with session-edge widening,
  digits 2. A path depends only on the parameters and the seed (generation is anchored at
  2020.01.06), so different test ranges of the same seed see the same prices. 3.5 years generate in
  ~3 s and are cached in `--cache`.
  * `world=null`: no predictability.
  * `world=edge`: planted conditional momentum after compression breakouts: when an M5 bar closes
    beyond the range of the previous 12 bars and that range is tight (<= `edge_tight_atr` 2.2 x
    ATR14), a drift episode of 60-180 min starts: **continuation** of `edge_cont_atr` (1.6) ATR if the
    breakout is in liquid hours 08-17 (`edge_liquid_from/to`) and the range is very tight (<=
    `edge_very_tight_atr` 2.0 ATR), otherwise **mean reversion** of `edge_rev_atr` (0.9) ATR.
    About 9 % of the episodes are continuations (~110/year). Seen by the EA over 3.5 years (seed 1):
    signals in liquid hours with rangeW <= 2 ATR average +0.17 R, all others -0.3 ... -0.5 R.
  * Keys: `seed, start_price, low, high, vol, spread, jumps, weekend_gap, rate, edge_strength,
    edge_cont_atr, edge_rev_atr, edge_tight_atr, edge_very_tight_atr, edge_liquid_from,
    edge_liquid_to, edge_min_minutes, edge_max_minutes, edge_mode, edge_base, edge_tod_amp,
    edge_tod_peak, edge_range_slope, edge_range_ref, epoch`.
  * `edge_mode=smooth` (default `step` = the rule above): every tight-range breakout starts a drift of
    `dir * strength * (edge_base + edge_tod_amp*cos(2pi*(hour-edge_tod_peak)/24)
    + edge_range_slope*(edge_range_ref - range/ATR)) * ATR` (defaults -0.2, 1.0, 12.5, 0.8, 1.6), i.e. an
    effect that is linear in features a linear learner sees (positive control for the learning pipeline;
    the step world is an AND interaction that a linear model can only approximate).

### Fault injection (`--fault kind:key=val,...`, repeatable)
Kinds: `sltp_reject` (TRADE_ACTION_SLTP returns `retcodes`, default 10016; `apply=1` applies the
change although an error is returned, e.g. TIMEOUT), `deal_reject` (market orders), `requote`,
`trade_disabled` (symbol trade mode disabled -> 10017), `autotrading_off` (10027), `freeze` / `stops`
(`level=` points), `foreign` (opens a position `type=buy|sell,volume=,sl=,tp=,magic=,comment=` at
`from`). Common keys: `from`/`at`, `to` (server time), `count`, `prob`, `retcodes=a/b/c` (cycled).
Price overlays (piecewise-linear offsets added to bid and ask) are available to scenarios.

## Scenarios

`$B scenario <name>|all [--world/--seed/--ticks] [--from/--to] [--out DIR]`. Without explicit
options each scenario uses its own seed and range (listed below). Triggers are opportunistic
("run until the situation occurs", generous limits); every assertion prints `PASS`/`FAIL`, the run
ends with `SCENARIO <name> PASSED|FAILED`. Every scenario also checks: the EA never crashed, the
broker SL of an EA position never moved against the position or was removed (checked on every
tick, also during downtimes), observation ids are unique in `observations.csv` and `dataset.dat`
(complete records).

| scenario | mode, default ticks | what happens / what is asserted |
|---|---|---|
| `restart_open_trade` | live, edge seed 7, 150 d | at the first EA position whose broker SL is beyond entry: restart (normal) -> `POS_RESTORED`, SL unchanged, INIT; 2 h later killed restart with 15 min downtime -> `POS_RESTORED` or `POS_CLOSED_OFFLINE`; exactly one `executions.csv` row, journals continue, one INIT per start |
| `restart_state_lost` | live, edge seed 7, 150 d | same trigger; `state.bin` + `state.mir` deleted during a 2 min downtime -> `STATE_NEW/RESET`, `POS_RECONSTRUCTED` with `sl0 == ORDER_SL` of the opening order (not the moved SL), `executions.csv` row with `reconstructed=1` and that `sl0` |
| `corrupt_model` | live, edge seed 7, 150 d, permissive gate inputs (*) | after 2 accepted models: corrupt `model_active.bin` -> restored from mirror (same version, file valid again, INIT `model=vN`); corrupt active+mirror -> `MODEL_ACTIVE_RESTORED_FROM_PREV` with the previous version; corrupt all -> `MODEL_CORRUPT_ALL_BASELINE`, INIT `model=v0`, EA keeps running 3 days |
| `sl_reject_fast_move` | backtest, edge seed 11, 240 d | A: SLTP rejected for 120 s (10016/10004/10012/10029) while the price runs to +2.5R and falls back to +0.3R -> `SL_MODIFY_REJECT`, broker SL stays sl0, no stage confirmation, `EMERGENCY_CLOSE` above sl0. B: rejected for 90 s while the price runs to +1.8R and holds -> `SL_MODIFY_OK` afterwards, SL >= break-even |
| `netting_foreign_position` | backtest netting, edge seed 3, 90 d | manual BUY 0.10 (magic 0) open from the start -> VALID signals with `FOREIGN_POSITION_NETTING`, manual position untouched on every tick, no EA order/deal, no EXECUTED |
| `min_lot_too_large` | backtest, deposit 100, edge seed 5, 90 d | VALID signals rejected `LOT_TOO_SMALL`, no orders (never rounded up to the minimum lot) |
| `eur_account` | backtest EUR (rate 1.25), deposit 100000, edge seed 3, 120 d | first trade stopped at its initial SL: realized loss incl. commission / (equity at open x InpRiskPercent) in [0.85, 1.10]; `run_info.csv` account_currency EUR |
| `loss_lock_persist` | live, edge seed 7, 150 d | price gap of >= 6R against an EA position (SL filled at the gap) -> `LOCK_DAY`; restart; for the rest of the day no EA entries, every VALID signal rejected `LOCK_DAY`, Comment shows `Sperre: Tag` (sampled every minute) |
| `tester_isolation` | 2 backtests on the same installation, edge seed 3, 2021.01.04-02.15, `InpRunTag=ISO`, `InpHoldoutStart` = middle | each run creates its own `GMLT/ISO_<nonce>` folder, run 2 starts with `dataset=0`, identical trades/profit, one `GML_Reports` folder per run, nothing in the live sandbox |
| `fixed_target_tp_repair` | live, edge seed 11, 120 d, `InpExitMode=1`, every market fill slips 0.30 | SLTP requests rejected until 60 s after the fill, so the one-shot TP correction at entry fails (`TP_CORRECT_REJECT`) -> after the window `TP_CORRECTED`, broker TP = fill + 3R measured from the real fill, SL kept |
| `trades_cap_state_lost` | live, edge seed 7, 90 d, `InpMaxTradesPerDay=1` | first trade that opens and closes early on one day; `state.bin` + `state.mir` deleted during a 2 min restart -> `NEW_DAY ... trades=1` from the broker history, exactly one EA entry on that day |
| `period_reference_restart` | live, edge seed 7, 300 d | A: restart in the daily break while an EA position is in floating loss, with a foreign EURUSD deal booked in the break before the first gold tick -> `NEW_DAY` reference = equity at the first tick (not the balance; the foreign deal does not mark the day start as missed). D: as A, but a manual fill on this symbol at the session open + 10 ms and the EA back 1.2 s / 5 s / 30 s later (first tick still in the first minute) -> reference = equity (a fill on the open tick is already in the equity, as for a running EA). D4 (only with a session table whose sessions all open at or after 01:00, e.g. the default): as D with the EA back 5 s after the open, but `CopyTicks` times out (scenario hook `Terminal::copyTicksTimeout`) -> the session table says the current minute is the first trading minute, reference = equity. A and D count an attempt only if the balance estimate differs from the equity (otherwise the gap removed the floating loss and the attempt is skipped). B: account credit 500, EA trade closed with a loss, state deleted the same day -> reference = equity - realized P/L of the day (credit counted, the loss still counts). C: as B, but the local M1 history is still stale at the restart (scenario hook `Terminal::staleM1BeforeSec`: M1 series end before the day start) -> same reference; the EA's own loss deal of the day (this symbol, before the current tick) marks the period as missed. C2: as C, but the first tick after the restart is in the same minute as the loss; an attempt counts only if the loss is the only own-symbol trade deal of the day before its minute (losing position opened on an earlier day). C3: as C2, but the tick history is not available at the restart (scenario hook `Terminal::copyTicksTimeout`: `CopyTicks` returns no tick with `ERR_HISTORY_TIMEOUT`; `CopyTicksRange` is unaffected) -> the session table is already open before the current minute, so the loss still counts (D4 covers the opposite outcome of the session table). B, C, C2 and C3 count an attempt only if the realized P/L of the day is a net loss of more than 1.05 (the checks assert reference > equity + 1; a smaller net loss L gives reference = equity + L, not clearly above the equity + 1 in the 2-decimal `NEW_DAY` values; with a net gain the EA keeps the equity) and smaller than the credit (a loss >= credit puts even a balance-based estimate at or above the equity, so it does not test that the loss counts although credit > loss). E: broker bookkeeping deals on this symbol at 00:00 in the daily break (`DEAL_REASON_ROLLOVER` OUT with -150 P/L and -5 swap plus IN), EA back at 00:30 -> reference = equity, no day lock on the first tick of the new day. `run_tests.sh --scenarios` also runs this scenario with session tables that open before the first real tick (`--sessions 00:00-23:55` and `00:59-23:55`); case D must still pass. The M1 window keeps `--max-bars` bars ending at the newest visible bar (unit test `stale_m1_hook`) |

Restart equivalence (real EA, `tests/restart_equivalence.py <binary> <dir>`, also run by
`tests/run_tests.sh --scenarios`): a live run without restarts and the same run with killed restarts
every 5 days, 3 h downtime and `--stale-restart` must produce the same observations (id, entry,
stop, exit, net R, exit reason, stage) and the same VALID signals; one-entry-per-breakout (spec 2.3
rule 8) must hold in both runs and in a first-install run with a 150-day bootstrap whose replay is
still running while new live bars arrive; no duplicate observation ids or `executions.csv` rows.

(*) `corrupt_model` overrides (documented, the scenario tests model persistence, not learning):
`InpMinTrainObs=100 InpUpdateEveryObs=10 InpMinTrainSamples=40 InpGateMinSignals=20
InpGateMinTrades=1 InpGateMinImproveR=-100 InpGateRequirePositive=false InpGateMaxDDRatio=100
InpGateDDTolR=1000 InpGateMinTStat=-1000 InpModelThresholdR=-1000`.

## Semantics (what is emulated, and where MT5 behaviour was assumed)

Translation (`mq5_to_cpp.py`, sec 15): see the header of the script. The EA translation unit sees
only the sec-14 API: any other MQL5 function, any C++ library call (`std::`), `string + number`,
etc. is a compile error. `#line` maps compiler errors, sanitizer reports and runtime errors to
`.mq5` lines.

Runtime errors behave like MQL5 critical errors: array out of range, zero divide (FP traps for
division by zero and invalid operations while EA code runs, integer division by zero), invalid
`StringFormat` argument types (e.g. `%d` with a 64-bit value) stop the EA with a journal message
(`file.mq5:line, function`), the run ends with exit code 3. Note: the compiler may delete
floating-point operations whose result is unused, so a zero divide in dead code does not trap
(MQL5 would).

Broker/terminal:
* Ticks are processed in order; broker SL/TP are checked on every tick **before** `OnTick`
  (long: bid <= SL / bid >= TP, short: ask >= SL / ask <= TP) and filled **at the tick price** (gap
  fills are worse than the SL). Market orders fill at the current bid/ask (+ optional `--slippage`).
* Hedging and netting accounts; position ticket = position identifier = ticket of the opening
  order; netting: same-direction orders add (volume-weighted price), opposite ones reduce/close/reverse.
* Commission per lot (account currency), half charged on the entry deal and half on the exit deal.
* Validation retcodes: invalid volume (min/max/step) 10014, invalid stops (wrong side, inside the
  stops level) 10016, frozen (SL/TP modification within the freeze level) 10029, no changes 10025,
  no money (margin) 10019, unsupported filling 10030, market closed (outside sessions) 10018,
  trade disabled 10017, autotrading off 10027. Stops-level distance equal to the limit is allowed,
  freeze-level distance equal to the limit is frozen (assumed).
* `ORDER_FILLING_RETURN` is accepted for market orders (market execution) unless `--allow-return 0`.
* Market close of a position whose SL/TP lies within the freeze level is allowed unless
  `--freeze-blocks-close` (assumed; MT5 brokers differ).
* `OrderCalcProfit`/`OrderCalcMargin` and deal profits convert USD to the account currency with
  `--rate` (fixed rate). Margin = volume x contract size x price / leverage (Forex formula, assumed).
* Swaps: per lot and day in account currency at the day change, triple on Wednesday, none on
  weekends (assumed; default 0). Stop-out: at margin level < `--stop-out` % the worst position is
  closed (reason SO).
* Tester end: open positions are closed at the last price ("end of test"), then `OnTester`, then
  `OnDeinit(REASON_REMOVE)`. Live end: `OnDeinit(REASON_CLOSE)`; positions stay open.
* `TesterStatistics` (STAT_PROFIT, GROSS_PROFIT/LOSS, PROFIT_FACTOR, TRADES, EQUITY_DD(_RELATIVE),
  ...) are deal based like MT5's report; `account_report.json` profit factor is per closed position.
* Clock: tester `TimeCurrent()` = simulated time (the EA's `OnInit` sees `--from`); live
  `TimeCurrent()` = time of the last quote (as in MT5), the terminal starts at `--from`. Timers fire on
  simulated time between ticks, in live also at weekends; missed timer events are not queued.
* Bars (M1/M5/M15/M30/H1/H4/D1) are built from bid ticks including the warm-up history; at most
  `--max-bars` (100000) bars per timeframe are visible. History (ticks, bars, deals) before the test
  start is available to `CopyTicksRange`/`CopyTicks`/`CopyRates`; they never return ticks after the
  current one.
* Every tick calls `OnTick`, however long the previous handler ran (MT5 drops ticks that arrive while
  `OnTick` is still running). `ERR_HISTORY_TIMEOUT` is produced only by `CopyTicks` with the scenario
  hook `Terminal::copyTicksTimeout`; `CopyTicksRange` (replay/catch-up) never returns it.
* Restart = `OnDeinit` (unless killed) + destroy the EA object + broker keeps running for the
  downtime + construct a new EA object (fresh globals) + `OnInit`. Files, positions and history persist.
* Files: sandbox per mode (`terminal/` live, `agent/` tester), `FILE_COMMON` -> `common/Files`.
  Paths may not escape the sandbox. `FileFlush` does not fsync unless `--fsync`. TXT/CSV files are
  ANSI with CRLF line ends, `FILE_UNICODE` is UTF-16LE.
* `Print` goes to `experts.log` (and `--echo`), `Comment` is captured (`comment_last.txt`, scenarios).
* Account: login 51234567, company "MT5Sim Markets Ltd.", server "MT5Sim-Demo", demo, leverage 100,
  deposit 10000 USD, commission 7 per lot round turn, symbol XAUUSD.r (digits 2, point 0.01,
  contract 100, volume 0.01 .. 100 step 0.01, filling FOK|IOC, market execution).
