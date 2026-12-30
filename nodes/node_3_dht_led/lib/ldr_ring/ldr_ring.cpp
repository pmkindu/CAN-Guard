#include "ldr_ring.h"

namespace ldr_ring {

namespace {

// Obergrenze (<=) fuer Stufe 1 bis 4
constexpr uint16_t LIMIT[MAX_LEVEL] = {800, 600, 400, 200};
constexpr uint8_t LEDS_PER_LEVEL = 4;

}  // namespace

uint8_t levelFromLdr(uint16_t ldr, uint8_t previousLevel) {
  uint8_t level = 0;

  for (uint8_t i = 0; i < MAX_LEVEL; i++) {
    if (ldr <= LIMIT[i]) level = i + 1;
  }

  if (previousLevel > level && previousLevel <= MAX_LEVEL &&
      ldr <= LIMIT[previousLevel - 1] + HYSTERESIS_DIGITS) {
    level = previousLevel;
  }

  return level;
}

uint8_t ledCount(uint8_t level) {
  return (level > MAX_LEVEL ? MAX_LEVEL : level) * LEDS_PER_LEVEL;
}

}  // namespace ldr_ring
