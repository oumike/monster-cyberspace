// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

#include "lvui/views/cell_text.h"
#include "lvui/views/qr_image.h"

namespace rc {

// A page of wrapped text lines and a QR code made ahead of time (About,
// Sign up): the code under the text, or beside it in the right half,
// whichever draws it bigger; hidden when it fits neither.
enum class QrTone : uint8_t { Title, Normal, Dim };
struct QrPageLine {
  const char* text;
  QrTone tone;
  bool gapBefore;  // a blank row above it
};
void syncQrPage(lvui::CellText& text, lvui::QrImage& qr, const QrPageLine* lines, int count, const uint8_t* bits,
                int size);

}  // namespace rc
