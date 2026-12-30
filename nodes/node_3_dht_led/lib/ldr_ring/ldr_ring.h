#pragma once

// CAN-Guard - Stufenlogik des LED-Rings an Node 3
//
// Bewusst ohne Arduino.h: laeuft auf dem Mikrocontroller und
// in der nativen Testumgebung (pio test -e native).
//
// Grundlage: docs/message_catalog.md, Abschnitt 8

#include <stdint.h>

namespace ldr_ring {

// Ersatzbetrieb ohne gueltigen Frame 0x101: 8 LEDs
constexpr uint8_t FALLBACK_LEVEL = 2;

constexpr uint8_t MAX_LEVEL = 4;
constexpr uint16_t HYSTERESIS_DIGITS = 20;

// Stufe 0-4 aus dem LDR-Wert (0-1023, kleinerer Wert = mehr LEDs).
// Wert faellt: Wechsel sofort an der Grenze (<=).
// Wert steigt: Wechsel erst, wenn die Grenze um mehr als
//              HYSTERESIS_DIGITS ueberschritten ist.
// previousLevel = 0: ohne Hysterese auswerten.
uint8_t levelFromLdr(uint16_t ldr, uint8_t previousLevel);

// Anzahl leuchtender LEDs je Stufe: 0 / 4 / 8 / 12 / 16
uint8_t ledCount(uint8_t level);

}  // namespace ldr_ring
