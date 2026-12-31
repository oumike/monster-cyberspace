// SPDX-License-Identifier: GPL-3.0-or-later
#include "feature_flags.h"
#if RC_FEAT_PEOPLE

#include "app/app_state.h"
#include "app/ui_task.h"
#include "feed/feed_source.h"
#include "hal/board.h"
#include "screens/lv_draw.h"
#include "screens/screens.h"
#include "store/locked_people.h"

namespace rc {

void AccountScreen::enter(const std::string&) {
  box_.close();
  busy_ = false;
  list_.setItems({});
  load();
}

void AccountScreen::load() {
  loaded_ = failed_ = false;
  feedSource().command(Command{CmdType::OpenAccount});
}

void AccountScreen::rebuild() {
  const int sel = list_.selected();
  std::vector<ListItem> rows;
  const auto& all = accountRows();
  for (size_t i = 0; i < all.size(); ++i)
    rows.push_back(ListItem{utf8ToU32(all[i].label), accountGet(now_, int(i)) ? U"on" : U"off"});
  rows.push_back(ListItem{changed() ? U"Save changes" : U"Save (no changes)", U""});
  rows.push_back(ListItem{U"Blocked & muted\u2026", U""});
  list_.setItems(std::move(rows));
  list_.setSelected(sel);
}

void AccountScreen::save() {
  const std::string json = accountPatchJson(before_, now_);
  if (json.empty()) return router::go(router::Id::Settings);
  if (app().conn == 0) {
    ui::banner("Offline: not sent", true);
    return;
  }
  busy_ = true;
  feedSource().command(Command{CmdType::SaveAccount, json});
}

void AccountScreen::cancel() {
  if (loaded_ && !busy_ && changed()) {
    box_.confirm(U"Discard changes?", U"Discard");
    return;
  }
  router::go(router::Id::Settings);
}

void AccountScreen::onKey(const KeyEvent& k) {
  if (box_.isOpen()) {
    if (box_.key(k) == Overlay::Result::Picked && box_.selected() == 1) router::go(router::Id::Settings);
    return;
  }
  if (k.action == Action::Back || k.action == Action::Left) return cancel();
  if (busy_) return;
  if (!loaded_) {
    if (failed_ && (k.action == Action::Select || k.action == Action::Palette || k.action == Action::Options))
      load();
    return;
  }
  switch (k.action) {
    case Action::Up:
      list_.up();
      break;
    case Action::Down:
      list_.down();
      break;
    case Action::Activate:
      if (k.target == uint8_t(ListId::Main) && list_.select(k.index)) onKey(KeyEvent{k.then});
      break;
    case Action::Select:
    case Action::Right: {
      const int i = list_.selected();
      const int n = int(accountRows().size());
      if (i > n) {
        // Leaving would drop unsaved switches.
        if (changed()) ui::banner("Save or discard changes first", true);
        else router::go(router::Id::Blocks);
        break;
      }
      if (i == n) {
        save();
        break;
      }
      accountToggle(now_, i);
      rebuild();
      break;
    }
    case Action::Palette:
      save();
      break;
    default:
      break;
  }
}

void AccountScreen::onEvent(const Event& e) {
  if (e.type == EvtType::AccountLoaded && !loaded_) {
    failed_ = !e.ok;
    if (!e.ok) return;
    now_ = before_ = lockedPeople().with([](PeopleState& s) { return s.account; });
    loaded_ = true;
    rebuild();
  } else if (e.type == EvtType::AccountSaved && busy_) {
    busy_ = false;
    if (!e.ok) {
      ui::banner(e.text.empty() ? std::string("Couldn't save") : e.text, true);
      return;
    }
    ui::banner("Account settings saved", false);
    router::go(router::Id::Settings);
  }
}

// ---- LVGL ----

void AccountScreen::build(lv_obj_t* root) {
  v_.make(root);
  v_->text_.create(root);
  v_->listView_.create(root);
  v_->navView_.create(root);
  v_->hint_.create(root);
  v_->status_.create(root);
  v_->menuView_.create(root);
  sync();
}

void AccountScreen::update(int64_t nowMs) {
  // The rows change with keys and AccountLoaded, both counted by ui::inputSeq().
  if (v_->gate_.due(v_->text_.obj(), nowMs, {int64_t(app().conn)})) sync();
}

void AccountScreen::sync() {
  const Theme& t = lvui::currentTheme();
  const int cols = v_->text_.cols(), rows = v_->text_.rows(), bottom = rows - 1;
  const int nav = sideNavWidth(v_->text_);
  syncStatus(v_->status_, U"account", -1);
  lvui::setHidden(v_->listView_.obj(), !loaded_);
  placeCells(v_->listView_.obj(), 0, 1, cols - nav, bottom);
  v_->listView_.sync(list_);
  v_->text_.begin();
  if (!loaded_)
    v_->text_.line(1, 2,
                   app().conn == 0 ? "offline"
                   : !failed_      ? "loading\u2026"
                   : board::hasTouch() ? "couldn't load: go back and try again"
                                       : "couldn't load: \u25CF to try again",
                   t.dim);
  v_->text_.end();
  v_->navView_.sync(nav, 1, bottom, cols);
  v_->menuView_.setPlace(OverlayPlace::Centre, rows * v_->text_.cell().h, 0, 0);
  v_->menuView_.sync(box_);
  if (busy_) syncHint(v_->hint_, U"saving\u2026", U"saving\u2026");
  else syncHint(v_->hint_, U"\u25CF change  ctrl save  back: settings", U"tap to change  \u2039 settings");
}

}  // namespace rc

#endif  // RC_FEAT_PEOPLE
