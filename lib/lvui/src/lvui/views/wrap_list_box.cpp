// SPDX-License-Identifier: GPL-3.0-or-later
#include "lvui/views/wrap_list_box.h"

#include <algorithm>

#include "lvui/styles.h"
#include "ui/theme.h"
#include "ui/wrap.h"

namespace lvui {

void WrapListBox::create(lv_obj_t* parent) {
  box_ = plainBox(parent);
  lv_obj_add_event_cb(box_, drawRules, LV_EVENT_DRAW_MAIN_END, this);
  touch_.attach(box_, this, rc::ListId::Main, /*holdToAct*/ false, /*wraps*/ true);
  items_.clear();
  rows_.clear();
  cols_ = 0;
  cell_ = {0, 0};
  model_ = nullptr;
}

namespace {

// " right " (ListBox's: one cell before it, one after), or nothing.
std::u32string rightText(const rc::ListItem& it) { return it.right.empty() ? U"" : U" " + it.right + U" "; }

}  // namespace

int WrapListBox::layout(const rc::ListView& m, int cols, Cell cell) {
  cols_ = cols;
  cell_ = cell;
  const auto& src = m.items();
  items_.resize(src.size());
  // "•" and a space before every line.
  const int textW = std::max(1, cols - 2);
  int y = 0;
  for (size_t i = 0; i < src.size(); ++i) {
    Item& it = items_[i];
    const int firstW = std::max(1, textW - static_cast<int>(rightText(src[i]).size()));
    it.lines = rc::wrapText(src[i].label, firstW, textW);
    if (static_cast<int>(it.lines.size()) > maxLines_) {
      it.lines.resize(size_t(maxLines_));
      std::u32string& last = it.lines.back();
      const int w = maxLines_ == 1 ? firstW : textW;
      while (!last.empty() && (static_cast<int>(last.size()) + 1 > w || last.back() == U' ')) last.pop_back();
      last += U'\u2026';
    }
    it.y = y;
    it.h = static_cast<int>(it.lines.size()) * cell.h;
    y += it.h + kGapPx;
  }
  return items_.empty() ? 0 : y - kGapPx;
}

void WrapListBox::sync(const rc::ListView& m) {
  model_ = &m;
  const auto& src = m.items();
  const int n = std::min(static_cast<int>(src.size()), static_cast<int>(items_.size()));
  const int cw = cell_.w, ch = cell_.h, textW = std::max(1, cols_ - 2);
  while (static_cast<int>(rows_.size()) < n) {
    Row r;
    r.row = plainBox(box_);
    addStyle(r.row, Role::Item);
    addStyle(r.row, Role::Focused, LV_STATE_CHECKED);
    // As ListBox's rows: the outline over the item's cells.
    lv_obj_set_style_pad_all(r.row, -1, LV_STATE_CHECKED);
    lv_obj_add_flag(r.row, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
    r.marker = lineLabel(r.row);
    r.right = lineLabel(r.row);
    rows_.push_back(r);
  }
  for (int i = 0; i < static_cast<int>(rows_.size()); ++i) {
    Row& r = rows_[i];
    setHidden(r.row, i >= n);
    if (i >= n) continue;
    const Item& it = items_[i];
    const rc::ListItem& li = src[i];
    place(r.row, 0, it.y, cols_ * cw, it.h);
    place(r.marker, 0, 0, 2 * cw, ch);
    setText(r.marker, li.marker ? std::u32string_view(U"\u2022") : std::u32string_view());
    const std::u32string right = rightText(li);
    const int rightW = static_cast<int>(right.size());
    place(r.right, (cols_ - rightW) * cw, 0, rightW * cw, ch);
    setText(r.right, right);
    while (r.lines.size() < it.lines.size()) r.lines.push_back(lineLabel(r.row));
    for (size_t j = 0; j < r.lines.size(); ++j) {
      const bool on = j < it.lines.size();
      setHidden(r.lines[j], !on);
      if (!on) continue;
      place(r.lines[j], 2 * cw, int(j) * ch, (j == 0 ? textW - rightW : textW) * cw, ch);
      setText(r.lines[j], it.lines[j]);
    }
    lv_obj_remove_style(r.row, style(Role::Error), 0);
    lv_obj_remove_style(r.row, style(Role::Dim), 0);
    if (li.tone == rc::ItemTone::Error) addStyle(r.row, Role::Error);
    else if (li.tone == rc::ItemTone::Dim) addStyle(r.row, Role::Dim);
    setChecked(r.row, i == m.selected() && rc::cursorShown());
  }
  lv_obj_invalidate(box_);
}

void WrapListBox::drawRules(lv_event_t* e) {
  auto* self = static_cast<WrapListBox*>(lv_event_get_user_data(e));
  const int n = static_cast<int>(self->items_.size());
  if (n < 2) return;
  lv_area_t a;
  lv_obj_get_coords(self->box_, &a);
  lv_draw_rect_dsc_t d;
  lv_draw_rect_dsc_init(&d);
  d.bg_color = color(currentTheme().dim);
  d.bg_opa = LV_OPA_COVER;
  for (int i = 1; i < n; ++i) {
    const int32_t y = a.y1 + self->items_[i].y - 1;
    const lv_area_t rule{a.x1, y, a.x2, y};
    lv_draw_rect(lv_event_get_layer(e), &d, &rule);
  }
}

int WrapListBox::itemAt(lv_point_t p) const {
  lv_area_t a;
  lv_obj_get_coords(box_, &a);
  if (p.x < a.x1 || p.x > a.x2 || p.y < a.y1) return -1;
  const int y = p.y - a.y1;
  // The gap below an item is its own.
  for (int i = static_cast<int>(items_.size()) - 1; i >= 0; --i)
    if (y >= items_[i].y) return y < items_[i].y + items_[i].h + kGapPx ? i : -1;
  return -1;
}

int WrapListBox::selectedItem() const { return model_ ? model_->selected() : -1; }

}  // namespace lvui
