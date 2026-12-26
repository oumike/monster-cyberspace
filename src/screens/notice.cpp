// SPDX-License-Identifier: GPL-3.0-or-later
#include "feature_flags.h"
#if RC_FEAT_UNREAD

#include "screens/lv_draw.h"
#include "screens/screens.h"

namespace rc {

void NoticeScreen::onKey(const KeyEvent& k) {
  if (k.action != Action::Back && k.action != Action::Left && k.action != Action::Select) return;
  if (!router::backToOrigin()) router::go(router::Id::Notifications);
}

void NoticeScreen::build(lv_obj_t* root) {
  v_.make(root);
  v_->text_.create(root);
  v_->status_.create(root);
  v_->hint_.create(root);
  sync();
}

void NoticeScreen::update(int64_t nowMs) {
  if (v_->gate_.due(v_->text_.obj(), nowMs)) sync();
}

void NoticeScreen::sync() {
  const Theme& t = lvui::currentTheme();
  syncStatus(v_->status_, U"notice", -1);
  v_->text_.begin();
  v_->text_.wrapped(1, 2, text_, t.fg);
  v_->text_.end();
  syncHint(v_->hint_, U"back: unread", U"\u2039 back");
}

}  // namespace rc

#endif  // RC_FEAT_UNREAD
