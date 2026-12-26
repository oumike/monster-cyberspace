// SPDX-License-Identifier: GPL-3.0-or-later
#include <ArduinoJson.h>
#include <unity.h>

#include <cstring>
#include <set>
#include <string>

#include "people/account_settings.h"

using namespace rc;

void setUp() {}
void tearDown() {}

namespace {
int row(const char* key) {
  const auto& rows = accountRows();
  for (size_t i = 0; i < rows.size(); ++i)
    if (!std::strcmp(rows[i].key, key)) return int(i);
  return -1;
}
}  // namespace

void test_everything_defaults_on() {
  AccountSettings s;
  TEST_ASSERT_TRUE(parseAccountSettings("{\"data\":{}}", s));
  for (size_t i = 0; i < accountRows().size(); ++i) TEST_ASSERT_TRUE(accountGet(s, int(i)));
  TEST_ASSERT_FALSE(parseAccountSettings("{\"data\":[]}", s));
  TEST_ASSERT_FALSE(parseAccountSettings("nope", s));
}

void test_false_is_read() {
  AccountSettings s;
  TEST_ASSERT_TRUE(parseAccountSettings(
      "{\"data\":{\"filterNSFW\":false,\"showGuildPostsInFeed\":false,\"autoWatchOnReply\":false,"
      "\"notifications\":{\"poke\":false,\"reply\":true}}}", s));
  for (const char* k : {"filterNSFW", "showGuildPostsInFeed", "autoWatchOnReply", "poke"})
    TEST_ASSERT_FALSE(accountGet(s, row(k)));
  TEST_ASSERT_TRUE(accountGet(s, row("reply")));
  TEST_ASSERT_TRUE(accountGet(s, row("bookmark")));
}

void test_patch_sends_only_what_changed() {
  AccountSettings a;
  parseAccountSettings("{\"data\":{\"notifications\":{\"poke\":false}}}", a);
  AccountSettings b = a;
  TEST_ASSERT_EQUAL_STRING("", accountPatchJson(a, b).c_str());
  accountToggle(b, row("filterNSFW"));
  TEST_ASSERT_EQUAL_STRING("{\"filterNSFW\":false}", accountPatchJson(a, b).c_str());
  accountToggle(b, row("filterNSFW"));
  // Off and on again: nothing to send, though the key was missing before.
  accountToggle(b, row("reply"));
  accountToggle(b, row("reply"));
  TEST_ASSERT_EQUAL_STRING("", accountPatchJson(a, b).c_str());
}

void test_notices_are_sent_whole() {
  AccountSettings a;
  parseAccountSettings("{\"data\":{\"notifications\":{\"poke\":false,\"some_new_type\":false}}}", a);
  AccountSettings b = a;
  accountToggle(b, row("reply"));
  JsonDocument doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, accountPatchJson(a, b)));
  TEST_ASSERT_EQUAL(1, int(doc.as<JsonObject>().size()));
  TEST_ASSERT_EQUAL(3, int(doc["notifications"].size()));
  TEST_ASSERT_TRUE(doc["notifications"]["some_new_type"].is<bool>());
  TEST_ASSERT_FALSE(doc["notifications"]["some_new_type"].as<bool>());
  TEST_ASSERT_FALSE(doc["notifications"]["poke"].as<bool>());
  TEST_ASSERT_FALSE(doc["notifications"]["reply"].as<bool>());
}

void test_rows() {
  std::set<std::string> keys;
  for (const auto& r : accountRows()) {
    TEST_ASSERT_TRUE(keys.insert(r.key).second);
    TEST_ASSERT_TRUE(std::strlen(r.label) <= 26);  // fits a 30-column screen with its on/off
  }
  AccountSettings s;
  TEST_ASSERT_FALSE(accountGet(s, -1));
  accountToggle(s, 999);  // out of range: nothing
  TEST_ASSERT_EQUAL_STRING("", accountPatchJson(AccountSettings{}, s).c_str());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_everything_defaults_on);
  RUN_TEST(test_false_is_read);
  RUN_TEST(test_patch_sends_only_what_changed);
  RUN_TEST(test_notices_are_sent_whole);
  RUN_TEST(test_rows);
  return UNITY_END();
}
