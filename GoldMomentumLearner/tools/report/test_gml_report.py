#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Unit tests for gml_report.py and the tester/ configuration files.

Run:  python3 -m unittest -v tools/report/test_gml_report.py
  or: python3 tools/report/test_gml_report.py
"""
from __future__ import annotations

import io
import json
import math
import os
import random
import re
import shutil
import sys
import tempfile
import unittest
from contextlib import redirect_stdout, redirect_stderr

import numpy as np
import pandas as pd

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gml_report as gr  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
EA_PATH = os.path.join(ROOT, "GoldMomentumLearner.mq5")
TESTER_DIR = os.path.join(ROOT, "tester")

DAY_MS = 86400 * 1000
MON = gr.parse_time("2024.01.01 00:00")          # Monday 2024-01-01 00:00 (server time)


def read_file(path, encoding="utf-8"):
    with open(path, "rb") as fh:
        return fh.read().decode(encoding)


def write_file(path, text):
    with open(path, "w", newline="") as fh:
        fh.write(text)


def ms(day: int, hour: int = 0, minute: int = 0, sec: int = 0) -> int:
    """msc of (Monday 2024-01-01 + day) hh:mm:ss."""
    return (MON + day * 86400 + hour * 3600 + minute * 60 + sec) * 1000


P = gr.SimParams(risk_percent=0.25, max_trades_per_day=3, max_daily_loss_pct=1.0, max_weekly_loss_pct=2.5)


def sim(rows, params=P, cost_r=None):
    """rows: list of (entry_msc, exit_msc, net_r, mae_r, take)"""
    e = [r[0] for r in rows]
    x = [r[1] for r in rows]
    n = [r[2] for r in rows]
    m = [r[3] for r in rows]
    t = [r[4] for r in rows]
    return gr.portfolio_sim(e, x, n, m, t, params, cost_r)


# ----------------------------------------------------------------------------------------------
# independent reference implementation written from the spec text (no shortcuts)
# ----------------------------------------------------------------------------------------------
def reference_sim(rows, params):
    day_lim = -params.max_daily_loss_pct / params.risk_percent
    week_lim = -params.max_weekly_loss_pct / params.risk_percent

    def monday(day):
        # 1970-01-01 was a Thursday -> weekday index (Mon=0) = (day + 3) % 7
        return day - (day + 3) % 7
    trades = []           # (entry, exit, r)
    per = [0.0] * len(rows)
    blocked = 0
    for k, (e, x, r, _mae, take) in enumerate(rows):
        if not take:
            continue
        if any(t[1] > e for t in trades):             # an earlier executed trade still open
            blocked += 1
            continue
        d = (e // 1000) // 86400
        w = monday(d)
        n_day = sum(1 for t in trades if (t[0] // 1000) // 86400 == d)
        r_day = sum(t[2] for t in trades if t[1] <= e and (t[1] // 1000) // 86400 == d)
        r_week = sum(t[2] for t in trades if t[1] <= e and monday((t[1] // 1000) // 86400) == w)
        if n_day >= params.max_trades_per_day or r_day <= day_lim or r_week <= week_lim:
            blocked += 1
            continue
        trades.append((e, x, r))
        per[k] = r
    # drawdown on the cumulative R curve ordered by EXIT time
    cum = 0.0
    peak = 0.0
    dd = 0.0
    for t in sorted(trades, key=lambda t: t[1]):
        cum += t[2]
        peak = max(peak, cum)
        dd = max(dd, peak - cum)
    return {"trades": len(trades), "blocked": blocked, "total_r": sum(t[2] for t in trades), "max_dd": dd,
            "per": per}


class PortfolioSimTests(unittest.TestCase):

    def test_overlap_blocking_max_one_position(self):
        rows = [(ms(0, 10), ms(0, 11), 1.0, -0.2, 1),
                (ms(0, 10, 30), ms(0, 10, 45), 2.0, -0.1, 1),   # inside trade 1 -> blocked
                (ms(0, 11, 5), ms(0, 12), -1.0, -1.0, 1)]
        r = sim(rows)
        self.assertEqual(r.trades, 2)
        self.assertEqual(r.blocked, 1)
        self.assertEqual(r.blocked_position, 1)
        self.assertEqual(list(r.status), ["TRADE", "POSITION_OPEN", "TRADE"])
        self.assertAlmostEqual(r.total_r, 0.0)
        self.assertEqual(list(r.per_signal), [1.0, 0.0, -1.0])

    def test_blocked_signal_does_not_extend_overlap_window(self):
        # trade A 10:00-11:00; B 10:30-13:00 blocked; C at 11:30 must NOT be blocked by B (never executed)
        rows = [(ms(0, 10), ms(0, 11), 1.0, 0.0, 1),
                (ms(0, 10, 30), ms(0, 13), 1.0, 0.0, 1),
                (ms(0, 11, 30), ms(0, 12), 1.0, 0.0, 1)]
        r = sim(rows)
        self.assertEqual(list(r.status), ["TRADE", "POSITION_OPEN", "TRADE"])

    def test_exit_equal_entry_is_not_blocked(self):
        rows = [(ms(0, 10), ms(0, 11), -1.0, -1.0, 1),
                (ms(0, 11), ms(0, 12), 1.0, 0.0, 1)]
        r = sim(rows)
        self.assertEqual(r.trades, 2)
        self.assertEqual(r.exit_equals_entry, 1)

    def test_per_day_cap(self):
        rows = [(ms(0, h), ms(0, h, 30), 0.5, 0.0, 1) for h in (1, 2, 3, 4, 5)]
        rows.append((ms(1, 1), ms(1, 2), 0.5, 0.0, 1))    # next day: allowed again
        r = sim(rows)
        self.assertEqual(list(r.status), ["TRADE"] * 3 + ["MAX_TRADES_DAY"] * 2 + ["TRADE"])
        self.assertEqual(r.blocked_max_trades, 2)
        self.assertEqual(r.trades, 4)

    def test_day_cap_counts_executed_trades_only(self):
        # an overlap-blocked signal does not use up the daily allowance
        rows = [(ms(0, 1), ms(0, 2), 0.5, 0.0, 1),
                (ms(0, 1, 30), ms(0, 1, 45), 0.5, 0.0, 1),    # blocked (position open)
                (ms(0, 3), ms(0, 4), 0.5, 0.0, 1),
                (ms(0, 5), ms(0, 6), 0.5, 0.0, 1),
                (ms(0, 7), ms(0, 8), 0.5, 0.0, 1)]
        r = sim(rows)
        self.assertEqual(list(r.status), ["TRADE", "POSITION_OPEN", "TRADE", "TRADE", "MAX_TRADES_DAY"])

    def test_day_cap_by_entry_day_and_skips_dont_count(self):
        params = gr.SimParams(0.25, 1, 1.0, 2.5)
        rows = [(ms(0, 23, 50), ms(1, 0, 10), 0.5, 0.0, 1),   # entry day 0, exit day 1
                (ms(1, 0, 20), ms(1, 0, 30), 0.5, 0.0, 0),    # skipped by policy
                (ms(1, 1), ms(1, 2), 0.5, 0.0, 1),            # first ENTRY of day 1 -> allowed
                (ms(1, 3), ms(1, 4), 0.5, 0.0, 1)]            # second of day 1 -> cap 1
        r = sim(rows, params)
        self.assertEqual(list(r.status), ["TRADE", "SKIP", "TRADE", "MAX_TRADES_DAY"])

    def test_day_lock_threshold_inclusive(self):
        # limit = -1.0/0.25 = -4R ; realized day R <= -4 locks
        rows = [(ms(0, 1), ms(0, 2), -2.0, -1.0, 1),
                (ms(0, 3), ms(0, 4), -2.0, -1.0, 1),
                (ms(0, 5), ms(0, 6), 3.0, 0.0, 1)]
        params = gr.SimParams(0.25, 10, 1.0, 2.5)
        r = sim(rows, params)
        self.assertEqual(list(r.status), ["TRADE", "TRADE", "LOCK_DAY"])
        self.assertEqual(r.blocked_lock_day, 1)
        rows[1] = (ms(0, 3), ms(0, 4), -1.99, -1.0, 1)        # -3.99R: not locked
        r = sim(rows, params)
        self.assertEqual(list(r.status), ["TRADE", "TRADE", "TRADE"])

    def test_day_lock_uses_exit_day_and_resets(self):
        params = gr.SimParams(0.25, 10, 1.0, 100.0)
        rows = [(ms(0, 23, 0), ms(1, 0, 5), -4.0, -1.0, 1),   # loss realised on day 1
                (ms(1, 0, 30), ms(1, 1), 1.0, 0.0, 1),        # day 1: R=-4 -> locked
                (ms(2, 1), ms(2, 2), 1.0, 0.0, 1)]            # day 2: reset
        r = sim(rows, params)
        self.assertEqual(list(r.status), ["TRADE", "LOCK_DAY", "TRADE"])

    def test_day_lock_ignores_previous_day_losses(self):
        params = gr.SimParams(0.25, 10, 1.0, 100.0)
        rows = [(ms(0, 20), ms(0, 21), -4.0, -1.0, 1),
                (ms(1, 1), ms(1, 2), 1.0, 0.0, 1)]
        r = sim(rows, params)
        self.assertEqual(list(r.status), ["TRADE", "TRADE"])

    def test_week_lock_and_monday_reset(self):
        # weekly limit 2.5/0.25 = -10R ; daily -4R
        params = gr.SimParams(0.25, 10, 1.0, 2.5)
        rows = [(ms(0, 1), ms(0, 2), -3.5, -1.0, 1),          # Mon
                (ms(1, 1), ms(1, 2), -3.5, -1.0, 1),          # Tue
                (ms(2, 1), ms(2, 2), -3.0, -1.0, 1),          # Wed -> week -10R
                (ms(2, 3), ms(2, 4), 1.0, 0.0, 1),            # Wed: day R -3 (no day lock) but week lock
                (ms(3, 1), ms(3, 2), 1.0, 0.0, 1),            # Thu: week lock
                (ms(6, 1), ms(6, 2), 1.0, 0.0, 1),            # Sun (same week): still locked
                (ms(7, 1), ms(7, 2), 1.0, 0.0, 1)]            # next Monday: reset
        r = sim(rows, params)
        self.assertEqual(list(r.status), ["TRADE", "TRADE", "TRADE", "LOCK_WEEK", "LOCK_WEEK", "LOCK_WEEK", "TRADE"])
        self.assertEqual(r.blocked_lock_week, 3)

    def test_week_start_is_monday(self):
        self.assertEqual(gr.week_start_day(MON // 86400), MON // 86400)              # Monday itself
        self.assertEqual(gr.week_start_day(MON // 86400 + 6), MON // 86400)          # Sunday -> same week
        self.assertEqual(gr.week_start_day(MON // 86400 + 7), MON // 86400 + 7)      # next Monday
        self.assertEqual(gr.week_start_day(0), -3)                                   # 1970-01-01 Thu -> Mon 1969-12-29

    def test_max_drawdown_in_r(self):
        rs = [1.0, -2.0, 0.5, -1.5, 3.0]
        rows = [(ms(0, i + 1), ms(0, i + 1, 30), r, min(r, 0.0), 1) for i, r in enumerate(rs)]
        r = sim(rows, gr.SimParams(0.25, 10, 100.0, 100.0))
        # cum: 1, -1, -0.5, -2, 1 ; peak 1 -> max DD 3
        self.assertAlmostEqual(r.max_dd_r, 3.0)
        self.assertAlmostEqual(r.total_r, 1.0)
        # drawdown from the start (peak starts at 0)
        r2 = sim([(ms(0, 1), ms(0, 2), -1.5, -1.0, 1)])
        self.assertAlmostEqual(r2.max_dd_r, 1.5)

    def test_profit_factor(self):
        rows = [(ms(0, 1), ms(0, 2), 2.0, 0.0, 1), (ms(0, 3), ms(0, 4), 1.0, 0.0, 1),
                (ms(1, 1), ms(1, 2), -1.5, -1.0, 1)]
        self.assertAlmostEqual(sim(rows).pf, 2.0)
        self.assertEqual(sim(rows[:2]).pf, gr.PF_INF)       # no losses
        self.assertEqual(sim([(ms(0, 1), ms(0, 2), 1.0, 0.0, 0)]).pf, 0.0)   # no trades
        self.assertEqual(sim([]).pf, 0.0)
        # a zero-R trade counts as (empty) loss side, like the EA
        self.assertEqual(sim([(ms(0, 1), ms(0, 2), 0.0, 0.0, 1)]).pf, 0.0)

    def test_r_per_signal_counts_skipped_and_blocked_as_zero(self):
        rows = [(ms(0, 1), ms(0, 2), 1.0, 0.0, 1),
                (ms(0, 1, 30), ms(0, 3), 5.0, 0.0, 1),    # blocked
                (ms(0, 4), ms(0, 5), 5.0, 0.0, 0)]        # skipped
        r = sim(rows)
        self.assertEqual(r.n_signals, 3)
        self.assertAlmostEqual(r.rps, 1.0 / 3.0)

    def test_equity_compounding_with_intra_trade_low(self):
        params = gr.SimParams(1.0, 10, 100.0, 100.0)      # 1% risk
        rows = [(ms(0, 1), ms(0, 2), 1.0, -0.5, 1), (ms(0, 3), ms(0, 4), -1.0, -1.0, 1)]
        r = sim(rows, params)
        # trade 1: low 0.995 (DD 0.5%), eq 1.01 ; trade 2: low 1.01*0.99 = 0.9999 -> DD 1.0% ; eq 0.9999
        self.assertAlmostEqual(r.eq_final, 1.01 * 0.99)
        self.assertAlmostEqual(r.eq_max_dd_pct, 1.0)
        # positive maeR is ignored (min(mae, 0))
        r2 = sim([(ms(0, 1), ms(0, 2), 1.0, 0.3, 1)], params)
        self.assertAlmostEqual(r2.eq_max_dd_pct, 0.0)

    def test_equity_drawdown_intra_trade_low_deeper_than_close(self):
        params = gr.SimParams(2.0, 10, 100.0, 100.0)
        r = sim([(ms(0, 1), ms(0, 2), 0.5, -0.9, 1)], params)
        self.assertAlmostEqual(r.eq_max_dd_pct, 1.8)        # low 1 - 0.02*0.9
        self.assertAlmostEqual(r.eq_final, 1.01)

    def test_skipped_split_winners_losers(self):
        rows = [(ms(0, 1), ms(0, 2), 2.0, 0.0, 0), (ms(0, 3), ms(0, 4), -1.0, -1.0, 0),
                (ms(0, 5), ms(0, 6), 0.0, 0.0, 0), (ms(0, 7), ms(0, 8), 0.5, 0.0, 1)]
        r = sim(rows)
        self.assertEqual((r.skipped, r.skip_win, r.skip_loss), (3, 1, 2))   # netR == 0 -> loser
        self.assertAlmostEqual(r.skip_win_r, 2.0)
        self.assertAlmostEqual(r.skip_loss_r, -1.0)
        # with cost: classification by ORIGINAL netR, sums with adjusted R (EA behaviour)
        r = sim(rows, cost_r=[2.5, 0.1, 0.1, 0.1])
        self.assertEqual((r.skip_win, r.skip_loss), (1, 2))
        self.assertAlmostEqual(r.skip_win_r, -0.5)
        self.assertAlmostEqual(r.skip_loss_r, -1.2)

    def test_cost_adjustment_changes_locks(self):
        params = gr.SimParams(0.25, 10, 1.0, 100.0)
        rows = [(ms(0, 1), ms(0, 2), -1.98, -1.0, 1), (ms(0, 3), ms(0, 4), -1.98, -1.0, 1),
                (ms(0, 5), ms(0, 6), 1.0, 0.0, 1)]
        self.assertEqual(list(sim(rows, params).status), ["TRADE", "TRADE", "TRADE"])
        cr = gr.extra_cost_r([2.0, 2.0, 2.0], 0.10)          # -0.05R each -> -2.03 -2.03 = -4.06
        r = sim(rows, params, cr)
        self.assertEqual(list(r.status), ["TRADE", "TRADE", "LOCK_DAY"])
        self.assertAlmostEqual(r.total_r, -4.06)

    def test_requires_entry_order_and_equal_lengths(self):
        with self.assertRaises(ValueError):
            sim([(ms(0, 2), ms(0, 3), 1.0, 0.0, 1), (ms(0, 1), ms(0, 2), 1.0, 0.0, 1)])
        with self.assertRaises(ValueError):
            gr.portfolio_sim([1], [2, 3], [0.0], [0.0], [1], P)

    def test_order_index_tie_break_by_id(self):
        e = [ms(0, 2), ms(0, 1), ms(0, 1)]
        ids = [30, 20, 10]
        self.assertEqual(list(gr.order_index(e, ids)), [2, 1, 0])

    def test_matches_reference_implementation_random(self):
        rng = random.Random(12345)
        for case in range(300):
            params = gr.SimParams(risk_percent=rng.choice([0.25, 0.5, 1.0]),
                                  max_trades_per_day=rng.choice([1, 2, 3, 5]),
                                  max_daily_loss_pct=rng.choice([0.5, 1.0, 2.0]),
                                  max_weekly_loss_pct=rng.choice([1.0, 2.5, 5.0]))
            n = rng.randint(0, 120)
            t = ms(0) + rng.randint(0, 6) * DAY_MS
            rows = []
            for _ in range(n):
                t += rng.choice([0, 1000, 60_000, 300_000, 3_600_000, 20 * 3_600_000, 3 * DAY_MS])
                dur = rng.choice([0, 1000, 300_000, 3_600_000, 30 * 3_600_000])
                r = round(rng.choice([-1.02, -1.0, -0.5, 0.0, 0.3, 1.0, 2.0, 3.0, -2.5]) + rng.uniform(-0.05, 0.05), 4)
                rows.append((t, t + dur, r, min(-abs(rng.gauss(0, 0.5)), 0.0), 1 if rng.random() < 0.8 else 0))
            got = sim(rows, params)
            ref = reference_sim(rows, params)
            self.assertEqual(got.trades, ref["trades"], "case %d" % case)
            self.assertEqual(got.blocked, ref["blocked"], "case %d" % case)
            self.assertAlmostEqual(got.total_r, ref["total_r"], places=9)
            self.assertAlmostEqual(got.max_dd_r, ref["max_dd"], places=9)
            self.assertEqual(len(got.per_signal), len(ref["per"]))
            for a, b in zip(got.per_signal, ref["per"]):
                self.assertAlmostEqual(a, b, places=12)


class CostTests(unittest.TestCase):

    def test_extra_cost_r(self):
        c = gr.extra_cost_r([2.0, 4.0, 0.0, float("nan")], 0.10)
        self.assertAlmostEqual(c[0], 0.05)
        self.assertAlmostEqual(c[1], 0.025)
        self.assertEqual(c[2], 0.0)          # GML_Div guard
        self.assertEqual(c[3], 0.0)
        self.assertTrue(np.all(gr.extra_cost_r([2.0], 0.0) == 0.0))

    def test_commission_x2(self):
        c = gr.commission_x2_r([2.0, 1.0], [0.12, 0.03], 0.05)
        self.assertAlmostEqual(c[0], 0.035)  # (0.12-0.05)/2
        self.assertEqual(c[1], 0.0)          # negative commission distance clipped

    def test_cost_sensitivity_net_r_per_signal(self):
        # 4 signals, all traded on different days: rps(extra) = mean(netR - extra/riskDist)
        tmp = tempfile.mkdtemp()
        try:
            obs = [mk_obs(i, MON + i * 86400 + 3600, 1800, r, risk_dist=rd)
                   for i, (r, rd) in enumerate([(1.0, 2.0), (-1.0, 1.0), (0.5, 4.0), (2.0, 2.5)])]
            run = write_run(tmp, "R1", obs, variant="BASE", holdout=MON)
            rep = gr.analyze([run])
            cs = rep["groups"][0]["variants"]["BASELINE"]["cost_sensitivity"]
            nets = np.array([1.0, -1.0, 0.5, 2.0])
            rds = np.array([2.0, 1.0, 4.0, 2.5])
            for extra in gr.EXTRA_COSTS:
                self.assertAlmostEqual(cs[gr.cost_label(extra)]["rps"], float(np.mean(nets - extra / rds)), places=12)
            comm = (0.12 - 0.05) / rds
            self.assertAlmostEqual(cs[gr.COST_COMMISSION_X2]["rps"], float(np.mean(nets - comm)), places=12)
            self.assertEqual(set(rep["groups"][0]["cost_labels"]),
                             {"+0.00", "+0.05", "+0.10", "+0.20", "+0.30", gr.COST_COMMISSION_X2})
        finally:
            shutil.rmtree(tmp)


class BootstrapTests(unittest.TestCase):

    def test_deterministic_with_fixed_seed(self):
        rng = np.random.default_rng(1)
        d = rng.normal(0.05, 1.0, 400)
        a = gr.paired_bootstrap_ci(d)
        b = gr.paired_bootstrap_ci(d.copy())
        self.assertEqual((a.ci_low, a.ci_high, a.p_le_zero), (b.ci_low, b.ci_high, b.p_le_zero))
        self.assertEqual(a.n_boot, 10000)
        self.assertEqual(a.seed, gr.BOOT_SEED)
        c = gr.paired_bootstrap_ci(d, seed=gr.BOOT_SEED + 1)
        self.assertNotEqual(a.ci_low, c.ci_low)
        self.assertAlmostEqual(a.mean, float(d.mean()))
        self.assertLess(a.ci_low, a.mean)
        self.assertGreater(a.ci_high, a.mean)

    def test_constant_difference(self):
        b = gr.paired_bootstrap_ci([0.1] * 50, n_boot=200)
        self.assertAlmostEqual(b.ci_low, 0.1)
        self.assertAlmostEqual(b.ci_high, 0.1)
        self.assertEqual(b.p_le_zero, 0.0)

    def test_zero_mean_ci_contains_zero(self):
        b = gr.paired_bootstrap_ci([1.0, -1.0] * 100, n_boot=2000)
        self.assertLess(b.ci_low, 0.0)
        self.assertGreater(b.ci_high, 0.0)

    def test_ci_width_matches_normal_approximation(self):
        rng = np.random.default_rng(7)
        d = rng.normal(0.0, 1.0, 900)
        b = gr.paired_bootstrap_ci(d)
        se = d.std(ddof=1) / math.sqrt(d.size)
        self.assertAlmostEqual(b.ci_high - b.ci_low, 2 * 1.6449 * se, delta=0.1 * 2 * 1.6449 * se)

    def test_empty(self):
        b = gr.paired_bootstrap_ci([])
        self.assertTrue(math.isnan(b.ci_low))
        self.assertEqual(b.n, 0)


class CriteriaTests(unittest.TestCase):

    def base_args(self, **kw):
        a = dict(variant="ADAPTIVE", rps_var=0.10, rps_base=0.05, ci_low=0.01, dd_var=6.0, dd_base=5.0,
                 rps_var_cost=0.07, rps_base_cost=0.03, sel_p=0.01)
        a.update(kw)
        return a

    def test_all_pass(self):
        c = gr.check_criteria(**self.base_args())
        self.assertTrue(c.passed)
        self.assertTrue(c.a_improve and c.b_ci and c.c_dd and c.d_cost and c.e_select)

    def test_each_criterion_fails_alone(self):
        c = gr.check_criteria(**self.base_args(rps_var=0.069))
        self.assertFalse(c.a_improve)
        self.assertFalse(c.passed)
        c = gr.check_criteria(**self.base_args(ci_low=-0.001))
        self.assertFalse(c.b_ci)
        self.assertTrue(c.a_improve and c.c_dd and c.d_cost)
        self.assertFalse(c.passed)
        c = gr.check_criteria(**self.base_args(dd_var=7.01))
        self.assertFalse(c.c_dd)
        self.assertFalse(c.passed)
        c = gr.check_criteria(**self.base_args(rps_var_cost=0.049))
        self.assertFalse(c.d_cost)
        self.assertFalse(c.passed)
        c = gr.check_criteria(**self.base_args(sel_p=0.051))
        self.assertFalse(c.e_select)
        self.assertTrue(c.a_improve and c.b_ci and c.c_dd and c.d_cost)
        self.assertFalse(c.passed)
        self.assertTrue(gr.check_criteria(**self.base_args(sel_p=0.05)).e_select)
        self.assertFalse(gr.check_criteria(**self.base_args(sel_p=float("nan"))).e_select)

    def test_boundaries(self):
        # exactly +0.02 (with binary float noise: 0.12-0.10 = 0.01999999...) passes, DD exactly base+2 passes
        c = gr.check_criteria(**self.base_args(rps_var=0.12, rps_base=0.10, dd_var=7.0, dd_base=5.0,
                                               rps_var_cost=0.05, rps_base_cost=0.03))
        self.assertTrue(c.a_improve)
        self.assertTrue(c.c_dd)
        self.assertTrue(c.d_cost)
        # CI lower bound exactly 0 fails (strictly > 0 required)
        self.assertFalse(gr.check_criteria(**self.base_args(ci_low=0.0)).b_ci)

    def test_nan_fails(self):
        c = gr.check_criteria(**self.base_args(ci_low=float("nan")))
        self.assertFalse(c.b_ci)
        c = gr.check_criteria(**self.base_args(rps_var=float("nan")))
        self.assertFalse(c.a_improve)

    def test_exit_mode_verdict(self):
        ok = gr.check_criteria(**self.base_args(variant="FROZEN"))
        bad = gr.check_criteria(**self.base_args(ci_low=-1.0))
        robust, passing = gr.exit_mode_verdict({"ADAPTIVE": bad, "FROZEN": ok})
        self.assertTrue(robust)
        self.assertEqual(passing, ["FROZEN"])
        robust, passing = gr.exit_mode_verdict({"ADAPTIVE": bad, "FROZEN": bad})
        self.assertFalse(robust)
        self.assertEqual(passing, [])
        robust, passing = gr.exit_mode_verdict({"ADAPTIVE": ok, "FROZEN": ok})
        self.assertEqual(passing, ["ADAPTIVE", "FROZEN"])

    def test_constants_are_preregistered_values(self):
        self.assertEqual(gr.CRIT_MIN_IMPROVE_R, 0.02)
        self.assertEqual(gr.CRIT_CI_LEVEL, 0.90)
        self.assertEqual(gr.CRIT_DD_TOL_R, 2.0)
        self.assertEqual(gr.CRIT_STRESS_EXTRA, 0.10)
        self.assertEqual(gr.CRIT_SEL_N, 2000)
        self.assertEqual(gr.CRIT_SEL_ALPHA, 0.05)
        self.assertEqual(gr.BOOT_N, 10000)


# ----------------------------------------------------------------------------------------------
# fixtures: tiny EA-style run folders
# ----------------------------------------------------------------------------------------------
OBS_HEADER = ("id,source,dir,signal_ts,entry_ts,exit_ts,entry,sl0,tp,risk_dist,cost_dist,atr_ref,spread,exit_price,"
              "exit_reason,stage,net_r,gross_r,mfe_r,mae_r,active_ver,active_pred,active_take,frozen_ver,frozen_pred,"
              "frozen_take,executed,exec_ticket" + "".join(",f%d" % j for j in range(11)))
EXEC_HEADER = ("obs_id,ticket,dir,lots,open_ts,close_ts,entry_req,entry_fill,sl0,risk_dist,risk_money,exit_fill,profit,"
               "commission,swap,fee,net_money,real_r,virtual_r,diff_r,stage_confirmed,close_reason,reconstructed")
MODELS_HEADER = ("attempt_ts,version,n_total,n_train,n_val,n_purged,cutoff_ts,lambda_rel,rps_cand,rps_inc,rps_base,"
                 "dd_cand,dd_inc,dd_base,trades_cand,trades_inc,trades_base,t_base,t_inc,has_inc,accepted,reason")
SIGNALS_HEADER = ("ts,time,dir,status,reason,obs_id,pred_active,active_ver,take_active,pred_frozen,take_frozen,entry,sl,"
                  "risk_dist,spread,atr_ref,lots" + "".join(",f%d" % j for j in range(11)))


def mk_obs(i, entry_ts, dur_s, net_r, mae_r=-0.5, risk_dist=2.0, cost_dist=0.12, active_take=1, frozen_take=1,
           active_ver=0, frozen_ver=0, active_pred=0.0, frozen_pred=0.0, direction=1, exit_reason="SL_INITIAL"):
    signal = entry_ts - (entry_ts % 300) - 300
    oid = signal * 10 + (1 if direction > 0 else 2)
    return {"id": oid, "source": 0, "dir": direction, "signal_ts": signal, "entry_ts": entry_ts,
            "exit_ts": entry_ts + dur_s, "entry": 2000.0 + i, "sl0": 2000.0 + i - risk_dist, "tp": 0.0,
            "risk_dist": risk_dist, "cost_dist": cost_dist, "atr_ref": 2.5, "spread": 0.2,
            "exit_price": 2000.0 + i + net_r * risk_dist, "exit_reason": exit_reason, "stage": 0, "net_r": net_r,
            "gross_r": net_r + 0.03, "mfe_r": max(net_r, 0.0), "mae_r": mae_r, "active_ver": active_ver,
            "active_pred": active_pred, "active_take": active_take, "frozen_ver": frozen_ver,
            "frozen_pred": frozen_pred, "frozen_take": frozen_take, "executed": 0, "exec_ticket": 0}


def _fmt(v, nd=6):
    if isinstance(v, float):
        return ("%." + str(nd) + "f") % v
    return str(v)


def write_csv(path, header, rows, eol="\r\n"):
    cols = header.split(",")
    with open(path, "w", newline="") as fh:
        fh.write(header + eol)
        for r in rows:
            fh.write(",".join(_fmt(r.get(c, 0)) for c in cols) + eol)


RUN_INFO_DEFAULT = {"strategy_version": "1.0", "tester": "1", "InpMagic": "5260517", "InpRiskPercent": "0.2500",
                    "InpMaxTradesPerDay": "3", "InpMaxDailyLossPct": "1.0000", "InpMaxWeeklyLossPct": "2.5000",
                    "InpCommissionPerLot": "7.0000", "InpSlippagePrice": "0.0500", "InpReportExtraCost1": "0.1000",
                    "InpReportExtraCost2": "0.3000", "symbol": "XAUUSD", "digits": "2", "equity_at_start": "10000.00",
                    "InpTradeOnlyHoldout": "1"}


def write_run(base, name, obs, variant="ADAPT", exit_mode="TR", holdout=0, info=None, models=None, execs=None,
              signals=None, summary=None, eol="\r\n"):
    d = os.path.join(base, name)
    os.makedirs(d, exist_ok=True)
    write_csv(os.path.join(d, "observations.csv"), OBS_HEADER, obs, eol)
    ri = dict(RUN_INFO_DEFAULT)
    ri.update({"InpExitMode": exit_mode, "InpVariant": variant, "InpHoldoutStart": str(holdout),
               "InpRunTag": "T1", "InpHoldoutStartText": gr.fmt_time(holdout, True)})
    if info:
        ri.update(info)
    with open(os.path.join(d, "run_info.csv"), "w", newline="") as fh:
        fh.write("key,value" + eol)
        for k, v in ri.items():
            fh.write("%s,%s%s" % (k, v, eol))
    if models is not None:
        write_csv(os.path.join(d, "models.csv"), MODELS_HEADER, models, eol)
    if execs is not None:
        write_csv(os.path.join(d, "executions.csv"), EXEC_HEADER, execs, eol)
    if signals is not None:
        write_csv(os.path.join(d, "signals.csv"), SIGNALS_HEADER, signals, eol)
    if summary is not None:
        with open(os.path.join(d, "summary.txt"), "w", newline="") as fh:
            fh.write(summary.replace("\n", eol))
    return d


def ea_summary_text(obs_rows, holdout, variant_tag, exit_tag="TR", deposit=10000.0, params=P, cost1=0.10, cost2=0.30,
                    models=None):
    """Build an EA-like summary.txt [data] block (same printf formats as OnTester)."""
    import pandas as pd
    df = pd.DataFrame(obs_rows)
    df["entry_msc"] = df["entry_ts"] * 1000
    df["exit_msc"] = df["exit_ts"] * 1000
    df = df.iloc[gr.order_index(df["entry_msc"].to_numpy(), df["id"].to_numpy())].reset_index(drop=True)
    ho = df[df["entry_ts"] >= holdout].reset_index(drop=True) if holdout > 0 else df
    takes = gr.policy_takes(ho)
    lines = ["GoldMomentumLearner 1.0 - Testerzusammenfassung", "", "[data]", "run_tag=T1",
             "exit_mode=%s" % exit_tag, "variant=%s" % variant_tag, "holdout_start=%d" % holdout,
             "holdout_signals=%d" % len(ho), "open_at_end=0"]
    res = {}
    for v in gr.VARIANTS:
        r = gr.simulate(ho, takes[v], params)
        res[v] = r
        lines += ["%s.signals=%d" % (v, r.n_signals), "%s.taken=%d" % (v, r.taken), "%s.trades=%d" % (v, r.trades),
                  "%s.blocked=%d" % (v, r.blocked), "%s.total_r=%.6f" % (v, r.total_r),
                  "%s.r_per_signal=%.6f" % (v, r.rps), "%s.profit_factor=%.6f" % (v, r.pf),
                  "%s.max_dd_r=%.6f" % (v, r.max_dd_r), "%s.sim_net_profit=%.2f" % (v, deposit * (r.eq_final - 1.0)),
                  "%s.sim_equity_factor=%.6f" % (v, r.eq_final), "%s.sim_max_equity_dd_pct=%.4f" % (v, r.eq_max_dd_pct),
                  "%s.skipped=%d" % (v, r.skipped), "%s.skipped_winners=%d" % (v, r.skip_win),
                  "%s.skipped_winners_r=%.6f" % (v, r.skip_win_r), "%s.skipped_losers=%d" % (v, r.skip_loss),
                  "%s.skipped_losers_r=%.6f" % (v, r.skip_loss_r)]
    for ck, extra in (("cost1", cost1), ("cost2", cost2)):
        lines.append("%s=%.4f" % (ck, extra))
        for v in gr.VARIANTS:
            r = gr.simulate(ho, takes[v], params, gr.extra_cost_r(ho["risk_dist"].to_numpy(), extra))
            lines += ["%s.%s_total_r=%.6f" % (v, ck, r.total_r), "%s.%s_rps=%.6f" % (v, ck, r.rps)]
    lines += ["tester.profit=123.45", "tester.profit_factor=1.2000", "tester.trades=5", "tester.equity_dd_pct=1.5000",
              "tester.equity_dd=150.00", "tester.initial_deposit=%.2f" % deposit]
    ms = gr.model_stats(gr.read_csv_journal("/nonexistent"), holdout) if models is None else models
    lines += ["holdout_attempts=%d" % ms["holdout_attempts"], "holdout_accepted=%d" % ms["holdout_accepted"],
              "total_attempts=%d" % ms["attempts"], "total_accepted=%d" % ms["accepted"],
              "frozen_version=%d" % int(ho["frozen_ver"].max() if len(ho) else 0)]
    vmap = {"BASE": "BASELINE", "FROZEN": "FROZEN", "ADAPT": "ADAPTIVE"}
    lines.append("ontester_return=%.6f" % res[vmap[variant_tag]].rps)
    return "\n".join(lines) + "\n"


def scenario_obs():
    """24 holdout signals over two weeks + 6 pre-holdout signals."""
    obs = []
    rng = random.Random(7)
    t = MON - 3 * 86400 + 9 * 3600
    for i in range(6):
        obs.append(mk_obs(i, t + i * 7200, 1800, round(rng.uniform(-1.1, 2.5), 4)))
    t = MON + 8 * 3600
    for i in range(24):
        r = round(rng.choice([-1.03, -1.02, 0.95, 2.1, -0.01, 3.0]) + rng.uniform(-0.01, 0.01), 4)
        good = r > 0
        obs.append(mk_obs(6 + i, t + (i // 3) * 86400 + (i % 3) * 5400 + rng.randint(0, 59),
                          rng.choice([600, 3600, 6000]), r, mae_r=round(-rng.uniform(0, 1.0), 4),
                          risk_dist=round(rng.uniform(1.5, 4.0), 4),
                          active_take=1 if (good or rng.random() < 0.3) else 0, active_ver=3, active_pred=0.1 if good else -0.1,
                          frozen_take=1 if rng.random() < 0.7 else 0, frozen_ver=2, frozen_pred=0.05,
                          direction=rng.choice([1, -1])))
    return obs


class SelectivityTests(unittest.TestCase):
    """Criterion (e): variant vs. random filters of the same size, through the same portfolio sim."""

    def make(self, n=300, seed=3):
        rng = np.random.default_rng(seed)
        entry = np.arange(n, dtype=np.int64) * 3_600_000 + 1_700_000_000_000   # one signal per hour
        exitm = entry + 600_000                                               # closes before the next one
        r = rng.normal(-0.1, 1.0, n)
        df = pd.DataFrame({"entry_msc": entry, "exit_msc": exitm, "net_r": r, "mae_r": np.minimum(r, 0.0) - 0.1})
        params = gr.SimParams(risk_percent=0.25, max_trades_per_day=99, max_daily_loss_pct=99.0,
                              max_weekly_loss_pct=99.0)
        return df, r, params

    def test_perfect_selector_passes(self):
        df, r, p = self.make()
        take = (r > 0.5).astype(np.int64)
        res = gr.random_filter_test(df, take, p, n_rand=300)
        self.assertTrue(res["applicable"])
        self.assertEqual(res["n_take"], int(take.sum()))
        self.assertLessEqual(res["p"], 0.01)
        self.assertGreater(res["rps_var"], res["rand_q95"])

    def test_random_selector_fails(self):
        df, r, p = self.make()
        take = np.zeros(len(r), dtype=np.int64)
        take[::3] = 1                                   # unrelated to the outcome
        res = gr.random_filter_test(df, take, p, n_rand=400)
        self.assertGreater(res["p"], 0.05)

    def test_abstention_artifact_fails_e_but_passes_a(self):
        # base strategy loses (mean -0.1R); filters taking 10% of the signals at random "improve"
        # R/signal by abstention. (a) is met for most of them, (e) only by chance (~5%).
        df, r, p = self.make(n=400, seed=11)
        base = gr.simulate(df, np.ones(len(r), dtype=np.int64), p).rps
        rng = np.random.default_rng(99)
        a_met = e_met = 0
        for _ in range(20):
            take = np.zeros(len(r), dtype=np.int64)
            take[rng.choice(len(r), 40, replace=False)] = 1
            var = gr.simulate(df, take, p).rps
            a_met += int(var - base >= gr.CRIT_MIN_IMPROVE_R)
            e_met += int(gr.random_filter_test(df, take, p, n_rand=200)["p"] <= gr.CRIT_SEL_ALPHA)
        self.assertGreaterEqual(a_met, 12)
        self.assertLessEqual(e_met, 3)

    def test_take_all_or_none_not_applicable(self):
        df, r, p = self.make(n=50)
        for take in (np.ones(50, dtype=np.int64), np.zeros(50, dtype=np.int64)):
            res = gr.random_filter_test(df, take, p, n_rand=10)
            self.assertFalse(res["applicable"])
            self.assertTrue(np.isnan(res["p"]))

    def test_deterministic(self):
        df, r, p = self.make(n=120)
        take = (r > 0).astype(np.int64)
        a = gr.random_filter_test(df, take, p, n_rand=50)
        b = gr.random_filter_test(df, take, p, n_rand=50)
        self.assertEqual(a["p"], b["p"])
        self.assertEqual(a["rand_mean"], b["rand_mean"])

    def test_trading_recommendation(self):
        rps = {"BASELINE": -0.1, "ADAPTIVE": 0.05, "FROZEN": 0.02}
        rc = {"BASELINE": -0.12, "ADAPTIVE": 0.03, "FROZEN": -0.01}
        r = gr.trading_recommendation([], rps, rc)
        self.assertEqual(r["default_variant"], "BASELINE")
        self.assertFalse(r["profitable"])
        r = gr.trading_recommendation(["ADAPTIVE", "FROZEN"], rps, rc)
        self.assertEqual(r["default_variant"], "ADAPTIVE")
        self.assertTrue(r["profitable"])
        r = gr.trading_recommendation(["FROZEN"], rps, rc)
        self.assertFalse(r["profitable"])                        # negative with +0.10 cost


class RoundingBoundTests(unittest.TestCase):
    def test_skipped_winner_loser_split_counts_break_even_exits_as_rounding(self):
        # skipped signals whose net R prints as 0.0000 may be winners in the EA (+1e-12)
        obs = pd.DataFrame({"net_r": [0.0, 0.00004, -0.00004, 0.5, -1.0, 0.0],
                            "risk_dist": [2.0] * 6})
        take = np.array([0, 0, 0, 0, 0, 1])
        res = gr.SimResult()
        b = gr._rounding_bound("count_wl", res, obs, take, 0.0, gr.SimParams(), 10000.0, 2)
        self.assertEqual(b, 3.0)          # the taken 0.0 and the clear winner/loser do not count
        self.assertEqual(gr._rounding_bound("count", res, obs, take, 0.0, gr.SimParams(), 10000.0, 2), 0.0)


class ParsingTests(unittest.TestCase):

    def setUp(self):
        self.tmp = tempfile.mkdtemp()

    def tearDown(self):
        shutil.rmtree(self.tmp)

    def test_line_endings_truncated_line_and_repeated_header(self):
        p = os.path.join(self.tmp, "x.csv")
        with open(p, "wb") as fh:
            fh.write(b"a,b,c\r\r\n1,2,3\r\r\na,b,c\r\n4,5,6\r\n7,8")
        w = []
        df = gr.read_csv_journal(p, ["a", "b", "c"], w)
        self.assertEqual(df["a"].tolist(), [1, 4])
        self.assertEqual(len(w), 1)

    def test_utf16_bom(self):
        p = os.path.join(self.tmp, "u.csv")
        with open(p, "wb") as fh:
            fh.write("key,value\r\nInpRiskPercent,0.5000\r\n".encode("utf-16"))
        self.assertEqual(gr.read_run_info(p)["InpRiskPercent"], "0.5000")

    def test_empty_and_missing_files(self):
        self.assertTrue(gr.read_csv_journal(os.path.join(self.tmp, "none.csv")).empty)
        p = os.path.join(self.tmp, "e.csv")
        open(p, "w").close()
        self.assertTrue(gr.read_csv_journal(p).empty)

    def test_run_info_and_values_with_semicolons(self):
        p = os.path.join(self.tmp, "run_info.csv")
        with open(p, "w", newline="") as fh:
            fh.write("key,value\r\nfeature_names,range_atr;break_atr\r\nInpRunTag,GML_1\r\n")
        info = gr.read_run_info(p)
        self.assertEqual(info["feature_names"], "range_atr;break_atr")
        self.assertEqual(info["InpRunTag"], "GML_1")

    def test_summary_data_block(self):
        p = os.path.join(self.tmp, "summary.txt")
        with open(p, "w", newline="") as fh:
            fh.write("Kopf\r\nBASIS   Signale 3\r\n\r\n[data]\r\nrun_tag=X\r\nBASELINE.total_r=1.500000\r\n")
        data, txt = gr.read_summary(p)
        self.assertEqual(data["BASELINE.total_r"], "1.500000")
        self.assertIn("Kopf", txt)
        write_file(p, "kein Datenblock\n")
        self.assertIsNone(gr.read_summary(p)[0])

    def test_time_parsing(self):
        self.assertEqual(gr.parse_time("2024.01.01 00:00"), 1704067200)
        self.assertEqual(gr.parse_time("2024.01.01"), 1704067200)
        self.assertEqual(gr.parse_time("2024-01-01 00:00:00"), 1704067200)
        self.assertEqual(gr.parse_time("1704067200"), 1704067200)
        self.assertEqual(gr.fmt_time(1704067200 + 3600 + 300), "2024.01.01 01:05")
        self.assertEqual(gr.fmt_time(0), "-")
        with self.assertRaises(ValueError):
            gr.parse_time("01/01/2024")

    def test_account_report_tolerant(self):
        p = os.path.join(self.tmp, "account_report.json")
        with open(p, "w") as fh:
            json.dump({"account": {"initial_deposit": 10000, "final_balance": 10500.5, "net_profit": 500.5},
                       "stats": {"max_equity_dd_pct": 3.2, "profit_factor": 1.4},
                       "trades": [{"p": 1}, {"p": 2}]}, fh)
        a = gr.read_account_report(p)
        self.assertEqual(a["initial_deposit"], 10000.0)
        self.assertEqual(a["net_profit"], 500.5)
        self.assertEqual(a["max_equity_dd_pct"], 3.2)
        self.assertEqual(a["trades"], 2.0)
        with open(p, "w") as fh:
            fh.write("{kaputt")
        self.assertIn("_error", gr.read_account_report(p))

    def test_observations_dedup_sort_and_invalid_rows(self):
        obs = [mk_obs(1, MON + 7200, 60, 1.0), mk_obs(0, MON + 3600, 60, -1.0), mk_obs(1, MON + 7200, 60, 1.0)]
        d = write_run(self.tmp, "r", obs)
        with open(os.path.join(d, "observations.csv"), "a", newline="") as fh:
            fh.write("123,0,1,0,abc,0,0,0,0,1,0,0,0,0,X,0,0,0,0,0,0,0,1,0,0,1,0,0" + ",0" * 11 + "\r\n")
        run = gr.load_run(d)
        self.assertEqual(len(run.obs), 2)
        self.assertEqual(run.obs["entry_ts"].tolist(), [MON + 3600, MON + 7200])
        self.assertTrue(any("doppelte" in w for w in run.warnings))
        self.assertTrue(any("ungültigen" in w for w in run.warnings))
        self.assertEqual(run.obs["entry_msc"].tolist(), [(MON + 3600) * 1000, (MON + 7200) * 1000])
        self.assertFalse(run.msc_exact)

    def test_discover_runs_parent_and_glob(self):
        a = write_run(self.tmp, "GML_A_TR_BASE_1", [mk_obs(0, MON + 3600, 60, 1.0)])
        b = write_run(self.tmp, "GML_A_TR_ADAPT_2", [mk_obs(0, MON + 3600, 60, 1.0)])
        os.makedirs(os.path.join(self.tmp, "other"))
        w = []
        self.assertEqual(sorted(gr.discover_runs([self.tmp], w)), sorted([a, b]))
        self.assertEqual(gr.discover_runs([os.path.join(self.tmp, "GML_A_TR_B*")], w), [a])
        self.assertEqual(sorted(gr.discover_runs([a, a, b], w)), sorted([a, b]))
        w = []
        self.assertEqual(gr.discover_runs([os.path.join(self.tmp, "nix*")], w), [])
        self.assertTrue(w)


    def test_mt5sim_layout_sandbox_copy_and_account_report(self):
        """mt5sim backtest --out OUT: OUT/account_report.json, journals in OUT/sim/common/Files/GML_Reports/<run>
        and an identical sandbox copy in OUT/sim/agent/MQL5/Files/GMLT/<tag>_<nonce>."""
        out = os.path.join(self.tmp, "mt5sim_out")
        obs = [mk_obs(0, MON + 3600, 60, 1.0), mk_obs(1, MON + 7200, 60, -1.0)]
        info = {"nonce": "ABC123", "start_time": "2024.01.01 00:00:00", "symbol": "XAUUSD.r"}
        summ = "x\n[data]\nontester_return=0.000000\ntester.profit=12.50\ntester.trades=2\ntester.equity_dd=3.00\n"
        rep = write_run(os.path.join(out, "sim", "common", "Files", "GML_Reports"), "T1_TR_ADAPT_ABC123", obs,
                        info=info, summary=summ)
        sandbox = write_run(os.path.join(out, "sim", "agent", "MQL5", "Files", "GMLT"), "T1_ABC123", obs,
                            info=info, summary=summ)
        acc = {"mode": "backtest", "symbol": "XAUUSD.r", "from": "2024.01.01 00:00:00", "deposit": 10000.0,
               "net_profit": 12.5, "trades": 2, "profit_factor": 1.5, "max_equity_dd_money": 3.0,
               "max_equity_dd_pct": 0.03, "on_tester": 0.0, "by_magic": {"5260517": {"trades": 2, "net": 12.5}}}
        with open(os.path.join(out, "account_report.json"), "w") as fh:
            json.dump(acc, fh)
        w = []
        self.assertEqual(gr.discover_runs([out], w), [rep])
        self.assertTrue(any("doppelt" in x and sandbox in x for x in w))
        # a second run with another nonce is kept
        other = write_run(os.path.join(out, "sim", "common", "Files", "GML_Reports"), "T1_TR_BASE_DEF456", obs,
                          variant="BASE", info=dict(info, nonce="DEF456"))
        self.assertEqual(sorted(gr.discover_runs([out], [])), sorted([rep, other]))
        run = gr.load_run(rep)
        self.assertIsNotNone(run.account)
        self.assertEqual(run.account["max_equity_dd_money"], 3.0)
        self.assertEqual(run.account["trades"], 2.0)
        self.assertEqual(run.account["on_tester"], 0.0)
        self.assertEqual(run.account["_symbol"], "XAUUSD.r")
        rn = gr.real_numbers(run)
        self.assertTrue(rn["tester_vs_account"])
        self.assertTrue(all(c["ok"] for c in rn["tester_vs_account"]))
        # the run with a different nonce/start does not match the report trades -> not attached
        run2 = gr.load_run(other)
        self.assertIsNotNone(run2.account)  # same symbol/start, no summary -> 2 checks pass
        acc["from"] = "2023.06.01 00:00:00"
        with open(os.path.join(out, "account_report.json"), "w") as fh:
            json.dump(acc, fh)
        run3 = gr.load_run(rep)
        self.assertIsNone(run3.account)
        self.assertTrue(any("passt nicht" in x for x in run3.warnings))

    def test_tester_vs_account_flags_difference(self):
        c = gr.tester_vs_account({"profit": 10.0, "trades": 3.0}, {"net_profit": 10.0, "trades": 4.0})
        self.assertEqual([x["ok"] for x in c], [True, False])


class ModelAndFillTests(unittest.TestCase):

    def test_model_stats(self):
        import pandas as pd
        h = MON + 10 * 86400
        m = pd.DataFrame([
            {"attempt_ts": h - 500, "version": 1, "accepted": 0, "reason": "N_VAL 50 < 80"},
            {"attempt_ts": h - 400, "version": 2, "accepted": 1, "reason": "ACCEPTED", "rps_cand": 0.1},
            {"attempt_ts": h, "version": 3, "accepted": 0, "reason": "RPS_VS_BASE 0.0100 < 0.0200 + 0.0200"},
            {"attempt_ts": h + 50, "version": 4, "accepted": 0, "reason": "RPS_VS_INC 0.03 < 0.04 + 0.02"},
            {"attempt_ts": h + 90, "version": 5, "accepted": 1, "reason": "ACCEPTED"},
        ])
        s = gr.model_stats(m, h)
        self.assertEqual((s["attempts"], s["accepted"]), (5, 2))
        self.assertEqual((s["holdout_attempts"], s["holdout_accepted"]), (3, 1))
        self.assertEqual(s["reasons"], {"N_VAL": 1, "RPS_VS_BASE": 1, "RPS_VS_INC": 1})
        self.assertEqual(s["holdout_reasons"], {"RPS_VS_BASE": 1, "RPS_VS_INC": 1})
        self.assertEqual([a["version"] for a in s["accepted_models"]], [2, 5])
        self.assertEqual([a["in_holdout"] for a in s["accepted_models"]], [False, True])
        s0 = gr.model_stats(m, 0)                       # no holdout -> holdout counts 0 (EA convention)
        self.assertEqual((s0["holdout_attempts"], s0["holdout_accepted"]), (0, 0))
        self.assertFalse(gr.model_stats(pd.DataFrame(), h)["available"])

    def test_fill_deviation(self):
        import pandas as pd
        ex = pd.DataFrame([
            {"obs_id": 11, "dir": 1, "entry_req": 2000.00, "entry_fill": 2000.02, "exit_fill": 2003.00,
             "real_r": 1.4, "virtual_r": 1.5, "diff_r": -0.1, "net_money": 140.0, "close_reason": "SL",
             "reconstructed": 0, "commission": -7.0},
            {"obs_id": 22, "dir": -1, "entry_req": 2010.00, "entry_fill": 2009.95, "exit_fill": 2012.00,
             "real_r": -1.05, "virtual_r": -1.0, "diff_r": -0.05, "net_money": -105.0, "close_reason": "SL",
             "reconstructed": 1, "commission": -7.0},
            {"obs_id": 33, "dir": 1, "entry_req": 2000.0, "entry_fill": 2000.0, "exit_fill": 2001.0,
             "real_r": 0.5, "virtual_r": float("nan"), "diff_r": float("nan"), "net_money": 50.0,
             "close_reason": "EXPERT", "reconstructed": 0, "commission": -7.0},
        ])
        obs = pd.DataFrame([{"id": 11, "entry": 2000.05, "exit_price": 2002.95},
                            {"id": 22, "entry": 2009.90, "exit_price": 2012.05}])
        f = gr.fill_deviation(ex, obs)
        self.assertEqual(f["n"], 3)
        self.assertEqual(f["n_linked"], 2)
        self.assertAlmostEqual(f["diff_r"]["mean"], -0.075)
        self.assertAlmostEqual(f["share_abs_diff_gt_0_10"], 0.0)
        # long: virtual 2000.05 vs real 2000.02 -> real better by 0.03 ; short: virtual 2009.90 vs 2009.95 -> +0.05
        self.assertAlmostEqual(f["entry_vs_virtual_price"]["mean"], 0.04)
        # exit long: 2003.00 vs 2002.95 -> +0.05 ; short: 2012.00 vs 2012.05 -> +0.05
        self.assertAlmostEqual(f["exit_vs_virtual_price"]["mean"], 0.05)
        # vs. requested price: long filled 0.02 higher (worse), short filled 0.05 lower (worse)
        self.assertAlmostEqual(f["entry_vs_request_price"]["mean"], (-0.02 - 0.05 + 0.0) / 3)
        self.assertAlmostEqual(f["net_money_sum"], 85.0)
        self.assertAlmostEqual(f["profit_factor_money"], 190.0 / 105.0)
        self.assertEqual(f["close_reasons"], {"EXPERT": 1, "SL": 2})
        self.assertEqual(f["reconstructed"], 1)
        self.assertEqual(gr.fill_deviation(pd.DataFrame(), obs), {"n": 0})

    def test_decision_stats(self):
        import pandas as pd
        s = pd.DataFrame([{"ts": MON - 10, "status": "VALID", "reason": "NOT_TRADING_PERIOD"},
                          {"ts": MON + 10, "status": "VALID", "reason": "EXECUTED"},
                          {"ts": MON + 20, "status": "VALID", "reason": "MODEL_SKIP"},
                          {"ts": MON + 30, "status": "INVALID_SPREAD", "reason": "SPREAD"},
                          {"ts": MON + 40, "status": "VALID", "reason": "EXECUTED"}])
        d = gr.decision_stats(s, MON)
        self.assertEqual(d["n"], 4)
        self.assertEqual(d["valid"], {"EXECUTED": 2, "MODEL_SKIP": 1})
        self.assertEqual(d["invalid"], {"INVALID_SPREAD": 1})


class EndToEndTests(unittest.TestCase):

    def setUp(self):
        self.tmp = tempfile.mkdtemp()
        self.base = os.path.join(self.tmp, "GML_Reports")
        os.makedirs(self.base)
        self.obs = scenario_obs()
        self.models = [{"attempt_ts": MON - 86400, "version": 1, "n_total": 300, "accepted": 0,
                        "reason": "TRADES_CAND 3 < 20"},
                       {"attempt_ts": MON - 3600, "version": 2, "n_total": 400, "accepted": 1, "reason": "ACCEPTED",
                        "rps_cand": 0.05, "rps_base": 0.01},
                       {"attempt_ts": MON + 86400, "version": 3, "n_total": 500, "accepted": 1, "reason": "ACCEPTED"},
                       {"attempt_ts": MON + 2 * 86400, "version": 4, "n_total": 600, "accepted": 0,
                        "reason": "DD_VS_BASE 9.00 > 1.00*5.00 + 2.00"}]
        ms_ = {"attempts": 4, "accepted": 2, "holdout_attempts": 2, "holdout_accepted": 1}
        self.runs = []
        for tag in ("BASE", "FROZEN", "ADAPT"):
            summ = ea_summary_text(self.obs, MON, tag, models=ms_)
            self.runs.append(write_run(self.base, "T1_TR_%s_abc%s" % (tag, tag[0]), self.obs, variant=tag,
                                       holdout=MON, models=self.models, summary=summ,
                                       execs=[{"obs_id": self.obs[7]["id"], "ticket": 5, "dir": 1, "lots": 0.1,
                                               "entry_req": 2007.0, "entry_fill": 2007.01, "exit_fill": 2009.0,
                                               "net_money": 25.0, "real_r": 1.0, "virtual_r": 1.02, "diff_r": -0.02,
                                               "close_reason": "SL"}],
                                       signals=[{"ts": MON + 100, "time": "2024.01.01 00:01:40", "dir": "LONG",
                                                 "status": "VALID", "reason": "EXECUTED"},
                                                {"ts": MON + 200, "time": "x", "dir": "LONG", "status": "VALID",
                                                 "reason": "MODEL_SKIP"}]))
        # FT run (single) and a TR cost-stress run with different observations
        ft_obs = [dict(o, net_r=round(o["net_r"] * 0.8, 4)) for o in self.obs]
        self.runs.append(write_run(self.base, "T1_FT_ADAPT_x", ft_obs, variant="ADAPT", exit_mode="FT", holdout=MON,
                                   summary=ea_summary_text(ft_obs, MON, "ADAPT", "FT")))
        st_obs = [dict(o, net_r=round(o["net_r"] - 0.1, 4), cost_dist=0.19) for o in self.obs]
        self.runs.append(write_run(self.base, "T1S_TR_BASE_y", st_obs, variant="BASE", holdout=MON,
                                   info={"InpCommissionPerLot": "14.0000", "InpSlippagePrice": "0.1500"}))

    def tearDown(self):
        shutil.rmtree(self.tmp)

    def run_main(self, *extra):
        out = os.path.join(self.tmp, "rep", "report.md")
        js = os.path.join(self.tmp, "rep", "report.json")
        buf = io.StringIO()
        with redirect_stdout(buf), redirect_stderr(io.StringIO()):
            code = gr.main(["--runs", self.base, "--out", out, "--json", js] + list(extra))
        md = read_file(out) if os.path.exists(out) else ""
        jd = json.loads(read_file(js)) if os.path.exists(js) else {}
        return code, md, jd, buf.getvalue()

    def test_full_pipeline(self):
        code, md, jd, stdout = self.run_main()
        self.assertEqual(code, 0)
        self.assertEqual(len(jd["runs"]), 5)
        labels = [g["label"] for g in jd["groups"]]
        self.assertEqual(len(jd["groups"]), 3)
        tr_main = [g for g in jd["groups"] if g["exit_mode"] == "TR" and g["primary"]][0]
        self.assertEqual(len(tr_main["runs"]), 3)
        stress = [g for g in jd["groups"] if g["exit_mode"] == "TR" and not g["primary"]][0]
        self.assertTrue(stress["is_cost_stress"])
        self.assertIn("Kostenstress", stress["label"])
        self.assertEqual(set(jd["verdicts"].keys()), {"TR", "FT"})
        self.assertEqual(tr_main["n_holdout_signals"], 24)
        # hand check: BASELINE total R = sum of traded net_r recomputed with the independent reference
        ho = sorted([o for o in self.obs if o["entry_ts"] >= MON], key=lambda o: (o["entry_ts"], o["id"]))
        rows = [(o["entry_ts"] * 1000, o["exit_ts"] * 1000, o["net_r"], o["mae_r"], 1) for o in ho]
        ref = reference_sim(rows, P)
        self.assertAlmostEqual(tr_main["variants"]["BASELINE"]["total_r"], ref["total_r"], places=9)
        self.assertEqual(tr_main["variants"]["BASELINE"]["trades"], ref["trades"])
        # summary.txt built with the EA's printf formats -> no real discrepancy
        self.assertEqual(jd["crosscheck_real_discrepancies"], 0)
        for cc in tr_main["crosscheck"]:
            self.assertTrue(cc["available"])
            self.assertGreater(len(cc["rows"]), 60)
        # consistency of the three identical runs
        self.assertTrue(all(c["identical"] for c in tr_main["consistency"]))
        # models within holdout and overall
        self.assertEqual((tr_main["models"]["attempts"], tr_main["models"]["accepted"]), (4, 2))
        self.assertEqual((tr_main["models"]["holdout_attempts"], tr_main["models"]["holdout_accepted"]), (2, 1))
        # markdown: criteria come BEFORE the verdict and before any number table
        i_crit = md.index("## 1. Vorab festgelegte Bewertungskriterien")
        i_verd = md.index("## 2. Urteil")
        i_first_table = md.index("| ")
        self.assertLess(i_crit, i_verd)
        self.assertLess(i_crit, i_first_table)
        self.assertIn("Basisstrategie", md)
        self.assertIn("Kostensensitivit", md)
        self.assertIn("Kommission x2", md)
        self.assertIn("Top 10", md)
        for lbl in labels:
            self.assertIn(lbl, md)
        self.assertIn("TR:", stdout)

    def test_skipped_lists_top_n_and_pred(self):
        code, md, jd, _ = self.run_main()
        g = [g for g in jd["groups"] if g["exit_mode"] == "TR" and g["primary"]][0]
        a = g["variants"]["ADAPTIVE"]
        ho = [o for o in self.obs if o["entry_ts"] >= MON]
        sk = [o for o in ho if o["active_take"] == 0]
        self.assertEqual(a["skipped"], len(sk))
        self.assertEqual(a["skip_win"], sum(1 for o in sk if o["net_r"] > 0))
        self.assertAlmostEqual(a["skip_win_r"] + a["skip_loss_r"], sum(o["net_r"] for o in sk), places=9)
        w = a["skipped_top"]["winners"]
        self.assertLessEqual(len(w), 10)
        self.assertEqual([x["net_r"] for x in w], sorted([x["net_r"] for x in w], reverse=True))
        for x in w + a["skipped_top"]["losers"]:
            self.assertIn(x["pred"], (0.1, -0.1))

    def test_crosscheck_flags_wrong_summary_value_and_strict(self):
        p = os.path.join(self.runs[2], "summary.txt")
        txt = read_file(p)
        txt = re.sub(r"ADAPTIVE\.total_r=([-0-9.]+)", lambda m: "ADAPTIVE.total_r=%.6f" % (float(m.group(1)) + 0.5), txt)
        txt = re.sub(r"BASELINE\.trades=(\d+)", lambda m: "BASELINE.trades=%d" % (int(m.group(1)) + 1), txt)
        write_file(p, txt)
        code, md, jd, _ = self.run_main()
        self.assertEqual(code, 0)
        self.assertEqual(jd["crosscheck_real_discrepancies"], 2)
        self.assertIn("ABWEICHUNG", md)
        code, _, _, _ = self.run_main("--strict")
        self.assertEqual(code, 3)

    def test_crosscheck_rounding_classification(self):
        # a difference of 3e-5 R in total_r is explainable by the 4-decimal CSV precision
        p = os.path.join(self.runs[0], "summary.txt")
        txt = read_file(p)
        txt = re.sub(r"BASELINE\.total_r=([-0-9.]+)", lambda m: "BASELINE.total_r=%.6f" % (float(m.group(1)) + 3e-5), txt)
        write_file(p, txt)
        code, md, jd, _ = self.run_main()
        self.assertEqual(jd["crosscheck_real_discrepancies"], 0)
        self.assertGreaterEqual(jd["crosscheck_flagged"], 1)
        g = [g for g in jd["groups"] if g["exit_mode"] == "TR" and g["primary"]][0]
        row = [r for cc in g["crosscheck"] for r in cc["rows"] if r["key"] == "BASELINE.total_r" and r["status"] != "OK"]
        self.assertEqual(len(row), 1)
        self.assertEqual(row[0]["status"], "RUNDUNG")

    def test_holdout_override(self):
        later = MON + 3 * 86400
        code, md, jd, _ = self.run_main("--holdout-start", gr.fmt_time(later))
        self.assertEqual(code, 0)
        g = [g for g in jd["groups"] if g["exit_mode"] == "TR" and g["primary"]][0]
        self.assertEqual(g["holdout_start"], later)
        self.assertEqual(g["n_holdout_signals"], sum(1 for o in self.obs if o["entry_ts"] >= later))
        self.assertTrue(g["holdout_overridden"])
        # cross-check still uses the EA's own holdout -> no discrepancy
        self.assertEqual(jd["crosscheck_real_discrepancies"], 0)
        code, _, _, _ = self.run_main("--holdout-start", "kaputt")
        self.assertEqual(code, 2)

    def test_ambiguous_same_cost_scenarios_warn(self):
        other = [dict(o, net_r=-1.0) for o in self.obs[:5]]
        write_run(self.base, "T2_TR_ADAPT_z", other, variant="ADAPT", holdout=MON, info={"InpRangeBars": "10"})
        code, md, jd, _ = self.run_main()
        self.assertEqual(code, 0)
        tr = [g for g in jd["groups"] if g["exit_mode"] == "TR" and not g["is_cost_stress"]]
        self.assertEqual(len(tr), 2)
        prim = [g for g in tr if g["primary"]][0]
        self.assertEqual(len(prim["runs"]), 3)
        self.assertTrue(any("mehrere Szenarien mit gleichen Kosten" in w for w in jd["warnings"]))
        self.assertIn("Zusatzszenario", md)
        # same inputs, other test period (tester start date) -> separate scenario as well
        shutil.rmtree(os.path.join(self.base, "T2_TR_ADAPT_z"))
        write_run(self.base, "T3_TR_ADAPT_p", other, variant="ADAPT", holdout=MON,
                  info={"start_time": "2023.01.02 00:00:00"})
        code, md, jd, _ = self.run_main()
        tr = [g for g in jd["groups"] if g["exit_mode"] == "TR" and not g["is_cost_stress"]]
        self.assertEqual(len(tr), 2)
        self.assertTrue(any("mehrere Szenarien mit gleichen Kosten" in w for w in jd["warnings"]))

    def test_no_runs(self):
        with redirect_stdout(io.StringIO()), redirect_stderr(io.StringIO()):
            code = gr.main(["--runs", os.path.join(self.tmp, "leer*"), "--out", os.path.join(self.tmp, "x.md")])
        self.assertEqual(code, 2)

    def test_verdict_end_to_end_robust_advantage(self):
        """Planted edge: ADAPTIVE skips exactly the losers -> all four criteria hold."""
        base = os.path.join(self.tmp, "edge")
        obs = []
        rng = random.Random(3)
        for i in range(400):
            win = rng.random() < 0.45
            r = round(rng.uniform(0.8, 2.5) if win else rng.uniform(-1.05, -0.95), 4)
            day = i // 2
            obs.append(mk_obs(i, MON + day * 86400 + (i % 2) * 7200 + 3600, 1800, r, risk_dist=3.0,
                              active_take=1 if win else 0, active_ver=1, active_pred=0.2 if win else -0.2,
                              frozen_take=1, frozen_ver=0, mae_r=-0.3))
        write_run(base, "E_TR_ADAPT_1", obs, variant="ADAPT", holdout=MON)
        rep = gr.analyze(gr.discover_runs([base], []))
        v = rep["verdicts"]["TR"]
        self.assertTrue(v["robust_advantage"])
        self.assertEqual(v["passing_variants"], ["ADAPTIVE"])
        g = rep["groups"][0]
        self.assertFalse(g["criteria"]["FROZEN"]["passed"])          # FROZEN == BASELINE (no model)
        self.assertIn("note", g["variants"]["FROZEN"])
        md = gr.build_markdown(rep)
        self.assertIn("robuster Vorteil des Lernens nachgewiesen", md)

    def test_verdict_end_to_end_no_advantage(self):
        base = os.path.join(self.tmp, "null")
        obs = []
        rng = random.Random(4)
        for i in range(300):
            r = round(rng.choice([-1.02, 1.95]), 4)
            obs.append(mk_obs(i, MON + (i // 2) * 86400 + (i % 2) * 7200 + 3600, 1800, r, risk_dist=3.0,
                              active_take=1 if rng.random() < 0.5 else 0, active_ver=1, frozen_take=1))
        write_run(base, "N_TR_ADAPT_1", obs, variant="ADAPT", holdout=MON)
        rep = gr.analyze(gr.discover_runs([base], []))
        self.assertFalse(rep["verdicts"]["TR"]["robust_advantage"])
        self.assertFalse(rep["any_robust_advantage"])
        md = gr.build_markdown(rep)
        self.assertIn("kein robuster Vorteil", md)
        self.assertIn("Basisstrategie (BASELINE) bleibt die Standardeinstellung", md)


class EaCompatibilityTests(unittest.TestCase):
    """The parser must match what the EA actually writes (headers, summary keys, run_info keys)."""

    @classmethod
    def setUpClass(cls):
        if not os.path.isfile(EA_PATH):
            raise unittest.SkipTest("EA source not found")
        cls.src = read_file(EA_PATH, "ascii")

    def header(self, fn):
        m = re.search(r"string %s\(\)\s*\{\s*return \"([^\"]+)\"( \+ GML_FeatHeader\(\))?;" % fn, self.src)
        self.assertIsNotNone(m, fn)
        cols = m.group(1).split(",")
        if m.group(2):
            cols += ["f%d" % j for j in range(11)]
        return cols

    def test_journal_headers(self):
        obs = self.header("GML_HdrObservations")
        self.assertEqual(",".join(obs), OBS_HEADER)
        for c in gr.OBS_REQUIRED:
            self.assertIn(c, obs)
        self.assertEqual(",".join(self.header("GML_HdrExecutions")), EXEC_HEADER)
        self.assertEqual(",".join(self.header("GML_HdrModels")), MODELS_HEADER)
        self.assertEqual(",".join(self.header("GML_HdrSignals")), SIGNALS_HEADER)
        for c in gr.EXEC_NUMERIC:
            self.assertIn(c, EXEC_HEADER.split(","))
        for c in gr.MODEL_NUMERIC:
            self.assertIn(c, MODELS_HEADER.split(","))

    def test_summary_keys_written_by_ea(self):
        for suffix, _attr, _kind, _dec in gr.SUMMARY_FIELDS:
            self.assertIn("%s." + suffix + "=", self.src, suffix)
        for k in ("holdout_start=", "holdout_signals=", "tester.initial_deposit=", "holdout_attempts=",
                  "total_accepted=", "frozen_version=", "ontester_return=", "cost1=", "cost2=",
                  "cost1_total_r=", "cost2_rps="):
            self.assertIn(k, self.src, k)
        self.assertIn('"\\r\\n[data]\\r\\n"', self.src)

    def test_run_info_keys_written_by_ea(self):
        for k in ("InpRiskPercent", "InpMaxTradesPerDay", "InpMaxDailyLossPct", "InpMaxWeeklyLossPct",
                  "InpSlippagePrice", "InpCommissionPerLot", "InpReportExtraCost1", "InpReportExtraCost2",
                  "InpHoldoutStart", "InpExitMode", "InpVariant", "InpRunTag", "symbol", "digits",
                  "equity_at_start", "tester"):
            self.assertIn('GML_KV(h, "%s"' % k, self.src, k)

    def test_tags(self):
        for tag in ('return "BASE";', 'return "FROZEN";', 'return "ADAPT";', 'return "TR";', 'return "FT";'):
            self.assertIn(tag, self.src)


# ----------------------------------------------------------------------------------------------
# tester/ configuration files
# ----------------------------------------------------------------------------------------------
def ea_inputs():
    src = read_file(EA_PATH, "ascii")
    out = {}
    for m in re.finditer(r"^input\s+(\w+)\s+(\w+)\s*=\s*([^;]+);", src, re.M):
        out[m.group(2)] = (m.group(1), m.group(3).strip())
    return out


def read_set(path):
    vals = {}
    with open(path, "rb") as fh:
        raw = fh.read()
    raw.decode("ascii")      # raises if not ASCII
    for ln in raw.decode("ascii").splitlines():
        if not ln.strip() or ln.lstrip().startswith(";"):
            continue
        k, v = ln.split("=", 1)
        vals[k.strip()] = v.strip()
    return vals


SET_RUNS = {
    "GML_TR_BASELINE": ("0", "0", False), "GML_TR_FROZEN": ("0", "1", False), "GML_TR_ADAPTIVE": ("0", "2", False),
    "GML_FT_BASELINE": ("1", "0", False), "GML_FT_FROZEN": ("1", "1", False), "GML_FT_ADAPTIVE": ("1", "2", False),
    "GML_TR_BASELINE_STRESS": ("0", "0", True), "GML_TR_ADAPTIVE_STRESS": ("0", "2", True),
    "GML_FT_BASELINE_STRESS": ("1", "0", True), "GML_FT_ADAPTIVE_STRESS": ("1", "2", True),
}


def ps_code_chars(txt):
    """Yield (pos, char) of PowerShell code outside comments and string literals.

    Handles <# #> block comments, # line comments, '...' strings ('' escape) and "..." strings
    (backtick escape, $( ) sub-expressions are treated as part of the string)."""
    i = 0
    n = len(txt)
    while i < n:
        c = txt[i]
        if txt.startswith("<#", i):
            j = txt.find("#>", i + 2)
            i = n if j < 0 else j + 2
            continue
        if c == "#":
            j = txt.find("\n", i)
            i = n if j < 0 else j
            continue
        if c == "'":
            i += 1
            while i < n:
                if txt[i] == "'":
                    if i + 1 < n and txt[i + 1] == "'":
                        i += 2
                        continue
                    break
                i += 1
            i += 1
            continue
        if c == '"':
            i += 1
            depth = 0
            while i < n:
                ch = txt[i]
                if ch == "`":
                    i += 2
                    continue
                if ch == "$" and i + 1 < n and txt[i + 1] == "(":
                    depth += 1
                    i += 2
                    continue
                if ch == ")" and depth > 0:
                    depth -= 1
                    i += 1
                    continue
                if ch == '"' and depth == 0:
                    break
                i += 1
            i += 1
            continue
        yield i, c
        i += 1


class TesterConfigTests(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        if not os.path.isfile(EA_PATH) or not os.path.isdir(TESTER_DIR):
            raise unittest.SkipTest("EA or tester/ missing")
        cls.inputs = ea_inputs()

    def test_ea_inputs_parsed(self):
        self.assertIn("InpHoldoutStart", self.inputs)
        self.assertEqual(self.inputs["InpHoldoutStart"][0], "datetime")
        self.assertGreaterEqual(len(self.inputs), 60)

    def test_set_files_exact_input_names_and_values(self):
        sets_dir = os.path.join(TESTER_DIR, "sets")
        files = sorted(f[:-4] for f in os.listdir(sets_dir) if f.endswith(".set"))
        self.assertEqual(files, sorted(SET_RUNS))
        for name, (exit_mode, variant, stress) in SET_RUNS.items():
            vals = read_set(os.path.join(sets_dir, name + ".set"))
            self.assertEqual(set(vals), set(self.inputs), name)
            for k, v in vals.items():
                typ, default = self.inputs[k]
                if typ == "bool":
                    self.assertIn(v, ("true", "false"), k)
                elif typ in ("int", "long", "datetime", "ENUM_GML_EXIT_MODE", "ENUM_GML_VARIANT"):
                    self.assertRegex(v, r"^-?\d+$", k)
                elif typ == "double":
                    float(v)
                elif typ == "string":
                    self.assertNotIn('"', v, k)
            self.assertEqual(vals["InpExitMode"], exit_mode, name)
            self.assertEqual(vals["InpVariant"], variant, name)
            self.assertEqual(vals["InpTradeOnlyHoldout"], "true", name)
            self.assertEqual(vals["InpHoldoutStart"], "0", name)          # placeholder, set by the script
            self.assertEqual(float(vals["InpCommissionPerLot"]), 14.0 if stress else 7.0, name)
            self.assertEqual(float(vals["InpSlippagePrice"]), 0.15 if stress else 0.05, name)
            self.assertEqual(vals["InpBootstrapDays"], "180", name)        # inactive in the tester anyway
            # every other input keeps the EA default
            for k, (typ, default) in self.inputs.items():
                if k in ("InpExitMode", "InpVariant", "InpTradeOnlyHoldout", "InpHoldoutStart", "InpRunTag",
                         "InpCommissionPerLot", "InpSlippagePrice", "InpShowPanel"):
                    continue
                if typ == "double":
                    self.assertAlmostEqual(float(vals[k]), float(default), msg="%s %s" % (name, k))
                elif typ == "bool":
                    self.assertEqual(vals[k], default, "%s %s" % (name, k))
                elif typ in ("int", "long"):
                    self.assertEqual(int(vals[k]), int(default), "%s %s" % (name, k))
            self.assertEqual(vals["InpShowPanel"], "false", name)

    def test_ini_template(self):
        p = os.path.join(TESTER_DIR, "GML_tester_template.ini")
        txt = read_file(p, "ascii")
        self.assertIn("[Tester]", txt)
        keys = {}
        for ln in txt.splitlines():
            if "=" in ln and not ln.startswith(";"):
                k, v = ln.split("=", 1)
                keys[k.strip()] = v.strip()
        for k, v in (("Period", "M5"), ("Model", "4"), ("Optimization", "0"), ("ForwardMode", "0"),
                     ("Deposit", "10000"), ("Currency", "USD"), ("Leverage", "100"),
                     ("ReplaceReport", "1"), ("ShutdownTerminal", "1"), ("Expert", "{{EXPERT}}"),
                     ("Symbol", "{{SYMBOL}}"), ("FromDate", "{{FROM_DATE}}"), ("ToDate", "{{TO_DATE}}"),
                     ("ExpertParameters", "{{SET_FILE}}"), ("Report", "{{REPORT}}")):
            self.assertEqual(keys.get(k), v, k)

    def test_powershell_script_ascii_and_params(self):
        p = os.path.join(TESTER_DIR, "run_all_tests.ps1")
        txt = read_file(p, "ascii")     # PowerShell 5.1 reads BOM-less scripts as ANSI
        for prm in ("$TerminalPath", "$Symbol", "$EndDate", "$Years"):
            self.assertIn(prm, txt)
        self.assertIn("/config:", txt)
        self.assertIn("GML_Reports", txt)
        self.assertIn("gml_report.py", txt)
        # every referenced set name exists
        for name in SET_RUNS:
            self.assertIn(name, txt)
        # balanced braces / parentheses / brackets outside strings and comments (cheap syntax check)
        stack = []
        pairs = {")": "(", "}": "{", "]": "["}
        for pos, ch in ps_code_chars(txt):
            if ch in "({[":
                stack.append((ch, pos))
            elif ch in ")}]":
                self.assertTrue(stack, "unmatched %s at line %d" % (ch, txt.count("\n", 0, pos) + 1))
                op, opos = stack.pop()
                self.assertEqual(op, pairs[ch], "mismatch %s (line %d) vs %s (line %d)"
                                 % (op, txt.count("\n", 0, opos) + 1, ch, txt.count("\n", 0, pos) + 1))
        self.assertEqual(stack, [], "unclosed: %s" % [(c, txt.count("\n", 0, q) + 1) for c, q in stack])

    def test_readme_present(self):
        txt = read_file(os.path.join(TESTER_DIR, "README_TESTER.md"))
        for s in ("run_all_tests.ps1", "gml_report.py", "GML_Reports", "Suffix", "+0.10", "Bootstrap"):
            self.assertIn(s, txt)


if __name__ == "__main__":
    unittest.main(verbosity=2)
