# GoldMomentumLearner – Echtdaten-Auswertung im MT5 Strategy Tester

Diese Anleitung beschreibt, wie der EA mit **realen Ticks** (Modell „Jeder Tick basierend auf realen
Ticks“) über drei Jahre Gold-M5-Historie getestet wird und wie aus den Ergebnissen der Bericht mit dem
**vorab festgelegten Urteil** entsteht: Bringt der Lernfilter gegenüber der Basisstrategie einen
robusten Vorteil – oder bleibt die Basisstrategie die Standardeinstellung?

Inhalt dieses Ordners:

| Datei | Zweck |
|---|---|
| `run_all_tests.ps1` | Startet alle Testerläufe nacheinander (berechnet Zeitraum und Abschlusstest, schreibt .ini/.set, ruft `terminal64.exe /config:` auf) |
| `GML_tester_template.ini` | Vorlage der Tester-Konfiguration (`[Tester]`-Abschnitt, Model=4, M5, 10 000 USD, Hebel 100) |
| `sets/*.set` | Eingabeparameter je Lauf (ASCII, `Name=Wert`, alle Inputs des EA mit exakten Namen) |
| `make_sets.py` | Erzeugt die .set-Dateien neu aus den Inputs von `GoldMomentumLearner.mq5` (`--check` prüft nur) |
| `generated/` | Arbeitsordner des Skripts (erzeugte .ini/.set-Kopien, `runs_summary.csv`, Bericht) – nicht versioniert |

## 1. Was getestet wird

Der Testzeitraum (Standard: die letzten 3 Jahre bis heute) wird chronologisch geteilt:

* **Lernphase** (erste 70 %): Der EA beobachtet jedes gültige Basissignal als virtuellen Trade,
  trainiert sein Ridge-Modell und prüft jedes Update am Gate. Echte Trades gibt es in dieser Phase
  nicht (`InpTradeOnlyHoldout=true`).
* **Abschlusstest** (letzte 30 %, Beginn `InpHoldoutStart`, 00:00 Serverzeit): Beim ersten Tick wird das
  dann aktive Modell als „eingefroren“ gesichert. Ab hier handelt der EA real (im Tester) und bewertet
  am Ende alle drei Politiken auf **denselben Basissignalen**.

Die drei Politiken:

| Variante | Bedeutung |
|---|---|
| BASELINE (BASIS) | Basisstrategie, jedes gültige Signal wird genommen |
| FROZEN (EINGEFROREN) | Filter mit dem bei Beginn des Abschlusstests eingefrorenen Modell |
| ADAPTIVE (ADAPTIV) | Filter mit dem weiterlernenden Modell (Updates auch im Abschlusstest) |

Jeder Lauf protokolliert die Entscheidungen **aller drei** Politiken für jedes Signal (das Lernen läuft
unabhängig von der ausgeführten Variante). Die Variante eines Laufs bestimmt nur, welche Politik im
Tester **real** handelt – deshalb gibt es je Exit-Modus drei Läufe, damit auch die realen Kontozahlen
jeder Variante vorliegen.

Die Läufe des Skripts:

| Lauf (.set) | Exit-Modus | Variante | Kosten |
|---|---|---|---|
| `GML_TR_BASELINE`, `GML_TR_FROZEN`, `GML_TR_ADAPTIVE` | Trend-Runner | Basis / Eingefroren / Adaptiv | Kommission 7/Lot, Slippage 0.05 |
| `GML_FT_BASELINE`, `GML_FT_FROZEN`, `GML_FT_ADAPTIVE` | Festes Ziel 3R | Basis / Eingefroren / Adaptiv | Kommission 7/Lot, Slippage 0.05 |
| `GML_TR_BASELINE_STRESS`, `GML_TR_ADAPTIVE_STRESS` | Trend-Runner | Basis / Adaptiv | **Kostenstress**: Kommission 14/Lot, Slippage 0.15 |
| `GML_FT_BASELINE_STRESS`, `GML_FT_ADAPTIVE_STRESS` | Festes Ziel 3R | Basis / Adaptiv | **Kostenstress**: Kommission 14/Lot, Slippage 0.15 |

Alle übrigen Eingaben stehen auf den Standardwerten des EA (DESIGN_SPEC §1). Das Panel ist im Tester
abgeschaltet (`InpShowPanel=false`), das ändert nichts an der Logik.

## 2. Voraussetzungen

* Windows mit **MetaTrader 5 (64 Bit)** und einem Konto bei einem Broker, der für das Goldsymbol
  **reale Tick-Historie** über den gesamten Zeitraum bereitstellt.
* Das Terminal muss sich mit gespeicherten Zugangsdaten am Handelsserver anmelden können (einmal
  manuell einloggen, „Passwort speichern“). Nur so lädt der Tester die Tick-Historie.
* Ausreichend Plattenplatz: drei Jahre Gold-Ticks belegen je nach Broker mehrere GB.
* Für den Bericht: **Python 3.9+** mit `numpy` und `pandas` (`python -m pip install numpy pandas`).
* PowerShell 5.1 (in Windows enthalten) oder PowerShell 7.

## 3. Symbol und Broker-Suffix

Broker benennen Gold unterschiedlich: `XAUUSD`, `XAUUSD.r`, `XAUUSDm`, `XAUUSD.pro`, `XAUUSD+`, `GOLD`,
`GOLD.i` … Den exakten Namen zeigt die Marktübersicht (Strg+U → Symbole). Er wird dem Skript mit
`-Symbol` **genau so** übergeben (inkl. Punkt/Suffix, Groß-/Kleinschreibung wie im Terminal).

* Der EA startet nur, wenn der Symbolname `XAU` oder `GOLD` enthält (`InpRequireGoldSymbol=true`).
* Alle Preisparameter sind in Preiseinheiten (USD je Unze) angegeben, nicht in Punkten – es spielt
  daher keine Rolle, ob das Symbol 2 oder 3 Nachkommastellen hat.
* **Kommission:** Die realen Testertrades zahlen die Kommission, die der Broker im Tester hinterlegt
  hat. `InpCommissionPerLot` (Standard 7 je Lot Round-Turn) modelliert die Kosten der virtuellen
  Beobachtungen und fließt in die Positionsgröße ein. Weicht die echte Kommission ab, beim Skript
  `-CommissionPerLot <Wert>` angeben (gilt für die Hauptläufe; die Stressläufe bleiben bei 14/Lot).
  Die Abweichung „real vs. virtuell“ im Bericht zeigt, ob die Kostenannahmen passen.
* Kontowährung ≠ USD ist möglich (der EA rechnet über `OrderCalcProfit`); für den Vergleich mit der
  simulierten Geldrechnung ist ein USD-Testkonto (Standard `-Currency USD`) am einfachsten.

## 4. Schritt für Schritt

1. **EA bereitstellen und kompilieren.** `GoldMomentumLearner.mq5` nach
   `<Datenordner>\MQL5\Experts\` kopieren (Datenordner: im Terminal *Datei → Dateiordner öffnen*) und im
   MetaEditor mit F7 kompilieren (0 Fehler). Alternativ übernimmt das Skript beides mit `-CompileEA`.
2. **Tick-Historie laden und prüfen.** Im Strategy Tester einmal manuell das Goldsymbol, M5,
   „Jeder Tick basierend auf realen Ticks“ und den Zeitraum wählen und einen kurzen Test starten. Der
   Tester lädt dabei die Ticks. Im MT5-Testbericht muss später die **Historienqualität 100 % reale
   Ticks** betragen; Lücken füllt MT5 sonst mit generierten Ticks – dann sind die Ergebnisse für den
   betroffenen Zeitraum keine Echtdaten-Ergebnisse.
3. **Terminal schließen.** Läuft dasselbe Terminal bereits, ignoriert es `/config` (das Skript bricht
   in diesem Fall mit einer Meldung ab).
4. **Skript starten** (PowerShell im Repository-Ordner):

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\tester\run_all_tests.ps1 `
       -TerminalPath "C:\Program Files\MetaTrader 5\terminal64.exe" -Symbol "XAUUSD"
   ```

   Wichtige Parameter:

   | Parameter | Standard | Bedeutung |
   |---|---|---|
   | `-TerminalPath` | – (Pflicht) | Pfad zu `terminal64.exe` |
   | `-Symbol` | `XAUUSD` | Goldsymbol inkl. Suffix |
   | `-EndDate` | heute | letzter Testtag (`-EndDate 2026-11-30`) |
   | `-Years` | 3 | Länge des Zeitraums in Jahren |
   | `-HoldoutFraction` | 0.30 | Anteil am Ende als Abschlusstest |
   | `-CommissionPerLot` | Wert der .set (7.0) | echte Broker-Kommission je Lot (Hauptläufe) |
   | `-Only` | alle | z. B. `-Only GML_TR_BASELINE,GML_TR_ADAPTIVE` |
   | `-SkipStress` | aus | Kostenstress-Läufe weglassen |
   | `-DataPath` / `-Portable` | automatisch | Datenordner (sonst über `origin.txt` gesucht) / Portable-Modus |
   | `-Deposit`, `-Currency`, `-Leverage` | 10000, USD, 100 | Testkonto |
   | `-TimeoutMinutes` | 720 | Abbruch eines hängenden Laufs |
   | `-CompileEA` | aus | EA aus dem Repository kopieren und kompilieren |
   | `-DryRun` | aus | nur Dateien schreiben und Befehle anzeigen |
   | `-RunReport` | aus | am Ende `gml_report.py` automatisch ausführen |
   | `-Utf16` | aus | .ini/.set als UTF-16 schreiben (falls das Terminal ASCII ignoriert) |

   Das Skript zeigt Zeitraum, Abschlusstest-Beginn (`InpHoldoutStart` in Sekunden seit 1970,
   Serverzeit) und die RunTags (`GML_<Datum>_<Uhrzeit>` bzw. `…_STRESS`) an, schreibt je Lauf die
   `.set` nach `<Datenordner>\MQL5\Profiles\Tester\` und die `.ini` nach `tester\generated\<Zeitstempel>\`
   und startet das Terminal für jeden Lauf. `ShutdownTerminal=1` beendet es nach jedem Test.
5. **Warten.** Ein Drei-Jahres-Test mit realen Ticks dauert je nach Rechner und Tickdichte von etwa
   einer bis zu mehreren Stunden pro Lauf. Nach jedem Lauf prüft das Skript, ob der Ergebnisordner
   existiert, `summary.txt` vorhanden ist und `InpHoldoutStart` korrekt übernommen wurde
   (Status `OK`, sonst `KEIN_ERGEBNIS`, `OHNE_SUMMARY`, `HOLDOUT_FALSCH` oder `TIMEOUT`).
6. **Ergebnisse finden.**
   * Journale des EA (je Lauf ein Ordner mit `summary.txt`, `observations.csv`, `signals.csv`,
     `executions.csv`, `models.csv`, `events.csv`, `run_info.csv`, `model_v*.txt`):
     `%APPDATA%\MetaQuotes\Terminal\Common\Files\GML_Reports\<RunTag>_<TR|FT>_<BASE|FROZEN|ADAPT>_<Nonce>\`
   * MT5-Testberichte (HTML): `<Datenordner>\reports\<RunTag>_<Lauf>.htm`
   * Laufliste: `tester\generated\<Zeitstempel>\runs_summary.csv`
7. **Bericht erstellen.** Der genaue Befehl wird am Ende ausgegeben, z. B.:

   ```powershell
   python tools\report\gml_report.py `
       --runs "$env:APPDATA\MetaQuotes\Terminal\Common\Files\GML_Reports\GML_20261202_1430_*" `
       --out bericht.md --json bericht.json
   ```

   `--runs` akzeptiert Lauf-Ordner, den Eltern-Ordner `GML_Reports` (dann werden **alle** darin
   gefundenen Läufe ausgewertet) und Muster mit `*` (das Werkzeug expandiert sie selbst). Mit
   `--holdout-start "yyyy.mm.dd hh:mi"` lässt sich der Beginn des Abschlusstests überschreiben
   (Standard: aus `run_info.csv`); `--strict` liefert Exit-Code 3, wenn der Abgleich mit `summary.txt`
   eine nicht durch Rundung erklärbare Abweichung findet.

   Ohne MetaTrader (Linux, CI) lassen sich dieselben .set-Dateien mit dem Simulator `tools/mt5sim`
   gegen synthetische Ticks prüfen (nur Funktionstest der Kette EA → Journale → Bericht, **kein**
   Ersatz für reale Ticks):

   ```bash
   tools/mt5sim/build/release/mt5sim_GoldMomentumLearner backtest --from 2024.01.01 --to 2025.07.01 \
       --world edge --seed 7 --out runs/TR_ADAPTIVE --set tester/sets/GML_TR_ADAPTIVE.set \
       --input "InpHoldoutStart=2025.01.13 00:00" --input InpRunTag=SIM
   python3 tools/report/gml_report.py --runs runs --out bericht.md
   ```

   Der Bericht findet die Journale unter `<out>/sim/common/Files/GML_Reports/…`, ignoriert die
   identische Kopie in der Tester-Sandbox (`…/GMLT/…`) und gleicht zusätzlich die Kontozahlen aus
   `summary.txt` mit der `account_report.json` des Simulators ab (Gewinn, Trades, Equity-DD in Geld,
   Startkapital). Der Profitfaktor wird dabei bewusst nicht verglichen: `TesterStatistics` rechnet je
   Deal (Einstiegskommissionen zählen als Verlust), der Simulator-Bericht je abgeschlossenem Trade.

### Manueller Lauf ohne Skript

Strategy Tester: Experte `GoldMomentumLearner`, Symbol, Zeitraum M5, Modell „Jeder Tick basierend auf
realen Ticks“, Datum von/bis, Einzahlung 10 000 USD, Hebel 1:100, Optimierung aus, Vorwärtstest aus.
Reiter *Parameter* → Rechtsklick *Laden* → `tester\sets\GML_TR_ADAPTIVE.set` (usw.), danach
`InpHoldoutStart` auf den Beginn der letzten 30 % des Zeitraums (00:00) und `InpRunTag` auf eine
Kennung setzen. In den Vorlagen steht `InpHoldoutStart=0` – ohne Abschlusstest wird **keine**
`summary.txt` geschrieben und das Urteil ist nicht gültig.

## 5. Der Bericht und seine Interpretation

Der Bericht (`gml_report.py`) gruppiert die Läufe nach identischen Strategie- und Kosteneingaben zu
Szenarien (je Exit-Modus ein Hauptszenario und ggf. ein Kostenstress-Szenario) und enthält je Szenario:

* **Portfolio-Simulation im Abschlusstest** für BASIS, EINGEFROREN und ADAPTIV mit exakt den Regeln des
  EA-Gates (DESIGN_SPEC §7.5): max. eine offene Position, max. Trades je Tag, Tages-/Wochensperre in R
  (aus Risiko-%: 1 %/0.25 % = −4 R am Tag, 2.5 %/0.25 % = −10 R je Woche), ausgelassene oder blockierte
  Signale zählen 0 R.
  * *Basissignale*: alle gültigen Signale im Abschlusstest (gleiche Basis für alle Varianten).
  * *R/Signal*: Summe R ÷ Anzahl Basissignale – die zentrale Kennzahl. Ein Filter, der viele Signale
    auslässt, kann eine hohe Trefferquote haben und trotzdem weniger R je Signal liefern.
  * *Profitfaktor*, *Max-DD (R)* auf der kumulierten R-Kurve, *Netto (Geld, sim.)* und *Max.
    Equity-DD %* mit Zinseszins (`Kapital × (1 + Risiko% × R)` je Trade, Intra-Trade-Tief über `mae_r`).
* **Reale Kontozahlen** der jeweils ausgeführten Variante (Gewinn, PF, Trades, Equity-DD aus den
  `TesterStatistics` in `summary.txt`) neben der Simulation. Abweichungen entstehen durch echte Fills,
  Lotrundung, die Equity-basierten Sperren des EA (inkl. offener Verluste) und das Testende.
* **Vom Lernfilter ausgelassene Signale**, getrennt in profitable (entgangene Gewinne) und
  unprofitable (vermiedene Verluste), mit Summe R und den jeweils 10 größten Fällen (Zeit, Richtung,
  netto R, Modellvorhersage).
* **Kostensensitivität**: R je Signal bei +0.00/+0.05/+0.10/+0.20/+0.30 Preis Zusatzkosten je Trade
  (`netto R − Zusatz/Risikodistanz`) und bei doppelter Kommission, für alle Varianten.
* **Gepaarter Bootstrap** der Differenz je Signal gegenüber BASIS.
* **Modell-Updates**: Prüfungen und Annahmen gesamt und im Abschlusstest, Ablehnungsgründe.
* **Fill-Abweichung real vs. virtuell** aus `executions.csv` (reales R − virtuelles R je Trade,
  Einstiegs-/Ausstiegspreis gegenüber dem modellierten Fill). Systematisch negative Werte bedeuten,
  dass die Kostenannahmen des EA zu optimistisch sind.
* **Abgleich mit `summary.txt`**: Alle Kennzahlen, die der EA selbst in `OnTester` berechnet, werden in
  Python aus den CSV-Journalen nachgerechnet; Differenzen > 1e-6 werden markiert und danach
  eingeordnet, ob sie durch die Druckgenauigkeit der CSV (netto R mit 4 Nachkommastellen) erklärbar
  sind (`RUNDUNG`) oder nicht (`ABWEICHUNG`).

## 6. Vorab festgelegte Kriterien (Urteil)

Die Kriterien stehen im Bericht **vor** allen Zahlen und sind im Werkzeug fest verankert. Lernen hat für
einen Exit-Modus nur dann einen **robusten Vorteil**, wenn für ADAPTIV (oder EINGEFROREN) gegenüber BASIS
auf denselben Basissignalen des Abschlusstests alle fünf Bedingungen erfüllt sind:

| | Kriterium |
|---|---|
| (a) | R/Signal (Variante) − R/Signal (BASIS) ≥ **+0.02 R** |
| (b) | gepaarter Bootstrap (10 000 Ziehungen der Signale, fester Seed): untere Grenze des **90-%-Konfidenzintervalls** der Differenz je Signal **> 0** |
| (c) | Max-DD in R (Variante) ≤ Max-DD in R (BASIS) **+ 2 R** |
| (d) | der Vorteil bleibt bei **+0.10** Preis Zusatzkosten je Trade bestehen (Differenz nach (a) dann weiterhin ≥ +0.02 R) |
| (e) | echte Auswahl statt bloßem Weglassen: höchstens **5 %** von 2000 Zufallsfiltern, die jeweils **genauso viele** Basissignale zufällig nehmen (gleiche Portfolio-Simulation), erreichen ein R/Signal ≥ dem der Variante |

Kriterium (e) kam nach der Kalibrierung auf synthetischen Daten hinzu – vor jeder Auswertung echter
Kurse: In einer Welt ohne jede Vorhersagbarkeit erfüllte ein Modell (a)–(d) nur deshalb, weil es eine
durch Kosten verlierende Basisstrategie überwiegend ausließ.

Zusätzlich (getrennt vom Lernurteil) nennt der Bericht je Exit-Modus, ob die empfohlene Variante (erste Lernvariante, die alle
Kriterien erfüllt, sonst BASIS) im Abschlusstest **absolut** profitabel ist (R/Signal > 0, auch bei +0.10 Zusatzkosten). Ist sie es nicht,
ist der Test kein Beleg für einen Echtgeld-Einsatz – unabhängig davon, ob Lernen besser als BASIS war.

Ist für einen Exit-Modus keine Lernvariante in allen fünf Punkten erfolgreich, lautet das Urteil:
**kein robuster Vorteil gefunden – die Basisstrategie bleibt die Standardeinstellung.** Grundlage ist das
Hauptszenario des Exit-Modus; die Kostenstress-Läufe werden zusätzlich ausgewiesen (Robustheit), ändern
das Urteil aber nicht.

Hinweise zur Interpretation:

* Ein Ergebnis knapp über den Schwellen ist ein schwacher Beleg; die Kriterien sind Mindestanforderungen.
* Wenige Basissignale (Bericht warnt unter 100) machen jede Aussage unsicher – dann lieber den Zeitraum
  verlängern (`-Years`) als Parameter anzupassen.
* Parameter nach Ansicht des Abschlusstests zu ändern und erneut zu testen, entwertet den
  Abschlusstest (er wird dann Teil der Optimierung). Neue Parameter brauchen einen neuen, späteren
  Abschlusszeitraum.
* Ist das eingefrorene Modell „v0“ (bei Beginn des Abschlusstests war noch kein Modell akzeptiert), ist
  EINGEFROREN identisch mit BASIS.

## 7. Isolation der Testerläufe

* Jeder Testerlauf arbeitet in einem **eigenen, leeren Ordner** im Sandkasten des Tester-Agenten:
  `<Agent>\MQL5\Files\GMLT\<RunTag>_<Nonce>\` mit `Nonce = hex(GetTickCount64) + hex(Mikrosekunden)`.
  Wiederholte oder parallele Läufe teilen daher nie Zustand, Datensatz oder Modelle; jeder Lauf lernt
  ausschließlich aus seinen eigenen Beobachtungen.
* Der Tester-Lauf liest und schreibt **nie** den Live-Ordner `GML\<Broker>\<Login>\…` des Terminals und
  verwendet für Zustand/Modelle nie `FILE_COMMON`.
* Erst am Ende (`OnTester`) werden **Kopien** der Journale nach `Common\Files\GML_Reports\…` geschrieben,
  damit man sie findet. Ein Live-EA liest `GML_Reports` nie.
* Im Tester gibt es kein Nachsimulieren der Historie (Bootstrap/Backfill/Catch-up sind nur live aktiv);
  `InpBootstrapDays` ist dort wirkungslos.
* Optimierungsläufe kopieren nichts nach `GML_Reports`; für die Bewertung nur Einzeltests verwenden.
* Lokale Agenten verwenden (`UseLocal=1`, Cloud/Remote aus) – die Sandkästen liegen dann unter
  `%APPDATA%\MetaQuotes\Tester\<ID>\Agent-127.0.0.1-300x\MQL5\Files\GMLT\`. Alte `GMLT`-Ordner können
  gefahrlos gelöscht werden.
* Ein auf demselben Rechner laufender Live-EA wird nicht beeinflusst (anderer Ordner); das Terminal,
  das die Tests ausführt, muss aber während der Tests geschlossen sein.

## 8. Fehlersuche

| Symptom | Ursache / Abhilfe |
|---|---|
| Terminal öffnet sich, startet aber keinen Test | Terminal lief bereits, oder die .ini wurde nicht gelesen → Terminal schließen, erneut versuchen; ggf. `-Utf16` |
| Status `HOLDOUT_FALSCH` | Das Terminal hat `InpHoldoutStart` aus der .set nicht übernommen (Datumsformat). Wert in `run_info.csv` (`InpHoldoutStartText`) prüfen; ggf. im Parameter-Reiter manuell setzen |
| Status `KEIN_ERGEBNIS` | Test vorzeitig beendet oder EA nicht gestartet: Journal/Agent-Log prüfen (Zeilen `GML\|INIT_…`), Symbolname, Kompilierung |
| `GML\|INIT_PARAMETERS_INCORRECT\|…` im Journal | ungültige Eingabe; die Meldung nennt den Parameter |
| Hebel wird nicht übernommen | in manchen Builds `-Leverage "1:100"` verwenden |
| Historienqualität < 100 % | Broker liefert nicht für den ganzen Zeitraum reale Ticks → kürzeren Zeitraum (`-Years`) oder anderen Broker verwenden |
| Bericht meldet `ABWEICHUNG` | Nachrechnung und EA-Zusammenfassung stimmen nicht überein – Lauf und Journale prüfen, bevor Ergebnisse verwendet werden |
| Sehr lange Laufzeit | normal bei realen Ticks; `-TimeoutMinutes` erhöhen, Läufe mit `-Only` aufteilen |

Nach Änderungen an den Inputs des EA die .set-Vorlagen mit `python tester/make_sets.py` neu erzeugen
(die Unit-Tests in `tools/report/test_gml_report.py` prüfen, dass die .set-Dateien exakt die Inputs des
EA enthalten).
