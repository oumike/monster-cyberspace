// SPDX-License-Identifier: GPL-3.0-or-later
#include "screens/qr_page.h"

#include <algorithm>
#include <string>

#include "lvui/styles.h"
#include "ui/qr_image.h"
#include "ui/wrap.h"
#include "util/utf8.h"

namespace rc {

namespace {

// The rows the lines take wrapped to `width` columns, with or without the blank rows.
int textRows(const QrPageLine* lines, int count, int width, bool gaps) {
  int n = 0;
  for (int i = 0; i < count; ++i)
    n += (gaps && lines[i].gapBefore ? 1 : 0) + int(wrapText(utf8ToU32(lines[i].text), width, width).size());
  return n;
}

}  // namespace

void syncQrPage(lvui::CellText& text, lvui::QrImage& qr, const QrPageLine* lines, int count, const uint8_t* bits,
                int size) {
  const Theme& t = lvui::currentTheme();
  const lvui::Cell c = text.cell();
  const int cols = text.cols(), bottom = text.rows() - 1;
  const int width = std::max(1, cols - 2), top = 1;

  const int avail = bottom - top;

  bool belowGaps = textRows(lines, count, width, true) <= avail;
  const int belowRows = textRows(lines, count, width, belowGaps);
  const int pxBelow = qrModulePx(size, width * c.w, (avail - belowRows) * c.h);

  // Beside the text: the biggest code whose narrower text still fits whole,
  // dropping the blank rows before shrinking the code.
  int pxSide = 0, sideW = width;
  bool sideGaps = true;
  for (int px = qrModulePx(size, (cols / 2) * c.w, avail * c.h); px > 0 && pxSide == 0; --px) {
    const int w = std::max(1, cols - 3 - ((size + 2 * kQrQuiet) * px + c.w - 1) / c.w);
    for (bool g : {true, false})
      if (textRows(lines, count, w, g) <= avail) {
        pxSide = px, sideW = w, sideGaps = g;
        break;
      }
  }
  const bool side = pxSide > pxBelow;
  const int px = side ? pxSide : pxBelow;
  const int qrSide = (size + 2 * kQrQuiet) * px;
  const int textW = side ? sideW : width;
  const bool gaps = side ? sideGaps : belowGaps;

  text.begin();
  int r = top;
  for (int i = 0; i < count; ++i) {
    if (gaps && lines[i].gapBefore) ++r;
    const uint16_t fg = lines[i].tone == QrTone::Title ? t.selectBg : lines[i].tone == QrTone::Dim ? t.dim : t.fg;
    for (const std::u32string& s : wrapText(utf8ToU32(lines[i].text), textW, textW))
      if (r < bottom) text.line(1, r++, s, fg, textW);
  }
  text.end();

  lvui::setHidden(qr.obj(), px == 0);
  if (px <= 0) return;
  qr.set(bits, size, px);
  const int areaW = cols * c.w;
  if (side) {
    const int y = top * c.h + ((bottom - top) * c.h - qrSide) / 2;
    lvui::place(qr.obj(), areaW - c.w - qrSide, y, qrSide, qrSide);
  } else {
    const int y = (top + belowRows) * c.h + ((bottom - top - belowRows) * c.h - qrSide) / 2;
    lvui::place(qr.obj(), (areaW - qrSide) / 2, y, qrSide, qrSide);
  }
}

}  // namespace rc
