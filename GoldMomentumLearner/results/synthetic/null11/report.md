# GoldMomentumLearner - Auswertungsbericht

Erstellt 2026-12-02 04:13:09 mit gml_report.py 1.0 aus 10 Lauf-Ordner(n).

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

| Kriterium (350 Basissignale) | Schwelle | ADAPTIV | EINGEFROREN |
|---|---|---:|---:|
| (a) Differenz R/Signal ggü. BASIS | >= +0.02 | +0.0575 (ja) | +0.0575 (ja) |
| (b) 90-%-KI der Differenz je Signal | untere Grenze > 0 | [-0.0242; +0.1384] (**NEIN**) | [-0.0242; +0.1384] (**NEIN**) |
| (c) Max-DD in R (BASIS 42.34) | <= BASIS + 2 R | 27.71 (ja) | 27.71 (ja) |
| (d) Differenz R/Signal bei +0.10 Kosten | >= +0.02 | +0.0700 (ja) | +0.0700 (ja) |
| (e) Zufallsfilter gleicher Größe (2000) | Anteil >= Variante <= 0.05 | 0.522; Zufall Mittel -0.0487 (**NEIN**) | 0.522; Zufall Mittel -0.0487 (**NEIN**) |
| **Alle Kriterien erfüllt** |  | nein | nein |

**Absolut: Auch die empfohlene Variante BASIS ist im Abschlusstest NICHT profitabel (R/Signal -0.1084, bei +0.10 Kosten -0.1271) - kein Beleg für einen Echtgeld-Einsatz.**

**Festes Ziel (FT): kein robuster Vorteil des Lernens gefunden - die Basisstrategie bleibt Standard.**

| Kriterium (350 Basissignale) | Schwelle | ADAPTIV | EINGEFROREN |
|---|---|---:|---:|
| (a) Differenz R/Signal ggü. BASIS | >= +0.02 | +0.0712 (ja) | +0.0712 (ja) |
| (b) 90-%-KI der Differenz je Signal | untere Grenze > 0 | [-0.0050; +0.1471] (**NEIN**) | [-0.0050; +0.1471] (**NEIN**) |
| (c) Max-DD in R (BASIS 35.81) | <= BASIS + 2 R | 21.37 (ja) | 21.37 (ja) |
| (d) Differenz R/Signal bei +0.10 Kosten | >= +0.02 | +0.0839 (ja) | +0.0839 (ja) |
| (e) Zufallsfilter gleicher Größe (2000) | Anteil >= Variante <= 0.05 | 0.271; Zufall Mittel -0.0428 (**NEIN**) | 0.271; Zufall Mittel -0.0428 (**NEIN**) |
| **Alle Kriterien erfüllt** |  | nein | nein |

**Absolut: Auch die empfohlene Variante BASIS ist im Abschlusstest NICHT profitabel (R/Signal -0.0938, bei +0.10 Kosten -0.1126) - kein Beleg für einen Echtgeld-Einsatz.**

**Gesamt: Es wurde kein robuster Vorteil des Lernfilters gefunden. Die Basisstrategie (BASELINE) bleibt die Standardeinstellung.**

Abgleich mit summary.txt: 212 Wert(e) mit Differenz > 1e-06, davon 0 nicht durch die CSV-Rundung erklärbar (Details je Szenario).

## 3. Datengrundlage

| Lauf-Ordner | RunTag | Exit | ausgef. Variante | Symbol | Abschlusstest ab (EA) | Beob. | echte Trades | Modellprüf. | Komm./Slip. | summary.txt | account_report |
|---|---|---|---|---|---|---:|---:|---:|---|---|---|
| null11_FT_ADAPT_A9BCDFBB01 | null11 | FT | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1092 | 130 | 8 | 7.00 / 0.05 | ja | ja |
| null11_FT_ADAPT_A9F16288CF | null11 | FT | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1092 | 42 | 8 | 14.00 / 0.15 | ja | ja |
| null11_FT_BASE_A9870F88E5 | null11 | FT | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1092 | 288 | 8 | 7.00 / 0.05 | ja | ja |
| null11_FT_BASE_A9F16188E2 | null11 | FT | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1092 | 287 | 8 | 14.00 / 0.15 | ja | ja |
| null11_FT_FROZEN_A9BCD59433 | null11 | FT | EINGEFROREN | XAUUSD.r | 2024.11.12 00:00 | 1092 | 130 | 8 | 7.00 / 0.05 | ja | ja |
| null11_TR_ADAPT_A9506689F2 | null11 | TR | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1092 | 132 | 8 | 7.00 / 0.05 | ja | ja |
| null11_TR_ADAPT_A987108BEF | null11 | TR | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1092 | 286 | 8 | 14.00 / 0.15 | ja | ja |
| null11_TR_BASE_A9176810C22 | null11 | TR | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1092 | 287 | 8 | 7.00 / 0.05 | ja | ja |
| null11_TR_BASE_A950668B45 | null11 | TR | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1092 | 286 | 8 | 14.00 / 0.15 | ja | ja |
| null11_TR_FROZEN_A9176810CA8 | null11 | TR | EINGEFROREN | XAUUSD.r | 2024.11.12 00:00 | 1092 | 132 | 8 | 7.00 / 0.05 | ja | ja |

Hinweis: Jeder Lauf protokolliert ALLE drei Politiken (BASIS, EINGEFROREN, ADAPTIV) für jedes Basissignal, da der Lernprozess unabhängig von der ausgeführten Variante läuft. Läufe mit identischen Strategie-/Kosteneingaben bilden ein Szenario; die virtuelle Auswertung nutzt den Referenzlauf, die übrigen werden auf Gleichheit geprüft. Reale Kontozahlen stammen je Variante aus dem Lauf, der diese Variante ausgeführt hat.

## 4. Trend-Runner (TR) - Hauptszenario - Kommission 7.00/Lot, Slippage 0.05

Referenzlauf `null11_TR_BASE_A9176810C22` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 06:05 bis 2025.11.28 07:00) | **350 Basissignale** (von 1092 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 4.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 350 | 350 | 288 | 62 | -37.92 | -0.1084 | 0.77 | 42.34 | -919.31 | 0.9081 | 10.24 |
| EINGEFROREN | 350 | 146 | 132 | 14 | -17.81 | -0.0509 | 0.77 | 27.71 | -442.23 | 0.9558 | 6.92 |
| ADAPTIV | 350 | 146 | 132 | 14 | -17.81 | -0.0509 | 0.77 | 27.71 | -442.23 | 0.9558 | 6.92 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 61 | 1 | 0 | 0 | 0 |
| EINGEFROREN | 14 | 0 | 0 | 0 | 0 |
| ADAPTIV | 14 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

Aktive Modellversionen im Abschlusstest: v1 | eingefrorene Version(en): v1 | Quellen (0=live, 1=Replay): 0: 350

### 4.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null11_TR_BASE_A9176810C22 | BASIS | -875.47 | 0.75 | 287 | 9.97 | 287 | -875.47 | -40.85 | 288 | -37.92 | -919.31 |
| null11_TR_FROZEN_A9176810CA8 | EINGEFROREN | -343.40 | 0.77 | 132 | 5.19 | 132 | -343.40 | -17.85 | 132 | -17.81 | -442.23 |
| null11_TR_ADAPT_A9506689F2 | ADAPTIV | -343.40 | 0.77 | 132 | 5.19 | 132 | -343.40 | -17.85 | 132 | -17.81 | -442.23 |

summary.txt und account_report.json stimmen überein (null11_TR_BASE_A9176810C22: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null11_TR_FROZEN_A9176810CA8: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null11_TR_ADAPT_A9506689F2: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 4.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 204 | 43 | +83.27 | 161 | -118.52 | -35.25 |
| EINGEFROREN | 204 | 43 | +83.27 | 161 | -118.52 | -35.25 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.01.01 22:00 | LONG | +6.3800 | -0.0626 | TRAIL | 17357685001 |
| 2025.11.28 07:00 | LONG | +4.4171 | -0.0701 | TRAIL | 17643129001 |
| 2025.02.06 02:25 | SHORT | +3.7009 | -0.1638 | TRAIL | 17388084002 |
| 2025.04.24 20:40 | SHORT | +3.2877 | -0.0214 | TRAIL | 17455269002 |
| 2024.12.11 21:25 | LONG | +3.2606 | -0.1219 | TRAIL | 17339520001 |
| 2025.08.07 01:35 | SHORT | +2.9836 | -0.2146 | TRAIL | 17545302002 |
| 2025.08.06 22:35 | SHORT | +2.9707 | -0.1021 | TRAIL | 17545194002 |
| 2024.12.19 22:50 | SHORT | +2.9194 | -0.0888 | TRAIL | 17346483002 |
| 2025.07.04 05:25 | SHORT | +2.8392 | -0.1183 | TRAIL | 17516064002 |
| 2025.09.09 22:50 | SHORT | +2.8033 | -0.0807 | TRAIL | 17574579002 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.05 04:05 | SHORT | -3.4943 | -0.1414 | SL_INITIAL | 17543664002 |
| 2025.06.12 22:35 | LONG | -1.8760 | -0.0795 | SL_INITIAL | 17497674001 |
| 2024.12.31 02:45 | SHORT | -1.2147 | -0.0699 | SL_INITIAL | 17356128002 |
| 2025.09.25 08:15 | LONG | -1.1406 | -0.2199 | SL_INITIAL | 17587878001 |
| 2025.06.17 07:00 | SHORT | -1.1317 | -0.1785 | SL_INITIAL | 17501433002 |
| 2025.01.29 02:35 | LONG | -1.1232 | -0.2376 | SL_INITIAL | 17381178001 |
| 2025.09.09 07:20 | SHORT | -1.1207 | -0.2041 | SL_INITIAL | 17574021002 |
| 2025.02.25 08:05 | LONG | -1.1084 | -0.0633 | SL_INITIAL | 17404704001 |
| 2025.05.16 20:15 | LONG | -1.1074 | -0.0689 | SL_INITIAL | 17474262001 |
| 2025.03.03 02:55 | LONG | -1.0976 | -0.2156 | SL_INITIAL | 17409702001 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.01.01 22:00 | LONG | +6.3800 | -0.0626 | TRAIL | 17357685001 |
| 2025.11.28 07:00 | LONG | +4.4171 | -0.0701 | TRAIL | 17643129001 |
| 2025.02.06 02:25 | SHORT | +3.7009 | -0.1638 | TRAIL | 17388084002 |
| 2025.04.24 20:40 | SHORT | +3.2877 | -0.0214 | TRAIL | 17455269002 |
| 2024.12.11 21:25 | LONG | +3.2606 | -0.1219 | TRAIL | 17339520001 |
| 2025.08.07 01:35 | SHORT | +2.9836 | -0.2146 | TRAIL | 17545302002 |
| 2025.08.06 22:35 | SHORT | +2.9707 | -0.1021 | TRAIL | 17545194002 |
| 2024.12.19 22:50 | SHORT | +2.9194 | -0.0888 | TRAIL | 17346483002 |
| 2025.07.04 05:25 | SHORT | +2.8392 | -0.1183 | TRAIL | 17516064002 |
| 2025.09.09 22:50 | SHORT | +2.8033 | -0.0807 | TRAIL | 17574579002 |

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.05 04:05 | SHORT | -3.4943 | -0.1414 | SL_INITIAL | 17543664002 |
| 2025.06.12 22:35 | LONG | -1.8760 | -0.0795 | SL_INITIAL | 17497674001 |
| 2024.12.31 02:45 | SHORT | -1.2147 | -0.0699 | SL_INITIAL | 17356128002 |
| 2025.09.25 08:15 | LONG | -1.1406 | -0.2199 | SL_INITIAL | 17587878001 |
| 2025.06.17 07:00 | SHORT | -1.1317 | -0.1785 | SL_INITIAL | 17501433002 |
| 2025.01.29 02:35 | LONG | -1.1232 | -0.2376 | SL_INITIAL | 17381178001 |
| 2025.09.09 07:20 | SHORT | -1.1207 | -0.2041 | SL_INITIAL | 17574021002 |
| 2025.02.25 08:05 | LONG | -1.1084 | -0.0633 | SL_INITIAL | 17404704001 |
| 2025.05.16 20:15 | LONG | -1.1074 | -0.0689 | SL_INITIAL | 17474262001 |
| 2025.03.03 02:55 | LONG | -1.0976 | -0.2156 | SL_INITIAL | 17409702001 |

### 4.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.1084 | -0.1177 | -0.1271 | -0.1459 | -0.1647 | -0.1215 |
| EINGEFROREN | -0.0509 | -0.0540 | -0.0571 | -0.0633 | -0.0695 | -0.0552 |
| ADAPTIV | -0.0509 | -0.0540 | -0.0571 | -0.0633 | -0.0695 | -0.0552 |
| ADAPTIV - BASIS | +0.0575 | +0.0638 | +0.0700 | +0.0826 | +0.0952 | +0.0663 |
| EINGEFROREN - BASIS | +0.0575 | +0.0638 | +0.0700 | +0.0826 | +0.0952 | +0.0663 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 4.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 350 | +0.0575 | -0.0242 | +0.1384 | 0.121 |
| EINGEFROREN | 350 | +0.0575 | -0.0242 | +0.1384 | 0.121 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 4.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 8 | 1 | 7 |
| im Abschlusstest | 3 | 0 | 3 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_NOT_POSITIVE | 4 | 3 |
| RPS_VS_INC | 3 | 0 |

Akzeptierte Modelle:

| Version | Zeit | im Abschlusstest | Training | Prüfung | R/Sig Kand. | R/Sig Basis | DD Kand. | DD Basis | t ggü. Basis |
|---|---|:---:|---:|---:|---:|---:|---:|---:|---:|
| v1 | 2023.05.01 01:09 | nein | 210 | 90 | +0.1544 | -0.1214 | 6.27 | 17.88 | 3.98 |

### 4.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null11_TR_BASE_A9176810C22 | BASIS | 287 | 287 | -0.0003 | -0.0004 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null11_TR_FROZEN_A9176810CA8 | EINGEFROREN | 132 | 132 | -0.0003 | -0.0004 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null11_TR_ADAPT_A9506689F2 | ADAPTIV | 132 | 132 | -0.0003 | -0.0004 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* null11_TR_BASE_A9176810C22: Schließgründe SL 287; rekonstruiert: 0
* null11_TR_FROZEN_A9176810CA8: Schließgründe SL 132; rekonstruiert: 0
* null11_TR_ADAPT_A9506689F2: Schließgründe SL 132; rekonstruiert: 0

### 4.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | LOCK_DAY | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| null11_TR_BASE_A9176810C22 | BASIS | 287 | 3 | 2 | 0 | 58 | 31 | 53 | 12 |
| null11_TR_FROZEN_A9176810CA8 | EINGEFROREN | 132 | 0 | 0 | 204 | 14 | 31 | 53 | 12 |
| null11_TR_ADAPT_A9506689F2 | ADAPTIV | 132 | 0 | 0 | 204 | 14 | 31 | 53 | 12 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| null11_TR_BASE_A9176810C22 | LOCK_DAY 1, FROZEN_SNAPSHOT 1 |
| null11_TR_FROZEN_A9176810CA8 | FROZEN_SNAPSHOT 1 |
| null11_TR_ADAPT_A9506689F2 | FROZEN_SNAPSHOT 1 |

### 4.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| null11_TR_FROZEN_A9176810CA8 | 350 / 350 | 0 | 0 | 0.000000 | 0 | 0 | ja |
| null11_TR_ADAPT_A9506689F2 | 350 / 350 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 4.10 Abgleich mit summary.txt des EA

* null11_TR_BASE_A9176810C22: 67 Werte verglichen, 20 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null11_TR_FROZEN_A9176810CA8: 67 Werte verglichen, 20 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null11_TR_ADAPT_A9506689F2: 67 Werte verglichen, 20 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| null11_TR_BASE_A9176810C22 | BASELINE.total_r | -37.924200 | -37.924207 | 7.00e-06 | 1.44e-02 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | BASELINE.max_dd_r | 42.341300 | 42.341268 | 3.20e-05 | 2.88e-02 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | BASELINE.cost1_total_r | -44.500392 | -44.500398 | 6.00e-06 | 1.45e-02 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | BASELINE.cost2_total_r | -57.652775 | -57.652782 | 7.00e-06 | 1.47e-02 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | FROZEN.total_r | -17.813500 | -17.813301 | 1.99e-04 | 6.60e-03 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | FROZEN.profit_factor | 0.765086 | 0.765089 | 3.00e-06 | 7.19e-05 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | FROZEN.max_dd_r | 27.711600 | 27.711645 | 4.50e-05 | 1.32e-02 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | FROZEN.sim_net_profit | -442.226001 | -442.220000 | 1.00e-02 | 1.72e-01 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | FROZEN.skipped_winners_r | 83.270100 | 83.269921 | 1.79e-04 | 2.15e-03 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | FROZEN.skipped_losers_r | -118.516800 | -118.516838 | 3.80e-05 | 8.05e-03 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | FROZEN.cost1_total_r | -19.984944 | -19.984745 | 1.99e-04 | 6.62e-03 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | FROZEN.cost2_total_r | -24.327833 | -24.327634 | 1.99e-04 | 6.66e-03 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | ADAPTIVE.total_r | -17.813500 | -17.813301 | 1.99e-04 | 6.60e-03 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | ADAPTIVE.profit_factor | 0.765086 | 0.765089 | 3.00e-06 | 7.19e-05 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | ADAPTIVE.max_dd_r | 27.711600 | 27.711645 | 4.50e-05 | 1.32e-02 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | ADAPTIVE.sim_net_profit | -442.226001 | -442.220000 | 1.00e-02 | 1.72e-01 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | ADAPTIVE.skipped_winners_r | 83.270100 | 83.269921 | 1.79e-04 | 2.15e-03 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | ADAPTIVE.skipped_losers_r | -118.516800 | -118.516838 | 3.80e-05 | 8.05e-03 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | ADAPTIVE.cost1_total_r | -19.984944 | -19.984745 | 1.99e-04 | 6.62e-03 | RUNDUNG |
| null11_TR_BASE_A9176810C22 | ADAPTIVE.cost2_total_r | -24.327833 | -24.327634 | 1.99e-04 | 6.66e-03 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | BASELINE.total_r | -37.924200 | -37.924207 | 7.00e-06 | 1.44e-02 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | BASELINE.max_dd_r | 42.341300 | 42.341268 | 3.20e-05 | 2.88e-02 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | BASELINE.cost1_total_r | -44.500392 | -44.500398 | 6.00e-06 | 1.45e-02 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | BASELINE.cost2_total_r | -57.652775 | -57.652782 | 7.00e-06 | 1.47e-02 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | FROZEN.total_r | -17.813500 | -17.813301 | 1.99e-04 | 6.60e-03 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | FROZEN.profit_factor | 0.765086 | 0.765089 | 3.00e-06 | 7.19e-05 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | FROZEN.max_dd_r | 27.711600 | 27.711645 | 4.50e-05 | 1.32e-02 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | FROZEN.sim_net_profit | -442.226001 | -442.220000 | 1.00e-02 | 1.72e-01 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | FROZEN.skipped_winners_r | 83.270100 | 83.269921 | 1.79e-04 | 2.15e-03 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | FROZEN.skipped_losers_r | -118.516800 | -118.516838 | 3.80e-05 | 8.05e-03 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | FROZEN.cost1_total_r | -19.984944 | -19.984745 | 1.99e-04 | 6.62e-03 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | FROZEN.cost2_total_r | -24.327833 | -24.327634 | 1.99e-04 | 6.66e-03 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | ADAPTIVE.total_r | -17.813500 | -17.813301 | 1.99e-04 | 6.60e-03 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | ADAPTIVE.profit_factor | 0.765086 | 0.765089 | 3.00e-06 | 7.19e-05 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | ADAPTIVE.max_dd_r | 27.711600 | 27.711645 | 4.50e-05 | 1.32e-02 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | ADAPTIVE.sim_net_profit | -442.226001 | -442.220000 | 1.00e-02 | 1.72e-01 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | ADAPTIVE.skipped_winners_r | 83.270100 | 83.269921 | 1.79e-04 | 2.15e-03 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | ADAPTIVE.skipped_losers_r | -118.516800 | -118.516838 | 3.80e-05 | 8.05e-03 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | ADAPTIVE.cost1_total_r | -19.984944 | -19.984745 | 1.99e-04 | 6.62e-03 | RUNDUNG |
| null11_TR_FROZEN_A9176810CA8 | ADAPTIVE.cost2_total_r | -24.327833 | -24.327634 | 1.99e-04 | 6.66e-03 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | BASELINE.total_r | -37.924200 | -37.924207 | 7.00e-06 | 1.44e-02 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | BASELINE.max_dd_r | 42.341300 | 42.341268 | 3.20e-05 | 2.88e-02 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | BASELINE.cost1_total_r | -44.500392 | -44.500398 | 6.00e-06 | 1.45e-02 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | BASELINE.cost2_total_r | -57.652775 | -57.652782 | 7.00e-06 | 1.47e-02 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | FROZEN.total_r | -17.813500 | -17.813301 | 1.99e-04 | 6.60e-03 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | FROZEN.profit_factor | 0.765086 | 0.765089 | 3.00e-06 | 7.19e-05 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | FROZEN.max_dd_r | 27.711600 | 27.711645 | 4.50e-05 | 1.32e-02 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | FROZEN.sim_net_profit | -442.226001 | -442.220000 | 1.00e-02 | 1.72e-01 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | FROZEN.skipped_winners_r | 83.270100 | 83.269921 | 1.79e-04 | 2.15e-03 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | FROZEN.skipped_losers_r | -118.516800 | -118.516838 | 3.80e-05 | 8.05e-03 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | FROZEN.cost1_total_r | -19.984944 | -19.984745 | 1.99e-04 | 6.62e-03 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | FROZEN.cost2_total_r | -24.327833 | -24.327634 | 1.99e-04 | 6.66e-03 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | ADAPTIVE.total_r | -17.813500 | -17.813301 | 1.99e-04 | 6.60e-03 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | ADAPTIVE.profit_factor | 0.765086 | 0.765089 | 3.00e-06 | 7.19e-05 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | ADAPTIVE.max_dd_r | 27.711600 | 27.711645 | 4.50e-05 | 1.32e-02 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | ADAPTIVE.sim_net_profit | -442.226001 | -442.220000 | 1.00e-02 | 1.72e-01 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | ADAPTIVE.skipped_winners_r | 83.270100 | 83.269921 | 1.79e-04 | 2.15e-03 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | ADAPTIVE.skipped_losers_r | -118.516800 | -118.516838 | 3.80e-05 | 8.05e-03 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | ADAPTIVE.cost1_total_r | -19.984944 | -19.984745 | 1.99e-04 | 6.62e-03 | RUNDUNG |
| null11_TR_ADAPT_A9506689F2 | ADAPTIVE.cost2_total_r | -24.327833 | -24.327634 | 1.99e-04 | 6.66e-03 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 5. Trend-Runner (TR) - Kostenstress - Kommission 14.00/Lot, Slippage 0.15

Referenzlauf `null11_TR_BASE_A950668B45` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 06:05 bis 2025.11.28 07:00) | **350 Basissignale** (von 1092 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 5.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 350 | 350 | 287 | 63 | -62.63 | -0.1789 | 0.64 | 63.48 | -1462.33 | 0.8538 | 14.87 |
| EINGEFROREN | 350 | 350 | 287 | 63 | -62.63 | -0.1789 | 0.64 | 63.48 | -1462.33 | 0.8538 | 14.87 |
| ADAPTIV | 350 | 350 | 287 | 63 | -62.63 | -0.1789 | 0.64 | 63.48 | -1462.33 | 0.8538 | 14.87 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 62 | 1 | 0 | 0 | 0 |
| EINGEFROREN | 62 | 1 | 0 | 0 | 0 |
| ADAPTIV | 62 | 1 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.
* ADAPTIV: Im Abschlusstest war nie ein akzeptiertes Modell aktiv - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 350

### 5.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null11_TR_BASE_A950668B45 | BASIS | -1410.53 | 0.60 | 286 | 14.43 | 286 | -1410.53 | -65.37 | 287 | -62.63 | -1462.33 |
| null11_TR_ADAPT_A987108BEF | ADAPTIV | -1410.53 | 0.60 | 286 | 14.43 | 286 | -1410.53 | -65.37 | 287 | -62.63 | -1462.33 |

summary.txt und account_report.json stimmen überein (null11_TR_BASE_A950668B45: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null11_TR_ADAPT_A987108BEF: profit, trades, equity_dd, initial_deposit).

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
| BASIS | -0.1789 | -0.1880 | -0.1971 | -0.2153 | -0.2335 | -0.2044 |
| EINGEFROREN | -0.1789 | -0.1880 | -0.1971 | -0.2153 | -0.2335 | -0.2044 |
| ADAPTIV | -0.1789 | -0.1880 | -0.1971 | -0.2153 | -0.2335 | -0.2044 |
| ADAPTIV - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 5.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 350 | +0.0000 | +0.0000 | +0.0000 | 1.000 |
| EINGEFROREN | 350 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 5.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 8 | 0 | 8 |
| im Abschlusstest | 3 | 0 | 3 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_NOT_POSITIVE | 4 | 1 |
| TRADES_CAND | 3 | 2 |
| TSTAT_VS_BASE | 1 | 0 |

### 5.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null11_TR_BASE_A950668B45 | BASIS | 286 | 286 | +0.0000 | +0.0000 | 0.0000 | -0.000 / -0.000 | 0.0 | +0.0000 | +0.0000 |
| null11_TR_ADAPT_A987108BEF | ADAPTIV | 286 | 286 | +0.0000 | +0.0000 | 0.0000 | -0.000 / -0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* null11_TR_BASE_A950668B45: Schließgründe SL 286; rekonstruiert: 0
* null11_TR_ADAPT_A987108BEF: Schließgründe SL 286; rekonstruiert: 0

### 5.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | LOCK_DAY | MAX_TRADES_DAY | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| null11_TR_BASE_A950668B45 | BASIS | 286 | 3 | 2 | 59 | 31 | 53 | 12 |
| null11_TR_ADAPT_A987108BEF | ADAPTIV | 286 | 3 | 2 | 59 | 31 | 53 | 12 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| null11_TR_BASE_A950668B45 | LOCK_DAY 1, FROZEN_SNAPSHOT 1 |
| null11_TR_ADAPT_A987108BEF | LOCK_DAY 1, FROZEN_SNAPSHOT 1 |

### 5.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| null11_TR_ADAPT_A987108BEF | 350 / 350 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 5.10 Abgleich mit summary.txt des EA

* null11_TR_BASE_A950668B45: 67 Werte verglichen, 24 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null11_TR_ADAPT_A987108BEF: 67 Werte verglichen, 24 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| null11_TR_BASE_A950668B45 | BASELINE.total_r | -62.627000 | -62.626619 | 3.81e-04 | 1.44e-02 | RUNDUNG |
| null11_TR_BASE_A950668B45 | BASELINE.profit_factor | 0.643857 | 0.643859 | 2.00e-06 | 5.94e-05 | RUNDUNG |
| null11_TR_BASE_A950668B45 | BASELINE.max_dd_r | 63.482200 | 63.481823 | 3.77e-04 | 2.87e-02 | RUNDUNG |
| null11_TR_BASE_A950668B45 | BASELINE.sim_net_profit | -1462.325648 | -1462.320000 | 1.00e-02 | 3.28e-01 | RUNDUNG |
| null11_TR_BASE_A950668B45 | BASELINE.sim_max_equity_dd_pct | 14.866125 | 14.866000 | 1.00e-04 | 3.88e-03 | RUNDUNG |
| null11_TR_BASE_A950668B45 | BASELINE.cost1_total_r | -68.996684 | -68.996303 | 3.81e-04 | 1.44e-02 | RUNDUNG |
| null11_TR_BASE_A950668B45 | BASELINE.cost2_total_r | -81.736052 | -81.735671 | 3.81e-04 | 1.46e-02 | RUNDUNG |
| null11_TR_BASE_A950668B45 | BASELINE.cost2_rps | -0.233532 | -0.233530 | 2.00e-06 | 4.27e-05 | RUNDUNG |
| null11_TR_BASE_A950668B45 | FROZEN.total_r | -62.627000 | -62.626619 | 3.81e-04 | 1.44e-02 | RUNDUNG |
| null11_TR_BASE_A950668B45 | FROZEN.profit_factor | 0.643857 | 0.643859 | 2.00e-06 | 5.94e-05 | RUNDUNG |
| null11_TR_BASE_A950668B45 | FROZEN.max_dd_r | 63.482200 | 63.481823 | 3.77e-04 | 2.87e-02 | RUNDUNG |
| null11_TR_BASE_A950668B45 | FROZEN.sim_net_profit | -1462.325648 | -1462.320000 | 1.00e-02 | 3.28e-01 | RUNDUNG |
| null11_TR_BASE_A950668B45 | FROZEN.sim_max_equity_dd_pct | 14.866125 | 14.866000 | 1.00e-04 | 3.88e-03 | RUNDUNG |
| null11_TR_BASE_A950668B45 | FROZEN.cost1_total_r | -68.996684 | -68.996303 | 3.81e-04 | 1.44e-02 | RUNDUNG |
| null11_TR_BASE_A950668B45 | FROZEN.cost2_total_r | -81.736052 | -81.735671 | 3.81e-04 | 1.46e-02 | RUNDUNG |
| null11_TR_BASE_A950668B45 | FROZEN.cost2_rps | -0.233532 | -0.233530 | 2.00e-06 | 4.27e-05 | RUNDUNG |
| null11_TR_BASE_A950668B45 | ADAPTIVE.total_r | -62.627000 | -62.626619 | 3.81e-04 | 1.44e-02 | RUNDUNG |
| null11_TR_BASE_A950668B45 | ADAPTIVE.profit_factor | 0.643857 | 0.643859 | 2.00e-06 | 5.94e-05 | RUNDUNG |
| null11_TR_BASE_A950668B45 | ADAPTIVE.max_dd_r | 63.482200 | 63.481823 | 3.77e-04 | 2.87e-02 | RUNDUNG |
| null11_TR_BASE_A950668B45 | ADAPTIVE.sim_net_profit | -1462.325648 | -1462.320000 | 1.00e-02 | 3.28e-01 | RUNDUNG |
| null11_TR_BASE_A950668B45 | ADAPTIVE.sim_max_equity_dd_pct | 14.866125 | 14.866000 | 1.00e-04 | 3.88e-03 | RUNDUNG |
| null11_TR_BASE_A950668B45 | ADAPTIVE.cost1_total_r | -68.996684 | -68.996303 | 3.81e-04 | 1.44e-02 | RUNDUNG |
| null11_TR_BASE_A950668B45 | ADAPTIVE.cost2_total_r | -81.736052 | -81.735671 | 3.81e-04 | 1.46e-02 | RUNDUNG |
| null11_TR_BASE_A950668B45 | ADAPTIVE.cost2_rps | -0.233532 | -0.233530 | 2.00e-06 | 4.27e-05 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | BASELINE.total_r | -62.627000 | -62.626619 | 3.81e-04 | 1.44e-02 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | BASELINE.profit_factor | 0.643857 | 0.643859 | 2.00e-06 | 5.94e-05 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | BASELINE.max_dd_r | 63.482200 | 63.481823 | 3.77e-04 | 2.87e-02 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | BASELINE.sim_net_profit | -1462.325648 | -1462.320000 | 1.00e-02 | 3.28e-01 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | BASELINE.sim_max_equity_dd_pct | 14.866125 | 14.866000 | 1.00e-04 | 3.88e-03 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | BASELINE.cost1_total_r | -68.996684 | -68.996303 | 3.81e-04 | 1.44e-02 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | BASELINE.cost2_total_r | -81.736052 | -81.735671 | 3.81e-04 | 1.46e-02 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | BASELINE.cost2_rps | -0.233532 | -0.233530 | 2.00e-06 | 4.27e-05 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | FROZEN.total_r | -62.627000 | -62.626619 | 3.81e-04 | 1.44e-02 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | FROZEN.profit_factor | 0.643857 | 0.643859 | 2.00e-06 | 5.94e-05 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | FROZEN.max_dd_r | 63.482200 | 63.481823 | 3.77e-04 | 2.87e-02 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | FROZEN.sim_net_profit | -1462.325648 | -1462.320000 | 1.00e-02 | 3.28e-01 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | FROZEN.sim_max_equity_dd_pct | 14.866125 | 14.866000 | 1.00e-04 | 3.88e-03 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | FROZEN.cost1_total_r | -68.996684 | -68.996303 | 3.81e-04 | 1.44e-02 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | FROZEN.cost2_total_r | -81.736052 | -81.735671 | 3.81e-04 | 1.46e-02 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | FROZEN.cost2_rps | -0.233532 | -0.233530 | 2.00e-06 | 4.27e-05 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | ADAPTIVE.total_r | -62.627000 | -62.626619 | 3.81e-04 | 1.44e-02 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | ADAPTIVE.profit_factor | 0.643857 | 0.643859 | 2.00e-06 | 5.94e-05 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | ADAPTIVE.max_dd_r | 63.482200 | 63.481823 | 3.77e-04 | 2.87e-02 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | ADAPTIVE.sim_net_profit | -1462.325648 | -1462.320000 | 1.00e-02 | 3.28e-01 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | ADAPTIVE.sim_max_equity_dd_pct | 14.866125 | 14.866000 | 1.00e-04 | 3.88e-03 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | ADAPTIVE.cost1_total_r | -68.996684 | -68.996303 | 3.81e-04 | 1.44e-02 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | ADAPTIVE.cost2_total_r | -81.736052 | -81.735671 | 3.81e-04 | 1.46e-02 | RUNDUNG |
| null11_TR_ADAPT_A987108BEF | ADAPTIVE.cost2_rps | -0.233532 | -0.233530 | 2.00e-06 | 4.27e-05 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 6. Festes Ziel (FT) - Hauptszenario - Kommission 7.00/Lot, Slippage 0.05

Referenzlauf `null11_FT_BASE_A9870F88E5` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 06:05 bis 2025.11.28 07:00) | **350 Basissignale** (von 1092 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 6.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 350 | 350 | 289 | 61 | -32.83 | -0.0938 | 0.80 | 35.81 | -802.94 | 0.9197 | 8.77 |
| EINGEFROREN | 350 | 142 | 130 | 12 | -7.91 | -0.0226 | 0.89 | 21.37 | -203.58 | 0.9796 | 5.42 |
| ADAPTIV | 350 | 142 | 130 | 12 | -7.91 | -0.0226 | 0.89 | 21.37 | -203.58 | 0.9796 | 5.42 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 60 | 1 | 0 | 0 | 0 |
| EINGEFROREN | 12 | 0 | 0 | 0 | 0 |
| ADAPTIV | 12 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

Aktive Modellversionen im Abschlusstest: v1 | eingefrorene Version(en): v1 | Quellen (0=live, 1=Replay): 0: 350

### 6.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null11_FT_BASE_A9870F88E5 | BASIS | -736.61 | 0.79 | 288 | 8.16 | 288 | -736.61 | -35.89 | 289 | -32.83 | -802.94 |
| null11_FT_FROZEN_A9BCD59433 | EINGEFROREN | -122.58 | 0.92 | 130 | 4.18 | 130 | -122.58 | -7.94 | 130 | -7.91 | -203.58 |
| null11_FT_ADAPT_A9BCDFBB01 | ADAPTIV | -122.58 | 0.92 | 130 | 4.18 | 130 | -122.58 | -7.94 | 130 | -7.91 | -203.58 |

summary.txt und account_report.json stimmen überein (null11_FT_BASE_A9870F88E5: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null11_FT_FROZEN_A9BCD59433: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null11_FT_ADAPT_A9BCDFBB01: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 6.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 208 | 44 | +82.94 | 164 | -119.59 | -36.65 |
| EINGEFROREN | 208 | 44 | +82.94 | 164 | -119.59 | -36.65 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.02.06 02:25 | SHORT | +3.0872 | -0.1434 | TP | 17388084002 |
| 2025.07.17 22:00 | LONG | +3.0339 | -0.0872 | TP | 17527893001 |
| 2025.01.01 22:00 | LONG | +3.0150 | -0.0420 | TP | 17357685001 |
| 2024.12.24 22:50 | LONG | +3.0045 | -0.0928 | TP | 17350803001 |
| 2024.12.24 20:10 | LONG | +3.0031 | -0.0915 | TP | 17350707001 |
| 2025.01.22 20:00 | SHORT | +3.0028 | -0.0504 | TP | 17375757002 |
| 2025.09.09 22:50 | SHORT | +2.9986 | -0.0743 | TP | 17574579002 |
| 2025.08.21 19:40 | LONG | +2.9983 | -0.0348 | TP | 17558049001 |
| 2025.07.04 05:25 | SHORT | +2.9946 | -0.1090 | TP | 17516064002 |
| 2025.05.30 20:15 | SHORT | +2.9944 | -0.0241 | TP | 17486358002 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.05 04:05 | SHORT | -3.4943 | -0.1324 | SL_INITIAL | 17543664002 |
| 2025.06.12 22:35 | LONG | -1.8760 | -0.0685 | SL_INITIAL | 17497674001 |
| 2024.12.31 02:45 | SHORT | -1.2147 | -0.0409 | SL_INITIAL | 17356128002 |
| 2025.09.25 08:15 | LONG | -1.1406 | -0.2192 | SL_INITIAL | 17587878001 |
| 2025.06.17 07:00 | SHORT | -1.1317 | -0.1788 | SL_INITIAL | 17501433002 |
| 2025.01.29 02:35 | LONG | -1.1232 | -0.2021 | SL_INITIAL | 17381178001 |
| 2025.09.09 07:20 | SHORT | -1.1207 | -0.2011 | SL_INITIAL | 17574021002 |
| 2025.02.25 08:05 | LONG | -1.1084 | -0.0752 | SL_INITIAL | 17404704001 |
| 2025.05.16 20:15 | LONG | -1.1074 | -0.0463 | SL_INITIAL | 17474262001 |
| 2025.03.03 02:55 | LONG | -1.0976 | -0.1962 | SL_INITIAL | 17409702001 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.02.06 02:25 | SHORT | +3.0872 | -0.1434 | TP | 17388084002 |
| 2025.07.17 22:00 | LONG | +3.0339 | -0.0872 | TP | 17527893001 |
| 2025.01.01 22:00 | LONG | +3.0150 | -0.0420 | TP | 17357685001 |
| 2024.12.24 22:50 | LONG | +3.0045 | -0.0928 | TP | 17350803001 |
| 2024.12.24 20:10 | LONG | +3.0031 | -0.0915 | TP | 17350707001 |
| 2025.01.22 20:00 | SHORT | +3.0028 | -0.0504 | TP | 17375757002 |
| 2025.09.09 22:50 | SHORT | +2.9986 | -0.0743 | TP | 17574579002 |
| 2025.08.21 19:40 | LONG | +2.9983 | -0.0348 | TP | 17558049001 |
| 2025.07.04 05:25 | SHORT | +2.9946 | -0.1090 | TP | 17516064002 |
| 2025.05.30 20:15 | SHORT | +2.9944 | -0.0241 | TP | 17486358002 |

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.05 04:05 | SHORT | -3.4943 | -0.1324 | SL_INITIAL | 17543664002 |
| 2025.06.12 22:35 | LONG | -1.8760 | -0.0685 | SL_INITIAL | 17497674001 |
| 2024.12.31 02:45 | SHORT | -1.2147 | -0.0409 | SL_INITIAL | 17356128002 |
| 2025.09.25 08:15 | LONG | -1.1406 | -0.2192 | SL_INITIAL | 17587878001 |
| 2025.06.17 07:00 | SHORT | -1.1317 | -0.1788 | SL_INITIAL | 17501433002 |
| 2025.01.29 02:35 | LONG | -1.1232 | -0.2021 | SL_INITIAL | 17381178001 |
| 2025.09.09 07:20 | SHORT | -1.1207 | -0.2011 | SL_INITIAL | 17574021002 |
| 2025.02.25 08:05 | LONG | -1.1084 | -0.0752 | SL_INITIAL | 17404704001 |
| 2025.05.16 20:15 | LONG | -1.1074 | -0.0463 | SL_INITIAL | 17474262001 |
| 2025.03.03 02:55 | LONG | -1.0976 | -0.1962 | SL_INITIAL | 17409702001 |

### 6.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.0938 | -0.1032 | -0.1126 | -0.1314 | -0.1503 | -0.1070 |
| EINGEFROREN | -0.0226 | -0.0257 | -0.0287 | -0.0349 | -0.0410 | -0.0269 |
| ADAPTIV | -0.0226 | -0.0257 | -0.0287 | -0.0349 | -0.0410 | -0.0269 |
| ADAPTIV - BASIS | +0.0712 | +0.0776 | +0.0839 | +0.0966 | +0.1093 | +0.0801 |
| EINGEFROREN - BASIS | +0.0712 | +0.0776 | +0.0839 | +0.0966 | +0.1093 | +0.0801 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 6.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 350 | +0.0712 | -0.0050 | +0.1471 | 0.062 |
| EINGEFROREN | 350 | +0.0712 | -0.0050 | +0.1471 | 0.062 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 6.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 8 | 1 | 7 |
| im Abschlusstest | 3 | 0 | 3 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_NOT_POSITIVE | 3 | 3 |
| RPS_VS_BASE | 1 | 0 |
| RPS_VS_INC | 3 | 0 |

Akzeptierte Modelle:

| Version | Zeit | im Abschlusstest | Training | Prüfung | R/Sig Kand. | R/Sig Basis | DD Kand. | DD Basis | t ggü. Basis |
|---|---|:---:|---:|---:|---:|---:|---:|---:|---:|
| v1 | 2023.05.01 01:09 | nein | 210 | 90 | +0.1133 | -0.0935 | 7.42 | 16.51 | 2.46 |

### 6.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null11_FT_BASE_A9870F88E5 | BASIS | 288 | 288 | -0.0003 | -0.0004 | 0.0003 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |
| null11_FT_FROZEN_A9BCD59433 | EINGEFROREN | 130 | 130 | -0.0003 | -0.0004 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null11_FT_ADAPT_A9BCDFBB01 | ADAPTIV | 130 | 130 | -0.0003 | -0.0004 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* null11_FT_BASE_A9870F88E5: Schließgründe SL 254, TP 34; rekonstruiert: 0
* null11_FT_FROZEN_A9BCD59433: Schließgründe SL 111, TP 19; rekonstruiert: 0
* null11_FT_ADAPT_A9BCDFBB01: Schließgründe SL 111, TP 19; rekonstruiert: 0

### 6.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | LOCK_DAY | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| null11_FT_BASE_A9870F88E5 | BASIS | 288 | 3 | 2 | 0 | 57 | 31 | 53 | 12 |
| null11_FT_FROZEN_A9BCD59433 | EINGEFROREN | 130 | 0 | 0 | 208 | 12 | 31 | 53 | 12 |
| null11_FT_ADAPT_A9BCDFBB01 | ADAPTIV | 130 | 0 | 0 | 208 | 12 | 31 | 53 | 12 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| null11_FT_BASE_A9870F88E5 | LOCK_DAY 1, FROZEN_SNAPSHOT 1 |
| null11_FT_FROZEN_A9BCD59433 | FROZEN_SNAPSHOT 1 |
| null11_FT_ADAPT_A9BCDFBB01 | FROZEN_SNAPSHOT 1 |

### 6.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| null11_FT_FROZEN_A9BCD59433 | 350 / 350 | 0 | 0 | 0.000000 | 0 | 0 | ja |
| null11_FT_ADAPT_A9BCDFBB01 | 350 / 350 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 6.10 Abgleich mit summary.txt des EA

* null11_FT_BASE_A9870F88E5: 67 Werte verglichen, 17 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null11_FT_FROZEN_A9BCD59433: 67 Werte verglichen, 17 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null11_FT_ADAPT_A9BCDFBB01: 67 Werte verglichen, 17 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| null11_FT_BASE_A9870F88E5 | BASELINE.total_r | -32.828400 | -32.828183 | 2.17e-04 | 1.45e-02 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | BASELINE.max_dd_r | 35.809400 | 35.809226 | 1.74e-04 | 2.89e-02 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | BASELINE.sim_max_equity_dd_pct | 8.767075 | 8.767000 | 1.00e-04 | 3.91e-03 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | BASELINE.cost1_total_r | -39.417612 | -39.417395 | 2.17e-04 | 1.45e-02 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | BASELINE.cost2_total_r | -52.596037 | -52.595820 | 2.17e-04 | 1.47e-02 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | FROZEN.total_r | -7.905800 | -7.905745 | 5.50e-05 | 6.50e-03 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | FROZEN.max_dd_r | 21.374400 | 21.374571 | 1.71e-04 | 1.30e-02 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | FROZEN.skipped_winners_r | 82.943500 | 82.943642 | 1.42e-04 | 2.20e-03 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | FROZEN.skipped_losers_r | -119.594500 | -119.594357 | 1.43e-04 | 8.20e-03 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | FROZEN.cost1_total_r | -10.054659 | -10.054604 | 5.50e-05 | 6.52e-03 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | FROZEN.cost2_total_r | -14.352377 | -14.352322 | 5.50e-05 | 6.56e-03 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | ADAPTIVE.total_r | -7.905800 | -7.905745 | 5.50e-05 | 6.50e-03 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | ADAPTIVE.max_dd_r | 21.374400 | 21.374571 | 1.71e-04 | 1.30e-02 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | ADAPTIVE.skipped_winners_r | 82.943500 | 82.943642 | 1.42e-04 | 2.20e-03 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | ADAPTIVE.skipped_losers_r | -119.594500 | -119.594357 | 1.43e-04 | 8.20e-03 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | ADAPTIVE.cost1_total_r | -10.054659 | -10.054604 | 5.50e-05 | 6.52e-03 | RUNDUNG |
| null11_FT_BASE_A9870F88E5 | ADAPTIVE.cost2_total_r | -14.352377 | -14.352322 | 5.50e-05 | 6.56e-03 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | BASELINE.total_r | -32.828400 | -32.828183 | 2.17e-04 | 1.45e-02 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | BASELINE.max_dd_r | 35.809400 | 35.809226 | 1.74e-04 | 2.89e-02 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | BASELINE.sim_max_equity_dd_pct | 8.767075 | 8.767000 | 1.00e-04 | 3.91e-03 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | BASELINE.cost1_total_r | -39.417612 | -39.417395 | 2.17e-04 | 1.45e-02 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | BASELINE.cost2_total_r | -52.596037 | -52.595820 | 2.17e-04 | 1.47e-02 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | FROZEN.total_r | -7.905800 | -7.905745 | 5.50e-05 | 6.50e-03 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | FROZEN.max_dd_r | 21.374400 | 21.374571 | 1.71e-04 | 1.30e-02 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | FROZEN.skipped_winners_r | 82.943500 | 82.943642 | 1.42e-04 | 2.20e-03 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | FROZEN.skipped_losers_r | -119.594500 | -119.594357 | 1.43e-04 | 8.20e-03 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | FROZEN.cost1_total_r | -10.054659 | -10.054604 | 5.50e-05 | 6.52e-03 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | FROZEN.cost2_total_r | -14.352377 | -14.352322 | 5.50e-05 | 6.56e-03 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | ADAPTIVE.total_r | -7.905800 | -7.905745 | 5.50e-05 | 6.50e-03 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | ADAPTIVE.max_dd_r | 21.374400 | 21.374571 | 1.71e-04 | 1.30e-02 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | ADAPTIVE.skipped_winners_r | 82.943500 | 82.943642 | 1.42e-04 | 2.20e-03 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | ADAPTIVE.skipped_losers_r | -119.594500 | -119.594357 | 1.43e-04 | 8.20e-03 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | ADAPTIVE.cost1_total_r | -10.054659 | -10.054604 | 5.50e-05 | 6.52e-03 | RUNDUNG |
| null11_FT_FROZEN_A9BCD59433 | ADAPTIVE.cost2_total_r | -14.352377 | -14.352322 | 5.50e-05 | 6.56e-03 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | BASELINE.total_r | -32.828400 | -32.828183 | 2.17e-04 | 1.45e-02 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | BASELINE.max_dd_r | 35.809400 | 35.809226 | 1.74e-04 | 2.89e-02 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | BASELINE.sim_max_equity_dd_pct | 8.767075 | 8.767000 | 1.00e-04 | 3.91e-03 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | BASELINE.cost1_total_r | -39.417612 | -39.417395 | 2.17e-04 | 1.45e-02 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | BASELINE.cost2_total_r | -52.596037 | -52.595820 | 2.17e-04 | 1.47e-02 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | FROZEN.total_r | -7.905800 | -7.905745 | 5.50e-05 | 6.50e-03 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | FROZEN.max_dd_r | 21.374400 | 21.374571 | 1.71e-04 | 1.30e-02 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | FROZEN.skipped_winners_r | 82.943500 | 82.943642 | 1.42e-04 | 2.20e-03 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | FROZEN.skipped_losers_r | -119.594500 | -119.594357 | 1.43e-04 | 8.20e-03 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | FROZEN.cost1_total_r | -10.054659 | -10.054604 | 5.50e-05 | 6.52e-03 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | FROZEN.cost2_total_r | -14.352377 | -14.352322 | 5.50e-05 | 6.56e-03 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | ADAPTIVE.total_r | -7.905800 | -7.905745 | 5.50e-05 | 6.50e-03 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | ADAPTIVE.max_dd_r | 21.374400 | 21.374571 | 1.71e-04 | 1.30e-02 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | ADAPTIVE.skipped_winners_r | 82.943500 | 82.943642 | 1.42e-04 | 2.20e-03 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | ADAPTIVE.skipped_losers_r | -119.594500 | -119.594357 | 1.43e-04 | 8.20e-03 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | ADAPTIVE.cost1_total_r | -10.054659 | -10.054604 | 5.50e-05 | 6.52e-03 | RUNDUNG |
| null11_FT_ADAPT_A9BCDFBB01 | ADAPTIVE.cost2_total_r | -14.352377 | -14.352322 | 5.50e-05 | 6.56e-03 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 7. Festes Ziel (FT) - Kostenstress - Kommission 14.00/Lot, Slippage 0.15

Referenzlauf `null11_FT_BASE_A9F16188E2` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 06:05 bis 2025.11.28 07:00) | **350 Basissignale** (von 1092 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 7.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 350 | 350 | 288 | 62 | -55.39 | -0.1583 | 0.69 | 56.24 | -1306.90 | 0.8693 | 13.32 |
| EINGEFROREN | 350 | 43 | 42 | 1 | -4.24 | -0.0121 | 0.81 | 11.85 | -107.67 | 0.9892 | 2.98 |
| ADAPTIV | 350 | 43 | 42 | 1 | -4.24 | -0.0121 | 0.81 | 11.85 | -107.67 | 0.9892 | 2.98 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 61 | 1 | 0 | 0 | 0 |
| EINGEFROREN | 1 | 0 | 0 | 0 | 0 |
| ADAPTIV | 1 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

Aktive Modellversionen im Abschlusstest: v5 | eingefrorene Version(en): v5 | Quellen (0=live, 1=Replay): 0: 350

### 7.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null11_FT_BASE_A9F16188E2 | BASIS | -1276.51 | 0.64 | 287 | 13.09 | 287 | -1276.51 | -58.37 | 288 | -55.39 | -1306.90 |
| null11_FT_ADAPT_A9F16288CF | ADAPTIV | -74.25 | 0.83 | 42 | 2.43 | 42 | -74.25 | -4.24 | 42 | -4.24 | -107.67 |

summary.txt und account_report.json stimmen überein (null11_FT_BASE_A9F16188E2: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null11_FT_ADAPT_A9F16288CF: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 7.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 307 | 63 | +128.08 | 244 | -190.84 | -62.75 |
| EINGEFROREN | 307 | 63 | +128.08 | 244 | -190.84 | -62.75 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.01.02 02:50 | LONG | +3.0214 | -0.1359 | TP | 17357859001 |
| 2025.04.23 21:25 | SHORT | +3.0155 | -0.0973 | TP | 17454432002 |
| 2025.09.09 22:50 | SHORT | +3.0014 | -0.1037 | TP | 17574579002 |
| 2025.02.11 17:00 | LONG | +3.0013 | -0.0049 | TP | 17392929001 |
| 2025.05.30 20:15 | SHORT | +2.9978 | -0.0773 | TP | 17486358002 |
| 2025.10.01 14:50 | LONG | +2.9977 | -0.0085 | TP | 17593299001 |
| 2025.01.09 11:55 | SHORT | +2.9975 | -0.0192 | TP | 17364234002 |
| 2024.12.19 17:35 | SHORT | +2.9939 | -0.0172 | TP | 17346294002 |
| 2025.08.07 19:35 | LONG | +2.9937 | -0.0744 | TP | 17545950001 |
| 2024.12.03 17:45 | SHORT | +2.9934 | -0.0338 | TP | 17332476002 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.05 04:05 | SHORT | -3.4655 | -0.1273 | SL_INITIAL | 17543664002 |
| 2024.12.17 19:10 | SHORT | -2.2271 | -0.0423 | SL_INITIAL | 17344623002 |
| 2025.06.12 22:35 | LONG | -1.8976 | -0.1570 | SL_INITIAL | 17497674001 |
| 2024.12.31 02:45 | SHORT | -1.2571 | -0.1113 | SL_INITIAL | 17356128002 |
| 2025.09.25 08:15 | LONG | -1.2008 | -0.2578 | SL_INITIAL | 17587878001 |
| 2024.11.14 03:30 | SHORT | -1.1982 | -0.2295 | SL_INITIAL | 17315547002 |
| 2025.06.17 07:00 | SHORT | -1.1937 | -0.2064 | SL_INITIAL | 17501433002 |
| 2025.02.20 23:05 | SHORT | -1.1860 | -0.1983 | SL_INITIAL | 17400924002 |
| 2025.01.29 02:35 | LONG | -1.1783 | -0.2220 | SL_INITIAL | 17381178001 |
| 2025.09.19 02:10 | LONG | -1.1667 | -0.2204 | SL_INITIAL | 17582475001 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.01.02 02:50 | LONG | +3.0214 | -0.1359 | TP | 17357859001 |
| 2025.04.23 21:25 | SHORT | +3.0155 | -0.0973 | TP | 17454432002 |
| 2025.09.09 22:50 | SHORT | +3.0014 | -0.1037 | TP | 17574579002 |
| 2025.02.11 17:00 | LONG | +3.0013 | -0.0049 | TP | 17392929001 |
| 2025.05.30 20:15 | SHORT | +2.9978 | -0.0773 | TP | 17486358002 |
| 2025.10.01 14:50 | LONG | +2.9977 | -0.0085 | TP | 17593299001 |
| 2025.01.09 11:55 | SHORT | +2.9975 | -0.0192 | TP | 17364234002 |
| 2024.12.19 17:35 | SHORT | +2.9939 | -0.0172 | TP | 17346294002 |
| 2025.08.07 19:35 | LONG | +2.9937 | -0.0744 | TP | 17545950001 |
| 2024.12.03 17:45 | SHORT | +2.9934 | -0.0338 | TP | 17332476002 |

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.05 04:05 | SHORT | -3.4655 | -0.1273 | SL_INITIAL | 17543664002 |
| 2024.12.17 19:10 | SHORT | -2.2271 | -0.0423 | SL_INITIAL | 17344623002 |
| 2025.06.12 22:35 | LONG | -1.8976 | -0.1570 | SL_INITIAL | 17497674001 |
| 2024.12.31 02:45 | SHORT | -1.2571 | -0.1113 | SL_INITIAL | 17356128002 |
| 2025.09.25 08:15 | LONG | -1.2008 | -0.2578 | SL_INITIAL | 17587878001 |
| 2024.11.14 03:30 | SHORT | -1.1982 | -0.2295 | SL_INITIAL | 17315547002 |
| 2025.06.17 07:00 | SHORT | -1.1937 | -0.2064 | SL_INITIAL | 17501433002 |
| 2025.02.20 23:05 | SHORT | -1.1860 | -0.1983 | SL_INITIAL | 17400924002 |
| 2025.01.29 02:35 | LONG | -1.1783 | -0.2220 | SL_INITIAL | 17381178001 |
| 2025.09.19 02:10 | LONG | -1.1667 | -0.2204 | SL_INITIAL | 17582475001 |

### 7.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.1583 | -0.1674 | -0.1765 | -0.1947 | -0.2130 | -0.1838 |
| EINGEFROREN | -0.0121 | -0.0129 | -0.0137 | -0.0152 | -0.0168 | -0.0143 |
| ADAPTIV | -0.0121 | -0.0129 | -0.0137 | -0.0152 | -0.0168 | -0.0143 |
| ADAPTIV - BASIS | +0.1461 | +0.1545 | +0.1628 | +0.1795 | +0.1962 | +0.1695 |
| EINGEFROREN - BASIS | +0.1461 | +0.1545 | +0.1628 | +0.1795 | +0.1962 | +0.1695 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 7.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 350 | +0.1461 | +0.0462 | +0.2438 | 0.007 |
| EINGEFROREN | 350 | +0.1461 | +0.0462 | +0.2438 | 0.007 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 7.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 8 | 1 | 7 |
| im Abschlusstest | 3 | 0 | 3 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_NOT_POSITIVE | 2 | 0 |
| RPS_VS_INC | 3 | 3 |
| TRADES_CAND | 1 | 0 |
| TSTAT_VS_BASE | 1 | 0 |

Akzeptierte Modelle:

| Version | Zeit | im Abschlusstest | Training | Prüfung | R/Sig Kand. | R/Sig Basis | DD Kand. | DD Basis | t ggü. Basis |
|---|---|:---:|---:|---:|---:|---:|---:|---:|---:|
| v5 | 2024.09.17 14:20 | nein | 490 | 210 | +0.0203 | -0.0693 | 8.78 | 28.87 | 1.16 |

### 7.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null11_FT_BASE_A9F16188E2 | BASIS | 287 | 287 | +0.0000 | +0.0000 | 0.0000 | -0.000 / -0.000 | 0.0 | +0.0000 | +0.0000 |
| null11_FT_ADAPT_A9F16288CF | ADAPTIV | 42 | 42 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* null11_FT_BASE_A9F16188E2: Schließgründe SL 256, TP 31; rekonstruiert: 0
* null11_FT_ADAPT_A9F16288CF: Schließgründe SL 37, TP 5; rekonstruiert: 0

### 7.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | LOCK_DAY | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| null11_FT_BASE_A9F16188E2 | BASIS | 287 | 3 | 2 | 0 | 58 | 31 | 53 | 12 |
| null11_FT_ADAPT_A9F16288CF | ADAPTIV | 42 | 0 | 0 | 307 | 1 | 31 | 53 | 12 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| null11_FT_BASE_A9F16188E2 | LOCK_DAY 1, FROZEN_SNAPSHOT 1 |
| null11_FT_ADAPT_A9F16288CF | FROZEN_SNAPSHOT 1 |

### 7.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| null11_FT_ADAPT_A9F16288CF | 350 / 350 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 7.10 Abgleich mit summary.txt des EA

* null11_FT_BASE_A9F16188E2: 67 Werte verglichen, 27 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null11_FT_ADAPT_A9F16288CF: 67 Werte verglichen, 26 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| null11_FT_BASE_A9F16188E2 | BASELINE.total_r | -55.388800 | -55.388174 | 6.26e-04 | 1.44e-02 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | BASELINE.r_per_signal | -0.158254 | -0.158252 | 2.00e-06 | 4.21e-05 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | BASELINE.profit_factor | 0.685019 | 0.685022 | 3.00e-06 | 6.24e-05 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | BASELINE.max_dd_r | 56.244000 | 56.243378 | 6.22e-04 | 2.88e-02 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | BASELINE.sim_net_profit | -1306.903582 | -1306.890000 | 1.00e-02 | 3.35e-01 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | BASELINE.sim_max_equity_dd_pct | 13.316326 | 13.316200 | 1.00e-04 | 3.89e-03 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | BASELINE.cost1_total_r | -61.771338 | -61.770711 | 6.27e-04 | 1.45e-02 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | BASELINE.cost1_rps | -0.176490 | -0.176488 | 2.00e-06 | 4.24e-05 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | BASELINE.cost2_total_r | -74.536413 | -74.535786 | 6.27e-04 | 1.47e-02 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | BASELINE.cost2_rps | -0.212961 | -0.212959 | 2.00e-06 | 4.29e-05 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | FROZEN.total_r | -4.241900 | -4.241591 | 3.09e-04 | 2.10e-03 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | FROZEN.profit_factor | 0.808158 | 0.808170 | 1.20e-05 | 8.12e-05 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | FROZEN.max_dd_r | 11.852300 | 11.852092 | 2.08e-04 | 4.20e-03 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | FROZEN.sim_net_profit | -107.668713 | -107.660000 | 1.00e-02 | 6.05e-02 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | FROZEN.skipped_winners_r | 128.083500 | 128.083910 | 4.10e-04 | 3.15e-03 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | FROZEN.skipped_losers_r | -190.836500 | -190.836552 | 5.20e-05 | 1.22e-02 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | FROZEN.cost1_total_r | -4.788512 | -4.788203 | 3.09e-04 | 2.10e-03 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | FROZEN.cost2_total_r | -5.881735 | -5.881426 | 3.09e-04 | 2.11e-03 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | ADAPTIVE.total_r | -4.241900 | -4.241591 | 3.09e-04 | 2.10e-03 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | ADAPTIVE.profit_factor | 0.808158 | 0.808170 | 1.20e-05 | 8.12e-05 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | ADAPTIVE.max_dd_r | 11.852300 | 11.852092 | 2.08e-04 | 4.20e-03 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | ADAPTIVE.sim_net_profit | -107.668713 | -107.660000 | 1.00e-02 | 6.05e-02 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | ADAPTIVE.skipped_winners_r | 128.083500 | 128.083910 | 4.10e-04 | 3.15e-03 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | ADAPTIVE.skipped_losers_r | -190.836500 | -190.836552 | 5.20e-05 | 1.22e-02 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | ADAPTIVE.cost1_total_r | -4.788512 | -4.788203 | 3.09e-04 | 2.10e-03 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | ADAPTIVE.cost2_total_r | -5.881735 | -5.881426 | 3.09e-04 | 2.11e-03 | RUNDUNG |
| null11_FT_BASE_A9F16188E2 | ontester_return | -0.158254 | -0.158252 | 2.00e-06 | 4.21e-05 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | BASELINE.total_r | -55.388800 | -55.388174 | 6.26e-04 | 1.44e-02 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | BASELINE.r_per_signal | -0.158254 | -0.158252 | 2.00e-06 | 4.21e-05 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | BASELINE.profit_factor | 0.685019 | 0.685022 | 3.00e-06 | 6.24e-05 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | BASELINE.max_dd_r | 56.244000 | 56.243378 | 6.22e-04 | 2.88e-02 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | BASELINE.sim_net_profit | -1306.903582 | -1306.890000 | 1.00e-02 | 3.35e-01 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | BASELINE.sim_max_equity_dd_pct | 13.316326 | 13.316200 | 1.00e-04 | 3.89e-03 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | BASELINE.cost1_total_r | -61.771338 | -61.770711 | 6.27e-04 | 1.45e-02 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | BASELINE.cost1_rps | -0.176490 | -0.176488 | 2.00e-06 | 4.24e-05 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | BASELINE.cost2_total_r | -74.536413 | -74.535786 | 6.27e-04 | 1.47e-02 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | BASELINE.cost2_rps | -0.212961 | -0.212959 | 2.00e-06 | 4.29e-05 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | FROZEN.total_r | -4.241900 | -4.241591 | 3.09e-04 | 2.10e-03 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | FROZEN.profit_factor | 0.808158 | 0.808170 | 1.20e-05 | 8.12e-05 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | FROZEN.max_dd_r | 11.852300 | 11.852092 | 2.08e-04 | 4.20e-03 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | FROZEN.sim_net_profit | -107.668713 | -107.660000 | 1.00e-02 | 6.05e-02 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | FROZEN.skipped_winners_r | 128.083500 | 128.083910 | 4.10e-04 | 3.15e-03 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | FROZEN.skipped_losers_r | -190.836500 | -190.836552 | 5.20e-05 | 1.22e-02 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | FROZEN.cost1_total_r | -4.788512 | -4.788203 | 3.09e-04 | 2.10e-03 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | FROZEN.cost2_total_r | -5.881735 | -5.881426 | 3.09e-04 | 2.11e-03 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | ADAPTIVE.total_r | -4.241900 | -4.241591 | 3.09e-04 | 2.10e-03 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | ADAPTIVE.profit_factor | 0.808158 | 0.808170 | 1.20e-05 | 8.12e-05 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | ADAPTIVE.max_dd_r | 11.852300 | 11.852092 | 2.08e-04 | 4.20e-03 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | ADAPTIVE.sim_net_profit | -107.668713 | -107.660000 | 1.00e-02 | 6.05e-02 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | ADAPTIVE.skipped_winners_r | 128.083500 | 128.083910 | 4.10e-04 | 3.15e-03 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | ADAPTIVE.skipped_losers_r | -190.836500 | -190.836552 | 5.20e-05 | 1.22e-02 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | ADAPTIVE.cost1_total_r | -4.788512 | -4.788203 | 3.09e-04 | 2.10e-03 | RUNDUNG |
| null11_FT_ADAPT_A9F16288CF | ADAPTIVE.cost2_total_r | -5.881735 | -5.881426 | 3.09e-04 | 2.11e-03 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 8. Hinweise und Warnungen

Keine.

---
Definitionen: R = Ergebnis in Vielfachen des Anfangsrisikos (netto inkl. Kommission/Slippage laut EA); R/Signal = Summe R / Anzahl Basissignale im Abschlusstest (ausgelassene/blockierte Signale = 0 R); Netto (sim.) = Startkapital x (Produkt(1 + Risiko% x R) - 1); Equity-DD % mit Intra-Trade-Tief über mae_r; Profitfaktor 999 = keine Verlusttrades.
