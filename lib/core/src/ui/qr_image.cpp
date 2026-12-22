// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/qr_image.h"

#include <algorithm>

namespace rc {

int qrModulePx(int modules, int w, int h) {
  const int side = modules + 2 * kQrQuiet;
  if (side <= 0) return 0;
  return std::max(0, std::min(w, h) / side);
}

bool qrDark(const uint8_t* bits, int size, int x, int y) {
  if (x < 0 || y < 0 || x >= size || y >= size) return false;
  const int stride = (size + 7) / 8;
  return (bits[y * stride + x / 8] >> (7 - x % 8)) & 1;
}

}  // namespace rc
