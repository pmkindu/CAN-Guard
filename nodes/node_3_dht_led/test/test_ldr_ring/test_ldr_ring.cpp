// Native Unit-Tests der LED-Ring-Stufen von Node 3.
// Aufruf: pio test -d nodes/node_3_dht_led -e native
//
// Grundlage: docs/message_catalog.md, Abschnitt 8

#include <ldr_ring.h>
#include <unity.h>

using namespace ldr_ring;

void setUp(void) {}
void tearDown(void) {}

// LEDs ohne Vorgeschichte (keine Hysterese)
static uint8_t leds(uint16_t ldr) {
  return ledCount(levelFromLdr(ldr, 0));
}

void test_grenze_800(void) {
  TEST_ASSERT_EQUAL_UINT8(4, leds(799));
  TEST_ASSERT_EQUAL_UINT8(4, leds(800));
  TEST_ASSERT_EQUAL_UINT8(0, leds(801));
}

void test_grenze_600(void) {
  TEST_ASSERT_EQUAL_UINT8(8, leds(599));
  TEST_ASSERT_EQUAL_UINT8(8, leds(600));
  TEST_ASSERT_EQUAL_UINT8(4, leds(601));
}

void test_grenze_400(void) {
  TEST_ASSERT_EQUAL_UINT8(12, leds(399));
  TEST_ASSERT_EQUAL_UINT8(12, leds(400));
  TEST_ASSERT_EQUAL_UINT8(8, leds(401));
}

void test_grenze_200(void) {
  TEST_ASSERT_EQUAL_UINT8(16, leds(199));
  TEST_ASSERT_EQUAL_UINT8(16, leds(200));
  TEST_ASSERT_EQUAL_UINT8(12, leds(201));
}

void test_randwerte_adc(void) {
  TEST_ASSERT_EQUAL_UINT8(16, leds(0));
  TEST_ASSERT_EQUAL_UINT8(0, leds(1023));
}

// Wert steigt: Stufe bleibt bis Grenze + 20 stehen
void test_hysterese_haelt_stufe(void) {
  TEST_ASSERT_EQUAL_UINT8(4, levelFromLdr(220, 4));
  TEST_ASSERT_EQUAL_UINT8(3, levelFromLdr(221, 4));

  TEST_ASSERT_EQUAL_UINT8(3, levelFromLdr(420, 3));
  TEST_ASSERT_EQUAL_UINT8(2, levelFromLdr(421, 3));

  TEST_ASSERT_EQUAL_UINT8(2, levelFromLdr(620, 2));
  TEST_ASSERT_EQUAL_UINT8(1, levelFromLdr(621, 2));

  TEST_ASSERT_EQUAL_UINT8(1, levelFromLdr(820, 1));
  TEST_ASSERT_EQUAL_UINT8(0, levelFromLdr(821, 1));
}

// Wert faellt: Wechsel sofort an der Grenze
void test_fallender_wert_ohne_verzoegerung(void) {
  TEST_ASSERT_EQUAL_UINT8(1, levelFromLdr(601, 1));
  TEST_ASSERT_EQUAL_UINT8(2, levelFromLdr(600, 1));
  TEST_ASSERT_EQUAL_UINT8(4, levelFromLdr(200, 3));
}

void test_kein_flackern_an_der_grenze(void) {
  const uint16_t rauschen[] = {600, 605, 598, 612, 601, 619, 600};
  uint8_t level = levelFromLdr(590, 0);

  for (uint8_t i = 0; i < 7; i++) {
    level = levelFromLdr(rauschen[i], level);
    TEST_ASSERT_EQUAL_UINT8(2, level);
  }
}

void test_grosser_sprung_ueber_mehrere_stufen(void) {
  TEST_ASSERT_EQUAL_UINT8(0, levelFromLdr(1000, 4));
  TEST_ASSERT_EQUAL_UINT8(4, levelFromLdr(50, 0));
}

void test_ersatzbetrieb_8_leds(void) {
  TEST_ASSERT_EQUAL_UINT8(8, ledCount(FALLBACK_LEVEL));
}

void test_ungueltige_stufe_wird_begrenzt(void) {
  TEST_ASSERT_EQUAL_UINT8(16, ledCount(255));
  TEST_ASSERT_EQUAL_UINT8(1, levelFromLdr(700, 255));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_grenze_800);
  RUN_TEST(test_grenze_600);
  RUN_TEST(test_grenze_400);
  RUN_TEST(test_grenze_200);
  RUN_TEST(test_randwerte_adc);
  RUN_TEST(test_hysterese_haelt_stufe);
  RUN_TEST(test_fallender_wert_ohne_verzoegerung);
  RUN_TEST(test_kein_flackern_an_der_grenze);
  RUN_TEST(test_grosser_sprung_ueber_mehrere_stufen);
  RUN_TEST(test_ersatzbetrieb_8_leds);
  RUN_TEST(test_ungueltige_stufe_wird_begrenzt);
  return UNITY_END();
}
