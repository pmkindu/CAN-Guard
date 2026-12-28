#include "can_decoder.h"

namespace can_decoder {

namespace {

constexpr uint16_t LDR_MAX = 1023;
constexpr uint16_t DISTANCE_MAX_CM = 400;
constexpr int16_t TEMPERATURE10_MIN = -200;
constexpr int16_t TEMPERATURE10_MAX = 600;
constexpr uint16_t HUMIDITY10_MAX = 1000;

// Little Endian: Low-Byte zuerst (Intel, @1 in der DBC)
uint16_t readU16(const uint8_t* data) {
  return static_cast<uint16_t>(
      data[0] | (static_cast<uint16_t>(data[1]) << 8));
}

}  // namespace

Result decodeNode1(const uint8_t* data, uint8_t dlc, Node1Data& out) {
  if (dlc != 3) return Result::WrongLength;

  const uint16_t ldr = readU16(&data[1]);
  if (data[0] > 1 || ldr > LDR_MAX) return Result::InvalidValue;

  out.switchPressed = data[0] == 1;
  out.ldr = ldr;
  return Result::Ok;
}

Result decodeNode2(const uint8_t* data, uint8_t dlc, Node2Data& out) {
  if (dlc != 2) return Result::WrongLength;

  const uint16_t distance = readU16(&data[0]);
  if (distance > DISTANCE_MAX_CM) return Result::InvalidValue;

  out.distanceCm = distance;
  out.echoValid = distance != 0;
  return Result::Ok;
}

Result decodeClimate(const uint8_t* data, uint8_t dlc, ClimateData& out) {
  if (dlc != 5) return Result::WrongLength;
  if (data[4] > 1) return Result::InvalidValue;

  // Status 1 = Sensorfehler: Messwerte nicht auswerten.
  if (data[4] == 1) {
    out.temperature10 = 0;
    out.humidity10 = 0;
    out.sensorOk = false;
    return Result::Ok;
  }

  const int16_t temperature = static_cast<int16_t>(readU16(&data[0]));
  const uint16_t humidity = readU16(&data[2]);

  if (temperature < TEMPERATURE10_MIN || temperature > TEMPERATURE10_MAX ||
      humidity > HUMIDITY10_MAX) {
    return Result::InvalidValue;
  }

  out.temperature10 = temperature;
  out.humidity10 = humidity;
  out.sensorOk = true;
  return Result::Ok;
}

Result decodeMotion(const uint8_t* data, uint8_t dlc, MotionData& out) {
  if (dlc != 2) return Result::WrongLength;
  if (data[0] > 1 || data[1] > 1) return Result::InvalidValue;

  out.motion = data[0] == 1;
  out.sensorReady = data[1] == 0;
  return Result::Ok;
}

bool isKnownId(uint32_t id) {
  return (id >= ID_NODE1 && id <= ID_NODE4) ||
         (id >= ID_DIAG_NODE1 && id <= ID_DIAG_NODE4);
}

}  // namespace can_decoder
