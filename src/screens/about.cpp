// SPDX-License-Identifier: GPL-3.0-or-later

#include "about.h"
#include "about_qr.h"
#include "screens/lv_draw.h"
#include "screens/qr_page.h"
#include "screens/screens.h"

namespace rc {

namespace {

constexpr QrPageLine kLines[] = {{RC_ABOUT_TITLE, QrTone::Title, false},
                                 {RC_ABOUT_MAKER, QrTone::Normal, false},
                                 {RC_ABOUT_BLURB, QrTone::Normal, false},
                                 {RC_ABOUT_CYBERSPACE, QrTone::Dim, false},
                                 {RC_ABOUT_WEBSITE_LABEL, QrTone::Normal, true}};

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
  syncStatus(v_->status_, U"about", -1);
  syncQrPage(v_->text_, v_->qr_, kLines, int(sizeof kLines / sizeof kLines[0]), about::kQrBits, about::kQrSize);
  syncHint(v_->hint_, U"back: settings", U"\u2039 settings");
}

}  // namespace rc
