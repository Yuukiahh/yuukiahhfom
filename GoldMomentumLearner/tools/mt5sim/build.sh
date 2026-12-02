#!/usr/bin/env bash
# build.sh - translate an MQL5 Expert Advisor to C++ and build the mt5sim runner for it.
#
#   tools/mt5sim/build.sh <path/to/Expert.mq5> [--debug] [--clang] [--out DIR] [--jobs N]
#
#   release (default): -O2
#   --debug          : -O1 -g -fsanitize=address,undefined
#   --clang          : use clang++ instead of g++ (or set CXX)
#
# Output: <out>/mt5sim_<Expert> (default out: tools/mt5sim/build/<release|debug>[-clang]/).
# Runtime objects are cached per mode and rebuilt when a runtime source/header changes.
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
rt="$here/runtime"

usage() { sed -n '2,12p' "$0" | sed 's/^# \{0,1\}//'; exit 1; }

src=""; mode=release; out=""; jobs=2; cxx="${CXX:-g++}"
while [[ $# -gt 0 ]]; do
  case "$1" in
    --debug) mode=debug ;;
    --release) mode=release ;;
    --clang) cxx=clang++ ;;
    --out) out="$2"; shift ;;
    --jobs|-j) jobs="$2"; shift ;;
    -h|--help) usage ;;
    -*) echo "build.sh: unknown option $1" >&2; usage ;;
    *) [[ -z "$src" ]] || { echo "build.sh: only one .mq5 file" >&2; exit 1; }; src="$1" ;;
  esac
  shift
done
[[ -n "$src" ]] || usage
[[ -f "$src" ]] || { echo "build.sh: $src not found" >&2; exit 1; }

name="$(basename "$src" .mq5)"
tag="$mode"
[[ "$(basename "$cxx")" == clang++* ]] && tag="$mode-clang"
[[ -n "$out" ]] || out="$here/build/$tag"
mkdir -p "$out/rt"

flags=(-std=c++17 -fnon-call-exceptions -I"$rt" -pthread)
case "$(basename "$cxx")" in
  clang++*) flags+=(-ffp-exception-behavior=maytrap) ;;   # FP traps must not be optimised away
  *) flags+=(-ftrapping-math) ;;
esac
if [[ "$mode" == debug ]]; then
  flags+=(-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined)
else
  flags+=(-O2 -g1)
fi
warn=(-Wall -Wextra)

# 1. translate
python3 "$here/mq5_to_cpp.py" "$src" "$out/$name.ea.cpp"

# 2. runtime objects (cached)
stamp="$out/rt/.flags"
want="$cxx ${flags[*]}"
newest_hdr=$(ls -t "$rt"/*.h | head -1)
rebuild_all=0
if [[ ! -f "$stamp" ]] || [[ "$(cat "$stamp")" != "$want" ]] || [[ "$newest_hdr" -nt "$stamp" ]]; then
  rebuild_all=1
fi
pids=()
fail=0
compile_rt() {
  local s="$1" o="$2"
  "$cxx" "${flags[@]}" "${warn[@]}" -c "$s" -o "$o.tmp.$$" && mv "$o.tmp.$$" "$o"
}
for s in "$rt"/*.cpp; do
  o="$out/rt/$(basename "$s" .cpp).o"
  if [[ $rebuild_all -eq 1 || ! -f "$o" || "$s" -nt "$o" ]]; then
    compile_rt "$s" "$o" &
    pids+=($!)
    if [[ ${#pids[@]} -ge $jobs ]]; then
      wait "${pids[0]}" || fail=1
      pids=("${pids[@]:1}")
    fi
  fi
done
for p in "${pids[@]}"; do wait "$p" || fail=1; done
[[ $fail -eq 0 ]] || { echo "build.sh: runtime compilation failed" >&2; exit 1; }
echo "$want" > "$stamp"

# 3. EA translation unit + link
"$cxx" "${flags[@]}" -Wall -Wno-unused-variable -Wno-unused-but-set-variable -Wno-unused-function \
  -c "$out/$name.ea.cpp" -o "$out/$name.ea.o"
"$cxx" "${flags[@]}" -o "$out/mt5sim_$name" "$out/$name.ea.o" "$out"/rt/*.o
echo "$out/mt5sim_$name"
