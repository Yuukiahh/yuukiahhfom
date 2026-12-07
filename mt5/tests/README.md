# Tests für GoldStraddleScalper.mq5

Nur für Entwickler – zum Handeln wird dieser Ordner nicht gebraucht.

| Datei | Zweck |
|---|---|
| `mq5_to_cpp.py` | übersetzt den `.mq5`-Quelltext zeilengleich nach C++ (Inputs, dynamische Arrays) |
| `mql5_shim.h` | die vom EA benutzten MQL5-Funktionen, Typen und Konstanten für C++ |
| `sim.h` | Broker-Simulator: Orders, Positionen, Historie, Stops/Freeze Level, Füllarten, Handelszeiten, Margin, Verzögerungen, Fehler-Einspeisung |
| `sample_ea.mq5`, `selftest.cpp` | Selbsttest des Simulators (prüft dessen Regeln unabhängig vom Bot) |
| `adapter.h`, `test_ea.cpp` | 49 Szenarien und Dauertest für den Bot |
| `compile_strict.cpp` | Syntaxprüfung mit konstanten Inputs (wie in MQL5) |
| `run_tests.sh` | baut und startet alles |
| `mutation_test.py` | baut absichtlich Fehler in den EA ein und prüft, ob die Tests sie bemerken |

```
bash run_tests.sh                  # alles, ca. 1–2 Minuten
FUZZ_VERBOSE=1 bash run_tests.sh   # mit Details zum Dauertest
python3 mutation_test.py           # Gegentest, einige Minuten
```

Der Simulator ist ein Nachbau der dokumentierten MT5-Regeln, kein Ersatz für den
Strategietester mit realen Ticks oder ein Demokonto.
