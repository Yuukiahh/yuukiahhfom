#!/usr/bin/env bash
# Baut und startet alle Tests fuer GoldStraddleScalper.mq5 (Linux/macOS/WSL, braucht g++ und python3).
#   bash run_tests.sh          -> alles
#   FUZZ_VERBOSE=1 bash run_tests.sh   -> mit Details zum Dauertest
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ea="$here/../GoldStraddleScalper.mq5"
out="$here/build"
CXX="${CXX:-g++}"
FLAGS="-std=c++17 -Wall -Wextra -Wno-unused -I$here -I$out"
mkdir -p "$out"

echo "== 1/4  Selbsttest des Simulators"
python3 "$here/mq5_to_cpp.py" "$here/sample_ea.mq5" "$out/sample_ea.gen.inc" >/dev/null
$CXX $FLAGS -O1 "$here/selftest.cpp" -o "$out/selftest"
"$out/selftest" | tail -n 1

echo "== 2/4  EA uebersetzen (MQL5 -> C++)"
python3 "$here/mq5_to_cpp.py" "$ea" "$out/ea.gen.inc" >/dev/null
python3 "$here/mq5_to_cpp.py" "$ea" "$out/ea_strict.gen.inc" --const-inputs >/dev/null

echo "== 3/4  Strenge Syntaxpruefung (Inputs sind konstant wie in MQL5)"
$CXX $FLAGS -fsyntax-only "$here/compile_strict.cpp"

echo "== 4/4  Szenarien + Dauertest gegen den Broker-Simulator"
$CXX $FLAGS -O1 -g "$here/test_ea.cpp" -o "$out/test_ea"
"$out/test_ea"
