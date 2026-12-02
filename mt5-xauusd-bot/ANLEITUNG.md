# XAU Adaptive Scalper – Anleitung (MetaTrader 5, XAUUSD)

> **Ehrlich vorweg:** Kein Bot macht „die ganze Zeit Profit“. Auch dieser nicht.
> Ich habe alle Strategien des Bots auf **echten Gold-Kursdaten von 2024 bis 2026** nachgerechnet
> (Abschnitt 6). Ergebnis: **Nach Spread und Kommission hat keine davon Geld verdient.**
> Deshalb ist der Bot so eingestellt, dass er **nur dann live handelt, wenn eine Strategie
> nach Kosten nachweisbar einen Vorteil zeigt**. Bis dahin lernt er nur mit Schatten-Trades und riskiert nichts.
> Teste ihn ausschließlich auf deinem **Demo-Konto**.

---

## 1. Was in den Videos passiert (und was davon stimmt)

**Video 1 („the best Gold bot“):**
- Es ist ein **News-Straddle**: kurz vor einer US-Nachricht (15:30 Serverzeit = 8:30 New York)
  liegen eine Buy-Stop- und eine Sell-Stop-Order je ca. 1–2 $ über und unter dem Kurs.
  Die Nachricht schießt den Kurs in eine Richtung. Eine Order wird ausgelöst und ein Trailing-Stop zieht hinterher.
- Die Trades haben **1,43 Lot**. Ein Stop-Loss von 1,05 $ kostet damit **150 $**.
  Auf 3000 $ wären das **5 % Risiko pro Trade**. Drei Fehlschläge hintereinander kosten 15 % des Kontos.
- Alle Stop-Loss-Ausstiege im Video haben **null Slippage**, mitten in einer NFP-Veröffentlichung.
  Auf echten Konten springt der Spread in dieser Sekunde oft auf 1–4 $. Stop-Orders werden dann 1–3 $ schlechter ausgeführt.
  Das Video ist **Werbung**: Man sieht die guten Tage, nicht die schlechten.
- Rechnet man die Kontohistorie im Video nach, verdient der Bot im Schnitt nur ca. 0,06 $ pro Unze und Trade nach Kommission.
  Das ist weniger als ein Spread. Etwas mehr Spread oder Slippage, und es kippt ins Minus.

**Video 2:** Ein Scalper, der ständig kleine Trades mit Pending-Orders macht. Das ist dasselbe Prinzip ohne News.

**Was ich übernommen habe:** die Mechanik (Buy-Stop + Sell-Stop, Impuls-Einstiege, Trailing-Stop, News-Straddle).
**Was ich bewusst anders gemacht habe:**
- vernünftiges Risiko (0,5 % statt 5 %);
- Stops, die zur heutigen Gold-Volatilität passen (ATR-basiert statt fix 1,05 $);
- echte Kosten in jeder Rechnung;
- eine Lern-Engine, die schlechte Strategien automatisch aussortiert.

---

## 2. Wie der Bot funktioniert

### Drei Strategie-Familien, acht Varianten („Arme“)

| Familie | Varianten | Idee |
|---|---|---|
| **Squeeze-Straddle** | SQZ15, SQZ30T, SQZ10 | Der Kurs läuft in einer engen M1-Spanne. Buy-Stop über dem Hoch, Sell-Stop unter dem Tief. Der Ausbruch wird mitgenommen (wie im Video, nur ohne News). |
| **Tick-Impuls** | IMP20, IMP60, IMP30T | Der Kurs bewegt sich in Sekunden stark in eine Richtung. Der Bot steigt in Richtung des Impulses ein. |
| **Trend-Pullback** | PB-Q, PB-R | Trend auf M15 (EMA 50). Der Bot kauft den kurzen Rücksetzer auf M1 (RSI 7). |

Alle Abstände (Stop-Loss, Take-Profit, Trailing) richten sich nach der aktuellen **ATR (M1)**.
Wird Gold wilder, werden die Stops automatisch weiter und die Lotgröße kleiner.

### Die Lern-Engine („der Bot wird immer besser“)

1. **Schatten-Trades:** Alle 8 Varianten handeln ständig **virtuell** mit, ohne Geld.
   Jeder Schatten-Trade wird mit Spread, Kommission und Slippage verrechnet und in **R** gemessen
   (1 R = das, was bei einem Stop-Loss verloren geht).
2. **Statistik mit Gedächtnis:** Für jede Variante merkt sich der Bot den durchschnittlichen Netto-Gewinn.
   Neuere Trades zählen mehr. Nach `Halbwertszeit` Tagen (Standard 10) zählt ein Trade nur noch halb.
   So passt sich der Bot an, wenn sich der Markt ändert.
3. **Skeptische Bewertung:** Der Bot glaubt keiner Glückssträhne. Er rechnet mit einer **vorsichtigen Untergrenze**
   (Durchschnitt minus Unsicherheit) und startet mit der Annahme, dass eine Strategie leicht verliert.
4. **Freigabe:** Live handelt nur die beste Variante, die **mindestens 100 Schatten-Trades** hat (davon genug aus der
   jüngsten Zeit) **und** deren vorsichtige Schätzung über +0,02 R liegt. Hat keine Variante einen Vorteil,
   **handelt der Bot gar nicht live**. Er schaut dann nur zu und lernt weiter. Das ist Absicht und kein Fehler.
5. **Lernphase mit Mindest-Lot (optional, Standard: aus):** Wer auf Demo trotzdem echte Orders sehen will,
   stellt *Lernphase: mit Mindest-Lot live handeln* = true. Dann handelt der Bot die beste Variante,
   die **nicht schon nachweisbar verliert**, mit **0,01 Lot**, höchstens **3 Trades pro Tag**.
   Das kostet laut Backtest langsam Geld (Abschnitt 6), zeigt dir aber, wie echte Ausführungen aussehen.
6. **Sitzungs-Filter:** Der Bot lernt auch, zu welcher Tageszeit (Asien, London, New York …) eine Familie verliert,
   und sperrt diese Zeiten.
7. **Ausführungs-Abgleich:** Live-Trades werden mit den passenden Schatten-Trades verglichen.
   Ist die echte Ausführung schlechter (Slippage, Spread), wird das von allen Bewertungen abgezogen.
8. **Gedächtnis bleibt:** Alles Gelernte wird gespeichert (`Terminal\Common\Files\XAS_<Symbol>_<Magic>.bin`)
   und nach einem Neustart wieder geladen.
9. **Größere Sicherheit, größere Position:** Je sicherer der Vorteil statistisch ist, desto näher geht die Lotgröße
   an die vollen 0,5 % Risiko (mindestens 25 % davon).
10. **Flat vor News und Tageswechsel:** Offene Trades der Lern-Strategien werden 2 Minuten vor wichtigen USD-News
    und 5 Minuten vor dem Tageswechsel (17 Uhr New York) geschlossen. Die Schatten-Trades auch, damit beides vergleichbar bleibt.

### News-Straddle (Video-Modus, optional)

Ist `News-Straddle an` = true, legt der Bot vor wichtigen USD-Nachrichten (NFP, CPI, FOMC …) eine Buy-Stop- und eine Sell-Stop-Order.
Die Nachrichten kommen aus dem **MT5-Wirtschaftskalender**.
- Die Orders liegen 60 Sekunden vorher, 1,50 $ vom Kurs entfernt (mindestens 3× Spread).
- Stop-Loss 3 $, Take-Profit 8 $, Trailing ab 2 $ Gewinn.
- Risiko nur 0,25 % pro News-Trade.
- Wird eine Seite ausgelöst, wird die andere sofort gelöscht (OCO).
- Nicht ausgelöste Orders werden 90 Sekunden nach der Nachricht gelöscht.
- Wird eine Order mit viel Slippage ausgeführt, setzt der Bot den Stop sofort auf den geplanten Abstand zurück.
- Nimmt der Broker nur eine der beiden Orders an, wird auch diese gelöscht (sonst wäre es eine einseitige Wette).

**Wichtig:** News-Trading ist das riskanteste am ganzen Bot. Auf echten Konten sind Spread-Sprünge und Slippage oft größer
als der ganze geplante Gewinn. Nur auf Demo testen.

---

## 3. Installation (Schritt für Schritt)

1. **MetaTrader 5** öffnen und mit deinem **Demo-Konto** einloggen.
2. Menü **Datei → Dateiordner öffnen**. Dort in den Ordner **`MQL5` → `Experts`** gehen.
3. Die Datei **`XAU_AdaptiveScalper.mq5`** in diesen Ordner kopieren.
4. In MT5 **F4** drücken (öffnet den **MetaEditor**). Links im Navigator unter *Experts* die Datei doppelklicken.
5. **F7** drücken (Kompilieren). Unten muss stehen: **`0 errors`**. Warnungen sind ok.
   Falls Fehler kommen: schick mir die Fehlermeldungen (Zeilennummer + Text), dann korrigiere ich das.
6. Zurück in MT5: im **Navigator** (Strg+N) unter *Expert Advisors* rechts-klicken → **Aktualisieren**.
7. Einen **XAUUSD-Chart** öffnen (bei manchen Brokern heißt er `XAUUSD.p`, `XAUUSDm`, `GOLD` …).
   Zeitrahmen **M1** (der Bot rechnet intern trotzdem selbst mit M1/M15).
8. Den EA **„XAU_AdaptiveScalper“** auf den Chart ziehen.
   - Reiter **Allgemein**: Häkchen bei **„Algo Trading erlauben“**.
   - Reiter **Eingaben**: Einstellungen anpassen (siehe unten) → **OK**.
9. Oben in der Symbolleiste den Knopf **„Algo Trading“** einschalten (muss grün sein).
10. Oben links im Chart erscheint das **Info-Panel**. Im Reiter **Experten** (unten im Terminal) stehen die Meldungen des Bots.

**Wichtig:** Der Bot läuft nur, solange MT5 offen ist und der PC nicht schläft. Für Dauerbetrieb einen **VPS** nutzen
(z. B. den in MT5 eingebauten: Rechtsklick auf das Konto im Navigator → „Virtuellen Server registrieren“).

---

## 4. Die wichtigsten Einstellungen

### Empfohlene Profile

| Einstellung | **Sicher (Standard)** | **Lernphase sichtbar** (Demo) | **Video-Modus** (Demo) | **Ohne Sperre** (Demo-Experiment) |
|---|---|---|---|---|
| Risiko pro Trade in % | 0.5 | 0.5 | 0.5 | 0.5 |
| Live nur Strategien mit nachgewiesenem Vorteil | true | true | true | **false** |
| Lernphase: mit Mindest-Lot live handeln | false | **true** | false | – |
| Lernphase: max. Mindest-Lot-Trades pro Tag | – | 3 | – | – |
| News-Straddle an | false | false | **true** | false |
| Risiko pro News-Trade in % | – | – | 0.25 | – |

Was du laut Backtest (2024–2026, Abschnitt 6) erwarten kannst:
- **Sicher:** Der Bot handelt fast nie live, solange keine Strategie einen Vorteil zeigt. Im Backtest blieb das Konto
  fast unverändert (0 bis −0,4 % in knapp 3 Jahren). Du siehst im Panel, wie er lernt.
- **Lernphase sichtbar:** Du siehst echte 0,01-Lot-Trades. Im Backtest (ohne Tageslimit) kostete das 3–8 % pro Jahr.
  Mit max. 3 Trades pro Tag weniger, aber es bleibt ein Verlust.
- **Video-Modus:** zusätzlich der News-Straddle wie im Video, aber mit 0,25 % statt 5 % Risiko.
  Der News-Straddle ist **nicht** backtestbar (es fehlen echte Tick- und Slippage-Daten aus News-Sekunden).
- **Ohne Sperre:** Der Bot handelt die gerade beste Strategie mit vollem Risiko, auch ohne Nachweis.
  Im Backtest: −19 bis −28 %, der 10-%-Not-Stopp kam nach 3–11 Monaten. **Nur als Experiment auf Demo.**

### Fertige Profil-Dateien für das Demo-Konto

Damit der Bot auf dem Demo-Konto sofort sichtbar handelt, gibt es zwei fertige Dateien:
- **`Demo_Lernphase.set`** (empfohlen): Mindest-Lot-Trades (0,01) mit der vielversprechendsten Strategie, bis zu 10 pro Tag,
  plus News-Straddle. Spread-Grenze 1,00 $. Erste Trades nach ca. 10 Schatten-Trades einer Strategie (meist am ersten Handelstag).
- **`Demo_Immer_Handeln.set`** (Experiment): ohne Lern-Sperre, Risiko 0,25 % pro Trade, plus News-Straddle.
  Handelt am meisten, verliert laut Backtest aber auch am meisten (mit 0,5 % Risiko waren es −19 bis −28 %).

**Laden:** EA auf den Chart ziehen → Reiter **Eingaben** → Knopf **Laden** → Datei wählen → **OK**.
Die Dateien vorher in den Ordner `MQL5\Presets` kopieren (Datei → Dateiordner öffnen), dann findet MT5 sie direkt.

### Alle Eingaben erklärt

**Risiko-Management**
- *Risiko pro Trade in %* (0.5): so viel vom Kapital geht bei einem Stop-Loss verloren, inkl. Kommission. Bei 3000 $ sind das 15 $.
  **Nicht über 1 % stellen.**
- *Maximale Lotgröße* (0.30): harte Obergrenze.
- *Tagesverlust-Limit in %* (2): bei −2 % am Tag pausiert der Bot bis zum nächsten Tag und schließt offene Trades.
- *Tagesgewinn-Ziel in %* (0 = aus): optional nach X % Gewinn für heute aufhören.
- *Not-Stopp: Drawdown vom Höchststand in %* (10): fällt das Konto 10 % unter seinen Höchststand, stoppt der Bot komplett.
  Zum Weitermachen musst du *Not-Stopp beim Start zurücksetzen* = true setzen. Das ist bewusst so, damit du erst nachschaust, was los ist.
  Das Zurücksetzen wirkt **einmal**. Stell die Einstellung danach wieder auf false.
- *Max. Live-Trades pro Tag* (20), *Verluste in Folge bis zur Pause* (5), *Pause nach Verlustserie* (120 Min.).
  Nach 3 Verlusten in Folge halbiert der Bot automatisch das Risiko bis zum nächsten Tag (**keine Martingale**, niemals).
  Verlustserie und Pause bleiben auch nach einem Neustart von MT5 erhalten.
- *Risiko im Drawdown automatisch senken* (true): je tiefer das Konto unter dem Höchststand ist, desto kleiner die Lots.
- *Kommission/Lot hin+zurück* (−1 = automatisch): der Bot misst die echte Kommission deines Kontos selbst.
  Bis dahin rechnet er mit 7 $ pro Lot.
- *Max. Margin pro Trade in %* (30): wichtig bei kleinem Hebel (in der EU oft 1:20 auf Gold).
- *Auf Echtgeld-Konto handeln erlauben* (**false**): auf einem Echtgeld-Konto lernt der Bot nur und handelt nicht,
  bis du das bewusst auf true stellst.

**Ausführung & Kosten**
- *Max. Spread in USD* (0.60), *als Anteil vom Stop* (0.25), *als Vielfaches vom Durchschnitt* (2.5):
  bei zu großem Spread wird nicht eingestiegen.
- *Minimaler Stop-Loss-Abstand* (0.80 $).
- *Max. Order-Anfragen pro Tag* (1500): Broker sperren Konten, die zu viele Anfragen schicken („Hyperaktivität“, oft ab 2000/Tag).
  Ist das Limit erreicht, werden keine neuen Trades mehr eröffnet und wartende Pending-Orders gelöscht.
  Schließen und Stop-Loss setzen gehen immer. Ist *Algo Trading* aus, schickt der Bot gar keine Anfragen.
- *Magic Number*: nur ändern, wenn du den Bot auf mehreren Charts gleichzeitig laufen lässt (dann jeder Chart eine andere Zahl).

**Handelszeiten (GMT):** Standard 07–20 Uhr GMT (London + New York, wo Gold am liquidesten ist).
Freitag ab 19 Uhr GMT keine neuen Trades, ab 20 Uhr wird alles geschlossen (kein Wochenend-Risiko).
Um den Tageswechsel (17 Uhr New York) wird pausiert, weil die Spreads dort explodieren.

**News-Filter:** Standard: 15 Minuten vor und nach wichtigen USD-News nicht handeln (außer der News-Straddle).

**Lern-Engine:** *Min. Schatten-Trades* (100), *Min. Vorteil* (0.02 R), *Vorsichts-Faktor* (1.5), *Halbwertszeit* (10 Tage).
Zusätzlich müssen genug Trades aus den letzten Wochen stammen (bei 10 Tagen Halbwertszeit 17 „aktuelle“ Trades, das schafft eine Strategie mit etwa 2 Trades pro Werktag).
Höherer Vorsichts-Faktor bedeutet weniger, aber besser abgesicherte Live-Trades. Die strengen Werte sind Absicht:
Der Bot prüft 8 Strategien gleichzeitig und immer wieder. Mit lockeren Werten gibt er sonst irgendwann
eine Strategie frei, die nur Glück hatte.
*Lernphase: mit Mindest-Lot live handeln* (false) und *max. Mindest-Lot-Trades pro Tag* (3): siehe Profile oben.
*Gelerntes beim Start löschen* setzt alles zurück.

**Strategien:** Familien einzeln an/aus. *Multiplikator für alle Stops* (2.0) macht alle Abstände größer oder kleiner.
Größere Stops bedeuten: Spread und Kommission sind ein kleinerer Teil vom Risiko. Im Backtest hat 2.0 den Verlust pro Trade
etwa halbiert (aber nicht ins Plus gedreht).

---

## 5. Das Info-Panel lesen

```
XAU Adaptive Scalper v1.21   [DEMO]  Hedging
Status : LERNT (64/100, aktuell 12/17) - kein Live-Handel
Konto  : Equity 3000.00   Heute +0.00 (+0.00%)
Risiko : 0.50%/Trade x1.00   DD 0.0% (Stopp 10.0%)
Markt  : Spread 0.18 (Schnitt 0.17)  ATR(M1) 1.85  Trend AUF
Zeit   : GMT 13:42 (Server GMT+2)  NY-Open 12-15
Heute  : 0/20 Trades  0/1500 Anfragen
News   : 15:30 Nonfarm Payrolls (108m)
Straddle: aus  0 Trades  Netto +0.00
Live   : 0 Trades  0 Gew.  Netto +0.00  avg +0.00R
Kosten : Komm. 7.00/Lot (Annahme)  Ausfuehrung -0.00R
Strategie     n    E[R]   Score  Status
SQZ15         41  -0.14  -0.31  lernt
PB-R          64  -0.08  -0.25  lernt
...
```

- **n** = Anzahl Schatten-Trades. **E[R]** = vorsichtig geschätzter Durchschnitt pro Trade in R.
  **Score** = untere Sicherheitsgrenze. Erst Score ≥ +0,02 (bei n ≥ 100) bedeutet „bereit“.
- **aktuell 12/17**: Neuere Trades zählen mehr (Halbwertszeit). Für eine Freigabe müssen genug Trades
  aus den letzten Wochen da sein, nicht nur alte. Beide Zahlen müssen bei derselben Strategie erreicht sein.
- **KEIN VORTEIL nach Kosten - beobachtet nur**: Es gibt genug Daten, aber keine Strategie lohnt sich gerade.
  Das ist laut Backtest der häufigste Zustand.
- **BEREIT - aber Sitzung gesperrt**: Eine Strategie hat einen Vorteil, darf aber zu dieser Uhrzeit nicht handeln
  (Sitzungsfilter). Sie wird live gehandelt, sobald ihre Sitzung beginnt.
- Status-Wörter:
  - **lernt**: zu wenige Daten.
  - **kein Vorteil**: verliert nach Kosten, wird nicht gehandelt.
  - **bereit**: freigegeben.
  - **LIVE**: wird gerade gehandelt.
- „Wartet: …“ sagt dir genau, warum gerade nicht gehandelt wird (Spread, Uhrzeit, News, Limits …).

---

## 6. Was der Backtest gezeigt hat (ehrlich)

Ich habe die Regeln des Bots in Python nachgebaut und auf **echten Gold-Kursdaten** laufen lassen:
993.148 M1-Kerzen mit Bid und Ask von Dukascopy, **01.01.2024 bis 19.10.2026**.
Gerechnet wurde mit drei Kosten-Szenarien (Raw/ECN-Konto, Standard-Konto, Dukascopy-Spreads),
jeweils mit 7 $ Kommission pro Lot und 0,05 $ Slippage.

**Ergebnisse:**
- **Keine der 8 Strategien hat nach Kosten Geld verdient.** Nicht in 2024, nicht in 2025, nicht in 2026,
  in keinem Kosten-Szenario. Der Durchschnitt pro Trade lag zwischen −0,07 R und −0,66 R.
- **Auch vor Kosten gibt es keinen messbaren Vorteil.** Zur Kontrolle lief derselbe Test auf einem
  Zufallskurs mit gleicher Volatilität. Die Ergebnisse waren fast gleich. Die Einstiege sind also nicht besser als Zufall,
  und Spread + Kommission (0,1–0,5 R pro Trade) machen daraus einen Verlust.
- **Die Lern-Sperre schützt das Konto.** Sie hat in fast 3 Jahren praktisch keine Strategie freigegeben.
  Ohne Lernphase-Trades blieb das Konto fast unverändert (0 bis −0,4 %).
- **Ohne Sperre** (jede Strategie sofort live): −19 bis −28 %, der 10-%-Not-Stopp kam nach 3–11 Monaten.
- **Größere Stops** (Multiplikator 2.0) halbieren den Verlust pro Trade, weil die Kosten einen kleineren Anteil haben.
  Ins Plus dreht das nichts. Deshalb steht der Multiplikator jetzt auf 2.0.

**Grenzen des Tests:** M1-Kerzen statt Ticks (die Tick-Impuls-Strategien sind nur angenähert);
der Datenfeed ist nicht dein Broker; News-Straddle nicht getestet. Gold war 2024–2026 ein starker Bullenmarkt
(2000 → 5600 $). Echte Konten haben eher mehr Kosten als im Test (Slippage, Spread-Sprünge).

**Zusätzliche Suche nach einer besseren Strategie:** Danach habe ich **85 weitere Strategie-Varianten** getestet
(Trendfolge auf H1, Uhrzeit- und Sitzungsregeln wie Asien-Range-Ausbruch, Mean-Reversion).
Die Regeln wurden vorher festgelegt, auf 2024–2025 entwickelt, einmal auf 2026 geprüft und dann von einem
unabhängigen Prüfer nachgebaut und auf **ungesehenen Daten von 2019–2023** (1,77 Mio. M1-Kerzen) getestet.
- **Mean-Reversion und Uhrzeit-Regeln:** Keine übersteht die Kosten.
- **Am nächsten kam ein H1-Trendfolge-Ausbruch** (Donchian-Kanal, Stops 16–65 $). 2024–2026 lag er im Plus
  (+0,1 bis +0,18 R pro Trade), 2019–2023 aber nur bei ±0 (−0,001 bzw. +0,01 R), mit Standard-Spread im Minus,
  bei Drawdowns von 54–80 R. Der Gewinn kam aus dem starken Gold-Trend 2024–2026, nicht aus einem dauerhaften Vorteil.
- **Ergebnis: Keine Strategie hat den Test auf ungesehenen Daten bestanden.** Deshalb habe ich keine davon in den Bot eingebaut.
  Bei 3000 $ wäre außerdem schon 0,01 Lot bei so weiten Stops oft mehr als 0,5 % Risiko.

**Was das für dich heißt:** Erwarte **keinen** Dauerprofit. Mit den Standard-Einstellungen beobachtet der Bot,
lernt mit Schatten-Trades und handelt erst, wenn sich eine Strategie auf deinem Konto nachweislich lohnt.
Wenn sich der Markt ändert und eine Strategie wirklich einen Vorteil bekommt, merkt der Bot das und gibt sie frei.
Das ist mit „der Bot wird immer besser“ realistisch gemeint.

---

## 7. Vortraining im Strategietester (optional)

Damit der Bot nicht wochenlang live lernen muss:

1. In MT5 **Strg+R** (Strategietester).
2. Experte: *XAU_AdaptiveScalper*, Symbol: dein XAUUSD, Zeitraum: z. B. **die letzten 1–3 Monate bis heute**.
3. Modell: **„Jeder Tick basierend auf echten Ticks“**. Andere Modelle sind für einen Scalper wertlos.
4. Eingaben: **Tester: Lerndatei laden+speichern = true**.
5. Start. Nach dem Test liegt das Gelernte in `Common\Files` und wird vom Live-Bot automatisch geladen
   (es wird beim Laden um höchstens 3 Tage „gealtert“). Die gemessene Ausführungsqualität und Kommission
   werden aus dem Tester nicht übernommen, die misst der Bot live selbst.
6. Ein Test, der **vor** dem Zeitraum einer vorhandenen Lerndatei beginnt, benutzt diese Datei nicht
   (sonst wüsste der Bot im Test schon, was „in der Zukunft“ passiert). Die Datei wird dann am Ende des Tests
   auch **nicht überschrieben**, das Ergebnis dieses Tests geht verloren (das Journal sagt es dir).
   Für ein neues Vortraining über denselben Zeitraum (z. B. nach einem Lauf mit dem falschen Modell)
   **„Gelerntes beim Start löschen“ = true** setzen oder die Datei `XAS_<Symbol>_<Magic>.bin` in `Common\Files` löschen.

**Hinweise:**
- Im Tester gibt es keinen Wirtschaftskalender. Der Bot nimmt dort vereinfacht jeden Donnerstag (Arbeitslosenzahlen)
  und den ersten Freitag im Monat (NFP) um 8:30 New York als News an.
- Im Tester werden Pending-Orders ohne Verzögerung ausgeführt. **Backtests sind immer zu optimistisch.**

---

## 8. Broker, Konto und Kosten

- **Konto-Typ:** Für Scalping einen **Raw/ECN-Account** nehmen (Spread Gold ca. 0,10–0,20 $ + ca. 7 $ Kommission pro Lot).
  Auf Standard-Konten (Spread 0,25–0,40 $) ist es für einen Scalper viel schwerer, nach Kosten zu verdienen.
  Der Bot merkt das selbst und gibt dann weniger oder keine Strategien frei.
- **Hebel:** In der EU ist Gold meist auf 1:20 begrenzt. Der Bot begrenzt die Margin pro Trade (Standard 30 % des Kapitals).
- **Hedging- oder Netting-Konto:** beides geht. Auf Netting-Konten bitte keine eigenen Gold-Trades parallel zum Bot.
- **Demo ≠ Echtgeld:** Demo-Konten füllen Orders meist besser als echte Konten.
  Ein Bot, der auf Demo knapp gewinnt, kann auf Echtgeld verlieren.

---

## 9. Dateien des Bots

Alle liegen in `…\Terminal\Common\Files\` (in MT5: Datei → Dateiordner öffnen → zwei Ebenen hoch → `Common\Files`):

- `XAS_<Symbol>_<Magic>.bin`: das Gelernte. Löschen = neu lernen.
- `XAS_trades_<Symbol>_<Magic>.csv`: Liste aller Live-Trades (mit Excel öffnen, Trennzeichen `;`).

Tagesstart-Kapital, Höchststand und Not-Stopp merkt sich MT5 unter *Extras → Globale Variablen* (Einträge `XAS_…`).

---

## 10. Häufige Fragen

**Der Bot handelt nicht.**
Mit den Standard-Einstellungen ist das **der Normalfall**: Er handelt erst live, wenn eine Strategie nach mindestens
100 Schatten-Trades nach Kosten einen Vorteil zeigt (siehe Abschnitt 6). Im Panel siehst du, wie weit er ist.
Andere Gründe stehen in der Zeile „Status“: außerhalb der Handelszeit, Spread zu hoch, News-Pause,
Algo-Trading ist AUS, Echtgeld-Konto gesperrt. Wer auf Demo trotzdem Trades sehen will: Profil „Lernphase sichtbar“.

**Er macht Verluste.**
Einzelne Verluste gehören dazu. Wichtig ist, dass sie klein bleiben (ca. 0,5 % pro Trade, max. 2 % pro Tag).
Bewerte den Bot frühestens nach **100+ Trades bzw. 4–8 Wochen**, nicht nach einem Tag.
Verliert er über so viele Trades weiter, bestätigt das den Backtest: Dann bitte nicht auf Echtgeld wechseln.

**Kann ich den Bot auf meinem Echtgeld-Konto laufen lassen?**
Ich rate davon ab. Der Backtest hat keine profitable Strategie gefunden.
Ohne *Auf Echtgeld-Konto handeln erlauben* = true handelt der Bot dort ohnehin nicht.

**Kann ich das Risiko auf 5 % stellen wie im Video?**
Technisch maximal 5 %. Mit 5 % pro Trade reichen 10 Verlust-Trades für −40 %. Das kommt beim Scalping regelmäßig vor.
**Bitte nicht.**

**Fehler beim Kompilieren?**
Schick mir den Text aus dem Reiter „Fehler“ im MetaEditor (Zeilennummer + Meldung).

---

## 11. Risikohinweis

Trading mit Hebel kann zum Totalverlust führen.
Dieser Bot ist ein Werkzeug und keine Gewinngarantie, und vergangene Ergebnisse sagen nichts über die Zukunft.
Nutze ihn zuerst auf Demo und setze nur Geld ein, dessen Verlust du verkraften kannst.
