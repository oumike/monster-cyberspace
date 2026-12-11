// SPDX-License-Identifier: GPL-3.0-or-later
#include "feature_flags.h"
#if RC_FEAT_COMPOSER

#include <algorithm>

#include "app/app_state.h"
#include "app/ui_task.h"
#include "feed/event_form.h"
#include "feed/event_text.h"
#include "hal/board.h"
#include "lvui/input.h"
#include "lvui/styles.h"
#include "lvui/views/view_util.h"
#include "screens/composer.h"
#include "screens/lv_draw.h"
#include "time/civil.h"

namespace rc {

namespace {

constexpr int64_t kMinMs = 60000, kDayMs = 86400000;
constexpr int kLabelCols = 11;
constexpr int kDefaultLenMin = 120;

const char32_t* const kPrompts[] = {U"Title    > ", U"Location > ", U"Link     > "};

int64_t floorDiv(int64_t a, int64_t b) { return a / b - ((a % b != 0) && ((a < 0) != (b < 0))); }

// The stepper's parts as shown: "Thu 24 Dec", "19", "00"; "3h", "00m".
std::string partText(int field, int part, int64_t startMs, int offsetMin, int lenMin) {
  static const char* const kDays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  static const char* const kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  char buf[24];
  if (field == 3) {
    const int64_t local = startMs + int64_t(offsetMin) * kMinMs;
    const int64_t day = floorDiv(local, kDayMs);
    const int minute = int((local - day * kDayMs) / kMinMs);
    if (part == 0) {
      int y, m, d;
      civilFromDays(day, y, m, d);
      std::snprintf(buf, sizeof buf, "%s %d %s", kDays[((day + 4) % 7 + 7) % 7], d, kMonths[m - 1]);
    } else {
      std::snprintf(buf, sizeof buf, "%02d", part == 1 ? minute / 60 : minute % 60);
    }
  } else if (part == 0) {
    std::snprintf(buf, sizeof buf, "%dh", lenMin / 60);
  } else {
    std::snprintf(buf, sizeof buf, "%02dm", lenMin % 60);
  }
  return buf;
}

bool sameEvent(const EntryEvent& a, const EntryEvent& b) {
  return a.title == b.title && a.location == b.location && a.link == b.link &&
         a.startMs == b.startMs && a.endMs == b.endMs && a.utcOffsetMin == b.utcOffsetMin;
}

}  // namespace

void EventEditScreen::enter(const std::string&) {
  box_.close();
  focus_ = kTitle;
  part_ = 0;
  EntryEvent e;
  if (composerDraftEvent(e, keptStartMs_)) {
    startMs_ = e.startMs;
    offsetMin_ = e.utcOffsetMin;
    lenMin_ = e.endMs > e.startMs ? int(std::min<int64_t>((e.endMs - e.startMs) / kMinMs, kEventMaxLenMin)) : 0;
  } else {
    // Tomorrow 19:00 here, at the offset that holds then.
    const int64_t now = nowEpochMs();
    offsetMin_ = localOffsetMinutes(defaultEventStart(now, localOffsetMinutes(now)));
    startMs_ = defaultEventStart(now, offsetMin_);
    lenMin_ = kDefaultLenMin;
    e = EntryEvent{};
  }
  const std::string* vals[3] = {&e.title, &e.location, &e.link};
  for (int i = 0; i < 3; ++i) {
    lines_[i].setText(utf8ToU32(*vals[i]));
    lines_[i].setFieldId(uint8_t(i));
  }
  before_ = current();
}

EntryEvent EventEditScreen::current() const {
  EntryEvent e;
  e.title = lines_[kTitle].utf8();
  e.location = lines_[kWhere].utf8();
  e.link = lines_[kLink].utf8();
  e.startMs = startMs_;
  e.endMs = lenMin_ > 0 ? startMs_ + int64_t(lenMin_) * kMinMs : -1;
  e.utcOffsetMin = offsetMin_;
  return e;
}

void EventEditScreen::step(int field, int part, int delta) {
  if (field == kStarts) {
    static const EventPart kParts[] = {EventPart::Day, EventPart::Hour, EventPart::Minute};
    startMs_ = stepEventStart(startMs_, kParts[std::clamp(part, 0, 2)], delta, offsetMin_);
  } else if (field == kLength) {
    lenMin_ = stepEventLength(lenMin_, part == 0 ? EventPart::LenHours : EventPart::LenMinutes, delta);
  }
}

void EventEditScreen::save() {
  const EntryEvent e = current();
  const std::string err = validateEvent(e, nowEpochMs(), keptStartMs_);
  if (!err.empty()) {
    ui::banner(err, true);
    return;
  }
  composerSetEvent(e);
}

void EventEditScreen::cancel() {
  if (!sameEvent(before_, current())) {
    box_.confirm(U"Discard changes?", U"Discard");
    return;
  }
  composerReturn();
}

void EventEditScreen::onKey(const KeyEvent& k) {
  if (box_.isOpen()) {
    if (box_.key(k) == Overlay::Result::Picked && box_.selected() == 1) composerReturn();
    return;
  }
  const bool text = focus_ < kStarts;
  switch (k.action) {
    case Action::Char:
      if (text) lines_[focus_].insert(k.ch);
      else if (k.ch == U'+' || k.ch == U'=') step(focus_, part_, 1);
      else if (k.ch == U'-') step(focus_, part_, -1);
      break;
    case Action::Backspace:
      if (text) lines_[focus_].backspace();
      break;
    case Action::ClearLine:
      if (text) lines_[focus_].clear();
      break;
    case Action::Left:
      if (text) lines_[focus_].left();
      else if (part_ > 0) --part_;
      else if (focus_ == kLength) {
        focus_ = kStarts;
        part_ = 2;
      } else {
        focus_ = kLink;
      }
      break;
    case Action::Right:
      if (text) lines_[focus_].right();
      else if (part_ < parts() - 1) ++part_;
      else if (focus_ == kStarts) {
        focus_ = kLength;
        part_ = 0;
      }
      break;
    case Action::Up:
      if (!text) step(focus_, part_, 1);
      else if (focus_ > kTitle) --focus_;
      break;
    case Action::Down:
      if (!text) step(focus_, part_, -1);
      else {
        ++focus_;
        part_ = 0;
      }
      break;
    case Action::Focus:
      if (k.target < kStarts) {
        focus_ = k.target;
        lines_[focus_].setCursor(k.index);
      } else if (k.target < kFields) {
        focus_ = k.target;
        part_ = std::clamp(k.index / 2, 0, parts() - 1);
        step(focus_, part_, k.index % 2 ? 1 : -1);
      }
      break;
    case Action::Select:
      if (focus_ < kLength) {
        ++focus_;
        part_ = 0;
      } else {
        save();
      }
      break;
    case Action::Palette:
    case Action::Options:
      save();
      break;
    case Action::Back:
      cancel();
      break;
    default:
      break;
  }
}

// ---- LVGL ----

void EventEditScreen::StepTap::tapped(lv_obj_t*, bool) {
  KeyEvent e;
  e.action = Action::Focus;
  e.index = index;
  e.target = field;
  lvui::emit(e);
}

void EventEditScreen::build(lv_obj_t* root) {
  v_.make(root);
  v_->text_.create(root);
  for (auto& f : v_->fieldViews_) f.create(root);
  v_->focus_ = lvui::plainBox(root);
  lvui::addStyle(v_->focus_, lvui::Role::Focused);
  for (int i = 0; i < 10; ++i) {
    taps_[i].field = uint8_t(i < 6 ? kStarts : kLength);
    taps_[i].index = int16_t(i < 6 ? i : i - 6);
    v_->taps_[i] = lvui::plainBox(root);
    lvui::addTap(v_->taps_[i], &taps_[i]);
  }
  v_->hint_.create(root);
  v_->status_.create(root);
  v_->menuView_.create(root);
  sync();
}

void EventEditScreen::update(int64_t nowMs) {
  if (v_->gate_.due(v_->text_.obj(), nowMs)) sync();
}

void EventEditScreen::sync() {
  const Theme& t = lvui::currentTheme();
  const bool touch = board::hasTouch();
  syncStatus(v_->status_, U"event", -1);
  const int cols = v_->text_.cols(), rows = v_->text_.rows();
  for (int i = 0; i < 3; ++i) {
    lines_[i].setDisabled(i != focus_);
    placeCells(v_->fieldViews_[i].obj(), 0, 1 + i, cols, 2 + i);
    v_->fieldViews_[i].sync(lines_[i], kPrompts[i]);
  }
  v_->text_.begin();
  bool outline = false;
  for (int f = kStarts; f <= kLength; ++f) {
    const int row = 2 + f;  // a blank row above the steppers
    v_->text_.line(0, row, f == kStarts ? "Starts" : "Length", focus_ == f ? t.fg : t.dim);
    int col = kLabelCols;
    const int n = f == kStarts ? 3 : 2;
    for (int p = 0; p < n; ++p) {
      const int tap = (f == kStarts ? 0 : 6) + p * 2;
      if (touch) {
        v_->text_.line(col, row, "-", t.sys);
        placeCells(v_->taps_[tap], col, row, 2, row + 1);
        col += 2;
      }
      const std::u32string s = utf8ToU32(partText(f, p, startMs_, offsetMin_, lenMin_));
      const bool focused = focus_ == f && part_ == p;
      int w;
      if (focused && !t.outlined) {
        w = v_->text_.filled(col, row, s, t.selectFg, t.selectBg);
      } else {
        w = v_->text_.line(col, row, s, t.fg, cols - col);
        if (focused && w > 0) {
          placeCells(v_->focus_, col, row, w, row + 1);
          outline = true;
        }
      }
      col += w;
      if (touch) {
        v_->text_.line(col + 1, row, "+", t.sys);
        placeCells(v_->taps_[tap + 1], col, row, 2, row + 1);
        col += 2;
      }
      col += f == kStarts && p == 1 ? 0 : 1;
      if (f == kStarts && p == 1) col += v_->text_.line(col, row, ":", t.dim);
    }
    if (f == kLength && lenMin_ == 0) v_->text_.line(col + 1, row, "no end", t.dim, cols - col - 1);
  }
  for (int i = 0; i < 10; ++i) lvui::setHidden(v_->taps_[i], !touch);
  const EntryEvent e = current();
  const int next =
      v_->text_.wrapped(1, kLength + 4, eventTimeAt(e.startMs, e.endMs, offsetMin_) + " " + utcOffsetLabel(offsetMin_), t.dim);
  if (keptStartMs_ < 0) v_->text_.wrapped(1, next, "The start must be in the future.", t.dim);
  v_->text_.end();
  lvui::setHidden(v_->focus_, !outline);
  v_->menuView_.setPlace(OverlayPlace::Centre, rows * v_->text_.cell().h, 0, 0);
  v_->menuView_.sync(box_);
  if (focus_ < kStarts)
    syncHint(v_->hint_, U"\u2191\u2193 field  \u25CF next  ctrl save  back: draft",
             U"tap a field  \u22ef save  \u2039 draft");
  else
    syncHint(v_->hint_, U"\u2190\u2192 part  \u2191\u2193 change  \u25CF next/save  back: draft",
             U"tap - or + to change  \u22ef save  \u2039 draft");
}

}  // namespace rc

#endif  // RC_FEAT_COMPOSER
