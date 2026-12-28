#pragma once

// CAN-Guard - Dekodierung der CAN-Botschaften fuer Node 5
//
// Bewusst ohne Arduino.h: laeuft auf dem Mikrocontroller und
// in der nativen Testumgebung (pio test -e native).
//
// Grundlage: docs/message_catalog.md und dbc/can_guard_network.dbc
// Byte-Reihenfolge: Little Endian (Low-Byte zuerst)

#include <stdint.h>

namespace can_decoder {

constexpr uint32_t ID_NODE1 = 0x101;
constexpr uint32_t ID_NODE2 = 0x102;
constexpr uint32_t ID_NODE3_S1 = 0x103;
constexpr uint32_t ID_NODE3_S2 = 0x104;
constexpr uint32_t ID_NODE3_S3 = 0x105;
constexpr uint32_t ID_NODE4 = 0x106;
constexpr uint32_t ID_DIAG_NODE1 = 0x1F1;
constexpr uint32_t ID_DIAG_NODE4 = 0x1F4;

enum class Result : uint8_t {
  Ok,
  WrongLength,   // DLC passt nicht zum Nachrichtenkatalog
  InvalidValue   // Wert ausserhalb des Signalbereichs der DBC
};

// 0x101
struct Node1Data {
  bool switchPressed;
  uint16_t ldr;          // 0-1023
};

// 0x102
struct Node2Data {
  uint16_t distanceCm;   // 0-400
  bool echoValid;        // false = kein gueltiges Echo (Distanz 0)
};

// 0x103 / 0x104 / 0x105
struct ClimateData {
  int16_t temperature10; // Temperatur x 10 in Grad C
  uint16_t humidity10;   // relative Feuchte x 10 in %
  bool sensorOk;         // false = Werte nicht auswerten
};

// 0x106
struct MotionData {
  bool motion;
  bool sensorReady;      // false = Anlaufphase SR602
};

// Bei einem Ergebnis ungleich Ok bleibt "out" unveraendert.
Result decodeNode1(const uint8_t* data, uint8_t dlc, Node1Data& out);
Result decodeNode2(const uint8_t* data, uint8_t dlc, Node2Data& out);
Result decodeClimate(const uint8_t* data, uint8_t dlc, ClimateData& out);
Result decodeMotion(const uint8_t* data, uint8_t dlc, MotionData& out);

// true fuer alle Botschaften der Sensorknoten (0x101-0x106, 0x1F1-0x1F4)
bool isKnownId(uint32_t id);

}  // namespace can_decoder
