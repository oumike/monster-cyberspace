// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

namespace rc {

// Light modules around a QR code, each side (the spec's quiet zone).
constexpr int kQrQuiet = 4;

// The largest whole number of pixels per module that fits a QR code of
// `modules` per side, with its quiet zone, in w x h; 0 when not even 1 fits.
int qrModulePx(int modules, int w, int h);

// Module (x, y) of a size x size grid packed row-major, MSB first, each row
// padded to a whole byte. Outside the grid is light.
bool qrDark(const uint8_t* bits, int size, int x, int y);

// Encodes text (byte mode, ECC low, versions 1–10) into qrDark's layout.
// False, with bits empty and size 0, when it is empty or too long.
bool qrToBits(std::string_view text, std::vector<uint8_t>& bits, int& size);

}  // namespace rc
