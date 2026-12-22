// SPDX-License-Identifier: GPL-3.0-or-later
#include <algorithm>
#include <string>
#include <vector>

#include "about.h"
#include "about_qr.h"
#include "screens/lv_draw.h"
#include "screens/screens.h"
#include "ui/qr_image.h"
#include "ui/wrap.h"
#include "util/utf8.h"

namespace rc {

namespace {

struct Line {
  const char* text;
  bool dim;
};
constexpr Line kLines[] = {{RC_ABOUT_TITLE, false},  {RC_ABOUT_MAKER, false}, {RC_ABOUT_BLURB, false},
                           {RC_ABOUT_CYBERSPACE, true}, {RC_ABOUT_WEBSITE_LABEL, false}};

// The rows the text takes wrapped to `width` columns, a blank row before the website.
int textRows(int width) {
  int n = 1;
  for (const Line& l : kLines) n += int(wrapText(utf8ToU32(l.text), width, width).size());
  return n;
}

}  // namespace

void AboutScreen::onKey(const KeyEvent& k) {
  if (k.action == Action::Back || k.action == Action::Left || k.action == Action::Select)
    router::go(router::Id::Settings);
}

void AboutScreen::build(lv_obj_t* root) {
  v_.make(root);
  v_->text_.create(root);
  v_->qr_.create(root);
  v_->status_.create(root);
  v_->hint_.create(root);
  sync();
}

void AboutScreen::update(int64_t nowMs) {
  if (v_->gate_.due(v_->text_.obj(), nowMs)) sync();
}

void AboutScreen::sync() {
  const Theme& t = lvui::currentTheme();
  syncStatus(v_->status_, U"about", -1);
  const lvui::Cell c = v_->text_.cell();
  const int cols = v_->text_.cols(), bottom = v_->text_.rows() - 1;
  const int width = std::max(1, cols - 2), top = 1;
  const int n = about::kQrSize;

  // Under the text, or beside it in the right half: whichever draws bigger.
  const int belowRows = textRows(width);
  const int pxBelow = qrModulePx(n, width * c.w, (bottom - top - belowRows) * c.h);
  const int pxSide = qrModulePx(n, (cols / 2) * c.w, (bottom - top) * c.h);
  const bool side = pxSide > pxBelow;
  const int px = side ? pxSide : pxBelow;
  const int qrSide = (n + 2 * kQrQuiet) * px;
  const int textW = side ? std::max(1, cols - 3 - (qrSide + c.w - 1) / c.w) : width;

  v_->text_.begin();
  int r = top;
  const int count = int(sizeof kLines / sizeof kLines[0]);
  for (int i = 0; i < count; ++i) {
    if (i == count - 1) ++r;  // a blank row before the website
    const uint16_t fg = i == 0 ? t.selectBg : kLines[i].dim ? t.dim : t.fg;
    for (const std::u32string& s : wrapText(utf8ToU32(kLines[i].text), textW, textW))
      if (r < bottom) v_->text_.line(1, r++, s, fg, textW);
  }
  v_->text_.end();

  lvui::setHidden(v_->qr_.obj(), px == 0);
  if (px > 0) {
    v_->qr_.set(about::kQrBits, n, px);
    const int areaW = cols * c.w;
    if (side) {
      const int x = areaW - c.w - qrSide;
      const int y = top * c.h + ((bottom - top) * c.h - qrSide) / 2;
      lvui::place(v_->qr_.obj(), x, y, qrSide, qrSide);
    } else {
      const int y = (top + belowRows) * c.h + ((bottom - top - belowRows) * c.h - qrSide) / 2;
      lvui::place(v_->qr_.obj(), (areaW - qrSide) / 2, y, qrSide, qrSide);
    }
  }
  syncHint(v_->hint_, U"back: settings", U"\u2039 settings");
}

}  // namespace rc
