# Synthetische Auswertung (Mechanik-Prüfung)

> **Wichtig:** Alle Zahlen hier stammen aus **künstlichen Kursreihen** des Emulators `tools/mt5sim`,
> nicht aus echten XAUUSD-Ticks. Sie zeigen, ob Lernen, Modellprüfung, Portfolio-Regeln und
> Auswertung richtig arbeiten. Sie sagen **nichts** darüber, ob die Strategie auf echtem Gold Geld
> verdient. Dafür ist die Auswertung in MetaTrader 5 mit echten Ticks nötig (README, Abschnitt 11).

## Aufbau

* **EA:** `GoldMomentumLearner.mq5`, unverändert nach C++ übersetzt und im Tester-Modus des
  Emulators ausgeführt (Konto 10 000 USD, Hebel 1:100, Symbol mit Suffix `XAUUSD.r`).
* **Zeitraum:** 2022.06.01 bis 2025.12.01 (3,5 Jahre). Der **Abschlusstest** beginnt am 2024.11.12,
  umfasst also die letzten 30 %. Vor dem Start stehen 30 Tage Kurshistorie für die Indikatoren
  bereit. Im Tester lernt der EA nur aus den Signalen des Laufs, denn das Nachholen der Historie
  bei der Erstinstallation gibt es nur live.
* **Varianten** je Exit-Modus (Trend-Runner TR, Festes Ziel FT): BASIS (ohne Lernfilter), EINGEFROREN
  (Modell zu Beginn des Abschlusstests eingefroren), ADAPTIV (lernt weiter). Dazu kommen BASIS und
  ADAPTIV unter **Kostenstress**.
* **Kosten:** Hauptszenario mit 7 USD Kommission je Lot und 0,05 Slippage (Einstieg und Stop).
  Kostenstress mit 14 USD je Lot und 0,15 Slippage.
* **Bewertung:** `tools/report/gml_report.py` mit den fünf vorab festgelegten Kriterien (a)–(e)
  (siehe Abschnitt 1 jedes Berichts). Alle Varianten werden mit derselben Portfolio-Simulation
  (eine Position, 3 Trades/Tag, Tages- und Wochensperre) auf denselben Basissignalen verglichen.
* **Welten** (Kursgenerator in `tools/mt5sim/README.md`):

  | Welt | Inhalt | Erwartung |
  |---|---|---|
  | Null (Seeds 11, 12, 13) | keine Vorhersagbarkeit | kein Lernvorteil; das Prüfverfahren darf keinen melden |
  | Stufen-Edge (Seed 7) | Fortsetzung nur wenn die Range **sehr eng UND** der Ausbruch in der liquiden Zeit liegt, sonst Rücklauf | eine UND-Regel, die ein lineares Modell nur annähern kann |
  | Glatter Edge (Seeds 8, 7) | Drift wächst linear mit Tageszeit-Faktor und Enge der Range | Positivkontrolle: ein lineares Modell kann das lernen |

Neu erzeugen (etwa 10 Minuten bei 2 parallelen Läufen):
`tools/report/run_synth_eval.sh <Ausgabeordner>`. Das Skript schreibt je Welt `report.md` und
`report.json` sowie `summary.md` mit der Tabelle unten.

## Ergebnis

R/Sig. = netto R je Basissignal im Abschlusstest. Ausgelassene oder blockierte Signale zählen 0 R.
„Delta“, „KI unten“, „Zufallsfilter p“ und „Kriterien“ beziehen sich auf ADAPTIV gegenüber BASIS. In
der Spalte „Kriterien“ steht für jedes von ADAPTIV erfüllte Kriterium (a)–(e) sein Buchstabe, für jedes
nicht erfüllte ein „-“.

| Welt | Exit | Signale | BASIS | EINGEFR. | ADAPTIV | ADAPTIV nimmt | Delta | KI unten | Zufallsfilter p | Max-DD R BASIS / ADAPTIV | Stress BASIS | Stress ADAPTIV | Kriterien | robuster Vorteil | empfohlen | empf. R/Sig. |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---:|:---:|---|---:|
| Null (Seed 11) | TR | 350 | -0.108 | -0.051 | -0.051 | 146/350 | +0.057 | -0.024 | 0.522 | 42.3 / 27.7 | -0.179 | -0.179 | a-cd- | nein | BASIS | -0.108 |
| Null (Seed 11) | FT | 350 | -0.094 | -0.023 | -0.023 | 142/350 | +0.071 | -0.005 | 0.271 | 35.8 / 21.4 | -0.158 | -0.012 | a-cd- | nein | BASIS | -0.094 |
| Null (Seed 12) | TR | 383 | -0.106 | +0.012 | +0.012 | 77/383 | +0.118 | +0.032 | 0.136 | 46.9 / 8.8 | -0.152 | -0.055 | abcd- | nein | BASIS | -0.106 |
| Null (Seed 12) | FT | 383 | -0.115 | -0.014 | -0.014 | 15/383 | +0.101 | +0.003 | 0.765 | 51.3 / 6.2 | -0.154 | -0.019 | abcd- | nein | BASIS | -0.115 |
| Null (Seed 13) | TR | 329 | -0.052 | -0.052 | -0.052 | 329/329 | +0.000 | +0.000 | - | 41.3 / 41.3 | -0.123 | -0.123 | --c-- | nein | BASIS | -0.052 |
| Null (Seed 13) | FT | 329 | -0.056 | -0.056 | -0.056 | 329/329 | +0.000 | +0.000 | - | 42.3 / 42.3 | -0.125 | -0.125 | --c-- | nein | BASIS | -0.056 |
| Stufen-Edge (Seed 7) | TR | 364 | -0.209 | -0.209 | -0.131 | 271/364 | +0.078 | +0.029 | 0.117 | 76.1 / 58.6 | -0.268 | +0.010 | abcd- | nein | BASIS | -0.209 |
| Stufen-Edge (Seed 7) | FT | 364 | -0.210 | -0.210 | -0.131 | 271/364 | +0.079 | +0.029 | 0.117 | 76.6 / 58.7 | -0.266 | +0.008 | abcd- | nein | BASIS | -0.210 |
| Glatter Edge (Seed 8) | TR | 361 | -0.169 | +0.083 | +0.083 | 68/361 | +0.252 | +0.153 | 0.000 | 67.4 / 8.0 | -0.206 | -0.206 | abcde | **ja** | ADAPTIV | +0.083 |
| Glatter Edge (Seed 8) | FT | 361 | -0.161 | +0.067 | +0.067 | 66/361 | +0.228 | +0.134 | 0.001 | 68.0 / 9.6 | -0.196 | -0.196 | abcde | **ja** | ADAPTIV | +0.067 |
| Glatter Edge (Seed 7) | TR | 317 | -0.260 | -0.260 | -0.260 | 317/317 | +0.000 | +0.000 | - | 84.8 / 84.8 | -0.274 | -0.274 | --c-- | nein | BASIS | -0.260 |
| Glatter Edge (Seed 7) | FT | 317 | -0.246 | -0.246 | -0.246 | 317/317 | +0.000 | +0.000 | - | 79.6 / 79.6 | -0.258 | -0.258 | --c-- | nein | BASIS | -0.246 |

Die vollständigen Berichte liegen in `synthetic/<welt>/report.md`. Sie enthalten Kostensensitivität,
Bootstrap, Modell-Updates, ausgelassene Signale, reale Kontozahlen und den Abgleich mit dem
`summary.txt` des EA.

## Was das zeigt

1. **Keine Fehlalarme in Welten ohne Vorhersagbarkeit.** Keine der 6 Prüfungen in den Null-Welten
   meldet einen Vorteil. Das Gate im EA hat aber in 2 der 3 Null-Welten Modelle angenommen, die nur
   Zufall gelernt hatten. Die t-Werte stammen aus der Prüfung im EA gegenüber der Basis:
   * **Seed 11**, Mai 2023: t = 3,98 bei TR, 2,46 bei FT. Diese Modelle sind im ganzen
     Abschlusstest aktiv und scheitern dort an (b) und (e).
   * **Seed 12**: TR im Juli 2023 (t = 1,90). FT ebenfalls im Juli 2023 (t = 1,66) und erneut im
     Oktober 2024 (t = 1,78). Die im Abschlusstest aktiven Modelle (TR: Juli 2023, FT: Oktober 2024)
     erfüllen dort sogar (a)–(d), weil sie eine durch Kosten verlierende Basisstrategie meist
     auslassen. Erst Kriterium (e) entlarvt das: Sie sind nicht signifikant besser als Zufallsfilter,
     die gleich viele Signale nehmen (p = 0,136 bei TR, 0,765 bei FT; Schwelle 0,05).

   Das Gate im EA allein ist also **kein** Beweis für einen Vorteil. Dafür ist der Abschlussbericht
   da.
2. **Positivkontrolle bestanden.** In der Welt mit glattem, linear lernbarem Effekt (Seed 8)
   nimmt der EA im September 2023, vor dem Abschlusstest, ein Modell an. Im Abschlusstest wird
   die Basisstrategie damit von -0,17 auf +0,08 R je Signal (TR) bzw. von -0,16 auf +0,07 (FT)
   gehoben, der Drawdown fällt von 67 R auf 8 R. Alle fünf Kriterien sind erfüllt. Das Konto des
   Testers bestätigt das: +681,57 statt -1 231,94 USD bei 10 000 USD Start (TR).
3. **Nicht jeder echte Effekt wird gefunden.** Mit derselben Art Effekt, aber einem anderen
   Kursverlauf (Seed 7), wurde nie ein Modell angenommen. Alle Kandidaten scheitern an zu wenigen
   Trades im Prüfteil (`TRADES_CAND`, 8 von 8 Prüfungen in jedem Lauf). Rund 1 000 Beobachtungen
   (1 007) in 3,5 Jahren sind für dieses Lernziel wenig.
4. **UND-Regeln liegen dem linearen Modell schlecht.** In der Stufen-Welt nimmt ADAPTIV erst im August
   2025 ein Modell an und verbessert sich um +0,08 R je Signal. Das ist aber nicht besser als ein
   Zufallsfilter (p = 0,12) und bleibt im Minus.
5. **Kostenstress ändert kein Urteil.** Unter höheren Kosten lernt der EA auf ein anderes Ziel (netto R
   nach Kosten): in Seed 8 wurde dann kein Modell angenommen, in der Stufen-Welt eines. Diese Zeilen
   dienen nur der Information.
6. **Die Basisstrategie ist in allen künstlichen Welten nach Kosten verlustreich** (-0,05 bis
   -0,26 R je Signal). Das ist eine Eigenschaft der künstlichen Kurse und sagt nichts über echtes
   Gold.

**Folgerung:** Die Standardeinstellung bleibt `InpVariant = BASIS`. Lernen kann einen Vorteil
nachweisen, wenn es einen gibt, und meldet in Welten ohne Vorhersagbarkeit keinen. Ob es auf echtem
XAUUSD einen Vorteil gibt und ob die Strategie dort überhaupt profitabel ist, muss die Auswertung in
MetaTrader 5 mit echten Ticks zeigen (`tester/run_all_tests.ps1 -RunReport`).

Die Läufe wurden vor den letzten Korrekturen der Perioden-Referenz nach einem Terminalstart gemacht.
Diese Korrekturen greifen nur live beim ersten Tick nach einem Neustart. Zwei Kontrollläufe mit dem
korrigierten EA (Glatter Edge Seed 8 TR ADAPTIV, Null Seed 12 FT ADAPTIV) ergaben byte-gleiche
`observations.csv` und `executions.csv`.
