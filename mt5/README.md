# GoldStraddleScalper – MT5-Bot (Nachbau aus den Videos)

Ein Expert Advisor (EA) für MetaTrader 5, der das Verhalten des Bots aus den beiden
Bildschirmaufnahmen nachbildet: **Buy-Stop + Sell-Stop um den Kurs, enger Stop-Loss,
Trailing-Stop, sofort neues Paar** – auf XAUUSD im M1-Chart.

| Datei | Zweck |
|---|---|
| `GoldStraddleScalper.mq5` | der Bot (Quelltext) |
| `presets/GSS_Video_1zu1.set` | Einstellungen exakt wie im Video |
| `presets/GSS_Vorsichtig.set` | gleiche Strategie mit eingeschalteten Schutzgrenzen |
| `tests/` | Simulator und automatische Tests (nur für Entwickler) |

---

## 1. Was in den Videos gemessen wurde

Beide Videos wurden Bild für Bild ausgewertet (1.573 Einzelbilder, Preise per Texterkennung
aus den Order-Etiketten und der Preisachse gelesen). Ergebnis:

| Merkmal | Messwert | Einstellung im EA |
|---|---|---|
| Symbol / Chart | XAUUSD-ECN, M1, 2 Nachkommastellen | auf jeden Gold-Chart ziehen |
| Lot | 0.10 fest | `InpLots = 0.10` |
| Buy-Stop | Ask + 0.60 | `InpEntryDistance = 0.60` |
| Sell-Stop | Bid − 0.60 | `InpEntryDistance = 0.60` |
| Stop-Loss | genau 1.00 vom Einstieg (= −10 USD bei 0.10 Lot) | `InpStopLoss = 1.00` |
| Take-Profit | keiner | `InpTakeProfit = 0` |
| Gegenorder | wird gelöscht, sobald eine Seite ausgelöst wurde | fest eingebaut |
| Trailing-Start | sobald der Gewinn größer als 0.50 ist | `InpTrailStart = 0.50` |
| Trailing-Abstand | Stop-Loss = Kurs − 0.50 (Buy) bzw. Kurs + 0.50 (Sell) | `InpTrailDistance = 0.50` |
| Trailing-Schritt | jede Verbesserung, auch 0.01 | `InpTrailStep = 0.01` |
| Nach dem Schließen | sofort neues Paar am aktuellen Kurs | fest eingebaut |
| Pending-Orders | bleiben stehen, werden nicht nachgezogen | fest eingebaut |

Beispiele aus den Videos, die der EA genauso rechnet:

- Kurs 3773.03 / 3772.93 (Ask/Bid) → Buy-Stop 3773.63, Sell-Stop 3772.33, Stop-Loss 3772.63 bzw. 3773.33
- Buy bei 3579.67, Kurs steigt auf 3580.37 → Stop-Loss 3579.87; höchster Kurs 3580.76 → Ausstieg bei 3580.26
- Sell bei 3772.03 läuft dagegen → Stop-Loss 3773.03 → −10 USD, danach sofort neues Paar

**Was sich nicht messen lässt:** Der Name des Original-Bots, sein Quelltext und eventuelle
versteckte Filter (Uhrzeiten, News, Spread). Die Videos zeigen zusammen nur rund 50 Sekunden
Handel in ruhigem Markt. Der Nachbau ist deshalb 1:1 bei allem, was sichtbar ist; was nicht
sichtbar ist, wurde als abschaltbarer Schutzfilter ergänzt (Abschnitt 4).

---

## 2. Installation

Ein EA läuft **nur im MetaTrader 5 für Windows/Mac (Desktop)**. Die Handy-App kann keine
Bots ausführen – sie zeigt nur an, was der Bot auf dem PC oder VPS macht (genau das sieht
man in den Videos). Der PC bzw. VPS muss durchgehend laufen.

1. MetaTrader 5 am PC öffnen → Menü **Datei → Dateiordner öffnen**.
2. Ordner `MQL5/Experts` öffnen und `GoldStraddleScalper.mq5` hineinkopieren.
3. In MT5 **F4** drücken (MetaEditor), die Datei öffnen und **F7** (Kompilieren) drücken.
   Unten muss „0 errors“ stehen. Warnungen (gelb) sind unkritisch. Sollte dort doch ein Fehler
   stehen: Zeilennummer und Meldung kopieren – der Code wurde ohne MetaEditor geprüft
   (siehe Abschnitt 9), dieser Schritt ist also der erste echte Kompilierlauf.
4. Zurück in MT5: XAUUSD-Chart öffnen, Zeitrahmen **M1**.
5. Im Navigator unter „Expert Advisors“ den EA auf den Chart ziehen.
6. Reiter **Allgemein**: „Algo-Trading erlauben“ anhaken.
   Reiter **Eingaben**: Werte prüfen oder über **Laden** ein Preset aus `presets/` wählen.
7. Oben in der Werkzeugleiste **Algo-Trading** einschalten (Symbol wird grün).
8. Oben links im Chart erscheint die Statuszeile, im Chart die beiden Stop-Orders.

**Zuerst auf einem Demokonto testen.** Mindestens ein paar Tage laufen lassen und das
Ergebnis inklusive Kommission ansehen, bevor echtes Geld eingesetzt wird.

Nur **eine** Instanz pro Konto und Symbol laufen lassen (nicht gleichzeitig am PC und am VPS) –
sonst liegen doppelte Orders im Markt. Für einen zweiten Chart eine andere `InpMagic` wählen.

---

## 3. Ablauf des Bots

1. **Kein Trade offen:** Der EA setzt ein Paar – Buy-Stop über dem Kurs, Sell-Stop darunter,
   jeweils mit Stop-Loss. Das Paar bleibt unverändert liegen, bis der Kurs eine Seite erreicht.
2. **Eine Seite wird ausgelöst:** Die andere Order wird sofort gelöscht.
3. **Trade läuft:** Sobald der Gewinn größer als 0.50 ist, wird der Stop-Loss bei jedem neuen
   Hoch (Buy) bzw. Tief (Sell) nachgezogen und liegt immer 0.50 hinter dem Kurs. Der Stop-Loss
   wird nie wieder verschlechtert.
4. **Trade wird geschlossen** (durch den Stop-Loss): sofort neues Paar am aktuellen Kurs.

Der Stop-Loss liegt immer beim Broker (serverseitig). Fällt PC, VPS oder Internet aus, bleibt
er aktiv – nur das Nachziehen pausiert, bis der EA wieder läuft. Nach einem Neustart übernimmt
der EA seine offenen Orders und Positionen automatisch (Erkennung über `InpMagic` + Symbol).

---

## 4. Einstellungen

Alle Abstände sind **Preise**, keine Punkte: `0.60` bedeutet 60 Cent im Goldpreis. Das gilt
unabhängig davon, ob der Broker Gold mit 2 oder 3 Nachkommastellen anzeigt.

### Strategie
| Eingabe | Standard | Bedeutung |
|---|---|---|
| `InpEntryDistance` | 0.60 | Abstand der beiden Stop-Orders zum Kurs |
| `InpStopLoss` | 1.00 | Stop-Loss ab Einstieg |
| `InpTakeProfit` | 0 | Take-Profit ab Einstieg (0 = aus) |
| `InpTrailStart` | 0.50 | Trailing beginnt, wenn der Gewinn größer ist |
| `InpTrailDistance` | 0.50 | Abstand des Stop-Loss hinter dem Kurs |
| `InpTrailStep` | 0.01 | kleinste Verbesserung, für die der Stop-Loss geändert wird |
| `InpTrailMinIntervalMs` | 0 | Mindestpause zwischen zwei Änderungen (0 = jeder Tick, wie im Video) |

### Lot
| Eingabe | Standard | Bedeutung |
|---|---|---|
| `InpLotMode` | Fester Lot | oder „Risiko in %“ |
| `InpLots` | 0.10 | fester Lot |
| `InpRiskPercent` | 1.0 | im Risiko-Modus: Verlust pro Stop-Loss in % vom Kontostand |

### Schutzfilter
| Eingabe | Standard | Bedeutung |
|---|---|---|
| `InpMaxSpread` | 0.30 | bei größerem Spread keine neuen Orders (0 = aus) |
| `InpCancelOnSpread` | ja | Stop-Orders löschen, solange der Spread zu hoch ist |
| `InpNoTradeBeforeEndMin` | 10 | keine Orders X Minuten vor Handelsschluss |
| `InpNoTradeAfterStartMin` | 10 | keine Orders X Minuten nach Handelsstart |
| `InpClosePosBeforeEndMin` | 2 | offene Position X Minuten vor Handelsschluss schließen |
| `InpUseTimeWindow`, `InpTimeStart`, `InpTimeEnd` | aus | nur in diesem Zeitfenster handeln (Serverzeit) |
| `InpMaxTickAgeSec` | 60 | keine Orders, wenn seit X Sekunden kein Kurs kam |

Die Standardwerte greifen im normalen Markt nicht ein (Spread im Video: 0.10–0.11) und ändern
das Verhalten gegenüber dem Video nicht. Sie verhindern, dass das Paar in die tägliche
Handelspause, ins Wochenende oder in eine Spread-Spitze gelegt wird. Wer wirklich gar keinen
Filter will, setzt die Werte auf 0.

### Risiko-Limits (alle standardmäßig aus)
| Eingabe | Bedeutung |
|---|---|
| `InpDailyLossLimit` | ab diesem Tagesverlust (Kontowährung) keine neuen Orders |
| `InpDailyProfitTarget` | ab diesem Tagesgewinn keine neuen Orders |
| `InpMaxTradesPerDay` | maximale Anzahl Trades pro Tag |
| `InpMaxConsecLosses`, `InpCooldownMinutes` | Pause nach X Verlusten in Folge |
| `InpMinEquity` | kein Handel unter diesem Equity |
| `InpMaxRequestsPerDay` | maximale Zahl an Server-Anfragen pro Tag |

„Tag“ ist der Kalendertag in Serverzeit. Eine bereits offene Position wird von diesen Limits
nicht geschlossen – sie läuft mit Stop-Loss und Trailing zu Ende.

### News-Pause
`InpUseNewsFilter` pausiert rund um wichtige USD-Termine aus dem MT5-Wirtschaftskalender
(`InpNewsMinutesBefore` / `InpNewsMinutesAfter`). Die Stop-Orders werden vor dem Termin
gelöscht. Funktioniert nur live, **nicht im Strategietester** (dort gibt es keinen Kalender).

### Technik
| Eingabe | Standard | Bedeutung |
|---|---|---|
| `InpMagic` | 20261207 | Kennnummer der Orders dieses EA |
| `InpComment` | GSS | Order-Kommentar |
| `InpSlippagePoints` | 30 | maximale Abweichung, wenn der EA selbst am Markt schließt |
| `InpDeletePendingsOnRemove` | ja | Stop-Orders löschen, wenn der EA vom Chart entfernt wird |
| `InpShowPanel` | ja | Statuszeile im Chart |
| `InpVerboseLog` | nein | ausführliches Log im Reiter „Experten“ |

---

## 5. Voraussetzungen beim Broker

- **Mindestabstand (Stops Level):** Rechtsklick auf XAUUSD in der Marktübersicht →
  **Spezifikation** → „Stops Level“. Der Wert muss unter 50 Punkten (0.50) liegen, besser 0.
  Ist er größer als die Einstellungen, benutzt der EA automatisch den Mindestabstand und
  schreibt einen Hinweis ins Log – das Verhalten weicht dann vom Video ab.
- **Kontotyp:** Hedging-Konto mit engem Spread (RAW/ECN). Auf Netting-Konten funktioniert der
  EA ebenfalls, dort werden aber manuelle Gold-Trades mit denen des EA verrechnet.
- **Kontraktgröße:** 1 Lot = 100 Unzen (üblich). Dann entspricht 1.00 Preisbewegung bei
  0.10 Lot genau 10 USD. Bei anderer Kontraktgröße den Lot anpassen.
- **Bedingungen lesen:** Manche Broker und fast alle Prop-Firmen verbieten Sekunden-Scalping,
  Stop-Order-Straddles um News oder sehr viele Order-Änderungen pro Tag. Vorher prüfen.

---

## 6. Backtest im Strategietester

Damit der Test nicht schöner aussieht als die Wirklichkeit:

- Modell: **„Jeder Tick anhand realer Ticks“** (nicht „Jeder Tick“, nicht „1 Minute OHLC“)
- Verzögerung: fester Ping (z. B. 50–100 ms) oder „Zufällige Verzögerung“ – nicht „Ohne Verzögerung“
- Kommission des Kontos eintragen (RAW-Konten: ca. 6–7 USD pro Lot und Runde)
- „Gewinn in Pips“ ausschalten

Mit erzeugten Ticks und ohne Verzögerung liefert diese Art von Strategie Fantasie-Ergebnisse,
weil der enge Trailing-Stop in der Simulation immer perfekt ausgeführt wird.

---

## 7. Ehrliche Einschätzung

Die Videos zeigen ein kurzes, günstiges Stück Markt. Daraus folgt nicht, dass der Bot dauerhaft
Gewinn macht – und ein exakter Nachbau ändert daran nichts.

- **Kosten:** Spread (ca. 0.10) plus Kommission (ca. 0.07 im Preis bei 0.10 Lot) sind zusammen
  rund 17 % des Stop-Loss-Abstands – pro Trade, egal ob Gewinn oder Verlust.
- **Seitwärtsmarkt:** Pendelt der Kurs, wird immer wieder eine Seite ausgelöst und mit −10 USD
  ausgestoppt. Der Entwickler eines sehr ähnlichen frei verfügbaren Bots („Nyao Straddle“)
  berichtet, dass die ungefilterte Variante außerhalb extrem bewegter Phasen Geld verliert.
- **Ausführung:** Stop-Orders und Stop-Loss werden zum nächsten verfügbaren Kurs ausgeführt.
  Bei News, zur täglichen Umstellung um Mitternacht Serverzeit und nach dem Wochenende kann der
  Verlust deutlich über 10 USD liegen. Bei einer Spread-Spitze können beide Seiten gleichzeitig
  auslösen; das kann der EA nicht verhindern, der Spread-Filter senkt nur das Risiko.
- **Viele Anfragen:** Trailing bei jedem Tick erzeugt sehr viele Order-Änderungen. Wenn der
  Broker „zu viele Anfragen“ meldet, bremst der EA automatisch; mit `InpTrailStep` und
  `InpTrailMinIntervalMs` lässt sich die Zahl von vornherein senken.

Nur Geld einsetzen, dessen Verlust verkraftbar ist.

---

## 8. Fehlersuche

| Anzeige / Problem | Ursache und Lösung |
|---|---|
| „Algo-Trading im Terminal ist AUS“ | Knopf **Algo-Trading** in der Werkzeugleiste einschalten |
| „Algo-Trading für diesen EA nicht erlaubt“ | EA-Eigenschaften → Allgemein → Haken setzen |
| „Handel für dieses Konto gesperrt“ | mit dem Investor-Passwort eingeloggt – Hauptpasswort verwenden |
| „Symbol erlaubt keine Stop-Orders“ / „keinen Stop-Loss“ | Symbol beim Broker dafür nicht freigegeben |
| „Lot … außerhalb Broker-Grenzen“ | `InpLots` an Mindest-/Höchstlot des Brokers anpassen |
| „Pause: Spread zu hoch“ | normal bei News/Mitternacht; endet von selbst |
| „Pause: Zu wenig freie Margin“ | Kontostand reicht für den Lot nicht – `InpLots` senken oder Geld einzahlen |
| „Pause: Lot zu klein für dieses Symbol/Konto“ | im Risiko-Modus ergibt die Rechnung weniger als den Mindestlot |
| „Pause: Broker-Limit für Pending-Orders erreicht“ | zu viele offene Orders auf dem Konto – andere Orders löschen |
| „Pause: Markt geschlossen“ / „Pause vor Handelsschluss“ | normal außerhalb der Handelszeiten |
| Orders weiter weg als 0.60 | Stops Level des Brokers ist größer (siehe Abschnitt 5) |
| Keine Orders, keine Meldung | Reiter „Experten“ und „Journal“ unten im Terminal lesen |

---

## 9. Wie der Bot geprüft wurde

In dieser Umgebung gab es **keinen MetaTrader**. Der EA wurde deshalb weder im MetaEditor
kompiliert noch im Strategietester oder auf einem Konto gestartet. Geprüft wurde so:

- **Broker-Simulator:** Der unveränderte `.mq5`-Quelltext wird automatisch nach C++ übersetzt und
  gegen einen nachgebauten MT5-Handelsserver ausgeführt (Stops Level, Freeze Level, Füllarten,
  Handelszeiten, Margin, Hedging/Netting, verzögerte Terminal-Daten, verlorene Ereignisse,
  eingestreute Server-Fehler).
- **49 Szenarien** – darunter die Zahlen aus den Videos (Orderpreise, +5.90, −10.00, Trailing-Stufen),
  Neustart mit offener Position, Spread-Spitzen, Handelsschluss, Wochenende, Tageslimits,
  manuelles Löschen/Schließen, fehlende Margin.
- **Dauertest:** 1 080 000 zufällige Ticks in 9 Broker-Varianten mit Fehlern vom Server. Nach
  jedem Tick wird geprüft: nie mehr als ein Buy-Stop und ein Sell-Stop, nie eine Position ohne
  Stop-Loss, der Stop-Loss wandert nie zurück, die Gegenorder wird nach einem Einstieg gelöscht, jede
  neue Order hat den erwarteten Abstand, Stop 1.00 und Lot 0.10.
- **Gegentest:** 10 absichtlich eingebaute Fehler im EA (z. B. falscher Abstand, Gegenorder wird
  nicht gelöscht) werden von den Tests alle erkannt.
- **Namensprüfung:** Jede verwendete MQL5-Funktion und -Konstante wurde mit der offiziellen
  MQL5-Dokumentation abgeglichen.

Was das **nicht** ersetzt: den echten Kompilierlauf (F7), einen Test im Strategietester mit
realen Ticks und einige Tage auf einem Demokonto beim eigenen Broker. Der Simulator ist ein
Nachbau – ein echter Server kann sich in Details anders verhalten.

Tests selbst starten (Linux, macOS oder WSL mit `g++` und `python3`):

```
bash tests/run_tests.sh
python3 tests/mutation_test.py
```
