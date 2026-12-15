#include "lvui/views/entry_list_box.h"

#include <algorithm>

#include "lvui/styles.h"

namespace lvui {

namespace {

// Between two entries: a blank pixel row, then the rule.
constexpr int kGapPx = 2;

}  // namespace

void EntryListBox::drawRules(lv_event_t* e) {
  auto* self = static_cast<EntryListBox*>(lv_event_get_user_data(e));
  if (self->shown_ < 2 || self->pitch_ <= 0) return;
  lv_area_t a;
  lv_obj_get_coords(self->lines_, &a);
  lv_draw_rect_dsc_t d;
  lv_draw_rect_dsc_init(&d);
  d.bg_color = color(currentTheme().dim);
  d.bg_opa = LV_OPA_COVER;
  for (int k = 1; k < self->shown_; ++k) {
    const int32_t y = a.y1 + k * self->pitch_ - 1;
    const lv_area_t rule{a.x1, y, a.x2, y};
    lv_draw_rect(lv_event_get_layer(e), &d, &rule);
  }
}

void EntryListBox::create(lv_obj_t* parent) {
  box_ = plainBox(parent);
  lines_ = plainBox(box_);
  lv_obj_add_event_cb(lines_, drawRules, LV_EVENT_DRAW_MAIN_END, this);
  bar_.create(box_);
  touch_.attach(box_, this, rc::ListId::Main, /*holdToAct*/ false, /*wraps*/ true);
  rows_.clear();
  shown_ = pitch_ = width_ = 0;
  cell_ = {0, 0};
  model_ = nullptr;
}

void EntryListBox::styleHead(lv_obj_t* line1) {
  if (head_)
    lv_obj_set_style_text_font(line1, head_, LV_PART_MAIN);
  else
    lv_obj_remove_local_style_prop(line1, LV_STYLE_TEXT_FONT, LV_PART_MAIN);
  lv_obj_set_height(line1, cellOf(line1).h);
}

void EntryListBox::setHeadFont(const lv_font_t* f) {
  if (f == head_) return;
  head_ = f;
  for (Row& r : rows_) styleHead(r.line1);
}

void EntryListBox::sync(const rc::EntryList& m) {
  model_ = &m;
  lv_obj_update_layout(box_);
  const Cell cell = cellOf(box_);
  if (cell.w <= 0 || cell.h <= 0) return;
  cell_ = cell;
  const int rows = lv_obj_get_content_height(box_) / cell.h;
  const int cols = lv_obj_get_content_width(box_) / cell.w;
  width_ = cols - rc::EntryList::kBarCols;
  const auto& entries = m.rows();
  const int n = static_cast<int>(entries.size());
  if (rows <= 0 || width_ <= 0) {
    shown_ = 0;
    for (Row& r : rows_) setHidden(r.row, true);
    bar_.sync(0, cell, 0, 0, 0, 0);
    return;
  }
  // As EntryList::render: whole entries only, a big head row each when set,
  // with a thin rule between them.
  const int bigH = head_ ? lv_font_get_line_height(head_) : 0;
  const int entryH = (bigH > 0 ? bigH : cell.h) + cell.h;
  const int oldShown = shown_, oldPitch = pitch_;
  pitch_ = entryH + kGapPx;
  const int visible = std::max((rows * cell.h + kGapPx) / pitch_, 1);
  const int first = m.window(visible);
  shown_ = std::clamp(n - first, 0, visible);
  if (shown_ != oldShown || pitch_ != oldPitch) lv_obj_invalidate(lines_);
  place(lines_, 0, 0, width_ * cell.w, visible * pitch_);
  while (static_cast<int>(rows_.size()) < shown_) {
    Row r;
    r.row = plainBox(lines_);
    lv_obj_set_flex_flow(r.row, LV_FLEX_FLOW_COLUMN);
    addStyle(r.row, Role::Item);
    addStyle(r.row, Role::Focused, LV_STATE_CHECKED);
    r.line1 = lineLabel(r.row);
    lv_obj_set_width(r.line1, lv_pct(100));
    styleHead(r.line1);
    r.line2 = lineLabel(r.row);
    lv_obj_set_width(r.line2, lv_pct(100));
    r.entry = -1;
    rows_.push_back(r);
  }
  for (int k = 0; k < static_cast<int>(rows_.size()); ++k) {
    Row& r = rows_[k];
    setHidden(r.row, k >= shown_);
    if (k >= shown_) continue;
    r.entry = first + k;
    const rc::FeedRow& fr = entries[r.entry];
    place(r.row, 0, k * pitch_, width_ * cell.w, entryH);
    setText(r.line1, fr.line1);
    setText(r.line2, fr.line2);
    setTextColor(r.line1, fr.fg1);
    setTextColor(r.line2, fr.fg2);
    setChecked(r.row, r.entry == m.selected() && rc::cursorShown());
  }
  bar_.sync(cols * cell.w, cell, bigH > 0 ? 2 * visible : rows, n, visible, first, bigH);
}

int EntryListBox::itemAt(lv_point_t p) const {
  if (pitch_ <= 0 || cell_.w <= 0) return -1;
  lv_area_t a;
  lv_obj_get_content_coords(box_, &a);
  if (p.x < a.x1 || p.y < a.y1) return -1;
  const int k = (p.y - a.y1) / pitch_, c = (p.x - a.x1) / cell_.w;
  if (k >= shown_ || c >= width_) return -1;
  return rows_[k].entry;
}

bool EntryListBox::onRows(lv_point_t p) const {
  if (shown_ <= 0) return false;
  lv_area_t a;
  lv_obj_get_content_coords(box_, &a);
  return p.x >= a.x1 && p.x <= a.x2 && p.y >= a.y1 && p.y <= a.y2;
}

int EntryListBox::selectedItem() const { return model_ ? model_->selected() : -1; }

int EntryListBox::itemCount() const { return model_ ? static_cast<int>(model_->size()) : 0; }

}  // namespace lvui
