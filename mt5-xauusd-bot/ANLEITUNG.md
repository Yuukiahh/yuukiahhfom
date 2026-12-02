# XAU Adaptive Scalper – Anleitung (MetaTrader 5, XAUUSD)

> **Ehrlich vorweg:** Kein Bot macht „die ganze Zeit Profit“. Auch dieser nicht.
> Der Bot ist so gebaut, dass er **nur dann echtes Geld riskiert, wenn seine Strategie
> nach Kosten nachweisbar einen Vorteil hat**, und dass Verluste klein und begrenzt bleiben.
> Teste ihn zuerst mehrere Wochen auf deinem **Demo-Konto**.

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
4. **Freigabe:** Live handelt nur die beste Variante, die **mindestens 40 Schatten-Trades** hat
   **und** deren vorsichtige Schätzung über 0 liegt. Hat keine Variante einen Vorteil, handelt der Bot nicht mit vollem Risiko.
5. **Lernphase:** Solange noch keine Variante freigegeben ist, handelt der Bot die vielversprechendste Variante
   mit dem **Mindest-Lot (0,01)**. Das sind ca. 1–3 $ Risiko pro Trade. So siehst du sofort, dass er arbeitet,
   und er lernt, wie sich echte Ausführungen von Schatten-Trades unterscheiden.
6. **Sitzungs-Filter:** Der Bot lernt auch, zu welcher Tageszeit (Asien, London, New York …) eine Familie verliert,
   und sperrt diese Zeiten.
7. **Ausführungs-Abgleich:** Live-Trades werden mit den passenden Schatten-Trades verglichen.
   Ist die echte Ausführung schlechter (Slippage, Spread), wird das von allen Bewertungen abgezogen.
8. **Gedächtnis bleibt:** Alles Gelernte wird gespeichert (`Terminal\Common\Files\XAS_<Symbol>_<Magic>.bin`)
   und nach einem Neustart wieder geladen.
9. **Größere Sicherheit, größere Position:** Je sicherer der Vorteil statistisch ist, desto näher geht die Lotgröße
   an die vollen 0,5 % Risiko (mindestens 25 % davon).

### News-Straddle (Video-Modus, optional)

Ist `News-Straddle an` = true, legt der Bot vor wichtigen USD-Nachrichten (NFP, CPI, FOMC …) eine Buy-Stop- und eine Sell-Stop-Order.
Die Nachrichten kommen aus dem **MT5-Wirtschaftskalender**.
- Die Orders liegen 60 Sekunden vorher, 1,50 $ vom Kurs entfernt (mindestens 3× Spread).
- Stop-Loss 3 $, Take-Profit 8 $, Trailing ab 2 $ Gewinn.
- Risiko nur 0,25 % pro News-Trade.
- Wird eine Seite ausgelöst, wird die andere sofort gelöscht (OCO).
- Nicht ausgelöste Orders werden 90 Sekunden nach der Nachricht gelöscht.
- Wird eine Order mit viel Slippage ausgeführt, setzt der Bot den Stop sofort auf den geplanten Abstand zurück.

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

| Einstellung | **Sicher (Standard)** | **Demo aktiv** | **Video-Modus (nur Demo!)** |
|---|---|---|---|
| Risiko pro Trade in % | 0.5 | 0.5 | 0.5 |
| Live nur Strategien mit nachgewiesenem Vorteil | true | **false** | true |
| Während der Lernphase mit Mindest-Lot handeln | true | – | true |
| News-Straddle an | false | false | **true** |
| Risiko pro News-Trade in % | – | – | 0.25 |

- **Sicher:** Der Bot lernt erst, handelt in der Lernphase nur 0,01 Lot und erst mit nachgewiesenem Vorteil voll.
- **Demo aktiv:** Der Bot handelt sofort die aktuell beste Variante mit vollem Risiko, auch ohne Nachweis.
  Gut, um auf Demo schnell viel zu sehen. **Nicht für Echtgeld.**
- **Video-Modus:** zusätzlich der News-Straddle wie im Video, aber mit 0,25 % statt 5 % Risiko.

### Alle Eingaben erklärt

**Risiko-Management**
- *Risiko pro Trade in %* (0.5): so viel vom Kapital geht bei einem Stop-Loss verloren, inkl. Kommission. Bei 3000 $ sind das 15 $.
  **Nicht über 1 % stellen.**
- *Maximale Lotgröße* (0.30): harte Obergrenze.
- *Tagesverlust-Limit in %* (2): bei −2 % am Tag pausiert der Bot bis zum nächsten Tag und schließt offene Trades.
- *Tagesgewinn-Ziel in %* (0 = aus): optional nach X % Gewinn für heute aufhören.
- *Not-Stopp: Drawdown vom Höchststand in %* (10): fällt das Konto 10 % unter seinen Höchststand, stoppt der Bot komplett.
  Zum Weitermachen musst du *Not-Stopp beim Start zurücksetzen* = true setzen. Das ist bewusst so, damit du erst nachschaust, was los ist.
- *Max. Live-Trades pro Tag* (20), *Verluste in Folge bis zur Pause* (5), *Pause nach Verlustserie* (120 Min.).
  Nach 3 Verlusten in Folge halbiert der Bot automatisch das Risiko (**keine Martingale**, niemals).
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
  Ist das Limit erreicht, werden keine neuen Pending-Orders mehr gelegt. Schließen und Stop-Loss setzen gehen immer.
- *Magic Number*: nur ändern, wenn du den Bot auf mehreren Charts gleichzeitig laufen lässt (dann jeder Chart eine andere Zahl).

**Handelszeiten (GMT):** Standard 07–20 Uhr GMT (London + New York, wo Gold am liquidesten ist).
Freitag ab 19 Uhr GMT keine neuen Trades, ab 20 Uhr wird alles geschlossen (kein Wochenend-Risiko).
Um den Tageswechsel (17 Uhr New York) wird pausiert, weil die Spreads dort explodieren.

**News-Filter:** Standard: 15 Minuten vor und nach wichtigen USD-News nicht handeln (außer der News-Straddle).

**Lern-Engine:** *Min. Schatten-Trades* (40), *Vorsichts-Faktor* (0.75), *Halbwertszeit* (10 Tage).
Höherer Vorsichts-Faktor bedeutet weniger, aber besser abgesicherte Live-Trades.
*Gelerntes beim Start löschen* setzt alles zurück.

**Strategien:** Familien einzeln an/aus. *Multiplikator für alle Stops* (1.0) macht alle Abstände größer oder kleiner.

---

## 5. Das Info-Panel lesen

```
XAU Adaptive Scalper v1.10   [DEMO]  Hedging
Status : LERNPHASE: SQZ15 mit Mindest-Lot
Konto  : Equity 3012.40   Heute +12.40 (+0.41%)
Risiko : Mindest-Lot (Lernphase)   DD 0.0% (Stopp 10.0%)
Markt  : Spread 0.18 (Schnitt 0.17)  ATR(M1) 1.85  Trend AUF
Zeit   : GMT 13:42 (Server GMT+2)  NY-Open 12-15
Heute  : 4/20 Trades  37/1500 Anfragen
News   : 15:30 Nonfarm Payrolls (108m)
Straddle: aus  0 Trades  Netto +0.00
Live   : 4 Trades  3 Gew.  Netto +12.40  avg +0.31R
Kosten : Komm. 7.00/Lot (gemessen)  Ausfuehrung -0.04R
Strategie     n    E[R]   Score  Status
SQZ15         31  +0.06  -0.07  LIVE (Mindest-Lot)
...
```

- **n** = Anzahl Schatten-Trades. **E[R]** = vorsichtig geschätzter Durchschnitt pro Trade in R.
  **Score** = untere Sicherheitsgrenze. Erst Score > 0 (bei n ≥ 40) bedeutet „bereit“.
- Status-Wörter:
  - **lernt**: zu wenige Daten.
  - **kein Vorteil**: verliert nach Kosten, wird nicht gehandelt.
  - **bereit**: freigegeben.
  - **LIVE**: wird gerade gehandelt.
- „Wartet: …“ sagt dir genau, warum gerade nicht gehandelt wird (Spread, Uhrzeit, News, Limits …).

---

## 6. Vortraining im Strategietester (empfohlen)

Damit der Bot nicht wochenlang live lernen muss:

1. In MT5 **Strg+R** (Strategietester).
2. Experte: *XAU_AdaptiveScalper*, Symbol: dein XAUUSD, Zeitraum: z. B. **die letzten 1–3 Monate bis heute**.
3. Modell: **„Jeder Tick basierend auf echten Ticks“**. Andere Modelle sind für einen Scalper wertlos.
4. Eingaben: **Tester: Lerndatei laden+speichern = true**.
5. Start. Nach dem Test liegt das Gelernte in `Common\Files` und wird vom Live-Bot automatisch geladen
   (es wird beim Laden um höchstens 3 Tage „gealtert“).

**Hinweise:**
- Im Tester gibt es keinen Wirtschaftskalender. Der Bot nimmt dort vereinfacht jeden Donnerstag (Arbeitslosenzahlen)
  und den ersten Freitag im Monat (NFP) um 8:30 New York als News an.
- Im Tester werden Pending-Orders ohne Verzögerung ausgeführt. **Backtests sind immer zu optimistisch.**

---

## 7. Broker, Konto und Kosten

- **Konto-Typ:** Für Scalping einen **Raw/ECN-Account** nehmen (Spread Gold ca. 0,10–0,20 $ + ca. 7 $ Kommission pro Lot).
  Auf Standard-Konten (Spread 0,25–0,40 $) ist es für einen Scalper viel schwerer, nach Kosten zu verdienen.
  Der Bot merkt das selbst und gibt dann weniger oder keine Strategien frei.
- **Hebel:** In der EU ist Gold meist auf 1:20 begrenzt. Der Bot begrenzt die Margin pro Trade (Standard 30 % des Kapitals).
- **Hedging- oder Netting-Konto:** beides geht. Auf Netting-Konten bitte keine eigenen Gold-Trades parallel zum Bot.
- **Demo ≠ Echtgeld:** Demo-Konten füllen Orders meist besser als echte Konten.
  Ein Bot, der auf Demo knapp gewinnt, kann auf Echtgeld verlieren.

---

## 8. Dateien des Bots

Alle liegen in `…\Terminal\Common\Files\` (in MT5: Datei → Dateiordner öffnen → zwei Ebenen hoch → `Common\Files`):

- `XAS_<Symbol>_<Magic>.bin`: das Gelernte. Löschen = neu lernen.
- `XAS_trades_<Symbol>_<Magic>.csv`: Liste aller Live-Trades (mit Excel öffnen, Trennzeichen `;`).

Tagesstart-Kapital, Höchststand und Not-Stopp merkt sich MT5 unter *Extras → Globale Variablen* (Einträge `XAS_…`).

---

## 9. Häufige Fragen

**Der Bot handelt nicht.**
Schau ins Panel, Zeile „Status“. Häufig sind es: außerhalb der Handelszeit, Spread zu hoch, News-Pause,
Algo-Trading ist AUS, Echtgeld-Konto gesperrt. In der Lernphase dauert es etwas,
bis die ersten 10 Schatten-Trades einer Variante da sind.

**Er macht Verluste.**
Das ist normal und gehört dazu. Wichtig ist, dass Verluste klein bleiben (ca. 0,5 % pro Trade, max. 2 % pro Tag).
Bewerte den Bot frühestens nach **100+ Trades bzw. 4–8 Wochen**, nicht nach einem Tag.

**Kann ich das Risiko auf 5 % stellen wie im Video?**
Technisch maximal 5 %. Mit 5 % pro Trade reichen 10 Verlust-Trades für −40 %. Das kommt beim Scalping regelmäßig vor.
**Bitte nicht.**

**Fehler beim Kompilieren?**
Schick mir den Text aus dem Reiter „Fehler“ im MetaEditor (Zeilennummer + Meldung).

---

## 10. Risikohinweis

Trading mit Hebel kann zum Totalverlust führen.
Dieser Bot ist ein Werkzeug und keine Gewinngarantie, und vergangene Ergebnisse sagen nichts über die Zukunft.
Nutze ihn zuerst auf Demo und setze nur Geld ein, dessen Verlust du verkraften kannst.
