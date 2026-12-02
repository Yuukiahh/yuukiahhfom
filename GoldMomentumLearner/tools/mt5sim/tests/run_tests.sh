#!/usr/bin/env bash
# run_tests.sh - mt5sim self tests:
#   1. translator tests (accepted/rejected constructs, non-sec-14 API is a compile error)
#   2. C++ unit tests of the broker/runtime
#   3. sample EA (tests/sample_ea.mq5): backtest, live with restart, EUR+netting account
#   4. throughput of a trivial EA (target >= 2M ticks/s)
#   5. optional (--scenarios): build the real EA (GoldMomentumLearner.mq5), run every scenario and
#      the restart equivalence regression (tests/restart_equivalence.py)
#
#   tools/mt5sim/tests/run_tests.sh [--debug] [--work DIR] [--scenarios]
set -uo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
sim="$(cd "$here/.." && pwd)"
mode=release; dbg=(); work="${TMPDIR:-/tmp}/mt5sim_tests_$$"; scenarios=0
while [[ $# -gt 0 ]]; do
  case "$1" in
    --debug) mode=debug; dbg=(--debug) ;;
    --scenarios) scenarios=1 ;;
    --work) work="$2"; shift ;;
    *) echo "unknown option $1" >&2; exit 2 ;;
  esac
  shift
done
mkdir -p "$work"
export MT5SIM_CACHE="${MT5SIM_CACHE:-$work/cache}"
fails=0
step() { echo; echo "==== $*"; }
result() { if [[ $1 -eq 0 ]]; then echo "PASS $2"; else echo "FAIL $2"; fails=$((fails+1)); fi; }

step "translator tests"
python3 "$here/test_translator.py" --work "$work/translator"
result $? translator

step "build sample EA ($mode)"
bin=$("$sim/build.sh" "$here/sample_ea.mq5" "${dbg[@]}" | tail -1)
result $? build_sample_ea
bdir="$(dirname "$bin")"

step "unit tests"
flags=(-std=c++17 -fnon-call-exceptions -ftrapping-math -I"$sim/runtime" -pthread)
if [[ $mode == debug ]]; then flags+=(-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined); else flags+=(-O2 -g1); fi
objs=()
for o in "$bdir"/rt/*.o; do [[ "$(basename "$o")" == main.o ]] || objs+=("$o"); done
g++ "${flags[@]}" -Wall -Wextra -o "$bdir/unit_tests" "$here/unit_tests.cpp" "${objs[@]}" &&
  ASAN_OPTIONS=handle_sigfpe=0:allow_user_segv_handler=1:detect_leaks=0 "$bdir/unit_tests" "$work/unit"
result $? unit_tests

check_sample() {  # <name> <run dir>
  local log="$2/experts.log"
  if [[ ! -f "$log" ]]; then echo "no log"; return 1; fi
  grep "SMP|FAIL" "$log" && return 1
  grep -q "SMP|DONE|pass=[0-9]* fail=0" "$log" || { echo "no DONE line"; return 1; }
  grep -h "SMP|DONE" "$log"
  return 0
}
step "sample EA backtest"
"$bin" backtest --world null --seed 3 --from 2021.01.04 --to 2021.01.09 --out "$work/smp_bt" --clean-root --quiet &&
  check_sample bt "$work/smp_bt"
result $? sample_backtest
step "sample EA live with restart"
"$bin" live --world null --seed 3 --from 2021.01.04 --to 2021.01.09 --out "$work/smp_live" --clean-root --quiet \
  --restart-at "2021.01.06 12:00" --downtime-min 5 && check_sample live "$work/smp_live" &&
  [[ -d "$work/smp_live/sim/terminal/MQL5/Files/SMPL" && ! -d "$work/smp_live/sim/agent" ]]
result $? sample_live
step "sample EA EUR netting account"
"$bin" backtest --world edge --seed 5 --from 2021.01.04 --to 2021.01.09 --out "$work/smp_eur" --clean-root --quiet \
  --currency EUR --rate 1.25 --netting --input InpTag=eur && check_sample eur "$work/smp_eur"
result $? sample_eur_netting
step "inputs: datetime override and unknown input"
"$bin" backtest --world null --seed 3 --from 2021.01.04 --to 2021.01.06 --out "$work/smp_in" --clean-root --quiet \
  --input InpStart="2021.01.05 12:30" --input InpMode=SMP_MODE_B &&
  grep -q "InpStart=2021.01.05 12:30" "$work/smp_in/inputs.set" && grep -q "InpMode=SMP_MODE_B" "$work/smp_in/inputs.set"
r1=$?
"$bin" backtest --world null --seed 3 --from 2021.01.04 --to 2021.01.06 --out "$work/smp_in2" --quiet --input InpNoSuch=1 >/dev/null 2>&1
r2=$?
[[ $r1 -eq 0 && $r2 -ne 0 ]]
result $? inputs

step "throughput (trivial EA, 1 year, null world)"
tbin=$("$sim/build.sh" "$here/trivial_ea.mq5" "${dbg[@]}" | tail -1)
"$tbin" backtest --world null --seed 1 --from 2021.01.04 --to 2022.01.03 --out "$work/triv" --clean-root --quiet | tail -1
tps=$(python3 -c "import json;print(int(json.load(open('$work/triv/account_report.json'))['ticks_per_sec']))")
echo "ticks/s: $tps"
if [[ $mode == release ]]; then [[ $tps -ge 2000000 ]]; else true; fi
result $? throughput

if [[ $scenarios -eq 1 ]]; then
  step "scenarios with the real EA"
  ea="$(cd "$sim/../.." && pwd)/GoldMomentumLearner.mq5"
  if [[ -f "$ea" ]]; then
    ebin=$("$sim/build.sh" "$ea" "${dbg[@]}" | tail -1) &&
      ASAN_OPTIONS=handle_sigfpe=0:allow_user_segv_handler=1:detect_leaks=0 \
      "$ebin" scenario all --out "$work/scenarios" --quiet | grep -E "^(FAIL|SCENARIO|INFO .*wall)|scenario summary|scenarios failed"
    result "${PIPESTATUS[0]}" scenarios
    step "period reference with session tables that open before the first real tick"
    for st in 00:00-23:55 00:59-23:55; do
      ASAN_OPTIONS=handle_sigfpe=0:allow_user_segv_handler=1:detect_leaks=0 \
        "$ebin" scenario period_reference_restart --sessions "$st" --out "$work/scenarios_table_${st//:/}" --quiet |
        grep -E "^(FAIL|SCENARIO)"
      result "${PIPESTATUS[0]}" "period_reference_table_$st"
    done
    step "restart equivalence with the real EA (stale quote at OnInit, killed restarts, bootstrap)"
    python3 "$here/restart_equivalence.py" "$ebin" "$work/restart_eq" | grep -E "^(FAIL|ALL)|failed"
    result "${PIPESTATUS[0]}" restart_equivalence
  else
    echo "real EA not found: $ea"; result 1 scenarios
  fi
fi

echo
if [[ $fails -eq 0 ]]; then echo "ALL TESTS PASSED"; else echo "$fails TEST GROUP(S) FAILED"; fi
[[ $fails -eq 0 ]]
