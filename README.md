# 🛡️ CAN-Guard

**Verteiltes CAN-Sensornetz mit Gateway, Fahrzeugdiagnose (UDS/ODX) und automatisierter Testpipeline**

[![CI](https://github.com/pmkindu/CAN-Guard/actions/workflows/ci.yml/badge.svg)](https://github.com/pmkindu/CAN-Guard/actions/workflows/ci.yml)
![CAN](https://img.shields.io/badge/CAN-500%20kbit%2Fs%20%C2%B7%2011--Bit-blue)
![Roadmap](https://img.shields.io/badge/Roadmap-v4.3.1-informational)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

CAN-Guard ist ein Werkbank-Aufbau, der zeigt, wie ein Steuergeräte-Netz entsteht, überwacht und abgesichert wird – von der Hardware über die Kommunikationsbeschreibung bis zur automatisierten Prüfung.

Vier Arduino-Nano-Knoten erfassen Licht, Distanz, Temperatur, Luftfeuchtigkeit und Bewegung und senden die Werte über einen gemeinsamen CAN-Bus. Ein ESP32-S3-Gateway (Node 5) wertet alle Daten aus, erkennt ausgefallene Knoten und Sensorfehler, zeigt den Zustand auf einem Touch-Display und in einem Web-Dashboard und wird als Diagnose-Steuergerät nach UDS (ISO 14229) erweitert.

Der Schwerpunkt liegt auf **spezifikationsbasiertem Testen**: Eine DBC-Datei beschreibt jede Botschaft, eine Python-Spezifikation legt den Sollzustand fest, und eine CI-Pipeline prüft bei jedem Push, dass beides übereinstimmt.

<p align="center">
  <img src="bilder/CAN-Guard-Gesamtaufbau_T05.jpeg" alt="CAN-Guard Werkbank-Aufbau mit Node 1–5, CANable 2.0, TFT, OLED und LED-Ringen" width="600">
  <br>
  <em>Werkbank-Aufbau: Node 1–4 (Arduino Nano), Node 5 (ESP32-S3) mit TFT, je ein HW-184 (MCP2515) pro Knoten, CANable 2.0 als PC-Analyser</em>
</p>

---

## 🧭 Architektur

```mermaid
flowchart LR
    subgraph Sensorknoten["Sensorknoten (Arduino Nano + MCP2515)"]
        N1["Node 1<br/>Mikroschalter, LDR<br/>0x101 · 200 ms"]
        N2["Node 2<br/>HC-SR04, LED-Ring<br/>0x102 · 250 ms"]
        N3["Node 3<br/>3× DHT11, LED-Ring, OLED<br/>0x103–0x105 · 1 s"]
        N4["Node 4<br/>SR602, Status-LEDs<br/>0x106 · 1 s + Ereignis"]
    end

    BUS(["CAN-Bus<br/>500 kbit/s · 2× 120 Ω"])

    N1 --- BUS
    N2 --- BUS
    N3 --- BUS
    N4 --- BUS

    BUS --- N5["Node 5 · Gateway<br/>ESP32-S3<br/>TFT + Touch, EC11, Status-LEDs<br/>Web-Dashboard · UDS-Server"]
    BUS --- PC["PC · CANable 2.0<br/>SavvyCAN, Python-Tests<br/>UDS-Tester (ODX)"]

    N1 -. "LDR (0x101)" .-> N3
    N5 -- "WLAN · /api/state" --> WEB["Browser<br/>Dashboard"]
```

- **Diagnosenachrichten** 0x1F1–0x1F4: Jeder Sensorknoten meldet Sensorfehler mit eigener ID (Sensor-ID, aktiv/behoben, Fehlercode, Zähler).
- **Ersatzbetrieb:** Fällt eine Botschaft aus, arbeiten lokale Funktionen weiter. Node 3 wechselt bei fehlendem LDR-Wert in einen definierten Ersatzbetrieb.
- **Systemzustand an Node 5:** STARTING · OK · DEGRADED · FAULT, angezeigt über rote und grüne LED.

---

## 📊 Projektstatus

Stand: Roadmap **v4.3.1**. Nach dem Umbau auf ESP32-S3, LED-Ringe und Diagnose werden die Phasen erneut durchlaufen.

| Phase | Inhalt | Status |
|---|---|---|
| 1 | Bus-Topologie, Terminierung, elektrische Prüfung, Pegelanpassung Node 5 | ✅ abgeschlossen |
| 2 | Nachrichtenkatalog, DBC, DHT11-Timing | ✅ abgeschlossen |
| 3 | Firmware der Sensorknoten (Node 1–4) an DBC v4.3.1 anpassen | 🔄 Node 2 und 3 fertig, Node 1 und 4 folgen |
| 4 | Gateway Node 5 auf ESP32-S3: TFT, Drehencoder, Status-LEDs, Web-Dashboard | ⏳ offen |
| 5 | Integrationstests, PC-Monitoring mit SavvyCAN, CI-Testpakete | 🔄 CI-Grundgerüst steht |
| 6 | Systemtests, Fehlerinjektion, 24-h-Dauerlauf | ⏳ offen |
| 7 | Dokumentation und Release v1.0.0 | ⏳ offen |
| 8 | Fahrzeugdiagnose mit UDS (ISO 14229), ISO-TP und ODX | ⏳ offen |
| 9 | End-to-End-Tests des Web-Dashboards mit Selenium | ⏳ offen |

### Bereits umgesetzt
- ✅ **Bus-Aufbau:** 5 Knoten plus PC-Adapter (CANable 2.0) an einem gemeinsamen Bus, 120 Ω an beiden Enden, 60 Ω gemessen.
- ✅ **Pegelanpassung Node 5:** KY-051 (TXS0104E) für SPI, Spannungsteiler für INT – alle Pegel am ESP32-S3 ≤ 3,3 V.
- ✅ **Nachrichtenkatalog:** [`docs/message_catalog.md`](docs/message_catalog.md) – Byte-Layouts, Werte-Tabellen, Diagnose-Fehlerfälle, Timeouts, Ersatzbetrieb, LED-Ring-Stufen, DHT11-Timing.
- ✅ **DBC v4.3.1:** [`dbc/can_guard_network.dbc`](dbc/can_guard_network.dbc) – 10 Botschaften inkl. Status-Bytes, Bewegung (0x106) und Diagnosenachrichten, Werte-Tabellen für den Klartext, Zykluszeiten, Kommentare. Fehlerfrei in SavvyCAN geprüft.
- ✅ **CI-Pipeline:** GitHub Actions prüft bei jedem Push und Pull Request die DBC gegen die Spezifikation und kodiert/dekodiert alle Frames über einen virtuellen CAN-Bus (93 Tests). Zusätzlich baut sie die Firmware aller 5 Knoten und führt native Unit-Tests für Node 3 und Node 5 aus (29 Tests).
- ✅ **Node 2 an DBC v4.3.1 angepasst:** Distanz mit „kein gültiges Echo“, Diagnosenachricht 0x1F2, LED-Ring mit Hysterese.
- ✅ **Node 3 an DBC v4.3.1 angepasst:** drei DHT11 mit Status-Byte, LED-Ring nach LDR-Wert mit Hysterese, Ersatzbetrieb und Diagnosenachricht 0x1F3. Auf der Hardware mit SavvyCAN nachgewiesen.
- ✅ **Firmware-Basis:** Node 1 und 4 senden zyklisch; die Anpassung an DBC v4.3.1 folgt in Phase 3.
- ✅ **Hardware-Umbau Node 5:** ESP32-S3 mit TFT, Touch, Drehencoder und Status-LEDs aufgebaut; die Firmware folgt in Phase 4.

### Nächste Schritte
- ⏳ **Phase 3:** Firmware Node 1 und 4 an DBC v4.3.1 anpassen (0x101, 0x106, Diagnose-Logik mit Entprellung).
- ⏳ **Phase 4:** Gateway-Firmware für den ESP32-S3 (Hardware bereits umgebaut) – TFT mit Touch, Drehencoder EC11, Systemzustand, testbares Web-Dashboard.
- ⏳ Native Unit-Tests (PlatformIO + Unity) auf die übrigen Knoten ausweiten.

---

## 🧪 Teststrategie

| Ebene | Werkzeuge | Status |
|---|---|---|
| DBC- und Transporttests | pytest, cantools, python-can (virtueller Bus) | ✅ in der CI |
| Unit-Tests der Firmware-Logik | PlatformIO native, Unity (simulierte Zeit) | 🔄 Node 3 und 5 in der CI |
| Integrationstests an der Werkbank | SavvyCAN, CANable 2.0 | 🔄 DBC und Node 3 geprüft |
| System- und Stresstests | Python-Skripte, Fehlerinjektion, 24-h-Lauf | ⏳ Phase 6 |
| Diagnosetests | can-isotp, udsoncan, odxtools | ⏳ Phase 8 |
| End-to-End-/UI-Tests | Selenium 4, Flask-Simulator, jsonschema | ⏳ Phase 9 |

**Prinzip:** [`tests/can_guard_spec.py`](tests/can_guard_spec.py) ist der maschinenlesbare Nachrichtenkatalog (Sollzustand). Die Tests vergleichen die DBC damit – Aufbau (`test_dbc_spec_v42.py`) und Verhalten mit echten Bytes (`test_gateway_parser.py`). Jede Abweichung, z. B. ein falsches Startbit oder eine geänderte Werte-Tabelle, schlägt sofort in der CI fehl.

Zusätzlich wurde die DBC in SavvyCAN mit konstruierten Testframes geprüft – inklusive Sonderfällen wie negativer Temperatur, „kein gültiges Echo“ und aktiven Diagnosenachrichten:

<p align="center">
  <img src="bilder/SavvyCAN_DBC-Pruefung_Phase2.png" alt="SavvyCAN dekodiert alle CAN-Guard-Botschaften mit der DBC im Klartext" width="750">
  <br>
  <em>SavvyCAN V208: Alle Botschaften werden mit der DBC im Klartext dekodiert (Akzeptanz Phase 2)</em>
</p>

Node 3 wurde am realen Bus geprüft, im Normalbetrieb und bei ausgefallenem Node 1:

<p align="center">
  <img src="bilder/SavvyCAN_Node3_Normalbetrieb.png" alt="SavvyCAN zeigt die Frames 0x103 bis 0x105 von Node 3 mit Status OK" width="750">
  <br>
  <em>Normalbetrieb: Node 3 sendet Temperatur und Feuchte aller drei DHT11 mit Status „OK“</em>
</p>

<p align="center">
  <img src="bilder/SavvyCAN_Node3_Timeout_0x1F3.png" alt="SavvyCAN zeigt die Diagnosenachricht 0x1F3 bei fehlenden Eingangsdaten 0x101" width="750">
  <br>
  <em>Node 1 ausgeschaltet: Node 3 meldet über 0x1F3 „Eingangsdaten 0x101 fehlen“ und geht in den Ersatzbetrieb</em>
</p>

### Tests lokal ausführen

```bash
python -m venv .venv
source .venv/Scripts/activate      # Windows (Git Bash); Linux/macOS: source .venv/bin/activate
pip install -r tests/requirements.txt
pytest
```

Native Unit-Tests der Firmware-Logik (PlatformIO, benötigt g++):

```bash
pio test -d nodes/node_3_dht_led -e native
pio test -d nodes/node_5_gateway -e native
```

---

## 📨 CAN-Botschaften (Kurzüberblick)

| ID | Sender | Inhalt | DLC | Zyklus |
|---|---|---|---|---|
| 0x101 | Node 1 | Schalter, LDR (0–1023) | 3 | 200 ms |
| 0x102 | Node 2 | Distanz in cm (0 = kein gültiges Echo) | 2 | 250 ms |
| 0x103–0x105 | Node 3 | Temperatur, Feuchte, Status je DHT11 | 5 | 1000 ms, gestaffelt |
| 0x106 | Node 4 | Bewegung, Status SR602 | 2 | 1000 ms + bei Änderung |
| 0x1F1–0x1F4 | Node 1–4 | Diagnosenachricht (Sensor-ID, Ereignis, Fehlercode, Zähler) | 4 | ereignisgesteuert |
| 0x7E0 / 0x7E8 | PC / Node 5 | UDS-Anfrage / -Antwort (reserviert ab Phase 8) | 8 | – |

Details: [`docs/message_catalog.md`](docs/message_catalog.md)

---

## 🔧 Hardware

| Komponente | Einsatz |
|---|---|
| 4× Arduino Nano V3 | Node 1–4 |
| 1× ESP32-S3-DevKitC-1 N16R8 | Node 5 (Gateway) |
| 5× HW-184 (MCP2515 + TJA1050, 8 MHz) | CAN-Controller und -Transceiver |
| CANable 2.0 | PC-Adapter (slcan / candleLight) |
| Sensoren | Mikroschalter, LDR 5528, HC-SR04, 3× DHT11, SR602 |
| Anzeige und Bedienung | 3,2" TFT ILI9341 mit Touch, 1,3" OLED SH1106, 2× WS2812-Ring (16 LEDs), EC11-Drehencoder, Status-LEDs |
| Pegelanpassung | Joy-IT KY-051 (TXS0104E), Spannungsteiler 1 kΩ / 2 kΩ |

---

## 📁 Repository-Struktur

```
CAN-Guard/
├── .github/workflows/ci.yml   CI-Pipeline (GitHub Actions)
├── bilder/                    Fotos und Skizzen des Aufbaus
├── dbc/                       can_guard_network.dbc
├── docs/                      message_catalog.md
├── nodes/                     Firmware je Knoten (PlatformIO)
│   ├── node_1_switch_ldr/
│   ├── node_2_ultrasound/
│   ├── node_3_dht_led/
│   ├── node_4_motion/
│   └── node_5_gateway/
├── roadmap/                   Master-Roadmap (aktuell v4.3.1)
└── tests/                     Spezifikation und pytest-Tests
```

---

## 🗺️ Roadmap

Die vollständige Planung mit Aufgaben, Akzeptanzkriterien und Praxis-Hinweisen steht in der [Master-Roadmap v4.3.1](roadmap/CAN-Guard_Roadmap_Vers4.3.1.pdf).

**Definition of Done:** Alle 5 Knoten kommunizieren stabil, LED-Ringe, TFT und Web-Dashboard zeigen alle Werte korrekt, die Status-LEDs schalten in allen Fehlerfällen richtig, Node 5 erfüllt die UDS-Diagnose mit gültiger ODX, die Selenium-Tests laufen in CI und an der Werkbank grün, der 24-h-Lauf ist bestanden und Release v1.0.0 ist veröffentlicht.

---

## 📄 Lizenz

[MIT](LICENSE) © Prince M'vuti Kindu
