// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace rc {

// Light modules around a QR code, each side (the spec's quiet zone).
constexpr int kQrQuiet = 4;

// The largest whole number of pixels per module that fits a QR code of
// `modules` per side, with its quiet zone, in w x h; 0 when not even 1 fits.
int qrModulePx(int modules, int w, int h);

// Module (x, y) of a size x size grid packed row-major, MSB first, each row
// padded to a whole byte. Outside the grid is light.
bool qrDark(const uint8_t* bits, int size, int x, int y);

}  // namespace rc
