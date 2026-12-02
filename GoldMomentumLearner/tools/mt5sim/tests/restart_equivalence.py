#!/usr/bin/env python3
"""Restart equivalence regression for GoldMomentumLearner (real EA through mt5sim).

Checks, with the unmodified EA:
  1. live run without restarts  ==  live run with killed restarts, 3 h downtime and a STALE quote at
     OnInit (terminal not yet reconnected): same observations (id, entry, exit, net R, exit reason)
     and the same VALID signals - no signal of the downtime may be lost, no observation may skip
     the downtime ticks (review finding PERS-1).
  2. rule 8 (one entry per breakout, spec 2.3 #8) holds in every run, including a first-install
     bootstrap whose replay is still running while new live bars arrive (findings PERS-6 / LRN-1).
  3. no duplicate observation ids / executions rows.

usage: restart_equivalence.py <mt5sim_GoldMomentumLearner binary> <work dir>
exit code 0 = all checks passed.
"""
import csv
import glob
import os
import subprocess
import sys
from collections import Counter

RANGE_BARS = 12
BAR = 300


def run(binary, out, args):
    cmd = [binary, "live", "--world", "edge", "--seed", "1", "--out", out, "--quiet"] + args
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if p.returncode != 0:
        print(p.stdout[-3000:])
        raise SystemExit("run failed (%d): %s" % (p.returncode, " ".join(cmd)))
    d = glob.glob(os.path.join(out, "sim", "terminal", "MQL5", "Files", "GML", "*", "*", "*", ""))
    if len(d) != 1:
        raise SystemExit("data folder not found in " + out)
    return d[0]


def load(folder):
    obs = []
    with open(os.path.join(folder, "observations.csv"), newline="") as f:
        obs = list(csv.DictReader(f))
    with open(os.path.join(folder, "signals.csv"), newline="") as f:
        sig = list(csv.DictReader(f))
    ex = []
    p = os.path.join(folder, "executions.csv")
    if os.path.exists(p):
        with open(p, newline="") as f:
            ex = list(csv.DictReader(f))
    return obs, sig, ex


FAILS = []


def check(cond, msg):
    print(("PASS " if cond else "FAIL ") + msg)
    if not cond:
        FAILS.append(msg)


def rule8(sig, label):
    """Valid signals of one direction: the oldest range bar of a later signal must open after the
    previous valid signal bar of that direction."""
    valid = [r for r in sig if r["status"] == "VALID"]
    bad = []
    for d in ("LONG", "SHORT"):
        bars = sorted(int(r["obs_id"]) // 10 for r in valid if r["dir"] == d)   # id = signal bar open*10 + dir
        for a, b in zip(bars, bars[1:]):
            oldest_range_bar = b - RANGE_BARS * BAR
            if oldest_range_bar <= a:
                bad.append((d, a, b))
    check(not bad, "%s: rule 8 holds for all %d VALID signals %s" % (label, len(valid), bad[:5]))


def uniq(obs, ex, label):
    c = Counter(r["id"] for r in obs)
    dup = [k for k, v in c.items() if v > 1]
    check(not dup, "%s: no duplicate observation ids (%d)" % (label, len(obs)))
    ce = Counter((r["obs_id"], r["ticket"]) for r in ex)
    dupe = [k for k, v in ce.items() if v > 1]
    check(not dupe, "%s: no duplicate executions rows (%d)" % (label, len(ex)))


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 1
    binary, work = sys.argv[1], sys.argv[2]
    os.makedirs(work, exist_ok=True)
    rng = ["--from", "2021.01.04 10:07", "--to", "2021.03.01", "--input", "InpBootstrapDays=0"]
    fa = run(binary, os.path.join(work, "A_norestart"), rng + ["--clean-root"])
    fb = run(binary, os.path.join(work, "B_stale_kill"), rng + ["--clean-root", "--restart-every-days", "5",
                                                                "--downtime-min", "180", "--kill-restart",
                                                                "--stale-restart"])
    oa, sa, ea = load(fa)
    ob, sb, eb = load(fb)
    A = {r["id"]: r for r in oa}
    B = {r["id"]: r for r in ob}
    only_a = sorted(set(A) - set(B))
    only_b = sorted(set(B) - set(A))
    check(not only_a and not only_b, "stale restarts: same observation ids (%d vs %d; only uninterrupted %s; only restarted %s)"
          % (len(A), len(B), only_a[:5], only_b[:5]))
    keys = ["entry", "sl0", "exit_price", "net_r", "exit_reason", "stage", "entry_ts", "exit_ts"]
    diff = [(k, [(x, A[k][x], B[k][x]) for x in keys if A[k][x] != B[k][x]]) for k in sorted(set(A) & set(B))
            if any(A[k][x] != B[k][x] for x in keys)]
    check(not diff, "stale restarts: identical outcome of every common observation %s" % diff[:3])
    va = Counter(r["obs_id"] for r in sa if r["status"] == "VALID")
    vb = Counter(r["obs_id"] for r in sb if r["status"] == "VALID")
    check(va == vb, "stale restarts: same VALID signals (%d vs %d; missing %s; extra %s)"
          % (sum(va.values()), sum(vb.values()), sorted(set(va) - set(vb))[:5], sorted(set(vb) - set(va))[:5]))
    rule8(sa, "uninterrupted")
    rule8(sb, "stale restarts")
    uniq(oa, ea, "uninterrupted")
    uniq(ob, eb, "stale restarts")
    # first install with a long bootstrap: live bars arrive while the replay is still running
    fc = run(binary, os.path.join(work, "C_bootstrap"), ["--from", "2021.02.24 11:28:30", "--to", "2021.03.05",
                                                         "--input", "InpBootstrapDays=150", "--clean-root"])
    oc, sc, ec = load(fc)
    rule8(sc, "bootstrap")
    uniq(oc, ec, "bootstrap")
    print("%d check(s) failed" % len(FAILS) if FAILS else "ALL RESTART CHECKS PASSED")
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
