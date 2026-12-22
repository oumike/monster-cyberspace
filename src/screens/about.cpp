// SPDX-License-Identifier: GPL-3.0-or-later
// Settings → About: who makes Monster, where it lives and where every build
// is. A link opens full screen with its QR code; the Cyberspace handle opens
// the profile.
#include <algorithm>

#include "app/about.h"
#include "core_version.h"
#include "feature_flags.h"
#include "hal/board.h"
#include "screens/lv_draw.h"
#include "screens/screens.h"
#if RC_FEAT_PEOPLE
#include "screens/people_nav.h"
#endif

namespace rc {

namespace {

enum Row { kAuthor, kCyberspace, kGithub, kWebsite, kBuilds, kVersion, kRowCount };

// The link a row opens, or null.
const char* rowLink(int i) {
  switch (i) {
    case kGithub: return RC_ABOUT_GITHUB;
    case kWebsite: return RC_ABOUT_WEBSITE;
    case kBuilds: return RC_ABOUT_RELEASES;
    default: return nullptr;
  }
}

std::vector<ListItem> aboutRows() {
  return {
      ListItem{U"Made by", U"" RC_ABOUT_AUTHOR},
      ListItem{U"Cyberspace", U"@" RC_ABOUT_HANDLE},
      ListItem{U"GitHub", U"github.com/" RC_ABOUT_HANDLE},
      ListItem{U"Website", U"monster.sumat.org"},
      ListItem{U"All builds", U"GitHub releases"},
      ListItem{U"Version", U"v" RC_VERSION},
  };
}

}  // namespace

void AboutScreen::enter(const std::string&) {
  linkOpen_ = false;
  menu_.setSelected(0);
  pad_.reset();
}

void AboutScreen::activate(int i) {
  if (const char* url = rowLink(i)) {
    link_.open(url);
    linkOpen_ = true;
    return;
  }
#if RC_FEAT_PEOPLE
  if (i == kCyberspace) people::openProfile(RC_ABOUT_HANDLE);
#endif
}

void AboutScreen::onKey(const KeyEvent& k) {
  if (linkOpen_) {
    if (k.action == Action::Back || k.action == Action::Left || k.action == Action::Select)
      linkOpen_ = false;
    return;
  }
  const bool leave = k.action == Action::Back ||
                     (k.action == Action::Left && (!board::hasKeys() || pad_.atLeftEdge()));
  if (leave) return router::go(router::Id::Settings);
  if (buttons_) {
    const int i = pad_.key(k);
    if (i >= 0 && i < kRowCount) activate(i);
    return;
  }
  switch (k.action) {
    case Action::Up:
      menu_.up();
      break;
    case Action::Down:
      menu_.down();
      break;
    case Action::Activate:
      if (k.target == uint8_t(ListId::Main) && menu_.select(k.index)) onKey(KeyEvent{k.then});
      break;
    case Action::Select:
    case Action::Right:
      activate(menu_.selected());
      break;
    default:
      break;
  }
}

void AboutScreen::build(lv_obj_t* root) {
  v_.make(root);
  v_->text_.create(root);
  v_->listView_.create(root);
  v_->padView_.create(root);
  v_->qr_.create(root);
  v_->hint_.create(root);
  v_->status_.create(root);
  sync();
}

void AboutScreen::update(int64_t nowMs) {
  if (v_->gate_.due(v_->text_.obj(), nowMs)) sync();
}

void AboutScreen::sync() {
  syncStatus(v_->status_, U"about", -1);
  buttons_ = board::hasTouch();
  pad_.setCursor(board::hasKeys());
  lvui::setHidden(v_->listView_.obj(), linkOpen_ || buttons_);
  lvui::setHidden(v_->padView_.obj(), linkOpen_ || !buttons_);
  v_->text_.begin();
  if (linkOpen_) {
    link_.sync(v_->text_, v_->qr_, v_->hint_);
    v_->text_.end();
    return;
  }
  if (v_->qr_.obj()) lvui::setHidden(v_->qr_.obj(), true);
  v_->text_.end();
  const int cols = v_->text_.cols(), bottom = v_->text_.rows() - 1;
  std::vector<ListItem> rows = aboutRows();
  if (buttons_) {
    int columns = ButtonPad::columns();
    while (columns > 1 && (cols - 1) / columns - 3 < 16) --columns;
    pad_.setValueBelow(true);
    pad_.sync(v_->padView_, rows, 1, bottom, false, columns);
    syncHint(v_->hint_, U"", U"tap a link  \u2039 settings");
    return;
  }
  for (ListItem& it : rows) {
    it.label += U": " + it.right;
    it.right.clear();
  }
  menu_.setItems(std::move(rows));
  placeCells(v_->listView_.obj(), 1, 1, cols - 2, bottom);
  v_->listView_.sync(menu_);
  syncHint(v_->hint_, U"\u2191\u2193 pick  \u25CF open  back: settings", U"tap a link");
}

}  // namespace rc
