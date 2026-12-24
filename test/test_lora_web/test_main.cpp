// SPDX-License-Identifier: GPL-3.0-or-later
#include <ArduinoJson.h>
#include <unity.h>

#include <string>

#include "lora/lora_web.h"

using namespace rc;
using namespace rc::lora;

void setUp() {}
void tearDown() {}

// 32 zero bytes.
static const char* kKey = "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA=";

struct Out {
  std::string err;
  ChatSourceKind src = ChatSourceKind::Internet;
  LoraSettings l;
  bool changed = false;
};

static Out parse(const char* json, ChatSourceKind src = ChatSourceKind::Internet, const LoraSettings& l = {}) {
  JsonDocument d;
  deserializeJson(d, json);
  Out o;
  o.src = src;
  o.l = l;
  o.err = parseLoraJson(d.as<JsonVariantConst>(), o.src, o.l, o.changed);
  return o;
}

void test_empty_object_changes_nothing() {
  Out o = parse("{}");
  TEST_ASSERT_EQUAL_STRING("", o.err.c_str());
  TEST_ASSERT_FALSE(o.changed);
}

void test_same_values_are_not_a_change() {
  Out o = parse(R"({"chatSource":"internet","mhz":"925","bwKhz":125,"sf":9,"cr":5,"txDbm":20,"catchup":10,"key":""})");
  TEST_ASSERT_EQUAL_STRING("", o.err.c_str());
  TEST_ASSERT_FALSE(o.changed);
}

void test_chat_source_lora_is_a_change() {
  Out o = parse(R"({"chatSource":"lora"})");
  TEST_ASSERT_EQUAL_STRING("", o.err.c_str());
  TEST_ASSERT_TRUE(o.src == ChatSourceKind::Lora);
  TEST_ASSERT_TRUE(o.changed);
}

void test_bad_chat_source_rejected() {
  Out o = parse(R"({"chatSource":"radio"})");
  TEST_ASSERT_EQUAL_STRING("Chat source: internet or lora", o.err.c_str());
}

void test_frequency_as_text_or_number() {
  Out a = parse(R"({"mhz":"923.125"})");
  TEST_ASSERT_EQUAL_STRING("", a.err.c_str());
  TEST_ASSERT_FLOAT_WITHIN(0.0005f, 923.125f, a.l.mhz);
  TEST_ASSERT_TRUE(a.changed);
  Out b = parse(R"({"mhz":921.5})");
  TEST_ASSERT_FLOAT_WITHIN(0.0005f, 921.5f, b.l.mhz);
}

void test_frequency_out_of_band_rejected() {
  TEST_ASSERT_EQUAL_STRING("LoRa frequency: 902 to 928 MHz", parse(R"({"mhz":"868"})").err.c_str());
  TEST_ASSERT_EQUAL_STRING("LoRa frequency: 902 to 928 MHz", parse(R"({"mhz":"abc"})").err.c_str());
  TEST_ASSERT_EQUAL_STRING("LoRa frequency: 902 to 928 MHz", parse(R"({"mhz":true})").err.c_str());
}

void test_integer_fields_out_of_range_rejected() {
  TEST_ASSERT_EQUAL_STRING("LoRa spreading factor: 7 to 12", parse(R"({"sf":13})").err.c_str());
  TEST_ASSERT_EQUAL_STRING("LoRa spreading factor: 7 to 12", parse(R"({"sf":"9"})").err.c_str());
  TEST_ASSERT_EQUAL_STRING("LoRa coding rate: 5 to 8 (4/5 to 4/8)", parse(R"({"cr":300})").err.c_str());
  TEST_ASSERT_EQUAL_STRING("LoRa TX power: 2 to 22 dBm", parse(R"({"txDbm":-128})").err.c_str());
  TEST_ASSERT_EQUAL_STRING("LoRa catch-up: 0 to 50 messages", parse(R"({"catchup":-1})").err.c_str());
  TEST_ASSERT_EQUAL_STRING("LoRa catch-up: 0 to 50 messages", parse(R"({"catchup":256})").err.c_str());
}

void test_catchup_zero_allowed() {
  Out o = parse(R"({"catchup":0})");
  TEST_ASSERT_EQUAL_STRING("", o.err.c_str());
  TEST_ASSERT_EQUAL_UINT8(0, o.l.catchup);
  TEST_ASSERT_TRUE(o.changed);
}

void test_empty_key_keeps_saved_key() {
  LoraSettings l;
  l.keyB64 = kKey;
  Out o = parse(R"({"key":""})", ChatSourceKind::Internet, l);
  TEST_ASSERT_EQUAL_STRING(kKey, o.l.keyB64.c_str());
  TEST_ASSERT_FALSE(o.changed);
}

void test_new_key_saved() {
  Out o = parse(R"({"key":"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA="})");
  TEST_ASSERT_EQUAL_STRING("", o.err.c_str());
  TEST_ASSERT_EQUAL_STRING(kKey, o.l.keyB64.c_str());
  TEST_ASSERT_TRUE(o.changed);
}

void test_bad_key_rejected_and_not_kept() {
  Out o = parse(R"({"key":"short"})");
  TEST_ASSERT_EQUAL_STRING("LoRa key: 32 bytes in base64, or empty", o.err.c_str());
  TEST_ASSERT_TRUE(o.l.keyB64.empty());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_empty_object_changes_nothing);
  RUN_TEST(test_same_values_are_not_a_change);
  RUN_TEST(test_chat_source_lora_is_a_change);
  RUN_TEST(test_bad_chat_source_rejected);
  RUN_TEST(test_frequency_as_text_or_number);
  RUN_TEST(test_frequency_out_of_band_rejected);
  RUN_TEST(test_integer_fields_out_of_range_rejected);
  RUN_TEST(test_catchup_zero_allowed);
  RUN_TEST(test_empty_key_keeps_saved_key);
  RUN_TEST(test_new_key_saved);
  RUN_TEST(test_bad_key_rejected_and_not_kept);
  return UNITY_END();
}
