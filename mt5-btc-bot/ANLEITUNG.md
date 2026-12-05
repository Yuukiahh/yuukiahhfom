# BTC Trail Scalper – Anleitung (MetaTrader 5, Bitcoin)

> **Ehrlich vorweg:** Kein Bot macht sicher Profit. Dieser Bot ist **nicht** auf Bitcoin-Kursdaten getestet
> (die Datenquellen waren in meiner Umgebung gesperrt). Sein Einstieg (Ausbruch aus den letzten Minuten) hat
> beim Gold-Bot nach Kosten **keinen** Gewinn gebracht. Teste ihn zuerst 1–2 Wochen auf einem **Demo-Konto**.
> Wenn du ihn live laufen lässt, setze nur Geld ein, dessen Verlust für dich okay ist.

## Was der Bot macht

1. **Einstieg:** Schließt eine M1-Kerze über dem Hoch (oder unter dem Tief) der letzten 10 Kerzen,
   und der Trend auf M5 (EMA 50) zeigt in dieselbe Richtung, kauft (oder verkauft) er sofort.
2. **Stop-Loss:** 1,5 × ATR (die normale Schwankung pro Minute) unter bzw. über dem Einstieg.
3. **Stop zieht nach, sobald du im Gewinn bist:**
   - ab 0,5 ATR Gewinn: Stop auf Einstand (kein Verlust mehr möglich, außer bei Kurslücken);
   - ab 0,8 ATR Gewinn: der Stop folgt dem Kurs im Abstand von 0,8 ATR, aber nur in Gewinnrichtung.
4. **Kein festes Gewinnziel:** Der Trade läuft, bis der nachgezogene Stop getroffen wird (spätestens nach 60 Minuten).
5. **Die ganze Zeit:** Bitcoin ist rund um die Uhr offen, der Bot handelt auch nachts und am Wochenende.
   Immer nur ein Trade gleichzeitig, danach 1 Minute Pause.

## Lotgröße: startet bei 0,01 und wächst mit dem Konto

- Pro **50** Kontostand (in deiner Kontowährung) handelt er **0,01 Lot**:
  50 € → 0,01 · 100 € → 0,02 · 150 € → 0,03 · 500 € → 0,10 …
- Sinkt das Konto, wird das Lot automatisch wieder kleiner.
- **Sicherung:** Ein Trade darf höchstens **10 %** des Kontos riskieren. Würde das Lot mehr riskieren, nimmt er weniger.
- **Margin:** Er nutzt höchstens 90 % der freien Margin.

## Wichtig bei 50 € Live-Konto

- **0,01 Lot Bitcoin = 0,01 BTC.** Bei einem Kurs von z. B. 90.000 $ ist das eine Position von 900 $.
  Bei EU-Brokern ist der Hebel für Krypto meist nur **1:2**, dann braucht 0,01 Lot ca. 450 $ Margin.
  **Mit 50 € geht das dann nicht.** Das Panel zeigt dann „Zu wenig Margin“. Prüfe vorher bei deinem Broker
  den Hebel für BTCUSD (in MT5: Rechtsklick auf BTCUSD → Spezifikation).
- Ein normaler Verlust-Trade kostet bei 0,01 Lot etwa 1–3 € (2–6 % von 50 €). Zehn Verluste hintereinander sind möglich.
- **Tageslimit:** Bei 20 % Tagesverlust pausiert er bis zum nächsten Tag. Unter 10 € Kontostand hört er ganz auf.

## Installation

1. Datei `BTC_TrailScalper.mq5` in MT5 über **Datei → Dateiordner öffnen → MQL5 → Experts** hineinkopieren.
2. **F4** (MetaEditor), Datei doppelklicken, **F7**. Unten muss „0 errors“ stehen.
3. In MT5 im Navigator **Expert Advisors → Aktualisieren**.
4. **BTCUSD-Chart** öffnen (kann auch `BTCUSD.`, `BTCUSDm`, `Bitcoin` heißen), Zeitrahmen egal.
5. Bot auf den Chart ziehen, Häkchen **„Algo Trading erlauben“**, **OK**.
6. Knopf **„Algo Trading“** oben grün schalten.

Oben links im Chart steht dann, was der Bot gerade macht („wartet auf Ausbruch“, „IM TRADE“, …).

## Wichtige Einstellungen (Reiter „Eingaben“)

| Einstellung | Standard | Bedeutung |
|---|---|---|
| Start-Lot | 0.01 | Lot pro Schritt |
| Pro so viel Kontostand +1 Lot-Schritt | 50 | kleiner = schneller größere Lots (riskanter) |
| Maximale Lotgröße | 1.00 | harte Obergrenze |
| Max. Verlust pro Trade in % | 10 | Sicherung gegen zu große Lots |
| Stop-Loss = x mal ATR | 1.5 | |
| Trailing startet ab x ATR Gewinn | 0.8 | |
| Trailing-Abstand | 0.8 | kleiner = sichert Gewinn früher, wird aber öfter ausgestoppt |
| Tagesverlust-Limit in % | 20 | 0 = aus |
| Auf Echtgeld-Konto handeln erlauben | true | auf false stellen, wenn er nur auf Demo laufen soll |

Wenn etwas nicht klappt: Screenshot vom Chart (oben links) und vom Reiter „Experten“ schicken.
