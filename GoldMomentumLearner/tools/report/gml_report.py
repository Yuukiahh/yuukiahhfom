#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gml_report.py - Auswertung der GoldMomentumLearner-Journale (MT5-Tester / mt5sim).

Liest einen oder mehrere Lauf-Ordner (jeweils die Journale aus DESIGN_SPEC §10:
observations.csv, signals.csv, models.csv, executions.csv, events.csv, run_info.csv,
optional summary.txt und eine mt5sim account_report.json) und erzeugt einen deutschen
Markdown-Bericht plus JSON.

Kernstück ist ``portfolio_sim`` - eine exakte Nachbildung von ``GML_PortfolioSim``
(DESIGN_SPEC §7.5, im EA für Gate UND Tester-Zusammenfassung verwendet):

* Beobachtungen in Einstiegsreihenfolge (entry_msc, id);
* genommenes Signal wird Trade, außer blockiert durch
  - einen früheren ausgeführten Trade, der noch offen ist (exit_msc > entry_msc) -> max. 1 Position,
  - InpMaxTradesPerDay je Serverkalendertag des Einstiegs,
  - Tagessperre: realisiertes R des Tages (Trades mit exit <= entry, Exit-Tag = Einstiegstag)
    <= -InpMaxDailyLossPct/InpRiskPercent,
  - Wochensperre analog (Woche beginnt Montag 00:00 Serverzeit) mit InpMaxWeeklyLossPct;
* ausgelassene/blockierte Signale zählen 0 R; R/Signal = Summe R / Anzahl Basissignale;
* Max-DD in R auf der kumulierten R-Kurve (Exit-Reihenfolge = Einstiegsreihenfolge, da max.
  eine Position), Profitfaktor (999 = keine Verluste), Zinseszins-Equity
  ``eq *= 1 + risk% * R`` mit Intra-Trade-Tief ``1 + risk% * min(maeR, 0)``.

Aufruf:
  gml_report.py --runs <dir> [<dir>...] --out <report.md> [--json out.json]
                [--holdout-start 'yyyy.mm.dd hh:mi'] [--deposit 10000] [--strict]

``--runs`` akzeptiert Lauf-Ordner, Eltern-Ordner (z. B. ...\\Common\\Files\\GML_Reports) und
Glob-Muster (werden selbst expandiert, auch unter Windows).

Exit-Codes: 0 ok, 2 Eingabefehler (keine Läufe), 3 nur mit --strict: echte Abweichung beim
Abgleich mit summary.txt.
"""
from __future__ import annotations

import argparse
import datetime as _dt
import glob
import io
import json
import math
import os
import re
import sys
from dataclasses import dataclass, field
from typing import Any, Dict, Iterable, List, Optional, Sequence, Tuple

import numpy as np
import pandas as pd

TOOL_VERSION = "1.0"

# ----------------------------------------------------------------------------------------------
# constants
# ----------------------------------------------------------------------------------------------
VARIANTS = ("BASELINE", "FROZEN", "ADAPTIVE")
LEARNING_VARIANTS = ("ADAPTIVE", "FROZEN")
VARIANT_DE = {"BASELINE": "BASIS", "FROZEN": "EINGEFROREN", "ADAPTIVE": "ADAPTIV"}
VARIANT_FROM_TAG = {"BASE": "BASELINE", "BASELINE": "BASELINE", "0": "BASELINE",
                    "FROZEN": "FROZEN", "1": "FROZEN",
                    "ADAPT": "ADAPTIVE", "ADAPTIVE": "ADAPTIVE", "2": "ADAPTIVE"}
EXIT_FROM_TAG = {"TR": "TR", "0": "TR", "FT": "FT", "1": "FT"}
EXIT_DE = {"TR": "Trend-Runner (TR)", "FT": "Festes Ziel (FT)", "?": "unbekannter Exit-Modus"}
EXIT_ORDER = {"TR": 0, "FT": 1, "?": 2}

# extra cost per trade in price units for the cost sensitivity (task: 0, +0.05, +0.10, +0.20, +0.30)
EXTRA_COSTS = (0.0, 0.05, 0.10, 0.20, 0.30)
COST_COMMISSION_X2 = "commission_x2"

# --- pre-registered evaluation criteria (fixed on purpose: NOT configurable) ---
CRIT_MIN_IMPROVE_R = 0.02     # (a) R/signal advantage vs BASELINE
CRIT_CI_LEVEL = 0.90          # (b) paired bootstrap CI level, lower bound must be > 0
CRIT_DD_TOL_R = 2.0           # (c) max DD in R <= BASELINE + 2R
CRIT_STRESS_EXTRA = 0.10      # (d) advantage (a) must persist at +0.10 extra cost per trade
BOOT_N = 10000                # bootstrap resamples of signals
BOOT_SEED = 5260517           # fixed seed (= default magic number of the EA)
# (e) selectivity vs. a random filter with the same acceptance count. Added 2026-12-02 after the
# synthetic calibration (null worlds: a model that mostly abstains from a cost-losing base strategy
# passed (a)-(d) without any real selection skill), BEFORE any evaluation on real data.
CRIT_SEL_N = 2000             # random filters (each takes exactly as many signals as the variant)
CRIT_SEL_ALPHA = 0.05         # share of random filters with R/signal >= variant must be <= alpha
FLOAT_EPS = 1e-9              # tolerance for >= / <= threshold comparisons

CROSSCHECK_TOL = 1e-6         # summary.txt vs recomputation
CSV_R_HALF_ULP = 0.5e-4       # net_r / mae_r are written with 4 decimals by the EA
PF_INF = 999.0                # EA convention: profit factor without losses
TOP_N = 10

# spec §1 defaults (used only if run_info.csv is missing a key)
SPEC_DEFAULTS = {
    "InpRiskPercent": 0.25, "InpMaxTradesPerDay": 3, "InpMaxDailyLossPct": 1.0,
    "InpMaxWeeklyLossPct": 2.5, "InpSlippagePrice": 0.05, "InpCommissionPerLot": 7.0,
    "InpReportExtraCost1": 0.10, "InpReportExtraCost2": 0.30, "InpHoldoutStart": 0,
}
# inputs that do not influence the observations / simulation (ignored for grouping)
GROUP_IGNORE_KEYS = {"InpVariant", "InpRunTag", "InpShowPanel", "InpVerboseLog",
                     "InpHoldoutStartText", "InpMagic"}

OBS_REQUIRED = ["id", "dir", "entry_ts", "exit_ts", "net_r", "mae_r", "risk_dist",
                "active_take", "frozen_take"]
OBS_NUMERIC = ["id", "source", "dir", "signal_ts", "entry_ts", "exit_ts", "entry", "sl0", "tp",
               "risk_dist", "cost_dist", "atr_ref", "spread", "exit_price", "stage", "net_r",
               "gross_r", "mfe_r", "mae_r", "active_ver", "active_pred", "active_take",
               "frozen_ver", "frozen_pred", "frozen_take", "executed", "exec_ticket",
               "entry_msc", "exit_msc"] + ["f%d" % j for j in range(11)]
EXEC_NUMERIC = ["obs_id", "ticket", "dir", "lots", "open_ts", "close_ts", "entry_req", "entry_fill",
                "sl0", "risk_dist", "risk_money", "exit_fill", "profit", "commission", "swap", "fee",
                "net_money", "real_r", "virtual_r", "diff_r", "stage_confirmed", "reconstructed"]
MODEL_NUMERIC = ["attempt_ts", "version", "n_total", "n_train", "n_val", "n_purged", "cutoff_ts",
                 "lambda_rel", "rps_cand", "rps_inc", "rps_base", "dd_cand", "dd_inc", "dd_base",
                 "trades_cand", "trades_inc", "trades_base", "t_base", "t_inc", "has_inc", "accepted"]
SIGNAL_NUMERIC = ["ts", "obs_id", "pred_active", "active_ver", "take_active", "pred_frozen",
                  "take_frozen", "entry", "sl", "risk_dist", "spread", "atr_ref", "lots"]
EVENT_WATCH = ["EMERGENCY_CLOSE", "SL_MODIFY_REJECT", "POS_RECONSTRUCTED", "POS_CLOSED_OFFLINE",
               "DATASET_TRUNCATED", "STATE_RESET", "MODEL_CORRUPT_ALL_BASELINE", "FILE_ERROR",
               "OBS_DUPLICATE_SKIPPED", "LOCK_DAY", "LOCK_WEEK", "FROZEN_SNAPSHOT"]


# ----------------------------------------------------------------------------------------------
# small helpers
# ----------------------------------------------------------------------------------------------
def _div(a: float, b: float, default: float = 0.0) -> float:
    """GML_Div: guarded division (0 divisor or non-finite result -> default)."""
    if b == 0.0:
        return default
    r = a / b
    if not math.isfinite(r):
        return default
    return r


def week_start_day(day: int) -> int:
    """GML_WeekStartDay: day index (days since 1970-01-01, a Thursday) of the Monday of that week."""
    offs = (day + 3) % 7
    return day - offs


def parse_time(text: Any) -> int:
    """Server time text ('yyyy.mm.dd hh:mi[:ss]', ISO, or epoch seconds) -> epoch seconds."""
    s = str(text).strip()
    if re.fullmatch(r"-?\d+", s):
        return int(s)
    fmts = ("%Y.%m.%d %H:%M:%S", "%Y.%m.%d %H:%M", "%Y.%m.%d", "%Y-%m-%d %H:%M:%S",
            "%Y-%m-%d %H:%M", "%Y-%m-%d", "%Y-%m-%dT%H:%M:%S", "%Y-%m-%dT%H:%M")
    for f in fmts:
        try:
            d = _dt.datetime.strptime(s, f)
        except ValueError:
            continue
        return int(d.replace(tzinfo=_dt.timezone.utc).timestamp())
    raise ValueError("unbekanntes Zeitformat: %r (erwartet 'yyyy.mm.dd hh:mi')" % s)


def fmt_time(ts: Any, seconds: bool = False) -> str:
    """epoch seconds (server time) -> 'yyyy.mm.dd hh:mi' like MQL TimeToString."""
    try:
        v = int(ts)
    except (TypeError, ValueError):
        return "-"
    if v <= 0:
        return "-"
    d = _dt.datetime.fromtimestamp(v, tz=_dt.timezone.utc)
    return d.strftime("%Y.%m.%d %H:%M:%S" if seconds else "%Y.%m.%d %H:%M")


def _finite(x: Any) -> bool:
    try:
        return x is not None and math.isfinite(float(x))
    except (TypeError, ValueError):
        return False


def _jsonable(obj: Any) -> Any:
    """Recursively convert numpy types / NaN / inf into JSON-safe values."""
    if isinstance(obj, dict):
        return {str(k): _jsonable(v) for k, v in obj.items()}
    if isinstance(obj, (list, tuple)):
        return [_jsonable(v) for v in obj]
    if isinstance(obj, np.ndarray):
        return [_jsonable(v) for v in obj.tolist()]
    if isinstance(obj, (np.bool_,)):
        return bool(obj)
    if isinstance(obj, (np.integer,)):
        return int(obj)
    if isinstance(obj, (float, np.floating)):
        f = float(obj)
        return f if math.isfinite(f) else None
    return obj


# ----------------------------------------------------------------------------------------------
# portfolio simulation (spec §7.5, exact port of GML_PortfolioSim)
# ----------------------------------------------------------------------------------------------
@dataclass
class SimParams:
    risk_percent: float = 0.25
    max_trades_per_day: int = 3
    max_daily_loss_pct: float = 1.0
    max_weekly_loss_pct: float = 2.5

    @property
    def day_limit_r(self) -> float:
        return -_div(self.max_daily_loss_pct, self.risk_percent, 0.0)

    @property
    def week_limit_r(self) -> float:
        return -_div(self.max_weekly_loss_pct, self.risk_percent, 0.0)


@dataclass
class SimResult:
    n_signals: int = 0
    taken: int = 0
    trades: int = 0
    blocked: int = 0
    skipped: int = 0
    skip_win: int = 0
    skip_loss: int = 0
    total_r: float = 0.0
    rps: float = 0.0
    max_dd_r: float = 0.0
    pf: float = 0.0
    gross_win: float = 0.0
    gross_loss: float = 0.0
    skip_win_r: float = 0.0
    skip_loss_r: float = 0.0
    eq_final: float = 1.0
    eq_max_dd_pct: float = 0.0
    blocked_position: int = 0
    blocked_lock_day: int = 0
    blocked_lock_week: int = 0
    blocked_max_trades: int = 0
    exit_equals_entry: int = 0          # previous exit == this entry (same msc / same second)
    per_signal: np.ndarray = field(default_factory=lambda: np.zeros(0))
    status: np.ndarray = field(default_factory=lambda: np.zeros(0, dtype=object))

    def summary(self) -> Dict[str, Any]:
        d = {k: getattr(self, k) for k in (
            "n_signals", "taken", "trades", "blocked", "skipped", "skip_win", "skip_loss",
            "total_r", "rps", "max_dd_r", "pf", "gross_win", "gross_loss", "skip_win_r",
            "skip_loss_r", "eq_final", "eq_max_dd_pct", "blocked_position", "blocked_lock_day",
            "blocked_lock_week", "blocked_max_trades", "exit_equals_entry")}
        d["pf_no_losses"] = bool(self.gross_loss <= 0.0 and self.gross_win > 0.0)
        return d


def portfolio_sim(entry_msc: Sequence[int], exit_msc: Sequence[int], net_r: Sequence[float],
                  mae_r: Sequence[float], take: Sequence[int], params: SimParams,
                  cost_r: Optional[Sequence[float]] = None) -> SimResult:
    """Exact port of the EA's GML_PortfolioSim (spec §7.5 + §11).

    All arrays describe the same signals IN ENTRY ORDER (sorted by entry_msc, then id).
    ``take``: policy decision (1 take, 0 skip). ``cost_r``: per-signal R deduction for the cost
    sensitivity (``extra/riskDist``); the traded R is ``net_r - cost_r``. Skipped signals are
    classified as winners/losers by the ORIGINAL net_r (> 0) but summed with the adjusted R,
    exactly like the EA.
    """
    e_msc = np.asarray(entry_msc, dtype=np.int64)
    x_msc = np.asarray(exit_msc, dtype=np.int64)
    nr = np.asarray(net_r, dtype=float)
    mae = np.asarray(mae_r, dtype=float)
    tk = np.asarray(take).astype(np.int64)
    n = int(e_msc.size)
    if not (x_msc.size == n and nr.size == n and mae.size == n and tk.size == n):
        raise ValueError("portfolio_sim: arrays must have equal length")
    if cost_r is None:
        cr = np.zeros(n)
    else:
        cr = np.asarray(cost_r, dtype=float)
        if cr.size != n:
            raise ValueError("portfolio_sim: cost_r length mismatch")
    if n > 1 and bool(np.any(np.diff(e_msc) < 0)):
        raise ValueError("portfolio_sim: signals must be in entry order")

    res = SimResult(n_signals=n)
    per = np.zeros(n)
    status = np.full(n, "", dtype=object)
    risk_frac = params.risk_percent / 100.0
    day_lim = params.day_limit_r
    week_lim = params.week_limit_r
    tr_exit: List[int] = []
    tr_entry_day: List[int] = []
    tr_r: List[float] = []
    cum = 0.0
    peak = 0.0
    eq = 1.0
    eq_peak = 1.0
    for k in range(n):
        r = float(nr[k]) - float(cr[k])
        if tk[k] == 0:
            res.skipped += 1
            status[k] = "SKIP"
            if float(nr[k]) > 0.0:
                res.skip_win += 1
                res.skip_win_r += r
            else:
                res.skip_loss += 1
                res.skip_loss_r += r
            continue
        res.taken += 1
        e = int(e_msc[k])
        e_day = (e // 1000) // 86400
        e_week = week_start_day(e_day)
        # max one position: the previous executed trade is still open
        if tr_exit and tr_exit[-1] > e:
            res.blocked += 1
            res.blocked_position += 1
            status[k] = "POSITION_OPEN"
            continue
        if tr_exit and tr_exit[-1] == e:
            res.exit_equals_entry += 1
        day_trades = 0
        day_r = 0.0
        week_r = 0.0
        for j in range(len(tr_exit) - 1, -1, -1):
            x_day = (tr_exit[j] // 1000) // 86400
            if tr_entry_day[j] == e_day:
                day_trades += 1
            if tr_exit[j] <= e:
                if x_day == e_day:
                    day_r += tr_r[j]
                if week_start_day(x_day) == e_week:
                    week_r += tr_r[j]
            if x_day < e_week and tr_entry_day[j] < e_day:
                break
        if day_trades >= params.max_trades_per_day or day_r <= day_lim or week_r <= week_lim:
            res.blocked += 1
            if day_r <= day_lim:
                res.blocked_lock_day += 1
                status[k] = "LOCK_DAY"
            elif week_r <= week_lim:
                res.blocked_lock_week += 1
                status[k] = "LOCK_WEEK"
            else:
                res.blocked_max_trades += 1
                status[k] = "MAX_TRADES_DAY"
            continue
        tr_exit.append(int(x_msc[k]))
        tr_entry_day.append(e_day)
        tr_r.append(r)
        per[k] = r
        status[k] = "TRADE"
        res.trades += 1
        res.total_r += r
        if r > 0.0:
            res.gross_win += r
        else:
            res.gross_loss += -r
        cum += r
        if cum > peak:
            peak = cum
        if peak - cum > res.max_dd_r:
            res.max_dd_r = peak - cum
        # compounding with intra-trade low
        low = eq * (1.0 + risk_frac * min(float(mae[k]), 0.0))
        if low < 0.0:
            low = 0.0
        dd_low = _div(eq_peak - low, eq_peak, 0.0) * 100.0
        if dd_low > res.eq_max_dd_pct:
            res.eq_max_dd_pct = dd_low
        eq = eq * (1.0 + risk_frac * r)
        if eq < 0.0:
            eq = 0.0
        if eq > eq_peak:
            eq_peak = eq
        dd_end = _div(eq_peak - eq, eq_peak, 0.0) * 100.0
        if dd_end > res.eq_max_dd_pct:
            res.eq_max_dd_pct = dd_end
    res.rps = _div(res.total_r, float(n), 0.0)
    if res.gross_loss > 0.0:
        res.pf = _div(res.gross_win, res.gross_loss, 0.0)
    else:
        res.pf = PF_INF if res.gross_win > 0.0 else 0.0
    res.eq_final = eq
    res.per_signal = per
    res.status = status
    return res


def extra_cost_r(risk_dist: Sequence[float], extra_price: float) -> np.ndarray:
    """R deduction for an extra cost per trade in price units: extra / riskDist (GML_Div)."""
    rd = np.asarray(risk_dist, dtype=float)
    out = np.zeros(rd.size)
    if extra_price == 0.0:
        return out
    ok = np.isfinite(rd) & (rd != 0.0)
    out[ok] = extra_price / rd[ok]
    out[~np.isfinite(out)] = 0.0
    return out


def commission_x2_r(risk_dist: Sequence[float], cost_dist: Sequence[float], slippage_price: float) -> np.ndarray:
    """R deduction for a doubled commission: one more commissionDist/riskDist per trade.

    commissionDist (price units) = cost_dist - InpSlippagePrice (spec §3.3)."""
    cd = np.asarray(cost_dist, dtype=float)
    comm = np.clip(np.nan_to_num(cd - float(slippage_price), nan=0.0), 0.0, None)
    rd = np.asarray(risk_dist, dtype=float)
    out = np.zeros(rd.size)
    ok = np.isfinite(rd) & (rd != 0.0)
    out[ok] = comm[ok] / rd[ok]
    out[~np.isfinite(out)] = 0.0
    return out


def order_index(entry_msc: Sequence[int], ids: Sequence[int]) -> np.ndarray:
    """Entry order of the EA (GML_SortIdx): ascending entry_msc, tie-break id (stable)."""
    return np.lexsort((np.asarray(ids, dtype=np.int64), np.asarray(entry_msc, dtype=np.int64)))


# ----------------------------------------------------------------------------------------------
# statistics: paired bootstrap, criteria, verdict
# ----------------------------------------------------------------------------------------------
@dataclass
class BootstrapResult:
    n: int
    mean: float
    ci_low: float
    ci_high: float
    p_le_zero: float
    n_boot: int
    seed: int
    level: float

    def as_dict(self) -> Dict[str, Any]:
        return dict(self.__dict__)


def paired_bootstrap_ci(diff: Sequence[float], n_boot: int = BOOT_N, seed: int = BOOT_SEED,
                        level: float = CRIT_CI_LEVEL) -> BootstrapResult:
    """Paired bootstrap of the mean per-signal difference.

    Definition (reproducible): rng = numpy Generator(PCG64(seed)); for each of the n_boot
    resamples draw n signal indices with ``rng.integers(0, n, size=n)`` and take the mean of the
    resampled differences. The CI is the (1-level)/2 and 1-(1-level)/2 quantile (numpy linear
    interpolation) of the resampled means."""
    d = np.asarray(diff, dtype=float)
    n = int(d.size)
    if n == 0:
        return BootstrapResult(0, float("nan"), float("nan"), float("nan"), float("nan"), n_boot, seed, level)
    rng = np.random.Generator(np.random.PCG64(seed))
    means = np.empty(n_boot)
    for b in range(n_boot):
        idx = rng.integers(0, n, size=n)
        means[b] = d[idx].mean()
    alpha = (1.0 - level) / 2.0
    lo, hi = np.quantile(means, [alpha, 1.0 - alpha])
    return BootstrapResult(n, float(d.mean()), float(lo), float(hi), float(np.mean(means <= 0.0)),
                           n_boot, seed, level)


def random_filter_test(obs: pd.DataFrame, take: np.ndarray, params: SimParams, n_rand: int = CRIT_SEL_N,
                       seed: int = BOOT_SEED) -> Dict[str, Any]:
    """Selectivity test (criterion e): compare the variant's R/signal with ``n_rand`` random filters
    that take exactly as many of the same signals (uniformly without replacement), each run through
    the identical portfolio simulation (positions, daily cap, locks). ``p`` = share of random filters
    with R/signal >= the variant's. A variant that takes no signal or every signal has no selection
    to test (p = NaN -> criterion fails). Deterministic: rng = Generator(PCG64(seed)),
    ``rng.choice(n, m, replace=False)`` per filter."""
    tk = np.asarray(take).astype(np.int64)
    n = int(tk.size)
    m = int(tk.sum())
    out: Dict[str, Any] = {"n": n, "n_take": m, "n_rand": int(n_rand), "seed": int(seed),
                           "rps_var": float("nan"), "rand_mean": float("nan"), "rand_q95": float("nan"),
                           "p": float("nan"), "applicable": False}
    if n == 0:
        return out
    out["rps_var"] = simulate(obs, tk, params).rps
    if m == 0 or m == n or n_rand <= 0:
        return out
    rng = np.random.Generator(np.random.PCG64(seed))
    vals = np.empty(n_rand)
    t = np.zeros(n, dtype=np.int64)
    for k in range(n_rand):
        t[:] = 0
        t[rng.choice(n, m, replace=False)] = 1
        vals[k] = simulate(obs, t, params).rps
    out["rand_mean"] = float(vals.mean())
    out["rand_q95"] = float(np.quantile(vals, 0.95))
    out["p"] = float(np.mean(vals >= out["rps_var"] - FLOAT_EPS))
    out["applicable"] = True
    return out


@dataclass
class CriteriaResult:
    variant: str
    delta_rps: float
    ci_low: float
    dd_var: float
    dd_base: float
    delta_rps_cost: float
    sel_p: float
    a_improve: bool
    b_ci: bool
    c_dd: bool
    d_cost: bool
    e_select: bool

    @property
    def passed(self) -> bool:
        return bool(self.a_improve and self.b_ci and self.c_dd and self.d_cost and self.e_select)

    def as_dict(self) -> Dict[str, Any]:
        d = dict(self.__dict__)
        d["passed"] = self.passed
        return d


def check_criteria(variant: str, rps_var: float, rps_base: float, ci_low: float, dd_var: float,
                   dd_base: float, rps_var_cost: float, rps_base_cost: float, sel_p: float) -> CriteriaResult:
    """Pre-registered criteria (a)-(e) for one learning variant vs BASELINE (same signals)."""
    def ok(x: float) -> bool:
        return _finite(x)
    delta = rps_var - rps_base if ok(rps_var) and ok(rps_base) else float("nan")
    delta_c = rps_var_cost - rps_base_cost if ok(rps_var_cost) and ok(rps_base_cost) else float("nan")
    a = ok(delta) and delta >= CRIT_MIN_IMPROVE_R - FLOAT_EPS
    b = ok(ci_low) and ci_low > 0.0
    c = ok(dd_var) and ok(dd_base) and dd_var <= dd_base + CRIT_DD_TOL_R + FLOAT_EPS
    d = ok(delta_c) and delta_c >= CRIT_MIN_IMPROVE_R - FLOAT_EPS
    e = ok(sel_p) and sel_p <= CRIT_SEL_ALPHA + FLOAT_EPS
    return CriteriaResult(variant, delta, ci_low, dd_var, dd_base, delta_c, sel_p, bool(a), bool(b), bool(c),
                          bool(d), bool(e))


def trading_recommendation(passing: Sequence[str], rps: Dict[str, float], rps_cost: Dict[str, float]) -> Dict[str, Any]:
    """Absolute statement (separate from the learning verdict): the default variant is the first passing
    learning variant (ADAPTIVE before FROZEN), else BASELINE. It counts as profitable in the holdout only
    if its R/signal is > 0 with the costs of the run AND with +CRIT_STRESS_EXTRA extra cost per trade."""
    default = passing[0] if passing else "BASELINE"
    r0 = rps.get(default, float("nan"))
    r1 = rps_cost.get(default, float("nan"))
    prof = _finite(r0) and _finite(r1) and r0 > 0.0 and r1 > 0.0
    return {"default_variant": default, "rps": r0, "rps_cost": r1, "profitable": bool(prof)}


def exit_mode_verdict(results: Dict[str, CriteriaResult]) -> Tuple[bool, List[str]]:
    """Robust learning advantage for an exit mode iff ADAPTIVE or FROZEN meets ALL criteria."""
    passing = [v for v in LEARNING_VARIANTS if v in results and results[v].passed]
    return (len(passing) > 0, passing)


# ----------------------------------------------------------------------------------------------
# file reading
# ----------------------------------------------------------------------------------------------
def read_text(path: str) -> str:
    """Read an EA text file (ANSI/UTF-8/UTF-16 with BOM); removes all CR (\\r\\n and \\r\\r\\n)."""
    with open(path, "rb") as fh:
        raw = fh.read()
    if raw.startswith(b"\xff\xfe") or raw.startswith(b"\xfe\xff"):
        txt = raw.decode("utf-16", errors="replace")
    elif raw.startswith(b"\xef\xbb\xbf"):
        txt = raw[3:].decode("utf-8", errors="replace")
    else:
        try:
            txt = raw.decode("utf-8")
        except UnicodeDecodeError:
            txt = raw.decode("cp1252", errors="replace")
    return txt.replace("\r", "")


def read_csv_journal(path: str, numeric: Iterable[str] = (), warnings: Optional[List[str]] = None) -> pd.DataFrame:
    """Robust reader for the EA's comma separated journals (header line, no quoting).

    Lines with a wrong number of fields (e.g. truncated last line after a crash) and repeated
    header lines are dropped (with a warning). Numeric columns are converted (invalid -> NaN)."""
    if not os.path.isfile(path):
        return pd.DataFrame()
    lines = [ln for ln in read_text(path).split("\n") if ln.strip() != ""]
    if not lines:
        return pd.DataFrame()
    header = [h.strip() for h in lines[0].split(",")]
    rows = []
    bad = 0
    for ln in lines[1:]:
        parts = ln.split(",")
        if [p.strip() for p in parts] == header:
            continue
        if len(parts) != len(header):
            bad += 1
            continue
        rows.append(parts)
    if bad and warnings is not None:
        warnings.append("%s: %d Zeile(n) mit falscher Feldanzahl ignoriert" % (os.path.basename(path), bad))
    df = pd.DataFrame(rows, columns=header)
    for c in numeric:
        if c in df.columns:
            df[c] = pd.to_numeric(df[c].str.strip(), errors="coerce")
    return df


def read_run_info(path: str) -> Dict[str, str]:
    info: Dict[str, str] = {}
    if not os.path.isfile(path):
        return info
    lines = read_text(path).split("\n")
    for i, ln in enumerate(lines):
        if not ln.strip():
            continue
        if i == 0 and ln.strip().lower() == "key,value":
            continue
        if "," not in ln:
            continue
        k, v = ln.split(",", 1)
        info[k.strip()] = v.strip()
    return info


def read_summary(path: str) -> Tuple[Optional[Dict[str, str]], str]:
    """summary.txt -> (machine readable [data] block as dict or None, full text)."""
    if not os.path.isfile(path):
        return None, ""
    txt = read_text(path)
    data: Dict[str, str] = {}
    in_data = False
    for ln in txt.split("\n"):
        s = ln.strip()
        if s == "[data]":
            in_data = True
            continue
        if in_data:
            if s.startswith("[") and s.endswith("]"):
                break
            if "=" in s:
                k, v = s.split("=", 1)
                data[k.strip()] = v.strip()
    return (data if in_data else None), txt


ACCOUNT_KEYS = {
    "initial_deposit": ["initial_deposit", "deposit", "start_balance", "initialdeposit", "startbalance"],
    "net_profit": ["net_profit", "netprofit", "total_net_profit", "profit"],
    "final_balance": ["final_balance", "finalbalance", "balance_end", "balance"],
    "final_equity": ["final_equity", "finalequity", "equity_end", "equity"],
    "profit_factor": ["profit_factor", "profitfactor"],
    "trades": ["trades_count", "n_trades", "num_trades", "total_trades", "trades"],
    "max_equity_dd_pct": ["max_equity_dd_pct", "equity_dd_pct", "max_dd_pct", "maxddpct",
                          "equity_drawdown_pct", "max_drawdown_pct", "equity_ddrel_percent"],
    "max_equity_dd_money": ["max_equity_dd_money", "max_equity_dd", "max_dd_money", "maxddmoney", "equity_dd",
                            "max_drawdown_money", "max_drawdown"],
    "commission": ["commission", "commission_sum", "commissionsum"],
    "swap": ["swap", "swap_sum", "swapsum"],
    "on_tester": ["on_tester", "ontester", "ontester_return"],
}
ACCOUNT_TEXT_KEYS = ("symbol", "from", "to", "mode")
ACCOUNT_SEARCH_LEVELS = 6


def _flatten_json(obj: Any, prefix: str = "", out: Optional[Dict[str, Any]] = None, depth: int = 0) -> Dict[str, Any]:
    if out is None:
        out = {}
    if depth > 4:
        return out
    if isinstance(obj, dict):
        for k, v in obj.items():
            key = (prefix + "." if prefix else "") + str(k)
            if isinstance(v, (dict,)):
                _flatten_json(v, key, out, depth + 1)
            else:
                out[key] = v
    return out


def read_account_report(path: str) -> Optional[Dict[str, Any]]:
    """mt5sim account_report.json (format owned by mt5sim) -> normalised dict of known numbers.

    The reader is tolerant: it searches (case-insensitive, nested objects allowed, shallowest
    match wins) for common key spellings; a list value for 'trades' is counted."""
    if not os.path.isfile(path):
        return None
    try:
        obj = json.loads(read_text(path))
    except (ValueError, OSError):
        return {"_error": "account_report.json nicht lesbar"}
    flat = _flatten_json(obj)
    if isinstance(obj, dict):
        for k, v in obj.items():
            if isinstance(v, list) and str(k).lower() in ("trades", "deals", "positions"):
                flat["_count." + str(k).lower()] = len(v)
    norm: Dict[str, Any] = {}
    by_leaf: List[Tuple[int, str, str, Any]] = []
    for k, v in flat.items():
        leaf = k.split(".")[-1].lower()
        by_leaf.append((k.count("."), leaf, k, v))
    by_leaf.sort(key=lambda t: t[0])
    for target, aliases in ACCOUNT_KEYS.items():
        for alias in aliases:
            hit = None
            for depth, leaf, k, v in by_leaf:
                if leaf == alias and isinstance(v, (int, float)) and not isinstance(v, bool):
                    hit = (k, float(v))
                    break
            if hit is not None:
                norm[target] = hit[1]
                norm["_key." + target] = hit[0]
                break
    if "trades" not in norm and "_count.trades" in flat:
        norm["trades"] = float(flat["_count.trades"])
        norm["_key.trades"] = "len(trades)"
    if isinstance(obj, dict):
        for k in ACCOUNT_TEXT_KEYS:
            if isinstance(obj.get(k), str):
                norm["_" + k] = obj[k]
    norm["_path"] = path
    return norm


def _account_matches_run(acc: Dict[str, Any], info: Dict[str, str], summary: Optional[Dict[str, str]]) -> bool:
    """An account_report.json found ABOVE a run folder (mt5sim writes it into its --out folder,
    the EA journals live in <out>/sim/...) is only used if it provably belongs to that run."""
    checks = 0
    sym = info.get("symbol", "")
    if acc.get("_symbol") and sym:
        if acc["_symbol"] != sym:
            return False
        checks += 1
    st = info.get("start_time", "")
    if acc.get("_from") and st:
        if acc["_from"][:16] != st[:16]:
            return False
        checks += 1
    if summary and "ontester_return" in summary and _num(acc.get("on_tester")) is not None:
        try:
            if abs(float(summary["ontester_return"]) - float(acc["on_tester"])) > 2e-6:
                return False
            checks += 1
        except ValueError:
            pass
    if summary and "tester.trades" in summary and _num(acc.get("trades")) is not None:
        try:
            if int(float(summary["tester.trades"])) != int(acc["trades"]):
                return False
            checks += 1
        except ValueError:
            pass
    return checks >= 2


def find_account_report(path: str, info: Dict[str, str], summary: Optional[Dict[str, str]],
                        warnings: List[str], name: str) -> Optional[Dict[str, Any]]:
    """account_report.json in the run folder, else in up to ACCOUNT_SEARCH_LEVELS parent folders
    (mt5sim layout <out>/account_report.json + <out>/sim/common/Files/GML_Reports/<run>/)."""
    own = os.path.join(path, "account_report.json")
    if os.path.isfile(own):
        return read_account_report(own)
    cur = os.path.abspath(path)
    for _ in range(ACCOUNT_SEARCH_LEVELS):
        parent = os.path.dirname(cur)
        if parent == cur:
            break
        cur = parent
        cand = os.path.join(cur, "account_report.json")
        if os.path.isfile(cand):
            acc = read_account_report(cand)
            if acc is None or "_error" in acc:
                warnings.append("%s: %s nicht lesbar - ignoriert" % (name, cand))
                return None
            if _account_matches_run(acc, info, summary):
                return acc
            warnings.append("%s: %s passt nicht eindeutig zu diesem Lauf (Symbol/Start/OnTester/Trades) - "
                            "ignoriert" % (name, cand))
            return None
    return None


# ----------------------------------------------------------------------------------------------
# runs
# ----------------------------------------------------------------------------------------------
RUN_MARKERS = ("observations.csv", "run_info.csv")
RUN_SEARCH_DEPTH = 6  # mt5sim: <out>/sim/common/Files/GML_Reports/<run> is 5 levels below --out


def _is_run_dir(p: str) -> bool:
    return os.path.isdir(p) and any(os.path.isfile(os.path.join(p, m)) for m in RUN_MARKERS)


def discover_runs(specs: Sequence[str], warnings: List[str]) -> List[str]:
    """Expand --runs arguments: run folders, parent folders (searched up to RUN_SEARCH_DEPTH levels)
    and globs. A tester run whose journals exist twice (EA tester sandbox GMLT\\<tag>_<nonce> and the
    copy in Common\\Files\\GML_Reports, e.g. below an mt5sim --out folder) is used once, preferring
    the GML_Reports copy."""
    found: List[str] = []
    for spec in specs:
        cands = sorted(glob.glob(spec)) if any(ch in spec for ch in "*?[") else [spec]
        if not cands:
            warnings.append("--runs %s: kein Treffer" % spec)
        for c in cands:
            if _is_run_dir(c):
                found.append(os.path.abspath(c))
                continue
            if not os.path.isdir(c):
                warnings.append("--runs %s: kein Ordner" % c)
                continue
            sub: List[str] = []
            base_depth = os.path.abspath(c).rstrip(os.sep).count(os.sep)
            for root, dirs, _files in os.walk(c):
                dirs.sort()
                if os.path.abspath(root).count(os.sep) - base_depth >= RUN_SEARCH_DEPTH:
                    dirs[:] = []
                if _is_run_dir(root):
                    sub.append(os.path.abspath(root))
                    dirs[:] = []
            if not sub:
                warnings.append("--runs %s: keine Lauf-Ordner (observations.csv/run_info.csv) gefunden" % c)
            found.extend(sub)
    out: List[str] = []
    seen = set()
    for p in found:
        key = os.path.normcase(os.path.realpath(p))
        if key not in seen:
            seen.add(key)
            out.append(p)
    return _drop_sandbox_copies(out, warnings)


def _run_identity(path: str) -> Optional[Tuple[str, str, str, str, str]]:
    """(nonce, start_time, run tag, exit mode, variant) of a tester run; None without nonce (live)."""
    info = read_run_info(os.path.join(path, "run_info.csv"))
    nonce = info.get("nonce", "").strip()
    if not nonce:
        return None
    return (nonce, info.get("start_time", ""), info.get("InpRunTag", ""), info.get("InpExitMode", ""),
            info.get("InpVariant", ""))


def _drop_sandbox_copies(paths: List[str], warnings: List[str]) -> List[str]:
    def rank(p: str) -> int:
        parts = [x.lower() for x in os.path.normpath(p).split(os.sep)]
        if "gml_reports" in parts:
            return 0
        if "gmlt" in parts:
            return 2
        return 1
    keep: Dict[Any, str] = {}
    order: List[Any] = []
    for p in paths:
        ident = _run_identity(p)
        key = ident if ident is not None else ("path", p)
        if key not in keep:
            keep[key] = p
            order.append(key)
            continue
        a, b = keep[key], p
        winner, loser = (a, b) if rank(a) <= rank(b) else (b, a)
        keep[key] = winner
        warnings.append("Lauf %s liegt doppelt vor (Tester-Sandbox-Kopie) - verwendet: %s, ignoriert: %s"
                        % (key[0], winner, loser))
    return [keep[k] for k in order]


def _info_float(info: Dict[str, str], key: str) -> float:
    v = info.get(key)
    if v is None or v == "":
        return float(SPEC_DEFAULTS.get(key, 0.0))
    try:
        return float(v)
    except ValueError:
        return float(SPEC_DEFAULTS.get(key, 0.0))


@dataclass
class Run:
    path: str
    name: str
    info: Dict[str, str]
    obs: pd.DataFrame
    signals: pd.DataFrame
    models: pd.DataFrame
    executions: pd.DataFrame
    events: pd.DataFrame
    summary: Optional[Dict[str, str]]
    summary_text: str
    account: Optional[Dict[str, Any]]
    warnings: List[str]
    exit_mode: str = "?"
    variant: str = "?"
    run_tag: str = ""
    symbol: str = ""
    params: SimParams = field(default_factory=SimParams)
    slippage: float = 0.05
    commission: float = 7.0
    cost1: float = 0.10
    cost2: float = 0.30
    holdout_ea: int = 0
    digits: int = 2
    is_tester: Optional[int] = None
    msc_exact: bool = False

    @property
    def label(self) -> str:
        return "%s/%s" % (self.exit_mode, VARIANT_DE.get(self.variant, self.variant))


def prepare_observations(df: pd.DataFrame, warnings: List[str], name: str) -> pd.DataFrame:
    """Typed, de-duplicated observations sorted in the EA's entry order with entry/exit msc."""
    if df.empty:
        return pd.DataFrame(columns=OBS_REQUIRED + ["entry_msc", "exit_msc"])
    missing = [c for c in OBS_REQUIRED if c not in df.columns]
    if missing:
        warnings.append("%s: observations.csv ohne Spalten %s - Lauf nicht auswertbar" % (name, ", ".join(missing)))
        return pd.DataFrame(columns=OBS_REQUIRED + ["entry_msc", "exit_msc"])
    d = df.copy()
    for c in ("cost_dist", "active_pred", "frozen_pred", "active_ver", "frozen_ver", "source", "signal_ts",
              "executed", "entry", "exit_price"):
        if c not in d.columns:
            d[c] = 0.0
    if "exit_reason" not in d.columns:
        d["exit_reason"] = ""
    need = ["id", "dir", "entry_ts", "exit_ts", "net_r", "mae_r", "risk_dist", "active_take", "frozen_take"]
    bad = d[need].isna().any(axis=1)
    if bool(bad.any()):
        warnings.append("%s: %d Beobachtung(en) mit ungültigen Zahlen ignoriert" % (name, int(bad.sum())))
        d = d[~bad]
    d = d.copy()
    d["id"] = d["id"].astype(np.int64)
    dup = d["id"].duplicated(keep="first")
    if bool(dup.any()):
        warnings.append("%s: %d doppelte Beobachtungs-ID(s) ignoriert (erste behalten)" % (name, int(dup.sum())))
        d = d[~dup].copy()
    # millisecond resolution: the EA writes entry_ts/exit_ts = msc/1000; use *_msc columns if present
    if "entry_msc" in d.columns and d["entry_msc"].notna().all():
        d["entry_msc"] = d["entry_msc"].astype(np.int64)
    else:
        d["entry_msc"] = d["entry_ts"].astype(np.int64) * 1000
    if "exit_msc" in d.columns and d["exit_msc"].notna().all():
        d["exit_msc"] = d["exit_msc"].astype(np.int64)
    else:
        d["exit_msc"] = d["exit_ts"].astype(np.int64) * 1000
    d["entry_ts"] = d["entry_ts"].astype(np.int64)
    d["exit_ts"] = d["exit_ts"].astype(np.int64)
    neg = d["exit_msc"] < d["entry_msc"]
    if bool(neg.any()):
        warnings.append("%s: %d Beobachtung(en) mit Exit vor Einstieg" % (name, int(neg.sum())))
    order = order_index(d["entry_msc"].to_numpy(), d["id"].to_numpy())
    d = d.iloc[order].reset_index(drop=True)
    return d


def load_run(path: str) -> Run:
    warnings: List[str] = []
    name = os.path.basename(os.path.normpath(path))
    info = read_run_info(os.path.join(path, "run_info.csv"))
    if not info:
        warnings.append("%s: run_info.csv fehlt/leer - Spezifikations-Standardwerte werden verwendet" % name)
    obs_raw = read_csv_journal(os.path.join(path, "observations.csv"), OBS_NUMERIC, warnings)
    obs = prepare_observations(obs_raw, warnings, name)
    signals = read_csv_journal(os.path.join(path, "signals.csv"), SIGNAL_NUMERIC, warnings)
    models = read_csv_journal(os.path.join(path, "models.csv"), MODEL_NUMERIC, warnings)
    executions = read_csv_journal(os.path.join(path, "executions.csv"), EXEC_NUMERIC, warnings)
    events = read_csv_journal(os.path.join(path, "events.csv"), ["ts"], warnings)
    summary, summary_text = read_summary(os.path.join(path, "summary.txt"))
    account = find_account_report(path, info, summary, warnings, name)
    run = Run(path=path, name=name, info=info, obs=obs, signals=signals, models=models,
              executions=executions, events=events, summary=summary, summary_text=summary_text,
              account=account, warnings=warnings)
    run.msc_exact = bool("entry_msc" in obs_raw.columns and "exit_msc" in obs_raw.columns)
    run.exit_mode = EXIT_FROM_TAG.get(info.get("InpExitMode", "").strip().upper(), "?")
    run.variant = VARIANT_FROM_TAG.get(info.get("InpVariant", "").strip().upper(), "?")
    if summary:
        if run.exit_mode == "?":
            run.exit_mode = EXIT_FROM_TAG.get(summary.get("exit_mode", "").upper(), "?")
        if run.variant == "?":
            run.variant = VARIANT_FROM_TAG.get(summary.get("variant", "").upper(), "?")
    run.run_tag = info.get("InpRunTag", summary.get("run_tag", "") if summary else "")
    run.symbol = info.get("symbol", "")
    run.params = SimParams(risk_percent=_info_float(info, "InpRiskPercent"),
                           max_trades_per_day=int(round(_info_float(info, "InpMaxTradesPerDay"))),
                           max_daily_loss_pct=_info_float(info, "InpMaxDailyLossPct"),
                           max_weekly_loss_pct=_info_float(info, "InpMaxWeeklyLossPct"))
    run.slippage = _info_float(info, "InpSlippagePrice")
    run.commission = _info_float(info, "InpCommissionPerLot")
    run.cost1 = _info_float(info, "InpReportExtraCost1")
    run.cost2 = _info_float(info, "InpReportExtraCost2")
    ho = info.get("InpHoldoutStart")
    if (ho is None or ho == "") and summary and "holdout_start" in summary:
        ho = summary["holdout_start"]
    try:
        run.holdout_ea = int(float(ho)) if ho not in (None, "") else 0
    except ValueError:
        run.holdout_ea = 0
    try:
        run.digits = int(info.get("digits", "2"))
    except ValueError:
        run.digits = 2
    try:
        run.is_tester = int(info["tester"]) if "tester" in info else None
    except ValueError:
        run.is_tester = None
    if run.params.risk_percent <= 0.0:
        warnings.append("%s: InpRiskPercent <= 0 in run_info.csv - Standard 0.25 verwendet" % name)
        run.params.risk_percent = 0.25
    if run.is_tester == 1 and run.holdout_ea <= 0:
        warnings.append("%s: Testerlauf ohne InpHoldoutStart (0) - kein Abschlusstest definiert" % name)
    return run


def group_key(run: Run) -> Tuple:
    if not run.info:
        return ("__no_run_info__", run.path)
    items = tuple(sorted((k, v) for k, v in run.info.items()
                         if k.startswith("Inp") and k not in GROUP_IGNORE_KEYS))
    # tester runs of another test period (FromDate) are a different scenario, even with equal inputs
    period = run.info.get("start_time", "")[:10] if run.info.get("tester", "") == "1" else ""
    return (run.info.get("symbol", ""), period, items)


# ----------------------------------------------------------------------------------------------
# analysis
# ----------------------------------------------------------------------------------------------
def holdout_slice(obs: pd.DataFrame, holdout_ts: int) -> pd.DataFrame:
    """Holdout observations: entry_ts (= entryMsc/1000) >= holdout start (all if holdout <= 0)."""
    if obs.empty or holdout_ts <= 0:
        return obs
    return obs[obs["entry_ts"] >= int(holdout_ts)].reset_index(drop=True)


def policy_takes(obs: pd.DataFrame) -> Dict[str, np.ndarray]:
    n = len(obs)
    if n == 0:
        return {v: np.zeros(0, dtype=np.int64) for v in VARIANTS}
    return {"BASELINE": np.ones(n, dtype=np.int64),
            "FROZEN": (obs["frozen_take"].to_numpy() != 0).astype(np.int64),
            "ADAPTIVE": (obs["active_take"].to_numpy() != 0).astype(np.int64)}


def simulate(obs: pd.DataFrame, take: np.ndarray, params: SimParams, cost_r: Optional[np.ndarray] = None) -> SimResult:
    if len(obs) == 0:
        return portfolio_sim([], [], [], [], [], params)
    return portfolio_sim(obs["entry_msc"].to_numpy(), obs["exit_msc"].to_numpy(), obs["net_r"].to_numpy(),
                         obs["mae_r"].to_numpy(), take, params, cost_r)


def cost_label(extra: float) -> str:
    return "+%.2f" % extra


def skipped_lists(obs: pd.DataFrame, take: np.ndarray, pred_col: str, top_n: int = TOP_N) -> Dict[str, Any]:
    if len(obs) == 0:
        return {"winners": [], "losers": []}
    sk = obs[take == 0]

    def rows(d: pd.DataFrame) -> List[Dict[str, Any]]:
        out = []
        for _, r in d.iterrows():
            out.append({"id": int(r["id"]), "signal_ts": _int(r.get("signal_ts", 0)),
                        "entry_ts": int(r["entry_ts"]), "time": fmt_time(r["entry_ts"]),
                        "dir": "LONG" if r["dir"] > 0 else "SHORT", "net_r": float(r["net_r"]),
                        "pred": float(r.get(pred_col, 0.0)), "exit_reason": str(r.get("exit_reason", ""))})
        return out
    win = sk[sk["net_r"] > 0.0].sort_values(["net_r", "id"], ascending=[False, True]).head(top_n)
    los = sk[~(sk["net_r"] > 0.0)].sort_values(["net_r", "id"], ascending=[True, True]).head(top_n)
    return {"winners": rows(win), "losers": rows(los)}


def model_stats(models: pd.DataFrame, holdout_ts: int) -> Dict[str, Any]:
    out: Dict[str, Any] = {"attempts": 0, "accepted": 0, "holdout_attempts": 0, "holdout_accepted": 0,
                           "reasons": {}, "holdout_reasons": {}, "accepted_models": [], "available": False}
    if models.empty or "accepted" not in models.columns:
        return out
    m = models.copy()
    m["accepted"] = m["accepted"].fillna(0).astype(int)
    m["attempt_ts"] = m["attempt_ts"].fillna(0).astype(np.int64)
    reason = m["reason"].astype(str) if "reason" in m.columns else pd.Series([""] * len(m))
    m["code"] = [("ACCEPTED" if a == 1 else (r.strip().split(" ")[0] if r.strip() else "UNBEKANNT"))
                 for a, r in zip(m["accepted"], reason)]
    in_ho = (m["attempt_ts"] >= holdout_ts) if holdout_ts > 0 else pd.Series([False] * len(m), index=m.index)
    out["available"] = True
    out["attempts"] = int(len(m))
    out["accepted"] = int((m["accepted"] == 1).sum())
    out["holdout_attempts"] = int(in_ho.sum())
    out["holdout_accepted"] = int(((m["accepted"] == 1) & in_ho).sum())
    rej = m[m["accepted"] != 1]
    out["reasons"] = {k: int(v) for k, v in rej["code"].value_counts().sort_index().items()}
    out["holdout_reasons"] = {k: int(v) for k, v in rej[in_ho.loc[rej.index]]["code"].value_counts().sort_index().items()}
    acc = m[m["accepted"] == 1]
    for _, r in acc.iterrows():
        out["accepted_models"].append({
            "version": int(r.get("version", 0)), "attempt_ts": int(r["attempt_ts"]), "time": fmt_time(r["attempt_ts"]),
            "in_holdout": bool(holdout_ts > 0 and r["attempt_ts"] >= holdout_ts),
            "n_train": _num(r.get("n_train")), "n_val": _num(r.get("n_val")),
            "rps_cand": _num(r.get("rps_cand")), "rps_base": _num(r.get("rps_base")), "rps_inc": _num(r.get("rps_inc")),
            "dd_cand": _num(r.get("dd_cand")), "dd_base": _num(r.get("dd_base")),
            "trades_cand": _num(r.get("trades_cand")), "t_base": _num(r.get("t_base"))})
    last = m.iloc[-1]
    out["last_attempt"] = {"version": _num(last.get("version")), "time": fmt_time(last["attempt_ts"]),
                           "accepted": int(last["accepted"]), "reason": str(last.get("reason", ""))}
    return out


def _int(x: Any, default: int = 0) -> int:
    try:
        f = float(x)
    except (TypeError, ValueError):
        return default
    return int(f) if math.isfinite(f) else default


def _num(x: Any) -> Optional[float]:
    try:
        f = float(x)
    except (TypeError, ValueError):
        return None
    return f if math.isfinite(f) else None


def _stats(x: Sequence[float]) -> Dict[str, Any]:
    a = np.asarray([v for v in x if _finite(v)], dtype=float)
    if a.size == 0:
        return {"n": 0}
    return {"n": int(a.size), "mean": float(a.mean()), "median": float(np.median(a)),
            "sd": float(a.std(ddof=1)) if a.size > 1 else 0.0, "min": float(a.min()), "max": float(a.max()),
            "p05": float(np.quantile(a, 0.05)), "p95": float(np.quantile(a, 0.95)), "sum": float(a.sum())}


def fill_deviation(executions: pd.DataFrame, obs: pd.DataFrame) -> Dict[str, Any]:
    """Real vs. virtual fill statistics from executions.csv (+ join with observations.csv)."""
    out: Dict[str, Any] = {"n": 0}
    if executions.empty:
        return out
    ex = executions.copy()
    out["n"] = int(len(ex))
    if "diff_r" in ex.columns:
        dr = ex["diff_r"]
        out["diff_r"] = _stats(dr.tolist())
        valid = dr[np.isfinite(dr.to_numpy(dtype=float))]
        out["n_linked"] = int(valid.size)
        out["share_abs_diff_gt_0_10"] = float((valid.abs() > 0.10).mean()) if valid.size else None
    if {"real_r", "virtual_r"}.issubset(ex.columns):
        out["real_r"] = _stats(ex["real_r"].tolist())
        out["virtual_r"] = _stats(ex["virtual_r"].tolist())
    if {"entry_fill", "entry_req", "dir"}.issubset(ex.columns):
        # positive = real fill better than requested price
        out["entry_vs_request_price"] = _stats(((ex["entry_req"] - ex["entry_fill"]) * ex["dir"]).tolist())
    if not obs.empty and "obs_id" in ex.columns:
        vo = obs[["id", "entry", "exit_price"]].rename(columns={"entry": "v_entry", "exit_price": "v_exit"})
        vo = vo.assign(_key=vo["id"].astype(float)).drop(columns=["id"])
        j = ex.assign(_key=ex["obs_id"].astype(float)).merge(vo, on="_key", how="left")
        if {"entry_fill", "dir"}.issubset(j.columns):
            out["entry_vs_virtual_price"] = _stats(((j["v_entry"] - j["entry_fill"]) * j["dir"]).tolist())
        if {"exit_fill", "dir"}.issubset(j.columns):
            out["exit_vs_virtual_price"] = _stats(((j["exit_fill"] - j["v_exit"]) * j["dir"]).tolist())
    if "net_money" in ex.columns:
        nm = ex["net_money"].dropna()
        out["net_money_sum"] = float(nm.sum())
        gw = float(nm[nm > 0].sum())
        gl = float(-nm[nm < 0].sum())
        out["profit_factor_money"] = (gw / gl) if gl > 0 else (PF_INF if gw > 0 else 0.0)
        out["win_rate"] = float((nm > 0).mean()) if len(nm) else None
    for c in ("commission", "swap", "fee", "profit"):
        if c in ex.columns:
            out[c + "_sum"] = float(ex[c].dropna().sum())
    if "close_reason" in ex.columns:
        out["close_reasons"] = {k: int(v) for k, v in ex["close_reason"].value_counts().sort_index().items()}
    if "reconstructed" in ex.columns:
        out["reconstructed"] = int((ex["reconstructed"].fillna(0) != 0).sum())
    return out


def decision_stats(signals: pd.DataFrame, holdout_ts: int) -> Dict[str, Any]:
    out: Dict[str, Any] = {"n": 0, "valid": {}, "invalid": {}}
    if signals.empty or "status" not in signals.columns:
        return out
    s = signals
    if holdout_ts > 0 and "ts" in s.columns:
        s = s[s["ts"] >= holdout_ts]
    out["n"] = int(len(s))
    v = s[s["status"] == "VALID"]
    out["valid"] = {k: int(c) for k, c in v["reason"].value_counts().sort_index().items()} if "reason" in s.columns else {}
    inv = s[s["status"] != "VALID"]
    out["invalid"] = {k: int(c) for k, c in inv["status"].value_counts().sort_index().items()}
    return out


def event_stats(events: pd.DataFrame) -> Dict[str, int]:
    if events.empty or "code" not in events.columns:
        return {}
    vc = events["code"].value_counts()
    return {k: int(vc.get(k, 0)) for k in EVENT_WATCH if int(vc.get(k, 0)) > 0}


def real_numbers(run: Run) -> Dict[str, Any]:
    """Real account numbers of the executed variant (summary.txt, account_report.json, executions.csv)."""
    out: Dict[str, Any] = {"run": run.name, "variant": run.variant}
    if run.summary:
        t = {}
        for k in ("profit", "profit_factor", "trades", "equity_dd_pct", "equity_dd", "initial_deposit"):
            v = _num(run.summary.get("tester." + k))
            if v is not None:
                t[k] = v
        if t:
            out["tester"] = t
    if run.account:
        out["account_report"] = {k: v for k, v in run.account.items() if not k.startswith("_key.")}
        if out.get("tester"):
            out["tester_vs_account"] = tester_vs_account(out["tester"], run.account)
    ex = fill_deviation(run.executions, run.obs)
    out["executions"] = {k: ex.get(k) for k in ("n", "net_money_sum", "profit_factor_money", "win_rate",
                                                "commission_sum", "swap_sum")}
    if "real_r" in ex:
        out["executions"]["real_r_sum"] = ex["real_r"].get("sum")
    return out


# summary.txt "tester.*" (TesterStatistics) vs mt5sim account_report.json. Profit factor is not
# compared: TesterStatistics aggregates per deal (entry commissions count as losses), the mt5sim
# account report per closed trade - both are legitimate and differ.
TESTER_ACCOUNT_PAIRS = (("profit", "net_profit", 0.011), ("trades", "trades", 0.5),
                        ("equity_dd", "max_equity_dd_money", 0.011), ("initial_deposit", "initial_deposit", 0.011))


def tester_vs_account(tester: Dict[str, float], account: Dict[str, Any]) -> List[Dict[str, Any]]:
    out = []
    for tk, ak, tol in TESTER_ACCOUNT_PAIRS:
        a, b = _num(tester.get(tk)), _num(account.get(ak))
        if a is None or b is None:
            continue
        out.append({"key": tk, "summary": a, "account_report": b, "diff": a - b, "ok": abs(a - b) <= tol})
    return out


def deposit_for(run: Run, override: Optional[float]) -> Tuple[float, str]:
    if override is not None:
        return float(override), "--deposit"
    if run.summary and _num(run.summary.get("tester.initial_deposit")):
        return float(run.summary["tester.initial_deposit"]), "summary.txt"
    if run.account and _num(run.account.get("initial_deposit")):
        return float(run.account["initial_deposit"]), "account_report.json"
    if _num(run.info.get("equity_at_start")):
        return float(run.info["equity_at_start"]), "run_info.csv (equity_at_start)"
    return 10000.0, "Standard 10000"


# --- cross-check with summary.txt ------------------------------------------------------------
SUMMARY_FIELDS = [
    # (summary key suffix, SimResult attr, kind, printed decimals)
    ("signals", "n_signals", "count", 0), ("taken", "taken", "count", 0), ("trades", "trades", "count", 0),
    ("blocked", "blocked", "count", 0), ("total_r", "total_r", "sum", 6), ("r_per_signal", "rps", "rps", 6),
    ("profit_factor", "pf", "pf", 6), ("max_dd_r", "max_dd_r", "dd", 6),
    ("sim_net_profit", None, "money", 2), ("sim_equity_factor", "eq_final", "eq", 6),
    ("sim_max_equity_dd_pct", "eq_max_dd_pct", "eqdd", 4), ("skipped", "skipped", "count", 0),
    ("skipped_winners", "skip_win", "count_wl", 0), ("skipped_winners_r", "skip_win_r", "skipsum_w", 6),
    ("skipped_losers", "skip_loss", "count_wl", 0), ("skipped_losers_r", "skip_loss_r", "skipsum_l", 6),
]


def _rounding_bound(kind: str, res: SimResult, obs: pd.DataFrame, take: np.ndarray, cost_r_extra: float,
                    params: SimParams, deposit: float, digits: int) -> float:
    """Upper bound of the effect of the CSV print precision (net_r/mae_r 4 decimals, risk_dist
    digits+2 decimals) on a recomputed number. Used only to classify flagged differences."""
    if kind == "count":
        return 0.0
    if kind == "count_wl":
        # winner/loser split of skipped signals: a net R within the CSV print precision of 0
        # (e.g. a break-even exit) may be +1e-12 in the EA and 0.0000 in observations.csv
        if not len(obs) or not take.size:
            return 0.0
        nr = obs["net_r"].to_numpy(dtype=float)
        return float(np.count_nonzero((take == 0) & (np.abs(nr) <= CSV_R_HALF_ULP)))
    rd = obs["risk_dist"].to_numpy(dtype=float) if len(obs) else np.zeros(0)
    h = 0.5 * 10.0 ** (-(digits + 2))
    per = np.full(rd.size, CSV_R_HALF_ULP)
    if cost_r_extra > 0.0 and rd.size:
        den = np.maximum(rd - h, 1e-12)
        per = per + cost_r_extra * h / (den * den)
    traded = (res.status == "TRADE") if res.status.size else np.zeros(0, dtype=bool)
    skipped = (take == 0) if take.size else np.zeros(0, dtype=bool)
    b_tr = float(per[traded].sum()) if per.size else 0.0
    if kind == "sum":
        return b_tr + 1e-6
    if kind == "rps":
        return _div(b_tr, float(max(res.n_signals, 1)), 0.0) + 1e-6
    if kind == "dd":
        return 2.0 * b_tr + 1e-6
    if kind in ("skipsum_w", "skipsum_l"):
        nr = obs["net_r"].to_numpy(dtype=float) if len(obs) else np.zeros(0)
        sel = skipped & ((nr > 0.0) if kind == "skipsum_w" else ~(nr > 0.0))
        return float(per[sel].sum()) + 1e-6 if per.size else 1e-6
    if kind == "pf":
        if res.gross_loss <= 0.0:
            return 0.0
        st = res.per_signal[traded] if traded.size else np.zeros(0)
        e_w = float(per[traded][st > 0.0].sum()) if st.size else 0.0
        e_l = float(per[traded][st <= 0.0].sum()) if st.size else 0.0
        hi = (res.gross_win + e_w) / max(res.gross_loss - e_l, 1e-12)
        lo = max(res.gross_win - e_w, 0.0) / (res.gross_loss + e_l)
        return max(hi - res.pf, res.pf - lo) + 1e-6
    rf = params.risk_percent / 100.0
    if kind == "eq":
        return res.eq_final * rf * b_tr * 1.05 + 1e-6
    if kind == "money":
        return deposit * (res.eq_final * rf * b_tr * 1.05) + 0.006
    if kind == "eqdd":
        return 100.0 * rf * (b_tr + CSV_R_HALF_ULP) * 1.05 + 1e-4
    return 0.0


def crosscheck_summary(run: Run, deposit: float) -> Dict[str, Any]:
    """Recompute the EA's OnTester numbers from this run's own CSVs and compare with summary.txt."""
    out: Dict[str, Any] = {"available": False, "rows": [], "flagged": 0, "real": 0}
    s = run.summary
    if not s:
        out["note"] = "keine summary.txt mit [data]-Block"
        return out
    out["available"] = True
    holdout = run.holdout_ea
    if _num(s.get("holdout_start")) is not None:
        holdout = int(float(s["holdout_start"]))
    ho = holdout_slice(run.obs, holdout)
    takes = policy_takes(ho)
    dep = _num(s.get("tester.initial_deposit")) or deposit
    rows: List[Dict[str, Any]] = []

    def add(key: str, mine: Optional[float], theirs_txt: Optional[str], decimals: int, bound: float) -> None:
        theirs = _num(theirs_txt)
        if theirs_txt is None:
            return
        if mine is None or theirs is None:
            rows.append({"key": key, "mine": mine, "summary": theirs, "diff": None, "status": "FEHLT"})
            return
        cmp_mine = round(mine, decimals) if decimals > 0 else mine
        diff = abs(cmp_mine - theirs)
        if diff <= CROSSCHECK_TOL + 1e-12 * max(1.0, abs(theirs)):
            st = "OK"
        elif diff <= bound:
            st = "RUNDUNG"
        else:
            st = "ABWEICHUNG"
        rows.append({"key": key, "mine": mine, "summary": theirs, "diff": diff, "bound": bound, "status": st})

    add("holdout_signals", float(len(ho)), s.get("holdout_signals"), 0, 0.0)
    for v in VARIANTS:
        res = simulate(ho, takes[v], run.params)
        for suffix, attr, kind, dec in SUMMARY_FIELDS:
            mine = dep * (res.eq_final - 1.0) if attr is None else float(getattr(res, attr))
            b = _rounding_bound(kind, res, ho, takes[v], 0.0, run.params, dep, run.digits)
            add("%s.%s" % (v, suffix), mine, s.get("%s.%s" % (v, suffix)), dec, b)
        for ck, cv in (("cost1", run.cost1), ("cost2", run.cost2)):
            extra = _num(s.get(ck))
            if extra is None:
                extra = cv
            rc = simulate(ho, takes[v], run.params, extra_cost_r(ho["risk_dist"].to_numpy(dtype=float), extra)
                          if len(ho) else None)
            add("%s.%s_total_r" % (v, ck), rc.total_r, s.get("%s.%s_total_r" % (v, ck)), 6,
                _rounding_bound("sum", rc, ho, takes[v], extra, run.params, dep, run.digits))
            add("%s.%s_rps" % (v, ck), rc.rps, s.get("%s.%s_rps" % (v, ck)), 6,
                _rounding_bound("rps", rc, ho, takes[v], extra, run.params, dep, run.digits))
    ms = model_stats(run.models, holdout)
    if ms["available"]:
        add("holdout_attempts", float(ms["holdout_attempts"]), s.get("holdout_attempts"), 0, 0.0)
        add("holdout_accepted", float(ms["holdout_accepted"]), s.get("holdout_accepted"), 0, 0.0)
        add("total_attempts", float(ms["attempts"]), s.get("total_attempts"), 0, 0.0)
        add("total_accepted", float(ms["accepted"]), s.get("total_accepted"), 0, 0.0)
    if len(ho) and "frozen_ver" in ho.columns:
        add("frozen_version", float(ho["frozen_ver"].max()), s.get("frozen_version"), 0, 0.0)
    if run.variant in VARIANTS:
        rv = simulate(ho, takes[run.variant], run.params)
        add("ontester_return", rv.rps, s.get("ontester_return"), 6,
            _rounding_bound("rps", rv, ho, takes[run.variant], 0.0, run.params, dep, run.digits))
    out["rows"] = rows
    out["holdout_start"] = holdout
    out["flagged"] = sum(1 for r in rows if r["status"] != "OK")
    out["real"] = sum(1 for r in rows if r["status"] in ("ABWEICHUNG", "FEHLT"))
    return out


def consistency(ref: Run, other: Run, holdout_ts: int) -> Dict[str, Any]:
    """Observations of runs in one group must be identical (learning is independent of the variant)."""
    a = holdout_slice(ref.obs, holdout_ts)
    b = holdout_slice(other.obs, holdout_ts)
    ia = set(a["id"].tolist()) if len(a) else set()
    ib = set(b["id"].tolist()) if len(b) else set()
    common = sorted(ia & ib)
    out: Dict[str, Any] = {"run": other.name, "n_ref": len(ia), "n_other": len(ib), "only_ref": len(ia - ib),
                           "only_other": len(ib - ia), "max_abs_net_r_diff": 0.0, "take_mismatch_active": 0,
                           "take_mismatch_frozen": 0}
    if common:
        x = a.set_index("id").loc[common]
        y = b.set_index("id").loc[common]
        out["max_abs_net_r_diff"] = float(np.max(np.abs(x["net_r"].to_numpy() - y["net_r"].to_numpy())))
        out["take_mismatch_active"] = int((x["active_take"].to_numpy() != y["active_take"].to_numpy()).sum())
        out["take_mismatch_frozen"] = int((x["frozen_take"].to_numpy() != y["frozen_take"].to_numpy()).sum())
    out["identical"] = bool(out["only_ref"] == 0 and out["only_other"] == 0 and out["max_abs_net_r_diff"] <= 1e-9
                            and out["take_mismatch_active"] == 0 and out["take_mismatch_frozen"] == 0)
    return out


@dataclass
class Group:
    key: Tuple
    runs: List[Run]
    exit_mode: str = "?"
    primary: bool = False
    label: str = ""
    result: Dict[str, Any] = field(default_factory=dict)

    @property
    def cost_key(self) -> Tuple[float, float]:
        r = self.runs[0]
        return (r.commission, r.slippage)


def build_groups(runs: List[Run]) -> List[Group]:
    by_key: Dict[Tuple, List[Run]] = {}
    for r in runs:
        by_key.setdefault(group_key(r), []).append(r)
    groups = []
    vorder = {v: i for i, v in enumerate(VARIANTS)}
    for k, rs in by_key.items():
        rs.sort(key=lambda r: (vorder.get(r.variant, 9), r.name))
        groups.append(Group(key=k, runs=rs, exit_mode=rs[0].exit_mode))
    groups.sort(key=lambda g: (EXIT_ORDER.get(g.exit_mode, 9), g.cost_key[0], g.cost_key[1], -len(g.runs),
                               g.runs[0].name))
    seen_exit = set()
    for g in groups:
        r0 = g.runs[0]
        if g.exit_mode not in seen_exit:
            g.primary = True
            seen_exit.add(g.exit_mode)
        cost_txt = "Kommission %.2f/Lot, Slippage %.2f" % (r0.commission, r0.slippage)
        g.label = "%s - %s - %s" % (EXIT_DE.get(g.exit_mode, g.exit_mode),
                                     "Hauptszenario" if g.primary else "Zusatzszenario", cost_txt)
    # mark cost stress groups (higher costs than the primary group of the same exit mode)
    prim = {g.exit_mode: g for g in groups if g.primary}
    for g in groups:
        p = prim.get(g.exit_mode)
        g.result["is_cost_stress"] = bool(p is not None and g is not p and
                                          (g.cost_key[0] > p.cost_key[0] or g.cost_key[1] > p.cost_key[1]))
        if g.result["is_cost_stress"]:
            g.label = g.label.replace("Zusatzszenario", "Kostenstress")
    return groups


def analyze_group(g: Group, holdout_override: Optional[int], deposit_override: Optional[float],
                  global_warnings: List[str]) -> Dict[str, Any]:
    vorder = {v: i for i, v in enumerate(VARIANTS)}
    ref = sorted(g.runs, key=lambda r: (-len(r.obs), vorder.get(r.variant, 9), r.name))[0]
    p = ref.params
    holdout = holdout_override if holdout_override is not None else ref.holdout_ea
    res: Dict[str, Any] = dict(g.result)
    res.update({"label": g.label, "exit_mode": g.exit_mode, "primary": g.primary,
                "reference_run": ref.name, "runs": [r.name for r in g.runs], "symbol": ref.symbol,
                "commission_per_lot": ref.commission, "slippage_price": ref.slippage,
                "params": {"risk_percent": p.risk_percent, "max_trades_per_day": p.max_trades_per_day,
                           "max_daily_loss_pct": p.max_daily_loss_pct, "max_weekly_loss_pct": p.max_weekly_loss_pct,
                           "day_limit_r": p.day_limit_r, "week_limit_r": p.week_limit_r},
                "holdout_start": int(holdout), "holdout_start_text": fmt_time(holdout) if holdout > 0 else "-",
                "holdout_ea": int(ref.holdout_ea), "holdout_overridden": bool(holdout_override is not None
                                                                              and holdout_override != ref.holdout_ea),
                "warnings": []})
    if holdout <= 0:
        res["warnings"].append("Kein Abschlusstest-Beginn: alle Beobachtungen werden ausgewertet "
                               "(vorab festgelegtes Protokoll verlangt einen Abschlusstest).")
    deposit, dep_src = deposit_for(ref, deposit_override)
    res["deposit"] = deposit
    res["deposit_source"] = dep_src
    ho = holdout_slice(ref.obs, holdout)
    n = len(ho)
    res["n_holdout_signals"] = n
    res["n_observations_total"] = int(len(ref.obs))
    if n:
        res["holdout_first_entry"] = fmt_time(int(ho["entry_ts"].min()))
        res["holdout_last_entry"] = fmt_time(int(ho["entry_ts"].max()))
        res["sources"] = {str(int(k)): int(v) for k, v in ho["source"].fillna(0).value_counts().sort_index().items()}
        res["active_versions"] = sorted(int(x) for x in ho["active_ver"].fillna(0).unique())
        res["frozen_versions"] = sorted(int(x) for x in ho["frozen_ver"].fillna(0).unique())
        res["msc_exact"] = ref.msc_exact
    else:
        res["sources"] = {}
        res["active_versions"] = []
        res["frozen_versions"] = []
        res["msc_exact"] = False
        res["warnings"].append("Keine abgeschlossenen Beobachtungen im Abschlusstest.")
    if 0 < n < 100:
        res["warnings"].append("Nur %d Basissignale im Abschlusstest - geringe Aussagekraft." % n)
    takes = policy_takes(ho)
    rd = ho["risk_dist"].to_numpy(dtype=float) if n else np.zeros(0)
    cd = ho["cost_dist"].to_numpy(dtype=float) if n else np.zeros(0)
    costs: List[Tuple[str, float, Optional[np.ndarray]]] = []
    extras = list(EXTRA_COSTS)
    for e in (ref.cost1, ref.cost2):
        if all(abs(e - x) > 1e-9 for x in extras):
            extras.append(e)
    extras.sort()
    for e in extras:
        costs.append((cost_label(e), e, extra_cost_r(rd, e) if e != 0.0 else None))
    costs.append((COST_COMMISSION_X2, float("nan"), commission_x2_r(rd, cd, ref.slippage)))
    variants: Dict[str, Any] = {}
    per_sig: Dict[str, np.ndarray] = {}
    sims_cost: Dict[str, Dict[str, SimResult]] = {}
    for v in VARIANTS:
        base = simulate(ho, takes[v], p)
        per_sig[v] = base.per_signal
        d = base.summary()
        d["sim_net_profit"] = deposit * (base.eq_final - 1.0)
        d["sim_final_equity"] = deposit * base.eq_final
        pred_col = "frozen_pred" if v == "FROZEN" else "active_pred"
        d["skipped_top"] = skipped_lists(ho, takes[v], pred_col) if v != "BASELINE" else {"winners": [], "losers": []}
        cs: Dict[str, Any] = {}
        sims_cost[v] = {}
        for lbl, e, cr in costs:
            r = base if (cr is None) else simulate(ho, takes[v], p, cr)
            sims_cost[v][lbl] = r
            cs[lbl] = {"extra_price": e if _finite(e) else None, "rps": r.rps, "total_r": r.total_r,
                       "trades": r.trades, "max_dd_r": r.max_dd_r, "pf": r.pf}
        d["cost_sensitivity"] = cs
        if v == "FROZEN" and n and int(ho["frozen_ver"].max()) == 0:
            d["note"] = "Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS."
        if v == "ADAPTIVE" and n and int(ho["active_ver"].max()) == 0:
            d["note"] = "Im Abschlusstest war nie ein akzeptiertes Modell aktiv - entspricht BASIS."
        variants[v] = d
    res["variants"] = variants
    res["cost_labels"] = [c[0] for c in costs]
    # bootstrap + criteria
    boot: Dict[str, Any] = {}
    crit: Dict[str, CriteriaResult] = {}
    lbl_cost = cost_label(CRIT_STRESS_EXTRA)
    sel: Dict[str, Any] = {}
    for v in LEARNING_VARIANTS:
        diff = per_sig[v] - per_sig["BASELINE"]
        b = paired_bootstrap_ci(diff)
        boot[v] = b.as_dict()
        if v == "FROZEN" and n and np.array_equal(takes["FROZEN"], takes["ADAPTIVE"]) and "ADAPTIVE" in sel:
            sel[v] = dict(sel["ADAPTIVE"])
        else:
            sel[v] = random_filter_test(ho, takes[v], p)
        crit[v] = check_criteria(v, variants[v]["rps"], variants["BASELINE"]["rps"], b.ci_low,
                                 variants[v]["max_dd_r"], variants["BASELINE"]["max_dd_r"],
                                 sims_cost[v][lbl_cost].rps, sims_cost["BASELINE"][lbl_cost].rps,
                                 sel[v]["p"])
    robust, passing = exit_mode_verdict(crit)
    res["bootstrap"] = boot
    res["selectivity"] = sel
    res["criteria"] = {v: c.as_dict() for v, c in crit.items()}
    res["robust_advantage"] = bool(robust and n > 0)
    res["passing_variants"] = passing if n > 0 else []
    res["recommendation"] = trading_recommendation(res["passing_variants"],
                                                   {v: variants[v]["rps"] for v in VARIANTS},
                                                   {v: sims_cost[v][lbl_cost].rps for v in VARIANTS})
    # models
    res["models"] = model_stats(ref.models, holdout)
    for r in g.runs:
        if r is ref:
            continue
        other = model_stats(r.models, holdout)
        if other["available"] and (other["attempts"] != res["models"]["attempts"]
                                   or other["accepted"] != res["models"]["accepted"]):
            res["warnings"].append("models.csv von %s weicht ab (%d/%d statt %d/%d Prüfungen/akzeptiert)"
                                   % (r.name, other["attempts"], other["accepted"], res["models"]["attempts"],
                                      res["models"]["accepted"]))
    # per run: real numbers, fill deviation, decisions, cross-check, consistency
    res["real"] = []
    res["fill"] = []
    res["decisions"] = []
    res["crosscheck"] = []
    res["consistency"] = []
    res["events"] = []
    for r in g.runs:
        rn = real_numbers(r)
        if r.variant in VARIANTS:
            rn["sim_trades_same_variant"] = variants[r.variant]["trades"]
            rn["sim_total_r_same_variant"] = variants[r.variant]["total_r"]
            rn["sim_net_profit_same_variant"] = variants[r.variant]["sim_net_profit"]
        res["real"].append(rn)
        fd = fill_deviation(r.executions, r.obs)
        fd["run"] = r.name
        fd["variant"] = r.variant
        res["fill"].append(fd)
        ds = decision_stats(r.signals, holdout)
        ds["run"] = r.name
        ds["variant"] = r.variant
        res["decisions"].append(ds)
        cc = crosscheck_summary(r, deposit)
        cc["run"] = r.name
        res["crosscheck"].append(cc)
        ev = event_stats(r.events)
        res["events"].append({"run": r.name, "variant": r.variant, "counts": ev})
        if r is not ref:
            res["consistency"].append(consistency(ref, r, holdout))
    for c in res["consistency"]:
        if not c["identical"]:
            res["warnings"].append("Beobachtungen von %s weichen vom Referenzlauf %s ab (siehe Konsistenz)."
                                   % (c["run"], ref.name))
    return res


def analyze(run_paths: Sequence[str], holdout_override: Optional[int] = None,
            deposit_override: Optional[float] = None) -> Dict[str, Any]:
    warnings: List[str] = []
    runs = [load_run(p) for p in run_paths]
    for r in runs:
        warnings.extend(r.warnings)
    usable = []
    for r in runs:
        if r.obs.empty and not r.info:
            warnings.append("%s: weder Beobachtungen noch run_info.csv - Lauf ignoriert" % r.name)
        else:
            usable.append(r)
    groups = build_groups(usable)
    prim = {g.exit_mode: g for g in groups if g.primary}
    for g in groups:
        p = prim.get(g.exit_mode)
        if p is not None and g is not p and g.cost_key == p.cost_key:
            warnings.append("%s: mehrere Szenarien mit gleichen Kosten, aber abweichenden Eingaben (z. B. "
                            "Zeitraum/Abschlusstest/Parameter). Das Urteil nutzt das Szenario mit den meisten "
                            "Läufen (Referenz %s); %s wird nur zusätzlich ausgewiesen. Für ein eindeutiges Urteil "
                            "nur zusammengehörige Läufe übergeben." % (EXIT_DE.get(g.exit_mode, g.exit_mode),
                                                                      p.runs[0].name, g.runs[0].name))
    out: Dict[str, Any] = {
        "tool": "gml_report.py", "version": TOOL_VERSION,
        "created": _dt.datetime.now().strftime("%Y-%m-%d %H:%M:%S"),
        "criteria": {"min_improve_r": CRIT_MIN_IMPROVE_R, "ci_level": CRIT_CI_LEVEL, "dd_tol_r": CRIT_DD_TOL_R,
                     "stress_extra_price": CRIT_STRESS_EXTRA, "bootstrap_n": BOOT_N, "bootstrap_seed": BOOT_SEED,
                     "selectivity_n": CRIT_SEL_N, "selectivity_alpha": CRIT_SEL_ALPHA},
        "holdout_override": holdout_override,
        "runs": [], "groups": [], "verdicts": {}, "warnings": warnings,
    }
    for r in runs:
        out["runs"].append({"name": r.name, "path": r.path, "run_tag": r.run_tag, "exit_mode": r.exit_mode,
                            "variant": r.variant, "symbol": r.symbol, "holdout_ea": r.holdout_ea,
                            "holdout_ea_text": fmt_time(r.holdout_ea) if r.holdout_ea > 0 else "-",
                            "n_observations": int(len(r.obs)), "n_executions": int(len(r.executions)),
                            "n_models": int(len(r.models)), "has_summary": r.summary is not None,
                            "has_account_report": r.account is not None, "is_tester": r.is_tester,
                            "commission_per_lot": r.commission, "slippage_price": r.slippage})
    for g in groups:
        g.result = analyze_group(g, holdout_override, deposit_override, warnings)
        out["groups"].append(g.result)
    for g in groups:
        if not g.primary:
            continue
        gr = g.result
        out["verdicts"][g.exit_mode] = {"robust_advantage": gr["robust_advantage"],
                                        "passing_variants": gr["passing_variants"], "group": gr["label"],
                                        "n_holdout_signals": gr["n_holdout_signals"],
                                        "recommendation": gr["recommendation"]}
    out["any_robust_advantage"] = any(v["robust_advantage"] for v in out["verdicts"].values())
    out["crosscheck_real_discrepancies"] = sum(cc.get("real", 0) for g in out["groups"] for cc in g["crosscheck"])
    out["crosscheck_flagged"] = sum(cc.get("flagged", 0) for g in out["groups"] for cc in g["crosscheck"])
    return out


# ----------------------------------------------------------------------------------------------
# markdown
# ----------------------------------------------------------------------------------------------
def _f(x: Any, fmt: str = "%.2f", none: str = "-") -> str:
    if x is None:
        return none
    try:
        v = float(x)
    except (TypeError, ValueError):
        return str(x)
    if not math.isfinite(v):
        return none
    return fmt % v


def _pf(x: Any, no_losses: bool = False) -> str:
    if x is None:
        return "-"
    if no_losses or (float(x) >= PF_INF - 1e-9):
        return "999 (keine Verluste)"
    return "%.2f" % float(x)


def _yes(b: bool) -> str:
    return "ja" if b else "**NEIN**"


def md_table(headers: Sequence[str], rows: Sequence[Sequence[Any]], align: Optional[str] = None) -> List[str]:
    if align is None:
        align = "l" + "r" * (len(headers) - 1)
    sep = []
    for a in align:
        sep.append("---:" if a == "r" else (":---:" if a == "c" else "---"))
    lines = ["| " + " | ".join(str(h).replace("|", "\\|") for h in headers) + " |", "|" + "|".join(sep) + "|"]
    for r in rows:
        lines.append("| " + " | ".join(str(c).replace("|", "/") for c in r) + " |")
    return lines


def _criteria_text() -> List[str]:
    return [
        "Lernen hat für einen Exit-Modus **nur dann** einen robusten Vorteil, wenn für ADAPTIV "
        "(oder EINGEFROREN) gegenüber BASIS auf denselben Basissignalen des Abschlusstests "
        "**alle fünf** Bedingungen gelten:",
        "",
        "* **(a)** R je Basissignal (Variante) - R je Basissignal (BASIS) >= **+%.2f R**;" % CRIT_MIN_IMPROVE_R,
        "* **(b)** gepaarter Bootstrap (%d Ziehungen der Signale mit Zurücklegen, fester Seed %d): "
        "untere Grenze des %d-%%-Konfidenzintervalls der mittleren Differenz je Signal **> 0**;"
        % (BOOT_N, BOOT_SEED, int(round(CRIT_CI_LEVEL * 100))),
        "* **(c)** maximaler Drawdown in R (Variante) <= maximaler Drawdown in R (BASIS) **+ %.0f R**;" % CRIT_DD_TOL_R,
        "* **(d)** der Vorteil bleibt bei **+%.2f Preis-Zusatzkosten je Trade** bestehen "
        "(Differenz nach (a) auch dann >= +%.2f R je Signal);" % (CRIT_STRESS_EXTRA, CRIT_MIN_IMPROVE_R),
        "* **(e)** echte Auswahl statt bloßem Weglassen: die Variante schlägt %d Zufallsfilter, die jeweils "
        "**genauso viele** Basissignale zufällig nehmen (gleiche Portfolio-Simulation, fester Seed %d): "
        "Anteil der Zufallsfilter mit R/Signal >= Variante **<= %.2f**. Nimmt die Variante kein oder jedes "
        "Signal, gilt (e) als nicht erfüllt." % (CRIT_SEL_N, BOOT_SEED, CRIT_SEL_ALPHA),
        "",
        "Kriterium (e) wurde nach der Kalibrierung auf synthetischen Daten ohne Vorhersagbarkeit ergänzt "
        "(dort bestand ein Modell (a)-(d), nur weil es eine durch Kosten verlierende Basisstrategie "
        "überwiegend ausließ) - vor jeder Auswertung echter Kursdaten.",
        "",
        "Andernfalls gilt: **kein robuster Vorteil des Lernens - die Basisstrategie bleibt die "
        "Standardeinstellung.** Grundlage ist je Exit-Modus das Hauptszenario (niedrigste Kosten); "
        "Kostenstress-Szenarien werden zusätzlich ausgewiesen, ändern das Urteil aber nicht. "
        "Die Kriterien sind im Werkzeug fest verankert (keine Kommandozeilenoption) und werden hier "
        "**vor** den Ergebnissen genannt.",
        "",
        "Unabhängig vom Lernurteil weist der Bericht aus, ob die jeweils empfohlene Variante (die erste "
        "Lernvariante, die alle Kriterien erfüllt, sonst BASIS) im Abschlusstest überhaupt profitabel ist (R/Signal > 0, auch bei +%.2f Zusatzkosten). Ist sie es nicht, ist der "
        "Abschlusstest kein Beleg für einen Echtgeld-Einsatz." % CRIT_STRESS_EXTRA,
        "",
        "Alle Varianten werden mit derselben Portfolio-Simulation (DESIGN_SPEC §7.5) bewertet: max. eine "
        "Position, max. Trades je Tag, Tages-/Wochensperre in R aus Risiko-%, ausgelassene oder blockierte "
        "Signale = 0 R, Drawdown auf der kumulierten R-Kurve in Exit-Reihenfolge.",
    ]


def build_markdown(rep: Dict[str, Any]) -> str:
    L: List[str] = []
    L.append("# GoldMomentumLearner - Auswertungsbericht")
    L.append("")
    L.append("Erstellt %s mit gml_report.py %s aus %d Lauf-Ordner(n)." % (rep["created"], rep["version"], len(rep["runs"])))
    if rep.get("holdout_override") is not None:
        L.append("Abschlusstest-Beginn per Kommandozeile vorgegeben: **%s** (überschreibt run_info.csv)."
                 % fmt_time(rep["holdout_override"]))
    L.append("")
    # 1 criteria (BEFORE the numbers)
    L.append("## 1. Vorab festgelegte Bewertungskriterien")
    L.append("")
    L.extend(_criteria_text())
    L.append("")
    # 2 verdict
    L.append("## 2. Urteil")
    L.append("")
    if not rep["groups"]:
        L.append("Keine auswertbaren Läufe gefunden.")
    for ex in sorted(rep["verdicts"].keys(), key=lambda e: EXIT_ORDER.get(e, 9)):
        v = rep["verdicts"][ex]
        g = next(gr for gr in rep["groups"] if gr["primary"] and gr["exit_mode"] == ex)
        if v["n_holdout_signals"] == 0:
            L.append("**%s: nicht bewertbar (keine Basissignale im Abschlusstest) - die Basisstrategie bleibt "
                     "Standard.**" % EXIT_DE.get(ex, ex))
        elif v["robust_advantage"]:
            L.append("**%s: robuster Vorteil des Lernens nachgewiesen für %s (alle fünf Kriterien erfüllt).**"
                     % (EXIT_DE.get(ex, ex), " und ".join(VARIANT_DE[x] for x in v["passing_variants"])))
        else:
            L.append("**%s: kein robuster Vorteil des Lernens gefunden - die Basisstrategie bleibt Standard.**"
                     % EXIT_DE.get(ex, ex))
        L.append("")
        rows = []
        cr = g["criteria"]
        bs = g["bootstrap"]
        rows.append(["(a) Differenz R/Signal ggü. BASIS", ">= +%.2f" % CRIT_MIN_IMPROVE_R] +
                    ["%s (%s)" % (_f(cr[x]["delta_rps"], "%+.4f"), _yes(cr[x]["a_improve"])) for x in LEARNING_VARIANTS])
        rows.append(["(b) %d-%%-KI der Differenz je Signal" % int(round(CRIT_CI_LEVEL * 100)), "untere Grenze > 0"] +
                    ["[%s; %s] (%s)" % (_f(bs[x]["ci_low"], "%+.4f"), _f(bs[x]["ci_high"], "%+.4f"), _yes(cr[x]["b_ci"]))
                     for x in LEARNING_VARIANTS])
        rows.append(["(c) Max-DD in R (BASIS %s)" % _f(g["variants"]["BASELINE"]["max_dd_r"]), "<= BASIS + %.0f R" % CRIT_DD_TOL_R] +
                    ["%s (%s)" % (_f(cr[x]["dd_var"]), _yes(cr[x]["c_dd"])) for x in LEARNING_VARIANTS])
        rows.append(["(d) Differenz R/Signal bei +%.2f Kosten" % CRIT_STRESS_EXTRA, ">= +%.2f" % CRIT_MIN_IMPROVE_R] +
                    ["%s (%s)" % (_f(cr[x]["delta_rps_cost"], "%+.4f"), _yes(cr[x]["d_cost"])) for x in LEARNING_VARIANTS])
        sl = g["selectivity"]
        rows.append(["(e) Zufallsfilter gleicher Größe (%d)" % CRIT_SEL_N, "Anteil >= Variante <= %.2f" % CRIT_SEL_ALPHA] +
                    [("%s; Zufall Mittel %s (%s)" % (_f(sl[x]["p"], "%.3f"), _f(sl[x]["rand_mean"], "%+.4f"),
                                                    _yes(cr[x]["e_select"]))) if sl[x]["applicable"]
                     else "nimmt %d/%d (NEIN)" % (sl[x]["n_take"], sl[x]["n"]) for x in LEARNING_VARIANTS])
        rows.append(["**Alle Kriterien erfüllt**", ""] + [("**ja**" if cr[x]["passed"] else "nein") for x in LEARNING_VARIANTS])
        L.extend(md_table(["Kriterium (%d Basissignale)" % g["n_holdout_signals"], "Schwelle", "ADAPTIV", "EINGEFROREN"],
                          rows, "llrr"))
        L.append("")
        rc = g["recommendation"]
        if rc["profitable"]:
            L.append("Absolut: Die empfohlene Variante %s ist im Abschlusstest profitabel (R/Signal %s, bei +%.2f Kosten %s)."
                     % (VARIANT_DE[rc["default_variant"]], _f(rc["rps"], "%+.4f"), CRIT_STRESS_EXTRA,
                        _f(rc["rps_cost"], "%+.4f")))
        else:
            L.append("**Absolut: Auch die empfohlene Variante %s ist im Abschlusstest NICHT profitabel (R/Signal %s, bei "
                     "+%.2f Kosten %s) - kein Beleg für einen Echtgeld-Einsatz.**"
                     % (VARIANT_DE[rc["default_variant"]], _f(rc["rps"], "%+.4f"), CRIT_STRESS_EXTRA,
                        _f(rc["rps_cost"], "%+.4f")))
        L.append("")
    if rep["verdicts"]:
        if rep["any_robust_advantage"]:
            L.append("Gesamt: Mindestens ein Exit-Modus zeigt einen robusten Lernvorteil (siehe oben). Für alle "
                     "anderen Exit-Modi bleibt die Basisstrategie Standard.")
        else:
            L.append("**Gesamt: Es wurde kein robuster Vorteil des Lernfilters gefunden. Die Basisstrategie "
                     "(BASELINE) bleibt die Standardeinstellung.**")
        L.append("")
    if rep.get("crosscheck_flagged", 0):
        L.append("Abgleich mit summary.txt: %d Wert(e) mit Differenz > %.0e, davon %d nicht durch die "
                 "CSV-Rundung erklärbar (Details je Szenario)." % (rep["crosscheck_flagged"], CROSSCHECK_TOL,
                                                                    rep["crosscheck_real_discrepancies"]))
        L.append("")
    # 3 data basis
    L.append("## 3. Datengrundlage")
    L.append("")
    rows = []
    for r in rep["runs"]:
        rows.append([r["name"], r["run_tag"] or "-", r["exit_mode"], VARIANT_DE.get(r["variant"], r["variant"]),
                     r["symbol"] or "-", r["holdout_ea_text"], r["n_observations"], r["n_executions"], r["n_models"],
                     "%.2f / %.2f" % (r["commission_per_lot"], r["slippage_price"]),
                     "ja" if r["has_summary"] else "nein", "ja" if r["has_account_report"] else "nein"])
    L.extend(md_table(["Lauf-Ordner", "RunTag", "Exit", "ausgef. Variante", "Symbol", "Abschlusstest ab (EA)",
                       "Beob.", "echte Trades", "Modellprüf.", "Komm./Slip.", "summary.txt", "account_report"],
                      rows, "llllllrrrlll"))
    L.append("")
    L.append("Hinweis: Jeder Lauf protokolliert ALLE drei Politiken (BASIS, EINGEFROREN, ADAPTIV) für jedes "
             "Basissignal, da der Lernprozess unabhängig von der ausgeführten Variante läuft. Läufe mit "
             "identischen Strategie-/Kosteneingaben bilden ein Szenario; die virtuelle Auswertung nutzt den "
             "Referenzlauf, die übrigen werden auf Gleichheit geprüft. Reale Kontozahlen stammen je Variante "
             "aus dem Lauf, der diese Variante ausgeführt hat.")
    L.append("")
    sec = 4
    for g in rep["groups"]:
        L.extend(_group_markdown(g, sec))
        sec += 1
    # warnings
    allw = list(rep["warnings"])
    for g in rep["groups"]:
        allw.extend("%s: %s" % (g["label"], w) for w in g["warnings"])
    L.append("## %d. Hinweise und Warnungen" % sec)
    L.append("")
    if allw:
        for w in allw:
            L.append("* " + w)
    else:
        L.append("Keine.")
    L.append("")
    L.append("---")
    L.append("Definitionen: R = Ergebnis in Vielfachen des Anfangsrisikos (netto inkl. Kommission/Slippage laut EA); "
             "R/Signal = Summe R / Anzahl Basissignale im Abschlusstest (ausgelassene/blockierte Signale = 0 R); "
             "Netto (sim.) = Startkapital x (Produkt(1 + Risiko% x R) - 1); Equity-DD % mit Intra-Trade-Tief "
             "über mae_r; Profitfaktor 999 = keine Verlusttrades.")
    L.append("")
    return "\n".join(L)


def _group_markdown(g: Dict[str, Any], sec: int) -> List[str]:
    L: List[str] = []
    L.append("## %d. %s" % (sec, g["label"]))
    L.append("")
    p = g["params"]
    L.append("Referenzlauf `%s` | Symbol %s | Abschlusstest ab **%s** (Einstiege %s bis %s) | **%d Basissignale** "
             "(von %d Beobachtungen gesamt) | Risiko %.2f%% je Trade, max. %d Trades/Tag, Tagessperre %.2f R, "
             "Wochensperre %.2f R | Startkapital %.2f (%s)."
             % (g["reference_run"], g["symbol"] or "-", g["holdout_start_text"], g.get("holdout_first_entry", "-"),
                g.get("holdout_last_entry", "-"), g["n_holdout_signals"], g["n_observations_total"],
                p["risk_percent"], p["max_trades_per_day"], p["day_limit_r"], p["week_limit_r"], g["deposit"],
                g["deposit_source"]))
    if g.get("holdout_overridden"):
        L.append("")
        L.append("Achtung: Der Abschlusstest-Beginn weicht vom EA-Wert (%s) ab; die EINGEFROREN-Politik basiert "
                 "trotzdem auf dem Schnappschuss des EA." % fmt_time(g["holdout_ea"]))
    L.append("")
    s = sec
    # portfolio
    L.append("### %d.1 Portfolio-Simulation im Abschlusstest" % s)
    L.append("")
    rows = []
    for v in VARIANTS:
        d = g["variants"][v]
        rows.append([VARIANT_DE[v], d["n_signals"], d["taken"], d["trades"], d["blocked"], _f(d["total_r"], "%+.2f"),
                     _f(d["rps"], "%+.4f"), _pf(d["pf"], d["pf_no_losses"]), _f(d["max_dd_r"]),
                     _f(d["sim_net_profit"], "%+.2f"), _f(d["eq_final"], "%.4f"), _f(d["eq_max_dd_pct"], "%.2f")])
    L.extend(md_table(["Variante", "Basissignale", "genommen", "Trades", "blockiert", "Summe R", "R/Signal", "PF",
                       "Max-DD (R)", "Netto (Geld, sim.)", "Endkapital-Faktor", "Max. Equity-DD %"], rows))
    L.append("")
    rows = []
    for v in VARIANTS:
        d = g["variants"][v]
        rows.append([VARIANT_DE[v], d["blocked_position"], d["blocked_max_trades"], d["blocked_lock_day"],
                     d["blocked_lock_week"], d["exit_equals_entry"]])
    L.append("Blockierte Signale nach Grund (Simulation):")
    L.append("")
    L.extend(md_table(["Variante", "Position offen", "max. Trades/Tag", "Tagessperre", "Wochensperre",
                       "Exit = Einstieg (gleiche Sek.)"], rows))
    L.append("")
    if not g.get("msc_exact", False):
        L.append("Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des "
                 "nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT "
                 "blockiert (Spalte \"Exit = Einstieg\"). Im EA wird mit Millisekunden gerechnet; der Abgleich "
                 "mit summary.txt zeigt eventuelle Folgen.")
        L.append("")
    for v in VARIANTS:
        if g["variants"][v].get("note"):
            L.append("* %s: %s" % (VARIANT_DE[v], g["variants"][v]["note"]))
    if any(g["variants"][v].get("note") for v in VARIANTS):
        L.append("")
    L.append("Aktive Modellversionen im Abschlusstest: %s | eingefrorene Version(en): %s | Quellen (0=live, "
             "1=Replay): %s" % (", ".join("v%d" % x for x in g["active_versions"]) or "-",
                               ", ".join("v%d" % x for x in g["frozen_versions"]) or "-",
                               ", ".join("%s: %d" % kv for kv in g["sources"].items()) or "-"))
    L.append("")
    # real numbers
    L.append("### %d.2 Reale Kontozahlen der ausgeführten Varianten" % s)
    L.append("")
    rows = []
    for rn in g["real"]:
        t = rn.get("tester", {})
        a = rn.get("account_report", {}) or {}
        ex = rn.get("executions", {})
        rows.append([rn["run"], VARIANT_DE.get(rn["variant"], rn["variant"]),
                     _f(t.get("profit", a.get("net_profit")), "%+.2f"),
                     _f(t.get("profit_factor", a.get("profit_factor"))),
                     _f(t.get("trades", a.get("trades")), "%.0f"),
                     _f(t.get("equity_dd_pct", a.get("max_equity_dd_pct"))),
                     ex.get("n") if ex.get("n") is not None else "-", _f(ex.get("net_money_sum"), "%+.2f"),
                     _f(ex.get("real_r_sum"), "%+.2f"),
                     rn.get("sim_trades_same_variant", "-"), _f(rn.get("sim_total_r_same_variant"), "%+.2f"),
                     _f(rn.get("sim_net_profit_same_variant"), "%+.2f")])
    L.extend(md_table(["Lauf", "Variante", "Gewinn (Konto)", "PF (Konto)", "Trades (Konto)", "Equity-DD % (Konto)",
                       "Trades (executions)", "Netto (executions)", "Summe real R", "Trades (sim.)", "Summe R (sim.)",
                       "Netto (sim.)"], rows, "llrrrrrrrrrr"))
    L.append("")
    for rn in g["real"]:
        bad = [c for c in rn.get("tester_vs_account", []) if not c["ok"]]
        if rn.get("tester_vs_account"):
            if bad:
                L.append("**Abweichung summary.txt vs. account_report.json (%s):** %s" % (rn["run"], "; ".join(
                    "%s %.2f vs. %.2f" % (c["key"], c["summary"], c["account_report"]) for c in bad)))
            else:
                L.append("summary.txt und account_report.json stimmen überein (%s: %s)." % (
                    rn["run"], ", ".join(c["key"] for c in rn["tester_vs_account"])))
    if any(rn.get("tester_vs_account") for rn in g["real"]):
        L.append("")
    L.append("Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, "
             "steht \"-\". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte "
             "Sperren des EA (inkl. offener Verluste) und das Testende.")
    L.append("")
    # skipped
    L.append("### %d.3 Vom Lernfilter ausgelassene Basissignale" % s)
    L.append("")
    rows = []
    for v in LEARNING_VARIANTS:
        d = g["variants"][v]
        rows.append([VARIANT_DE[v], d["skipped"], d["skip_win"], _f(d["skip_win_r"], "%+.2f"), d["skip_loss"],
                     _f(d["skip_loss_r"], "%+.2f"), _f(d["skip_win_r"] + d["skip_loss_r"], "%+.2f")])
    L.extend(md_table(["Variante", "ausgelassen", "davon profitabel", "Summe R profitabel", "davon unprofitabel",
                       "Summe R unprofitabel", "Netto R ausgelassen"], rows))
    L.append("")
    L.append("Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives \"Netto R ausgelassen\" bedeutet, dass "
             "der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).")
    L.append("")
    for v in LEARNING_VARIANTS:
        d = g["variants"][v]
        for kind, title in (("winners", "profitabel (größte entgangene Gewinne)"),
                            ("losers", "unprofitabel (größte vermiedene Verluste)")):
            lst = d["skipped_top"][kind]
            L.append("%s - Top %d ausgelassen, %s:" % (VARIANT_DE[v], TOP_N, title))
            L.append("")
            if not lst:
                L.append("keine")
            else:
                L.extend(md_table(["Einstieg (Server)", "Richtung", "netto R", "Vorhersage R", "Exit-Grund", "ID"],
                                  [[x["time"], x["dir"], _f(x["net_r"], "%+.4f"), _f(x["pred"], "%+.4f"),
                                    x["exit_reason"], x["id"]] for x in lst], "llrrlr"))
            L.append("")
    # cost sensitivity
    L.append("### %d.4 Kostensensitivität (netto R je Basissignal)" % s)
    L.append("")
    heads = ["Variante"]
    for lbl in g["cost_labels"]:
        heads.append("Kommission x2" if lbl == COST_COMMISSION_X2 else lbl)
    rows = []
    for v in VARIANTS:
        rows.append([VARIANT_DE[v]] + [_f(g["variants"][v]["cost_sensitivity"][lbl]["rps"], "%+.4f")
                                       for lbl in g["cost_labels"]])
    for v in LEARNING_VARIANTS:
        rows.append(["%s - BASIS" % VARIANT_DE[v]] +
                    [_f(g["variants"][v]["cost_sensitivity"][lbl]["rps"] -
                        g["variants"]["BASELINE"]["cost_sensitivity"][lbl]["rps"], "%+.4f") for lbl in g["cost_labels"]])
    L.extend(md_table(heads, rows))
    L.append("")
    L.append("Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; \"Kommission x2\": zusätzlich "
             "eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. "
             "Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.")
    L.append("")
    # bootstrap
    L.append("### %d.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)" % s)
    L.append("")
    rows = []
    for v in LEARNING_VARIANTS:
        b = g["bootstrap"][v]
        rows.append([VARIANT_DE[v], b["n"], _f(b["mean"], "%+.4f"), _f(b["ci_low"], "%+.4f"), _f(b["ci_high"], "%+.4f"),
                     _f(b["p_le_zero"], "%.3f")])
    L.extend(md_table(["Variante", "Signale", "mittlere Differenz R", "KI unten (5 %)", "KI oben (95 %)",
                       "Anteil Ziehungen <= 0"], rows))
    L.append("")
    L.append("%d Ziehungen, Seed %d, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der "
             "Portfolio-Simulation, blockiert/ausgelassen = 0)." % (BOOT_N, BOOT_SEED))
    L.append("")
    # models
    m = g["models"]
    L.append("### %d.6 Modell-Updates" % s)
    L.append("")
    if not m["available"]:
        L.append("models.csv fehlt oder ist leer (keine Trainingsprüfung durchgeführt).")
        L.append("")
    else:
        L.extend(md_table(["", "Prüfungen", "akzeptiert", "abgelehnt"],
                          [["gesamt", m["attempts"], m["accepted"], m["attempts"] - m["accepted"]],
                           ["im Abschlusstest", m["holdout_attempts"], m["holdout_accepted"],
                            m["holdout_attempts"] - m["holdout_accepted"]]]))
        L.append("")
        if m["reasons"]:
            keys = sorted(set(m["reasons"]) | set(m["holdout_reasons"]))
            L.append("Ablehnungsgründe (erstes verletztes Kriterium laut EA):")
            L.append("")
            L.extend(md_table(["Grund", "gesamt", "im Abschlusstest"],
                              [[k, m["reasons"].get(k, 0), m["holdout_reasons"].get(k, 0)] for k in keys]))
            L.append("")
        if m["accepted_models"]:
            L.append("Akzeptierte Modelle:")
            L.append("")
            L.extend(md_table(["Version", "Zeit", "im Abschlusstest", "Training", "Prüfung", "R/Sig Kand.",
                               "R/Sig Basis", "DD Kand.", "DD Basis", "t ggü. Basis"],
                              [["v%d" % a["version"], a["time"], "ja" if a["in_holdout"] else "nein",
                                _f(a["n_train"], "%.0f"), _f(a["n_val"], "%.0f"), _f(a["rps_cand"], "%+.4f"),
                                _f(a["rps_base"], "%+.4f"), _f(a["dd_cand"]), _f(a["dd_base"]), _f(a["t_base"], "%.2f")]
                               for a in m["accepted_models"]], "llcrrrrrrr"))
            L.append("")
    # fill deviation
    L.append("### %d.7 Fill-Abweichung real vs. virtuell (executions.csv)" % s)
    L.append("")
    rows = []
    for fd in g["fill"]:
        if fd.get("n", 0) == 0:
            rows.append([fd["run"], VARIANT_DE.get(fd["variant"], fd["variant"]), 0] + ["-"] * 8)
            continue
        dr = fd.get("diff_r", {"n": 0})
        ev = fd.get("entry_vs_virtual_price", {"n": 0})
        xv = fd.get("exit_vs_virtual_price", {"n": 0})
        rows.append([fd["run"], VARIANT_DE.get(fd["variant"], fd["variant"]), fd["n"], fd.get("n_linked", "-"),
                     _f(dr.get("mean"), "%+.4f"), _f(dr.get("median"), "%+.4f"), _f(dr.get("sd"), "%.4f"),
                     "%s / %s" % (_f(dr.get("min"), "%+.3f"), _f(dr.get("max"), "%+.3f")),
                     _f(100.0 * fd["share_abs_diff_gt_0_10"] if fd.get("share_abs_diff_gt_0_10") is not None else None, "%.1f"),
                     _f(ev.get("mean"), "%+.4f"), _f(xv.get("mean"), "%+.4f")])
    L.extend(md_table(["Lauf", "Variante", "Trades", "verknüpft", "real-virt. R Mittel", "Median", "Std.-Abw.",
                       "Min / Max", "|Diff| > 0.10R (%)", "Einstieg real besser (Preis)", "Ausstieg real besser (Preis)"],
                      rows, "llrrrrrrrrr"))
    L.append("")
    L.append("diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger "
             "als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).")
    L.append("")
    for fd in g["fill"]:
        if fd.get("close_reasons"):
            L.append("* %s: Schließgründe %s; rekonstruiert: %d" % (
                fd["run"], ", ".join("%s %d" % kv for kv in fd["close_reasons"].items()), fd.get("reconstructed", 0)))
    if any(fd.get("close_reasons") for fd in g["fill"]):
        L.append("")
    # decisions
    L.append("### %d.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)" % s)
    L.append("")
    codes = sorted(set(k for ds in g["decisions"] for k in ds["valid"]))
    inv = sorted(set(k for ds in g["decisions"] for k in ds["invalid"]))
    if not codes and not inv:
        L.append("signals.csv fehlt oder leer.")
    else:
        rows = []
        for ds in g["decisions"]:
            rows.append([ds["run"], VARIANT_DE.get(ds["variant"], ds["variant"])] +
                        [ds["valid"].get(c, 0) for c in codes] + [ds["invalid"].get(c, 0) for c in inv])
        L.extend(md_table(["Lauf", "Variante"] + codes + inv, rows, "ll" + "r" * (len(codes) + len(inv))))
    L.append("")
    ev_rows = [[e["run"], ", ".join("%s %d" % kv for kv in e["counts"].items())] for e in g["events"] if e["counts"]]
    if ev_rows:
        L.append("Auffällige Ereignisse (events.csv):")
        L.append("")
        L.extend(md_table(["Lauf", "Ereignisse"], ev_rows, "ll"))
        L.append("")
    # consistency
    L.append("### %d.9 Konsistenz der Läufe im Szenario" % s)
    L.append("")
    if not g["consistency"]:
        L.append("Nur ein Lauf in diesem Szenario - kein Vergleich möglich.")
        L.append("")
    else:
        L.extend(md_table(["Lauf", "Signale Ref./Lauf", "nur Ref.", "nur Lauf", "max. |netto R Diff|",
                           "abw. ADAPTIV-Entscheidungen", "abw. EINGEFROREN-Entscheidungen", "identisch"],
                          [[c["run"], "%d / %d" % (c["n_ref"], c["n_other"]), c["only_ref"], c["only_other"],
                            _f(c["max_abs_net_r_diff"], "%.6f"), c["take_mismatch_active"], c["take_mismatch_frozen"],
                            "ja" if c["identical"] else "**NEIN**"] for c in g["consistency"]]))
        L.append("")
    # cross-check
    L.append("### %d.10 Abgleich mit summary.txt des EA" % s)
    L.append("")
    any_cc = False
    for cc in g["crosscheck"]:
        if not cc.get("available"):
            L.append("* %s: %s" % (cc["run"], cc.get("note", "nicht verfügbar")))
            continue
        any_cc = True
        L.append("* %s: %d Werte verglichen, %d mit Differenz > %.0e, davon %d nicht durch CSV-Rundung erklärbar."
                 % (cc["run"], len(cc["rows"]), cc["flagged"], CROSSCHECK_TOL, cc["real"]))
    L.append("")
    flagged = [(cc["run"], r) for cc in g["crosscheck"] if cc.get("available") for r in cc["rows"] if r["status"] != "OK"]
    if flagged:
        L.extend(md_table(["Lauf", "Wert", "Python", "summary.txt", "Differenz", "Rundungsgrenze", "Bewertung"],
                          [[run, r["key"], _f(r["mine"], "%.6f"), _f(r["summary"], "%.6f"), _f(r["diff"], "%.2e"),
                            _f(r.get("bound"), "%.2e"), r["status"]] for run, r in flagged], "llrrrrl"))
        L.append("")
        L.append("RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale "
                 "(netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.")
        L.append("")
    elif any_cc:
        L.append("Alle verglichenen Werte stimmen auf 1e-6 überein.")
        L.append("")
    return L


# ----------------------------------------------------------------------------------------------
# CLI
# ----------------------------------------------------------------------------------------------
def _console_safe() -> None:
    """Never fail on a console that cannot show umlauts (e.g. a cp437 pipe on Windows)."""
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.reconfigure(errors="replace")  # type: ignore[attr-defined]
        except (AttributeError, ValueError, OSError):
            pass


def main(argv: Optional[Sequence[str]] = None) -> int:
    _console_safe()
    ap = argparse.ArgumentParser(description="GoldMomentumLearner: Auswertungsbericht aus Tester-/mt5sim-Journalen")
    ap.add_argument("--runs", nargs="+", required=True,
                    help="Lauf-Ordner, Eltern-Ordner (z. B. GML_Reports) oder Glob-Muster")
    ap.add_argument("--out", required=True, help="Markdown-Bericht (Ausgabe)")
    ap.add_argument("--json", dest="json_out", default=None, help="JSON-Ausgabe (optional)")
    ap.add_argument("--holdout-start", default=None,
                    help="Beginn Abschlusstest 'yyyy.mm.dd hh:mi' (Serverzeit); Standard: aus run_info.csv")
    ap.add_argument("--deposit", type=float, default=None,
                    help="Startkapital für die simulierte Geldrechnung (Standard: aus summary/run_info, sonst 10000)")
    ap.add_argument("--strict", action="store_true",
                    help="Exit-Code 3, wenn der Abgleich mit summary.txt echte Abweichungen findet")
    args = ap.parse_args(argv)
    holdout = None
    if args.holdout_start is not None:
        try:
            holdout = parse_time(args.holdout_start)
        except ValueError as exc:
            print("Fehler: %s" % exc, file=sys.stderr)
            return 2
    warnings: List[str] = []
    paths = discover_runs(args.runs, warnings)
    if not paths:
        for w in warnings:
            print("Warnung: " + w, file=sys.stderr)
        print("Fehler: keine Lauf-Ordner gefunden", file=sys.stderr)
        return 2
    rep = analyze(paths, holdout, args.deposit)
    rep["warnings"] = warnings + rep["warnings"]
    md = build_markdown(rep)
    out_dir = os.path.dirname(os.path.abspath(args.out))
    os.makedirs(out_dir, exist_ok=True)
    with open(args.out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(md)
    if args.json_out:
        jd = os.path.dirname(os.path.abspath(args.json_out))
        os.makedirs(jd, exist_ok=True)
        with open(args.json_out, "w", encoding="utf-8", newline="\n") as fh:
            json.dump(_jsonable(rep), fh, indent=2, ensure_ascii=False, allow_nan=False)
            fh.write("\n")
    for ex, v in sorted(rep["verdicts"].items(), key=lambda kv: EXIT_ORDER.get(kv[0], 9)):
        state = ("ROBUSTER VORTEIL: " + ",".join(v["passing_variants"])) if v["robust_advantage"] \
            else "kein robuster Vorteil -> Basisstrategie bleibt Standard"
        rc = v["recommendation"]
        print("%s: %s (%d Basissignale); empfohlene Variante %s R/Signal %+.4f -> %s" % (
            ex, state, v["n_holdout_signals"], rc["default_variant"], rc["rps"] if _finite(rc["rps"]) else float("nan"),
            "profitabel" if rc["profitable"] else "NICHT profitabel"))
    print("Bericht: %s%s" % (args.out, (" | JSON: " + args.json_out) if args.json_out else ""))
    if rep["crosscheck_flagged"]:
        print("Abgleich summary.txt: %d markiert, %d echte Abweichung(en)" % (rep["crosscheck_flagged"],
                                                                           rep["crosscheck_real_discrepancies"]))
    if args.strict and rep["crosscheck_real_discrepancies"] > 0:
        return 3
    return 0


if __name__ == "__main__":
    sys.exit(main())
