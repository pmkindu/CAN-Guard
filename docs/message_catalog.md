# CAN-Guard – Nachrichtenkatalog

Grundlage: Roadmap v4.3, Phase 2.1 und 2.2
Verbindlich für Firmware (Node 1–5), DBC (`dbc/can_guard_network.dbc`) und Tests (`tests/can_guard_spec.py`).
Ändert sich etwas, wird zuerst dieser Katalog angepasst, danach DBC und Spezifikation.

---

## 1 Allgemeine Festlegungen

| Parameter | Festlegung |
|---|---|
| Bitrate | 500 kbit/s |
| Identifier | 11 Bit (Standard-Frame), keine Extended Frames |
| Byte-Reihenfolge | Little Endian (Intel, `@1` in der DBC): Low-Byte zuerst |
| DLC | genau die Länge laut Tabelle, kein Padding (Ausnahme UDS ab Phase 8: Padding auf 8 Byte mit 0xCC) |
| Quarz MCP2515 (alle HW-184) | 8 MHz |
| Buslast | rechnerisch < 1 % (zyklisch), Grenzwert im Test 5 % (Worst Case inkl. Ereignissen) |

### Knoten

| Knoten | Name in der DBC | Board | Rolle |
|---|---|---|---|
| Node 1 | `Node1` | Arduino Nano V3 | Mikroschalter, LDR |
| Node 2 | `Node2` | Arduino Nano V3 | Ultraschall HC-SR04, LED-Ring |
| Node 3 | `Node3` | Arduino Nano V3 | 3× DHT11, LED-Ring (LDR-Stufe), OLED |
| Node 4 | `Node4` | Arduino Nano V3 | Bewegungsmelder SR602, LEDs |
| Node 5 (Gateway) | `Node5` | ESP32-S3-DevKitC-1 N16R8 | Gateway: TFT, Drehencoder, Status-LEDs, Web-Dashboard, ab Phase 8 UDS-Server |
| PC | `PC_Analyzer` | PC + CANable 2.0 | Mitschnitt (SavvyCAN), ab Phase 8 UDS-Tester |

---

## 2 Übersicht aller Botschaften

| ID | Name (DBC) | Sender | Empfänger | DLC | Zyklus | Timeout bei Node 5 |
|---|---|---|---|---|---|---|
| 0x101 | `SENSOR_NODE_1` | Node1 | Node3, Node5, PC | 3 | 200 ms | 1 s (Node 3: 1 s) |
| 0x102 | `SENSOR_NODE_2` | Node2 | Node5, PC | 2 | 250 ms | 1 s |
| 0x103 | `SENSOR_NODE_3_S1` | Node3 | Node5, PC | 5 | 1000 ms, Offset 0 ms | 3 s |
| 0x104 | `SENSOR_NODE_3_S2` | Node3 | Node5, PC | 5 | 1000 ms, Offset +333 ms | 3 s |
| 0x105 | `SENSOR_NODE_3_S3` | Node3 | Node5, PC | 5 | 1000 ms, Offset +666 ms | 3 s |
| 0x106 | `SENSOR_NODE_4` | Node4 | Node5, PC | 2 | 1000 ms + sofort bei Änderung | 3 s |
| 0x1F1 | `DIAG_NODE_1` | Node1 | Node5, PC | 4 | ereignisgesteuert | – |
| 0x1F2 | `DIAG_NODE_2` | Node2 | Node5, PC | 4 | ereignisgesteuert | – |
| 0x1F3 | `DIAG_NODE_3` | Node3 | Node5, PC | 4 | ereignisgesteuert | – |
| 0x1F4 | `DIAG_NODE_4` | Node4 | Node5, PC | 4 | ereignisgesteuert | – |
| 0x1FF | – | – | – | – | reserviert, nicht verwendet | – |
| 0x7E0 | – | PC (Tester) | Node5 | 8 | reserviert für UDS-Anfrage (ab Phase 8) | – |
| 0x7E8 | – | Node5 | PC (Tester) | 8 | reserviert für UDS-Antwort (ab Phase 8) | – |

**Timeout-Regel:** 3× Zykluszeit, mindestens 1 s. Gilt für Node 5 (alle zyklischen Frames) und für Node 3 beim Empfang von 0x101.
**Zyklus in der DBC:** Attribut `GenMsgCycleTime` je Botschaft (ereignisgesteuerte Botschaften: 0).

---

## 3 Botschaften im Detail

Spalte „Bits“: Startbit | Länge (Intel). Physikalischer Wert = Rohwert × Faktor.

### 0x101 `SENSOR_NODE_1` – Schalter und LDR (Node 1)

| Byte | Signal | Bits | Typ | Faktor | Einheit | Bereich | Werte-Tabelle |
|---|---|---|---|---|---|---|---|
| 0 | `Switch_Status` | 0 \| 8 | uint8 | 1 | – | 0–1 | `VT_Switch` |
| 1–2 | `LDR_Brightness` | 8 \| 16 | uint16 | 1 | – | 0–1023 | – |

- `LDR_Brightness` ist der 10-Bit-ADC-Rohwert (0–1023). Ob ein kleiner Wert „dunkel“ bedeutet, hängt von der Teilerschaltung ab (Roadmap Abschnitt 6, Punkt 16) und wird beim Aufbau einmal geprüft.
- Beispiel: Schalter betätigt, LDR 750 → `01 EE 02`

### 0x102 `SENSOR_NODE_2` – Distanz (Node 2)

| Byte | Signal | Bits | Typ | Faktor | Einheit | Bereich | Werte-Tabelle |
|---|---|---|---|---|---|---|---|
| 0–1 | `Ultrasonic_Distance` | 0 \| 16 | uint16 | 1 | cm | 0–400 | `VT_Distance` |

- Gültiger Messbereich: 2–400 cm.
- **Kein gültiges Echo** (kein Echo innerhalb der Wartezeit oder gemessene Distanz > 400 cm): Node 2 sendet `Ultrasonic_Distance = 0`. Der Wert 0 kommt bei einer gültigen Messung nie vor und ist deshalb eindeutig.
- Zusätzlich meldet Node 2 den Fehler über 0x1F2 (siehe Abschnitt 5).
- Der LED-Ring an Node 2 ist bei ungültigem Echo aus. Die Firmware wertet dafür die Gültigkeit der Messung aus, nicht den Wert 0 (sonst würde 0 cm als „≤ 10 cm → 16 LEDs rot“ gelten).
- Beispiel: 145 cm → `91 00`

### 0x103 / 0x104 / 0x105 `SENSOR_NODE_3_S1` … `S3` – DHT11 #1 … #3 (Node 3)

Gleiches Layout für alle drei Botschaften; `n` = 1, 2, 3.

| Byte | Signal | Bits | Typ | Faktor | Einheit | Bereich | Werte-Tabelle |
|---|---|---|---|---|---|---|---|
| 0–1 | `DHT11_n_Temp` | 0 \| 16 | int16 | 0,1 | °C | −20 … 60 | – |
| 2–3 | `DHT11_n_Hum` | 16 \| 16 | uint16 | 0,1 | % | 0 … 100 | – |
| 4 | `DHT11_n_Status` | 32 \| 8 | uint8 | 1 | – | 0–1 | `VT_DHT_Status` |

- **Signalbereich und Plausibilität sind zwei verschiedene Dinge:**
  - Der Bereich in der DBC (−20 … 60 °C) beschreibt, was das Signal darstellen kann.
  - Die Plausibilitätsprüfung an Node 5 (0 … 50 °C, 0 … 100 % rF, konfigurierbar) beschreibt, was ein DHT11 sinnvoll liefert. Werte außerhalb zählen nicht zum Mittelwert.
- Bei `Status = 1` sind Temperatur und Feuchte ungültig und werden von Node 5 nicht ausgewertet.
- Beispiel: 20,0 °C, 60,0 %, Status OK → `C8 00 58 02 00`

### 0x106 `SENSOR_NODE_4` – Bewegung (Node 4)

| Byte | Signal | Bits | Typ | Faktor | Einheit | Bereich | Werte-Tabelle |
|---|---|---|---|---|---|---|---|
| 0 | `Motion_Detected` | 0 \| 8 | uint8 | 1 | – | 0–1 | `VT_Motion` |
| 1 | `SR602_Status` | 8 \| 8 | uint8 | 1 | – | 0–1 | `VT_SR602_Status` |

- Gesendet alle 1000 ms und zusätzlich sofort bei jeder Änderung von `Motion_Detected` oder `SR602_Status`.
- Während der Anlaufphase (`SR602_Status = 1`) ist `Motion_Detected` nicht aussagekräftig.
- Beispiel: Bewegung erkannt, Status OK → `01 00`

### 0x1F1 … 0x1F4 `DIAG_NODE_1` … `DIAG_NODE_4` – Diagnosenachrichten (Node 1–4)

Gleiches Layout; Präfix `Nn_Diag_` mit n = 1 … 4.

| Byte | Signal | Bits | Typ | Faktor | Bereich | Werte-Tabelle |
|---|---|---|---|---|---|---|
| 0 | `Nn_Diag_Sensor_ID` | 0 \| 8 | uint8 | 1 | 1 … max. je Node | `VT_N1_Sensor` … `VT_N4_Sensor` |
| 1 | `Nn_Diag_Event` | 8 \| 8 | uint8 | 1 | 0–1 | `VT_Diag_Event` |
| 2 | `Nn_Diag_Error_Code` | 16 \| 8 | uint8 | 1 | 0–3 | `VT_Diag_Error` |
| 3 | `Nn_Diag_Counter` | 24 \| 8 | uint8 | 1 | 0–255 | – |

- „Diagnosenachricht“ ist ein normaler Datenframe der Anwendung, kein CAN-Error-Frame.
- Beispiel: Sensor-ID 1, Fehler aktiv, Timeout, Zähler 255 → `01 01 02 FF`

---

## 4 Werte-Tabellen (VAL_) für den Klartext in SavvyCAN

| Tabelle | Signal(e) | Wert → Text | Bedeutung |
|---|---|---|---|
| `VT_Switch` | `Switch_Status` | 0 → „nicht betätigt“ · 1 → „betätigt“ | Zustand des Mikroschalters an Node 1. Der Schalter liegt an D3 mit Pull-up (gedrückt = LOW); die Firmware setzt „gedrückt“ auf 1 um. |
| `VT_Distance` | `Ultrasonic_Distance` | 0 → „kein gültiges Echo“ | Alle anderen Werte werden als Zahl in cm angezeigt. |
| `VT_DHT_Status` | `DHT11_1_Status` … `DHT11_3_Status` | 0 → „OK“ · 1 → „Sensorfehler“ | OK nur bei frischer, erfolgreicher Messung (Regel in Abschnitt 7.2). „Sensorfehler“ umfasst auch veraltete Werte, zwischengespeicherte Werte und die Anlaufphase. |
| `VT_Motion` | `Motion_Detected` | 0 → „keine Bewegung“ · 1 → „Bewegung erkannt“ | Ausgang des SR602 nach der Nachlaufzeit der Firmware (Startwert 3 s). |
| `VT_SR602_Status` | `SR602_Status` | 0 → „OK“ · 1 → „Anlaufphase“ | In der Anlaufphase nach dem Einschalten ist der Sensor noch nicht betriebsbereit. |
| `VT_Diag_Event` | `N1_Diag_Event` … `N4_Diag_Event` | 0 → „Fehler behoben“ · 1 → „Fehler aktiv“ | Ereignis der Diagnosenachricht. |
| `VT_Diag_Error` | `N1_Diag_Error_Code` … `N4_Diag_Error_Code` | 0 → „kein Fehlercode“ · 1 → „Wert ungültig“ · 2 → „Timeout / keine Daten“ · 3 → „außerhalb Wertebereich“ | 0 wird bei „Fehler behoben“ nicht verwendet; dort wird der ursprüngliche Fehlercode wiederholt. |
| `VT_N1_Sensor` | `N1_Diag_Sensor_ID` | 1 → „Mikroschalter (reserviert)“ · 2 → „LDR“ | Sensor-IDs von Node 1. |
| `VT_N2_Sensor` | `N2_Diag_Sensor_ID` | 1 → „HC-SR04“ | Sensor-ID von Node 2. |
| `VT_N3_Sensor` | `N3_Diag_Sensor_ID` | 1 → „DHT11 #1“ · 2 → „DHT11 #2“ · 3 → „DHT11 #3“ · 4 → „Eingangsdaten 0x101 fehlen“ | Sensor-/Funktions-IDs von Node 3. |
| `VT_N4_Sensor` | `N4_Diag_Sensor_ID` | 1 → „SR602“ | Sensor-ID von Node 4. Ein Defekt am digitalen Ausgang ist nicht erkennbar, nur Anlauf und Plausibilität. |

---

## 5 Diagnosenachrichten: Fehlerfälle je Node

| Node | Sensor-ID | Fehlerfall | Fehlercode |
|---|---|---|---|
| Node 1 (0x1F1) | 2 LDR | ADC-Wert ungültig | 0x01 |
| Node 1 (0x1F1) | 1 Mikroschalter | reserviert, derzeit kein Fehlerfall | – |
| Node 2 (0x1F2) | 1 HC-SR04 | kein Echo innerhalb der Wartezeit | 0x02 |
| Node 2 (0x1F2) | 1 HC-SR04 | gemessene Distanz > 400 cm | 0x03 |
| Node 3 (0x1F3) | 1–3 DHT11 #1–#3 | Messung fehlgeschlagen (Prüfsumme, keine Antwort) | 0x01 |
| Node 3 (0x1F3) | 1–3 DHT11 #1–#3 | Wert außerhalb des Messbereichs | 0x03 |
| Node 3 (0x1F3) | 4 Eingangsdaten 0x101 | kein gültiger Frame 0x101 innerhalb 1 s | 0x02 |
| Node 4 (0x1F4) | 1 SR602 | Anlaufphase dauert unplausibel lange | 0x02 |

**Regeln (für alle Nodes):**
- Entprellung: Fehler aktiv nach 3 aufeinanderfolgenden ungültigen Messungen, behoben nach 3 gültigen (Startwerte, konfigurierbar).
- Senden: sofort bei Zustandsänderung (aktiv / behoben); aktive Fehler alle 5 s wiederholen.
- Mindestabstand zwischen zwei Diagnosenachrichten eines Nodes: 200 ms; Warteschlange mit max. 4 Einträgen; die Main-Loop wird nie blockiert.
- `Counter` zählt jede gesendete Diagnosenachricht des Nodes (0–255, läuft über).
- Maßgeblich für den aktuellen Zustand sind die zyklischen Status-Bytes (0x103–0x105, 0x106). Bei Node 1 und Node 2 ohne Status-Byte liefert die 5-s-Wiederholung den Zustand.

---

## 6 Timeouts und Ersatzbetrieb

| Empfänger | Botschaft | Timeout | Reaktion |
|---|---|---|---|
| Node 5 | 0x101 | 1 s | Werte als veraltet kennzeichnen („--“, grau), Bedingung „Timeout Node 1“ → SYSTEM_FAULT |
| Node 5 | 0x102 | 1 s | wie oben, „Timeout Node 2“ |
| Node 5 | 0x103–0x105 | je 3 s | Sensor zählt nicht zum Mittelwert; Timeout aller drei → „Timeout Node 3“ |
| Node 5 | 0x106 | 3 s | „Timeout Node 4“ → SYSTEM_FAULT |
| Node 3 | 0x101 | 1 s | Ersatzbetrieb LED-Ring (8 LEDs himmelblau) und Diagnose 0x1F3 (Sensor-ID 4, Code 0x02); automatische Rückkehr beim nächsten gültigen Frame |

---

## 7 DHT11-Timing (Phase 2.2)

Festgelegt am 09.12.2026.

### 7.1 Intervalle und Ablauf

| Parameter | Wert |
|---|---|
| Messintervall je Sensor | 1000 ms (Datenblatt: mindestens 1 s) |
| Sendeintervall je Frame | 1000 ms |
| Staffelung | 0 / +333 / +666 ms |
| Frische-Grenze | 2 s |
| Anlaufzeit nach dem Einschalten | 1,5 s |

Mess- und Sendeintervall sind getrennt konfigurierbar. Im Normalbetrieb laufen sie im selben Takt: In jedem Zeitfenster wird zuerst gemessen und danach sofort gesendet.

| Zeitfenster | Aktion |
|---|---|
| 0 ms | DHT11 #1 messen → 0x103 senden |
| 333 ms | DHT11 #2 messen → 0x104 senden |
| 666 ms | DHT11 #3 messen → 0x105 senden |

### 7.2 Status-Byte

`DHT11_n_Status = 0` (OK) nur, wenn **beide** Bedingungen erfüllt sind:
1. Die aktuelle Messung war erfolgreich.
2. Die letzte erfolgreiche Messung ist höchstens 2 s alt.

Sonst `Status = 1` (Sensorfehler), und zwar sofort, ohne Entprellung.

### 7.3 Inhalt des Frames bei fehlgeschlagener Messung

- Temperatur und Feuchte enthalten den **letzten gültigen Wert**, dazu `Status = 1`. Das hilft bei der Analyse in SavvyCAN.
- Vor der ersten gültigen Messung: Temperatur und Feuchte = 0, `Status = 1`.
- Node 5 wertet Frames mit `Status = 1` nicht aus.

### 7.4 Diagnosenachricht 0x1F3 (Sensor-ID 1–3)

- Erst nach 3 fehlgeschlagenen Messungen in Folge: „Fehler aktiv“ (Entprellung wie in Abschnitt 5).
- Nach 3 erfolgreichen Messungen in Folge: „Fehler behoben“.
- Ein einzelner Ausreißer setzt also kurz das Status-Byte, erzeugt aber keinen Diagnose-Eintrag.

### 7.5 Anlauf nach dem Einschalten

- Der DHT11 braucht nach dem Einschalten etwa 1 s, bis er messbereit ist.
- Node 3 wartet 1,5 s. Bis dahin werden die Frames 0x103–0x105 mit `Status = 1` gesendet, und es entsteht keine Diagnosenachricht.

### 7.6 Zwischenspeicher der Bibliothek

- Die Adafruit-DHT-Bibliothek gibt bei Abfragen in kurzem Abstand den zwischengespeicherten Wert zurück.
- Deshalb wird jede Messung erzwungen (`read(true)`). Ein Ergebnis `NaN` zählt als fehlgeschlagene Messung.
- Zwischengespeicherte Werte zählen nie als frisch.

### 7.7 Laufzeit

- Eine DHT11-Messung dauert ca. 20–25 ms, davon sind die Interrupts ca. 4 ms gesperrt.
- Der MCP2515 puffert in dieser Zeit eingehende Frames (2 Empfangspuffer); 0x101 kommt nur alle 200 ms.
- Nachweis in Phase 5.1 über die Überlaufflags (RX0OVR / RX1OVR).

---

## 8 LED-Ringe (lokale Logik, erzeugt keine Frames)

### Node 2: Distanz aus eigener Messung

| Distanz d | LEDs | Farbe |
|---|---|---|
| kein gültiges Echo | 0 | aus (Diagnose 0x1F2) |
| d > 50 cm | 0 | aus |
| 40 cm < d ≤ 50 cm | 0 | aus (vorläufige Annahme) |
| 30 cm < d ≤ 40 cm | 4 | grün |
| 20 cm < d ≤ 30 cm | 8 | grün |
| 10 cm < d ≤ 20 cm | 12 | orange |
| d ≤ 10 cm | 16 | rot |

### Node 3: LDR-Wert aus 0x101

| LDR | LEDs | Farbe |
|---|---|---|
| kein gültiger Frame > 1 s | 8 | himmelblau (Ersatzbetrieb, Diagnose 0x1F3) |
| LDR > 800 | 0 | aus |
| 600 < LDR ≤ 800 | 4 | himmelblau |
| 400 < LDR ≤ 600 | 8 | himmelblau |
| 200 < LDR ≤ 400 | 12 | himmelblau |
| LDR ≤ 200 | 16 | himmelblau |

- Ein Wert genau auf der Grenze gehört zur Stufe mit mehr LEDs (Vergleich mit ≤).
- Hysterese gegen Flackern: 2 cm bzw. 20 Digits (Startwerte, konfigurierbar).
- Farben (Startwerte): grün 0/255/0 · orange 255/100/0 · rot 255/0/0 · himmelblau 135/206/235; Helligkeit `setBrightness(64)`.
- Ring nur bei Stufenwechsel neu beschreiben; an Node 2 erst messen, dann ausgeben.

---

## 9 Reservierte IDs

| ID | Zweck | Regel |
|---|---|---|
| 0x1FF | reserviert | nicht verwenden |
| 0x7E0 | UDS-Anfrage PC → Node 5 (ab Phase 8) | nicht als Signal-Botschaft in der DBC; in `tests/can_guard_spec.py` unter `RESERVED_IDS` |
| 0x7E8 | UDS-Antwort Node 5 → PC (ab Phase 8) | wie 0x7E0 |

Die CI meldet einen Fehler, wenn eine reservierte ID in der DBC als Botschaft auftaucht.

---

## 10 Offene Punkte (später prüfen)

| Punkt | Prüfen in | Stand |
|---|---|---|
| Mikroschalter-Logik „gedrückt = 1“ mit dem Code von Node 1 abgleichen, ggf. Code anpassen | Phase 3.1 | festgelegt, Code noch nicht geprüft |
| Zuordnung der Fehlercodes in Abschnitt 5 (u. a. LDR 0x01, SR602-Anlauf 0x02) | Phase 3.6 | vorläufig, Anpassung möglich |
| LED-Ring Node 2: Stufe für 40 cm < d ≤ 50 cm | Phase 3.2 | vorläufig „aus“ |
