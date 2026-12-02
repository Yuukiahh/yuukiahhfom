#!/usr/bin/env python3
"""Cross-world summary table of a synthetic evaluation (run_synth_eval.sh).

usage: synth_summary.py OUT_DIR world [world ...]
Reads OUT_DIR/<world>/report.json (written by gml_report.py) and prints one Markdown table row per
world and exit mode: R per base signal of BASELINE / FROZEN / ADAPTIVE on the holdout, the
criteria (a)-(e) of ADAPTIVE, the cost-stress runs and the verdict.
"""
import json
import os
import re
import sys

KINDS = {"null": "Null", "edge": "Stufen-Edge", "smooth": "Glatter Edge"}


def label(world):
    m = re.match(r"([a-z]+)(\d+)$", world)
    if not m:
        return world
    return "%s (Seed %s)" % (KINDS.get(m.group(1), m.group(1)), m.group(2))


def num(x, n=3):
    return ("%+.*f" % (n, x)) if x is not None else "-"


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 1
    root, worlds = sys.argv[1], sys.argv[2:]
    hdr = ["Welt", "Exit", "Signale", "BASIS", "EINGEFR.", "ADAPTIV", "ADAPTIV nimmt", "Delta ADAPTIV",
           "90-%-KI unten", "Zufallsfilter p", "Max-DD R BASIS / ADAPTIV", "Stress BASIS", "Stress ADAPTIV",
           "Kriterien ADAPTIV", "robuster Vorteil", "empfohlen", "empf. R/Sig."]
    align = ["---", "---"] + ["---:"] * 11 + [":---:", ":---:", "---", "---:"]
    out = ["| " + " | ".join(hdr) + " |", "|" + "|".join(align) + "|"]
    for w in worlds:
        with open(os.path.join(root, w, "report.json")) as f:
            d = json.load(f)
        for em in ("TR", "FT"):
            prim = [g for g in d["groups"] if g["exit_mode"] == em and g["primary"]]
            if not prim:
                continue
            prim = prim[0]
            stress = [g for g in d["groups"] if g["exit_mode"] == em and g["is_cost_stress"]]
            v = prim["variants"]
            ad = prim["criteria"].get("ADAPTIVE", {})
            flags = "".join(ch if ad.get(k) else "-" for ch, k in
                            (("a", "a_improve"), ("b", "b_ci"), ("c", "c_dd"), ("d", "d_cost"), ("e", "e_select")))
            st = stress[0]["variants"] if stress else {}
            vd = d["verdicts"][em]
            rec = vd["recommendation"]
            out.append("| " + " | ".join(str(x) for x in [
                label(w), em, prim["n_holdout_signals"],
                num(v["BASELINE"]["rps"]), num(v["FROZEN"]["rps"]), num(v["ADAPTIVE"]["rps"]),
                "%d/%d" % (v["ADAPTIVE"]["taken"], v["ADAPTIVE"]["n_signals"]),
                num(ad.get("delta_rps")), num(ad.get("ci_low")),
                ("%.3f" % ad["sel_p"]) if ad.get("sel_p") is not None else "-",
                "%.1f / %.1f" % (v["BASELINE"]["max_dd_r"], v["ADAPTIVE"]["max_dd_r"]),
                num(st.get("BASELINE", {}).get("rps")) if st else "-",
                num(st.get("ADAPTIVE", {}).get("rps")) if st else "-",
                flags, "ja" if vd["robust_advantage"] else "nein",
                rec["default_variant"], num(rec["rps"])]) + " |")
    print("\n".join(out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
