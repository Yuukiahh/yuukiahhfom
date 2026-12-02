# GoldMomentumLearner - Auswertungsbericht

Erstellt 2026-12-02 04:15:51 mit gml_report.py 1.0 aus 10 Lauf-Ordner(n).

## 1. Vorab festgelegte Bewertungskriterien

Lernen hat für einen Exit-Modus **nur dann** einen robusten Vorteil, wenn für ADAPTIV (oder EINGEFROREN) gegenüber BASIS auf denselben Basissignalen des Abschlusstests **alle fünf** Bedingungen gelten:

* **(a)** R je Basissignal (Variante) - R je Basissignal (BASIS) >= **+0.02 R**;
* **(b)** gepaarter Bootstrap (10000 Ziehungen der Signale mit Zurücklegen, fester Seed 5260517): untere Grenze des 90-%-Konfidenzintervalls der mittleren Differenz je Signal **> 0**;
* **(c)** maximaler Drawdown in R (Variante) <= maximaler Drawdown in R (BASIS) **+ 2 R**;
* **(d)** der Vorteil bleibt bei **+0.10 Preis-Zusatzkosten je Trade** bestehen (Differenz nach (a) auch dann >= +0.02 R je Signal);
* **(e)** echte Auswahl statt bloßem Weglassen: die Variante schlägt 2000 Zufallsfilter, die jeweils **genauso viele** Basissignale zufällig nehmen (gleiche Portfolio-Simulation, fester Seed 5260517): Anteil der Zufallsfilter mit R/Signal >= Variante **<= 0.05**. Nimmt die Variante kein oder jedes Signal, gilt (e) als nicht erfüllt.

Kriterium (e) wurde nach der Kalibrierung auf synthetischen Daten ohne Vorhersagbarkeit ergänzt (dort bestand ein Modell (a)-(d), nur weil es eine durch Kosten verlierende Basisstrategie überwiegend ausließ) - vor jeder Auswertung echter Kursdaten.

Andernfalls gilt: **kein robuster Vorteil des Lernens - die Basisstrategie bleibt die Standardeinstellung.** Grundlage ist je Exit-Modus das Hauptszenario (niedrigste Kosten); Kostenstress-Szenarien werden zusätzlich ausgewiesen, ändern das Urteil aber nicht. Die Kriterien sind im Werkzeug fest verankert (keine Kommandozeilenoption) und werden hier **vor** den Ergebnissen genannt.

Unabhängig vom Lernurteil weist der Bericht aus, ob die jeweils empfohlene Variante (die erste Lernvariante, die alle Kriterien erfüllt, sonst BASIS) im Abschlusstest überhaupt profitabel ist (R/Signal > 0, auch bei +0.10 Zusatzkosten). Ist sie es nicht, ist der Abschlusstest kein Beleg für einen Echtgeld-Einsatz.

Alle Varianten werden mit derselben Portfolio-Simulation (DESIGN_SPEC §7.5) bewertet: max. eine Position, max. Trades je Tag, Tages-/Wochensperre in R aus Risiko-%, ausgelassene oder blockierte Signale = 0 R, Drawdown auf der kumulierten R-Kurve in Exit-Reihenfolge.

## 2. Urteil

**Trend-Runner (TR): kein robuster Vorteil des Lernens gefunden - die Basisstrategie bleibt Standard.**

| Kriterium (329 Basissignale) | Schwelle | ADAPTIV | EINGEFROREN |
|---|---|---:|---:|
| (a) Differenz R/Signal ggü. BASIS | >= +0.02 | +0.0000 (**NEIN**) | +0.0000 (**NEIN**) |
| (b) 90-%-KI der Differenz je Signal | untere Grenze > 0 | [+0.0000; +0.0000] (**NEIN**) | [+0.0000; +0.0000] (**NEIN**) |
| (c) Max-DD in R (BASIS 41.32) | <= BASIS + 2 R | 41.32 (ja) | 41.32 (ja) |
| (d) Differenz R/Signal bei +0.10 Kosten | >= +0.02 | +0.0000 (**NEIN**) | +0.0000 (**NEIN**) |
| (e) Zufallsfilter gleicher Größe (2000) | Anteil >= Variante <= 0.05 | nimmt 329/329 (NEIN) | nimmt 329/329 (NEIN) |
| **Alle Kriterien erfüllt** |  | nein | nein |

**Absolut: Auch die empfohlene Variante BASIS ist im Abschlusstest NICHT profitabel (R/Signal -0.0519, bei +0.10 Kosten -0.0700) - kein Beleg für einen Echtgeld-Einsatz.**

**Festes Ziel (FT): kein robuster Vorteil des Lernens gefunden - die Basisstrategie bleibt Standard.**

| Kriterium (329 Basissignale) | Schwelle | ADAPTIV | EINGEFROREN |
|---|---|---:|---:|
| (a) Differenz R/Signal ggü. BASIS | >= +0.02 | +0.0000 (**NEIN**) | +0.0000 (**NEIN**) |
| (b) 90-%-KI der Differenz je Signal | untere Grenze > 0 | [+0.0000; +0.0000] (**NEIN**) | [+0.0000; +0.0000] (**NEIN**) |
| (c) Max-DD in R (BASIS 42.34) | <= BASIS + 2 R | 42.34 (ja) | 42.34 (ja) |
| (d) Differenz R/Signal bei +0.10 Kosten | >= +0.02 | +0.0000 (**NEIN**) | +0.0000 (**NEIN**) |
| (e) Zufallsfilter gleicher Größe (2000) | Anteil >= Variante <= 0.05 | nimmt 329/329 (NEIN) | nimmt 329/329 (NEIN) |
| **Alle Kriterien erfüllt** |  | nein | nein |

**Absolut: Auch die empfohlene Variante BASIS ist im Abschlusstest NICHT profitabel (R/Signal -0.0556, bei +0.10 Kosten -0.0738) - kein Beleg für einen Echtgeld-Einsatz.**

**Gesamt: Es wurde kein robuster Vorteil des Lernfilters gefunden. Die Basisstrategie (BASELINE) bleibt die Standardeinstellung.**

Abgleich mit summary.txt: 168 Wert(e) mit Differenz > 1e-06, davon 0 nicht durch die CSV-Rundung erklärbar (Details je Szenario).

## 3. Datengrundlage

| Lauf-Ordner | RunTag | Exit | ausgef. Variante | Symbol | Abschlusstest ab (EA) | Beob. | echte Trades | Modellprüf. | Komm./Slip. | summary.txt | account_report |
|---|---|---|---|---|---|---:|---:|---:|---|---|---|
| null13_FT_ADAPT_AC32FE8091 | null13 | FT | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1099 | 273 | 8 | 7.00 / 0.05 | ja | ja |
| null13_FT_ADAPT_AC6A138484 | null13 | FT | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1099 | 276 | 8 | 14.00 / 0.15 | ja | ja |
| null13_FT_BASE_ABFD5F85D3 | null13 | FT | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1099 | 273 | 8 | 7.00 / 0.05 | ja | ja |
| null13_FT_BASE_AC6A189732 | null13 | FT | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1099 | 276 | 8 | 14.00 / 0.15 | ja | ja |
| null13_FT_FROZEN_AC32FE80F0 | null13 | FT | EINGEFROREN | XAUUSD.r | 2024.11.12 00:00 | 1099 | 273 | 8 | 7.00 / 0.05 | ja | ja |
| null13_TR_ADAPT_ABC688A66C | null13 | TR | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1099 | 272 | 8 | 7.00 / 0.05 | ja | ja |
| null13_TR_ADAPT_ABFD5F869D | null13 | TR | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1099 | 276 | 8 | 14.00 / 0.15 | ja | ja |
| null13_TR_BASE_AB8D9C1481B | null13 | TR | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1099 | 272 | 8 | 7.00 / 0.05 | ja | ja |
| null13_TR_BASE_ABC67E8208 | null13 | TR | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1099 | 276 | 8 | 14.00 / 0.15 | ja | ja |
| null13_TR_FROZEN_AB8D9C1498D | null13 | TR | EINGEFROREN | XAUUSD.r | 2024.11.12 00:00 | 1099 | 272 | 8 | 7.00 / 0.05 | ja | ja |

Hinweis: Jeder Lauf protokolliert ALLE drei Politiken (BASIS, EINGEFROREN, ADAPTIV) für jedes Basissignal, da der Lernprozess unabhängig von der ausgeführten Variante läuft. Läufe mit identischen Strategie-/Kosteneingaben bilden ein Szenario; die virtuelle Auswertung nutzt den Referenzlauf, die übrigen werden auf Gleichheit geprüft. Reale Kontozahlen stammen je Variante aus dem Lauf, der diese Variante ausgeführt hat.

## 4. Trend-Runner (TR) - Hauptszenario - Kommission 7.00/Lot, Slippage 0.05

Referenzlauf `null13_TR_BASE_AB8D9C1481B` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 13:10 bis 2025.11.28 14:15) | **329 Basissignale** (von 1099 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 4.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 329 | 329 | 272 | 57 | -17.06 | -0.0519 | 0.89 | 41.32 | -433.72 | 0.9566 | 10.06 |
| EINGEFROREN | 329 | 329 | 272 | 57 | -17.06 | -0.0519 | 0.89 | 41.32 | -433.72 | 0.9566 | 10.06 |
| ADAPTIV | 329 | 329 | 272 | 57 | -17.06 | -0.0519 | 0.89 | 41.32 | -433.72 | 0.9566 | 10.06 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 57 | 0 | 0 | 0 | 0 |
| EINGEFROREN | 57 | 0 | 0 | 0 | 0 |
| ADAPTIV | 57 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.
* ADAPTIV: Im Abschlusstest war nie ein akzeptiertes Modell aktiv - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 329

### 4.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null13_TR_BASE_AB8D9C1481B | BASIS | -327.22 | 0.90 | 272 | 8.59 | 272 | -327.22 | -17.13 | 272 | -17.06 | -433.72 |
| null13_TR_FROZEN_AB8D9C1498D | EINGEFROREN | -327.22 | 0.90 | 272 | 8.59 | 272 | -327.22 | -17.13 | 272 | -17.06 | -433.72 |
| null13_TR_ADAPT_ABC688A66C | ADAPTIV | -327.22 | 0.90 | 272 | 8.59 | 272 | -327.22 | -17.13 | 272 | -17.06 | -433.72 |

summary.txt und account_report.json stimmen überein (null13_TR_BASE_AB8D9C1481B: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null13_TR_FROZEN_AB8D9C1498D: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null13_TR_ADAPT_ABC688A66C: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 4.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 0 | 0 | +0.00 | 0 | +0.00 | +0.00 |
| EINGEFROREN | 0 | 0 | +0.00 | 0 | +0.00 | +0.00 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

keine

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

keine

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

keine

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

keine

### 4.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.0519 | -0.0609 | -0.0700 | -0.0881 | -0.1062 | -0.0645 |
| EINGEFROREN | -0.0519 | -0.0609 | -0.0700 | -0.0881 | -0.1062 | -0.0645 |
| ADAPTIV | -0.0519 | -0.0609 | -0.0700 | -0.0881 | -0.1062 | -0.0645 |
| ADAPTIV - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 4.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 329 | +0.0000 | +0.0000 | +0.0000 | 1.000 |
| EINGEFROREN | 329 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 4.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 8 | 0 | 8 |
| im Abschlusstest | 3 | 0 | 3 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_VS_BASE | 1 | 0 |
| TRADES_CAND | 7 | 3 |

### 4.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null13_TR_BASE_AB8D9C1481B | BASIS | 272 | 272 | -0.0002 | -0.0004 | 0.0002 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null13_TR_FROZEN_AB8D9C1498D | EINGEFROREN | 272 | 272 | -0.0002 | -0.0004 | 0.0002 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null13_TR_ADAPT_ABC688A66C | ADAPTIV | 272 | 272 | -0.0002 | -0.0004 | 0.0002 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* null13_TR_BASE_AB8D9C1481B: Schließgründe SL 272; rekonstruiert: 0
* null13_TR_FROZEN_AB8D9C1498D: Schließgründe SL 272; rekonstruiert: 0
* null13_TR_ADAPT_ABC688A66C: Schließgründe SL 272; rekonstruiert: 0

### 4.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|
| null13_TR_BASE_AB8D9C1481B | BASIS | 272 | 1 | 56 | 38 | 34 | 15 |
| null13_TR_FROZEN_AB8D9C1498D | EINGEFROREN | 272 | 1 | 56 | 38 | 34 | 15 |
| null13_TR_ADAPT_ABC688A66C | ADAPTIV | 272 | 1 | 56 | 38 | 34 | 15 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| null13_TR_BASE_AB8D9C1481B | FROZEN_SNAPSHOT 1 |
| null13_TR_FROZEN_AB8D9C1498D | FROZEN_SNAPSHOT 1 |
| null13_TR_ADAPT_ABC688A66C | FROZEN_SNAPSHOT 1 |

### 4.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| null13_TR_FROZEN_AB8D9C1498D | 329 / 329 | 0 | 0 | 0.000000 | 0 | 0 | ja |
| null13_TR_ADAPT_ABC688A66C | 329 / 329 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 4.10 Abgleich mit summary.txt des EA

* null13_TR_BASE_AB8D9C1481B: 67 Werte verglichen, 15 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null13_TR_FROZEN_AB8D9C1498D: 67 Werte verglichen, 15 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null13_TR_ADAPT_ABC688A66C: 67 Werte verglichen, 15 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| null13_TR_BASE_AB8D9C1481B | BASELINE.total_r | -17.060500 | -17.060433 | 6.70e-05 | 1.36e-02 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | BASELINE.max_dd_r | 41.323300 | 41.323092 | 2.08e-04 | 2.72e-02 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | BASELINE.sim_max_equity_dd_pct | 10.060107 | 10.060000 | 1.00e-04 | 3.68e-03 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | BASELINE.cost1_total_r | -23.025338 | -23.025270 | 6.80e-05 | 1.37e-02 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | BASELINE.cost2_total_r | -34.955013 | -34.954946 | 6.70e-05 | 1.38e-02 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | FROZEN.total_r | -17.060500 | -17.060433 | 6.70e-05 | 1.36e-02 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | FROZEN.max_dd_r | 41.323300 | 41.323092 | 2.08e-04 | 2.72e-02 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | FROZEN.sim_max_equity_dd_pct | 10.060107 | 10.060000 | 1.00e-04 | 3.68e-03 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | FROZEN.cost1_total_r | -23.025338 | -23.025270 | 6.80e-05 | 1.37e-02 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | FROZEN.cost2_total_r | -34.955013 | -34.954946 | 6.70e-05 | 1.38e-02 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | ADAPTIVE.total_r | -17.060500 | -17.060433 | 6.70e-05 | 1.36e-02 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | ADAPTIVE.max_dd_r | 41.323300 | 41.323092 | 2.08e-04 | 2.72e-02 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | ADAPTIVE.sim_max_equity_dd_pct | 10.060107 | 10.060000 | 1.00e-04 | 3.68e-03 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | ADAPTIVE.cost1_total_r | -23.025338 | -23.025270 | 6.80e-05 | 1.37e-02 | RUNDUNG |
| null13_TR_BASE_AB8D9C1481B | ADAPTIVE.cost2_total_r | -34.955013 | -34.954946 | 6.70e-05 | 1.38e-02 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | BASELINE.total_r | -17.060500 | -17.060433 | 6.70e-05 | 1.36e-02 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | BASELINE.max_dd_r | 41.323300 | 41.323092 | 2.08e-04 | 2.72e-02 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | BASELINE.sim_max_equity_dd_pct | 10.060107 | 10.060000 | 1.00e-04 | 3.68e-03 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | BASELINE.cost1_total_r | -23.025338 | -23.025270 | 6.80e-05 | 1.37e-02 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | BASELINE.cost2_total_r | -34.955013 | -34.954946 | 6.70e-05 | 1.38e-02 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | FROZEN.total_r | -17.060500 | -17.060433 | 6.70e-05 | 1.36e-02 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | FROZEN.max_dd_r | 41.323300 | 41.323092 | 2.08e-04 | 2.72e-02 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | FROZEN.sim_max_equity_dd_pct | 10.060107 | 10.060000 | 1.00e-04 | 3.68e-03 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | FROZEN.cost1_total_r | -23.025338 | -23.025270 | 6.80e-05 | 1.37e-02 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | FROZEN.cost2_total_r | -34.955013 | -34.954946 | 6.70e-05 | 1.38e-02 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | ADAPTIVE.total_r | -17.060500 | -17.060433 | 6.70e-05 | 1.36e-02 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | ADAPTIVE.max_dd_r | 41.323300 | 41.323092 | 2.08e-04 | 2.72e-02 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | ADAPTIVE.sim_max_equity_dd_pct | 10.060107 | 10.060000 | 1.00e-04 | 3.68e-03 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | ADAPTIVE.cost1_total_r | -23.025338 | -23.025270 | 6.80e-05 | 1.37e-02 | RUNDUNG |
| null13_TR_FROZEN_AB8D9C1498D | ADAPTIVE.cost2_total_r | -34.955013 | -34.954946 | 6.70e-05 | 1.38e-02 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | BASELINE.total_r | -17.060500 | -17.060433 | 6.70e-05 | 1.36e-02 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | BASELINE.max_dd_r | 41.323300 | 41.323092 | 2.08e-04 | 2.72e-02 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | BASELINE.sim_max_equity_dd_pct | 10.060107 | 10.060000 | 1.00e-04 | 3.68e-03 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | BASELINE.cost1_total_r | -23.025338 | -23.025270 | 6.80e-05 | 1.37e-02 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | BASELINE.cost2_total_r | -34.955013 | -34.954946 | 6.70e-05 | 1.38e-02 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | FROZEN.total_r | -17.060500 | -17.060433 | 6.70e-05 | 1.36e-02 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | FROZEN.max_dd_r | 41.323300 | 41.323092 | 2.08e-04 | 2.72e-02 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | FROZEN.sim_max_equity_dd_pct | 10.060107 | 10.060000 | 1.00e-04 | 3.68e-03 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | FROZEN.cost1_total_r | -23.025338 | -23.025270 | 6.80e-05 | 1.37e-02 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | FROZEN.cost2_total_r | -34.955013 | -34.954946 | 6.70e-05 | 1.38e-02 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | ADAPTIVE.total_r | -17.060500 | -17.060433 | 6.70e-05 | 1.36e-02 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | ADAPTIVE.max_dd_r | 41.323300 | 41.323092 | 2.08e-04 | 2.72e-02 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | ADAPTIVE.sim_max_equity_dd_pct | 10.060107 | 10.060000 | 1.00e-04 | 3.68e-03 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | ADAPTIVE.cost1_total_r | -23.025338 | -23.025270 | 6.80e-05 | 1.37e-02 | RUNDUNG |
| null13_TR_ADAPT_ABC688A66C | ADAPTIVE.cost2_total_r | -34.955013 | -34.954946 | 6.70e-05 | 1.38e-02 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 5. Trend-Runner (TR) - Kostenstress - Kommission 14.00/Lot, Slippage 0.15

Referenzlauf `null13_TR_BASE_ABC67E8208` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 13:10 bis 2025.11.28 14:15) | **329 Basissignale** (von 1099 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 5.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 329 | 329 | 273 | 56 | -40.57 | -0.1233 | 0.75 | 54.93 | -978.98 | 0.9021 | 13.07 |
| EINGEFROREN | 329 | 329 | 273 | 56 | -40.57 | -0.1233 | 0.75 | 54.93 | -978.98 | 0.9021 | 13.07 |
| ADAPTIV | 329 | 329 | 273 | 56 | -40.57 | -0.1233 | 0.75 | 54.93 | -978.98 | 0.9021 | 13.07 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 56 | 0 | 0 | 0 | 0 |
| EINGEFROREN | 56 | 0 | 0 | 0 | 0 |
| ADAPTIV | 56 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.
* ADAPTIV: Im Abschlusstest war nie ein akzeptiertes Modell aktiv - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 329

### 5.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null13_TR_BASE_ABC67E8208 | BASIS | -883.91 | 0.74 | 276 | 11.69 | 276 | -883.91 | -40.01 | 273 | -40.57 | -978.98 |
| null13_TR_ADAPT_ABFD5F869D | ADAPTIV | -883.91 | 0.74 | 276 | 11.69 | 276 | -883.91 | -40.01 | 273 | -40.57 | -978.98 |

summary.txt und account_report.json stimmen überein (null13_TR_BASE_ABC67E8208: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null13_TR_ADAPT_ABFD5F869D: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 5.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 0 | 0 | +0.00 | 0 | +0.00 | +0.00 |
| EINGEFROREN | 0 | 0 | +0.00 | 0 | +0.00 | +0.00 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

keine

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

keine

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

keine

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

keine

### 5.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.1233 | -0.1322 | -0.1410 | -0.1587 | -0.1765 | -0.1481 |
| EINGEFROREN | -0.1233 | -0.1322 | -0.1410 | -0.1587 | -0.1765 | -0.1481 |
| ADAPTIV | -0.1233 | -0.1322 | -0.1410 | -0.1587 | -0.1765 | -0.1481 |
| ADAPTIV - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 5.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 329 | +0.0000 | +0.0000 | +0.0000 | 1.000 |
| EINGEFROREN | 329 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 5.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 8 | 0 | 8 |
| im Abschlusstest | 3 | 0 | 3 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| TRADES_CAND | 8 | 3 |

### 5.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null13_TR_BASE_ABC67E8208 | BASIS | 276 | 276 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null13_TR_ADAPT_ABFD5F869D | ADAPTIV | 276 | 276 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* null13_TR_BASE_ABC67E8208: Schließgründe SL 276; rekonstruiert: 0
* null13_TR_ADAPT_ABFD5F869D: Schließgründe SL 276; rekonstruiert: 0

### 5.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | LOT_TOO_SMALL | MAX_TRADES_DAY | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| null13_TR_BASE_ABC67E8208 | BASIS | 276 | 1 | 2 | 50 | 38 | 34 | 15 |
| null13_TR_ADAPT_ABFD5F869D | ADAPTIV | 276 | 1 | 2 | 50 | 38 | 34 | 15 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| null13_TR_BASE_ABC67E8208 | FROZEN_SNAPSHOT 1 |
| null13_TR_ADAPT_ABFD5F869D | FROZEN_SNAPSHOT 1 |

### 5.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| null13_TR_ADAPT_ABFD5F869D | 329 / 329 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 5.10 Abgleich mit summary.txt des EA

* null13_TR_BASE_ABC67E8208: 67 Werte verglichen, 12 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null13_TR_ADAPT_ABFD5F869D: 67 Werte verglichen, 12 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| null13_TR_BASE_ABC67E8208 | BASELINE.total_r | -40.573600 | -40.573604 | 4.00e-06 | 1.37e-02 | RUNDUNG |
| null13_TR_BASE_ABC67E8208 | BASELINE.max_dd_r | 54.925700 | 54.925579 | 1.21e-04 | 2.73e-02 | RUNDUNG |
| null13_TR_BASE_ABC67E8208 | BASELINE.cost1_total_r | -46.399826 | -46.399830 | 4.00e-06 | 1.37e-02 | RUNDUNG |
| null13_TR_BASE_ABC67E8208 | BASELINE.cost2_total_r | -58.052279 | -58.052283 | 4.00e-06 | 1.39e-02 | RUNDUNG |
| null13_TR_BASE_ABC67E8208 | FROZEN.total_r | -40.573600 | -40.573604 | 4.00e-06 | 1.37e-02 | RUNDUNG |
| null13_TR_BASE_ABC67E8208 | FROZEN.max_dd_r | 54.925700 | 54.925579 | 1.21e-04 | 2.73e-02 | RUNDUNG |
| null13_TR_BASE_ABC67E8208 | FROZEN.cost1_total_r | -46.399826 | -46.399830 | 4.00e-06 | 1.37e-02 | RUNDUNG |
| null13_TR_BASE_ABC67E8208 | FROZEN.cost2_total_r | -58.052279 | -58.052283 | 4.00e-06 | 1.39e-02 | RUNDUNG |
| null13_TR_BASE_ABC67E8208 | ADAPTIVE.total_r | -40.573600 | -40.573604 | 4.00e-06 | 1.37e-02 | RUNDUNG |
| null13_TR_BASE_ABC67E8208 | ADAPTIVE.max_dd_r | 54.925700 | 54.925579 | 1.21e-04 | 2.73e-02 | RUNDUNG |
| null13_TR_BASE_ABC67E8208 | ADAPTIVE.cost1_total_r | -46.399826 | -46.399830 | 4.00e-06 | 1.37e-02 | RUNDUNG |
| null13_TR_BASE_ABC67E8208 | ADAPTIVE.cost2_total_r | -58.052279 | -58.052283 | 4.00e-06 | 1.39e-02 | RUNDUNG |
| null13_TR_ADAPT_ABFD5F869D | BASELINE.total_r | -40.573600 | -40.573604 | 4.00e-06 | 1.37e-02 | RUNDUNG |
| null13_TR_ADAPT_ABFD5F869D | BASELINE.max_dd_r | 54.925700 | 54.925579 | 1.21e-04 | 2.73e-02 | RUNDUNG |
| null13_TR_ADAPT_ABFD5F869D | BASELINE.cost1_total_r | -46.399826 | -46.399830 | 4.00e-06 | 1.37e-02 | RUNDUNG |
| null13_TR_ADAPT_ABFD5F869D | BASELINE.cost2_total_r | -58.052279 | -58.052283 | 4.00e-06 | 1.39e-02 | RUNDUNG |
| null13_TR_ADAPT_ABFD5F869D | FROZEN.total_r | -40.573600 | -40.573604 | 4.00e-06 | 1.37e-02 | RUNDUNG |
| null13_TR_ADAPT_ABFD5F869D | FROZEN.max_dd_r | 54.925700 | 54.925579 | 1.21e-04 | 2.73e-02 | RUNDUNG |
| null13_TR_ADAPT_ABFD5F869D | FROZEN.cost1_total_r | -46.399826 | -46.399830 | 4.00e-06 | 1.37e-02 | RUNDUNG |
| null13_TR_ADAPT_ABFD5F869D | FROZEN.cost2_total_r | -58.052279 | -58.052283 | 4.00e-06 | 1.39e-02 | RUNDUNG |
| null13_TR_ADAPT_ABFD5F869D | ADAPTIVE.total_r | -40.573600 | -40.573604 | 4.00e-06 | 1.37e-02 | RUNDUNG |
| null13_TR_ADAPT_ABFD5F869D | ADAPTIVE.max_dd_r | 54.925700 | 54.925579 | 1.21e-04 | 2.73e-02 | RUNDUNG |
| null13_TR_ADAPT_ABFD5F869D | ADAPTIVE.cost1_total_r | -46.399826 | -46.399830 | 4.00e-06 | 1.37e-02 | RUNDUNG |
| null13_TR_ADAPT_ABFD5F869D | ADAPTIVE.cost2_total_r | -58.052279 | -58.052283 | 4.00e-06 | 1.39e-02 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 6. Festes Ziel (FT) - Hauptszenario - Kommission 7.00/Lot, Slippage 0.05

Referenzlauf `null13_FT_BASE_ABFD5F85D3` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 13:10 bis 2025.11.28 14:15) | **329 Basissignale** (von 1099 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 6.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 329 | 329 | 273 | 56 | -18.30 | -0.0556 | 0.88 | 42.34 | -462.68 | 0.9537 | 10.28 |
| EINGEFROREN | 329 | 329 | 273 | 56 | -18.30 | -0.0556 | 0.88 | 42.34 | -462.68 | 0.9537 | 10.28 |
| ADAPTIV | 329 | 329 | 273 | 56 | -18.30 | -0.0556 | 0.88 | 42.34 | -462.68 | 0.9537 | 10.28 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 56 | 0 | 0 | 0 | 0 |
| EINGEFROREN | 56 | 0 | 0 | 0 | 0 |
| ADAPTIV | 56 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.
* ADAPTIV: Im Abschlusstest war nie ein akzeptiertes Modell aktiv - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 329

### 6.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null13_FT_BASE_ABFD5F85D3 | BASIS | -337.80 | 0.90 | 273 | 8.68 | 273 | -337.80 | -18.37 | 273 | -18.30 | -462.68 |
| null13_FT_FROZEN_AC32FE80F0 | EINGEFROREN | -337.80 | 0.90 | 273 | 8.68 | 273 | -337.80 | -18.37 | 273 | -18.30 | -462.68 |
| null13_FT_ADAPT_AC32FE8091 | ADAPTIV | -337.80 | 0.90 | 273 | 8.68 | 273 | -337.80 | -18.37 | 273 | -18.30 | -462.68 |

summary.txt und account_report.json stimmen überein (null13_FT_BASE_ABFD5F85D3: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null13_FT_FROZEN_AC32FE80F0: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null13_FT_ADAPT_AC32FE8091: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 6.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 0 | 0 | +0.00 | 0 | +0.00 | +0.00 |
| EINGEFROREN | 0 | 0 | +0.00 | 0 | +0.00 | +0.00 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

keine

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

keine

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

keine

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

keine

### 6.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.0556 | -0.0647 | -0.0738 | -0.0920 | -0.1101 | -0.0683 |
| EINGEFROREN | -0.0556 | -0.0647 | -0.0738 | -0.0920 | -0.1101 | -0.0683 |
| ADAPTIV | -0.0556 | -0.0647 | -0.0738 | -0.0920 | -0.1101 | -0.0683 |
| ADAPTIV - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 6.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 329 | +0.0000 | +0.0000 | +0.0000 | 1.000 |
| EINGEFROREN | 329 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 6.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 8 | 0 | 8 |
| im Abschlusstest | 3 | 0 | 3 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_VS_BASE | 1 | 0 |
| TRADES_CAND | 7 | 3 |

### 6.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null13_FT_BASE_ABFD5F85D3 | BASIS | 273 | 273 | -0.0002 | -0.0004 | 0.0002 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null13_FT_FROZEN_AC32FE80F0 | EINGEFROREN | 273 | 273 | -0.0002 | -0.0004 | 0.0002 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null13_FT_ADAPT_AC32FE8091 | ADAPTIV | 273 | 273 | -0.0002 | -0.0004 | 0.0002 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* null13_FT_BASE_ABFD5F85D3: Schließgründe SL 236, TP 37; rekonstruiert: 0
* null13_FT_FROZEN_AC32FE80F0: Schließgründe SL 236, TP 37; rekonstruiert: 0
* null13_FT_ADAPT_AC32FE8091: Schließgründe SL 236, TP 37; rekonstruiert: 0

### 6.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|
| null13_FT_BASE_ABFD5F85D3 | BASIS | 273 | 1 | 55 | 38 | 34 | 15 |
| null13_FT_FROZEN_AC32FE80F0 | EINGEFROREN | 273 | 1 | 55 | 38 | 34 | 15 |
| null13_FT_ADAPT_AC32FE8091 | ADAPTIV | 273 | 1 | 55 | 38 | 34 | 15 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| null13_FT_BASE_ABFD5F85D3 | FROZEN_SNAPSHOT 1 |
| null13_FT_FROZEN_AC32FE80F0 | FROZEN_SNAPSHOT 1 |
| null13_FT_ADAPT_AC32FE8091 | FROZEN_SNAPSHOT 1 |

### 6.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| null13_FT_FROZEN_AC32FE80F0 | 329 / 329 | 0 | 0 | 0.000000 | 0 | 0 | ja |
| null13_FT_ADAPT_AC32FE8091 | 329 / 329 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 6.10 Abgleich mit summary.txt des EA

* null13_FT_BASE_ABFD5F85D3: 67 Werte verglichen, 21 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null13_FT_FROZEN_AC32FE80F0: 67 Werte verglichen, 21 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null13_FT_ADAPT_AC32FE8091: 67 Werte verglichen, 21 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| null13_FT_BASE_ABFD5F85D3 | BASELINE.total_r | -18.301900 | -18.301574 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | BASELINE.profit_factor | 0.881846 | 0.881848 | 2.00e-06 | 8.12e-05 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | BASELINE.max_dd_r | 42.337000 | 42.336573 | 4.27e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | BASELINE.sim_net_profit | -462.680627 | -462.670000 | 1.00e-02 | 3.48e-01 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | BASELINE.sim_max_equity_dd_pct | 10.282877 | 10.282800 | 1.00e-04 | 3.70e-03 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | BASELINE.cost1_total_r | -24.277691 | -24.277365 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | BASELINE.cost2_total_r | -36.229272 | -36.228946 | 3.26e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | FROZEN.total_r | -18.301900 | -18.301574 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | FROZEN.profit_factor | 0.881846 | 0.881848 | 2.00e-06 | 8.12e-05 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | FROZEN.max_dd_r | 42.337000 | 42.336573 | 4.27e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | FROZEN.sim_net_profit | -462.680627 | -462.670000 | 1.00e-02 | 3.48e-01 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | FROZEN.sim_max_equity_dd_pct | 10.282877 | 10.282800 | 1.00e-04 | 3.70e-03 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | FROZEN.cost1_total_r | -24.277691 | -24.277365 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | FROZEN.cost2_total_r | -36.229272 | -36.228946 | 3.26e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | ADAPTIVE.total_r | -18.301900 | -18.301574 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | ADAPTIVE.profit_factor | 0.881846 | 0.881848 | 2.00e-06 | 8.12e-05 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | ADAPTIVE.max_dd_r | 42.337000 | 42.336573 | 4.27e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | ADAPTIVE.sim_net_profit | -462.680627 | -462.670000 | 1.00e-02 | 3.48e-01 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | ADAPTIVE.sim_max_equity_dd_pct | 10.282877 | 10.282800 | 1.00e-04 | 3.70e-03 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | ADAPTIVE.cost1_total_r | -24.277691 | -24.277365 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_BASE_ABFD5F85D3 | ADAPTIVE.cost2_total_r | -36.229272 | -36.228946 | 3.26e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | BASELINE.total_r | -18.301900 | -18.301574 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | BASELINE.profit_factor | 0.881846 | 0.881848 | 2.00e-06 | 8.12e-05 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | BASELINE.max_dd_r | 42.337000 | 42.336573 | 4.27e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | BASELINE.sim_net_profit | -462.680627 | -462.670000 | 1.00e-02 | 3.48e-01 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | BASELINE.sim_max_equity_dd_pct | 10.282877 | 10.282800 | 1.00e-04 | 3.70e-03 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | BASELINE.cost1_total_r | -24.277691 | -24.277365 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | BASELINE.cost2_total_r | -36.229272 | -36.228946 | 3.26e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | FROZEN.total_r | -18.301900 | -18.301574 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | FROZEN.profit_factor | 0.881846 | 0.881848 | 2.00e-06 | 8.12e-05 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | FROZEN.max_dd_r | 42.337000 | 42.336573 | 4.27e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | FROZEN.sim_net_profit | -462.680627 | -462.670000 | 1.00e-02 | 3.48e-01 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | FROZEN.sim_max_equity_dd_pct | 10.282877 | 10.282800 | 1.00e-04 | 3.70e-03 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | FROZEN.cost1_total_r | -24.277691 | -24.277365 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | FROZEN.cost2_total_r | -36.229272 | -36.228946 | 3.26e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | ADAPTIVE.total_r | -18.301900 | -18.301574 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | ADAPTIVE.profit_factor | 0.881846 | 0.881848 | 2.00e-06 | 8.12e-05 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | ADAPTIVE.max_dd_r | 42.337000 | 42.336573 | 4.27e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | ADAPTIVE.sim_net_profit | -462.680627 | -462.670000 | 1.00e-02 | 3.48e-01 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | ADAPTIVE.sim_max_equity_dd_pct | 10.282877 | 10.282800 | 1.00e-04 | 3.70e-03 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | ADAPTIVE.cost1_total_r | -24.277691 | -24.277365 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_FROZEN_AC32FE80F0 | ADAPTIVE.cost2_total_r | -36.229272 | -36.228946 | 3.26e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | BASELINE.total_r | -18.301900 | -18.301574 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | BASELINE.profit_factor | 0.881846 | 0.881848 | 2.00e-06 | 8.12e-05 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | BASELINE.max_dd_r | 42.337000 | 42.336573 | 4.27e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | BASELINE.sim_net_profit | -462.680627 | -462.670000 | 1.00e-02 | 3.48e-01 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | BASELINE.sim_max_equity_dd_pct | 10.282877 | 10.282800 | 1.00e-04 | 3.70e-03 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | BASELINE.cost1_total_r | -24.277691 | -24.277365 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | BASELINE.cost2_total_r | -36.229272 | -36.228946 | 3.26e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | FROZEN.total_r | -18.301900 | -18.301574 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | FROZEN.profit_factor | 0.881846 | 0.881848 | 2.00e-06 | 8.12e-05 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | FROZEN.max_dd_r | 42.337000 | 42.336573 | 4.27e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | FROZEN.sim_net_profit | -462.680627 | -462.670000 | 1.00e-02 | 3.48e-01 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | FROZEN.sim_max_equity_dd_pct | 10.282877 | 10.282800 | 1.00e-04 | 3.70e-03 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | FROZEN.cost1_total_r | -24.277691 | -24.277365 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | FROZEN.cost2_total_r | -36.229272 | -36.228946 | 3.26e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | ADAPTIVE.total_r | -18.301900 | -18.301574 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | ADAPTIVE.profit_factor | 0.881846 | 0.881848 | 2.00e-06 | 8.12e-05 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | ADAPTIVE.max_dd_r | 42.337000 | 42.336573 | 4.27e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | ADAPTIVE.sim_net_profit | -462.680627 | -462.670000 | 1.00e-02 | 3.48e-01 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | ADAPTIVE.sim_max_equity_dd_pct | 10.282877 | 10.282800 | 1.00e-04 | 3.70e-03 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | ADAPTIVE.cost1_total_r | -24.277691 | -24.277365 | 3.26e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_ADAPT_AC32FE8091 | ADAPTIVE.cost2_total_r | -36.229272 | -36.228946 | 3.26e-04 | 1.39e-02 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 7. Festes Ziel (FT) - Kostenstress - Kommission 14.00/Lot, Slippage 0.15

Referenzlauf `null13_FT_BASE_AC6A189732` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 13:10 bis 2025.11.28 14:15) | **329 Basissignale** (von 1099 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 7.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 329 | 329 | 273 | 56 | -41.27 | -0.1254 | 0.75 | 56.79 | -994.03 | 0.9006 | 13.47 |
| EINGEFROREN | 329 | 329 | 273 | 56 | -41.27 | -0.1254 | 0.75 | 56.79 | -994.03 | 0.9006 | 13.47 |
| ADAPTIV | 329 | 329 | 273 | 56 | -41.27 | -0.1254 | 0.75 | 56.79 | -994.03 | 0.9006 | 13.47 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 56 | 0 | 0 | 0 | 0 |
| EINGEFROREN | 56 | 0 | 0 | 0 | 0 |
| ADAPTIV | 56 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.
* ADAPTIV: Im Abschlusstest war nie ein akzeptiertes Modell aktiv - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 329

### 7.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null13_FT_BASE_AC6A189732 | BASIS | -919.42 | 0.73 | 276 | 12.21 | 276 | -919.42 | -40.70 | 273 | -41.27 | -994.03 |
| null13_FT_ADAPT_AC6A138484 | ADAPTIV | -919.42 | 0.73 | 276 | 12.21 | 276 | -919.42 | -40.70 | 273 | -41.27 | -994.03 |

summary.txt und account_report.json stimmen überein (null13_FT_BASE_AC6A189732: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null13_FT_ADAPT_AC6A138484: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 7.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 0 | 0 | +0.00 | 0 | +0.00 | +0.00 |
| EINGEFROREN | 0 | 0 | +0.00 | 0 | +0.00 | +0.00 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

keine

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

keine

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

keine

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

keine

### 7.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.1254 | -0.1343 | -0.1431 | -0.1609 | -0.1786 | -0.1502 |
| EINGEFROREN | -0.1254 | -0.1343 | -0.1431 | -0.1609 | -0.1786 | -0.1502 |
| ADAPTIV | -0.1254 | -0.1343 | -0.1431 | -0.1609 | -0.1786 | -0.1502 |
| ADAPTIV - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 7.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 329 | +0.0000 | +0.0000 | +0.0000 | 1.000 |
| EINGEFROREN | 329 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 7.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 8 | 0 | 8 |
| im Abschlusstest | 3 | 0 | 3 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| TRADES_CAND | 8 | 3 |

### 7.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null13_FT_BASE_AC6A189732 | BASIS | 276 | 276 | +0.0000 | +0.0000 | 0.0000 | -0.000 / -0.000 | 0.0 | +0.0000 | +0.0000 |
| null13_FT_ADAPT_AC6A138484 | ADAPTIV | 276 | 276 | +0.0000 | +0.0000 | 0.0000 | -0.000 / -0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* null13_FT_BASE_AC6A189732: Schließgründe SL 244, TP 32; rekonstruiert: 0
* null13_FT_ADAPT_AC6A138484: Schließgründe SL 244, TP 32; rekonstruiert: 0

### 7.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | LOT_TOO_SMALL | MAX_TRADES_DAY | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| null13_FT_BASE_AC6A189732 | BASIS | 276 | 1 | 2 | 50 | 38 | 34 | 15 |
| null13_FT_ADAPT_AC6A138484 | ADAPTIV | 276 | 1 | 2 | 50 | 38 | 34 | 15 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| null13_FT_BASE_AC6A189732 | FROZEN_SNAPSHOT 1 |
| null13_FT_ADAPT_AC6A138484 | FROZEN_SNAPSHOT 1 |

### 7.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| null13_FT_ADAPT_AC6A138484 | 329 / 329 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 7.10 Abgleich mit summary.txt des EA

* null13_FT_BASE_AC6A189732: 67 Werte verglichen, 18 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null13_FT_ADAPT_AC6A138484: 67 Werte verglichen, 18 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| null13_FT_BASE_AC6A189732 | BASELINE.total_r | -41.267200 | -41.266895 | 3.05e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | BASELINE.profit_factor | 0.747643 | 0.747645 | 2.00e-06 | 6.81e-05 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | BASELINE.max_dd_r | 56.791600 | 56.791325 | 2.75e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | BASELINE.sim_net_profit | -994.025126 | -994.020000 | 1.00e-02 | 3.29e-01 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | BASELINE.cost1_total_r | -47.093426 | -47.093121 | 3.05e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | BASELINE.cost2_total_r | -58.745879 | -58.745573 | 3.06e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | FROZEN.total_r | -41.267200 | -41.266895 | 3.05e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | FROZEN.profit_factor | 0.747643 | 0.747645 | 2.00e-06 | 6.81e-05 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | FROZEN.max_dd_r | 56.791600 | 56.791325 | 2.75e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | FROZEN.sim_net_profit | -994.025126 | -994.020000 | 1.00e-02 | 3.29e-01 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | FROZEN.cost1_total_r | -47.093426 | -47.093121 | 3.05e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | FROZEN.cost2_total_r | -58.745879 | -58.745573 | 3.06e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | ADAPTIVE.total_r | -41.267200 | -41.266895 | 3.05e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | ADAPTIVE.profit_factor | 0.747643 | 0.747645 | 2.00e-06 | 6.81e-05 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | ADAPTIVE.max_dd_r | 56.791600 | 56.791325 | 2.75e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | ADAPTIVE.sim_net_profit | -994.025126 | -994.020000 | 1.00e-02 | 3.29e-01 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | ADAPTIVE.cost1_total_r | -47.093426 | -47.093121 | 3.05e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_BASE_AC6A189732 | ADAPTIVE.cost2_total_r | -58.745879 | -58.745573 | 3.06e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | BASELINE.total_r | -41.267200 | -41.266895 | 3.05e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | BASELINE.profit_factor | 0.747643 | 0.747645 | 2.00e-06 | 6.81e-05 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | BASELINE.max_dd_r | 56.791600 | 56.791325 | 2.75e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | BASELINE.sim_net_profit | -994.025126 | -994.020000 | 1.00e-02 | 3.29e-01 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | BASELINE.cost1_total_r | -47.093426 | -47.093121 | 3.05e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | BASELINE.cost2_total_r | -58.745879 | -58.745573 | 3.06e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | FROZEN.total_r | -41.267200 | -41.266895 | 3.05e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | FROZEN.profit_factor | 0.747643 | 0.747645 | 2.00e-06 | 6.81e-05 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | FROZEN.max_dd_r | 56.791600 | 56.791325 | 2.75e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | FROZEN.sim_net_profit | -994.025126 | -994.020000 | 1.00e-02 | 3.29e-01 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | FROZEN.cost1_total_r | -47.093426 | -47.093121 | 3.05e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | FROZEN.cost2_total_r | -58.745879 | -58.745573 | 3.06e-04 | 1.39e-02 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | ADAPTIVE.total_r | -41.267200 | -41.266895 | 3.05e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | ADAPTIVE.profit_factor | 0.747643 | 0.747645 | 2.00e-06 | 6.81e-05 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | ADAPTIVE.max_dd_r | 56.791600 | 56.791325 | 2.75e-04 | 2.73e-02 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | ADAPTIVE.sim_net_profit | -994.025126 | -994.020000 | 1.00e-02 | 3.29e-01 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | ADAPTIVE.cost1_total_r | -47.093426 | -47.093121 | 3.05e-04 | 1.37e-02 | RUNDUNG |
| null13_FT_ADAPT_AC6A138484 | ADAPTIVE.cost2_total_r | -58.745879 | -58.745573 | 3.06e-04 | 1.39e-02 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 8. Hinweise und Warnungen

Keine.

---
Definitionen: R = Ergebnis in Vielfachen des Anfangsrisikos (netto inkl. Kommission/Slippage laut EA); R/Signal = Summe R / Anzahl Basissignale im Abschlusstest (ausgelassene/blockierte Signale = 0 R); Netto (sim.) = Startkapital x (Produkt(1 + Risiko% x R) - 1); Equity-DD % mit Intra-Trade-Tief über mae_r; Profitfaktor 999 = keine Verlusttrades.
