# GoldMomentumLearner - Auswertungsbericht

Erstellt 2026-12-02 04:14:32 mit gml_report.py 1.0 aus 10 Lauf-Ordner(n).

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

| Kriterium (383 Basissignale) | Schwelle | ADAPTIV | EINGEFROREN |
|---|---|---:|---:|
| (a) Differenz R/Signal ggü. BASIS | >= +0.02 | +0.1182 (ja) | +0.1182 (ja) |
| (b) 90-%-KI der Differenz je Signal | untere Grenze > 0 | [+0.0316; +0.1990] (ja) | [+0.0316; +0.1990] (ja) |
| (c) Max-DD in R (BASIS 46.91) | <= BASIS + 2 R | 8.83 (ja) | 8.83 (ja) |
| (d) Differenz R/Signal bei +0.10 Kosten | >= +0.02 | +0.1310 (ja) | +0.1310 (ja) |
| (e) Zufallsfilter gleicher Größe (2000) | Anteil >= Variante <= 0.05 | 0.136; Zufall Mittel -0.0171 (**NEIN**) | 0.136; Zufall Mittel -0.0171 (**NEIN**) |
| **Alle Kriterien erfüllt** |  | nein | nein |

**Absolut: Auch die empfohlene Variante BASIS ist im Abschlusstest NICHT profitabel (R/Signal -0.1058, bei +0.10 Kosten -0.1215) - kein Beleg für einen Echtgeld-Einsatz.**

**Festes Ziel (FT): kein robuster Vorteil des Lernens gefunden - die Basisstrategie bleibt Standard.**

| Kriterium (383 Basissignale) | Schwelle | ADAPTIV | EINGEFROREN |
|---|---|---:|---:|
| (a) Differenz R/Signal ggü. BASIS | >= +0.02 | +0.1009 (ja) | +0.1009 (ja) |
| (b) 90-%-KI der Differenz je Signal | untere Grenze > 0 | [+0.0029; +0.1930] (ja) | [+0.0029; +0.1930] (ja) |
| (c) Max-DD in R (BASIS 51.30) | <= BASIS + 2 R | 6.15 (ja) | 6.15 (ja) |
| (d) Differenz R/Signal bei +0.10 Kosten | >= +0.02 | +0.1163 (ja) | +0.1163 (ja) |
| (e) Zufallsfilter gleicher Größe (2000) | Anteil >= Variante <= 0.05 | 0.765; Zufall Mittel -0.0032 (**NEIN**) | 0.765; Zufall Mittel -0.0032 (**NEIN**) |
| **Alle Kriterien erfüllt** |  | nein | nein |

**Absolut: Auch die empfohlene Variante BASIS ist im Abschlusstest NICHT profitabel (R/Signal -0.1148, bei +0.10 Kosten -0.1307) - kein Beleg für einen Echtgeld-Einsatz.**

**Gesamt: Es wurde kein robuster Vorteil des Lernfilters gefunden. Die Basisstrategie (BASELINE) bleibt die Standardeinstellung.**

Abgleich mit summary.txt: 183 Wert(e) mit Differenz > 1e-06, davon 0 nicht durch die CSV-Rundung erklärbar (Details je Szenario).

## 3. Datengrundlage

| Lauf-Ordner | RunTag | Exit | ausgef. Variante | Symbol | Abschlusstest ab (EA) | Beob. | echte Trades | Modellprüf. | Komm./Slip. | summary.txt | account_report |
|---|---|---|---|---|---|---:|---:|---:|---|---|---|
| null12_FT_ADAPT_AB004D90EE | null12 | FT | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1206 | 15 | 10 | 7.00 / 0.05 | ja | ja |
| null12_FT_ADAPT_AB32D39913 | null12 | FT | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1206 | 83 | 10 | 14.00 / 0.15 | ja | ja |
| null12_FT_BASE_AAC62CC82A | null12 | FT | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1206 | 304 | 10 | 7.00 / 0.05 | ja | ja |
| null12_FT_BASE_AB32E1CD6B | null12 | FT | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1206 | 305 | 10 | 14.00 / 0.15 | ja | ja |
| null12_FT_FROZEN_AB004C913D | null12 | FT | EINGEFROREN | XAUUSD.r | 2024.11.12 00:00 | 1206 | 15 | 10 | 7.00 / 0.05 | ja | ja |
| null12_TR_ADAPT_AA89C99059 | null12 | TR | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1206 | 73 | 10 | 7.00 / 0.05 | ja | ja |
| null12_TR_ADAPT_AAC61F9649 | null12 | TR | ADAPTIV | XAUUSD.r | 2024.11.12 00:00 | 1206 | 88 | 10 | 14.00 / 0.15 | ja | ja |
| null12_TR_BASE_AA49B81EC6A | null12 | TR | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1206 | 302 | 10 | 7.00 / 0.05 | ja | ja |
| null12_TR_BASE_AA89D0A9A0 | null12 | TR | BASIS | XAUUSD.r | 2024.11.12 00:00 | 1206 | 303 | 10 | 14.00 / 0.15 | ja | ja |
| null12_TR_FROZEN_AA49B81EC5F | null12 | TR | EINGEFROREN | XAUUSD.r | 2024.11.12 00:00 | 1206 | 73 | 10 | 7.00 / 0.05 | ja | ja |

Hinweis: Jeder Lauf protokolliert ALLE drei Politiken (BASIS, EINGEFROREN, ADAPTIV) für jedes Basissignal, da der Lernprozess unabhängig von der ausgeführten Variante läuft. Läufe mit identischen Strategie-/Kosteneingaben bilden ein Szenario; die virtuelle Auswertung nutzt den Referenzlauf, die übrigen werden auf Gleichheit geprüft. Reale Kontozahlen stammen je Variante aus dem Lauf, der diese Variante ausgeführt hat.

## 4. Trend-Runner (TR) - Hauptszenario - Kommission 7.00/Lot, Slippage 0.05

Referenzlauf `null12_TR_BASE_AA49B81EC6A` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 02:15 bis 2025.11.26 06:15) | **383 Basissignale** (von 1206 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 4.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 383 | 383 | 302 | 81 | -40.52 | -0.1058 | 0.76 | 46.91 | -978.08 | 0.9022 | 11.30 |
| EINGEFROREN | 383 | 77 | 73 | 4 | +4.75 | +0.0124 | 1.12 | 8.83 | +114.57 | 1.0115 | 2.27 |
| ADAPTIV | 383 | 77 | 73 | 4 | +4.75 | +0.0124 | 1.12 | 8.83 | +114.57 | 1.0115 | 2.27 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 78 | 3 | 0 | 0 | 0 |
| EINGEFROREN | 4 | 0 | 0 | 0 | 0 |
| ADAPTIV | 4 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

Aktive Modellversionen im Abschlusstest: v2 | eingefrorene Version(en): v2 | Quellen (0=live, 1=Replay): 0: 383

### 4.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null12_TR_BASE_AA49B81EC6A | BASIS | -916.10 | 0.73 | 302 | 10.71 | 302 | -916.10 | -40.59 | 302 | -40.52 | -978.08 |
| null12_TR_FROZEN_AA49B81EC5F | EINGEFROREN | +71.10 | 1.09 | 73 | 2.23 | 73 | +71.10 | +4.74 | 73 | +4.75 | +114.57 |
| null12_TR_ADAPT_AA89C99059 | ADAPTIV | +71.10 | 1.09 | 73 | 2.23 | 73 | +71.10 | +4.74 | 73 | +4.75 | +114.57 |

summary.txt und account_report.json stimmen überein (null12_TR_BASE_AA49B81EC6A: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null12_TR_FROZEN_AA49B81EC5F: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null12_TR_ADAPT_AA89C99059: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 4.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 306 | 70 | +139.96 | 236 | -171.94 | -31.98 |
| EINGEFROREN | 306 | 70 | +139.96 | 236 | -171.94 | -31.98 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.02.12 08:20 | SHORT | +5.5607 | -0.2043 | TRAIL | 17393481002 |
| 2025.08.26 19:35 | SHORT | +5.0046 | -0.0400 | TRAIL | 17562366002 |
| 2025.05.14 19:20 | LONG | +4.6883 | -0.0875 | TRAIL | 17472501001 |
| 2024.12.05 04:00 | SHORT | +3.5222 | -0.2128 | TRAIL | 17333709002 |
| 2025.07.04 22:45 | LONG | +3.4833 | -0.2344 | TRAIL | 17516688001 |
| 2025.04.09 18:20 | SHORT | +3.4229 | -0.1225 | TRAIL | 17442225002 |
| 2025.08.06 21:35 | LONG | +3.2882 | -0.1517 | TRAIL | 17545158001 |
| 2025.11.13 23:20 | LONG | +3.2512 | -0.2442 | TRAIL | 17630757001 |
| 2024.12.18 19:05 | LONG | +3.1925 | -0.0074 | TRAIL | 17345484001 |
| 2025.05.22 21:15 | SHORT | +3.1518 | -0.2420 | TRAIL | 17479482002 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.29 23:05 | LONG | -1.7121 | -0.2277 | SL_INITIAL | 17565084001 |
| 2024.12.03 07:20 | LONG | -1.5011 | -0.2465 | SL_INITIAL | 17332101001 |
| 2025.11.19 03:00 | LONG | -1.1440 | -0.3026 | SL_INITIAL | 17635209001 |
| 2025.08.04 22:50 | LONG | -1.1357 | -0.2281 | SL_INITIAL | 17543475001 |
| 2025.09.02 03:05 | SHORT | -1.1010 | -0.2729 | SL_INITIAL | 17567820002 |
| 2025.02.24 03:10 | SHORT | -1.0949 | -0.1199 | SL_INITIAL | 17403663002 |
| 2025.09.10 08:05 | LONG | -1.0933 | -0.2437 | SL_INITIAL | 17574912001 |
| 2025.01.09 10:50 | LONG | -1.0892 | -0.0175 | SL_INITIAL | 17364195001 |
| 2025.03.27 06:30 | SHORT | -1.0879 | -0.3191 | SL_INITIAL | 17430567002 |
| 2025.09.05 03:00 | LONG | -1.0874 | -0.1455 | SL_INITIAL | 17570409001 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.02.12 08:20 | SHORT | +5.5607 | -0.2043 | TRAIL | 17393481002 |
| 2025.08.26 19:35 | SHORT | +5.0046 | -0.0400 | TRAIL | 17562366002 |
| 2025.05.14 19:20 | LONG | +4.6883 | -0.0875 | TRAIL | 17472501001 |
| 2024.12.05 04:00 | SHORT | +3.5222 | -0.2128 | TRAIL | 17333709002 |
| 2025.07.04 22:45 | LONG | +3.4833 | -0.2344 | TRAIL | 17516688001 |
| 2025.04.09 18:20 | SHORT | +3.4229 | -0.1225 | TRAIL | 17442225002 |
| 2025.08.06 21:35 | LONG | +3.2882 | -0.1517 | TRAIL | 17545158001 |
| 2025.11.13 23:20 | LONG | +3.2512 | -0.2442 | TRAIL | 17630757001 |
| 2024.12.18 19:05 | LONG | +3.1925 | -0.0074 | TRAIL | 17345484001 |
| 2025.05.22 21:15 | SHORT | +3.1518 | -0.2420 | TRAIL | 17479482002 |

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.29 23:05 | LONG | -1.7121 | -0.2277 | SL_INITIAL | 17565084001 |
| 2024.12.03 07:20 | LONG | -1.5011 | -0.2465 | SL_INITIAL | 17332101001 |
| 2025.11.19 03:00 | LONG | -1.1440 | -0.3026 | SL_INITIAL | 17635209001 |
| 2025.08.04 22:50 | LONG | -1.1357 | -0.2281 | SL_INITIAL | 17543475001 |
| 2025.09.02 03:05 | SHORT | -1.1010 | -0.2729 | SL_INITIAL | 17567820002 |
| 2025.02.24 03:10 | SHORT | -1.0949 | -0.1199 | SL_INITIAL | 17403663002 |
| 2025.09.10 08:05 | LONG | -1.0933 | -0.2437 | SL_INITIAL | 17574912001 |
| 2025.01.09 10:50 | LONG | -1.0892 | -0.0175 | SL_INITIAL | 17364195001 |
| 2025.03.27 06:30 | SHORT | -1.0879 | -0.3191 | SL_INITIAL | 17430567002 |
| 2025.09.05 03:00 | LONG | -1.0874 | -0.1455 | SL_INITIAL | 17570409001 |

### 4.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.1058 | -0.1136 | -0.1215 | -0.1372 | -0.1529 | -0.1168 |
| EINGEFROREN | +0.0124 | +0.0109 | +0.0095 | +0.0065 | +0.0036 | +0.0104 |
| ADAPTIV | +0.0124 | +0.0109 | +0.0095 | +0.0065 | +0.0036 | +0.0104 |
| ADAPTIV - BASIS | +0.1182 | +0.1246 | +0.1310 | +0.1437 | +0.1565 | +0.1271 |
| EINGEFROREN - BASIS | +0.1182 | +0.1246 | +0.1310 | +0.1437 | +0.1565 | +0.1271 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 4.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 383 | +0.1182 | +0.0316 | +0.1990 | 0.012 |
| EINGEFROREN | 383 | +0.1182 | +0.0316 | +0.1990 | 0.012 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 4.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 10 | 1 | 9 |
| im Abschlusstest | 4 | 0 | 4 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_VS_INC | 3 | 0 |
| TRADES_CAND | 6 | 4 |

Akzeptierte Modelle:

| Version | Zeit | im Abschlusstest | Training | Prüfung | R/Sig Kand. | R/Sig Basis | DD Kand. | DD Basis | t ggü. Basis |
|---|---|:---:|---:|---:|---:|---:|---:|---:|---:|
| v2 | 2023.07.25 05:00 | nein | 280 | 120 | +0.0615 | -0.1216 | 6.15 | 18.94 | 1.90 |

### 4.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null12_TR_BASE_AA49B81EC6A | BASIS | 302 | 302 | -0.0003 | +0.0000 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null12_TR_FROZEN_AA49B81EC5F | EINGEFROREN | 73 | 73 | -0.0002 | +0.0000 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null12_TR_ADAPT_AA89C99059 | ADAPTIV | 73 | 73 | -0.0002 | +0.0000 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* null12_TR_BASE_AA49B81EC6A: Schließgründe SL 302; rekonstruiert: 0
* null12_TR_FROZEN_AA49B81EC5F: Schließgründe SL 73; rekonstruiert: 0
* null12_TR_ADAPT_AA89C99059: Schließgründe SL 73; rekonstruiert: 0

### 4.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| null12_TR_BASE_AA49B81EC6A | BASIS | 302 | 8 | 0 | 73 | 26 | 36 | 15 |
| null12_TR_FROZEN_AA49B81EC5F | EINGEFROREN | 73 | 0 | 306 | 4 | 26 | 36 | 15 |
| null12_TR_ADAPT_AA89C99059 | ADAPTIV | 73 | 0 | 306 | 4 | 26 | 36 | 15 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| null12_TR_BASE_AA49B81EC6A | FROZEN_SNAPSHOT 1 |
| null12_TR_FROZEN_AA49B81EC5F | FROZEN_SNAPSHOT 1 |
| null12_TR_ADAPT_AA89C99059 | FROZEN_SNAPSHOT 1 |

### 4.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| null12_TR_FROZEN_AA49B81EC5F | 383 / 383 | 0 | 0 | 0.000000 | 0 | 0 | ja |
| null12_TR_ADAPT_AA89C99059 | 383 / 383 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 4.10 Abgleich mit summary.txt des EA

* null12_TR_BASE_AA49B81EC6A: 67 Werte verglichen, 20 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null12_TR_FROZEN_AA49B81EC5F: 67 Werte verglichen, 20 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null12_TR_ADAPT_AA89C99059: 67 Werte verglichen, 20 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| null12_TR_BASE_AA49B81EC6A | BASELINE.total_r | -40.518300 | -40.518591 | 2.91e-04 | 1.51e-02 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | BASELINE.max_dd_r | 46.912600 | 46.912507 | 9.30e-05 | 3.02e-02 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | BASELINE.cost1_total_r | -46.534863 | -46.535154 | 2.91e-04 | 1.52e-02 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | BASELINE.cost2_total_r | -58.567990 | -58.568281 | 2.91e-04 | 1.53e-02 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | FROZEN.total_r | 4.754800 | 4.754639 | 1.61e-04 | 3.65e-03 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | FROZEN.profit_factor | 1.123549 | 1.123544 | 5.00e-06 | 1.04e-04 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | FROZEN.max_dd_r | 8.830400 | 8.830565 | 1.65e-04 | 7.30e-03 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | FROZEN.sim_net_profit | 114.568647 | 114.560000 | 1.00e-02 | 1.03e-01 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | FROZEN.skipped_winners_r | 139.963700 | 139.963848 | 1.48e-04 | 3.50e-03 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | FROZEN.skipped_losers_r | -171.941600 | -171.942154 | 5.54e-04 | 1.18e-02 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | FROZEN.cost1_total_r | 3.626399 | 3.626239 | 1.60e-04 | 3.66e-03 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | FROZEN.cost2_total_r | 1.369598 | 1.369437 | 1.61e-04 | 3.68e-03 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | ADAPTIVE.total_r | 4.754800 | 4.754639 | 1.61e-04 | 3.65e-03 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | ADAPTIVE.profit_factor | 1.123549 | 1.123544 | 5.00e-06 | 1.04e-04 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | ADAPTIVE.max_dd_r | 8.830400 | 8.830565 | 1.65e-04 | 7.30e-03 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | ADAPTIVE.sim_net_profit | 114.568647 | 114.560000 | 1.00e-02 | 1.03e-01 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | ADAPTIVE.skipped_winners_r | 139.963700 | 139.963848 | 1.48e-04 | 3.50e-03 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | ADAPTIVE.skipped_losers_r | -171.941600 | -171.942154 | 5.54e-04 | 1.18e-02 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | ADAPTIVE.cost1_total_r | 3.626399 | 3.626239 | 1.60e-04 | 3.66e-03 | RUNDUNG |
| null12_TR_BASE_AA49B81EC6A | ADAPTIVE.cost2_total_r | 1.369598 | 1.369437 | 1.61e-04 | 3.68e-03 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | BASELINE.total_r | -40.518300 | -40.518591 | 2.91e-04 | 1.51e-02 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | BASELINE.max_dd_r | 46.912600 | 46.912507 | 9.30e-05 | 3.02e-02 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | BASELINE.cost1_total_r | -46.534863 | -46.535154 | 2.91e-04 | 1.52e-02 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | BASELINE.cost2_total_r | -58.567990 | -58.568281 | 2.91e-04 | 1.53e-02 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | FROZEN.total_r | 4.754800 | 4.754639 | 1.61e-04 | 3.65e-03 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | FROZEN.profit_factor | 1.123549 | 1.123544 | 5.00e-06 | 1.04e-04 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | FROZEN.max_dd_r | 8.830400 | 8.830565 | 1.65e-04 | 7.30e-03 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | FROZEN.sim_net_profit | 114.568647 | 114.560000 | 1.00e-02 | 1.03e-01 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | FROZEN.skipped_winners_r | 139.963700 | 139.963848 | 1.48e-04 | 3.50e-03 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | FROZEN.skipped_losers_r | -171.941600 | -171.942154 | 5.54e-04 | 1.18e-02 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | FROZEN.cost1_total_r | 3.626399 | 3.626239 | 1.60e-04 | 3.66e-03 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | FROZEN.cost2_total_r | 1.369598 | 1.369437 | 1.61e-04 | 3.68e-03 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | ADAPTIVE.total_r | 4.754800 | 4.754639 | 1.61e-04 | 3.65e-03 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | ADAPTIVE.profit_factor | 1.123549 | 1.123544 | 5.00e-06 | 1.04e-04 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | ADAPTIVE.max_dd_r | 8.830400 | 8.830565 | 1.65e-04 | 7.30e-03 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | ADAPTIVE.sim_net_profit | 114.568647 | 114.560000 | 1.00e-02 | 1.03e-01 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | ADAPTIVE.skipped_winners_r | 139.963700 | 139.963848 | 1.48e-04 | 3.50e-03 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | ADAPTIVE.skipped_losers_r | -171.941600 | -171.942154 | 5.54e-04 | 1.18e-02 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | ADAPTIVE.cost1_total_r | 3.626399 | 3.626239 | 1.60e-04 | 3.66e-03 | RUNDUNG |
| null12_TR_FROZEN_AA49B81EC5F | ADAPTIVE.cost2_total_r | 1.369598 | 1.369437 | 1.61e-04 | 3.68e-03 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | BASELINE.total_r | -40.518300 | -40.518591 | 2.91e-04 | 1.51e-02 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | BASELINE.max_dd_r | 46.912600 | 46.912507 | 9.30e-05 | 3.02e-02 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | BASELINE.cost1_total_r | -46.534863 | -46.535154 | 2.91e-04 | 1.52e-02 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | BASELINE.cost2_total_r | -58.567990 | -58.568281 | 2.91e-04 | 1.53e-02 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | FROZEN.total_r | 4.754800 | 4.754639 | 1.61e-04 | 3.65e-03 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | FROZEN.profit_factor | 1.123549 | 1.123544 | 5.00e-06 | 1.04e-04 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | FROZEN.max_dd_r | 8.830400 | 8.830565 | 1.65e-04 | 7.30e-03 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | FROZEN.sim_net_profit | 114.568647 | 114.560000 | 1.00e-02 | 1.03e-01 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | FROZEN.skipped_winners_r | 139.963700 | 139.963848 | 1.48e-04 | 3.50e-03 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | FROZEN.skipped_losers_r | -171.941600 | -171.942154 | 5.54e-04 | 1.18e-02 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | FROZEN.cost1_total_r | 3.626399 | 3.626239 | 1.60e-04 | 3.66e-03 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | FROZEN.cost2_total_r | 1.369598 | 1.369437 | 1.61e-04 | 3.68e-03 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | ADAPTIVE.total_r | 4.754800 | 4.754639 | 1.61e-04 | 3.65e-03 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | ADAPTIVE.profit_factor | 1.123549 | 1.123544 | 5.00e-06 | 1.04e-04 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | ADAPTIVE.max_dd_r | 8.830400 | 8.830565 | 1.65e-04 | 7.30e-03 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | ADAPTIVE.sim_net_profit | 114.568647 | 114.560000 | 1.00e-02 | 1.03e-01 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | ADAPTIVE.skipped_winners_r | 139.963700 | 139.963848 | 1.48e-04 | 3.50e-03 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | ADAPTIVE.skipped_losers_r | -171.941600 | -171.942154 | 5.54e-04 | 1.18e-02 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | ADAPTIVE.cost1_total_r | 3.626399 | 3.626239 | 1.60e-04 | 3.66e-03 | RUNDUNG |
| null12_TR_ADAPT_AA89C99059 | ADAPTIVE.cost2_total_r | 1.369598 | 1.369437 | 1.61e-04 | 3.68e-03 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 5. Trend-Runner (TR) - Kostenstress - Kommission 14.00/Lot, Slippage 0.15

Referenzlauf `null12_TR_BASE_AA89D0A9A0` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 02:15 bis 2025.11.26 06:15) | **383 Basissignale** (von 1206 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 5.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 383 | 383 | 303 | 80 | -58.33 | -0.1523 | 0.67 | 60.57 | -1370.70 | 0.8629 | 14.27 |
| EINGEFROREN | 383 | 98 | 88 | 10 | -20.92 | -0.0546 | 0.63 | 20.92 | -514.63 | 0.9485 | 5.15 |
| ADAPTIV | 383 | 98 | 88 | 10 | -20.92 | -0.0546 | 0.63 | 20.92 | -514.63 | 0.9485 | 5.15 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 77 | 3 | 0 | 0 | 0 |
| EINGEFROREN | 10 | 0 | 0 | 0 | 0 |
| ADAPTIV | 10 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

Aktive Modellversionen im Abschlusstest: v3 | eingefrorene Version(en): v3 | Quellen (0=live, 1=Replay): 0: 383

### 5.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null12_TR_BASE_AA89D0A9A0 | BASIS | -1177.89 | 0.67 | 303 | 12.59 | 303 | -1177.89 | -58.33 | 303 | -58.33 | -1370.70 |
| null12_TR_ADAPT_AAC61F9649 | ADAPTIV | -415.73 | 0.63 | 88 | 4.18 | 88 | -415.73 | -20.92 | 88 | -20.92 | -514.63 |

summary.txt und account_report.json stimmen überein (null12_TR_BASE_AA89D0A9A0: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null12_TR_ADAPT_AAC61F9649: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 5.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 285 | 66 | +126.12 | 219 | -161.92 | -35.81 |
| EINGEFROREN | 285 | 66 | +126.12 | 219 | -161.92 | -35.81 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.02.12 08:20 | SHORT | +5.4387 | -0.2098 | TRAIL | 17393481002 |
| 2025.08.26 19:35 | SHORT | +4.9177 | -0.0309 | TRAIL | 17562366002 |
| 2025.05.14 19:20 | LONG | +4.5786 | -0.0623 | TRAIL | 17472501001 |
| 2024.12.05 04:00 | SHORT | +3.3726 | -0.1058 | TRAIL | 17333709002 |
| 2025.04.09 18:20 | SHORT | +3.3084 | -0.1836 | TRAIL | 17442225002 |
| 2025.07.04 22:45 | LONG | +3.1579 | -0.3574 | TRAIL | 17516688001 |
| 2025.11.13 23:20 | LONG | +3.1068 | -0.2897 | TRAIL | 17630757001 |
| 2025.05.22 21:15 | SHORT | +3.0881 | -0.4128 | TRAIL | 17479482002 |
| 2025.07.03 23:00 | SHORT | +3.0224 | -0.2680 | TRAIL | 17515833002 |
| 2025.05.22 16:40 | SHORT | +2.8957 | -0.0092 | TRAIL | 17479317002 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.29 23:05 | LONG | -1.7309 | -0.2017 | SL_INITIAL | 17565084001 |
| 2024.12.03 07:20 | LONG | -1.5269 | -0.2190 | SL_INITIAL | 17332101001 |
| 2025.11.19 03:00 | LONG | -1.2038 | -0.4487 | SL_INITIAL | 17635209001 |
| 2025.08.04 22:50 | LONG | -1.1897 | -0.5432 | SL_INITIAL | 17543475001 |
| 2025.03.11 21:35 | LONG | -1.1695 | -0.4733 | SL_INITIAL | 17417286001 |
| 2025.04.08 14:30 | SHORT | -1.1644 | -0.2195 | SL_INITIAL | 17441223002 |
| 2025.01.17 04:00 | SHORT | -1.1622 | -0.8649 | SL_INITIAL | 17370861002 |
| 2025.09.05 03:00 | LONG | -1.1620 | -0.3446 | SL_INITIAL | 17570409001 |
| 2024.11.27 03:50 | LONG | -1.1549 | -0.1043 | SL_INITIAL | 17326791001 |
| 2025.09.02 03:05 | SHORT | -1.1531 | -0.6446 | SL_INITIAL | 17567820002 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.02.12 08:20 | SHORT | +5.4387 | -0.2098 | TRAIL | 17393481002 |
| 2025.08.26 19:35 | SHORT | +4.9177 | -0.0309 | TRAIL | 17562366002 |
| 2025.05.14 19:20 | LONG | +4.5786 | -0.0623 | TRAIL | 17472501001 |
| 2024.12.05 04:00 | SHORT | +3.3726 | -0.1058 | TRAIL | 17333709002 |
| 2025.04.09 18:20 | SHORT | +3.3084 | -0.1836 | TRAIL | 17442225002 |
| 2025.07.04 22:45 | LONG | +3.1579 | -0.3574 | TRAIL | 17516688001 |
| 2025.11.13 23:20 | LONG | +3.1068 | -0.2897 | TRAIL | 17630757001 |
| 2025.05.22 21:15 | SHORT | +3.0881 | -0.4128 | TRAIL | 17479482002 |
| 2025.07.03 23:00 | SHORT | +3.0224 | -0.2680 | TRAIL | 17515833002 |
| 2025.05.22 16:40 | SHORT | +2.8957 | -0.0092 | TRAIL | 17479317002 |

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.29 23:05 | LONG | -1.7309 | -0.2017 | SL_INITIAL | 17565084001 |
| 2024.12.03 07:20 | LONG | -1.5269 | -0.2190 | SL_INITIAL | 17332101001 |
| 2025.11.19 03:00 | LONG | -1.2038 | -0.4487 | SL_INITIAL | 17635209001 |
| 2025.08.04 22:50 | LONG | -1.1897 | -0.5432 | SL_INITIAL | 17543475001 |
| 2025.03.11 21:35 | LONG | -1.1695 | -0.4733 | SL_INITIAL | 17417286001 |
| 2025.04.08 14:30 | SHORT | -1.1644 | -0.2195 | SL_INITIAL | 17441223002 |
| 2025.01.17 04:00 | SHORT | -1.1622 | -0.8649 | SL_INITIAL | 17370861002 |
| 2025.09.05 03:00 | LONG | -1.1620 | -0.3446 | SL_INITIAL | 17570409001 |
| 2024.11.27 03:50 | LONG | -1.1549 | -0.1043 | SL_INITIAL | 17326791001 |
| 2025.09.02 03:05 | SHORT | -1.1531 | -0.6446 | SL_INITIAL | 17567820002 |

### 5.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.1523 | -0.1600 | -0.1677 | -0.1831 | -0.1985 | -0.1738 |
| EINGEFROREN | -0.0546 | -0.0565 | -0.0583 | -0.0619 | -0.0656 | -0.0597 |
| ADAPTIV | -0.0546 | -0.0565 | -0.0583 | -0.0619 | -0.0656 | -0.0597 |
| ADAPTIV - BASIS | +0.0977 | +0.1035 | +0.1094 | +0.1211 | +0.1329 | +0.1141 |
| EINGEFROREN - BASIS | +0.0977 | +0.1035 | +0.1094 | +0.1211 | +0.1329 | +0.1141 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 5.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 383 | +0.0977 | +0.0121 | +0.1786 | 0.033 |
| EINGEFROREN | 383 | +0.0977 | +0.0121 | +0.1786 | 0.033 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 5.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 10 | 1 | 9 |
| im Abschlusstest | 4 | 0 | 4 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_VS_INC | 3 | 0 |
| TRADES_CAND | 6 | 4 |

Akzeptierte Modelle:

| Version | Zeit | im Abschlusstest | Training | Prüfung | R/Sig Kand. | R/Sig Basis | DD Kand. | DD Basis | t ggü. Basis |
|---|---|:---:|---:|---:|---:|---:|---:|---:|---:|
| v3 | 2023.11.10 01:30 | nein | 350 | 150 | +0.0707 | -0.1177 | 6.05 | 25.51 | 2.58 |

### 5.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null12_TR_BASE_AA89D0A9A0 | BASIS | 303 | 303 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null12_TR_ADAPT_AAC61F9649 | ADAPTIV | 88 | 88 | +0.0000 | +0.0000 | 0.0000 | -0.000 / -0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* null12_TR_BASE_AA89D0A9A0: Schließgründe SL 303; rekonstruiert: 0
* null12_TR_ADAPT_AAC61F9649: Schließgründe SL 88; rekonstruiert: 0

### 5.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| null12_TR_BASE_AA89D0A9A0 | BASIS | 303 | 8 | 0 | 72 | 26 | 36 | 15 |
| null12_TR_ADAPT_AAC61F9649 | ADAPTIV | 88 | 0 | 285 | 10 | 26 | 36 | 15 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| null12_TR_BASE_AA89D0A9A0 | FROZEN_SNAPSHOT 1 |
| null12_TR_ADAPT_AAC61F9649 | FROZEN_SNAPSHOT 1 |

### 5.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| null12_TR_ADAPT_AAC61F9649 | 383 / 383 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 5.10 Abgleich mit summary.txt des EA

* null12_TR_BASE_AA89D0A9A0: 67 Werte verglichen, 17 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null12_TR_ADAPT_AAC61F9649: 67 Werte verglichen, 17 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| null12_TR_BASE_AA89D0A9A0 | BASELINE.total_r | -58.328800 | -58.328993 | 1.93e-04 | 1.52e-02 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | BASELINE.max_dd_r | 60.571200 | 60.571138 | 6.20e-05 | 3.03e-02 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | BASELINE.sim_net_profit | -1370.703255 | -1370.710000 | 1.00e-02 | 3.49e-01 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | BASELINE.cost1_total_r | -64.225193 | -64.225387 | 1.94e-04 | 1.52e-02 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | BASELINE.cost2_total_r | -76.017980 | -76.018173 | 1.93e-04 | 1.54e-02 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | FROZEN.total_r | -20.924600 | -20.924537 | 6.30e-05 | 4.40e-03 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | FROZEN.max_dd_r | 20.924600 | 20.924537 | 6.30e-05 | 8.80e-03 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | FROZEN.skipped_winners_r | 126.117500 | 126.117611 | 1.11e-04 | 3.30e-03 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | FROZEN.skipped_losers_r | -161.922500 | -161.922899 | 3.99e-04 | 1.10e-02 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | FROZEN.cost1_total_r | -22.323299 | -22.323236 | 6.30e-05 | 4.41e-03 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | FROZEN.cost2_total_r | -25.120698 | -25.120634 | 6.40e-05 | 4.44e-03 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | ADAPTIVE.total_r | -20.924600 | -20.924537 | 6.30e-05 | 4.40e-03 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | ADAPTIVE.max_dd_r | 20.924600 | 20.924537 | 6.30e-05 | 8.80e-03 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | ADAPTIVE.skipped_winners_r | 126.117500 | 126.117611 | 1.11e-04 | 3.30e-03 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | ADAPTIVE.skipped_losers_r | -161.922500 | -161.922899 | 3.99e-04 | 1.10e-02 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | ADAPTIVE.cost1_total_r | -22.323299 | -22.323236 | 6.30e-05 | 4.41e-03 | RUNDUNG |
| null12_TR_BASE_AA89D0A9A0 | ADAPTIVE.cost2_total_r | -25.120698 | -25.120634 | 6.40e-05 | 4.44e-03 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | BASELINE.total_r | -58.328800 | -58.328993 | 1.93e-04 | 1.52e-02 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | BASELINE.max_dd_r | 60.571200 | 60.571138 | 6.20e-05 | 3.03e-02 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | BASELINE.sim_net_profit | -1370.703255 | -1370.710000 | 1.00e-02 | 3.49e-01 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | BASELINE.cost1_total_r | -64.225193 | -64.225387 | 1.94e-04 | 1.52e-02 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | BASELINE.cost2_total_r | -76.017980 | -76.018173 | 1.93e-04 | 1.54e-02 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | FROZEN.total_r | -20.924600 | -20.924537 | 6.30e-05 | 4.40e-03 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | FROZEN.max_dd_r | 20.924600 | 20.924537 | 6.30e-05 | 8.80e-03 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | FROZEN.skipped_winners_r | 126.117500 | 126.117611 | 1.11e-04 | 3.30e-03 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | FROZEN.skipped_losers_r | -161.922500 | -161.922899 | 3.99e-04 | 1.10e-02 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | FROZEN.cost1_total_r | -22.323299 | -22.323236 | 6.30e-05 | 4.41e-03 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | FROZEN.cost2_total_r | -25.120698 | -25.120634 | 6.40e-05 | 4.44e-03 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | ADAPTIVE.total_r | -20.924600 | -20.924537 | 6.30e-05 | 4.40e-03 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | ADAPTIVE.max_dd_r | 20.924600 | 20.924537 | 6.30e-05 | 8.80e-03 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | ADAPTIVE.skipped_winners_r | 126.117500 | 126.117611 | 1.11e-04 | 3.30e-03 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | ADAPTIVE.skipped_losers_r | -161.922500 | -161.922899 | 3.99e-04 | 1.10e-02 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | ADAPTIVE.cost1_total_r | -22.323299 | -22.323236 | 6.30e-05 | 4.41e-03 | RUNDUNG |
| null12_TR_ADAPT_AAC61F9649 | ADAPTIVE.cost2_total_r | -25.120698 | -25.120634 | 6.40e-05 | 4.44e-03 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 6. Festes Ziel (FT) - Hauptszenario - Kommission 7.00/Lot, Slippage 0.05

Referenzlauf `null12_FT_BASE_AAC62CC82A` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 02:15 bis 2025.11.26 06:15) | **383 Basissignale** (von 1206 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 6.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 383 | 383 | 304 | 79 | -43.99 | -0.1148 | 0.74 | 51.30 | -1055.20 | 0.8945 | 12.26 |
| EINGEFROREN | 383 | 15 | 15 | 0 | -5.34 | -0.0139 | 0.43 | 6.15 | -133.28 | 0.9867 | 1.69 |
| ADAPTIV | 383 | 15 | 15 | 0 | -5.34 | -0.0139 | 0.43 | 6.15 | -133.28 | 0.9867 | 1.69 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 76 | 3 | 0 | 0 | 0 |
| EINGEFROREN | 0 | 0 | 0 | 0 | 0 |
| ADAPTIV | 0 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

Aktive Modellversionen im Abschlusstest: v6 | eingefrorene Version(en): v6 | Quellen (0=live, 1=Replay): 0: 383

### 6.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null12_FT_BASE_AAC62CC82A | BASIS | -986.04 | 0.72 | 304 | 11.54 | 304 | -986.04 | -44.06 | 304 | -43.99 | -1055.20 |
| null12_FT_FROZEN_AB004C913D | EINGEFROREN | -88.84 | 0.51 | 15 | 1.38 | 15 | -88.84 | -5.35 | 15 | -5.34 | -133.28 |
| null12_FT_ADAPT_AB004D90EE | ADAPTIV | -88.84 | 0.51 | 15 | 1.38 | 15 | -88.84 | -5.35 | 15 | -5.34 | -133.28 |

summary.txt und account_report.json stimmen überein (null12_FT_BASE_AAC62CC82A: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null12_FT_FROZEN_AB004C913D: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null12_FT_ADAPT_AB004D90EE: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 6.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 368 | 89 | +178.11 | 279 | -204.23 | -26.12 |
| EINGEFROREN | 368 | 89 | +178.11 | 279 | -204.23 | -26.12 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.07.04 22:45 | LONG | +3.3778 | -0.1405 | TP | 17516688001 |
| 2025.02.12 08:20 | SHORT | +3.1274 | -0.0944 | TP | 17393481002 |
| 2025.11.13 23:20 | LONG | +3.0970 | -0.1290 | TP | 17630757001 |
| 2025.03.24 02:50 | SHORT | +3.0404 | -0.0858 | TP | 17427843002 |
| 2025.03.21 22:30 | SHORT | +3.0389 | -0.1176 | TP | 17425959002 |
| 2025.07.22 05:50 | LONG | +3.0363 | -0.0747 | TP | 17531631001 |
| 2025.10.16 13:15 | LONG | +3.0239 | -0.0530 | TP | 17606202001 |
| 2025.06.30 22:40 | LONG | +3.0192 | -0.1907 | TP | 17513229001 |
| 2025.05.14 23:25 | LONG | +3.0182 | -0.1792 | TP | 17472648001 |
| 2025.05.22 21:15 | SHORT | +3.0176 | -0.1781 | TP | 17479482002 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.29 23:05 | LONG | -1.7121 | -0.1731 | SL_INITIAL | 17565084001 |
| 2024.12.03 07:20 | LONG | -1.5011 | -0.1764 | SL_INITIAL | 17332101001 |
| 2025.11.19 03:00 | LONG | -1.1440 | -0.1599 | SL_INITIAL | 17635209001 |
| 2025.08.04 22:50 | LONG | -1.1357 | -0.1678 | SL_INITIAL | 17543475001 |
| 2025.07.18 13:15 | SHORT | -1.1044 | -0.0367 | SL_INITIAL | 17528442002 |
| 2025.09.02 03:05 | SHORT | -1.1010 | -0.2035 | SL_INITIAL | 17567820002 |
| 2025.02.24 03:10 | SHORT | -1.0949 | -0.0465 | SL_INITIAL | 17403663002 |
| 2025.09.10 08:05 | LONG | -1.0933 | -0.1795 | SL_INITIAL | 17574912001 |
| 2025.04.08 14:30 | SHORT | -1.0909 | -0.0673 | SL_INITIAL | 17441223002 |
| 2025.01.09 10:50 | LONG | -1.0892 | -0.0714 | SL_INITIAL | 17364195001 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.07.04 22:45 | LONG | +3.3778 | -0.1405 | TP | 17516688001 |
| 2025.02.12 08:20 | SHORT | +3.1274 | -0.0944 | TP | 17393481002 |
| 2025.11.13 23:20 | LONG | +3.0970 | -0.1290 | TP | 17630757001 |
| 2025.03.24 02:50 | SHORT | +3.0404 | -0.0858 | TP | 17427843002 |
| 2025.03.21 22:30 | SHORT | +3.0389 | -0.1176 | TP | 17425959002 |
| 2025.07.22 05:50 | LONG | +3.0363 | -0.0747 | TP | 17531631001 |
| 2025.10.16 13:15 | LONG | +3.0239 | -0.0530 | TP | 17606202001 |
| 2025.06.30 22:40 | LONG | +3.0192 | -0.1907 | TP | 17513229001 |
| 2025.05.14 23:25 | LONG | +3.0182 | -0.1792 | TP | 17472648001 |
| 2025.05.22 21:15 | SHORT | +3.0176 | -0.1781 | TP | 17479482002 |

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.29 23:05 | LONG | -1.7121 | -0.1731 | SL_INITIAL | 17565084001 |
| 2024.12.03 07:20 | LONG | -1.5011 | -0.1764 | SL_INITIAL | 17332101001 |
| 2025.11.19 03:00 | LONG | -1.1440 | -0.1599 | SL_INITIAL | 17635209001 |
| 2025.08.04 22:50 | LONG | -1.1357 | -0.1678 | SL_INITIAL | 17543475001 |
| 2025.07.18 13:15 | SHORT | -1.1044 | -0.0367 | SL_INITIAL | 17528442002 |
| 2025.09.02 03:05 | SHORT | -1.1010 | -0.2035 | SL_INITIAL | 17567820002 |
| 2025.02.24 03:10 | SHORT | -1.0949 | -0.0465 | SL_INITIAL | 17403663002 |
| 2025.09.10 08:05 | LONG | -1.0933 | -0.1795 | SL_INITIAL | 17574912001 |
| 2025.04.08 14:30 | SHORT | -1.0909 | -0.0673 | SL_INITIAL | 17441223002 |
| 2025.01.09 10:50 | LONG | -1.0892 | -0.0714 | SL_INITIAL | 17364195001 |

### 6.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.1148 | -0.1228 | -0.1307 | -0.1465 | -0.1624 | -0.1259 |
| EINGEFROREN | -0.0139 | -0.0142 | -0.0144 | -0.0149 | -0.0154 | -0.0143 |
| ADAPTIV | -0.0139 | -0.0142 | -0.0144 | -0.0149 | -0.0154 | -0.0143 |
| ADAPTIV - BASIS | +0.1009 | +0.1086 | +0.1163 | +0.1316 | +0.1470 | +0.1117 |
| EINGEFROREN - BASIS | +0.1009 | +0.1086 | +0.1163 | +0.1316 | +0.1470 | +0.1117 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 6.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 383 | +0.1009 | +0.0029 | +0.1930 | 0.046 |
| EINGEFROREN | 383 | +0.1009 | +0.0029 | +0.1930 | 0.046 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 6.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 10 | 2 | 8 |
| im Abschlusstest | 4 | 0 | 4 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_NOT_POSITIVE | 1 | 0 |
| RPS_VS_INC | 2 | 0 |
| TRADES_CAND | 5 | 4 |

Akzeptierte Modelle:

| Version | Zeit | im Abschlusstest | Training | Prüfung | R/Sig Kand. | R/Sig Basis | DD Kand. | DD Basis | t ggü. Basis |
|---|---|:---:|---:|---:|---:|---:|---:|---:|---:|
| v2 | 2023.07.25 05:00 | nein | 280 | 120 | +0.0617 | -0.0980 | 6.86 | 15.83 | 1.66 |
| v6 | 2024.10.11 12:09 | nein | 560 | 240 | +0.0152 | -0.1081 | 6.14 | 33.45 | 1.78 |

### 6.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null12_FT_BASE_AAC62CC82A | BASIS | 304 | 304 | -0.0003 | +0.0000 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null12_FT_FROZEN_AB004C913D | EINGEFROREN | 15 | 15 | -0.0002 | +0.0000 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null12_FT_ADAPT_AB004D90EE | ADAPTIV | 15 | 15 | -0.0002 | +0.0000 | 0.0003 | -0.001 / +0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* null12_FT_BASE_AAC62CC82A: Schließgründe SL 272, TP 32; rekonstruiert: 0
* null12_FT_FROZEN_AB004C913D: Schließgründe SL 14, TP 1; rekonstruiert: 0
* null12_FT_ADAPT_AB004D90EE: Schließgründe SL 14, TP 1; rekonstruiert: 0

### 6.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| null12_FT_BASE_AAC62CC82A | BASIS | 304 | 8 | 0 | 71 | 26 | 36 | 15 |
| null12_FT_FROZEN_AB004C913D | EINGEFROREN | 15 | 0 | 368 | 0 | 26 | 36 | 15 |
| null12_FT_ADAPT_AB004D90EE | ADAPTIV | 15 | 0 | 368 | 0 | 26 | 36 | 15 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| null12_FT_BASE_AAC62CC82A | FROZEN_SNAPSHOT 1 |
| null12_FT_FROZEN_AB004C913D | FROZEN_SNAPSHOT 1 |
| null12_FT_ADAPT_AB004D90EE | FROZEN_SNAPSHOT 1 |

### 6.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| null12_FT_FROZEN_AB004C913D | 383 / 383 | 0 | 0 | 0.000000 | 0 | 0 | ja |
| null12_FT_ADAPT_AB004D90EE | 383 / 383 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 6.10 Abgleich mit summary.txt des EA

* null12_FT_BASE_AAC62CC82A: 67 Werte verglichen, 19 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null12_FT_FROZEN_AB004C913D: 67 Werte verglichen, 19 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null12_FT_ADAPT_AB004D90EE: 67 Werte verglichen, 19 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| null12_FT_BASE_AAC62CC82A | BASELINE.total_r | -43.985500 | -43.985774 | 2.74e-04 | 1.52e-02 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | BASELINE.max_dd_r | 51.300200 | 51.300235 | 3.50e-05 | 3.04e-02 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | BASELINE.sim_net_profit | -1055.204384 | -1055.210000 | 1.00e-02 | 3.63e-01 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | BASELINE.cost1_total_r | -50.055229 | -50.055503 | 2.74e-04 | 1.53e-02 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | BASELINE.cost2_total_r | -62.194688 | -62.194962 | 2.74e-04 | 1.54e-02 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | FROZEN.total_r | -5.342800 | -5.342782 | 1.80e-05 | 7.51e-04 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | FROZEN.profit_factor | 0.426270 | 0.426268 | 2.00e-06 | 4.15e-05 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | FROZEN.max_dd_r | 6.154800 | 6.154707 | 9.30e-05 | 1.50e-03 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | FROZEN.skipped_winners_r | 178.105400 | 178.105760 | 3.60e-04 | 4.45e-03 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | FROZEN.skipped_losers_r | -204.225800 | -204.226664 | 8.64e-04 | 1.40e-02 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | FROZEN.cost1_total_r | -5.527290 | -5.527272 | 1.80e-05 | 7.52e-04 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | FROZEN.cost2_total_r | -5.896270 | -5.896252 | 1.80e-05 | 7.55e-04 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | ADAPTIVE.total_r | -5.342800 | -5.342782 | 1.80e-05 | 7.51e-04 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | ADAPTIVE.profit_factor | 0.426270 | 0.426268 | 2.00e-06 | 4.15e-05 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | ADAPTIVE.max_dd_r | 6.154800 | 6.154707 | 9.30e-05 | 1.50e-03 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | ADAPTIVE.skipped_winners_r | 178.105400 | 178.105760 | 3.60e-04 | 4.45e-03 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | ADAPTIVE.skipped_losers_r | -204.225800 | -204.226664 | 8.64e-04 | 1.40e-02 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | ADAPTIVE.cost1_total_r | -5.527290 | -5.527272 | 1.80e-05 | 7.52e-04 | RUNDUNG |
| null12_FT_BASE_AAC62CC82A | ADAPTIVE.cost2_total_r | -5.896270 | -5.896252 | 1.80e-05 | 7.55e-04 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | BASELINE.total_r | -43.985500 | -43.985774 | 2.74e-04 | 1.52e-02 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | BASELINE.max_dd_r | 51.300200 | 51.300235 | 3.50e-05 | 3.04e-02 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | BASELINE.sim_net_profit | -1055.204384 | -1055.210000 | 1.00e-02 | 3.63e-01 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | BASELINE.cost1_total_r | -50.055229 | -50.055503 | 2.74e-04 | 1.53e-02 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | BASELINE.cost2_total_r | -62.194688 | -62.194962 | 2.74e-04 | 1.54e-02 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | FROZEN.total_r | -5.342800 | -5.342782 | 1.80e-05 | 7.51e-04 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | FROZEN.profit_factor | 0.426270 | 0.426268 | 2.00e-06 | 4.15e-05 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | FROZEN.max_dd_r | 6.154800 | 6.154707 | 9.30e-05 | 1.50e-03 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | FROZEN.skipped_winners_r | 178.105400 | 178.105760 | 3.60e-04 | 4.45e-03 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | FROZEN.skipped_losers_r | -204.225800 | -204.226664 | 8.64e-04 | 1.40e-02 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | FROZEN.cost1_total_r | -5.527290 | -5.527272 | 1.80e-05 | 7.52e-04 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | FROZEN.cost2_total_r | -5.896270 | -5.896252 | 1.80e-05 | 7.55e-04 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | ADAPTIVE.total_r | -5.342800 | -5.342782 | 1.80e-05 | 7.51e-04 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | ADAPTIVE.profit_factor | 0.426270 | 0.426268 | 2.00e-06 | 4.15e-05 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | ADAPTIVE.max_dd_r | 6.154800 | 6.154707 | 9.30e-05 | 1.50e-03 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | ADAPTIVE.skipped_winners_r | 178.105400 | 178.105760 | 3.60e-04 | 4.45e-03 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | ADAPTIVE.skipped_losers_r | -204.225800 | -204.226664 | 8.64e-04 | 1.40e-02 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | ADAPTIVE.cost1_total_r | -5.527290 | -5.527272 | 1.80e-05 | 7.52e-04 | RUNDUNG |
| null12_FT_FROZEN_AB004C913D | ADAPTIVE.cost2_total_r | -5.896270 | -5.896252 | 1.80e-05 | 7.55e-04 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | BASELINE.total_r | -43.985500 | -43.985774 | 2.74e-04 | 1.52e-02 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | BASELINE.max_dd_r | 51.300200 | 51.300235 | 3.50e-05 | 3.04e-02 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | BASELINE.sim_net_profit | -1055.204384 | -1055.210000 | 1.00e-02 | 3.63e-01 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | BASELINE.cost1_total_r | -50.055229 | -50.055503 | 2.74e-04 | 1.53e-02 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | BASELINE.cost2_total_r | -62.194688 | -62.194962 | 2.74e-04 | 1.54e-02 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | FROZEN.total_r | -5.342800 | -5.342782 | 1.80e-05 | 7.51e-04 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | FROZEN.profit_factor | 0.426270 | 0.426268 | 2.00e-06 | 4.15e-05 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | FROZEN.max_dd_r | 6.154800 | 6.154707 | 9.30e-05 | 1.50e-03 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | FROZEN.skipped_winners_r | 178.105400 | 178.105760 | 3.60e-04 | 4.45e-03 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | FROZEN.skipped_losers_r | -204.225800 | -204.226664 | 8.64e-04 | 1.40e-02 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | FROZEN.cost1_total_r | -5.527290 | -5.527272 | 1.80e-05 | 7.52e-04 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | FROZEN.cost2_total_r | -5.896270 | -5.896252 | 1.80e-05 | 7.55e-04 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | ADAPTIVE.total_r | -5.342800 | -5.342782 | 1.80e-05 | 7.51e-04 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | ADAPTIVE.profit_factor | 0.426270 | 0.426268 | 2.00e-06 | 4.15e-05 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | ADAPTIVE.max_dd_r | 6.154800 | 6.154707 | 9.30e-05 | 1.50e-03 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | ADAPTIVE.skipped_winners_r | 178.105400 | 178.105760 | 3.60e-04 | 4.45e-03 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | ADAPTIVE.skipped_losers_r | -204.225800 | -204.226664 | 8.64e-04 | 1.40e-02 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | ADAPTIVE.cost1_total_r | -5.527290 | -5.527272 | 1.80e-05 | 7.52e-04 | RUNDUNG |
| null12_FT_ADAPT_AB004D90EE | ADAPTIVE.cost2_total_r | -5.896270 | -5.896252 | 1.80e-05 | 7.55e-04 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 7. Festes Ziel (FT) - Kostenstress - Kommission 14.00/Lot, Slippage 0.15

Referenzlauf `null12_FT_BASE_AB32E1CD6B` | Symbol XAUUSD.r | Abschlusstest ab **2024.11.12 00:00** (Einstiege 2024.11.12 02:15 bis 2025.11.26 06:15) | **383 Basissignale** (von 1206 Beobachtungen gesamt) | Risiko 0.25% je Trade, max. 3 Trades/Tag, Tagessperre -4.00 R, Wochensperre -10.00 R | Startkapital 10000.00 (summary.txt).

### 7.1 Portfolio-Simulation im Abschlusstest

| Variante | Basissignale | genommen | Trades | blockiert | Summe R | R/Signal | PF | Max-DD (R) | Netto (Geld, sim.) | Endkapital-Faktor | Max. Equity-DD % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BASIS | 383 | 383 | 305 | 78 | -58.85 | -0.1537 | 0.67 | 62.71 | -1381.81 | 0.8618 | 14.73 |
| EINGEFROREN | 383 | 91 | 83 | 8 | -7.33 | -0.0191 | 0.84 | 13.86 | -186.19 | 0.9814 | 3.59 |
| ADAPTIV | 383 | 91 | 83 | 8 | -7.33 | -0.0191 | 0.84 | 13.86 | -186.19 | 0.9814 | 3.59 |

Blockierte Signale nach Grund (Simulation):

| Variante | Position offen | max. Trades/Tag | Tagessperre | Wochensperre | Exit = Einstieg (gleiche Sek.) |
|---|---:|---:|---:|---:|---:|
| BASIS | 75 | 3 | 0 | 0 | 0 |
| EINGEFROREN | 8 | 0 | 0 | 0 | 0 |
| ADAPTIV | 8 | 0 | 0 | 0 | 0 |

Hinweis: observations.csv enthält Zeiten in Sekunden; fallen Exit eines Trades und Einstieg des nächsten in dieselbe Sekunde, wird wie im EA bei gleichem Zeitstempel (exit <= entry) NICHT blockiert (Spalte "Exit = Einstieg"). Im EA wird mit Millisekunden gerechnet; der Abgleich mit summary.txt zeigt eventuelle Folgen.

Aktive Modellversionen im Abschlusstest: v3 | eingefrorene Version(en): v3 | Quellen (0=live, 1=Replay): 0: 383

### 7.2 Reale Kontozahlen der ausgeführten Varianten

| Lauf | Variante | Gewinn (Konto) | PF (Konto) | Trades (Konto) | Equity-DD % (Konto) | Trades (executions) | Netto (executions) | Summe real R | Trades (sim.) | Summe R (sim.) | Netto (sim.) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null12_FT_BASE_AB32E1CD6B | BASIS | -1178.74 | 0.67 | 305 | 12.98 | 305 | -1178.74 | -58.85 | 305 | -58.85 | -1381.81 |
| null12_FT_ADAPT_AB32D39913 | ADAPTIV | -139.96 | 0.85 | 83 | 3.33 | 83 | -139.96 | -7.33 | 83 | -7.33 | -186.19 |

summary.txt und account_report.json stimmen überein (null12_FT_BASE_AB32E1CD6B: profit, trades, equity_dd, initial_deposit).
summary.txt und account_report.json stimmen überein (null12_FT_ADAPT_AB32D39913: profit, trades, equity_dd, initial_deposit).

Kontozahlen aus summary.txt (TesterStatistics) bzw. account_report.json (mt5sim); fehlt beides, steht "-". Unterschiede zur Simulation entstehen durch echte Fills, Lotrundung, Equity-basierte Sperren des EA (inkl. offener Verluste) und das Testende.

### 7.3 Vom Lernfilter ausgelassene Basissignale

| Variante | ausgelassen | davon profitabel | Summe R profitabel | davon unprofitabel | Summe R unprofitabel | Netto R ausgelassen |
|---|---:|---:|---:|---:|---:|---:|
| ADAPTIV | 292 | 64 | +125.56 | 228 | -171.60 | -46.04 |
| EINGEFROREN | 292 | 64 | +125.56 | 228 | -171.60 | -46.04 |

Profitabel = netto R > 0 (Kosten eingerechnet). Ein negatives "Netto R ausgelassen" bedeutet, dass der Filter in Summe Verluste vermieden hat (ohne Portfolio-Effekte).

ADAPTIV - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.07.04 22:45 | LONG | +3.1105 | -0.3395 | TP | 17516688001 |
| 2025.02.12 08:20 | SHORT | +3.0561 | -0.1903 | TP | 17393481002 |
| 2024.11.13 04:55 | SHORT | +3.0513 | -0.5061 | TP | 17314734002 |
| 2025.07.22 05:50 | LONG | +3.0150 | -0.1393 | TP | 17531631001 |
| 2025.10.03 17:10 | SHORT | +3.0150 | -0.0106 | TP | 17595111002 |
| 2025.04.15 18:55 | LONG | +3.0056 | -0.1124 | TP | 17447430001 |
| 2024.12.04 23:30 | SHORT | +3.0050 | -0.5952 | TP | 17333547002 |
| 2025.01.14 13:10 | SHORT | +3.0047 | -0.0481 | TP | 17368599002 |
| 2025.05.14 19:20 | LONG | +3.0045 | -0.0838 | TP | 17472501001 |
| 2025.02.21 18:15 | SHORT | +3.0000 | -0.2289 | TP | 17401614002 |

ADAPTIV - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.29 23:05 | LONG | -1.7309 | -0.2318 | SL_INITIAL | 17565084001 |
| 2024.12.03 07:20 | LONG | -1.5269 | -0.2685 | SL_INITIAL | 17332101001 |
| 2025.11.19 03:00 | LONG | -1.2038 | -0.4345 | SL_INITIAL | 17635209001 |
| 2025.08.04 22:50 | LONG | -1.1897 | -0.4817 | SL_INITIAL | 17543475001 |
| 2025.03.11 21:35 | LONG | -1.1695 | -0.4253 | SL_INITIAL | 17417286001 |
| 2025.04.08 14:30 | SHORT | -1.1644 | -0.1546 | SL_INITIAL | 17441223002 |
| 2025.01.17 04:00 | SHORT | -1.1622 | -0.7332 | SL_INITIAL | 17370861002 |
| 2025.09.05 03:00 | LONG | -1.1620 | -0.3685 | SL_INITIAL | 17570409001 |
| 2024.11.27 03:50 | LONG | -1.1549 | -0.1790 | SL_INITIAL | 17326791001 |
| 2025.09.02 03:05 | SHORT | -1.1531 | -0.5841 | SL_INITIAL | 17567820002 |

EINGEFROREN - Top 10 ausgelassen, profitabel (größte entgangene Gewinne):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.07.04 22:45 | LONG | +3.1105 | -0.3395 | TP | 17516688001 |
| 2025.02.12 08:20 | SHORT | +3.0561 | -0.1903 | TP | 17393481002 |
| 2024.11.13 04:55 | SHORT | +3.0513 | -0.5061 | TP | 17314734002 |
| 2025.07.22 05:50 | LONG | +3.0150 | -0.1393 | TP | 17531631001 |
| 2025.10.03 17:10 | SHORT | +3.0150 | -0.0106 | TP | 17595111002 |
| 2025.04.15 18:55 | LONG | +3.0056 | -0.1124 | TP | 17447430001 |
| 2024.12.04 23:30 | SHORT | +3.0050 | -0.5952 | TP | 17333547002 |
| 2025.01.14 13:10 | SHORT | +3.0047 | -0.0481 | TP | 17368599002 |
| 2025.05.14 19:20 | LONG | +3.0045 | -0.0838 | TP | 17472501001 |
| 2025.02.21 18:15 | SHORT | +3.0000 | -0.2289 | TP | 17401614002 |

EINGEFROREN - Top 10 ausgelassen, unprofitabel (größte vermiedene Verluste):

| Einstieg (Server) | Richtung | netto R | Vorhersage R | Exit-Grund | ID |
|---|---|---:|---:|---|---:|
| 2025.08.29 23:05 | LONG | -1.7309 | -0.2318 | SL_INITIAL | 17565084001 |
| 2024.12.03 07:20 | LONG | -1.5269 | -0.2685 | SL_INITIAL | 17332101001 |
| 2025.11.19 03:00 | LONG | -1.2038 | -0.4345 | SL_INITIAL | 17635209001 |
| 2025.08.04 22:50 | LONG | -1.1897 | -0.4817 | SL_INITIAL | 17543475001 |
| 2025.03.11 21:35 | LONG | -1.1695 | -0.4253 | SL_INITIAL | 17417286001 |
| 2025.04.08 14:30 | SHORT | -1.1644 | -0.1546 | SL_INITIAL | 17441223002 |
| 2025.01.17 04:00 | SHORT | -1.1622 | -0.7332 | SL_INITIAL | 17370861002 |
| 2025.09.05 03:00 | LONG | -1.1620 | -0.3685 | SL_INITIAL | 17570409001 |
| 2024.11.27 03:50 | LONG | -1.1549 | -0.1790 | SL_INITIAL | 17326791001 |
| 2025.09.02 03:05 | SHORT | -1.1531 | -0.5841 | SL_INITIAL | 17567820002 |

### 7.4 Kostensensitivität (netto R je Basissignal)

| Variante | +0.00 | +0.05 | +0.10 | +0.20 | +0.30 | Kommission x2 |
|---|---:|---:|---:|---:|---:|---:|
| BASIS | -0.1537 | -0.1614 | -0.1692 | -0.1847 | -0.2003 | -0.1754 |
| EINGEFROREN | -0.0191 | -0.0207 | -0.0222 | -0.0254 | -0.0285 | -0.0235 |
| ADAPTIV | -0.0191 | -0.0207 | -0.0222 | -0.0254 | -0.0285 | -0.0235 |
| ADAPTIV - BASIS | +0.1345 | +0.1407 | +0.1470 | +0.1594 | +0.1718 | +0.1519 |
| EINGEFROREN - BASIS | +0.1345 | +0.1407 | +0.1470 | +0.1594 | +0.1718 | +0.1519 |

Zusatzkosten in Preis je Trade: R_neu = netto R - Zusatz/Risikodistanz; "Kommission x2": zusätzlich eine weitere Kommission (cost_dist - Slippage)/Risikodistanz. Die Portfolio-Simulation (inkl. Sperren) wird für jede Kostenstufe neu gerechnet, wie im EA.

### 7.5 Gepaarter Bootstrap (Differenz je Basissignal ggü. BASIS)

| Variante | Signale | mittlere Differenz R | KI unten (5 %) | KI oben (95 %) | Anteil Ziehungen <= 0 |
|---|---:|---:|---:|---:|---:|
| ADAPTIV | 383 | +0.1345 | +0.0503 | +0.2148 | 0.004 |
| EINGEFROREN | 383 | +0.1345 | +0.0503 | +0.2148 | 0.004 |

10000 Ziehungen, Seed 5260517, Signale paarweise mit Zurücklegen gezogen (per-Signal-R aus der Portfolio-Simulation, blockiert/ausgelassen = 0).

### 7.6 Modell-Updates

|  | Prüfungen | akzeptiert | abgelehnt |
|---|---:|---:|---:|
| gesamt | 10 | 1 | 9 |
| im Abschlusstest | 4 | 0 | 4 |

Ablehnungsgründe (erstes verletztes Kriterium laut EA):

| Grund | gesamt | im Abschlusstest |
|---|---:|---:|
| RPS_VS_INC | 2 | 0 |
| TRADES_CAND | 7 | 4 |

Akzeptierte Modelle:

| Version | Zeit | im Abschlusstest | Training | Prüfung | R/Sig Kand. | R/Sig Basis | DD Kand. | DD Basis | t ggü. Basis |
|---|---|:---:|---:|---:|---:|---:|---:|---:|---:|
| v3 | 2023.11.10 01:30 | nein | 350 | 150 | +0.0405 | -0.1049 | 5.45 | 25.49 | 1.74 |

### 7.7 Fill-Abweichung real vs. virtuell (executions.csv)

| Lauf | Variante | Trades | verknüpft | real-virt. R Mittel | Median | Std.-Abw. | Min / Max | \|Diff\| > 0.10R (%) | Einstieg real besser (Preis) | Ausstieg real besser (Preis) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| null12_FT_BASE_AB32E1CD6B | BASIS | 305 | 305 | +0.0000 | +0.0000 | 0.0000 | +0.000 / +0.000 | 0.0 | +0.0000 | +0.0000 |
| null12_FT_ADAPT_AB32D39913 | ADAPTIV | 83 | 83 | +0.0000 | +0.0000 | 0.0000 | -0.000 / -0.000 | 0.0 | +0.0000 | +0.0000 |

diff_r = reales R - virtuelles R desselben Signals. Preisabweichungen: positiv = echter Fill günstiger als der modellierte virtuelle Fill (virtuell inkl. modellierter Slippage).

* null12_FT_BASE_AB32E1CD6B: Schließgründe SL 273, TP 32; rekonstruiert: 0
* null12_FT_ADAPT_AB32D39913: Schließgründe SL 72, TP 11; rekonstruiert: 0

### 7.8 Entscheidungen der echten Handelslogik im Abschlusstest (signals.csv)

| Lauf | Variante | EXECUTED | MAX_TRADES_DAY | MODEL_SKIP | POSITION_OPEN | INVALID_CHASE | INVALID_SPREAD | INVALID_STOP |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| null12_FT_BASE_AB32E1CD6B | BASIS | 305 | 8 | 0 | 70 | 26 | 36 | 15 |
| null12_FT_ADAPT_AB32D39913 | ADAPTIV | 83 | 0 | 292 | 8 | 26 | 36 | 15 |

Auffällige Ereignisse (events.csv):

| Lauf | Ereignisse |
|---|---|
| null12_FT_BASE_AB32E1CD6B | FROZEN_SNAPSHOT 1 |
| null12_FT_ADAPT_AB32D39913 | FROZEN_SNAPSHOT 1 |

### 7.9 Konsistenz der Läufe im Szenario

| Lauf | Signale Ref./Lauf | nur Ref. | nur Lauf | max. \|netto R Diff\| | abw. ADAPTIV-Entscheidungen | abw. EINGEFROREN-Entscheidungen | identisch |
|---|---:|---:|---:|---:|---:|---:|---:|
| null12_FT_ADAPT_AB32D39913 | 383 / 383 | 0 | 0 | 0.000000 | 0 | 0 | ja |

### 7.10 Abgleich mit summary.txt des EA

* null12_FT_BASE_AB32E1CD6B: 67 Werte verglichen, 16 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.
* null12_FT_ADAPT_AB32D39913: 67 Werte verglichen, 16 mit Differenz > 1e-06, davon 0 nicht durch CSV-Rundung erklärbar.

| Lauf | Wert | Python | summary.txt | Differenz | Rundungsgrenze | Bewertung |
|---|---|---:|---:|---:|---:|---|
| null12_FT_BASE_AB32E1CD6B | BASELINE.total_r | -58.854500 | -58.854484 | 1.60e-05 | 1.53e-02 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | BASELINE.max_dd_r | 62.713500 | 62.713474 | 2.60e-05 | 3.05e-02 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | BASELINE.cost1_total_r | -64.802584 | -64.802568 | 1.60e-05 | 1.53e-02 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | BASELINE.cost2_total_r | -76.698751 | -76.698735 | 1.60e-05 | 1.55e-02 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | FROZEN.total_r | -7.325300 | -7.325384 | 8.40e-05 | 4.15e-03 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | FROZEN.max_dd_r | 13.856200 | 13.856505 | 3.05e-04 | 8.30e-03 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | FROZEN.skipped_winners_r | 125.556700 | 125.556740 | 4.00e-05 | 3.20e-03 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | FROZEN.skipped_losers_r | -171.599200 | -171.599358 | 1.58e-04 | 1.14e-02 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | FROZEN.cost1_total_r | -8.520091 | -8.520175 | 8.40e-05 | 4.16e-03 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | FROZEN.cost2_total_r | -10.909673 | -10.909757 | 8.40e-05 | 4.18e-03 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | ADAPTIVE.total_r | -7.325300 | -7.325384 | 8.40e-05 | 4.15e-03 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | ADAPTIVE.max_dd_r | 13.856200 | 13.856505 | 3.05e-04 | 8.30e-03 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | ADAPTIVE.skipped_winners_r | 125.556700 | 125.556740 | 4.00e-05 | 3.20e-03 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | ADAPTIVE.skipped_losers_r | -171.599200 | -171.599358 | 1.58e-04 | 1.14e-02 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | ADAPTIVE.cost1_total_r | -8.520091 | -8.520175 | 8.40e-05 | 4.16e-03 | RUNDUNG |
| null12_FT_BASE_AB32E1CD6B | ADAPTIVE.cost2_total_r | -10.909673 | -10.909757 | 8.40e-05 | 4.18e-03 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | BASELINE.total_r | -58.854500 | -58.854484 | 1.60e-05 | 1.53e-02 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | BASELINE.max_dd_r | 62.713500 | 62.713474 | 2.60e-05 | 3.05e-02 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | BASELINE.cost1_total_r | -64.802584 | -64.802568 | 1.60e-05 | 1.53e-02 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | BASELINE.cost2_total_r | -76.698751 | -76.698735 | 1.60e-05 | 1.55e-02 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | FROZEN.total_r | -7.325300 | -7.325384 | 8.40e-05 | 4.15e-03 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | FROZEN.max_dd_r | 13.856200 | 13.856505 | 3.05e-04 | 8.30e-03 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | FROZEN.skipped_winners_r | 125.556700 | 125.556740 | 4.00e-05 | 3.20e-03 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | FROZEN.skipped_losers_r | -171.599200 | -171.599358 | 1.58e-04 | 1.14e-02 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | FROZEN.cost1_total_r | -8.520091 | -8.520175 | 8.40e-05 | 4.16e-03 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | FROZEN.cost2_total_r | -10.909673 | -10.909757 | 8.40e-05 | 4.18e-03 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | ADAPTIVE.total_r | -7.325300 | -7.325384 | 8.40e-05 | 4.15e-03 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | ADAPTIVE.max_dd_r | 13.856200 | 13.856505 | 3.05e-04 | 8.30e-03 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | ADAPTIVE.skipped_winners_r | 125.556700 | 125.556740 | 4.00e-05 | 3.20e-03 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | ADAPTIVE.skipped_losers_r | -171.599200 | -171.599358 | 1.58e-04 | 1.14e-02 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | ADAPTIVE.cost1_total_r | -8.520091 | -8.520175 | 8.40e-05 | 4.16e-03 | RUNDUNG |
| null12_FT_ADAPT_AB32D39913 | ADAPTIVE.cost2_total_r | -10.909673 | -10.909757 | 8.40e-05 | 4.18e-03 | RUNDUNG |

RUNDUNG: Differenz liegt innerhalb der Grenze, die sich aus der Druckgenauigkeit der CSV-Journale (netto R/MAE mit 4 Nachkommastellen) ergibt. ABWEICHUNG/FEHLT: nicht erklärbar - bitte prüfen.

## 8. Hinweise und Warnungen

Keine.

---
Definitionen: R = Ergebnis in Vielfachen des Anfangsrisikos (netto inkl. Kommission/Slippage laut EA); R/Signal = Summe R / Anzahl Basissignale im Abschlusstest (ausgelassene/blockierte Signale = 0 R); Netto (sim.) = Startkapital x (Produkt(1 + Risiko% x R) - 1); Equity-DD % mit Intra-Trade-Tief über mae_r; Profitfaktor 999 = keine Verlusttrades.
