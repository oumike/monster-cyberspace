// SPDX-License-Identifier: GPL-3.0-or-later
#include <unity.h>

#include "about_qr.h"
#include "ui/qr_image.h"

void setUp() {}
void tearDown() {}

void test_module_px_largest_whole_fit() {
  // 25 modules + 8 of quiet zone = 33.
  TEST_ASSERT_EQUAL(4, rc::qrModulePx(25, 132, 132));
  TEST_ASSERT_EQUAL(4, rc::qrModulePx(25, 140, 135));
  TEST_ASSERT_EQUAL(1, rc::qrModulePx(25, 33, 33));
  TEST_ASSERT_EQUAL(0, rc::qrModulePx(25, 32, 200));
  TEST_ASSERT_EQUAL(0, rc::qrModulePx(25, 200, 0));
}

void test_dark_reads_padded_rows() {
  // 9 modules: rows are 2 bytes. Row 0 dark at x 0 and 8, row 1 dark at x 1.
  const uint8_t bits[] = {0x80, 0x80, 0x40, 0x00};
  TEST_ASSERT_TRUE(rc::qrDark(bits, 9, 0, 0));
  TEST_ASSERT_TRUE(rc::qrDark(bits, 9, 8, 0));
  TEST_ASSERT_FALSE(rc::qrDark(bits, 9, 1, 0));
  TEST_ASSERT_TRUE(rc::qrDark(bits, 9, 1, 1));
  TEST_ASSERT_FALSE(rc::qrDark(bits, 9, 0, 1));
  // Outside the grid: the quiet zone, light.
  TEST_ASSERT_FALSE(rc::qrDark(bits, 9, -1, 0));
  TEST_ASSERT_FALSE(rc::qrDark(bits, 9, 9, 0));
}

void test_about_grid_is_a_qr_code() {
  const int n = rc::about::kQrSize;
  TEST_ASSERT_TRUE(n >= 21 && (n - 21) % 4 == 0);
  // The finder patterns' outer corners.
  TEST_ASSERT_TRUE(rc::qrDark(rc::about::kQrBits, n, 0, 0));
  TEST_ASSERT_TRUE(rc::qrDark(rc::about::kQrBits, n, n - 1, 0));
  TEST_ASSERT_TRUE(rc::qrDark(rc::about::kQrBits, n, 0, n - 1));
  // Inside the top-left finder: dark ring, light ring, dark centre.
  TEST_ASSERT_FALSE(rc::qrDark(rc::about::kQrBits, n, 1, 1));
  TEST_ASSERT_TRUE(rc::qrDark(rc::about::kQrBits, n, 3, 3));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_module_px_largest_whole_fit);
  RUN_TEST(test_dark_reads_padded_rows);
  RUN_TEST(test_about_grid_is_a_qr_code);
  return UNITY_END();
}
