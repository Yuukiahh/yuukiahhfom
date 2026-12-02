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
>   ausgeführt: Backtests, Live-Betrieb mit Abstürzen/Neustarts, neun Fehlerfall-Szenarien,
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
| `tools/mt5sim/` | MT5-Emulation (Übersetzer `.mq5` → C++, Broker-Simulation, Szenarien, Tests) |
| `results/` | Berichte der synthetischen Auswertung aus dieser Umgebung |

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
  1.5 ATR vom besten Kurs; im **Festen Ziel** liegt ein Broker-TP bei +3R (nach dem Fill einmalig auf
  den echten Einstieg korrigiert).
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
  Grid, kein Nachkaufen.
* Tages-/Wochensperre bei 1 % / 2.5 % Verlust gegen die Equity zum Tages-/Wochenbeginn
  (Servertag, Woche ab Montag), **inklusive offener Verluste**; die Sperre und die Referenzwerte
  überstehen Neustarts. Offene Positionen werden weiter verwaltet.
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
  `CopyTicksRange` nachgeholt, ohne doppelte Beobachtungen oder Trades.
* Strategietester: eigener Ordner je Lauf (`GMLT\<RunTag>_<Nonce>\` in der Agent-Sandbox), nie
  Live-Daten; am Ende werden Bericht und Journale nach `Common\Files\GML_Reports\` kopiert.

## 8. Chart-Panel und Journale

Das Panel zeigt: Modellstatus (aktive Version oder „Basisstrategie“), Anzahl Lernbeispiele,
letzte Prüfung und deren Ergebnis, geschätztes Netto-R des letzten Signals, Einstiegs- oder
Ablehnungsgrund, Sperren, sowie beim offenen Trade aktuelles R, SL und bestätigte (bzw.
ausstehende) Stufe. Journale (CSV) im Datenordner: `signals`, `observations`, `executions`,
`models`, `events`, `run_info` (Spalten: Spezifikation §10).

## 9. Was hier getestet wurde

<!-- RESULTS:TESTS -->

## 10. Synthetische Auswertung

<!-- RESULTS:SYNTH -->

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

<!-- RESULTS:LIMITS -->

---
Kein Anlagerat. Automatischer Handel kann zu Verlusten führen; erst auf Demo und mit eigener
Auswertung auf echten Kursdaten einsetzen.
