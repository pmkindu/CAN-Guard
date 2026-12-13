# TFT-Bedienung Gateway (Node 5) – Entwurf Version 08

Bedienkonzept für das 3,2"-Touchdisplay ILI9341 (320 × 240 Pixel) am ESP32-S3-Gateway. Bedient wird per Touch und mit dem Drehencoder EC11. Die Screenshots sind 2× vergrößert (640 × 480). Die Messwerte darin sind Beispielwerte.

Grundlage für CAN-IDs, Zykluszeiten, Timeouts und Diagnosecodes sind [`dbc/can_guard_network.dbc`](../../dbc/can_guard_network.dbc) und der [Nachrichtenkatalog](../message_catalog.md).

## Gestaltungsregeln

| Regel | Umsetzung |
|---|---|
| Systemzustand in 3 Sekunden erkennbar | Großes Statusbanner auf dem Start, Statusanzeige in jeder Kopfzeile |
| Statusfarben | Grün = OK / online / gültig, Rot = Fehler / offline / Timeout. Kein Gelb oder Orange als Status |
| Status nie nur über Farbe | Immer zusätzlich Symbol (Haken / Kreuz) und Text |
| Übrige Farben | Weiß und Grautöne für Werte, Blau nur für Bedienung (Tabs, Knöpfe, Auswahl) |
| Priorität | 1. Systemzustand · 2. aktive Fehler · 3. Sensorwerte · 4. Diagnose · 5. Details (aufklappbar) |
| Schrift | Barlow für Text und Werte, JetBrains Mono für CAN-IDs und Zeitstempel |

## Bedienung

- **Drehencoder:** Drehen wählt das nächste Element, Drücken öffnet, langes Drücken (1 s) führt zur Übersicht.
- **Node-Fenster:** ◂ ▸ blättern durch Node 1–5.
- **Touch:** Jede Kachel, jeder Tab und jeder Filter ist antippbar.
- **Galerie:** Startet als Bildschirmschoner nach der eingestellten Zeit. Eine Störung beendet die Galerie sofort und öffnet das Fehlerfenster.

## Fenster

### 1 · Start
Statusbanner, aktive Knoten, CAN-Bus, aktive Fehler und Uhrzeit. Bei einer Störung wird das Banner rot, der Knopf führt direkt zum Fehlerfenster.

<p>
  <img src="../../bilder/tft_ver08_01_start.png" alt="Start im Normalbetrieb" width="320">
  <img src="../../bilder/tft_ver08_01b_start_stoerung.png" alt="Start bei Störung" width="320">
</p>

### 2 · Übersicht
Kennzahlen (Knoten, CAN-Bus, Buslast, Frames) und eine Karte pro Knoten mit Hauptwert und Statussymbol.

<img src="../../bilder/tft_ver08_02_uebersicht.png" alt="Übersicht" width="320">

### 3 · CAN-Trace
Zeit, CAN-ID, Node, Botschaft und Wert. Suche nach CAN-ID, Filter nach Node, Pause der Live-Anzeige. Fehlerframes sind rot hinterlegt, normaler Verkehr bleibt neutral.

<img src="../../bilder/tft_ver08_03_can_trace.png" alt="CAN-Trace im Fehlerfall" width="320">

### 4–8 · Node-Fenster
Oben der Messwert groß, darunter Kommunikationsstatus und Diagnose. Details (CAN-ID, DLC, Zyklus, Timeout, Diagnose-ID) sind aufklappbar. Das Gateway-Fenster zeigt Knotenverfügbarkeit, Bus-Zustand, Fehlerzähler (TEC/REC) und Frame-Rate.

<p>
  <img src="../../bilder/tft_ver08_04_node1_licht.png" alt="Node 1 Licht" width="320">
  <img src="../../bilder/tft_ver08_05_node2_distanz.png" alt="Node 2 Distanz" width="320">
  <img src="../../bilder/tft_ver08_06_node3_klima.png" alt="Node 3 Klima" width="320">
  <img src="../../bilder/tft_ver08_07_node4_bewegung.png" alt="Node 4 Bewegung" width="320">
  <img src="../../bilder/tft_ver08_08_node5_gateway.png" alt="Node 5 Gateway im Fehlerfall" width="320">
</p>

### 9–10 · Fehlerfenster
Beantwortet vier Fragen: Was ist ausgefallen? Welcher Knoten? Wann kam die letzte gültige Botschaft? Was ist zu prüfen? Mit direktem Sprung zum CAN-Trace.

<p>
  <img src="../../bilder/tft_ver08_09_fehler_node2_timeout.png" alt="Fehler: Timeout Node 2" width="320">
  <img src="../../bilder/tft_ver08_10_fehler_node3_sensor.png" alt="Fehler: Sensorfehler Node 3" width="320">
</p>

### 11 · Einstellungen
Galerie, Helligkeit, Bildschirmschoner, Bildwechsel, Timeouts und WLAN-Status. Die Galerie-Bilder lassen sich einzeln ein- und ausschalten.

<img src="../../bilder/tft_ver08_11_einstellungen.png" alt="Einstellungen" width="320">

### 12 · Galerie
Bildschirmschoner mit 13 Kunstwerken: Überblendung, Titel, Bildnummer, automatischer Wechsel und Blättern vor/zurück. Der Systemzustand bleibt oben links sichtbar. Bei einer Störung bricht die Galerie ab.

<p>
  <img src="../../bilder/tft_ver08_12_galerie.png" alt="Galerie" width="320">
  <img src="../../bilder/tft_ver08_12b_galerie_stoerung.png" alt="Galerie bricht bei Störung ab" width="320">
</p>

## Kunstwerke

Alle Bilder im UI sind Gemälde von Prince M'vuti Kindu. Jeder Knoten hat ein eigenes Bild als Erkennungszeichen:

| Fenster | Bild (Arbeitstitel) |
|---|---|
| Start | Der silberne Krieger |
| Node 1 · Licht | Kopftuch auf Orange |
| Node 2 · Distanz | Profil in Rosa |
| Node 3 · Klima | Blütenmeer |
| Node 4 · Bewegung | Profil auf Türkis |
| Node 5 · Gateway | Die Trägerin |
| Galerie | alle 13 Bilder |

## Umsetzung (Phase 4)

Der Entwurf ist die Vorlage für die Gateway-Firmware in Phase 4 (LVGL auf ESP32-S3). Offene Punkte für die Umsetzung:

- Bilder vorab auf die Zielgröße zuschneiden und als RGB565 ablegen.
- Schriften mit `lv_font_conv` nur in den benötigten Größen und Zeichen erzeugen (inkl. ÄÖÜß, ° und ·).
- Galerie-Abbruch bei Störung in der Firmware als feste Regel umsetzen.
