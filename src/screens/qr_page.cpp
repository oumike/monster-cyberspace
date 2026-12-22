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

// The rows the lines take wrapped to `width` columns, blank rows included.
int textRows(const QrPageLine* lines, int count, int width) {
  int n = 0;
  for (int i = 0; i < count; ++i)
    n += (lines[i].gapBefore ? 1 : 0) + int(wrapText(utf8ToU32(lines[i].text), width, width).size());
  return n;
}

}  // namespace

void syncQrPage(lvui::CellText& text, lvui::QrImage& qr, const QrPageLine* lines, int count, const uint8_t* bits,
                int size) {
  const Theme& t = lvui::currentTheme();
  const lvui::Cell c = text.cell();
  const int cols = text.cols(), bottom = text.rows() - 1;
  const int width = std::max(1, cols - 2), top = 1;

  const int belowRows = textRows(lines, count, width);
  const int pxBelow = qrModulePx(size, width * c.w, (bottom - top - belowRows) * c.h);
  const int pxSide = qrModulePx(size, (cols / 2) * c.w, (bottom - top) * c.h);
  const bool side = pxSide > pxBelow;
  const int px = side ? pxSide : pxBelow;
  const int qrSide = (size + 2 * kQrQuiet) * px;
  const int textW = side ? std::max(1, cols - 3 - (qrSide + c.w - 1) / c.w) : width;

  text.begin();
  int r = top;
  for (int i = 0; i < count; ++i) {
    if (lines[i].gapBefore) ++r;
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
