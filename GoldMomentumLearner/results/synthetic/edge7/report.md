# GoldMomentumLearner - Auswertungsbericht

Erstellt 2026-12-02 04:17:06 mit gml_report.py 1.0 aus 10 Lauf-Ordner(n).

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

| Kriterium (364 Basissignale) | Schwelle | ADAPTIV | EINGEFROREN |
|---|---|---:|---:|
| (a) Differenz R/Signal ggü. BASIS | >= +0.02 | +0.0782 (ja) | +0.0000 (**NEIN**) |
| (b) 90-%-KI der Differenz je Signal | untere Grenze > 0 | [+0.0290; +0.1254] (ja) | [+0.0000; +0.0000] (**NEIN**) |
| (c) Max-DD in R (BASIS 76.08) | <= BASIS + 2 R | 58.58 (ja) | 76.08 (ja) |
| (d) Differenz R/Signal bei +0.10 Kosten | >= +0.02 | +0.0835 (ja) | +0.0000 (**NEIN**) |
| (e) Zufallsfilter gleicher Größe (2000) | Anteil >= Variante <= 0.05 | 0.117; Zufall Mittel -0.1644 (**NEIN**) | nimmt 364/364 (NEIN) |
| **Alle Kriterien erfüllt** |  | nein | nein |

**Absolut: Auch die empfohlene Variante BASIS ist im Abschlusstest NICHT profitabel (R/Signal -0.2090, bei +0.10 Kosten -0.2296) - kein Beleg für einen Echtgeld-Einsatz.**

**Festes Ziel (FT): kein robuster Vorteil des Lernens gefunden - die Basisstrategie bleibt Standard.**

| Kriterium (364 Basissignale) | Schwelle | ADAPTIV | EINGEFROREN |
|---|---|---:|---:|
| (a) Differenz R/Signal ggü. BASIS | >= +0.02 | +0.0793 (ja) | +0.0000 (**NEIN**) |
| (b) 90-%-KI der Differenz je Signal | untere Grenze > 0 | [+0.0292; +0.1274] (ja) | [+0.0000; +0.0000] (**NEIN**) |
| (c) Max-DD in R (BASIS 76.62) | <= BASIS + 2 R | 58.70 (ja) | 76.62 (ja) |
| (d) Differenz R/Signal bei +0.10 Kosten | >= +0.02 | +0.0846 (ja) | +0.0000 (**NEIN**) |
| (e) Zufallsfilter gleicher Größe (2000) | Anteil >= Variante <= 0.05 | 0.117; Zufall Mittel -0.1649 (**NEIN**) | nimmt 364/364 (NEIN) |
| **Alle Kriterien erfüllt** |  | nein | nein |

**Absolut: Auch die empfohlene Variante BASIS ist im Abschlusstest NICHT profitabel (R/Signal -0.2105, bei +0.10 Kosten -0.2312) - kein Beleg für einen Echtgeld-Einsatz.**

**Gesamt: Es wurde kein robuster Vorteil des Lernfilters gefunden. Die Basisstrategie (BASELINE) bleibt die Standardeinstellung.**

Abgleich mit summary.txt: 191 Wert(e) mit Differenz > 1e-06, davon 0 nicht durch die CSV-Rundung erklärbar (Details je Szenario).

## 3. Datengrundlage

| Lauf-Ordner | RunTag | Exit | ausgef. Variante | Symbol | Abschlusstest ab (EA) | Beob. | echte Trades | Modellprüf. | Komm./Slip. | summary.txt | account_report |
|---|---|---|---|---|---|---:|---:|---:|---|---|---|
| edge7_FT_ADAPT_AD56D992B1 | edge7 | FT | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1102 | 241 | 9 | 7.00 / 0.05 | ja | ja |
| edge7_FT_ADAPT_AD8D05958F | edge7 | FT | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1102 | 25 | 9 | 14.00 / 0.15 | ja | ja |
| edge7_FT_BASE_AD234EABB4 | edge7 | FT | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1102 | 319 | 9 | 7.00 / 0.05 | ja | ja |
| edge7_FT_BASE_AD8D059405 | edge7 | FT | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1102 | 319 | 9 | 14.00 / 0.15 | ja | ja |
| edge7_FT_FROZEN_AD56E8CD9F | edge7 | FT | EINGEFROREN | XAUUSD.r | 2024.11.12 00:00 | 1102 | 319 | 9 | 7.00 / 0.05 | ja | ja |
| edge7_TR_ADAPT_ACED8892DA | edge7 | TR | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1102 | 241 | 9 | 7.00 / 0.05 | ja | ja |
| edge7_TR_ADAPT_AD23478FA0 | edge7 | TR | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1102 | 22 | 9 | 14.00 / 0.15 | ja | ja |
| edge7_TR_BASE_ACB4EF1510F | edge7 | TR | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1102 | 318 | 9 | 7.00 / 0.05 | ja | ja |
| edge7_TR_BASE_ACED8891E6 | edge7 | TR | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1102 | 318 | 9 | 14.00 / 0.15 | ja | ja |
| edge7_TR_FROZEN_ACB4EF14C48 | edge7 | TR | EINGEFROREN | XAUUSD.r | 2024.11.12 00:00 | 1102 | 318 | 9 | 7.00 / 0.05 | ja | ja |

Hinweis: Jeder Lauf protokolliert ALLE drei Politiken (BASIS, EINGEFROREN, ADAPTIV) für jedes Basissignal, da der Lernprozess unabhängig von der ausgeführten Variante läuft. Läufe mit identischen Strategie-/Kosteneingaben bilden ein Szenario; die virtuelle Auswertung nutzt den Referenzlauf, die übrigen werden auf Gleichheit geprüft. Reale Kontozahlen stammen je Variante aus dem Lauf, der diese Variante ausgeführt hat.

## 4. Trend-Runner (TR) - Hauptszenario - Kommission 7.00/Lot, Slippage 0.05

Referenzlauf `edge7_TR_BASE_ACB4EF1510F` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 18:35 bis 2025.11.28 19:35) | **364 Basissignale** (von 1102 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 4.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 364 | 364 | 318 | 46 | -76.08 | -0.2090 | 0.63 | 76.08 | -1746.89 | 0.8253 | 17.47 |
| EINGEFROREN | 364 | 364 | 318 | 46 | -76.08 | -0.2090 | 0.63 | 76.08 | -1746.89 | 0.8253 | 17.47 |
| ADAPTIV | 364 | 271 | 241 | 30 | -47.60 | -0.1308 | 0.69 | 58.58 | -1134.63 | 0.8865 | 13.84 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 44 | 2 | 0 | 0 | 0 |
| EINGEFROREN | 44 | 2 | 0 | 0 | 0 |
| ADAPTIV | 28 | 2 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0, v8 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 364

### 4.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| edge7_TR_BASE_ACB4EF1510F | BASIS | -1543.16 | 0.63 | 318 | 15.63 | 318 | -1543.16 | -76.15 | 318 | -76.08 | -1746.89 |
| edge7_TR_FROZEN_ACB4EF14C48 | EINGEFROREN | -1543.16 | 0.63 | 318 | 15.63 | 318 | -1543.16 | -76.15 | 318 | -76.08 | -1746.89 |
| edge7_TR_ADAPT_ACED8892DA | ADAPTIV | -1018.12 | 0.68 | 241 | 12.56 | 241 | -1018.12 | -47.65 | 241 | -47.60 | -1134.63 |

summary.txt und account_report.json stimmen überein (edge7_TR_BASE_ACB4EF1510F: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (edge7_TR_FROZEN_ACB4EF14C48: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (edge7_TR_ADAPT_ACED8892DA: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 4.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 93 | 11 | +24.05 | 82 | -62.22 | -38.17 |
| EINGEFROREN | 0 | 0 | +0.00 | 0 | +0.00 | +0.00 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.09.25 13:35 | SHORT | +4.0567 | -0.0470 | TRAIL | 17588070002 |
| 2025.09.03 02:35 | LONG | +3.3082 | -0.5119 | TRAIL | 17568666001 |
| 2025.11.18 01:30 | SHORT | +2.9300 | -0.3676 | TRAIL | 17634291002 |
| 2025.09.08 23:00 | LONG | +2.6364 | -0.6790 | TRAIL | 17573721001 |
| 2025.10.22 18:50 | SHORT | +2.6055 | -0.2451 | TRAIL | 17611587002 |
| 2025.09.19 20:55 | LONG | +2.3728 | -0.5756 | TRAIL | 17583150001 |
| 2025.10.31 22:10 | LONG | +2.3438 | -0.6490 | TRAIL | 17619483001 |
| 2025.09.24 21:35 | SHORT | +0.9750 | -0.4969 | SL_LOCK1 | 17587494002 |
| 2025.11.25 03:20 | SHORT | +0.9680 | -0.4432 | SL_LOCK1 | 17640405002 |
| 2025.08.21 03:40 | LONG | +0.9423 | -0.4038 | SL_LOCK1 | 17557473001 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.11.28 04:40 | LONG | -1.1284 | -0.6139 | SL_INITIAL | 17643045001 |
| 2025.09.23 01:30 | LONG | -1.1219 | -0.4404 | SL_INITIAL | 17585907001 |
| 2025.11.27 04:45 | LONG | -1.0912 | -0.4124 | SL_INITIAL | 17642184001 |
| 2025.10.29 23:05 | LONG | -1.0879 | -0.7457 | SL_INITIAL | 17617788001 |
| 2025.10.16 07:00 | LONG | -1.0777 | -0.3405 | SL_INITIAL | 17605977001 |
| 2025.11.24 13:00 | LONG | -1.0772 | -0.0337 | SL_INITIAL | 17639889001 |
| 2025.10.30 06:45 | LONG | -1.0769 | -0.1972 | SL_INITIAL | 17618064001 |
| 2025.11.03 21:15 | LONG | -1.0741 | -0.8077 | SL_INITIAL | 17622042001 |
| 2025.09.26 21:30 | LONG | -1.0733 | -0.6340 | SL_INITIAL | 17589219001 |
| 2025.11.14 19:30 | LONG | -1.0718 | -0.4529 | SL_INITIAL | 17631483001 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

keine

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

keine

### 4.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.2090 | -0.2193 | -0.2296 | -0.2502 | -0.2708 | -0.2234 |
| EINGEFROREN | -0.2090 | -0.2193 | -0.2296 | -0.2502 | -0.2708 | -0.2234 |
| ADAPTIV | -0.1308 | -0.1384 | -0.1461 | -0.1614 | -0.1767 | -0.1415 |
| ADAPTIV - BASIS | +0.0782 | +0.0809 | +0.0835 | +0.0888 | +0.0941 | +0.0819 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 4.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 364 | +0.0782 | +0.0290 | +0.1254 | 0.006 |
| EINGEFROREN | 364 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 4.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 9 | 1 | 8 |
| im Abschlusstest | 4 | 1 | 3 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_VS_INC | 1 | 1 |
| TRADES_CAND | 7 | 2 |

Akzeptierte Modelle:

| Version | Zeit | im Abschlusstest | Training | Prüfung | R/Sig Kand. | R/Sig Basis | DD Kand. | DD Basis | t ggü. Basis |
|---|---|:---:|---:|---:|---:|---:|---:|---:|---:|
| v8 | 2025.08.19 19:31 | ja | 700 | 300 | +0.0347 | -0.2412 | 5.20 | 72.35 | 4.45 |

### 4.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| edge7_TR_BASE_ACB4EF1510F | BASIS | 318 | 318 | -0.0002 | +0.0000 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| edge7_TR_FROZEN_ACB4EF14C48 | EINGEFROREN | 318 | 318 | -0.0002 | +0.0000 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| edge7_TR_ADAPT_ACED8892DA | ADAPTIV | 241 | 241 | -0.0002 | +0.0000 | 0.0002 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* edge7_TR_BASE_ACB4EF1510F: Schließgründe SL 318; rekonstruiert: 0
* edge7_TR_FROZEN_ACB4EF14C48: Schließgründe SL 318; rekonstruiert: 0
* edge7_TR_ADAPT_ACED8892DA: Schließgründe SL 241; rekonstruiert: 0

### 4.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| edge7_TR_BASE_ACB4EF1510F | BASIS | 318 | 3 | 0 | 43 | 26 | 61 | 11 |
| edge7_TR_FROZEN_ACB4EF14C48 | EINGEFROREN | 318 | 3 | 0 | 43 | 26 | 61 | 11 |
| edge7_TR_ADAPT_ACED8892DA | ADAPTIV | 241 | 3 | 93 | 27 | 26 | 61 | 11 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| edge7_TR_BASE_ACB4EF1510F | FROZEN_SNAPSHOT 1 |
| edge7_TR_FROZEN_ACB4EF14C48 | FROZEN_SNAPSHOT 1 |
| edge7_TR_ADAPT_ACED8892DA | FROZEN_SNAPSHOT 1 |

### 4.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| edge7_TR_FROZEN_ACB4EF14C48 | 364 / 364 | 0 | 0 | 0.000000 | 0 | 0 | ja |
| edge7_TR_ADAPT_ACED8892DA | 364 / 364 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 4.10 Abgleich mit summary.txt des EA

* edge7_TR_BASE_ACB4EF1510F: 67 Werte verglichen, 18 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* edge7_TR_FROZEN_ACB4EF14C48: 67 Werte verglichen, 18 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* edge7_TR_ADAPT_ACED8892DA: 67 Werte verglichen, 18 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| edge7_TR_BASE_ACB4EF1510F | BASELINE.total_r | -76.080700 | -76.080430 | 2.70e-04 | 1.59e-02 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | BASELINE.max_dd_r | 76.080700 | 76.080430 | 2.70e-04 | 3.18e-02 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | BASELINE.sim_net_profit | -1746.886516 | -1746.880000 | 1.00e-02 | 3.50e-01 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | BASELINE.sim_max_equity_dd_pct | 17.468865 | 17.468800 | 1.00e-04 | 4.29e-03 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | BASELINE.cost1_total_r | -83.575437 | -83.575167 | 2.70e-04 | 1.60e-02 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | BASELINE.cost2_total_r | -98.564912 | -98.564642 | 2.70e-04 | 1.62e-02 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | FROZEN.total_r | -76.080700 | -76.080430 | 2.70e-04 | 1.59e-02 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | FROZEN.max_dd_r | 76.080700 | 76.080430 | 2.70e-04 | 3.18e-02 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | FROZEN.sim_net_profit | -1746.886516 | -1746.880000 | 1.00e-02 | 3.50e-01 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | FROZEN.sim_max_equity_dd_pct | 17.468865 | 17.468800 | 1.00e-04 | 4.29e-03 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | FROZEN.cost1_total_r | -83.575437 | -83.575167 | 2.70e-04 | 1.60e-02 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | FROZEN.cost2_total_r | -98.564912 | -98.564642 | 2.70e-04 | 1.62e-02 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | ADAPTIVE.total_r | -47.602400 | -47.602331 | 6.90e-05 | 1.21e-02 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | ADAPTIVE.max_dd_r | 58.580000 | 58.579850 | 1.50e-04 | 2.41e-02 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | ADAPTIVE.skipped_winners_r | 24.049900 | 24.049858 | 4.20e-05 | 5.51e-04 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | ADAPTIVE.skipped_losers_r | -62.217500 | -62.217219 | 2.81e-04 | 4.10e-03 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | ADAPTIVE.cost1_total_r | -53.175725 | -53.175656 | 6.90e-05 | 1.21e-02 | RUNDUNG |
| edge7_TR_BASE_ACB4EF1510F | ADAPTIVE.cost2_total_r | -64.322375 | -64.322306 | 6.90e-05 | 1.23e-02 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | BASELINE.total_r | -76.080700 | -76.080430 | 2.70e-04 | 1.59e-02 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | BASELINE.max_dd_r | 76.080700 | 76.080430 | 2.70e-04 | 3.18e-02 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | BASELINE.sim_net_profit | -1746.886516 | -1746.880000 | 1.00e-02 | 3.50e-01 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | BASELINE.sim_max_equity_dd_pct | 17.468865 | 17.468800 | 1.00e-04 | 4.29e-03 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | BASELINE.cost1_total_r | -83.575437 | -83.575167 | 2.70e-04 | 1.60e-02 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | BASELINE.cost2_total_r | -98.564912 | -98.564642 | 2.70e-04 | 1.62e-02 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | FROZEN.total_r | -76.080700 | -76.080430 | 2.70e-04 | 1.59e-02 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | FROZEN.max_dd_r | 76.080700 | 76.080430 | 2.70e-04 | 3.18e-02 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | FROZEN.sim_net_profit | -1746.886516 | -1746.880000 | 1.00e-02 | 3.50e-01 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | FROZEN.sim_max_equity_dd_pct | 17.468865 | 17.468800 | 1.00e-04 | 4.29e-03 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | FROZEN.cost1_total_r | -83.575437 | -83.575167 | 2.70e-04 | 1.60e-02 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | FROZEN.cost2_total_r | -98.564912 | -98.564642 | 2.70e-04 | 1.62e-02 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | ADAPTIVE.total_r | -47.602400 | -47.602331 | 6.90e-05 | 1.21e-02 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | ADAPTIVE.max_dd_r | 58.580000 | 58.579850 | 1.50e-04 | 2.41e-02 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | ADAPTIVE.skipped_winners_r | 24.049900 | 24.049858 | 4.20e-05 | 5.51e-04 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | ADAPTIVE.skipped_losers_r | -62.217500 | -62.217219 | 2.81e-04 | 4.10e-03 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | ADAPTIVE.cost1_total_r | -53.175725 | -53.175656 | 6.90e-05 | 1.21e-02 | RUNDUNG |
| edge7_TR_FROZEN_ACB4EF14C48 | ADAPTIVE.cost2_total_r | -64.322375 | -64.322306 | 6.90e-05 | 1.23e-02 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | BASELINE.total_r | -76.080700 | -76.080430 | 2.70e-04 | 1.59e-02 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | BASELINE.max_dd_r | 76.080700 | 76.080430 | 2.70e-04 | 3.18e-02 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | BASELINE.sim_net_profit | -1746.886516 | -1746.880000 | 1.00e-02 | 3.50e-01 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | BASELINE.sim_max_equity_dd_pct | 17.468865 | 17.468800 | 1.00e-04 | 4.29e-03 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | BASELINE.cost1_total_r | -83.575437 | -83.575167 | 2.70e-04 | 1.60e-02 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | BASELINE.cost2_total_r | -98.564912 | -98.564642 | 2.70e-04 | 1.62e-02 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | FROZEN.total_r | -76.080700 | -76.080430 | 2.70e-04 | 1.59e-02 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | FROZEN.max_dd_r | 76.080700 | 76.080430 | 2.70e-04 | 3.18e-02 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | FROZEN.sim_net_profit | -1746.886516 | -1746.880000 | 1.00e-02 | 3.50e-01 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | FROZEN.sim_max_equity_dd_pct | 17.468865 | 17.468800 | 1.00e-04 | 4.29e-03 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | FROZEN.cost1_total_r | -83.575437 | -83.575167 | 2.70e-04 | 1.60e-02 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | FROZEN.cost2_total_r | -98.564912 | -98.564642 | 2.70e-04 | 1.62e-02 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | ADAPTIVE.total_r | -47.602400 | -47.602331 | 6.90e-05 | 1.21e-02 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | ADAPTIVE.max_dd_r | 58.580000 | 58.579850 | 1.50e-04 | 2.41e-02 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | ADAPTIVE.skipped_winners_r | 24.049900 | 24.049858 | 4.20e-05 | 5.51e-04 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | ADAPTIVE.skipped_losers_r | -62.217500 | -62.217219 | 2.81e-04 | 4.10e-03 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | ADAPTIVE.cost1_total_r | -53.175725 | -53.175656 | 6.90e-05 | 1.21e-02 | RUNDUNG |
| edge7_TR_ADAPT_ACED8892DA | ADAPTIVE.cost2_total_r | -64.322375 | -64.322306 | 6.90e-05 | 1.23e-02 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 5. Trend-Runner (TR) - Kostenstress - Kommission 14.00/Lot, Slippage 0.15

Referenzlauf `edge7_TR_BASE_ACED8891E6` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 18:35 bis 2025.11.28 19:35) | **364 Basissignale** (von 1102 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 5.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 364 | 364 | 318 | 46 | -97.41 | -0.2676 | 0.55 | 97.41 | -2175.05 | 0.7825 | 21.75 |
| EINGEFROREN | 364 | 23 | 22 | 1 | +3.77 | +0.0103 | 1.35 | 8.68 | +92.91 | 1.0093 | 2.23 |
| ADAPTIV | 364 | 23 | 22 | 1 | +3.77 | +0.0103 | 1.35 | 8.68 | +92.91 | 1.0093 | 2.23 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 44 | 2 | 0 | 0 | 0 |
| EINGEFROREN | 1 | 0 | 0 | 0 | 0 |
| ADAPTIV | 1 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

Aktive Modellversionen im Abschlusstest: v4 | eingefrorene Version(en): v4 | Quellen (0=live, 1=Replay): 0: 364

### 5.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| edge7_TR_BASE_ACED8891E6 | BASIS | -1842.88 | 0.56 | 318 | 18.62 | 318 | -1842.88 | -97.41 | 318 | -97.41 | -2175.05 |
| edge7_TR_ADAPT_AD23478FA0 | ADAPTIV | +67.63 | 1.29 | 22 | 2.00 | 22 | +67.63 | +3.77 | 22 | +3.77 | +92.91 |

summary.txt und account_report.json stimmen überein (edge7_TR_BASE_ACED8891E6: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (edge7_TR_ADAPT_AD23478FA0: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 5.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 341 | 54 | +117.57 | 287 | -238.52 | -120.95 |
| EINGEFROREN | 341 | 54 | +117.57 | 287 | -238.52 | -120.95 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.09.25 13:35 | SHORT | +3.9574 | -0.1229 | TRAIL | 17588070002 |
| 2025.06.12 06:15 | LONG | +3.6730 | -0.5687 | TRAIL | 17497086001 |
| 2025.07.07 12:25 | SHORT | +3.6076 | -0.3663 | TRAIL | 17518908002 |
| 2025.04.01 18:40 | LONG | +3.5660 | -0.6019 | TRAIL | 17435325001 |
| 2025.04.09 14:55 | LONG | +3.5341 | -0.0541 | TRAIL | 17442102001 |
| 2025.04.14 21:50 | SHORT | +3.4563 | -0.5814 | TRAIL | 17446671002 |
| 2025.02.03 12:20 | SHORT | +3.3743 | -0.2619 | TRAIL | 17385849002 |
| 2024.12.09 03:45 | LONG | +3.2956 | -0.5635 | TRAIL | 17337156001 |
| 2025.07.21 13:05 | SHORT | +3.2871 | -0.1003 | TRAIL | 17531028002 |
| 2025.04.22 20:50 | SHORT | +3.2368 | -0.5404 | TRAIL | 17453547002 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.01.31 20:40 | LONG | -1.2852 | -0.4351 | SL_INITIAL | 17383557001 |
| 2024.11.28 07:55 | LONG | -1.2244 | -0.5317 | SL_INITIAL | 17327802001 |
| 2025.01.22 03:05 | SHORT | -1.1909 | -0.4904 | SL_INITIAL | 17375148002 |
| 2025.11.28 04:40 | LONG | -1.1873 | -0.9340 | SL_INITIAL | 17643045001 |
| 2025.07.31 02:00 | LONG | -1.1828 | -0.7396 | SL_INITIAL | 17539269001 |
| 2025.06.17 03:55 | SHORT | -1.1760 | -0.4896 | SL_INITIAL | 17501322002 |
| 2025.07.16 06:30 | SHORT | -1.1676 | -0.2629 | SL_INITIAL | 17526471002 |
| 2025.06.30 05:10 | SHORT | -1.1647 | -0.6521 | SL_INITIAL | 17512599002 |
| 2025.09.23 01:30 | LONG | -1.1644 | -0.5591 | SL_INITIAL | 17585907001 |
| 2025.03.12 05:50 | SHORT | -1.1638 | -0.1689 | SL_INITIAL | 17417583002 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.09.25 13:35 | SHORT | +3.9574 | -0.1229 | TRAIL | 17588070002 |
| 2025.06.12 06:15 | LONG | +3.6730 | -0.5687 | TRAIL | 17497086001 |
| 2025.07.07 12:25 | SHORT | +3.6076 | -0.3663 | TRAIL | 17518908002 |
| 2025.04.01 18:40 | LONG | +3.5660 | -0.6019 | TRAIL | 17435325001 |
| 2025.04.09 14:55 | LONG | +3.5341 | -0.0541 | TRAIL | 17442102001 |
| 2025.04.14 21:50 | SHORT | +3.4563 | -0.5814 | TRAIL | 17446671002 |
| 2025.02.03 12:20 | SHORT | +3.3743 | -0.2619 | TRAIL | 17385849002 |
| 2024.12.09 03:45 | LONG | +3.2956 | -0.5635 | TRAIL | 17337156001 |
| 2025.07.21 13:05 | SHORT | +3.2871 | -0.1003 | TRAIL | 17531028002 |
| 2025.04.22 20:50 | SHORT | +3.2368 | -0.5404 | TRAIL | 17453547002 |

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.01.31 20:40 | LONG | -1.2852 | -0.4351 | SL_INITIAL | 17383557001 |
| 2024.11.28 07:55 | LONG | -1.2244 | -0.5317 | SL_INITIAL | 17327802001 |
| 2025.01.22 03:05 | SHORT | -1.1909 | -0.4904 | SL_INITIAL | 17375148002 |
| 2025.11.28 04:40 | LONG | -1.1873 | -0.9340 | SL_INITIAL | 17643045001 |
| 2025.07.31 02:00 | LONG | -1.1828 | -0.7396 | SL_INITIAL | 17539269001 |
| 2025.06.17 03:55 | SHORT | -1.1760 | -0.4896 | SL_INITIAL | 17501322002 |
| 2025.07.16 06:30 | SHORT | -1.1676 | -0.2629 | SL_INITIAL | 17526471002 |
| 2025.06.30 05:10 | SHORT | -1.1647 | -0.6521 | SL_INITIAL | 17512599002 |
| 2025.09.23 01:30 | LONG | -1.1644 | -0.5591 | SL_INITIAL | 17585907001 |
| 2025.03.12 05:50 | SHORT | -1.1638 | -0.1689 | SL_INITIAL | 17417583002 |

### 5.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.2676 | -0.2776 | -0.2877 | -0.3077 | -0.3277 | -0.2957 |
| EINGEFROREN | +0.0103 | +0.0098 | +0.0093 | +0.0082 | +0.0071 | +0.0088 |
| ADAPTIV | +0.0103 | +0.0098 | +0.0093 | +0.0082 | +0.0071 | +0.0088 |
| ADAPTIV - BASIS | +0.2780 | +0.2874 | +0.2969 | +0.3159 | +0.3348 | +0.3045 |
| EINGEFROREN - BASIS | +0.2780 | +0.2874 | +0.2969 | +0.3159 | +0.3348 | +0.3045 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 5.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 364 | +0.2780 | +0.1765 | +0.3735 | 0.000 |
| EINGEFROREN | 364 | +0.2780 | +0.1765 | +0.3735 | 0.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 5.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 9 | 1 | 8 |
| im Abschlusstest | 4 | 0 | 4 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| TRADES_CAND | 8 | 4 |

Akzeptierte Modelle:

| Version | Zeit | im Abschlusstest | Training | Prüfung | R/Sig Kand. | R/Sig Basis | DD Kand. | DD Basis | t ggü. Basis |
|---|---|:---:|---:|---:|---:|---:|---:|---:|---:|
| v4 | 2024.06.05 21:34 | nein | 420 | 180 | +0.0303 | -0.3042 | 5.42 | 61.79 | 4.49 |

### 5.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| edge7_TR_BASE_ACED8891E6 | BASIS | 318 | 318 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| edge7_TR_ADAPT_AD23478FA0 | ADAPTIV | 22 | 22 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* edge7_TR_BASE_ACED8891E6: Schließgründe SL 318; rekonstruiert: 0
* edge7_TR_ADAPT_AD23478FA0: Schließgründe SL 22; rekonstruiert: 0

### 5.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| edge7_TR_BASE_ACED8891E6 | BASIS | 318 | 3 | 0 | 43 | 26 | 61 | 11 |
| edge7_TR_ADAPT_AD23478FA0 | ADAPTIV | 22 | 0 | 341 | 1 | 26 | 61 | 11 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| edge7_TR_BASE_ACED8891E6 | FROZEN_SNAPSHOT 1 |
| edge7_TR_ADAPT_AD23478FA0 | FROZEN_SNAPSHOT 1 |

### 5.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| edge7_TR_ADAPT_AD23478FA0 | 364 / 364 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 5.10 Abgleich mit summary.txt des EA

* edge7_TR_BASE_ACED8891E6: 67 Werte verglichen, 20 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* edge7_TR_ADAPT_AD23478FA0: 67 Werte verglichen, 20 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| edge7_TR_BASE_ACED8891E6 | BASELINE.total_r | -97.414300 | -97.414117 | 1.83e-04 | 1.59e-02 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | BASELINE.max_dd_r | 97.414300 | 97.414117 | 1.83e-04 | 3.18e-02 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | BASELINE.cost1_total_r | -104.705515 | -104.705332 | 1.83e-04 | 1.60e-02 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | BASELINE.cost2_total_r | -119.287944 | -119.287761 | 1.83e-04 | 1.62e-02 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | FROZEN.total_r | 3.765600 | 3.765556 | 4.40e-05 | 1.10e-03 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | FROZEN.profit_factor | 1.352654 | 1.352646 | 8.00e-06 | 1.30e-04 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | FROZEN.max_dd_r | 8.678500 | 8.678550 | 5.00e-05 | 2.20e-03 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | FROZEN.sim_net_profit | 92.905812 | 92.900000 | 1.00e-02 | 3.51e-02 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | FROZEN.skipped_winners_r | 117.569000 | 117.569110 | 1.10e-04 | 2.70e-03 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | FROZEN.skipped_losers_r | -238.518200 | -238.518252 | 5.20e-05 | 1.44e-02 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | FROZEN.cost1_total_r | 3.375482 | 3.375438 | 4.40e-05 | 1.10e-03 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | FROZEN.cost2_total_r | 2.595246 | 2.595202 | 4.40e-05 | 1.11e-03 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | ADAPTIVE.total_r | 3.765600 | 3.765556 | 4.40e-05 | 1.10e-03 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | ADAPTIVE.profit_factor | 1.352654 | 1.352646 | 8.00e-06 | 1.30e-04 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | ADAPTIVE.max_dd_r | 8.678500 | 8.678550 | 5.00e-05 | 2.20e-03 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | ADAPTIVE.sim_net_profit | 92.905812 | 92.900000 | 1.00e-02 | 3.51e-02 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | ADAPTIVE.skipped_winners_r | 117.569000 | 117.569110 | 1.10e-04 | 2.70e-03 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | ADAPTIVE.skipped_losers_r | -238.518200 | -238.518252 | 5.20e-05 | 1.44e-02 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | ADAPTIVE.cost1_total_r | 3.375482 | 3.375438 | 4.40e-05 | 1.10e-03 | RUNDUNG |
| edge7_TR_BASE_ACED8891E6 | ADAPTIVE.cost2_total_r | 2.595246 | 2.595202 | 4.40e-05 | 1.11e-03 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | BASELINE.total_r | -97.414300 | -97.414117 | 1.83e-04 | 1.59e-02 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | BASELINE.max_dd_r | 97.414300 | 97.414117 | 1.83e-04 | 3.18e-02 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | BASELINE.cost1_total_r | -104.705515 | -104.705332 | 1.83e-04 | 1.60e-02 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | BASELINE.cost2_total_r | -119.287944 | -119.287761 | 1.83e-04 | 1.62e-02 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | FROZEN.total_r | 3.765600 | 3.765556 | 4.40e-05 | 1.10e-03 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | FROZEN.profit_factor | 1.352654 | 1.352646 | 8.00e-06 | 1.30e-04 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | FROZEN.max_dd_r | 8.678500 | 8.678550 | 5.00e-05 | 2.20e-03 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | FROZEN.sim_net_profit | 92.905812 | 92.900000 | 1.00e-02 | 3.51e-02 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | FROZEN.skipped_winners_r | 117.569000 | 117.569110 | 1.10e-04 | 2.70e-03 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | FROZEN.skipped_losers_r | -238.518200 | -238.518252 | 5.20e-05 | 1.44e-02 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | FROZEN.cost1_total_r | 3.375482 | 3.375438 | 4.40e-05 | 1.10e-03 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | FROZEN.cost2_total_r | 2.595246 | 2.595202 | 4.40e-05 | 1.11e-03 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | ADAPTIVE.total_r | 3.765600 | 3.765556 | 4.40e-05 | 1.10e-03 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | ADAPTIVE.profit_factor | 1.352654 | 1.352646 | 8.00e-06 | 1.30e-04 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | ADAPTIVE.max_dd_r | 8.678500 | 8.678550 | 5.00e-05 | 2.20e-03 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | ADAPTIVE.sim_net_profit | 92.905812 | 92.900000 | 1.00e-02 | 3.51e-02 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | ADAPTIVE.skipped_winners_r | 117.569000 | 117.569110 | 1.10e-04 | 2.70e-03 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | ADAPTIVE.skipped_losers_r | -238.518200 | -238.518252 | 5.20e-05 | 1.44e-02 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | ADAPTIVE.cost1_total_r | 3.375482 | 3.375438 | 4.40e-05 | 1.10e-03 | RUNDUNG |
| edge7_TR_ADAPT_AD23478FA0 | ADAPTIVE.cost2_total_r | 2.595246 | 2.595202 | 4.40e-05 | 1.11e-03 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 6. Festes Ziel (FT) - Hauptszenario - Kommission 7.00/Lot, Slippage 0.05

Referenzlauf `edge7_FT_BASE_AD234EABB4` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 18:35 bis 2025.11.28 19:35) | **364 Basissignale** (von 1102 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 6.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 364 | 364 | 319 | 45 | -76.62 | -0.2105 | 0.63 | 76.62 | -1757.81 | 0.8242 | 17.58 |
| EINGEFROREN | 364 | 364 | 319 | 45 | -76.62 | -0.2105 | 0.63 | 76.62 | -1757.81 | 0.8242 | 17.58 |
| ADAPTIV | 364 | 271 | 241 | 30 | -47.76 | -0.1312 | 0.69 | 58.70 | -1137.91 | 0.8862 | 13.86 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 43 | 2 | 0 | 0 | 0 |
| EINGEFROREN | 43 | 2 | 0 | 0 | 0 |
| ADAPTIV | 28 | 2 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0, v8 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 364

### 6.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| edge7_FT_BASE_AD234EABB4 | BASIS | -1564.14 | 0.62 | 319 | 15.87 | 319 | -1564.14 | -76.69 | 319 | -76.62 | -1757.81 |
| edge7_FT_FROZEN_AD56E8CD9F | EINGEFROREN | -1564.14 | 0.62 | 319 | 15.87 | 319 | -1564.14 | -76.69 | 319 | -76.62 | -1757.81 |
| edge7_FT_ADAPT_AD56D992B1 | ADAPTIV | -1039.28 | 0.67 | 241 | 12.67 | 241 | -1039.28 | -47.81 | 241 | -47.76 | -1137.91 |

summary.txt und account_report.json stimmen überein (edge7_FT_BASE_AD234EABB4: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (edge7_FT_FROZEN_AD56E8CD9F: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (edge7_FT_ADAPT_AD56D992B1: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 6.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 93 | 11 | +24.71 | 82 | -62.22 | -37.51 |
| EINGEFROREN | 0 | 0 | +0.00 | 0 | +0.00 | +0.00 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.09.25 13:35 | SHORT | +3.0075 | -0.0222 | TP | 17588070002 |
| 2025.10.22 18:50 | SHORT | +2.9959 | -0.2254 | TP | 17611587002 |
| 2025.09.19 20:55 | LONG | +2.9933 | -0.5762 | TP | 17583150001 |
| 2025.10.31 22:10 | LONG | +2.9842 | -0.6549 | TP | 17619483001 |
| 2025.09.03 02:35 | LONG | +2.9795 | -0.5131 | TP | 17568666001 |
| 2025.09.08 23:00 | LONG | +2.9763 | -0.6714 | TP | 17573721001 |
| 2025.11.18 01:30 | SHORT | +2.9728 | -0.3566 | TP | 17634291002 |
| 2025.09.24 21:35 | SHORT | +0.9750 | -0.4825 | SL_LOCK1 | 17587494002 |
| 2025.11.25 03:20 | SHORT | +0.9680 | -0.4153 | SL_LOCK1 | 17640405002 |
| 2025.08.21 03:40 | LONG | +0.9423 | -0.3992 | SL_LOCK1 | 17557473001 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.11.28 04:40 | LONG | -1.1284 | -0.6291 | SL_INITIAL | 17643045001 |
| 2025.09.23 01:30 | LONG | -1.1219 | -0.4639 | SL_INITIAL | 17585907001 |
| 2025.11.27 04:45 | LONG | -1.0912 | -0.4427 | SL_INITIAL | 17642184001 |
| 2025.10.29 23:05 | LONG | -1.0879 | -0.7432 | SL_INITIAL | 17617788001 |
| 2025.10.16 07:00 | LONG | -1.0777 | -0.3629 | SL_INITIAL | 17605977001 |
| 2025.11.24 13:00 | LONG | -1.0772 | -0.0602 | SL_INITIAL | 17639889001 |
| 2025.10.30 06:45 | LONG | -1.0769 | -0.2565 | SL_INITIAL | 17618064001 |
| 2025.11.03 21:15 | LONG | -1.0741 | -0.7970 | SL_INITIAL | 17622042001 |
| 2025.09.26 21:30 | LONG | -1.0733 | -0.6369 | SL_INITIAL | 17589219001 |
| 2025.11.14 19:30 | LONG | -1.0718 | -0.4447 | SL_INITIAL | 17631483001 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

keine

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

keine

### 6.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.2105 | -0.2208 | -0.2312 | -0.2518 | -0.2725 | -0.2250 |
| EINGEFROREN | -0.2105 | -0.2208 | -0.2312 | -0.2518 | -0.2725 | -0.2250 |
| ADAPTIV | -0.1312 | -0.1389 | -0.1465 | -0.1618 | -0.1771 | -0.1419 |
| ADAPTIV - BASIS | +0.0793 | +0.0820 | +0.0846 | +0.0900 | +0.0953 | +0.0830 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 6.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 364 | +0.0793 | +0.0292 | +0.1274 | 0.006 |
| EINGEFROREN | 364 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 6.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 9 | 1 | 8 |
| im Abschlusstest | 4 | 1 | 3 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| TRADES_CAND | 8 | 3 |

Akzeptierte Modelle:

| Version | Zeit | im Abschlusstest | Training | Prüfung | R/Sig Kand. | R/Sig Basis | DD Kand. | DD Basis | t ggü. Basis |
|---|---|:---:|---:|---:|---:|---:|---:|---:|---:|
| v8 | 2025.08.19 19:31 | ja | 700 | 300 | +0.0511 | -0.2395 | 4.17 | 71.84 | 4.71 |

### 6.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| edge7_FT_BASE_AD234EABB4 | BASIS | 319 | 319 | -0.0002 | +0.0000 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| edge7_FT_FROZEN_AD56E8CD9F | EINGEFROREN | 319 | 319 | -0.0002 | +0.0000 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| edge7_FT_ADAPT_AD56D992B1 | ADAPTIV | 241 | 241 | -0.0002 | +0.0000 | 0.0002 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* edge7_FT_BASE_AD234EABB4: Schließgründe SL 282, TP 37; rekonstruiert: 0
* edge7_FT_FROZEN_AD56E8CD9F: Schließgründe SL 282, TP 37; rekonstruiert: 0
* edge7_FT_ADAPT_AD56D992B1: Schließgründe SL 211, TP 30; rekonstruiert: 0

### 6.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| edge7_FT_BASE_AD234EABB4 | BASIS | 319 | 3 | 0 | 42 | 26 | 61 | 11 |
| edge7_FT_FROZEN_AD56E8CD9F | EINGEFROREN | 319 | 3 | 0 | 42 | 26 | 61 | 11 |
| edge7_FT_ADAPT_AD56D992B1 | ADAPTIV | 241 | 3 | 93 | 27 | 26 | 61 | 11 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| edge7_FT_BASE_AD234EABB4 | FROZEN_SNAPSHOT 1 |
| edge7_FT_FROZEN_AD56E8CD9F | FROZEN_SNAPSHOT 1 |
| edge7_FT_ADAPT_AD56D992B1 | FROZEN_SNAPSHOT 1 |

### 6.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| edge7_FT_FROZEN_AD56E8CD9F | 364 / 364 | 0 | 0 | 0.000000 | 0 | 0 | ja |
| edge7_FT_ADAPT_AD56D992B1 | 364 / 364 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 6.10 Abgleich mit summary.txt des EA

* edge7_FT_BASE_AD234EABB4: 67 Werte verglichen, 19 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* edge7_FT_FROZEN_AD56E8CD9F: 67 Werte verglichen, 19 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* edge7_FT_ADAPT_AD56D992B1: 67 Werte verglichen, 19 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| edge7_FT_BASE_AD234EABB4 | BASELINE.total_r | -76.616900 | -76.616996 | 9.60e-05 | 1.60e-02 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | BASELINE.max_dd_r | 76.616900 | 76.616996 | 9.60e-05 | 3.19e-02 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | BASELINE.sim_net_profit | -1757.813470 | -1757.820000 | 1.00e-02 | 3.51e-01 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | BASELINE.sim_max_equity_dd_pct | 17.578135 | 17.578200 | 1.00e-04 | 4.30e-03 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | BASELINE.cost1_total_r | -84.140291 | -84.140386 | 9.50e-05 | 1.61e-02 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | BASELINE.cost2_total_r | -99.187072 | -99.187168 | 9.60e-05 | 1.63e-02 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | FROZEN.total_r | -76.616900 | -76.616996 | 9.60e-05 | 1.60e-02 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | FROZEN.max_dd_r | 76.616900 | 76.616996 | 9.60e-05 | 3.19e-02 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | FROZEN.sim_net_profit | -1757.813470 | -1757.820000 | 1.00e-02 | 3.51e-01 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | FROZEN.sim_max_equity_dd_pct | 17.578135 | 17.578200 | 1.00e-04 | 4.30e-03 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | FROZEN.cost1_total_r | -84.140291 | -84.140386 | 9.50e-05 | 1.61e-02 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | FROZEN.cost2_total_r | -99.187072 | -99.187168 | 9.60e-05 | 1.63e-02 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | ADAPTIVE.total_r | -47.760300 | -47.760461 | 1.61e-04 | 1.21e-02 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | ADAPTIVE.max_dd_r | 58.696100 | 58.696173 | 7.30e-05 | 2.41e-02 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | ADAPTIVE.sim_net_profit | -1137.913571 | -1137.920000 | 1.00e-02 | 2.86e-01 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | ADAPTIVE.skipped_winners_r | 24.706000 | 24.705806 | 1.94e-04 | 5.51e-04 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | ADAPTIVE.skipped_losers_r | -62.217500 | -62.217219 | 2.81e-04 | 4.10e-03 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | ADAPTIVE.cost1_total_r | -53.333625 | -53.333786 | 1.61e-04 | 1.21e-02 | RUNDUNG |
| edge7_FT_BASE_AD234EABB4 | ADAPTIVE.cost2_total_r | -64.480275 | -64.480437 | 1.62e-04 | 1.23e-02 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | BASELINE.total_r | -76.616900 | -76.616996 | 9.60e-05 | 1.60e-02 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | BASELINE.max_dd_r | 76.616900 | 76.616996 | 9.60e-05 | 3.19e-02 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | BASELINE.sim_net_profit | -1757.813470 | -1757.820000 | 1.00e-02 | 3.51e-01 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | BASELINE.sim_max_equity_dd_pct | 17.578135 | 17.578200 | 1.00e-04 | 4.30e-03 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | BASELINE.cost1_total_r | -84.140291 | -84.140386 | 9.50e-05 | 1.61e-02 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | BASELINE.cost2_total_r | -99.187072 | -99.187168 | 9.60e-05 | 1.63e-02 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | FROZEN.total_r | -76.616900 | -76.616996 | 9.60e-05 | 1.60e-02 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | FROZEN.max_dd_r | 76.616900 | 76.616996 | 9.60e-05 | 3.19e-02 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | FROZEN.sim_net_profit | -1757.813470 | -1757.820000 | 1.00e-02 | 3.51e-01 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | FROZEN.sim_max_equity_dd_pct | 17.578135 | 17.578200 | 1.00e-04 | 4.30e-03 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | FROZEN.cost1_total_r | -84.140291 | -84.140386 | 9.50e-05 | 1.61e-02 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | FROZEN.cost2_total_r | -99.187072 | -99.187168 | 9.60e-05 | 1.63e-02 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | ADAPTIVE.total_r | -47.760300 | -47.760461 | 1.61e-04 | 1.21e-02 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | ADAPTIVE.max_dd_r | 58.696100 | 58.696173 | 7.30e-05 | 2.41e-02 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | ADAPTIVE.sim_net_profit | -1137.913571 | -1137.920000 | 1.00e-02 | 2.86e-01 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | ADAPTIVE.skipped_winners_r | 24.706000 | 24.705806 | 1.94e-04 | 5.51e-04 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | ADAPTIVE.skipped_losers_r | -62.217500 | -62.217219 | 2.81e-04 | 4.10e-03 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | ADAPTIVE.cost1_total_r | -53.333625 | -53.333786 | 1.61e-04 | 1.21e-02 | RUNDUNG |
| edge7_FT_FROZEN_AD56E8CD9F | ADAPTIVE.cost2_total_r | -64.480275 | -64.480437 | 1.62e-04 | 1.23e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | BASELINE.total_r | -76.616900 | -76.616996 | 9.60e-05 | 1.60e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | BASELINE.max_dd_r | 76.616900 | 76.616996 | 9.60e-05 | 3.19e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | BASELINE.sim_net_profit | -1757.813470 | -1757.820000 | 1.00e-02 | 3.51e-01 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | BASELINE.sim_max_equity_dd_pct | 17.578135 | 17.578200 | 1.00e-04 | 4.30e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | BASELINE.cost1_total_r | -84.140291 | -84.140386 | 9.50e-05 | 1.61e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | BASELINE.cost2_total_r | -99.187072 | -99.187168 | 9.60e-05 | 1.63e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | FROZEN.total_r | -76.616900 | -76.616996 | 9.60e-05 | 1.60e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | FROZEN.max_dd_r | 76.616900 | 76.616996 | 9.60e-05 | 3.19e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | FROZEN.sim_net_profit | -1757.813470 | -1757.820000 | 1.00e-02 | 3.51e-01 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | FROZEN.sim_max_equity_dd_pct | 17.578135 | 17.578200 | 1.00e-04 | 4.30e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | FROZEN.cost1_total_r | -84.140291 | -84.140386 | 9.50e-05 | 1.61e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | FROZEN.cost2_total_r | -99.187072 | -99.187168 | 9.60e-05 | 1.63e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | ADAPTIVE.total_r | -47.760300 | -47.760461 | 1.61e-04 | 1.21e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | ADAPTIVE.max_dd_r | 58.696100 | 58.696173 | 7.30e-05 | 2.41e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | ADAPTIVE.sim_net_profit | -1137.913571 | -1137.920000 | 1.00e-02 | 2.86e-01 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | ADAPTIVE.skipped_winners_r | 24.706000 | 24.705806 | 1.94e-04 | 5.51e-04 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | ADAPTIVE.skipped_losers_r | -62.217500 | -62.217219 | 2.81e-04 | 4.10e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | ADAPTIVE.cost1_total_r | -53.333625 | -53.333786 | 1.61e-04 | 1.21e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD56D992B1 | ADAPTIVE.cost2_total_r | -64.480275 | -64.480437 | 1.62e-04 | 1.23e-02 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 7. Festes Ziel (FT) - Kostenstress - Kommission 14.00/Lot, Slippage 0.15

Referenzlauf `edge7_FT_BASE_AD8D059405` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 18:35 bis 2025.11.28 19:35) | **364 Basissignale** (von 1102 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 7.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 364 | 364 | 319 | 45 | -96.94 | -0.2663 | 0.55 | 96.94 | -2165.77 | 0.7834 | 21.66 |
| EINGEFROREN | 364 | 26 | 25 | 1 | +2.94 | +0.0081 | 1.25 | 8.69 | +72.16 | 1.0072 | 2.24 |
| ADAPTIV | 364 | 26 | 25 | 1 | +2.94 | +0.0081 | 1.25 | 8.69 | +72.16 | 1.0072 | 2.24 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 43 | 2 | 0 | 0 | 0 |
| EINGEFROREN | 1 | 0 | 0 | 0 | 0 |
| ADAPTIV | 1 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

Aktive Modellversionen im Abschlusstest: v4 | eingefrorene Version(en): v4 | Quellen (0=live, 1=Replay): 0: 364

### 7.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| edge7_FT_BASE_AD8D059405 | BASIS | -1842.28 | 0.56 | 319 | 18.61 | 319 | -1842.28 | -96.94 | 319 | -96.94 | -2165.77 |
| edge7_FT_ADAPT_AD8D05958F | ADAPTIV | +51.92 | 1.20 | 25 | 2.03 | 25 | +51.92 | +2.94 | 25 | +2.94 | +72.16 |

summary.txt und account_report.json stimmen überein (edge7_FT_BASE_AD8D059405: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (edge7_FT_ADAPT_AD8D05958F: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 7.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 338 | 53 | +119.53 | 285 | -237.46 | -117.93 |
| EINGEFROREN | 338 | 53 | +119.53 | 285 | -237.46 | -117.93 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.03.11 22:55 | SHORT | +3.5688 | -0.7465 | TP | 17417334002 |
| 2025.05.09 21:20 | SHORT | +3.0313 | -0.9355 | TP | 17468253002 |
| 2025.04.14 21:50 | SHORT | +3.0170 | -0.5575 | TP | 17446671002 |
| 2025.09.19 20:55 | LONG | +3.0146 | -0.4511 | TP | 17583150001 |
| 2025.04.09 14:55 | LONG | +3.0118 | -0.0443 | TP | 17442102001 |
| 2025.04.22 20:50 | SHORT | +3.0116 | -0.5089 | TP | 17453547002 |
| 2025.07.07 12:25 | SHORT | +3.0088 | -0.3400 | TP | 17518908002 |
| 2025.09.25 13:35 | SHORT | +2.9941 | -0.0884 | TP | 17588070002 |
| 2025.04.10 15:00 | LONG | +2.9934 | -0.2029 | TP | 17442969001 |
| 2025.03.25 22:25 | SHORT | +2.9927 | -0.8190 | TP | 17429412002 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.01.31 20:40 | LONG | -1.2852 | -0.4347 | SL_INITIAL | 17383557001 |
| 2024.11.28 07:55 | LONG | -1.2244 | -0.5283 | SL_INITIAL | 17327802001 |
| 2025.01.22 03:05 | SHORT | -1.1909 | -0.4984 | SL_INITIAL | 17375148002 |
| 2025.11.28 04:40 | LONG | -1.1873 | -0.9389 | SL_INITIAL | 17643045001 |
| 2025.07.31 02:00 | LONG | -1.1828 | -0.7607 | SL_INITIAL | 17539269001 |
| 2025.06.17 03:55 | SHORT | -1.1760 | -0.4987 | SL_INITIAL | 17501322002 |
| 2025.07.16 06:30 | SHORT | -1.1676 | -0.2750 | SL_INITIAL | 17526471002 |
| 2025.06.30 05:10 | SHORT | -1.1647 | -0.6507 | SL_INITIAL | 17512599002 |
| 2025.09.23 01:30 | LONG | -1.1644 | -0.5739 | SL_INITIAL | 17585907001 |
| 2025.03.12 05:50 | SHORT | -1.1638 | -0.1734 | SL_INITIAL | 17417583002 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.03.11 22:55 | SHORT | +3.5688 | -0.7465 | TP | 17417334002 |
| 2025.05.09 21:20 | SHORT | +3.0313 | -0.9355 | TP | 17468253002 |
| 2025.04.14 21:50 | SHORT | +3.0170 | -0.5575 | TP | 17446671002 |
| 2025.09.19 20:55 | LONG | +3.0146 | -0.4511 | TP | 17583150001 |
| 2025.04.09 14:55 | LONG | +3.0118 | -0.0443 | TP | 17442102001 |
| 2025.04.22 20:50 | SHORT | +3.0116 | -0.5089 | TP | 17453547002 |
| 2025.07.07 12:25 | SHORT | +3.0088 | -0.3400 | TP | 17518908002 |
| 2025.09.25 13:35 | SHORT | +2.9941 | -0.0884 | TP | 17588070002 |
| 2025.04.10 15:00 | LONG | +2.9934 | -0.2029 | TP | 17442969001 |
| 2025.03.25 22:25 | SHORT | +2.9927 | -0.8190 | TP | 17429412002 |

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.01.31 20:40 | LONG | -1.2852 | -0.4347 | SL_INITIAL | 17383557001 |
| 2024.11.28 07:55 | LONG | -1.2244 | -0.5283 | SL_INITIAL | 17327802001 |
| 2025.01.22 03:05 | SHORT | -1.1909 | -0.4984 | SL_INITIAL | 17375148002 |
| 2025.11.28 04:40 | LONG | -1.1873 | -0.9389 | SL_INITIAL | 17643045001 |
| 2025.07.31 02:00 | LONG | -1.1828 | -0.7607 | SL_INITIAL | 17539269001 |
| 2025.06.17 03:55 | SHORT | -1.1760 | -0.4987 | SL_INITIAL | 17501322002 |
| 2025.07.16 06:30 | SHORT | -1.1676 | -0.2750 | SL_INITIAL | 17526471002 |
| 2025.06.30 05:10 | SHORT | -1.1647 | -0.6507 | SL_INITIAL | 17512599002 |
| 2025.09.23 01:30 | LONG | -1.1644 | -0.5739 | SL_INITIAL | 17585907001 |
| 2025.03.12 05:50 | SHORT | -1.1638 | -0.1734 | SL_INITIAL | 17417583002 |

### 7.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.2663 | -0.2764 | -0.2864 | -0.3065 | -0.3266 | -0.2945 |
| EINGEFROREN | +0.0081 | +0.0075 | +0.0069 | +0.0056 | +0.0044 | +0.0064 |
| ADAPTIV | +0.0081 | +0.0075 | +0.0069 | +0.0056 | +0.0044 | +0.0064 |
| ADAPTIV - BASIS | +0.2744 | +0.2838 | +0.2933 | +0.3122 | +0.3310 | +0.3008 |
| EINGEFROREN - BASIS | +0.2744 | +0.2838 | +0.2933 | +0.3122 | +0.3310 | +0.3008 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 7.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 364 | +0.2744 | +0.1736 | +0.3711 | 0.000 |
| EINGEFROREN | 364 | +0.2744 | +0.1736 | +0.3711 | 0.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 7.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 9 | 1 | 8 |
| im Abschlusstest | 4 | 0 | 4 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_VS_INC | 1 | 0 |
| TRADES_CAND | 7 | 4 |

Akzeptierte Modelle:

| Version | Zeit | im Abschlusstest | Training | Prüfung | R/Sig Kand. | R/Sig Basis | DD Kand. | DD Basis | t ggü. Basis |
|---|---|:---:|---:|---:|---:|---:|---:|---:|---:|
| v4 | 2024.06.05 21:34 | nein | 420 | 180 | +0.0565 | -0.2808 | 5.30 | 57.30 | 4.47 |

### 7.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| edge7_FT_BASE_AD8D059405 | BASIS | 319 | 319 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| edge7_FT_ADAPT_AD8D05958F | ADAPTIV | 25 | 25 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* edge7_FT_BASE_AD8D059405: Schließgründe SL 285, TP 34; rekonstruiert: 0
* edge7_FT_ADAPT_AD8D05958F: Schließgründe SL 21, TP 4; rekonstruiert: 0

### 7.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| edge7_FT_BASE_AD8D059405 | BASIS | 319 | 3 | 0 | 42 | 26 | 61 | 11 |
| edge7_FT_ADAPT_AD8D05958F | ADAPTIV | 25 | 0 | 338 | 1 | 26 | 61 | 11 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| edge7_FT_BASE_AD8D059405 | FROZEN_SNAPSHOT 1 |
| edge7_FT_ADAPT_AD8D05958F | FROZEN_SNAPSHOT 1 |

### 7.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| edge7_FT_ADAPT_AD8D05958F | 364 / 364 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 7.10 Abgleich mit summary.txt des EA

* edge7_FT_BASE_AD8D059405: 67 Werte verglichen, 20 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* edge7_FT_ADAPT_AD8D05958F: 67 Werte verglichen, 20 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| edge7_FT_BASE_AD8D059405 | BASELINE.total_r | -96.935900 | -96.935917 | 1.70e-05 | 1.60e-02 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | BASELINE.max_dd_r | 96.935900 | 96.935917 | 1.70e-05 | 3.19e-02 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | BASELINE.cost1_total_r | -104.254970 | -104.254987 | 1.70e-05 | 1.60e-02 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | BASELINE.cost2_total_r | -118.893110 | -118.893126 | 1.60e-05 | 1.62e-02 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | FROZEN.total_r | 2.938600 | 2.938461 | 1.39e-04 | 1.25e-03 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | FROZEN.profit_factor | 1.250435 | 1.250421 | 1.40e-05 | 1.27e-04 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | FROZEN.max_dd_r | 8.692900 | 8.692990 | 9.00e-05 | 2.50e-03 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | FROZEN.sim_net_profit | 72.155705 | 72.150000 | 1.00e-02 | 3.90e-02 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | FROZEN.skipped_winners_r | 119.534800 | 119.534809 | 9.00e-06 | 2.65e-03 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | FROZEN.skipped_losers_r | -237.462100 | -237.462145 | 4.50e-05 | 1.43e-02 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | FROZEN.cost1_total_r | 2.495076 | 2.494937 | 1.39e-04 | 1.26e-03 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | FROZEN.cost2_total_r | 1.608029 | 1.607890 | 1.39e-04 | 1.26e-03 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | ADAPTIVE.total_r | 2.938600 | 2.938461 | 1.39e-04 | 1.25e-03 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | ADAPTIVE.profit_factor | 1.250435 | 1.250421 | 1.40e-05 | 1.27e-04 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | ADAPTIVE.max_dd_r | 8.692900 | 8.692990 | 9.00e-05 | 2.50e-03 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | ADAPTIVE.sim_net_profit | 72.155705 | 72.150000 | 1.00e-02 | 3.90e-02 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | ADAPTIVE.skipped_winners_r | 119.534800 | 119.534809 | 9.00e-06 | 2.65e-03 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | ADAPTIVE.skipped_losers_r | -237.462100 | -237.462145 | 4.50e-05 | 1.43e-02 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | ADAPTIVE.cost1_total_r | 2.495076 | 2.494937 | 1.39e-04 | 1.26e-03 | RUNDUNG |
| edge7_FT_BASE_AD8D059405 | ADAPTIVE.cost2_total_r | 1.608029 | 1.607890 | 1.39e-04 | 1.26e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | BASELINE.total_r | -96.935900 | -96.935917 | 1.70e-05 | 1.60e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | BASELINE.max_dd_r | 96.935900 | 96.935917 | 1.70e-05 | 3.19e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | BASELINE.cost1_total_r | -104.254970 | -104.254987 | 1.70e-05 | 1.60e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | BASELINE.cost2_total_r | -118.893110 | -118.893126 | 1.60e-05 | 1.62e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | FROZEN.total_r | 2.938600 | 2.938461 | 1.39e-04 | 1.25e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | FROZEN.profit_factor | 1.250435 | 1.250421 | 1.40e-05 | 1.27e-04 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | FROZEN.max_dd_r | 8.692900 | 8.692990 | 9.00e-05 | 2.50e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | FROZEN.sim_net_profit | 72.155705 | 72.150000 | 1.00e-02 | 3.90e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | FROZEN.skipped_winners_r | 119.534800 | 119.534809 | 9.00e-06 | 2.65e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | FROZEN.skipped_losers_r | -237.462100 | -237.462145 | 4.50e-05 | 1.43e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | FROZEN.cost1_total_r | 2.495076 | 2.494937 | 1.39e-04 | 1.26e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | FROZEN.cost2_total_r | 1.608029 | 1.607890 | 1.39e-04 | 1.26e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | ADAPTIVE.total_r | 2.938600 | 2.938461 | 1.39e-04 | 1.25e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | ADAPTIVE.profit_factor | 1.250435 | 1.250421 | 1.40e-05 | 1.27e-04 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | ADAPTIVE.max_dd_r | 8.692900 | 8.692990 | 9.00e-05 | 2.50e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | ADAPTIVE.sim_net_profit | 72.155705 | 72.150000 | 1.00e-02 | 3.90e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | ADAPTIVE.skipped_winners_r | 119.534800 | 119.534809 | 9.00e-06 | 2.65e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | ADAPTIVE.skipped_losers_r | -237.462100 | -237.462145 | 4.50e-05 | 1.43e-02 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | ADAPTIVE.cost1_total_r | 2.495076 | 2.494937 | 1.39e-04 | 1.26e-03 | RUNDUNG |
| edge7_FT_ADAPT_AD8D05958F | ADAPTIVE.cost2_total_r | 1.608029 | 1.607890 | 1.39e-04 | 1.26e-03 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 8. Hinweise und Warnungen

Keine.

---
Definitionen: R = Ergebnis in Vielfachen des Anfangsrisikos (netto inkl. Kommission/Slippage laut EA); R/Signal = Summe R / Anzahl Basissignale im Abschlusstest (ausgelassene/blockierte Signale = 0 R); Netto (sim.) = Startkapital x (Produkt(1 + Risiko% x R) - 1); Equity-DD % mit Intra-Trade-Tief über mae_r; Profitfaktor 999 = keine Verlusttrades.
