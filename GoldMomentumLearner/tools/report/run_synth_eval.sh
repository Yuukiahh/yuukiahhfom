#!/usr/bin/env bash
# run_synth_eval.sh - synthetic evaluation of GoldMomentumLearner with mt5sim (mechanics validation,
# NOT a statement about real gold prices).
#
#   tools/report/run_synth_eval.sh OUT_DIR [world ...]
#
# Worlds (default: all): null11 null12 null13 edge7 smooth8 smooth7
#   nullN   = world=null, seed N (no predictability)
#   edgeN   = world=edge, seed N (step rule: continuation only if very tight AND in liquid hours)
#   smoothN = world=edge, edge_mode=smooth, seed N (effect linear in the features: positive control)
# Per world: 2022.06.01 - 2025.12.01 (3.5 years), holdout from 2024.11.12 (last 30 %),
# Trend-Runner and Fixed-Target x BASELINE / FROZEN / ADAPTIVE (commission 7/lot, slippage 0.05)
# plus BASELINE_STRESS / ADAPTIVE_STRESS (commission 14/lot, slippage 0.15), then gml_report.py.
# Environment: PAR (parallel backtests, default 2), MT5SIM_CACHE (tick cache, default OUT_DIR/cache),
# FROM / TO / HO (period and holdout start).
set -uo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$here/../.." && pwd)"
[[ $# -ge 1 ]] || { sed -n '2,15p' "$0" | sed 's/^# \{0,1\}//'; exit 1; }
OUT="$(mkdir -p "$1" && cd "$1" && pwd)"; shift
WORLDS=("$@"); [[ ${#WORLDS[@]} -gt 0 ]] || WORLDS=(null11 null12 null13 edge7 smooth8 smooth7)
FROM=${FROM:-"2022.06.01"}; TO=${TO:-"2025.12.01"}; HO=${HO:-"2024.11.12 00:00"}; PAR=${PAR:-2}
export MT5SIM_CACHE=${MT5SIM_CACHE:-$OUT/cache}
B="$root/tools/mt5sim/build/release/mt5sim_GoldMomentumLearner"
[[ -x "$B" ]] || "$root/tools/mt5sim/build.sh" "$root/GoldMomentumLearner.mq5" || exit 1
cd "$root"
one() {  # one OUT TICKS TAG EXIT VARIANT
  local o=$1 ticks=$2 tag=$3 em=$4 v=$5 brk
  if [[ $v == *STRESS ]]; then brk=(--commission 14 --slippage 0.15 --sl-slippage 0.15)
  else brk=(--slippage 0.05 --sl-slippage 0.05); fi
  "$B" backtest --ticks "$ticks" --from "$FROM" --to "$TO" --out "$o/${em}_${v}" --set "tester/sets/GML_${em}_${v}.set" \
    --input "InpHoldoutStart=$HO" --input "InpRunTag=$tag" "${brk[@]}" --quiet > "$o/${em}_${v}.log" 2>&1
  echo "  $tag ${em}_${v} exit=$?"
}
rc=0
for w in "${WORLDS[@]}"; do
  seed=${w//[!0-9]/}; kind=${w%%[0-9]*}
  case $kind in
    null)   ticks="synth:world=null,seed=$seed" ;;
    edge)   ticks="synth:world=edge,seed=$seed" ;;
    smooth) ticks="synth:world=edge,seed=$seed,edge_mode=smooth" ;;
    *) echo "unknown world $w" >&2; exit 1 ;;
  esac
  o="$OUT/$w"; mkdir -p "$o"
  echo "== $w ($ticks) $(date +%T)"
  "$B" gen-ticks --ticks "$ticks" --from "2022.04.01" --to "$TO" --out /dev/null > /dev/null 2>&1
  n=0
  for em in TR FT; do for v in BASELINE FROZEN ADAPTIVE BASELINE_STRESS ADAPTIVE_STRESS; do
    one "$o" "$ticks" "$w" $em $v & n=$((n + 1)); (( n % PAR == 0 )) && wait
  done; done; wait
  python3 tools/report/gml_report.py --runs "$o" --out "$o/report.md" --json "$o/report.json" > "$o/report.log" 2>&1 || rc=1
  grep -E "^(TR|FT):" "$o/report.log" | sed "s|^|  $w |"
done
python3 "$here/synth_summary.py" "$OUT" "${WORLDS[@]}" > "$OUT/summary.md" || rc=1
echo "== done $(date +%T): $OUT/summary.md"
exit $rc
