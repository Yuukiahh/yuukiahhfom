#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Generate the MT5 Strategy Tester .set files in tester/sets/ from the EA's input declarations.

Every .set file lists ALL inputs of GoldMomentumLearner.mq5 with their exact names (ASCII,
'Name=value'), so a tester run never depends on values remembered by the terminal.
InpHoldoutStart (0 here) and InpRunTag are overwritten by run_all_tests.ps1 for each run.

Value formats: bool -> true/false, enums -> integer value, datetime -> seconds since
1970.01.01 (server time), double -> decimal point, string -> raw text (no quotes).

Usage: python3 tester/make_sets.py [--check]   (--check: only verify, exit 1 on difference)
"""
from __future__ import annotations

import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
EA_PATH = os.path.join(HERE, "..", "GoldMomentumLearner.mq5")
SETS_DIR = os.path.join(HERE, "sets")

EXIT_MODES = {"TR": 0, "FT": 1}
VARIANTS = {"BASELINE": 0, "FROZEN": 1, "ADAPTIVE": 2}
ENUM_VALUES = {"GML_EXIT_TREND_RUNNER": "0", "GML_EXIT_FIXED_TARGET": "1",
               "GML_VAR_BASELINE": "0", "GML_VAR_FROZEN": "1", "GML_VAR_ADAPTIVE": "2"}
STRESS = {"InpCommissionPerLot": "14.0", "InpSlippagePrice": "0.15"}

# (file name, exit mode, variant, stress)
RUNS = [("GML_%s_%s" % (e, v), e, v, False) for e in ("TR", "FT") for v in ("BASELINE", "FROZEN", "ADAPTIVE")]
RUNS += [("GML_%s_%s_STRESS" % (e, v), e, v, True) for e in ("TR", "FT") for v in ("BASELINE", "ADAPTIVE")]


def ea_inputs(path: str = EA_PATH):
    """[(name, type, default_text, comment)] in declaration order."""
    with open(path, "rb") as fh:
        src = fh.read().decode("ascii")
    out = []
    for m in re.finditer(r"^input\s+(\w+)\s+(\w+)\s*=\s*([^;]+);\s*(?://\s*(.*))?$", src, re.M):
        out.append((m.group(2), m.group(1), m.group(3).strip(), (m.group(4) or "").strip()))
    if len(out) < 10:
        raise SystemExit("make_sets: could not parse the EA inputs from %s" % path)
    return out


def set_value(typ: str, default: str) -> str:
    if typ == "bool":
        if default not in ("true", "false"):
            raise ValueError("bool default %r" % default)
        return default
    if typ.startswith("ENUM_"):
        return ENUM_VALUES[default]
    if typ == "datetime":
        return str(int(default))
    if typ in ("int", "long"):
        return str(int(default))
    if typ == "double":
        return repr(float(default))
    if typ == "string":
        return default.strip('"')
    raise ValueError("unsupported input type %s" % typ)


def build(name: str, exit_mode: str, variant: str, stress: bool, inputs) -> str:
    over = {"InpExitMode": str(EXIT_MODES[exit_mode]), "InpVariant": str(VARIANTS[variant]),
            "InpTradeOnlyHoldout": "true", "InpHoldoutStart": "0", "InpRunTag": "GML",
            "InpShowPanel": "false", "InpVerboseLog": "false"}
    if stress:
        over.update(STRESS)
    lines = ["; GoldMomentumLearner - Strategy-Tester-Parameter (%s)" % name,
             "; Exit %s, Variante %s%s" % (exit_mode, variant,
                                          ", Kostenstress: Kommission 14/Lot, Slippage 0.15" if stress else ""),
             "; InpHoldoutStart (Sekunden seit 1970, Serverzeit) und InpRunTag setzt run_all_tests.ps1.",
             "; Erzeugt von tester/make_sets.py aus den Inputs von GoldMomentumLearner.mq5."]
    for nm, typ, default, _comment in inputs:
        v = over.get(nm, set_value(typ, default))
        lines.append("%s=%s" % (nm, v))
    return "\r\n".join(lines) + "\r\n"


def main(argv=None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    check = "--check" in argv
    inputs = ea_inputs()
    os.makedirs(SETS_DIR, exist_ok=True)
    bad = 0
    for name, e, v, stress in RUNS:
        txt = build(name, e, v, stress, inputs)
        path = os.path.join(SETS_DIR, name + ".set")
        old = None
        if os.path.isfile(path):
            with open(path, "rb") as fh:
                old = fh.read().decode("ascii", errors="replace")
        if check:
            if old != txt:
                print("abweichend: %s" % path)
                bad += 1
            continue
        if old != txt:
            with open(path, "wb") as fh:
                fh.write(txt.encode("ascii"))
            print("geschrieben: %s" % path)
    if check:
        print("OK" if bad == 0 else "%d Datei(en) abweichend - make_sets.py ausfuehren" % bad)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
