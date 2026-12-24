// SPDX-License-Identifier: GPL-3.0-or-later
#include <unity.h>

#include <string>

#include "lora/lora_config.h"

using namespace rc;
using namespace rc::lora;

void setUp() {}
void tearDown() {}

void test_key_from_b64() {
  Key k;
  // 32 bytes 0..31
  TEST_ASSERT_TRUE(keyFromB64("AAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh8=", k));
  TEST_ASSERT_EQUAL_HEX8(0, k[0]);
  TEST_ASSERT_EQUAL_HEX8(31, k[31]);
  TEST_ASSERT_FALSE(keyFromB64("AAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHg==", k));     // 31
  TEST_ASSERT_FALSE(keyFromB64("AAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh8g", k));     // 33
  TEST_ASSERT_FALSE(keyFromB64("AAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh!=", k));     // bad char
  TEST_ASSERT_FALSE(keyFromB64("", k));
}

void test_near_busy_preset() {
  TEST_ASSERT_TRUE(nearBusyPreset(906.5f));
  TEST_ASSERT_TRUE(nearBusyPreset(910.9f));
  TEST_ASSERT_FALSE(nearBusyPreset(925.0f));
  TEST_ASSERT_FALSE(nearBusyPreset(906.3f));
}

void test_valid_radio() {
  LoraSettings ok;
  std::string err;
  TEST_ASSERT_TRUE(validRadio(ok, err));
  LoraSettings s = ok;
  s.mhz = 930.0f;
  TEST_ASSERT_FALSE(validRadio(s, err));
  TEST_ASSERT_EQUAL_STRING("LoRa frequency: 902 to 928 MHz", err.c_str());
  s = ok;
  s.bwKhz = 100.0f;
  TEST_ASSERT_FALSE(validRadio(s, err));
  TEST_ASSERT_EQUAL_STRING("LoRa bandwidth: 62.5, 125, 250 or 500 kHz", err.c_str());
  s = ok;
  s.sf = 6;
  TEST_ASSERT_FALSE(validRadio(s, err));
  TEST_ASSERT_EQUAL_STRING("LoRa spreading factor: 7 to 12", err.c_str());
  s = ok;
  s.cr = 9;
  TEST_ASSERT_FALSE(validRadio(s, err));
  s = ok;
  s.txDbm = 23;
  TEST_ASSERT_FALSE(validRadio(s, err));
  s = ok;
  s.catchup = 51;
  TEST_ASSERT_FALSE(validRadio(s, err));
  TEST_ASSERT_EQUAL_STRING("LoRa catch-up: 0 to 50 messages", err.c_str());
  s = ok;
  s.bwKhz = 62.5f;
  s.catchup = 0;
  TEST_ASSERT_TRUE(validRadio(s, err));
}

void test_parse_decimal() {
  float f;
  TEST_ASSERT_TRUE(parseDecimal("925.000", f));
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 925.0f, f);
  TEST_ASSERT_TRUE(parseDecimal("62.5", f));
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 62.5f, f);
  TEST_ASSERT_TRUE(parseDecimal("125", f));
  TEST_ASSERT_FALSE(parseDecimal("", f));
  TEST_ASSERT_FALSE(parseDecimal("9.2.5", f));
  TEST_ASSERT_FALSE(parseDecimal("-1", f));
  TEST_ASSERT_FALSE(parseDecimal("12a", f));
  TEST_ASSERT_FALSE(parseDecimal(".", f));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_key_from_b64);
  RUN_TEST(test_near_busy_preset);
  RUN_TEST(test_valid_radio);
  RUN_TEST(test_parse_decimal);
  return UNITY_END();
}
