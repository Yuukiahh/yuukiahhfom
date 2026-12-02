# GoldMomentumLearner - Auswertungsbericht

Erstellt 2026-12-02 04:18:26 mit gml_report.py 1.0 aus 10 Lauf-Ordner(n).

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

**Trend-Runner (TR): robuster Vorteil des Lernens nachgewiesen für ADAPTIV und EINGEFROREN (alle fünf Kriterien erfüllt).**

| Kriterium (361 Basissignale) | Schwelle | ADAPTIV | EINGEFROREN |
|---|---|---:|---:|
| (a) Differenz R/Signal ggü. BASIS | >= +0.02 | +0.2516 (ja) | +0.2516 (ja) |
| (b) 90-%-KI der Differenz je Signal | untere Grenze > 0 | [+0.1533; +0.3492] (ja) | [+0.1533; +0.3492] (ja) |
| (c) Max-DD in R (BASIS 67.35) | <= BASIS + 2 R | 8.04 (ja) | 8.04 (ja) |
| (d) Differenz R/Signal bei +0.10 Kosten | >= +0.02 | +0.2676 (ja) | +0.2676 (ja) |
| (e) Zufallsfilter gleicher Größe (2000) | Anteil >= Variante <= 0.05 | 0.000; Zufall Mittel -0.0305 (ja) | 0.000; Zufall Mittel -0.0305 (ja) |
| **Alle Kriterien erfüllt** |  | **ja** | **ja** |

Absolut: Die empfohlene Variante ADAPTIV ist im Abschlusstest profitabel (R/Signal +0.0828, bei +0.10 Kosten +0.0789).

**Festes Ziel (FT): robuster Vorteil des Lernens nachgewiesen für ADAPTIV und EINGEFROREN (alle fünf Kriterien erfüllt).**

| Kriterium (361 Basissignale) | Schwelle | ADAPTIV | EINGEFROREN |
|---|---|---:|---:|
| (a) Differenz R/Signal ggü. BASIS | >= +0.02 | +0.2284 (ja) | +0.2284 (ja) |
| (b) 90-%-KI der Differenz je Signal | untere Grenze > 0 | [+0.1341; +0.3231] (ja) | [+0.1341; +0.3231] (ja) |
| (c) Max-DD in R (BASIS 67.98) | <= BASIS + 2 R | 9.65 (ja) | 9.65 (ja) |
| (d) Differenz R/Signal bei +0.10 Kosten | >= +0.02 | +0.2445 (ja) | +0.2445 (ja) |
| (e) Zufallsfilter gleicher Größe (2000) | Anteil >= Variante <= 0.05 | 0.001; Zufall Mittel -0.0302 (ja) | 0.001; Zufall Mittel -0.0302 (ja) |
| **Alle Kriterien erfüllt** |  | **ja** | **ja** |

Absolut: Die empfohlene Variante ADAPTIV ist im Abschlusstest profitabel (R/Signal +0.0674, bei +0.10 Kosten +0.0636).

Gesamt: Mindestens ein Exit-Modus zeigt einen robusten Lernvorteil (siehe oben). Für alle anderen Exit-Modi bleibt die Basisstrategie Standard.

Abgleich mit summary.txt: 224 Wert(e) mit Differenz > 1e-06, davon 0 nicht durch die CSV-Rundung erklärbar (Details je Szenario).

## 3. Datengrundlage

| Lauf-Ordner | RunTag | Exit | ausgef. Variante | Symbol | Abschlusstest ab (EA) | Beob. | echte Trades | Modellprüf. | Komm./Slip. | summary.txt | account_report |
|---|---|---|---|---|---|---:|---:|---:|---|---|---|
| smooth8_FT_ADAPT_AE8F61A514 | smooth8 | FT | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1133 | 65 | 9 | 7.00 / 0.05 | ja | ja |
| smooth8_FT_ADAPT_AEC222A6B9 | smooth8 | FT | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1133 | 310 | 9 | 14.00 / 0.15 | ja | ja |
| smooth8_FT_BASE_AE59E2A7CA | smooth8 | FT | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1133 | 309 | 9 | 7.00 / 0.05 | ja | ja |
| smooth8_FT_BASE_AEC2209E54 | smooth8 | FT | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1133 | 310 | 9 | 14.00 / 0.15 | ja | ja |
| smooth8_FT_FROZEN_AE8F5E9CFD | smooth8 | FT | EINGEFROREN | XAUUSD.r | 2024.11.12 00:00 | 1133 | 65 | 9 | 7.00 / 0.05 | ja | ja |
| smooth8_TR_ADAPT_AE2684A54E | smooth8 | TR | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1133 | 66 | 9 | 7.00 / 0.05 | ja | ja |
| smooth8_TR_ADAPT_AE59E9C149 | smooth8 | TR | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1133 | 308 | 9 | 14.00 / 0.15 | ja | ja |
| smooth8_TR_BASE_ADEAF11568B | smooth8 | TR | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1133 | 307 | 9 | 7.00 / 0.05 | ja | ja |
| smooth8_TR_BASE_AE26829F3D | smooth8 | TR | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1133 | 308 | 9 | 14.00 / 0.15 | ja | ja |
| smooth8_TR_FROZEN_ADEAF115AFE | smooth8 | TR | EINGEFROREN | XAUUSD.r | 2024.11.12 00:00 | 1133 | 66 | 9 | 7.00 / 0.05 | ja | ja |

Hinweis: Jeder Lauf protokolliert ALLE drei Politiken (BASIS, EINGEFROREN, ADAPTIV) für jedes Basissignal, da der Lernprozess unabhängig von der ausgeführten Variante läuft. Läufe mit identischen Strategie-/Kosteneingaben bilden ein Szenario; die virtuelle Auswertung nutzt den Referenzlauf, die übrigen werden auf Gleichheit geprüft. Reale Kontozahlen stammen je Variante aus dem Lauf, der diese Variante ausgeführt hat.

## 4. Trend-Runner (TR) - Hauptszenario - Kommission 7.00/Lot, Slippage 0.05

Referenzlauf `smooth8_TR_BASE_ADEAF11568B` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 14:45 bis 2025.11.27 20:05) | **361 Basissignale** (von 1133 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 4.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 361 | 361 | 307 | 54 | -60.96 | -0.1689 | 0.69 | 67.35 | -1429.97 | 0.8570 | 15.69 |
| EINGEFROREN | 361 | 68 | 66 | 2 | +29.88 | +0.0828 | 2.12 | 8.04 | +768.21 | 1.0768 | 2.04 |
| ADAPTIV | 361 | 68 | 66 | 2 | +29.88 | +0.0828 | 2.12 | 8.04 | +768.21 | 1.0768 | 2.04 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 52 | 2 | 0 | 0 | 0 |
| EINGEFROREN | 2 | 0 | 0 | 0 | 0 |
| ADAPTIV | 2 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

Aktive Modellversionen im Abschlusstest: v2 | eingefrorene Version(en): v2 | Quellen (0=live, 1=Replay): 0: 361

### 4.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth8_TR_BASE_ADEAF11568B | BASIS | -1231.94 | 0.69 | 308 | 13.74 | 307 | -1236.03 | -61.03 | 307 | -60.96 | -1429.97 |
| smooth8_TR_FROZEN_ADEAF115AFE | EINGEFROREN | +681.57 | 2.07 | 66 | 2.09 | 66 | +681.57 | +29.86 | 66 | +29.88 | +768.21 |
| smooth8_TR_ADAPT_AE2684A54E | ADAPTIV | +681.57 | 2.07 | 66 | 2.09 | 66 | +681.57 | +29.86 | 66 | +29.88 | +768.21 |

summary.txt und account_report.json stimmen überein (smooth8_TR_BASE_ADEAF11568B: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (smooth8_TR_FROZEN_ADEAF115AFE: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (smooth8_TR_ADAPT_AE2684A54E: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 4.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 293 | 49 | +109.97 | 244 | -199.44 | -89.47 |
| EINGEFROREN | 293 | 49 | +109.97 | 244 | -199.44 | -89.47 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.02.06 10:45 | SHORT | +5.4321 | -0.1898 | TRAIL | 17388384002 |
| 2025.06.17 18:00 | SHORT | +4.7305 | -0.5984 | TRAIL | 17501829002 |
| 2025.10.24 22:50 | SHORT | +4.0523 | -0.9330 | TRAIL | 17613459002 |
| 2025.04.17 20:00 | SHORT | +4.0320 | -0.8079 | TRAIL | 17449197002 |
| 2025.11.27 20:05 | SHORT | +3.8934 | -0.8369 | TRAIL | 17642736002 |
| 2025.01.14 17:35 | LONG | +3.7714 | -0.2547 | TRAIL | 17368758001 |
| 2025.10.27 18:50 | LONG | +3.6492 | -0.7899 | TRAIL | 17615907001 |
| 2025.01.14 19:45 | LONG | +3.5939 | -0.3263 | TRAIL | 17368836001 |
| 2025.07.23 21:30 | LONG | +3.4007 | -0.8229 | TRAIL | 17533059001 |
| 2025.08.27 17:55 | LONG | +3.2260 | -0.3596 | TRAIL | 17563170001 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.05.12 22:00 | SHORT | -1.8429 | -0.5432 | SL_INITIAL | 17470869002 |
| 2025.05.26 03:40 | LONG | -1.5243 | -0.4892 | SL_BREAKEVEN | 17482305001 |
| 2025.04.02 22:50 | LONG | -1.2645 | -1.0048 | SL_INITIAL | 17436339001 |
| 2025.03.14 06:00 | LONG | -1.1417 | -0.6232 | SL_INITIAL | 17419317001 |
| 2025.08.19 20:25 | SHORT | -1.1402 | -0.9719 | SL_INITIAL | 17556348002 |
| 2025.01.27 22:15 | SHORT | -1.1321 | -0.5704 | SL_INITIAL | 17380158002 |
| 2025.04.28 23:15 | LONG | -1.1111 | -0.7112 | SL_INITIAL | 17458818001 |
| 2025.05.16 06:25 | LONG | -1.1107 | -0.4107 | SL_INITIAL | 17473764001 |
| 2025.08.29 02:40 | LONG | -1.1085 | -0.5921 | SL_INITIAL | 17564349001 |
| 2025.08.13 21:00 | LONG | -1.1038 | -0.3075 | SL_INITIAL | 17551185001 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.02.06 10:45 | SHORT | +5.4321 | -0.1898 | TRAIL | 17388384002 |
| 2025.06.17 18:00 | SHORT | +4.7305 | -0.5984 | TRAIL | 17501829002 |
| 2025.10.24 22:50 | SHORT | +4.0523 | -0.9330 | TRAIL | 17613459002 |
| 2025.04.17 20:00 | SHORT | +4.0320 | -0.8079 | TRAIL | 17449197002 |
| 2025.11.27 20:05 | SHORT | +3.8934 | -0.8369 | TRAIL | 17642736002 |
| 2025.01.14 17:35 | LONG | +3.7714 | -0.2547 | TRAIL | 17368758001 |
| 2025.10.27 18:50 | LONG | +3.6492 | -0.7899 | TRAIL | 17615907001 |
| 2025.01.14 19:45 | LONG | +3.5939 | -0.3263 | TRAIL | 17368836001 |
| 2025.07.23 21:30 | LONG | +3.4007 | -0.8229 | TRAIL | 17533059001 |
| 2025.08.27 17:55 | LONG | +3.2260 | -0.3596 | TRAIL | 17563170001 |

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.05.12 22:00 | SHORT | -1.8429 | -0.5432 | SL_INITIAL | 17470869002 |
| 2025.05.26 03:40 | LONG | -1.5243 | -0.4892 | SL_BREAKEVEN | 17482305001 |
| 2025.04.02 22:50 | LONG | -1.2645 | -1.0048 | SL_INITIAL | 17436339001 |
| 2025.03.14 06:00 | LONG | -1.1417 | -0.6232 | SL_INITIAL | 17419317001 |
| 2025.08.19 20:25 | SHORT | -1.1402 | -0.9719 | SL_INITIAL | 17556348002 |
| 2025.01.27 22:15 | SHORT | -1.1321 | -0.5704 | SL_INITIAL | 17380158002 |
| 2025.04.28 23:15 | LONG | -1.1111 | -0.7112 | SL_INITIAL | 17458818001 |
| 2025.05.16 06:25 | LONG | -1.1107 | -0.4107 | SL_INITIAL | 17473764001 |
| 2025.08.29 02:40 | LONG | -1.1085 | -0.5921 | SL_INITIAL | 17564349001 |
| 2025.08.13 21:00 | LONG | -1.1038 | -0.3075 | SL_INITIAL | 17551185001 |

### 4.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.1689 | -0.1787 | -0.1886 | -0.2084 | -0.2282 | -0.1827 |
| EINGEFROREN | +0.0828 | +0.0808 | +0.0789 | +0.0751 | +0.0713 | +0.0801 |
| ADAPTIV | +0.0828 | +0.0808 | +0.0789 | +0.0751 | +0.0713 | +0.0801 |
| ADAPTIV - BASIS | +0.2516 | +0.2596 | +0.2676 | +0.2835 | +0.2994 | +0.2628 |
| EINGEFROREN - BASIS | +0.2516 | +0.2596 | +0.2676 | +0.2835 | +0.2994 | +0.2628 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 4.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 361 | +0.2516 | +0.1533 | +0.3492 | 0.000 |
| EINGEFROREN | 361 | +0.2516 | +0.1533 | +0.3492 | 0.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 4.6 Modell-Updates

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
| v2 | 2023.09.08 08:56 | nein | 280 | 120 | +0.0881 | -0.1830 | 4.16 | 29.27 | 3.45 |

### 4.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth8_TR_BASE_ADEAF11568B | BASIS | 307 | 307 | -0.0002 | +0.0000 | 0.0002 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |
| smooth8_TR_FROZEN_ADEAF115AFE | EINGEFROREN | 66 | 66 | -0.0002 | -0.0002 | 0.0002 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |
| smooth8_TR_ADAPT_AE2684A54E | ADAPTIV | 66 | 66 | -0.0002 | -0.0002 | 0.0002 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* smooth8_TR_BASE_ADEAF11568B: Schließgründe SL 307; rekonstruiert: 0
* smooth8_TR_FROZEN_ADEAF115AFE: Schließgründe SL 66; rekonstruiert: 0
* smooth8_TR_ADAPT_AE2684A54E: Schließgründe SL 66; rekonstruiert: 0

### 4.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| smooth8_TR_BASE_ADEAF11568B | BASIS | 308 | 2 | 0 | 52 | 37 | 78 | 13 |
| smooth8_TR_FROZEN_ADEAF115AFE | EINGEFROREN | 66 | 0 | 294 | 2 | 37 | 78 | 13 |
| smooth8_TR_ADAPT_AE2684A54E | ADAPTIV | 66 | 0 | 294 | 2 | 37 | 78 | 13 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| smooth8_TR_BASE_ADEAF11568B | FROZEN_SNAPSHOT 1 |
| smooth8_TR_FROZEN_ADEAF115AFE | FROZEN_SNAPSHOT 1 |
| smooth8_TR_ADAPT_AE2684A54E | FROZEN_SNAPSHOT 1 |

### 4.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| smooth8_TR_FROZEN_ADEAF115AFE | 361 / 361 | 0 | 0 | 0.000000 | 0 | 0 | ja |
| smooth8_TR_ADAPT_AE2684A54E | 361 / 361 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 4.10 Abgleich mit summary.txt des EA

* smooth8_TR_BASE_ADEAF11568B: 67 Werte verglichen, 22 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* smooth8_TR_FROZEN_ADEAF115AFE: 67 Werte verglichen, 22 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* smooth8_TR_ADAPT_AE2684A54E: 67 Werte verglichen, 22 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| smooth8_TR_BASE_ADEAF11568B | BASELINE.total_r | -60.958000 | -60.958258 | 2.58e-04 | 1.54e-02 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | BASELINE.max_dd_r | 67.350600 | 67.350618 | 1.80e-05 | 3.07e-02 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | BASELINE.cost1_total_r | -68.093278 | -68.093536 | 2.58e-04 | 1.54e-02 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | BASELINE.cost2_total_r | -82.363833 | -82.364091 | 2.58e-04 | 1.56e-02 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | FROZEN.total_r | 29.876200 | 29.875979 | 2.21e-04 | 3.30e-03 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | FROZEN.profit_factor | 2.119638 | 2.119624 | 1.40e-05 | 2.23e-04 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | FROZEN.max_dd_r | 8.038700 | 8.038722 | 2.20e-05 | 6.60e-03 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | FROZEN.skipped_winners | 49.000000 | 52.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | FROZEN.skipped_winners_r | 109.967700 | 109.967446 | 2.54e-04 | 2.45e-03 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | FROZEN.skipped_losers | 244.000000 | 241.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | FROZEN.skipped_losers_r | -199.441500 | -199.441674 | 1.74e-04 | 1.22e-02 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | FROZEN.cost1_total_r | 28.495695 | 28.495474 | 2.21e-04 | 3.32e-03 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | FROZEN.cost2_total_r | 25.734685 | 25.734464 | 2.21e-04 | 3.35e-03 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | ADAPTIVE.total_r | 29.876200 | 29.875979 | 2.21e-04 | 3.30e-03 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | ADAPTIVE.profit_factor | 2.119638 | 2.119624 | 1.40e-05 | 2.23e-04 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | ADAPTIVE.max_dd_r | 8.038700 | 8.038722 | 2.20e-05 | 6.60e-03 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | ADAPTIVE.skipped_winners | 49.000000 | 52.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | ADAPTIVE.skipped_winners_r | 109.967700 | 109.967446 | 2.54e-04 | 2.45e-03 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | ADAPTIVE.skipped_losers | 244.000000 | 241.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | ADAPTIVE.skipped_losers_r | -199.441500 | -199.441674 | 1.74e-04 | 1.22e-02 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | ADAPTIVE.cost1_total_r | 28.495695 | 28.495474 | 2.21e-04 | 3.32e-03 | RUNDUNG |
| smooth8_TR_BASE_ADEAF11568B | ADAPTIVE.cost2_total_r | 25.734685 | 25.734464 | 2.21e-04 | 3.35e-03 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | BASELINE.total_r | -60.958000 | -60.958258 | 2.58e-04 | 1.54e-02 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | BASELINE.max_dd_r | 67.350600 | 67.350618 | 1.80e-05 | 3.07e-02 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | BASELINE.cost1_total_r | -68.093278 | -68.093536 | 2.58e-04 | 1.54e-02 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | BASELINE.cost2_total_r | -82.363833 | -82.364091 | 2.58e-04 | 1.56e-02 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | FROZEN.total_r | 29.876200 | 29.875979 | 2.21e-04 | 3.30e-03 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | FROZEN.profit_factor | 2.119638 | 2.119624 | 1.40e-05 | 2.23e-04 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | FROZEN.max_dd_r | 8.038700 | 8.038722 | 2.20e-05 | 6.60e-03 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | FROZEN.skipped_winners | 49.000000 | 52.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | FROZEN.skipped_winners_r | 109.967700 | 109.967446 | 2.54e-04 | 2.45e-03 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | FROZEN.skipped_losers | 244.000000 | 241.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | FROZEN.skipped_losers_r | -199.441500 | -199.441674 | 1.74e-04 | 1.22e-02 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | FROZEN.cost1_total_r | 28.495695 | 28.495474 | 2.21e-04 | 3.32e-03 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | FROZEN.cost2_total_r | 25.734685 | 25.734464 | 2.21e-04 | 3.35e-03 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | ADAPTIVE.total_r | 29.876200 | 29.875979 | 2.21e-04 | 3.30e-03 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | ADAPTIVE.profit_factor | 2.119638 | 2.119624 | 1.40e-05 | 2.23e-04 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | ADAPTIVE.max_dd_r | 8.038700 | 8.038722 | 2.20e-05 | 6.60e-03 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | ADAPTIVE.skipped_winners | 49.000000 | 52.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | ADAPTIVE.skipped_winners_r | 109.967700 | 109.967446 | 2.54e-04 | 2.45e-03 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | ADAPTIVE.skipped_losers | 244.000000 | 241.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | ADAPTIVE.skipped_losers_r | -199.441500 | -199.441674 | 1.74e-04 | 1.22e-02 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | ADAPTIVE.cost1_total_r | 28.495695 | 28.495474 | 2.21e-04 | 3.32e-03 | RUNDUNG |
| smooth8_TR_FROZEN_ADEAF115AFE | ADAPTIVE.cost2_total_r | 25.734685 | 25.734464 | 2.21e-04 | 3.35e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | BASELINE.total_r | -60.958000 | -60.958258 | 2.58e-04 | 1.54e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | BASELINE.max_dd_r | 67.350600 | 67.350618 | 1.80e-05 | 3.07e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | BASELINE.cost1_total_r | -68.093278 | -68.093536 | 2.58e-04 | 1.54e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | BASELINE.cost2_total_r | -82.363833 | -82.364091 | 2.58e-04 | 1.56e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | FROZEN.total_r | 29.876200 | 29.875979 | 2.21e-04 | 3.30e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | FROZEN.profit_factor | 2.119638 | 2.119624 | 1.40e-05 | 2.23e-04 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | FROZEN.max_dd_r | 8.038700 | 8.038722 | 2.20e-05 | 6.60e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | FROZEN.skipped_winners | 49.000000 | 52.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | FROZEN.skipped_winners_r | 109.967700 | 109.967446 | 2.54e-04 | 2.45e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | FROZEN.skipped_losers | 244.000000 | 241.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | FROZEN.skipped_losers_r | -199.441500 | -199.441674 | 1.74e-04 | 1.22e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | FROZEN.cost1_total_r | 28.495695 | 28.495474 | 2.21e-04 | 3.32e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | FROZEN.cost2_total_r | 25.734685 | 25.734464 | 2.21e-04 | 3.35e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | ADAPTIVE.total_r | 29.876200 | 29.875979 | 2.21e-04 | 3.30e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | ADAPTIVE.profit_factor | 2.119638 | 2.119624 | 1.40e-05 | 2.23e-04 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | ADAPTIVE.max_dd_r | 8.038700 | 8.038722 | 2.20e-05 | 6.60e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | ADAPTIVE.skipped_winners | 49.000000 | 52.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | ADAPTIVE.skipped_winners_r | 109.967700 | 109.967446 | 2.54e-04 | 2.45e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | ADAPTIVE.skipped_losers | 244.000000 | 241.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | ADAPTIVE.skipped_losers_r | -199.441500 | -199.441674 | 1.74e-04 | 1.22e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | ADAPTIVE.cost1_total_r | 28.495695 | 28.495474 | 2.21e-04 | 3.32e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE2684A54E | ADAPTIVE.cost2_total_r | 25.734685 | 25.734464 | 2.21e-04 | 3.35e-03 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 5. Trend-Runner (TR) - Kostenstress - Kommission 14.00/Lot, Slippage 0.15

Referenzlauf `smooth8_TR_BASE_AE26829F3D` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 14:45 bis 2025.11.27 20:05) | **361 Basissignale** (von 1133 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 5.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 361 | 361 | 308 | 53 | -74.47 | -0.2063 | 0.64 | 79.64 | -1714.56 | 0.8285 | 18.26 |
| EINGEFROREN | 361 | 361 | 308 | 53 | -74.47 | -0.2063 | 0.64 | 79.64 | -1714.56 | 0.8285 | 18.26 |
| ADAPTIV | 361 | 361 | 308 | 53 | -74.47 | -0.2063 | 0.64 | 79.64 | -1714.56 | 0.8285 | 18.26 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 51 | 2 | 0 | 0 | 0 |
| EINGEFROREN | 51 | 2 | 0 | 0 | 0 |
| ADAPTIV | 51 | 2 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.
* ADAPTIV: Im Abschlusstest war nie ein akzeptiertes Modell aktiv - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 361

### 5.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth8_TR_BASE_AE26829F3D | BASIS | -1558.28 | 0.63 | 309 | 16.75 | 308 | -1560.88 | -74.47 | 308 | -74.47 | -1714.56 |
| smooth8_TR_ADAPT_AE59E9C149 | ADAPTIV | -1558.28 | 0.63 | 309 | 16.75 | 308 | -1560.88 | -74.47 | 308 | -74.47 | -1714.56 |

summary.txt und account_report.json stimmen überein (smooth8_TR_BASE_AE26829F3D: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (smooth8_TR_ADAPT_AE59E9C149: profit, trades, equity_dd, initial_deposit).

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
| BASIS | -0.2063 | -0.2159 | -0.2256 | -0.2449 | -0.2642 | -0.2333 |
| EINGEFROREN | -0.2063 | -0.2159 | -0.2256 | -0.2449 | -0.2642 | -0.2333 |
| ADAPTIV | -0.2063 | -0.2159 | -0.2256 | -0.2449 | -0.2642 | -0.2333 |
| ADAPTIV - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 5.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 361 | +0.0000 | +0.0000 | +0.0000 | 1.000 |
| EINGEFROREN | 361 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 5.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 9 | 0 | 9 |
| im Abschlusstest | 4 | 0 | 4 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_NOT_POSITIVE | 1 | 0 |
| TRADES_CAND | 8 | 4 |

### 5.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth8_TR_BASE_AE26829F3D | BASIS | 308 | 308 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| smooth8_TR_ADAPT_AE59E9C149 | ADAPTIV | 308 | 308 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* smooth8_TR_BASE_AE26829F3D: Schließgründe SL 308; rekonstruiert: 0
* smooth8_TR_ADAPT_AE59E9C149: Schließgründe SL 308; rekonstruiert: 0

### 5.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|
| smooth8_TR_BASE_AE26829F3D | BASIS | 309 | 2 | 51 | 37 | 78 | 13 |
| smooth8_TR_ADAPT_AE59E9C149 | ADAPTIV | 309 | 2 | 51 | 37 | 78 | 13 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| smooth8_TR_BASE_AE26829F3D | FROZEN_SNAPSHOT 1 |
| smooth8_TR_ADAPT_AE59E9C149 | FROZEN_SNAPSHOT 1 |

### 5.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| smooth8_TR_ADAPT_AE59E9C149 | 361 / 361 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 5.10 Abgleich mit summary.txt des EA

* smooth8_TR_BASE_AE26829F3D: 67 Werte verglichen, 28 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* smooth8_TR_ADAPT_AE59E9C149: 67 Werte verglichen, 28 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| smooth8_TR_BASE_AE26829F3D | BASELINE.total_r | -74.468300 | -74.468705 | 4.05e-04 | 1.54e-02 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | BASELINE.r_per_signal | -0.206283 | -0.206285 | 2.00e-06 | 4.37e-05 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | BASELINE.profit_factor | 0.639764 | 0.639762 | 2.00e-06 | 5.35e-05 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | BASELINE.max_dd_r | 79.636800 | 79.637305 | 5.05e-04 | 3.08e-02 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | BASELINE.sim_net_profit | -1714.560102 | -1714.570000 | 1.00e-02 | 3.41e-01 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | BASELINE.sim_max_equity_dd_pct | 18.258814 | 18.258900 | 1.00e-04 | 4.16e-03 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | BASELINE.cost1_total_r | -81.441619 | -81.442025 | 4.06e-04 | 1.55e-02 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | BASELINE.cost2_total_r | -95.388258 | -95.388663 | 4.05e-04 | 1.57e-02 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | BASELINE.cost2_rps | -0.264233 | -0.264235 | 2.00e-06 | 4.44e-05 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | FROZEN.total_r | -74.468300 | -74.468705 | 4.05e-04 | 1.54e-02 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | FROZEN.r_per_signal | -0.206283 | -0.206285 | 2.00e-06 | 4.37e-05 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | FROZEN.profit_factor | 0.639764 | 0.639762 | 2.00e-06 | 5.35e-05 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | FROZEN.max_dd_r | 79.636800 | 79.637305 | 5.05e-04 | 3.08e-02 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | FROZEN.sim_net_profit | -1714.560102 | -1714.570000 | 1.00e-02 | 3.41e-01 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | FROZEN.sim_max_equity_dd_pct | 18.258814 | 18.258900 | 1.00e-04 | 4.16e-03 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | FROZEN.cost1_total_r | -81.441619 | -81.442025 | 4.06e-04 | 1.55e-02 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | FROZEN.cost2_total_r | -95.388258 | -95.388663 | 4.05e-04 | 1.57e-02 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | FROZEN.cost2_rps | -0.264233 | -0.264235 | 2.00e-06 | 4.44e-05 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | ADAPTIVE.total_r | -74.468300 | -74.468705 | 4.05e-04 | 1.54e-02 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | ADAPTIVE.r_per_signal | -0.206283 | -0.206285 | 2.00e-06 | 4.37e-05 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | ADAPTIVE.profit_factor | 0.639764 | 0.639762 | 2.00e-06 | 5.35e-05 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | ADAPTIVE.max_dd_r | 79.636800 | 79.637305 | 5.05e-04 | 3.08e-02 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | ADAPTIVE.sim_net_profit | -1714.560102 | -1714.570000 | 1.00e-02 | 3.41e-01 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | ADAPTIVE.sim_max_equity_dd_pct | 18.258814 | 18.258900 | 1.00e-04 | 4.16e-03 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | ADAPTIVE.cost1_total_r | -81.441619 | -81.442025 | 4.06e-04 | 1.55e-02 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | ADAPTIVE.cost2_total_r | -95.388258 | -95.388663 | 4.05e-04 | 1.57e-02 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | ADAPTIVE.cost2_rps | -0.264233 | -0.264235 | 2.00e-06 | 4.44e-05 | RUNDUNG |
| smooth8_TR_BASE_AE26829F3D | ontester_return | -0.206283 | -0.206285 | 2.00e-06 | 4.37e-05 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | BASELINE.total_r | -74.468300 | -74.468705 | 4.05e-04 | 1.54e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | BASELINE.r_per_signal | -0.206283 | -0.206285 | 2.00e-06 | 4.37e-05 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | BASELINE.profit_factor | 0.639764 | 0.639762 | 2.00e-06 | 5.35e-05 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | BASELINE.max_dd_r | 79.636800 | 79.637305 | 5.05e-04 | 3.08e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | BASELINE.sim_net_profit | -1714.560102 | -1714.570000 | 1.00e-02 | 3.41e-01 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | BASELINE.sim_max_equity_dd_pct | 18.258814 | 18.258900 | 1.00e-04 | 4.16e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | BASELINE.cost1_total_r | -81.441619 | -81.442025 | 4.06e-04 | 1.55e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | BASELINE.cost2_total_r | -95.388258 | -95.388663 | 4.05e-04 | 1.57e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | BASELINE.cost2_rps | -0.264233 | -0.264235 | 2.00e-06 | 4.44e-05 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | FROZEN.total_r | -74.468300 | -74.468705 | 4.05e-04 | 1.54e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | FROZEN.r_per_signal | -0.206283 | -0.206285 | 2.00e-06 | 4.37e-05 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | FROZEN.profit_factor | 0.639764 | 0.639762 | 2.00e-06 | 5.35e-05 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | FROZEN.max_dd_r | 79.636800 | 79.637305 | 5.05e-04 | 3.08e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | FROZEN.sim_net_profit | -1714.560102 | -1714.570000 | 1.00e-02 | 3.41e-01 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | FROZEN.sim_max_equity_dd_pct | 18.258814 | 18.258900 | 1.00e-04 | 4.16e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | FROZEN.cost1_total_r | -81.441619 | -81.442025 | 4.06e-04 | 1.55e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | FROZEN.cost2_total_r | -95.388258 | -95.388663 | 4.05e-04 | 1.57e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | FROZEN.cost2_rps | -0.264233 | -0.264235 | 2.00e-06 | 4.44e-05 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | ADAPTIVE.total_r | -74.468300 | -74.468705 | 4.05e-04 | 1.54e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | ADAPTIVE.r_per_signal | -0.206283 | -0.206285 | 2.00e-06 | 4.37e-05 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | ADAPTIVE.profit_factor | 0.639764 | 0.639762 | 2.00e-06 | 5.35e-05 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | ADAPTIVE.max_dd_r | 79.636800 | 79.637305 | 5.05e-04 | 3.08e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | ADAPTIVE.sim_net_profit | -1714.560102 | -1714.570000 | 1.00e-02 | 3.41e-01 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | ADAPTIVE.sim_max_equity_dd_pct | 18.258814 | 18.258900 | 1.00e-04 | 4.16e-03 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | ADAPTIVE.cost1_total_r | -81.441619 | -81.442025 | 4.06e-04 | 1.55e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | ADAPTIVE.cost2_total_r | -95.388258 | -95.388663 | 4.05e-04 | 1.57e-02 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | ADAPTIVE.cost2_rps | -0.264233 | -0.264235 | 2.00e-06 | 4.44e-05 | RUNDUNG |
| smooth8_TR_ADAPT_AE59E9C149 | ontester_return | -0.206283 | -0.206285 | 2.00e-06 | 4.37e-05 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 6. Festes Ziel (FT) - Hauptszenario - Kommission 7.00/Lot, Slippage 0.05

Referenzlauf `smooth8_FT_BASE_AE59E2A7CA` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 14:45 bis 2025.11.27 20:05) | **361 Basissignale** (von 1133 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 6.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 361 | 361 | 309 | 52 | -58.12 | -0.1610 | 0.70 | 67.98 | -1368.18 | 0.8632 | 15.89 |
| EINGEFROREN | 361 | 66 | 65 | 1 | +24.33 | +0.0674 | 1.95 | 9.65 | +621.38 | 1.0621 | 2.43 |
| ADAPTIV | 361 | 66 | 65 | 1 | +24.33 | +0.0674 | 1.95 | 9.65 | +621.38 | 1.0621 | 2.43 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 50 | 2 | 0 | 0 | 0 |
| EINGEFROREN | 1 | 0 | 0 | 0 | 0 |
| ADAPTIV | 1 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

Aktive Modellversionen im Abschlusstest: v2 | eingefrorene Version(en): v2 | Quellen (0=live, 1=Replay): 0: 361

### 6.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth8_FT_BASE_AE59E2A7CA | BASIS | -1197.67 | 0.71 | 310 | 14.02 | 309 | -1201.76 | -58.19 | 309 | -58.12 | -1368.18 |
| smooth8_FT_FROZEN_AE8F5E9CFD | EINGEFROREN | +548.24 | 1.91 | 65 | 2.46 | 65 | +548.24 | +24.31 | 65 | +24.33 | +621.38 |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIV | +548.24 | 1.91 | 65 | 2.46 | 65 | +548.24 | +24.31 | 65 | +24.33 | +621.38 |

summary.txt und account_report.json stimmen überein (smooth8_FT_BASE_AE59E2A7CA: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (smooth8_FT_FROZEN_AE8F5E9CFD: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (smooth8_FT_ADAPT_AE8F61A514: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 6.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 295 | 50 | +115.08 | 245 | -200.51 | -85.43 |
| EINGEFROREN | 295 | 50 | +115.08 | 245 | -200.51 | -85.43 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.04.09 22:15 | LONG | +3.0337 | -0.5018 | TP | 17442366001 |
| 2025.04.14 22:00 | SHORT | +3.0320 | -0.5456 | TP | 17446677002 |
| 2025.08.14 17:55 | LONG | +3.0078 | -0.2638 | TP | 17551938001 |
| 2025.08.08 02:30 | SHORT | +3.0040 | -0.7419 | TP | 17546199002 |
| 2025.03.20 20:10 | LONG | +3.0039 | -0.3038 | TP | 17425011001 |
| 2024.11.14 20:15 | SHORT | +3.0037 | -0.6818 | TP | 17316150002 |
| 2025.07.11 18:20 | SHORT | +3.0021 | -0.4575 | TP | 17522577002 |
| 2025.06.17 18:00 | SHORT | +3.0000 | -0.6062 | TP | 17501829002 |
| 2024.12.17 17:25 | SHORT | +2.9965 | -0.2350 | TP | 17344560002 |
| 2024.12.06 18:25 | LONG | +2.9961 | -0.4510 | TP | 17335092001 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.05.12 22:00 | SHORT | -1.8429 | -0.5138 | SL_INITIAL | 17470869002 |
| 2025.05.26 03:40 | LONG | -1.5243 | -0.4487 | SL_BREAKEVEN | 17482305001 |
| 2025.04.02 22:50 | LONG | -1.2645 | -0.9902 | SL_INITIAL | 17436339001 |
| 2025.03.14 06:00 | LONG | -1.1417 | -0.5832 | SL_INITIAL | 17419317001 |
| 2025.08.19 20:25 | SHORT | -1.1402 | -0.9552 | SL_INITIAL | 17556348002 |
| 2025.01.27 22:15 | SHORT | -1.1321 | -0.6224 | SL_INITIAL | 17380158002 |
| 2025.04.28 23:15 | LONG | -1.1111 | -0.7148 | SL_INITIAL | 17458818001 |
| 2025.05.16 06:25 | LONG | -1.1107 | -0.4066 | SL_INITIAL | 17473764001 |
| 2025.08.29 02:40 | LONG | -1.1085 | -0.5376 | SL_INITIAL | 17564349001 |
| 2025.08.13 21:00 | LONG | -1.1038 | -0.2734 | SL_INITIAL | 17551185001 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.04.09 22:15 | LONG | +3.0337 | -0.5018 | TP | 17442366001 |
| 2025.04.14 22:00 | SHORT | +3.0320 | -0.5456 | TP | 17446677002 |
| 2025.08.14 17:55 | LONG | +3.0078 | -0.2638 | TP | 17551938001 |
| 2025.08.08 02:30 | SHORT | +3.0040 | -0.7419 | TP | 17546199002 |
| 2025.03.20 20:10 | LONG | +3.0039 | -0.3038 | TP | 17425011001 |
| 2024.11.14 20:15 | SHORT | +3.0037 | -0.6818 | TP | 17316150002 |
| 2025.07.11 18:20 | SHORT | +3.0021 | -0.4575 | TP | 17522577002 |
| 2025.06.17 18:00 | SHORT | +3.0000 | -0.6062 | TP | 17501829002 |
| 2024.12.17 17:25 | SHORT | +2.9965 | -0.2350 | TP | 17344560002 |
| 2024.12.06 18:25 | LONG | +2.9961 | -0.4510 | TP | 17335092001 |

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.05.12 22:00 | SHORT | -1.8429 | -0.5138 | SL_INITIAL | 17470869002 |
| 2025.05.26 03:40 | LONG | -1.5243 | -0.4487 | SL_BREAKEVEN | 17482305001 |
| 2025.04.02 22:50 | LONG | -1.2645 | -0.9902 | SL_INITIAL | 17436339001 |
| 2025.03.14 06:00 | LONG | -1.1417 | -0.5832 | SL_INITIAL | 17419317001 |
| 2025.08.19 20:25 | SHORT | -1.1402 | -0.9552 | SL_INITIAL | 17556348002 |
| 2025.01.27 22:15 | SHORT | -1.1321 | -0.6224 | SL_INITIAL | 17380158002 |
| 2025.04.28 23:15 | LONG | -1.1111 | -0.7148 | SL_INITIAL | 17458818001 |
| 2025.05.16 06:25 | LONG | -1.1107 | -0.4066 | SL_INITIAL | 17473764001 |
| 2025.08.29 02:40 | LONG | -1.1085 | -0.5376 | SL_INITIAL | 17564349001 |
| 2025.08.13 21:00 | LONG | -1.1038 | -0.2734 | SL_INITIAL | 17551185001 |

### 6.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.1610 | -0.1710 | -0.1809 | -0.2008 | -0.2208 | -0.1749 |
| EINGEFROREN | +0.0674 | +0.0655 | +0.0636 | +0.0598 | +0.0560 | +0.0647 |
| ADAPTIV | +0.0674 | +0.0655 | +0.0636 | +0.0598 | +0.0560 | +0.0647 |
| ADAPTIV - BASIS | +0.2284 | +0.2365 | +0.2445 | +0.2607 | +0.2768 | +0.2397 |
| EINGEFROREN - BASIS | +0.2284 | +0.2365 | +0.2445 | +0.2607 | +0.2768 | +0.2397 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 6.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 361 | +0.2284 | +0.1341 | +0.3231 | 0.000 |
| EINGEFROREN | 361 | +0.2284 | +0.1341 | +0.3231 | 0.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 6.6 Modell-Updates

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
| v2 | 2023.09.08 08:56 | nein | 280 | 120 | +0.1110 | -0.1673 | 4.16 | 29.53 | 3.52 |

### 6.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth8_FT_BASE_AE59E2A7CA | BASIS | 309 | 309 | -0.0002 | +0.0000 | 0.0002 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| smooth8_FT_FROZEN_AE8F5E9CFD | EINGEFROREN | 65 | 65 | -0.0002 | -0.0004 | 0.0002 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIV | 65 | 65 | -0.0002 | -0.0004 | 0.0002 | -0.001 / -0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* smooth8_FT_BASE_AE59E2A7CA: Schließgründe SL 268, TP 41; rekonstruiert: 0
* smooth8_FT_FROZEN_AE8F5E9CFD: Schließgründe SL 49, TP 16; rekonstruiert: 0
* smooth8_FT_ADAPT_AE8F61A514: Schließgründe SL 49, TP 16; rekonstruiert: 0

### 6.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| smooth8_FT_BASE_AE59E2A7CA | BASIS | 310 | 2 | 0 | 50 | 37 | 78 | 13 |
| smooth8_FT_FROZEN_AE8F5E9CFD | EINGEFROREN | 65 | 0 | 296 | 1 | 37 | 78 | 13 |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIV | 65 | 0 | 296 | 1 | 37 | 78 | 13 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| smooth8_FT_BASE_AE59E2A7CA | FROZEN_SNAPSHOT 1 |
| smooth8_FT_FROZEN_AE8F5E9CFD | FROZEN_SNAPSHOT 1 |
| smooth8_FT_ADAPT_AE8F61A514 | FROZEN_SNAPSHOT 1 |

### 6.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| smooth8_FT_FROZEN_AE8F5E9CFD | 361 / 361 | 0 | 0 | 0.000000 | 0 | 0 | ja |
| smooth8_FT_ADAPT_AE8F61A514 | 361 / 361 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 6.10 Abgleich mit summary.txt des EA

* smooth8_FT_BASE_AE59E2A7CA: 67 Werte verglichen, 24 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* smooth8_FT_FROZEN_AE8F5E9CFD: 67 Werte verglichen, 24 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* smooth8_FT_ADAPT_AE8F61A514: 67 Werte verglichen, 24 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| smooth8_FT_BASE_AE59E2A7CA | BASELINE.total_r | -58.115700 | -58.115790 | 9.00e-05 | 1.55e-02 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | BASELINE.max_dd_r | 67.984300 | 67.984383 | 8.30e-05 | 3.09e-02 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | BASELINE.cost1_total_r | -65.311251 | -65.311341 | 9.00e-05 | 1.55e-02 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | BASELINE.cost2_total_r | -79.702353 | -79.702443 | 9.00e-05 | 1.57e-02 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | FROZEN.total_r | 24.329000 | 24.328837 | 1.63e-04 | 3.25e-03 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | FROZEN.profit_factor | 1.949098 | 1.949085 | 1.30e-05 | 2.15e-04 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | FROZEN.max_dd_r | 9.649600 | 9.649620 | 2.00e-05 | 6.50e-03 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | FROZEN.sim_net_profit | 621.377372 | 621.370000 | 1.00e-02 | 9.66e-02 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | FROZEN.skipped_winners | 50.000000 | 53.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | FROZEN.skipped_winners_r | 115.079000 | 115.078774 | 2.26e-04 | 2.50e-03 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | FROZEN.skipped_losers | 245.000000 | 242.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | FROZEN.skipped_losers_r | -200.505600 | -200.505776 | 1.76e-04 | 1.23e-02 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | FROZEN.cost1_total_r | 22.962785 | 22.962623 | 1.62e-04 | 3.27e-03 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | FROZEN.cost2_total_r | 20.230356 | 20.230193 | 1.63e-04 | 3.30e-03 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | ADAPTIVE.total_r | 24.329000 | 24.328837 | 1.63e-04 | 3.25e-03 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | ADAPTIVE.profit_factor | 1.949098 | 1.949085 | 1.30e-05 | 2.15e-04 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | ADAPTIVE.max_dd_r | 9.649600 | 9.649620 | 2.00e-05 | 6.50e-03 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | ADAPTIVE.sim_net_profit | 621.377372 | 621.370000 | 1.00e-02 | 9.66e-02 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | ADAPTIVE.skipped_winners | 50.000000 | 53.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | ADAPTIVE.skipped_winners_r | 115.079000 | 115.078774 | 2.26e-04 | 2.50e-03 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | ADAPTIVE.skipped_losers | 245.000000 | 242.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | ADAPTIVE.skipped_losers_r | -200.505600 | -200.505776 | 1.76e-04 | 1.23e-02 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | ADAPTIVE.cost1_total_r | 22.962785 | 22.962623 | 1.62e-04 | 3.27e-03 | RUNDUNG |
| smooth8_FT_BASE_AE59E2A7CA | ADAPTIVE.cost2_total_r | 20.230356 | 20.230193 | 1.63e-04 | 3.30e-03 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | BASELINE.total_r | -58.115700 | -58.115790 | 9.00e-05 | 1.55e-02 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | BASELINE.max_dd_r | 67.984300 | 67.984383 | 8.30e-05 | 3.09e-02 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | BASELINE.cost1_total_r | -65.311251 | -65.311341 | 9.00e-05 | 1.55e-02 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | BASELINE.cost2_total_r | -79.702353 | -79.702443 | 9.00e-05 | 1.57e-02 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | FROZEN.total_r | 24.329000 | 24.328837 | 1.63e-04 | 3.25e-03 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | FROZEN.profit_factor | 1.949098 | 1.949085 | 1.30e-05 | 2.15e-04 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | FROZEN.max_dd_r | 9.649600 | 9.649620 | 2.00e-05 | 6.50e-03 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | FROZEN.sim_net_profit | 621.377372 | 621.370000 | 1.00e-02 | 9.66e-02 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | FROZEN.skipped_winners | 50.000000 | 53.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | FROZEN.skipped_winners_r | 115.079000 | 115.078774 | 2.26e-04 | 2.50e-03 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | FROZEN.skipped_losers | 245.000000 | 242.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | FROZEN.skipped_losers_r | -200.505600 | -200.505776 | 1.76e-04 | 1.23e-02 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | FROZEN.cost1_total_r | 22.962785 | 22.962623 | 1.62e-04 | 3.27e-03 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | FROZEN.cost2_total_r | 20.230356 | 20.230193 | 1.63e-04 | 3.30e-03 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | ADAPTIVE.total_r | 24.329000 | 24.328837 | 1.63e-04 | 3.25e-03 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | ADAPTIVE.profit_factor | 1.949098 | 1.949085 | 1.30e-05 | 2.15e-04 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | ADAPTIVE.max_dd_r | 9.649600 | 9.649620 | 2.00e-05 | 6.50e-03 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | ADAPTIVE.sim_net_profit | 621.377372 | 621.370000 | 1.00e-02 | 9.66e-02 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | ADAPTIVE.skipped_winners | 50.000000 | 53.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | ADAPTIVE.skipped_winners_r | 115.079000 | 115.078774 | 2.26e-04 | 2.50e-03 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | ADAPTIVE.skipped_losers | 245.000000 | 242.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | ADAPTIVE.skipped_losers_r | -200.505600 | -200.505776 | 1.76e-04 | 1.23e-02 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | ADAPTIVE.cost1_total_r | 22.962785 | 22.962623 | 1.62e-04 | 3.27e-03 | RUNDUNG |
| smooth8_FT_FROZEN_AE8F5E9CFD | ADAPTIVE.cost2_total_r | 20.230356 | 20.230193 | 1.63e-04 | 3.30e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | BASELINE.total_r | -58.115700 | -58.115790 | 9.00e-05 | 1.55e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | BASELINE.max_dd_r | 67.984300 | 67.984383 | 8.30e-05 | 3.09e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | BASELINE.cost1_total_r | -65.311251 | -65.311341 | 9.00e-05 | 1.55e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | BASELINE.cost2_total_r | -79.702353 | -79.702443 | 9.00e-05 | 1.57e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | FROZEN.total_r | 24.329000 | 24.328837 | 1.63e-04 | 3.25e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | FROZEN.profit_factor | 1.949098 | 1.949085 | 1.30e-05 | 2.15e-04 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | FROZEN.max_dd_r | 9.649600 | 9.649620 | 2.00e-05 | 6.50e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | FROZEN.sim_net_profit | 621.377372 | 621.370000 | 1.00e-02 | 9.66e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | FROZEN.skipped_winners | 50.000000 | 53.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | FROZEN.skipped_winners_r | 115.079000 | 115.078774 | 2.26e-04 | 2.50e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | FROZEN.skipped_losers | 245.000000 | 242.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | FROZEN.skipped_losers_r | -200.505600 | -200.505776 | 1.76e-04 | 1.23e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | FROZEN.cost1_total_r | 22.962785 | 22.962623 | 1.62e-04 | 3.27e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | FROZEN.cost2_total_r | 20.230356 | 20.230193 | 1.63e-04 | 3.30e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIVE.total_r | 24.329000 | 24.328837 | 1.63e-04 | 3.25e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIVE.profit_factor | 1.949098 | 1.949085 | 1.30e-05 | 2.15e-04 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIVE.max_dd_r | 9.649600 | 9.649620 | 2.00e-05 | 6.50e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIVE.sim_net_profit | 621.377372 | 621.370000 | 1.00e-02 | 9.66e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIVE.skipped_winners | 50.000000 | 53.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIVE.skipped_winners_r | 115.079000 | 115.078774 | 2.26e-04 | 2.50e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIVE.skipped_losers | 245.000000 | 242.000000 | 3.00e+00 | 7.00e+00 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIVE.skipped_losers_r | -200.505600 | -200.505776 | 1.76e-04 | 1.23e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIVE.cost1_total_r | 22.962785 | 22.962623 | 1.62e-04 | 3.27e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AE8F61A514 | ADAPTIVE.cost2_total_r | 20.230356 | 20.230193 | 1.63e-04 | 3.30e-03 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 7. Festes Ziel (FT) - Kostenstress - Kommission 14.00/Lot, Slippage 0.15

Referenzlauf `smooth8_FT_BASE_AEC2209E54` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 14:45 bis 2025.11.27 20:05) | **361 Basissignale** (von 1133 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 7.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 361 | 361 | 310 | 51 | -70.81 | -0.1962 | 0.66 | 76.65 | -1638.24 | 0.8362 | 17.64 |
| EINGEFROREN | 361 | 361 | 310 | 51 | -70.81 | -0.1962 | 0.66 | 76.65 | -1638.24 | 0.8362 | 17.64 |
| ADAPTIV | 361 | 361 | 310 | 51 | -70.81 | -0.1962 | 0.66 | 76.65 | -1638.24 | 0.8362 | 17.64 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 49 | 2 | 0 | 0 | 0 |
| EINGEFROREN | 49 | 2 | 0 | 0 | 0 |
| ADAPTIV | 49 | 2 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

* EINGEFROREN: Kein eingefrorenes Modell (bei Beginn des Abschlusstests kein akzeptiertes Modell) - entspricht BASIS.
* ADAPTIV: Im Abschlusstest war nie ein akzeptiertes Modell aktiv - entspricht BASIS.

Aktive Modellversionen im Abschlusstest: v0 | eingefrorene Version(en): v0 | Quellen (0=live, 1=Replay): 0: 361

### 7.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth8_FT_BASE_AEC2209E54 | BASIS | -1493.10 | 0.64 | 311 | 16.20 | 310 | -1495.70 | -70.81 | 310 | -70.81 | -1638.24 |
| smooth8_FT_ADAPT_AEC222A6B9 | ADAPTIV | -1493.10 | 0.64 | 311 | 16.20 | 310 | -1495.70 | -70.81 | 310 | -70.81 | -1638.24 |

summary.txt und account_report.json stimmen überein (smooth8_FT_BASE_AEC2209E54: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (smooth8_FT_ADAPT_AEC222A6B9: profit, trades, equity_dd, initial_deposit).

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
| BASIS | -0.1962 | -0.2059 | -0.2156 | -0.2351 | -0.2546 | -0.2234 |
| EINGEFROREN | -0.1962 | -0.2059 | -0.2156 | -0.2351 | -0.2546 | -0.2234 |
| ADAPTIV | -0.1962 | -0.2059 | -0.2156 | -0.2351 | -0.2546 | -0.2234 |
| ADAPTIV - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |
| EINGEFROREN - BASIS | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 | +0.0000 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 7.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 361 | +0.0000 | +0.0000 | +0.0000 | 1.000 |
| EINGEFROREN | 361 | +0.0000 | +0.0000 | +0.0000 | 1.000 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 7.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 9 | 0 | 9 |
| im Abschlusstest | 4 | 0 | 4 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_NOT_POSITIVE | 1 | 0 |
| TRADES_CAND | 8 | 4 |

### 7.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| smooth8_FT_BASE_AEC2209E54 | BASIS | 310 | 310 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| smooth8_FT_ADAPT_AEC222A6B9 | ADAPTIV | 310 | 310 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* smooth8_FT_BASE_AEC2209E54: Schließgründe SL 269, TP 41; rekonstruiert: 0
* smooth8_FT_ADAPT_AEC222A6B9: Schließgründe SL 269, TP 41; rekonstruiert: 0

### 7.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|
| smooth8_FT_BASE_AEC2209E54 | BASIS | 311 | 2 | 49 | 37 | 78 | 13 |
| smooth8_FT_ADAPT_AEC222A6B9 | ADAPTIV | 311 | 2 | 49 | 37 | 78 | 13 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| smooth8_FT_BASE_AEC2209E54 | FROZEN_SNAPSHOT 1 |
| smooth8_FT_ADAPT_AEC222A6B9 | FROZEN_SNAPSHOT 1 |

### 7.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| smooth8_FT_ADAPT_AEC222A6B9 | 361 / 361 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 7.10 Abgleich mit summary.txt des EA

* smooth8_FT_BASE_AEC2209E54: 67 Werte verglichen, 15 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* smooth8_FT_ADAPT_AEC222A6B9: 67 Werte verglichen, 15 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| smooth8_FT_BASE_AEC2209E54 | BASELINE.total_r | -70.814400 | -70.814521 | 1.21e-04 | 1.55e-02 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | BASELINE.max_dd_r | 76.645900 | 76.646120 | 2.20e-04 | 3.10e-02 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | BASELINE.sim_max_equity_dd_pct | 17.641839 | 17.641900 | 1.00e-04 | 4.18e-03 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | BASELINE.cost1_total_r | -77.846180 | -77.846301 | 1.21e-04 | 1.56e-02 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | BASELINE.cost2_total_r | -91.909740 | -91.909861 | 1.21e-04 | 1.58e-02 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | FROZEN.total_r | -70.814400 | -70.814521 | 1.21e-04 | 1.55e-02 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | FROZEN.max_dd_r | 76.645900 | 76.646120 | 2.20e-04 | 3.10e-02 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | FROZEN.sim_max_equity_dd_pct | 17.641839 | 17.641900 | 1.00e-04 | 4.18e-03 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | FROZEN.cost1_total_r | -77.846180 | -77.846301 | 1.21e-04 | 1.56e-02 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | FROZEN.cost2_total_r | -91.909740 | -91.909861 | 1.21e-04 | 1.58e-02 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | ADAPTIVE.total_r | -70.814400 | -70.814521 | 1.21e-04 | 1.55e-02 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | ADAPTIVE.max_dd_r | 76.645900 | 76.646120 | 2.20e-04 | 3.10e-02 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | ADAPTIVE.sim_max_equity_dd_pct | 17.641839 | 17.641900 | 1.00e-04 | 4.18e-03 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | ADAPTIVE.cost1_total_r | -77.846180 | -77.846301 | 1.21e-04 | 1.56e-02 | RUNDUNG |
| smooth8_FT_BASE_AEC2209E54 | ADAPTIVE.cost2_total_r | -91.909740 | -91.909861 | 1.21e-04 | 1.58e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | BASELINE.total_r | -70.814400 | -70.814521 | 1.21e-04 | 1.55e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | BASELINE.max_dd_r | 76.645900 | 76.646120 | 2.20e-04 | 3.10e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | BASELINE.sim_max_equity_dd_pct | 17.641839 | 17.641900 | 1.00e-04 | 4.18e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | BASELINE.cost1_total_r | -77.846180 | -77.846301 | 1.21e-04 | 1.56e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | BASELINE.cost2_total_r | -91.909740 | -91.909861 | 1.21e-04 | 1.58e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | FROZEN.total_r | -70.814400 | -70.814521 | 1.21e-04 | 1.55e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | FROZEN.max_dd_r | 76.645900 | 76.646120 | 2.20e-04 | 3.10e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | FROZEN.sim_max_equity_dd_pct | 17.641839 | 17.641900 | 1.00e-04 | 4.18e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | FROZEN.cost1_total_r | -77.846180 | -77.846301 | 1.21e-04 | 1.56e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | FROZEN.cost2_total_r | -91.909740 | -91.909861 | 1.21e-04 | 1.58e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | ADAPTIVE.total_r | -70.814400 | -70.814521 | 1.21e-04 | 1.55e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | ADAPTIVE.max_dd_r | 76.645900 | 76.646120 | 2.20e-04 | 3.10e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | ADAPTIVE.sim_max_equity_dd_pct | 17.641839 | 17.641900 | 1.00e-04 | 4.18e-03 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | ADAPTIVE.cost1_total_r | -77.846180 | -77.846301 | 1.21e-04 | 1.56e-02 | RUNDUNG |
| smooth8_FT_ADAPT_AEC222A6B9 | ADAPTIVE.cost2_total_r | -91.909740 | -91.909861 | 1.21e-04 | 1.58e-02 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 8. Hinweise und Warnungen

Keine.

---
Definitionen: R = Ergebnis in Vielfachen des Anfangsrisikos (netto inkl. Kommission/Slippage laut EA); R/Signal = Summe R / Anzahl Basissignale im Abschlusstest (ausgelassene/blockierte Signale = 0 R); Netto (sim.) = Startkapital x (Produkt(1 + Risiko% x R) - 1); Equity-DD % mit Intra-Trade-Tief über mae_r; Profitfaktor 999 = keine Verlusttrades.
