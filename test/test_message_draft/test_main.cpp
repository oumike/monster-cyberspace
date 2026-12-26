// SPDX-License-Identifier: GPL-3.0-or-later
#include <unity.h>

#include <string>

#include "chat/message_draft.h"

using namespace rc;

void setUp() {}
void tearDown() {}

static std::string lines(int n, const std::string& line = "x") {
  std::string s;
  for (int i = 0; i < n; ++i) s += (i ? "\n" : "") + line;
  return s;
}

void test_text_limits() {
  TEST_ASSERT_NULL(messageError("hello"));
  TEST_ASSERT_NULL(messageError(lines(10)));
  TEST_ASSERT_EQUAL_STRING("At most 10 lines", messageError(lines(11)));
  TEST_ASSERT_NULL(messageError(std::string(2048, 'a')));
  TEST_ASSERT_EQUAL_STRING("Too long: at most 2048 bytes", messageError(std::string(2049, 'a')));
  TEST_ASSERT_EQUAL_STRING("Nothing to send", messageError(""));
  TEST_ASSERT_EQUAL_STRING("Nothing to send", messageError(" \n \n"));
}

// The server collapses a run of blank lines to one.
void test_blank_runs_count_once() {
  TEST_ASSERT_NULL(messageError("a\n\n\n\n\n\n\n\n\n\n\n\nb"));
  TEST_ASSERT_NULL(messageError(lines(10) + "\n\n\n"));
}

void test_art_command() {
  TEST_ASSERT_TRUE(isArtCommand("/art\n x"));
  TEST_ASSERT_TRUE(isArtCommand("/ART x"));
  TEST_ASSERT_TRUE(isArtCommand("/art"));
  TEST_ASSERT_FALSE(isArtCommand("/artful"));
  TEST_ASSERT_FALSE(isArtCommand("say /art"));
}

void test_art_limits() {
  TEST_ASSERT_NULL(messageError("/art\n" + lines(25)));
  TEST_ASSERT_EQUAL_STRING("Art: at most 25 lines", messageError("/art\n" + lines(26)));
  TEST_ASSERT_NULL(messageError("/art\n" + std::string(80, '#')));
  TEST_ASSERT_EQUAL_STRING("Art: at most 80 columns", messageError("/art\n" + std::string(81, '#')));
  std::string wide;
  for (int i = 0; i < 80; ++i) wide += "\xE2\x96\x88";  // columns, not bytes
  TEST_ASSERT_NULL(messageError("/art\n" + wide));
  TEST_ASSERT_EQUAL_STRING("Put the art under /art", messageError("/art"));
  TEST_ASSERT_EQUAL_STRING("Put the art under /art", messageError("/art\n  \n"));
}

void test_to_send() {
  TEST_ASSERT_EQUAL_STRING("a\nb", messageToSend("a\nb\n\n ").c_str());
  TEST_ASSERT_EQUAL_STRING("/art\n  /\\\n /  \\", messageToSend("/art\n  /\\\n /  \\\n").c_str());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_text_limits);
  RUN_TEST(test_blank_runs_count_once);
  RUN_TEST(test_art_command);
  RUN_TEST(test_art_limits);
  RUN_TEST(test_to_send);
  return UNITY_END();
}
