// Native Unit-Tests der Dekodierung von Node 5.
// Aufruf: pio test -d nodes/node_5_gateway -e native
//
// Die Beispiel-Bytes stammen aus docs/message_catalog.md.

#include <can_decoder.h>
#include <unity.h>

using namespace can_decoder;

void setUp(void) {}
void tearDown(void) {}

static void expectResult(Result expected, Result actual) {
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(expected),
                          static_cast<uint8_t>(actual));
}

// -------------------- 0x101 Schalter und LDR --------------------

void test_node1_katalogbeispiel(void) {
  const uint8_t data[] = {0x01, 0xEE, 0x02};
  Node1Data out = {};
  expectResult(Result::Ok, decodeNode1(data, 3, out));
  TEST_ASSERT_TRUE(out.switchPressed);
  TEST_ASSERT_EQUAL_UINT16(750, out.ldr);
}

void test_node1_grenzwerte_ldr(void) {
  Node1Data out = {};
  const uint8_t minimum[] = {0x00, 0x00, 0x00};
  expectResult(Result::Ok, decodeNode1(minimum, 3, out));
  TEST_ASSERT_FALSE(out.switchPressed);
  TEST_ASSERT_EQUAL_UINT16(0, out.ldr);

  const uint8_t maximum[] = {0x00, 0xFF, 0x03};
  expectResult(Result::Ok, decodeNode1(maximum, 3, out));
  TEST_ASSERT_EQUAL_UINT16(1023, out.ldr);

  const uint8_t zuGross[] = {0x00, 0x00, 0x04};
  expectResult(Result::InvalidValue, decodeNode1(zuGross, 3, out));
}

void test_node1_ungueltiger_schalterwert(void) {
  const uint8_t data[] = {0x02, 0x00, 0x00};
  Node1Data out = {};
  expectResult(Result::InvalidValue, decodeNode1(data, 3, out));
}

// -------------------- 0x102 Distanz --------------------

void test_node2_katalogbeispiel(void) {
  const uint8_t data[] = {0x91, 0x00};
  Node2Data out = {};
  expectResult(Result::Ok, decodeNode2(data, 2, out));
  TEST_ASSERT_EQUAL_UINT16(145, out.distanceCm);
  TEST_ASSERT_TRUE(out.echoValid);
}

void test_node2_low_byte_zuerst(void) {
  // 300 cm = 0x012C belegt beide Bytes
  const uint8_t data[] = {0x2C, 0x01};
  Node2Data out = {};
  expectResult(Result::Ok, decodeNode2(data, 2, out));
  TEST_ASSERT_EQUAL_UINT16(300, out.distanceCm);
}

void test_node2_kein_echo(void) {
  const uint8_t data[] = {0x00, 0x00};
  Node2Data out = {};
  expectResult(Result::Ok, decodeNode2(data, 2, out));
  TEST_ASSERT_EQUAL_UINT16(0, out.distanceCm);
  TEST_ASSERT_FALSE(out.echoValid);
}

void test_node2_grenzwert_400_cm(void) {
  Node2Data out = {};
  const uint8_t maximum[] = {0x90, 0x01};
  expectResult(Result::Ok, decodeNode2(maximum, 2, out));
  TEST_ASSERT_EQUAL_UINT16(400, out.distanceCm);

  const uint8_t zuGross[] = {0x91, 0x01};
  expectResult(Result::InvalidValue, decodeNode2(zuGross, 2, out));
}

// -------------------- 0x103-0x105 Klima --------------------

void test_klima_katalogbeispiel(void) {
  const uint8_t data[] = {0xC8, 0x00, 0x58, 0x02, 0x00};
  ClimateData out = {};
  expectResult(Result::Ok, decodeClimate(data, 5, out));
  TEST_ASSERT_TRUE(out.sensorOk);
  TEST_ASSERT_EQUAL_INT16(200, out.temperature10);
  TEST_ASSERT_EQUAL_UINT16(600, out.humidity10);
}

void test_klima_negative_temperatur(void) {
  // -5,5 Grad C = -55 = 0xFFC9
  const uint8_t data[] = {0xC9, 0xFF, 0x58, 0x02, 0x00};
  ClimateData out = {};
  expectResult(Result::Ok, decodeClimate(data, 5, out));
  TEST_ASSERT_EQUAL_INT16(-55, out.temperature10);
}

void test_klima_sensorfehler(void) {
  // Status 1: Messwerte duerfen nicht ausgewertet werden
  const uint8_t data[] = {0xC8, 0x00, 0x58, 0x02, 0x01};
  ClimateData out = {};
  expectResult(Result::Ok, decodeClimate(data, 5, out));
  TEST_ASSERT_FALSE(out.sensorOk);
  TEST_ASSERT_EQUAL_INT16(0, out.temperature10);
  TEST_ASSERT_EQUAL_UINT16(0, out.humidity10);
}

void test_klima_grenzwerte(void) {
  ClimateData out = {};
  const uint8_t minimum[] = {0x38, 0xFF, 0x00, 0x00, 0x00};   // -20,0 / 0,0
  expectResult(Result::Ok, decodeClimate(minimum, 5, out));
  TEST_ASSERT_EQUAL_INT16(-200, out.temperature10);

  const uint8_t maximum[] = {0x58, 0x02, 0xE8, 0x03, 0x00};   // 60,0 / 100,0
  expectResult(Result::Ok, decodeClimate(maximum, 5, out));
  TEST_ASSERT_EQUAL_INT16(600, out.temperature10);
  TEST_ASSERT_EQUAL_UINT16(1000, out.humidity10);

  const uint8_t zuKalt[] = {0x37, 0xFF, 0x00, 0x00, 0x00};    // -20,1
  expectResult(Result::InvalidValue, decodeClimate(zuKalt, 5, out));

  const uint8_t zuHeiss[] = {0x59, 0x02, 0x00, 0x00, 0x00};   // 60,1
  expectResult(Result::InvalidValue, decodeClimate(zuHeiss, 5, out));

  const uint8_t zuFeucht[] = {0xC8, 0x00, 0xE9, 0x03, 0x00};  // 100,1
  expectResult(Result::InvalidValue, decodeClimate(zuFeucht, 5, out));
}

void test_klima_ungueltiger_status(void) {
  const uint8_t data[] = {0xC8, 0x00, 0x58, 0x02, 0x02};
  ClimateData out = {};
  expectResult(Result::InvalidValue, decodeClimate(data, 5, out));
}

// -------------------- 0x106 Bewegung --------------------

void test_bewegung_katalogbeispiel(void) {
  const uint8_t data[] = {0x01, 0x00};
  MotionData out = {};
  expectResult(Result::Ok, decodeMotion(data, 2, out));
  TEST_ASSERT_TRUE(out.motion);
  TEST_ASSERT_TRUE(out.sensorReady);
}

void test_bewegung_anlaufphase(void) {
  const uint8_t data[] = {0x00, 0x01};
  MotionData out = {};
  expectResult(Result::Ok, decodeMotion(data, 2, out));
  TEST_ASSERT_FALSE(out.motion);
  TEST_ASSERT_FALSE(out.sensorReady);
}

void test_bewegung_ungueltige_werte(void) {
  MotionData out = {};
  const uint8_t bewegung[] = {0x02, 0x00};
  expectResult(Result::InvalidValue, decodeMotion(bewegung, 2, out));
  const uint8_t status[] = {0x00, 0x02};
  expectResult(Result::InvalidValue, decodeMotion(status, 2, out));
}

// -------------------- Allgemein --------------------

void test_falsche_laenge(void) {
  const uint8_t data[8] = {};
  Node1Data n1 = {};
  Node2Data n2 = {};
  ClimateData klima = {};
  MotionData bewegung = {};

  expectResult(Result::WrongLength, decodeNode1(data, 2, n1));
  expectResult(Result::WrongLength, decodeNode1(data, 8, n1));
  expectResult(Result::WrongLength, decodeNode2(data, 1, n2));
  expectResult(Result::WrongLength, decodeNode2(data, 3, n2));
  // Altes Layout ohne Status-Byte
  expectResult(Result::WrongLength, decodeClimate(data, 4, klima));
  expectResult(Result::WrongLength, decodeMotion(data, 1, bewegung));
}

void test_ausgabe_bleibt_bei_fehler_unveraendert(void) {
  const uint8_t data[] = {0x91, 0x01};   // 401 cm
  Node2Data out = {123, true};
  expectResult(Result::InvalidValue, decodeNode2(data, 2, out));
  TEST_ASSERT_EQUAL_UINT16(123, out.distanceCm);
  TEST_ASSERT_TRUE(out.echoValid);
}

void test_bekannte_ids(void) {
  TEST_ASSERT_FALSE(isKnownId(0x100));
  TEST_ASSERT_TRUE(isKnownId(0x101));
  TEST_ASSERT_TRUE(isKnownId(0x106));
  TEST_ASSERT_FALSE(isKnownId(0x107));
  TEST_ASSERT_FALSE(isKnownId(0x1F0));
  TEST_ASSERT_TRUE(isKnownId(0x1F1));
  TEST_ASSERT_TRUE(isKnownId(0x1F4));
  TEST_ASSERT_FALSE(isKnownId(0x1FF));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_node1_katalogbeispiel);
  RUN_TEST(test_node1_grenzwerte_ldr);
  RUN_TEST(test_node1_ungueltiger_schalterwert);
  RUN_TEST(test_node2_katalogbeispiel);
  RUN_TEST(test_node2_low_byte_zuerst);
  RUN_TEST(test_node2_kein_echo);
  RUN_TEST(test_node2_grenzwert_400_cm);
  RUN_TEST(test_klima_katalogbeispiel);
  RUN_TEST(test_klima_negative_temperatur);
  RUN_TEST(test_klima_sensorfehler);
  RUN_TEST(test_klima_grenzwerte);
  RUN_TEST(test_klima_ungueltiger_status);
  RUN_TEST(test_bewegung_katalogbeispiel);
  RUN_TEST(test_bewegung_anlaufphase);
  RUN_TEST(test_bewegung_ungueltige_werte);
  RUN_TEST(test_falsche_laenge);
  RUN_TEST(test_ausgabe_bleibt_bei_fehler_unveraendert);
  RUN_TEST(test_bekannte_ids);
  return UNITY_END();
}
