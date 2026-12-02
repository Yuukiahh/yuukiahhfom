# GoldMomentumLearner - Auswertungsbericht

Erstellt 2026-12-02 04:19:42 mit gml_report.py 1.0 aus 10 Lauf-Ordner(n).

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

| Kriterium (317 Basissignale) | Schwelle | ADAPTIV | EINGEFROREN |
|---|---|---:|---:|
| (a) Differenz R/Signal ggü. BASIS | >= +0.02 | +0.0000 (**NEIN**) | +0.0000 (**NEIN**) |
| (b) 90-%-KI der Differenz je Signal | untere Grenze > 0 | [+0.0000; +0.0000] (**NEIN**) | [+0.0000; +0.0000] (**NEIN**) |
| (c) Max-DD in R (BASIS 84.82) | <= BASIS + 2 R | 84.82 (ja) | 84.82 (ja) |
| (d) Differenz R/Signal bei +0.10 Kosten | >= +0.02 | +0.0000 (**NEIN**) | +0.0000 (**NEIN**) |
| (e) Zufallsfilter gleicher Größe (2000) | Anteil >= Variante <= 0.05 | nimmt 317/317 (NEIN) | nimmt 317/317 (NEIN) |
| **Alle Kriterien erfüllt** |  | nein | nein |

**Absolut: Auch die empfohlene Variante BASIS ist im Abschlusstest NICHT profitabel (R/Signal -0.2603, bei +0.10 Kosten -0.2812) - kein Beleg für einen Echtgeld-Einsatz.**

**Festes Ziel (FT): kein robuster Vorteil des Lernens gefunden - die Basisstrategie bleibt Standard.**

| Kriterium (317 Basissignale) | Schwelle | ADAPTIV | EINGEFROREN |
|---|---|---:|---:|
| (a) Differenz R/Signal ggü. BASIS | >= +0.02 | +0.0000 (**NEIN**) | +0.0000 (**NEIN**) |
| (b) 90-%-KI der Differenz je Signal | untere Grenze > 0 | [+0.0000; +0.0000] (**NEIN**) | [+0.0000; +0.0000] (**NEIN**) |
| (c) Max-DD in R (BASIS 79.57) | <= BASIS + 2 R | 79.57 (ja) | 79.57 (ja) |
| (d) Differenz R/Signal bei +0.10 Kosten | >= +0.02 | +0.0000 (**NEIN**) | +0.0000 (**NEIN**) |
| (e) Zufallsfilter gleicher Größe (2000) | Anteil >= Variante <= 0.05 | nimmt 317/317 (NEIN) | nimmt 317/317 (NEIN) |
| **Alle Kriterien erfüllt** |  | nein | nein |

**Absolut: Auch die empfohlene Variante BASIS ist im Abschlusstest NICHT profitabel (R/Signal -0.2459, bei +0.10 Kosten -0.2671) - kein Beleg für einen Echtgeld-Einsatz.**

**Gesamt: Es wurde kein robuster Vorteil des Lernfilters gefunden. Die Basisstrategie (BASELINE) bleibt die Standardeinstellung.**

Abgleich mit summary.txt: 278 Wert(e) mit Differenz > 1e-06, davon 0 nicht durch die CSV-Rundung erklärbar (Details je Szenario).

## 3. Datengrundlage

| Lauf-Ordner | RunTag | Exit | ausgef. Variante | Symbol | Abschlusstest ab (EA) | Beob. | echte Trades | Modellprüf. | Komm./Slip. | summary.txt | account_report |
|---|---|---|---|---|---|---:|---:|---:|---|---|---|
| smooth7_FT_ADAPT_AFBB999BC4 | smooth7 | FT | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1007 | 288 | 8 | 7.00 / 0.05 | ja | ja |
| smooth7_FT_ADAPT_AFF04D9575 | smooth7 | FT | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1007 | 288 | 8 | 14.00 / 0.15 | ja | ja |
| smooth7_FT_BASE_AF876BBA96 | smooth7 | FT | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1007 | 288 | 8 | 7.00 / 0.05 | ja | ja |
| smooth7_FT_BASE_AFF04D9571 | smooth7 | FT | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1007 | 288 | 8 | 14.00 / 0.15 | ja | ja |
| smooth7_FT_FROZEN_AFBB989A5B | smooth7 | FT | EINGEFROREN | XAUUSD.r | 2024.11.12 00:00 | 1007 | 288 | 8 | 7.00 / 0.05 | ja | ja |
| smooth7_TR_ADAPT_AF51869514 | smooth7 | TR | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1007 | 286 | 8 | 7.00 / 0.05 | ja | ja |
| smooth7_TR_ADAPT_AF8768AD23 | smooth7 | TR | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1007 | 286 | 8 | 14.00 / 0.15 | ja | ja |
| smooth7_TR_BASE_AF17FB244CD | smooth7 | TR | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1007 | 286 | 8 | 7.00 / 0.05 | ja | ja |
| smooth7_TR_BASE_AF518592E7 | smooth7 | TR | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1007 | 286 | 8 | 14.00 / 0.15 | ja | ja |
| smooth7_TR_FROZEN_AF17FB244CB | smooth7 | TR | EINGEFROREN | XAUUSD.r | 2024.11.12 00:00 | 1007 | 286 | 8 | 7.00 / 0.05 | ja | ja |

Hinweis: Jeder Lauf protokolliert ALLE drei Politiken (BASIS, EINGEFROREN, ADAPTIV) für jedes Basissignal, da der Lernprozess unabhängig von der ausgeführten Variante läuft. Läufe mit identischen Strategie-/Kosteneingaben bilden ein Szenario; die virtuelle Auswertung nutzt den Referenzlauf, die übrigen werden auf Gleichheit geprüft. Reale Kontozahlen stammen je Variante aus dem Lauf, der diese Variante ausgeführt hat.

## 4. Trend-Runner (TR) - Hauptszenario - Kommission 7.00/Lot, Slippage 0.05

Referenzlauf `smooth7_TR_BASE_AF17FB244CD` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 02:45 bis 2025.11.28 19:25) | **317 Basissignale** (von 1007 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 4.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 317 | 317 | 285 | 32 | -82.50 | -0.2603 | 0.59 | 84.82 | -1877.89 | 0.8122 | 19.29 |
| EINGEFROREN | 317 | 317 | 285 | 32 | -82.50 | -0.2603 | 0.59 | 84.82 | -1877.89 | 0.8122 | 19.29 |
| ADAPTIV | 317 | 317 | 285 | 32 | -82.50 | -0.2603 | 0.59 | 84.82 | -1877.89 | 0.8122 | 19.29 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 29 | 2 | 1 | 0 | 0 |
| EINGEFROREN | 29 | 2 | 1 | 0 | 0 |
| ADAPTIV | 29 | 2 | 1 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.
* ADAPTIV: Im Abschlusstest war nie ein akzeptiertes Modell aktiv - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 317

### 4.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth7_TR_BASE_AF17FB244CD | BASIS | -1672.62 | 0.58 | 286 | 17.49 | 286 | -1672.62 | -83.64 | 285 | -82.50 | -1877.89 |
| smooth7_TR_FROZEN_AF17FB244CB | EINGEFROREN | -1672.62 | 0.58 | 286 | 17.49 | 286 | -1672.62 | -83.64 | 285 | -82.50 | -1877.89 |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIV | -1672.62 | 0.58 | 286 | 17.49 | 286 | -1672.62 | -83.64 | 285 | -82.50 | -1877.89 |

summary.txt und account_report.json stimmen überein (smooth7_TR_BASE_AF17FB244CD: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (smooth7_TR_FROZEN_AF17FB244CB: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (smooth7_TR_ADAPT_AF51869514: profit, trades, equity_dd, initial_deposit).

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
| BASIS | -0.2603 | -0.2707 | -0.2812 | -0.3022 | -0.3232 | -0.2749 |
| EINGEFROREN | -0.2603 | -0.2707 | -0.2812 | -0.3022 | -0.3232 | -0.2749 |
| ADAPTIV | -0.2603 | -0.2707 | -0.2812 | -0.3022 | -0.3232 | -0.2749 |
| ADAPTIV - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 4.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 317 | +0.0000 | +0.0000 | +0.0000 | 1.000 |
| EINGEFROREN | 317 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 4.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 8 | 0 | 8 |
| im Abschlusstest | 4 | 0 | 4 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| TRADES_CAND | 8 | 4 |

### 4.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth7_TR_BASE_AF17FB244CD | BASIS | 286 | 286 | -0.0003 | -0.0004 | 0.0003 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |
| smooth7_TR_FROZEN_AF17FB244CB | EINGEFROREN | 286 | 286 | -0.0003 | -0.0004 | 0.0003 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIV | 286 | 286 | -0.0003 | -0.0004 | 0.0003 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* smooth7_TR_BASE_AF17FB244CD: Schließgründe SL 286; rekonstruiert: 0
* smooth7_TR_FROZEN_AF17FB244CB: Schließgründe SL 286; rekonstruiert: 0
* smooth7_TR_ADAPT_AF51869514: Schließgründe SL 286; rekonstruiert: 0

### 4.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|
| smooth7_TR_BASE_AF17FB244CD | BASIS | 286 | 3 | 28 | 38 | 87 | 15 |
| smooth7_TR_FROZEN_AF17FB244CB | EINGEFROREN | 286 | 3 | 28 | 38 | 87 | 15 |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIV | 286 | 3 | 28 | 38 | 87 | 15 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| smooth7_TR_BASE_AF17FB244CD | FROZEN_SNAPSHOT 1 |
| smooth7_TR_FROZEN_AF17FB244CB | FROZEN_SNAPSHOT 1 |
| smooth7_TR_ADAPT_AF51869514 | FROZEN_SNAPSHOT 1 |

### 4.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| smooth7_TR_FROZEN_AF17FB244CB | 317 / 317 | 0 | 0 | 0.000000 | 0 | 0 | ja |
| smooth7_TR_ADAPT_AF51869514 | 317 / 317 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 4.10 Abgleich mit summary.txt des EA

* smooth7_TR_BASE_AF17FB244CD: 67 Werte verglichen, 34 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* smooth7_TR_FROZEN_AF17FB244CB: 67 Werte verglichen, 34 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* smooth7_TR_ADAPT_AF51869514: 67 Werte verglichen, 34 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| smooth7_TR_BASE_AF17FB244CD | BASELINE.total_r | -82.500100 | -82.500959 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | BASELINE.r_per_signal | -0.260253 | -0.260255 | 2.00e-06 | 4.60e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | BASELINE.profit_factor | 0.586381 | 0.586378 | 3.00e-06 | 4.85e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | BASELINE.max_dd_r | 84.815500 | 84.816243 | 7.43e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | BASELINE.sim_net_profit | -1877.888601 | -1877.910000 | 2.00e-02 | 3.10e-01 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | BASELINE.sim_equity_factor | 0.812211 | 0.812209 | 2.00e-06 | 3.14e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | BASELINE.sim_max_equity_dd_pct | 19.289157 | 19.289300 | 1.00e-04 | 3.85e-03 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | BASELINE.cost1_total_r | -89.154252 | -89.155111 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | BASELINE.cost1_rps | -0.281244 | -0.281246 | 2.00e-06 | 4.62e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | BASELINE.cost2_total_r | -102.462556 | -102.463415 | 8.59e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | BASELINE.cost2_rps | -0.323226 | -0.323228 | 2.00e-06 | 4.68e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | FROZEN.total_r | -82.500100 | -82.500959 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | FROZEN.r_per_signal | -0.260253 | -0.260255 | 2.00e-06 | 4.60e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | FROZEN.profit_factor | 0.586381 | 0.586378 | 3.00e-06 | 4.85e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | FROZEN.max_dd_r | 84.815500 | 84.816243 | 7.43e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | FROZEN.sim_net_profit | -1877.888601 | -1877.910000 | 2.00e-02 | 3.10e-01 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | FROZEN.sim_equity_factor | 0.812211 | 0.812209 | 2.00e-06 | 3.14e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | FROZEN.sim_max_equity_dd_pct | 19.289157 | 19.289300 | 1.00e-04 | 3.85e-03 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | FROZEN.cost1_total_r | -89.154252 | -89.155111 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | FROZEN.cost1_rps | -0.281244 | -0.281246 | 2.00e-06 | 4.62e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | FROZEN.cost2_total_r | -102.462556 | -102.463415 | 8.59e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | FROZEN.cost2_rps | -0.323226 | -0.323228 | 2.00e-06 | 4.68e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | ADAPTIVE.total_r | -82.500100 | -82.500959 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | ADAPTIVE.r_per_signal | -0.260253 | -0.260255 | 2.00e-06 | 4.60e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | ADAPTIVE.profit_factor | 0.586381 | 0.586378 | 3.00e-06 | 4.85e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | ADAPTIVE.max_dd_r | 84.815500 | 84.816243 | 7.43e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | ADAPTIVE.sim_net_profit | -1877.888601 | -1877.910000 | 2.00e-02 | 3.10e-01 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | ADAPTIVE.sim_equity_factor | 0.812211 | 0.812209 | 2.00e-06 | 3.14e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | ADAPTIVE.sim_max_equity_dd_pct | 19.289157 | 19.289300 | 1.00e-04 | 3.85e-03 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | ADAPTIVE.cost1_total_r | -89.154252 | -89.155111 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | ADAPTIVE.cost1_rps | -0.281244 | -0.281246 | 2.00e-06 | 4.62e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | ADAPTIVE.cost2_total_r | -102.462556 | -102.463415 | 8.59e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | ADAPTIVE.cost2_rps | -0.323226 | -0.323228 | 2.00e-06 | 4.68e-05 | RUNDUNG |
| smooth7_TR_BASE_AF17FB244CD | ontester_return | -0.260253 | -0.260255 | 2.00e-06 | 4.60e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | BASELINE.total_r | -82.500100 | -82.500959 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | BASELINE.r_per_signal | -0.260253 | -0.260255 | 2.00e-06 | 4.60e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | BASELINE.profit_factor | 0.586381 | 0.586378 | 3.00e-06 | 4.85e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | BASELINE.max_dd_r | 84.815500 | 84.816243 | 7.43e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | BASELINE.sim_net_profit | -1877.888601 | -1877.910000 | 2.00e-02 | 3.10e-01 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | BASELINE.sim_equity_factor | 0.812211 | 0.812209 | 2.00e-06 | 3.14e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | BASELINE.sim_max_equity_dd_pct | 19.289157 | 19.289300 | 1.00e-04 | 3.85e-03 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | BASELINE.cost1_total_r | -89.154252 | -89.155111 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | BASELINE.cost1_rps | -0.281244 | -0.281246 | 2.00e-06 | 4.62e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | BASELINE.cost2_total_r | -102.462556 | -102.463415 | 8.59e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | BASELINE.cost2_rps | -0.323226 | -0.323228 | 2.00e-06 | 4.68e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | FROZEN.total_r | -82.500100 | -82.500959 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | FROZEN.r_per_signal | -0.260253 | -0.260255 | 2.00e-06 | 4.60e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | FROZEN.profit_factor | 0.586381 | 0.586378 | 3.00e-06 | 4.85e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | FROZEN.max_dd_r | 84.815500 | 84.816243 | 7.43e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | FROZEN.sim_net_profit | -1877.888601 | -1877.910000 | 2.00e-02 | 3.10e-01 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | FROZEN.sim_equity_factor | 0.812211 | 0.812209 | 2.00e-06 | 3.14e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | FROZEN.sim_max_equity_dd_pct | 19.289157 | 19.289300 | 1.00e-04 | 3.85e-03 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | FROZEN.cost1_total_r | -89.154252 | -89.155111 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | FROZEN.cost1_rps | -0.281244 | -0.281246 | 2.00e-06 | 4.62e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | FROZEN.cost2_total_r | -102.462556 | -102.463415 | 8.59e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | FROZEN.cost2_rps | -0.323226 | -0.323228 | 2.00e-06 | 4.68e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | ADAPTIVE.total_r | -82.500100 | -82.500959 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | ADAPTIVE.r_per_signal | -0.260253 | -0.260255 | 2.00e-06 | 4.60e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | ADAPTIVE.profit_factor | 0.586381 | 0.586378 | 3.00e-06 | 4.85e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | ADAPTIVE.max_dd_r | 84.815500 | 84.816243 | 7.43e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | ADAPTIVE.sim_net_profit | -1877.888601 | -1877.910000 | 2.00e-02 | 3.10e-01 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | ADAPTIVE.sim_equity_factor | 0.812211 | 0.812209 | 2.00e-06 | 3.14e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | ADAPTIVE.sim_max_equity_dd_pct | 19.289157 | 19.289300 | 1.00e-04 | 3.85e-03 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | ADAPTIVE.cost1_total_r | -89.154252 | -89.155111 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | ADAPTIVE.cost1_rps | -0.281244 | -0.281246 | 2.00e-06 | 4.62e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | ADAPTIVE.cost2_total_r | -102.462556 | -102.463415 | 8.59e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | ADAPTIVE.cost2_rps | -0.323226 | -0.323228 | 2.00e-06 | 4.68e-05 | RUNDUNG |
| smooth7_TR_FROZEN_AF17FB244CB | ontester_return | -0.260253 | -0.260255 | 2.00e-06 | 4.60e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | BASELINE.total_r | -82.500100 | -82.500959 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | BASELINE.r_per_signal | -0.260253 | -0.260255 | 2.00e-06 | 4.60e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | BASELINE.profit_factor | 0.586381 | 0.586378 | 3.00e-06 | 4.85e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | BASELINE.max_dd_r | 84.815500 | 84.816243 | 7.43e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | BASELINE.sim_net_profit | -1877.888601 | -1877.910000 | 2.00e-02 | 3.10e-01 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | BASELINE.sim_equity_factor | 0.812211 | 0.812209 | 2.00e-06 | 3.14e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | BASELINE.sim_max_equity_dd_pct | 19.289157 | 19.289300 | 1.00e-04 | 3.85e-03 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | BASELINE.cost1_total_r | -89.154252 | -89.155111 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | BASELINE.cost1_rps | -0.281244 | -0.281246 | 2.00e-06 | 4.62e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | BASELINE.cost2_total_r | -102.462556 | -102.463415 | 8.59e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | BASELINE.cost2_rps | -0.323226 | -0.323228 | 2.00e-06 | 4.68e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | FROZEN.total_r | -82.500100 | -82.500959 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | FROZEN.r_per_signal | -0.260253 | -0.260255 | 2.00e-06 | 4.60e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | FROZEN.profit_factor | 0.586381 | 0.586378 | 3.00e-06 | 4.85e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | FROZEN.max_dd_r | 84.815500 | 84.816243 | 7.43e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | FROZEN.sim_net_profit | -1877.888601 | -1877.910000 | 2.00e-02 | 3.10e-01 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | FROZEN.sim_equity_factor | 0.812211 | 0.812209 | 2.00e-06 | 3.14e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | FROZEN.sim_max_equity_dd_pct | 19.289157 | 19.289300 | 1.00e-04 | 3.85e-03 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | FROZEN.cost1_total_r | -89.154252 | -89.155111 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | FROZEN.cost1_rps | -0.281244 | -0.281246 | 2.00e-06 | 4.62e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | FROZEN.cost2_total_r | -102.462556 | -102.463415 | 8.59e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | FROZEN.cost2_rps | -0.323226 | -0.323228 | 2.00e-06 | 4.68e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIVE.total_r | -82.500100 | -82.500959 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIVE.r_per_signal | -0.260253 | -0.260255 | 2.00e-06 | 4.60e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIVE.profit_factor | 0.586381 | 0.586378 | 3.00e-06 | 4.85e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIVE.max_dd_r | 84.815500 | 84.816243 | 7.43e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIVE.sim_net_profit | -1877.888601 | -1877.910000 | 2.00e-02 | 3.10e-01 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIVE.sim_equity_factor | 0.812211 | 0.812209 | 2.00e-06 | 3.14e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIVE.sim_max_equity_dd_pct | 19.289157 | 19.289300 | 1.00e-04 | 3.85e-03 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIVE.cost1_total_r | -89.154252 | -89.155111 | 8.59e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIVE.cost1_rps | -0.281244 | -0.281246 | 2.00e-06 | 4.62e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIVE.cost2_total_r | -102.462556 | -102.463415 | 8.59e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | ADAPTIVE.cost2_rps | -0.323226 | -0.323228 | 2.00e-06 | 4.68e-05 | RUNDUNG |
| smooth7_TR_ADAPT_AF51869514 | ontester_return | -0.260253 | -0.260255 | 2.00e-06 | 4.60e-05 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 5. Trend-Runner (TR) - Kostenstress - Kommission 14.00/Lot, Slippage 0.15

Referenzlauf `smooth7_TR_BASE_AF518592E7` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 02:45 bis 2025.11.28 19:25) | **317 Basissignale** (von 1007 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 5.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 317 | 317 | 285 | 32 | -86.91 | -0.2742 | 0.58 | 89.94 | -1967.58 | 0.8032 | 20.32 |
| EINGEFROREN | 317 | 317 | 285 | 32 | -86.91 | -0.2742 | 0.58 | 89.94 | -1967.58 | 0.8032 | 20.32 |
| ADAPTIV | 317 | 317 | 285 | 32 | -86.91 | -0.2742 | 0.58 | 89.94 | -1967.58 | 0.8032 | 20.32 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 29 | 2 | 1 | 0 | 0 |
| EINGEFROREN | 29 | 2 | 1 | 0 | 0 |
| ADAPTIV | 29 | 2 | 1 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.
* ADAPTIV: Im Abschlusstest war nie ein akzeptiertes Modell aktiv - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 317

### 5.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth7_TR_BASE_AF518592E7 | BASIS | -1774.44 | 0.57 | 286 | 18.42 | 286 | -1774.44 | -88.03 | 285 | -86.91 | -1967.58 |
| smooth7_TR_ADAPT_AF8768AD23 | ADAPTIV | -1774.44 | 0.57 | 286 | 18.42 | 286 | -1774.44 | -88.03 | 285 | -86.91 | -1967.58 |

summary.txt und account_report.json stimmen überein (smooth7_TR_BASE_AF518592E7: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (smooth7_TR_ADAPT_AF8768AD23: profit, trades, equity_dd, initial_deposit).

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
| BASIS | -0.2742 | -0.2844 | -0.2946 | -0.3150 | -0.3354 | -0.3027 |
| EINGEFROREN | -0.2742 | -0.2844 | -0.2946 | -0.3150 | -0.3354 | -0.3027 |
| ADAPTIV | -0.2742 | -0.2844 | -0.2946 | -0.3150 | -0.3354 | -0.3027 |
| ADAPTIV - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 5.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 317 | +0.0000 | +0.0000 | +0.0000 | 1.000 |
| EINGEFROREN | 317 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 5.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 8 | 0 | 8 |
| im Abschlusstest | 4 | 0 | 4 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| TRADES_CAND | 8 | 4 |

### 5.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth7_TR_BASE_AF518592E7 | BASIS | 286 | 286 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| smooth7_TR_ADAPT_AF8768AD23 | ADAPTIV | 286 | 286 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* smooth7_TR_BASE_AF518592E7: Schließgründe SL 286; rekonstruiert: 0
* smooth7_TR_ADAPT_AF8768AD23: Schließgründe SL 286; rekonstruiert: 0

### 5.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|
| smooth7_TR_BASE_AF518592E7 | BASIS | 286 | 3 | 28 | 38 | 87 | 15 |
| smooth7_TR_ADAPT_AF8768AD23 | ADAPTIV | 286 | 3 | 28 | 38 | 87 | 15 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| smooth7_TR_BASE_AF518592E7 | FROZEN_SNAPSHOT 1 |
| smooth7_TR_ADAPT_AF8768AD23 | FROZEN_SNAPSHOT 1 |

### 5.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| smooth7_TR_ADAPT_AF8768AD23 | 317 / 317 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 5.10 Abgleich mit summary.txt des EA

* smooth7_TR_BASE_AF518592E7: 67 Werte verglichen, 12 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* smooth7_TR_ADAPT_AF8768AD23: 67 Werte verglichen, 12 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| smooth7_TR_BASE_AF518592E7 | BASELINE.total_r | -86.910400 | -86.910641 | 2.41e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_BASE_AF518592E7 | BASELINE.max_dd_r | 89.935300 | 89.935434 | 1.34e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_BASE_AF518592E7 | BASELINE.cost1_total_r | -93.377064 | -93.377306 | 2.42e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_BASE_AF518592E7 | BASELINE.cost2_total_r | -106.310393 | -106.310634 | 2.41e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_BASE_AF518592E7 | FROZEN.total_r | -86.910400 | -86.910641 | 2.41e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_BASE_AF518592E7 | FROZEN.max_dd_r | 89.935300 | 89.935434 | 1.34e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_BASE_AF518592E7 | FROZEN.cost1_total_r | -93.377064 | -93.377306 | 2.42e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_BASE_AF518592E7 | FROZEN.cost2_total_r | -106.310393 | -106.310634 | 2.41e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_BASE_AF518592E7 | ADAPTIVE.total_r | -86.910400 | -86.910641 | 2.41e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_BASE_AF518592E7 | ADAPTIVE.max_dd_r | 89.935300 | 89.935434 | 1.34e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_BASE_AF518592E7 | ADAPTIVE.cost1_total_r | -93.377064 | -93.377306 | 2.42e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_BASE_AF518592E7 | ADAPTIVE.cost2_total_r | -106.310393 | -106.310634 | 2.41e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF8768AD23 | BASELINE.total_r | -86.910400 | -86.910641 | 2.41e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF8768AD23 | BASELINE.max_dd_r | 89.935300 | 89.935434 | 1.34e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF8768AD23 | BASELINE.cost1_total_r | -93.377064 | -93.377306 | 2.42e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF8768AD23 | BASELINE.cost2_total_r | -106.310393 | -106.310634 | 2.41e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF8768AD23 | FROZEN.total_r | -86.910400 | -86.910641 | 2.41e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF8768AD23 | FROZEN.max_dd_r | 89.935300 | 89.935434 | 1.34e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF8768AD23 | FROZEN.cost1_total_r | -93.377064 | -93.377306 | 2.42e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF8768AD23 | FROZEN.cost2_total_r | -106.310393 | -106.310634 | 2.41e-04 | 1.45e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF8768AD23 | ADAPTIVE.total_r | -86.910400 | -86.910641 | 2.41e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF8768AD23 | ADAPTIVE.max_dd_r | 89.935300 | 89.935434 | 1.34e-04 | 2.85e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF8768AD23 | ADAPTIVE.cost1_total_r | -93.377064 | -93.377306 | 2.42e-04 | 1.43e-02 | RUNDUNG |
| smooth7_TR_ADAPT_AF8768AD23 | ADAPTIVE.cost2_total_r | -106.310393 | -106.310634 | 2.41e-04 | 1.45e-02 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 6. Festes Ziel (FT) - Hauptszenario - Kommission 7.00/Lot, Slippage 0.05

Referenzlauf `smooth7_FT_BASE_AF876BBA96` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 02:45 bis 2025.11.28 19:25) | **317 Basissignale** (von 1007 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 6.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 317 | 317 | 287 | 30 | -77.96 | -0.2459 | 0.61 | 79.57 | -1786.03 | 0.8214 | 18.28 |
| EINGEFROREN | 317 | 317 | 287 | 30 | -77.96 | -0.2459 | 0.61 | 79.57 | -1786.03 | 0.8214 | 18.28 |
| ADAPTIV | 317 | 317 | 287 | 30 | -77.96 | -0.2459 | 0.61 | 79.57 | -1786.03 | 0.8214 | 18.28 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 27 | 2 | 1 | 0 | 0 |
| EINGEFROREN | 27 | 2 | 1 | 0 | 0 |
| ADAPTIV | 27 | 2 | 1 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.
* ADAPTIV: Im Abschlusstest war nie ein akzeptiertes Modell aktiv - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 317

### 6.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth7_FT_BASE_AF876BBA96 | BASIS | -1608.20 | 0.60 | 288 | 16.59 | 288 | -1608.20 | -79.10 | 287 | -77.96 | -1786.03 |
| smooth7_FT_FROZEN_AFBB989A5B | EINGEFROREN | -1608.20 | 0.60 | 288 | 16.59 | 288 | -1608.20 | -79.10 | 287 | -77.96 | -1786.03 |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIV | -1608.20 | 0.60 | 288 | 16.59 | 288 | -1608.20 | -79.10 | 287 | -77.96 | -1786.03 |

summary.txt und account_report.json stimmen überein (smooth7_FT_BASE_AF876BBA96: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (smooth7_FT_FROZEN_AFBB989A5B: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (smooth7_FT_ADAPT_AFBB999BC4: profit, trades, equity_dd, initial_deposit).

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
| BASIS | -0.2459 | -0.2565 | -0.2671 | -0.2882 | -0.3093 | -0.2607 |
| EINGEFROREN | -0.2459 | -0.2565 | -0.2671 | -0.2882 | -0.3093 | -0.2607 |
| ADAPTIV | -0.2459 | -0.2565 | -0.2671 | -0.2882 | -0.3093 | -0.2607 |
| ADAPTIV - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 6.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 317 | +0.0000 | +0.0000 | +0.0000 | 1.000 |
| EINGEFROREN | 317 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 6.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 8 | 0 | 8 |
| im Abschlusstest | 4 | 0 | 4 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| TRADES_CAND | 8 | 4 |

### 6.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth7_FT_BASE_AF876BBA96 | BASIS | 288 | 288 | -0.0003 | -0.0004 | 0.0003 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |
| smooth7_FT_FROZEN_AFBB989A5B | EINGEFROREN | 288 | 288 | -0.0003 | -0.0004 | 0.0003 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIV | 288 | 288 | -0.0003 | -0.0004 | 0.0003 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* smooth7_FT_BASE_AF876BBA96: Schließgründe SL 253, TP 35; rekonstruiert: 0
* smooth7_FT_FROZEN_AFBB989A5B: Schließgründe SL 253, TP 35; rekonstruiert: 0
* smooth7_FT_ADAPT_AFBB999BC4: Schließgründe SL 253, TP 35; rekonstruiert: 0

### 6.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|
| smooth7_FT_BASE_AF876BBA96 | BASIS | 288 | 4 | 25 | 38 | 87 | 15 |
| smooth7_FT_FROZEN_AFBB989A5B | EINGEFROREN | 288 | 4 | 25 | 38 | 87 | 15 |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIV | 288 | 4 | 25 | 38 | 87 | 15 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| smooth7_FT_BASE_AF876BBA96 | FROZEN_SNAPSHOT 1 |
| smooth7_FT_FROZEN_AFBB989A5B | FROZEN_SNAPSHOT 1 |
| smooth7_FT_ADAPT_AFBB999BC4 | FROZEN_SNAPSHOT 1 |

### 6.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| smooth7_FT_FROZEN_AFBB989A5B | 317 / 317 | 0 | 0 | 0.000000 | 0 | 0 | ja |
| smooth7_FT_ADAPT_AFBB999BC4 | 317 / 317 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 6.10 Abgleich mit summary.txt des EA

* smooth7_FT_BASE_AF876BBA96: 67 Werte verglichen, 34 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* smooth7_FT_FROZEN_AFBB989A5B: 67 Werte verglichen, 34 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* smooth7_FT_ADAPT_AFBB999BC4: 67 Werte verglichen, 34 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| smooth7_FT_BASE_AF876BBA96 | BASELINE.total_r | -77.961900 | -77.962901 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | BASELINE.r_per_signal | -0.245937 | -0.245940 | 3.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | BASELINE.profit_factor | 0.613136 | 0.613132 | 4.00e-06 | 4.98e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | BASELINE.max_dd_r | 79.570600 | 79.571603 | 1.00e-03 | 2.87e-02 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | BASELINE.sim_net_profit | -1786.031198 | -1786.050000 | 2.00e-02 | 3.15e-01 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | BASELINE.sim_equity_factor | 0.821397 | 0.821395 | 2.00e-06 | 3.19e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | BASELINE.sim_max_equity_dd_pct | 18.275084 | 18.275300 | 2.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | BASELINE.cost1_total_r | -84.655753 | -84.656754 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | BASELINE.cost1_rps | -0.267053 | -0.267056 | 3.00e-06 | 4.66e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | BASELINE.cost2_total_r | -98.043459 | -98.044461 | 1.00e-03 | 1.46e-02 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | BASELINE.cost2_rps | -0.309285 | -0.309289 | 4.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | FROZEN.total_r | -77.961900 | -77.962901 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | FROZEN.r_per_signal | -0.245937 | -0.245940 | 3.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | FROZEN.profit_factor | 0.613136 | 0.613132 | 4.00e-06 | 4.98e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | FROZEN.max_dd_r | 79.570600 | 79.571603 | 1.00e-03 | 2.87e-02 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | FROZEN.sim_net_profit | -1786.031198 | -1786.050000 | 2.00e-02 | 3.15e-01 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | FROZEN.sim_equity_factor | 0.821397 | 0.821395 | 2.00e-06 | 3.19e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | FROZEN.sim_max_equity_dd_pct | 18.275084 | 18.275300 | 2.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | FROZEN.cost1_total_r | -84.655753 | -84.656754 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | FROZEN.cost1_rps | -0.267053 | -0.267056 | 3.00e-06 | 4.66e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | FROZEN.cost2_total_r | -98.043459 | -98.044461 | 1.00e-03 | 1.46e-02 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | FROZEN.cost2_rps | -0.309285 | -0.309289 | 4.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | ADAPTIVE.total_r | -77.961900 | -77.962901 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | ADAPTIVE.r_per_signal | -0.245937 | -0.245940 | 3.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | ADAPTIVE.profit_factor | 0.613136 | 0.613132 | 4.00e-06 | 4.98e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | ADAPTIVE.max_dd_r | 79.570600 | 79.571603 | 1.00e-03 | 2.87e-02 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | ADAPTIVE.sim_net_profit | -1786.031198 | -1786.050000 | 2.00e-02 | 3.15e-01 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | ADAPTIVE.sim_equity_factor | 0.821397 | 0.821395 | 2.00e-06 | 3.19e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | ADAPTIVE.sim_max_equity_dd_pct | 18.275084 | 18.275300 | 2.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | ADAPTIVE.cost1_total_r | -84.655753 | -84.656754 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | ADAPTIVE.cost1_rps | -0.267053 | -0.267056 | 3.00e-06 | 4.66e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | ADAPTIVE.cost2_total_r | -98.043459 | -98.044461 | 1.00e-03 | 1.46e-02 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | ADAPTIVE.cost2_rps | -0.309285 | -0.309289 | 4.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_BASE_AF876BBA96 | ontester_return | -0.245937 | -0.245940 | 3.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | BASELINE.total_r | -77.961900 | -77.962901 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | BASELINE.r_per_signal | -0.245937 | -0.245940 | 3.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | BASELINE.profit_factor | 0.613136 | 0.613132 | 4.00e-06 | 4.98e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | BASELINE.max_dd_r | 79.570600 | 79.571603 | 1.00e-03 | 2.87e-02 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | BASELINE.sim_net_profit | -1786.031198 | -1786.050000 | 2.00e-02 | 3.15e-01 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | BASELINE.sim_equity_factor | 0.821397 | 0.821395 | 2.00e-06 | 3.19e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | BASELINE.sim_max_equity_dd_pct | 18.275084 | 18.275300 | 2.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | BASELINE.cost1_total_r | -84.655753 | -84.656754 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | BASELINE.cost1_rps | -0.267053 | -0.267056 | 3.00e-06 | 4.66e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | BASELINE.cost2_total_r | -98.043459 | -98.044461 | 1.00e-03 | 1.46e-02 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | BASELINE.cost2_rps | -0.309285 | -0.309289 | 4.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | FROZEN.total_r | -77.961900 | -77.962901 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | FROZEN.r_per_signal | -0.245937 | -0.245940 | 3.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | FROZEN.profit_factor | 0.613136 | 0.613132 | 4.00e-06 | 4.98e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | FROZEN.max_dd_r | 79.570600 | 79.571603 | 1.00e-03 | 2.87e-02 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | FROZEN.sim_net_profit | -1786.031198 | -1786.050000 | 2.00e-02 | 3.15e-01 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | FROZEN.sim_equity_factor | 0.821397 | 0.821395 | 2.00e-06 | 3.19e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | FROZEN.sim_max_equity_dd_pct | 18.275084 | 18.275300 | 2.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | FROZEN.cost1_total_r | -84.655753 | -84.656754 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | FROZEN.cost1_rps | -0.267053 | -0.267056 | 3.00e-06 | 4.66e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | FROZEN.cost2_total_r | -98.043459 | -98.044461 | 1.00e-03 | 1.46e-02 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | FROZEN.cost2_rps | -0.309285 | -0.309289 | 4.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | ADAPTIVE.total_r | -77.961900 | -77.962901 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | ADAPTIVE.r_per_signal | -0.245937 | -0.245940 | 3.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | ADAPTIVE.profit_factor | 0.613136 | 0.613132 | 4.00e-06 | 4.98e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | ADAPTIVE.max_dd_r | 79.570600 | 79.571603 | 1.00e-03 | 2.87e-02 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | ADAPTIVE.sim_net_profit | -1786.031198 | -1786.050000 | 2.00e-02 | 3.15e-01 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | ADAPTIVE.sim_equity_factor | 0.821397 | 0.821395 | 2.00e-06 | 3.19e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | ADAPTIVE.sim_max_equity_dd_pct | 18.275084 | 18.275300 | 2.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | ADAPTIVE.cost1_total_r | -84.655753 | -84.656754 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | ADAPTIVE.cost1_rps | -0.267053 | -0.267056 | 3.00e-06 | 4.66e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | ADAPTIVE.cost2_total_r | -98.043459 | -98.044461 | 1.00e-03 | 1.46e-02 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | ADAPTIVE.cost2_rps | -0.309285 | -0.309289 | 4.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_FROZEN_AFBB989A5B | ontester_return | -0.245937 | -0.245940 | 3.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | BASELINE.total_r | -77.961900 | -77.962901 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | BASELINE.r_per_signal | -0.245937 | -0.245940 | 3.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | BASELINE.profit_factor | 0.613136 | 0.613132 | 4.00e-06 | 4.98e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | BASELINE.max_dd_r | 79.570600 | 79.571603 | 1.00e-03 | 2.87e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | BASELINE.sim_net_profit | -1786.031198 | -1786.050000 | 2.00e-02 | 3.15e-01 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | BASELINE.sim_equity_factor | 0.821397 | 0.821395 | 2.00e-06 | 3.19e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | BASELINE.sim_max_equity_dd_pct | 18.275084 | 18.275300 | 2.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | BASELINE.cost1_total_r | -84.655753 | -84.656754 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | BASELINE.cost1_rps | -0.267053 | -0.267056 | 3.00e-06 | 4.66e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | BASELINE.cost2_total_r | -98.043459 | -98.044461 | 1.00e-03 | 1.46e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | BASELINE.cost2_rps | -0.309285 | -0.309289 | 4.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | FROZEN.total_r | -77.961900 | -77.962901 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | FROZEN.r_per_signal | -0.245937 | -0.245940 | 3.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | FROZEN.profit_factor | 0.613136 | 0.613132 | 4.00e-06 | 4.98e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | FROZEN.max_dd_r | 79.570600 | 79.571603 | 1.00e-03 | 2.87e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | FROZEN.sim_net_profit | -1786.031198 | -1786.050000 | 2.00e-02 | 3.15e-01 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | FROZEN.sim_equity_factor | 0.821397 | 0.821395 | 2.00e-06 | 3.19e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | FROZEN.sim_max_equity_dd_pct | 18.275084 | 18.275300 | 2.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | FROZEN.cost1_total_r | -84.655753 | -84.656754 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | FROZEN.cost1_rps | -0.267053 | -0.267056 | 3.00e-06 | 4.66e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | FROZEN.cost2_total_r | -98.043459 | -98.044461 | 1.00e-03 | 1.46e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | FROZEN.cost2_rps | -0.309285 | -0.309289 | 4.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIVE.total_r | -77.961900 | -77.962901 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIVE.r_per_signal | -0.245937 | -0.245940 | 3.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIVE.profit_factor | 0.613136 | 0.613132 | 4.00e-06 | 4.98e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIVE.max_dd_r | 79.570600 | 79.571603 | 1.00e-03 | 2.87e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIVE.sim_net_profit | -1786.031198 | -1786.050000 | 2.00e-02 | 3.15e-01 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIVE.sim_equity_factor | 0.821397 | 0.821395 | 2.00e-06 | 3.19e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIVE.sim_max_equity_dd_pct | 18.275084 | 18.275300 | 2.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIVE.cost1_total_r | -84.655753 | -84.656754 | 1.00e-03 | 1.44e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIVE.cost1_rps | -0.267053 | -0.267056 | 3.00e-06 | 4.66e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIVE.cost2_total_r | -98.043459 | -98.044461 | 1.00e-03 | 1.46e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | ADAPTIVE.cost2_rps | -0.309285 | -0.309289 | 4.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFBB999BC4 | ontester_return | -0.245937 | -0.245940 | 3.00e-06 | 4.63e-05 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 7. Festes Ziel (FT) - Kostenstress - Kommission 14.00/Lot, Slippage 0.15

Referenzlauf `smooth7_FT_BASE_AFF04D9571` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 02:45 bis 2025.11.28 19:25) | **317 Basissignale** (von 1007 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 7.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 317 | 317 | 287 | 30 | -81.80 | -0.2580 | 0.61 | 85.21 | -1865.15 | 0.8135 | 19.38 |
| EINGEFROREN | 317 | 317 | 287 | 30 | -81.80 | -0.2580 | 0.61 | 85.21 | -1865.15 | 0.8135 | 19.38 |
| ADAPTIV | 317 | 317 | 287 | 30 | -81.80 | -0.2580 | 0.61 | 85.21 | -1865.15 | 0.8135 | 19.38 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 27 | 2 | 1 | 0 | 0 |
| EINGEFROREN | 27 | 2 | 1 | 0 | 0 |
| ADAPTIV | 27 | 2 | 1 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.
* ADAPTIV: Im Abschlusstest war nie ein akzeptiertes Modell aktiv - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 317

### 7.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth7_FT_BASE_AFF04D9571 | BASIS | -1711.16 | 0.59 | 288 | 17.80 | 288 | -1711.16 | -82.91 | 287 | -81.80 | -1865.15 |
| smooth7_FT_ADAPT_AFF04D9575 | ADAPTIV | -1711.16 | 0.59 | 288 | 17.80 | 288 | -1711.16 | -82.91 | 287 | -81.80 | -1865.15 |

summary.txt und account_report.json stimmen überein (smooth7_FT_BASE_AFF04D9571: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (smooth7_FT_ADAPT_AFF04D9575: profit, trades, equity_dd, initial_deposit).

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
| BASIS | -0.2580 | -0.2683 | -0.2786 | -0.2991 | -0.3196 | -0.2868 |
| EINGEFROREN | -0.2580 | -0.2683 | -0.2786 | -0.2991 | -0.3196 | -0.2868 |
| ADAPTIV | -0.2580 | -0.2683 | -0.2786 | -0.2991 | -0.3196 | -0.2868 |
| ADAPTIV - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 7.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 317 | +0.0000 | +0.0000 | +0.0000 | 1.000 |
| EINGEFROREN | 317 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 7.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 8 | 0 | 8 |
| im Abschlusstest | 4 | 0 | 4 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| TRADES_CAND | 8 | 4 |

### 7.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth7_FT_BASE_AFF04D9571 | BASIS | 288 | 288 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| smooth7_FT_ADAPT_AFF04D9575 | ADAPTIV | 288 | 288 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* smooth7_FT_BASE_AFF04D9571: Schließgründe SL 251, TP 37; rekonstruiert: 0
* smooth7_FT_ADAPT_AFF04D9575: Schließgründe SL 251, TP 37; rekonstruiert: 0

### 7.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|
| smooth7_FT_BASE_AFF04D9571 | BASIS | 288 | 4 | 25 | 38 | 87 | 15 |
| smooth7_FT_ADAPT_AFF04D9575 | ADAPTIV | 288 | 4 | 25 | 38 | 87 | 15 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| smooth7_FT_BASE_AFF04D9571 | FROZEN_SNAPSHOT 1 |
| smooth7_FT_ADAPT_AFF04D9575 | FROZEN_SNAPSHOT 1 |

### 7.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| smooth7_FT_ADAPT_AFF04D9575 | 317 / 317 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 7.10 Abgleich mit summary.txt des EA

* smooth7_FT_BASE_AFF04D9571: 67 Werte verglichen, 25 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* smooth7_FT_ADAPT_AFF04D9575: 67 Werte verglichen, 25 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| smooth7_FT_BASE_AFF04D9571 | BASELINE.total_r | -81.797800 | -81.798244 | 4.44e-04 | 1.44e-02 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | BASELINE.r_per_signal | -0.258037 | -0.258039 | 2.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | BASELINE.profit_factor | 0.610837 | 0.610835 | 2.00e-06 | 4.79e-05 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | BASELINE.max_dd_r | 85.214000 | 85.214372 | 3.72e-04 | 2.87e-02 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | BASELINE.sim_max_equity_dd_pct | 19.383607 | 19.383700 | 1.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | BASELINE.cost1_total_r | -88.303391 | -88.303835 | 4.44e-04 | 1.44e-02 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | BASELINE.cost2_total_r | -101.314573 | -101.315017 | 4.44e-04 | 1.46e-02 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | BASELINE.cost2_rps | -0.319604 | -0.319606 | 2.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | FROZEN.total_r | -81.797800 | -81.798244 | 4.44e-04 | 1.44e-02 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | FROZEN.r_per_signal | -0.258037 | -0.258039 | 2.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | FROZEN.profit_factor | 0.610837 | 0.610835 | 2.00e-06 | 4.79e-05 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | FROZEN.max_dd_r | 85.214000 | 85.214372 | 3.72e-04 | 2.87e-02 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | FROZEN.sim_max_equity_dd_pct | 19.383607 | 19.383700 | 1.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | FROZEN.cost1_total_r | -88.303391 | -88.303835 | 4.44e-04 | 1.44e-02 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | FROZEN.cost2_total_r | -101.314573 | -101.315017 | 4.44e-04 | 1.46e-02 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | FROZEN.cost2_rps | -0.319604 | -0.319606 | 2.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | ADAPTIVE.total_r | -81.797800 | -81.798244 | 4.44e-04 | 1.44e-02 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | ADAPTIVE.r_per_signal | -0.258037 | -0.258039 | 2.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | ADAPTIVE.profit_factor | 0.610837 | 0.610835 | 2.00e-06 | 4.79e-05 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | ADAPTIVE.max_dd_r | 85.214000 | 85.214372 | 3.72e-04 | 2.87e-02 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | ADAPTIVE.sim_max_equity_dd_pct | 19.383607 | 19.383700 | 1.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | ADAPTIVE.cost1_total_r | -88.303391 | -88.303835 | 4.44e-04 | 1.44e-02 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | ADAPTIVE.cost2_total_r | -101.314573 | -101.315017 | 4.44e-04 | 1.46e-02 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | ADAPTIVE.cost2_rps | -0.319604 | -0.319606 | 2.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_BASE_AFF04D9571 | ontester_return | -0.258037 | -0.258039 | 2.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | BASELINE.total_r | -81.797800 | -81.798244 | 4.44e-04 | 1.44e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | BASELINE.r_per_signal | -0.258037 | -0.258039 | 2.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | BASELINE.profit_factor | 0.610837 | 0.610835 | 2.00e-06 | 4.79e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | BASELINE.max_dd_r | 85.214000 | 85.214372 | 3.72e-04 | 2.87e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | BASELINE.sim_max_equity_dd_pct | 19.383607 | 19.383700 | 1.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | BASELINE.cost1_total_r | -88.303391 | -88.303835 | 4.44e-04 | 1.44e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | BASELINE.cost2_total_r | -101.314573 | -101.315017 | 4.44e-04 | 1.46e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | BASELINE.cost2_rps | -0.319604 | -0.319606 | 2.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | FROZEN.total_r | -81.797800 | -81.798244 | 4.44e-04 | 1.44e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | FROZEN.r_per_signal | -0.258037 | -0.258039 | 2.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | FROZEN.profit_factor | 0.610837 | 0.610835 | 2.00e-06 | 4.79e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | FROZEN.max_dd_r | 85.214000 | 85.214372 | 3.72e-04 | 2.87e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | FROZEN.sim_max_equity_dd_pct | 19.383607 | 19.383700 | 1.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | FROZEN.cost1_total_r | -88.303391 | -88.303835 | 4.44e-04 | 1.44e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | FROZEN.cost2_total_r | -101.314573 | -101.315017 | 4.44e-04 | 1.46e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | FROZEN.cost2_rps | -0.319604 | -0.319606 | 2.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | ADAPTIVE.total_r | -81.797800 | -81.798244 | 4.44e-04 | 1.44e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | ADAPTIVE.r_per_signal | -0.258037 | -0.258039 | 2.00e-06 | 4.63e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | ADAPTIVE.profit_factor | 0.610837 | 0.610835 | 2.00e-06 | 4.79e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | ADAPTIVE.max_dd_r | 85.214000 | 85.214372 | 3.72e-04 | 2.87e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | ADAPTIVE.sim_max_equity_dd_pct | 19.383607 | 19.383700 | 1.00e-04 | 3.88e-03 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | ADAPTIVE.cost1_total_r | -88.303391 | -88.303835 | 4.44e-04 | 1.44e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | ADAPTIVE.cost2_total_r | -101.314573 | -101.315017 | 4.44e-04 | 1.46e-02 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | ADAPTIVE.cost2_rps | -0.319604 | -0.319606 | 2.00e-06 | 4.71e-05 | RUNDUNG |
| smooth7_FT_ADAPT_AFF04D9575 | ontester_return | -0.258037 | -0.258039 | 2.00e-06 | 4.63e-05 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 8. Hinweise und Warnungen

Keine.

---
Definitionen: R = Ergebnis in Vielfachen des Anfangsrisikos (netto inkl. Kommission/Slippage laut EA); R/Signal = Summe R / Anzahl Basissignale im Abschlusstest (ausgelassene/blockierte Signale = 0 R); Netto (sim.) = Startkapital x (Produkt(1 + Risiko% x R) - 1); Equity-DD % mit Intra-Trade-Tief über mae_r; Profitfaktor 999 = keine Verlusttrades.
