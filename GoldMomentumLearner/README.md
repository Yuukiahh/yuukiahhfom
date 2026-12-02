# GoldMomentumLearner – lernender Ausbruchs-EA für XAUUSD M5 (MetaTrader 5)

> **Kurzfassung des Stands (bitte zuerst lesen)**
>
> * `GoldMomentumLearner.mq5` ist ein vollständiger Expert Advisor in reinem MQL5: Ausbruchsstrategie
>   Long/Short, brokerseitiger Struktur-Stop, 1R/2R/3R-Stufen mit Trailing oder festem 3R-Ziel,
>   Risiko- und Verlustsperren und ein **nativ in MQL5** weiterlernender Ridge-Filter (keine API,
>   keine Cloud, kein Python zur Laufzeit).
> * **In dieser Umgebung gibt es weder MetaTrader 5 noch MetaEditor noch echte Gold-Ticks.** Der EA
>   wurde daher **nicht** mit MetaEditor kompiliert und **nicht** auf echten Kursen getestet. Er wurde
>   unverändert über eine eigens gebaute MT5-Emulation (`tools/mt5sim`) übersetzt, kompiliert und
>   ausgeführt: Backtests, Live-Betrieb mit Abstürzen/Neustarts, zwölf Fehlerfall-Szenarien,
>   Sanitizer-Läufe. Details und Grenzen: Abschnitte 9–12.
> * Die synthetischen Ergebnisse prüfen die **Mechanik** (Lernen, Gate, Persistenz, Auswertung),
>   **nicht** ob die Strategie auf echtem Gold eine Kante hat. Das lässt sich nur mit echten Ticks
>   beantworten – dafür liegt ein fertiger Ablauf bei (Abschnitt 11).
> * Standard-Handelsvariante ist **BASIS** (ohne Lernfilter). Der EA lernt trotzdem ab Installation
>   im Hintergrund mit und protokolliert, was das Modell entschieden hätte. Auf ADAPTIV umstellen
>   sollte man erst, wenn die Echtdaten-Auswertung einen robusten Vorteil zeigt.

## Inhalt

1. [Dateien](#1-dateien)
2. [Installation](#2-installation)
3. [Strategie](#3-strategie)
4. [Ausstieg und Stop-Management](#4-ausstieg-und-stop-management)
5. [Risiko und Betrieb](#5-risiko-und-betrieb)
6. [Lernen](#6-lernen)
7. [Persistenz, Neustart, Isolation](#7-persistenz-neustart-isolation)
8. [Chart-Panel und Journale](#8-chart-panel-und-journale)
9. [Was hier getestet wurde](#9-was-hier-getestet-wurde)
10. [Synthetische Auswertung](#10-synthetische-auswertung)
11. [Echte Auswertung in MetaTrader 5](#11-echte-auswertung-in-metatrader-5)
12. [Grenzen und offene Punkte](#12-grenzen-und-offene-punkte)

## 1. Dateien

| Pfad | Inhalt |
|---|---|
| `GoldMomentumLearner.mq5` | der Expert Advisor (eine Datei, ASCII, keine Includes) |
| `docs/DESIGN_SPEC.md` | verbindliche technische Spezifikation (alle Regeln, Formeln, Dateiformate) |
| `tester/` | `.set`-Dateien je Variante/Exit-Modus, `.ini`-Vorlage, `run_all_tests.ps1` (Windows), `README_TESTER.md` |
| `tools/report/gml_report.py` | Auswertung der Testerläufe (Holdout, Varianten, Kosten, Bootstrap, Urteil) + Tests |
| `tools/report/run_synth_eval.sh`, `synth_summary.py` | synthetische Auswertung mit der Emulation neu erzeugen, Übersichtstabelle |
| `tools/mt5sim/` | MT5-Emulation (Übersetzer `.mq5` → C++, Broker-Simulation, Szenarien, Tests) |
| `results/` | Berichte der synthetischen Auswertung aus dieser Umgebung (`results/README.md`) |

## 2. Installation

1. `GoldMomentumLearner.mq5` nach `<MT5-Datenordner>\MQL5\Experts\` kopieren
   (MetaTrader: *Datei → Datenordner öffnen*).
2. In MetaEditor öffnen und kompilieren (F7). **Bitte die Ausgabe prüfen** – ein Kompilieren mit
   MetaEditor war hier nicht möglich (Abschnitt 12).
3. Chart **XAUUSD M5** öffnen (Suffixe wie `XAUUSD.r`, `XAUUSDm`, `GOLD` werden erkannt), EA
   anhängen, *Algo-Trading* erlauben.
4. Erst auf einem **Demokonto** laufen lassen. Beim ersten Start spielt der EA standardmäßig
   180 Tage Tick-Historie nach (`InpBootstrapDays`), um sofort Lerndaten zu haben; das läuft in
   Häppchen im Hintergrund, das Panel zeigt den Fortschritt.

Wichtige Eingaben (vollständige Liste mit Begründung: `docs/DESIGN_SPEC.md` §1):

| Eingabe | Standard | Bedeutung |
|---|---|---|
| `InpExitMode` | Trend-Runner | Trend-Runner (Stufen + ATR-Trailing) oder Festes Ziel (TP bei 3R) |
| `InpVariant` | **Basis** | Basis = jedes gültige Signal; Eingefroren = Modell vom Abschlusstest-Beginn; Adaptiv = aktuell bestandenes Modell |
| `InpMagic` | 5260517 | Kennung der eigenen Positionen (zusammen mit dem Symbol) |
| `InpRiskPercent` | 0.25 | Risiko je Trade in % der Equity (inkl. Kommission und Slippage) |
| `InpMaxTradesPerDay` | 3 | max. neue Trades je Servertag |
| `InpMaxDailyLossPct` / `InpMaxWeeklyLossPct` | 1.0 / 2.5 | Verlustsperren gegen Equity zum Perioden-Beginn (inkl. offener Verluste) |
| `InpCommissionPerLot` | 7.0 | Kommission je Lot Round-Turn in Kontowährung – **an den Broker anpassen** |
| `InpSlippagePrice` | 0.05 | modellierte Slippage je Fill in Preis (für Lerndaten und Größenberechnung) |
| `InpMaxRangeAtr` | 2.2 | max. Spannenbreite der 12 Kerzen in ATR („eng“) |
| `InpMaxSpreadAtr` | 0.20 | max. Spread in ATR beim Einstieg |
| `InpMinTrainObs` / `InpUpdateEveryObs` | 300 / 100 | erstes Training / weitere Prüfungen |
| `InpBootstrapDays` | 180 | Historie, die bei Erstinstallation nachsimuliert wird (nur live) |
| `InpHoldoutStart`, `InpRunTag` | 0, "" | nur für Tester-Auswertungen (setzt `run_all_tests.ps1`) |

## 3. Strategie

Alles auf geschlossenen Kerzen, ohne Blick in die Zukunft (Spezifikation §2):

* **Spanne:** die 12 geschlossenen M5-Kerzen vor der Signalkerze; „eng“, wenn ihre Breite
  ≤ `InpMaxRangeAtr` × ATR(14) der Kerze **vor** der Spanne ist.
* **Long:** Signalkerze schließt über dem Spannenhoch, bullischer Körper ≥ 0.40 ATR und ≥ 50 % der
  Kerze, Schluss im oberen 40 %-Bereich, Ausbruchsabstand 0.05–1.5 ATR; die letzte geschlossene
  M15-Kerze schließt über einer **steigenden** EMA50. Short exakt gespiegelt.
* **Einstieg** auf dem ersten handelbaren Tick nach Schluss der Signalkerze (Ask für Long, Bid für
  Short). Verworfen werden: zu späte Einstiege (> 60 s oder Kurs > 0.25 ATR weggelaufen), zu breiter
  Spread, kein sinnvoller Struktur-Stop. Pro Ausbruch höchstens ein Einstieg je Richtung.
* **Stop:** hinter dem jüngsten bestätigten M5-Swing (2 Kerzen je Seite) in/an der Spanne plus
  0.15 ATR Puffer, bei Short zusätzlich Spread (Shorts werden auf Ask ausgelöst); Stopdistanz muss
  zwischen 0.6 und 3.0 ATR liegen. Der Stop liegt **beim Broker** (wird mit der Order gesendet).

## 4. Ausstieg und Stop-Management

* **1R** = Abstand vom **tatsächlichen** Fill zum Anfangs-Stop; wird je Position persistent gespeichert.
* Stufen (beide Modi): ab +1R → Stop auf kostendeckenden Break-even (Einstieg ± Kommission +
  Slippage), ab +2R → +1R, ab +3R → +2R. Im **Trend-Runner** folgt danach ein Trailing im Abstand
  1.5 ATR vom besten Kurs; im **Festen Ziel** liegt ein Broker-TP bei +3R, gemessen ab dem **echten** Fill
  (weicht der Fill vom angefragten Preis ab, wird der TP korrigiert; lehnt der Broker das ab, wird
  es wiederholt, bis er bestätigt – ist das Ziel inzwischen erreicht, schließt der EA am Markt).
* Prüfung auf **jedem Tick** mit Bid (Long) bzw. Ask (Short). Der Stop bewegt sich nur in
  Gewinnrichtung. Eine Stufe gilt **erst nach erfolgreicher Broker-Antwort** als bestätigt (SL wird
  danach vom Broker zurückgelesen). Stops-Level und Freeze-Level werden eingehalten (bei Bedarf wird
  ein Teil-Nachzug gesendet, ohne die Stufe zu bestätigen); Änderungsversuche sind gedrosselt.
* Lehnt der Broker ein Nachziehen ab und läuft der Kurs durch den Soll-Stop zurück, schließt der EA
  sofort am Markt (`InpEmergencyClose`). Gaps über mehrere Stufen springen direkt auf die höchste.

## 5. Risiko und Betrieb

* Positionsgröße: 0.25 % der Equity; Verlust je Lot über `OrderCalcProfit` (funktioniert mit
  jeder Kontowährung), plus Kommission und Slippage; auf den Volumenschritt **abgerundet**. Ist schon
  die Mindestlotgröße zu riskant, wird **nicht** gehandelt (`LOT_TOO_SMALL`). Margin wird geprüft.
* Höchstens **eine eigene Position**, höchstens **3 neue Trades je Tag**. Kein Martingale, kein
  Grid, kein Nachkaufen. Der Tageszähler wird mit der Broker-Historie abgeglichen (eigene Einstiege
  des Tages), stimmt also auch nach Neustart oder Verlust der Zustandsdateien.
* Tages-/Wochensperre bei 1 % / 2.5 % Verlust gegen die Equity zum Tages-/Wochenbeginn
  (Servertag, Woche ab Montag), **inklusive offener Verluste**; die Sperre und die Referenzwerte
  überstehen Neustarts. Hat der EA den Beginn der Periode verpasst (lief nicht oder Zustand
  verloren), schätzt er die Start-Equity aus aktueller Equity minus schwebendem und seit
  Periodenbeginn realisiertem Ergebnis – Verluste während der Auszeit zählen also mit. Offene
  Positionen werden weiter verwaltet.
* Eigene Positionen = Magic **und** Symbol. Fremde Positionen werden nie verändert; auf
  **Netting-Konten** eröffnet der EA nichts, solange auf dem Symbol eine fremde Position besteht.
* Symbol-Suffixe, Tick-Größen, Volumenschritte und Füllarten werden aus den Symboleigenschaften
  gelesen.

## 6. Lernen

* **Beobachtungstrades:** Jedes gültige Basissignal – auch jedes vom Modell oder von Sperren
  ausgelassene – wird als virtueller Trade mit denselben Regeln verfolgt (Einstieg auf Ask/Bid +
  Slippage, gleiche Stops/Stufen/Trailing, Ausstieg auf der richtigen Kursseite). Echte und
  virtuelle Ergebnisse werden getrennt protokolliert; die Abweichung real − virtuell steht in
  `executions.csv`.
* **Lernziel:** Netto-R beim Ausstieg nach Spread, Kommission und Slippage; +1R = ursprüngliches
  Geldrisiko. Der Spread steckt genau einmal drin (Einstieg auf Ask, Ausstieg auf Bid bzw. umgekehrt).
* **Merkmale (alle beim Einstieg bekannt):** Spanne/ATR, Ausbruchsstärke, Körper/ATR,
  Schlussposition, M15-EMA-Steigung/Volatilität, Spread/ATR, Stop/ATR, Richtung, Tageszeit (sin/cos),
  Volatilitätsregime.
* **Modell:** Ridge-Regression (11 Merkmale, Cholesky, Intercept unbestraft), sagt erwartetes
  Netto-R voraus. Das Modell darf **nur annehmen oder auslassen** (Einstieg wenn Vorhersage ≥ 0),
  nie Größe oder Ausstieg ändern.
* **Zeitplan:** erster Kandidat nach 300 abgeschlossenen Beobachtungen, dann alle 100.
* **Ohne Leck:** chronologische Aufteilung, die jüngsten 30 % sind Prüfdaten; Trainingsbeobachtungen,
  die beim Schnitt noch offen waren, werden entfernt; Skalierung, Gewichte und Lambda (innere
  chronologische Teilung) nur aus Trainingsdaten.
* **Gate:** Der Kandidat muss auf den neueren Prüfdaten gegen das aktive Modell **und** gegen die
  Basisstrategie gewinnen – mit identischen Kosten, Positions- und Sperrregeln (ausgelassenes Signal
  = 0R): ≥ 80 Signale, ≥ 20 Trades, R/Signal > 0 und je +0.02 besser, Drawdown nicht schlechter
  als Referenz + 2R, t-Wert ≥ 1. Sonst bleibt das alte Modell aktiv. Bis zum ersten bestandenen
  Modell handelt der EA die Basisstrategie. Das bestandene Modell wird genau so eingesetzt, wie es
  geprüft wurde.
* **Gespeichert** werden Version, Merkmalsdefinition, Skalierung, Gewichte, Schnittzeitpunkt und
  Prüfergebnis (binär mit CRC und als lesbares `model_v<N>.txt`).
* Daten und Modelle sind getrennt nach Konto, Broker, Symbol, Exit-Modus und Strategieversion.

## 7. Persistenz, Neustart, Isolation

* Live-Ordner: `MQL5\Files\GML\<Broker>_<CRC>\<Login>\<Symbol>_<TR|FT>_S10_M<Magic>\`.
* Alle Binärdateien: Kopf + Nutzdaten + CRC32; Schreiben über `.tmp` → Prüfen → atomares
  Umbenennen, dazu eine Spiegelkopie. Laden: aktiv → Spiegel → Vorversion → sonst Basisstrategie
  (Ereignis `MODEL_CORRUPT_ALL_BASELINE`). Der Datensatz ist anhängend mit CRC je Datensatz; ein
  beschädigtes Ende wird abgeschnitten, doppelte IDs verworfen (deterministische IDs).
* Nach einem Neustart: offene Position mit 1R, Stufe und bestem Kurs wird wiederhergestellt (geht
  der Zustand verloren, wird sie aus der Historie rekonstruiert); verpasste Ticks/Kerzen werden mit
  `CopyTicksRange` nachgeholt, ohne doppelte Beobachtungen oder Trades. Das Nachholen beginnt mit dem
  ersten **frischen** Tick (beim Terminalstart zeigt MT5 oft noch den alten Kurs) und wertet die
  Kerzen in zeitlicher Reihenfolge bis zur aktuellen aus; Signale, die in diese Nachholphase fallen,
  werden nur virtuell erfasst (keine Order). Unvollständige Tick-Historie (`ERR_HISTORY_TIMEOUT`)
  wird bis zu 5-mal erneut angefordert; danach arbeitet der EA mit den gelieferten, möglicherweise
  unvollständigen Ticks weiter. Liefert `CopyTicksRange` dauerhaft einen Fehler, wird das Zeitfenster
  nach rund 30 Versuchen übersprungen. Beides meldet das Ereignis `REPLAY_TICKS_MISSING`.
* Strategietester: eigener Ordner je Lauf (`GMLT\<RunTag>_<Nonce>\` in der Agent-Sandbox), nie
  Live-Daten; am Ende werden Bericht und Journale nach `Common\Files\GML_Reports\` kopiert.

## 8. Chart-Panel und Journale

Das Panel zeigt: Modellstatus (aktive Version oder „Basisstrategie“), Anzahl Lernbeispiele,
letzte Prüfung und deren Ergebnis, geschätztes Netto-R des letzten Signals, Einstiegs- oder
Ablehnungsgrund, Sperren, sowie beim offenen Trade aktuelles R, SL und bestätigte (bzw.
ausstehende) Stufe. Journale (CSV) im Datenordner: `signals`, `observations`, `executions`,
`models`, `events`, `run_info` (Spalten: Spezifikation §10).

## 9. Was hier getestet wurde

In dieser Umgebung gibt es kein MetaTrader 5. Deshalb wurde eine eigene Emulation gebaut
(`tools/mt5sim`, Details in `tools/mt5sim/README.md`). Sie übersetzt den **unveränderten** EA nach
C++ und lässt ihn gegen einen simulierten Broker laufen: Ticks und Kerzen, Orders, Deals und
Positionen, Stops- und Freeze-Level, Kommission und Slippage, Netting- und Hedging-Konto,
Kontowährung, Timer, Neustarts mit Ausfallzeit und gezielte Fehlerinjektion.

| Prüfung | Ergebnis |
|---|---|
| Übersetzung mit Vertragsprüfung: nur ASCII, keine Klassen, Zeiger, Includes oder Templates, nur die API aus Spezifikation §14 | bestanden |
| `tools/mt5sim/tests/run_tests.sh --scenarios`: Übersetzertests, C++-Einheitentests des Brokers, Beispiel-EA (Backtest, live mit Neustart, EUR + Netting), Durchsatz | alles bestanden |
| 12 Fehlerfall-Szenarien mit dem echten EA (Tabelle unten) | 12 von 12 bestanden |
| Neustart-Äquivalenz: live ohne Neustart gegen live mit abgewürgten Neustarts alle 5 Tage, 3 h Ausfall und veraltetem Kurs bei `OnInit`; dazu Erstinstallation mit 150 Tagen Nachholen | gleiche Beobachtungen, gleiche gültige Signale, „ein Einstieg je Ausbruch“ hält, keine Doppelzeilen |
| alle Tests oben zusätzlich mit AddressSanitizer und UndefinedBehaviorSanitizer | bestanden |
| Auswertungswerkzeug `tools/report/gml_report.py`: 74 Einheitentests | bestanden |

| Szenario | Was passiert | Geprüft |
|---|---|---|
| Neustart mit offenem Trade | normaler Neustart, dann Absturz mit 15 min Ausfall | Position mit 1R, Stufe und bestem Kurs wiederhergestellt bzw. als offline geschlossen erkannt; SL unverändert; genau eine Zeile in `executions.csv` |
| Zustandsdateien verloren | `state.bin` und Spiegel gelöscht | Position aus der Historie rekonstruiert, Anfangs-Stop aus der Eröffnungsorder (nicht der nachgezogene SL) |
| Beschädigte Modelldatei | aktives Modell, dann auch Spiegel, dann alles beschädigt | Wiederherstellung aus Spiegel → Vorversion → Basisstrategie; der EA läuft weiter |
| Abgelehnte Stop-Änderung bei schneller Bewegung | Broker lehnt 120 s alle SL-Änderungen ab, Kurs läuft auf +2.5R und zurück | SL bleibt beim Anfangs-Stop, Stufe gilt nicht als bestätigt, Notschließung am Markt über dem Anfangs-Stop; im zweiten Fall Nachzug nach Ende der Ablehnung |
| Netting mit fremder Position | manuelle Position auf demselben Symbol | keine Order des EA, fremde Position nie angefasst |
| Mindestlot zu riskant | Konto mit 100 USD | kein Trade, nie aufgerundet |
| EUR-Konto | Kontowährung EUR | realisierter Verlust am Anfangs-Stop ≈ 0.25 % der Equity |
| Tagessperre über Neustart | Kurslücke von 6R gegen die Position, dann Neustart | Sperre bleibt bis Tagesende, alle Signale abgelehnt, Panel zeigt sie |
| Tester-Isolation | zwei Backtests in derselben Installation | eigener Ordner je Lauf, keine Live-Daten berührt, identische Ergebnisse |
| Festes Ziel: TP-Korrektur abgelehnt | Fill mit Slippage, Broker lehnt die Korrektur ab | TP wird nachgeholt auf Fill + 3R |
| Tageslimit nach Zustandsverlust | 1 Trade/Tag erlaubt, Zustand nach dem ersten Trade gelöscht | Zähler kommt aus der Broker-Historie, kein zweiter Trade |
| Perioden-Referenz nach Neustart | Neustart in der Tagespause: mit offener Verlustposition und einem fremden EURUSD-Deal in der Pause; mit offener Verlustposition und einem Fill auf Gold zur Sitzungseröffnung, Rückkehr des EA 1–30 s später (einmal zusätzlich ohne abrufbare Tick-Historie); mit Swap-Buchungsdeals auf Gold um 00:00. Der Fill zur Eröffnung wird auch mit Sitzungstabellen geprüft, die vor dem ersten echten Tick öffnen. Außerdem Bonus-Konto mit Verlust-Trade am selben Tag, danach Zustandsverlust und Neustart; dasselbe mit noch veralteter M1-Historie, auch mit erstem Tick in derselben Minute wie der Verlust und zusätzlich ohne abrufbare Tick-Historie | Referenz = Equity beim ersten Tick (fremder Deal, Eröffnungs-Fill und Buchungsdeals ändern nichts, keine Sperre); der realisierte Tagesverlust zählt nach Zustandsverlust weiter, trotz Bonus und auch bei veralteter Historie |

**Unabhängige Prüfungen.** Der EA wurde in mehreren Runden adversariell geprüft: mehrere Prüfer mit
getrennten Schwerpunkten (Strategie, Ausstieg, Persistenz, Neustart, Numerik, MQL5-Vertrag); jeder
Befund wurde von einem zweiten Prüfer zu widerlegen versucht. Bestätigte Fehler wurden behoben und,
wo es ging, mit einem Szenario abgesichert, das mit der fehlerhaften Version **fehlschlägt** und mit
der korrigierten besteht (die letzten drei Szenarien und der Neustart-Vergleich sind so entstanden).

## 10. Synthetische Auswertung

> Künstliche Kursreihen, keine echten Gold-Ticks. Diese Auswertung prüft die **Mechanik**, nicht die
> Strategie. Ausführlich: `results/README.md`, vollständige Berichte: `results/synthetic/<welt>/report.md`.

Aufbau: 3,5 Jahre (2022.06–2025.12) je Welt, Abschlusstest = letzte 30 % (ab 2024.11.12).
Verglichen werden BASIS, EINGEFROREN und ADAPTIV für beide Exit-Modi, dazu Kostenstress.
Bewertet wird mit `gml_report.py` nach den festen Kriterien (a)–(e) aus Abschnitt 11.
Neu erzeugen: `tools/report/run_synth_eval.sh <ordner>`.

| Welt | Bedeutung | Exit | BASIS R/Signal | ADAPTIV R/Signal | ADAPTIV nimmt | Kriterien (a–e) | Urteil |
|---|---|---|---:|---:|---:|:---:|---|
| Null, Seed 11 | keine Vorhersagbarkeit | TR / FT | -0.108 / -0.094 | -0.051 / -0.023 | 146 / 142 von 350 | a-cd- / a-cd- | kein Vorteil |
| Null, Seed 12 | keine Vorhersagbarkeit | TR / FT | -0.106 / -0.115 | +0.012 / -0.014 | 77 / 15 von 383 | abcd- / abcd- | kein Vorteil |
| Null, Seed 13 | keine Vorhersagbarkeit | TR / FT | -0.052 / -0.056 | = BASIS | alle 329 | --c-- / --c-- | kein Vorteil |
| Stufen-Edge, Seed 7 | UND-Regel (eng **und** liquide Zeit) | TR / FT | -0.209 / -0.210 | -0.131 / -0.131 | 271 von 364 | abcd- / abcd- | kein Vorteil |
| Glatter Edge, Seed 8 | linear lernbarer Effekt | TR / FT | -0.169 / -0.161 | **+0.083 / +0.067** | 68 / 66 von 361 | **abcde / abcde** | **robuster Vorteil** |
| Glatter Edge, Seed 7 | linear lernbarer Effekt | TR / FT | -0.260 / -0.246 | = BASIS | alle 317 | --c-- / --c-- | kein Vorteil (kein Modell angenommen) |

Was daraus folgt:

* **Keine Fehlalarme:** In den drei Welten ohne Vorhersagbarkeit meldet keine der sechs Prüfungen
  einen Vorteil. Das Gate im EA hat dort aber in zwei von drei Welten Modelle angenommen, die nur
  Zufall gelernt hatten:
  * Seed 11, Mai 2023: t = 3,98 bei TR, 2,46 bei FT. Diese Modelle scheitern im Abschlusstest an
    (b) und (e).
  * Seed 12: Die im Abschlusstest aktiven Modelle stammen bei TR aus dem Juli 2023, bei FT aus dem
    Oktober 2024. Sie erfüllen sogar (a)–(d), weil sie die verlierende Basisstrategie meist
    auslassen. Erst der Vergleich mit Zufallsfiltern gleicher Größe
    (e) lehnt sie ab.

  Dass das Gate im EA ein Modell annimmt, ist also noch kein Nachweis.
* **Positivkontrolle bestanden:** In der Welt mit linear lernbarem Effekt und Seed 8 findet der EA
  den Effekt vor dem Abschlusstest (September 2023, beide Exit-Modi) und hält ihn dort. Mit Lernen werden aus -0,17 R +0,08 R je Signal, der
  Drawdown fällt von 67 R auf 8 R. Das Tester-Konto steht bei +682 USD statt -1 232 USD
  (10 000 USD Start, TR).
* **Kein Automatismus:** Bei gleichem Effekt, aber anderem Kursverlauf (Seed 7), besteht kein
  Kandidat die Prüfung. Alle scheitern an zu wenigen Trades im Prüfteil. Die UND-Regel der
  Stufen-Welt bildet das lineare Modell nur unzureichend ab (Verbesserung, aber nicht besser als Zufall).
* Die Basisstrategie verliert in allen künstlichen Welten nach Kosten. Das liegt an den künstlichen
  Kursen und sagt nichts über echtes Gold.

**Folgerung: Standard bleibt `InpVariant = BASIS`.** Das Prüfverfahren funktioniert in beide Richtungen.
Ob Lernen auf echtem XAUUSD hilft und ob die Strategie dort profitabel ist, zeigt erst Abschnitt 11.

## 11. Echte Auswertung in MetaTrader 5

Die Auswertung, die eigentlich zählt, braucht MetaTrader 5 mit **echten Ticks** und mindestens
3 Jahren Historie. Ablauf (Details: `tester/README_TESTER.md`):

1. EA kompilieren (Abschnitt 2), Terminal schließen.
2. In PowerShell:
   `powershell -ExecutionPolicy Bypass -File tester\run_all_tests.ps1 -TerminalPath "C:\Program Files\MetaTrader 5\terminal64.exe" -Symbol XAUUSD -Years 3 -RunReport`
   Das Skript legt den Abschlusstest auf die letzten 30 % des Zeitraums, startet alle Varianten
   (Basis/Eingefroren/Adaptiv × Trend-Runner/Festes Ziel, plus Kostenstress) mit „Jeder Tick
   basierend auf echten Ticks“ und ruft danach den Bericht auf.
3. Bericht von Hand: `python tools\report\gml_report.py --runs "<Common>\Files\GML_Reports" --out bericht.md`.

Die fünf Kriterien für einen „robusten Vorteil“ stehen im Bericht **vor** den Zahlen und sind im
Werkzeug fest verankert: (a) ≥ +0.02 R/Signal gegenüber Basis, (b) gepaarter Bootstrap, untere
90 %-Grenze > 0, (c) Drawdown höchstens Basis + 2R, (d) Vorteil hält bei +0.10 Zusatzkosten,
(e) besser als 95 % von Zufallsfiltern, die gleich viele Signale nehmen. Fällt das Urteil negativ aus,
bleibt die Basisstrategie Standard. Zusätzlich sagt der Bericht, ob die empfohlene Variante überhaupt
**absolut** profitabel ist. Wichtig: Parameter nach Ansicht des Abschlusstests zu ändern entwertet ihn.

## 12. Grenzen und offene Punkte

* **Nicht mit MetaEditor kompiliert.** Der Übersetzer erzwingt eine strenge MQL5-Untermenge und
  nur dokumentierte Funktionen; trotzdem können MetaEditor-Fehler oder -Warnungen auftreten. Bitte
  die Kompilierausgabe prüfen.
* **Keine echten Kursdaten.** Alle Zahlen in Abschnitt 10 stammen aus künstlichen Kursreihen. Sie
  zeigen, dass Lernen, Prüfung und Auswertung richtig arbeiten, aber **nichts** darüber, ob die
  Strategie auf echtem Gold Geld verdient.
* **Emulation ≠ MetaTrader.** Annahmen der Emulation (Ausführung zum Tickpreis, Kommissionsmodell,
  Margin-Formel) stehen in `tools/mt5sim/README.md`. Außerdem ruft die Emulation `OnTick` für jeden
  Tick auf; MT5 verwirft dagegen Ticks, die eintreffen, während ein langer Handler läuft.
  `ERR_HISTORY_TIMEOUT` wird nur für `CopyTicks` über einen Szenario-Hook nachgebildet, nicht für
  `CopyTicksRange` und damit nicht für das Nachholen verpasster Ticks. Die Binärdateien (Zustand, Modelle,
  Datensatz) aus der Emulation sind nicht mit MT5 austauschbar (anderes Speicherlayout der Strukturen);
  der EA liest immer nur seine eigenen Dateien.
* **Lineares Modell.** Die Ridge-Regression kann Wechselwirkungen („nur wenn eng **und** in der
  liquiden Zeit“) nicht abbilden. In der künstlichen Welt mit genau so einer Regel (Stufen-Edge,
  Seed 7) wurde im Hauptszenario erst im August 2025, also im Abschlusstest, ein Modell angenommen.
  Es verbessert R je Signal um +0,08, ist aber nicht besser als Zufallsfilter gleicher Größe
  (p = 0,12) und bleibt im Minus (-0,13 R je Signal).
* **Begrenzte Aussagekraft.** Ein Jahr Abschlusstest liefert hier etwa 360 Basissignale; Vorteile
  unter rund 0.1 R je Signal sind damit kaum sicher nachzuweisen.
* **Nachholphase.** Signale, die in die Nachholphase nach einem Neustart oder in das erste
  Nachholen nach der Installation fallen, werden nur virtuell erfasst (keine Order).
* **Netting.** Bucht eine fremde Order nachträglich in die eigene Position, gilt der gemeinsame SL
  für das ganze Volumen; eine Notschließung schließt die Position ganz (Ereignis `FOREIGN_MERGE`).
* **Start-Equity nach verpasstem Periodenbeginn** ist geschätzt: schwebende Gewinne/Verluste zum
  Periodenbeginn sind unbekannt und fehlen in der Schätzung. Ob der Periodenbeginn verpasst wurde,
  erkennt der EA an zwei Dingen:
  * M1-Kerzen vor der aktuellen Minute;
  * Deals auf dem eigenen Symbol seit Periodenbeginn vor dem aktuellen Tick. Deals auf anderen Symbolen
    zählen nicht, weil diese auch in der Gold-Handelspause laufen. Buchungsdeals des Brokers
    (Swap durch Neueröffnung, Variation Margin, Split) zählen ebenfalls nicht.

  Hatte das Symbol in der Periode vor der aktuellen Minute noch keinen Tick, zählen nur Deals vor
  dieser Minute. Ein Fill auf dem Eröffnungstick steckt schon in der Equity beim ersten Tick, wie
  bei einem durchlaufenden EA. Nur wenn die Tick-Historie gerade nicht abrufbar ist und keinen Tick vor
  dieser Minute liefert, entscheidet stattdessen die Handelssitzung laut Brokereinstellung. Diese kann früher öffnen als der erste
  echte Tick, z. B. bei einer 24-Stunden-Tabelle oder einer verspäteten Öffnung an Feiertagen. Die
  erste Minute einer Periode gilt nie als verpasst.

  Ist die Historie direkt nach dem Terminalstart noch veraltet **und** gab es keinen solchen Deal,
  gilt die Equity beim ersten Tick als Referenz. Ein Verlust aus der Auszeit zählt dann nicht gegen
  die Tages- und Wochengrenze, wenn er nur schwebend ist (Position noch offen), auf anderen Symbolen
  entstand oder in der Eröffnungsminute der Sitzung realisiert wurde.
* **Tag und Woche** richten sich nach der Serverzeit des Brokers.
* `tester/run_all_tests.ps1` konnte hier nicht ausgeführt werden (kein Windows, kein Terminal).

---
Kein Anlagerat. Automatischer Handel kann zu Verlusten führen; erst auf Demo und mit eigener
Auswertung auf echten Kursdaten einsetzen.
