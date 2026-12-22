// SPDX-License-Identifier: GPL-3.0-or-later
#include "screens/lv_draw.h"
#include "screens/qr_page.h"
#include "screens/screens.h"
#include "signup.h"
#include "signup_qr.h"

namespace rc {

namespace {

constexpr QrPageLine kLines[] = {
    {"Create a Cyberspace account", QrTone::Title, false},
    {"Accounts are made on the website. Scan the code to sign up on your phone, then come back and log in.",
     QrTone::Normal, false},
    {RC_SIGNUP_LABEL, QrTone::Normal, true}};

}  // namespace

void SignupScreen::onKey(const KeyEvent& k) {
  if (k.action == Action::Back || k.action == Action::Left || k.action == Action::Select)
    router::go(router::Id::LoginForm, "keep");
}

void SignupScreen::build(lv_obj_t* root) {
  v_.make(root);
  v_->text_.create(root);
  v_->qr_.create(root);
  v_->status_.create(root);
  v_->hint_.create(root);
  sync();
}

void SignupScreen::update(int64_t nowMs) {
  if (v_->gate_.due(v_->text_.obj(), nowMs)) sync();
}

void SignupScreen::sync() {
  syncStatus(v_->status_, U"sign up", -1);
  syncQrPage(v_->text_, v_->qr_, kLines, int(sizeof kLines / sizeof kLines[0]), signup::kQrBits, signup::kQrSize);
  syncHint(v_->hint_, U"back: log in", U"\u2039 log in");
}

}  // namespace rc
