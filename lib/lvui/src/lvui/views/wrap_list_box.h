// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <lvgl.h>

#include <string>
#include <vector>

#include "lvui/views/row_gestures.h"
#include "lvui/views/view_util.h"
#include "ui/widgets/list_view.h"

namespace lvui {

// An rc::ListView whose labels wrap: every item, each over up to maxLines
// lines (the last cut with "…"), "•" before its first line and its right
// text at that line's end, with a blank pixel row and a 1 px rule in the
// theme's dim colour between two items. It shows every item (place it as
// tall as height() says; a page around it scrolls). The selected item is
// checked (Role::Focused) while rc::cursorShown(). Touch is RowGestures, as
// ListBox's: a tap emits {Activate, item, list, then Select}.
class WrapListBox : public RowGestures::Rows {
 public:
  WrapListBox() = default;
  WrapListBox(const WrapListBox&) = delete;
  WrapListBox& operator=(const WrapListBox&) = delete;

  void create(lv_obj_t* parent);
  void setListId(rc::ListId id) { touch_.setList(id); }
  // Drags and swipes send Up/Down rather than step the selection.
  void setDragKeys(bool on) { touch_.setWraps(!on); }
  void setMaxLines(int n) { maxLines_ = n < 1 ? 1 : n; }
  // Lays out m's items `cols` cells wide; returns the height they take in
  // px. sync() then draws that layout.
  int layout(const rc::ListView& m, int cols, Cell cell);
  // m must outlive the box, as touch reads its selection.
  void sync(const rc::ListView& m);

  lv_obj_t* obj() const { return box_; }
  // Item i's lines as laid out.
  const std::vector<std::u32string>& lines(int i) const { return items_[i].lines; }
  lv_obj_t* row(int i) const { return rows_[i].row; }

  int itemAt(lv_point_t p) const override;
  int shownItems() const override { return static_cast<int>(items_.size()); }
  int selectedItem() const override;
  int itemCount() const override { return shownItems(); }

  // Between two items: a blank pixel row, then the rule.
  static constexpr int kGapPx = 2;

 private:
  struct Item {
    std::vector<std::u32string> lines;
    int y = 0, h = 0;
  };
  struct Row {
    lv_obj_t *row, *marker, *right;
    std::vector<lv_obj_t*> lines;
  };
  static void drawRules(lv_event_t* e);

  lv_obj_t* box_ = nullptr;
  RowGestures touch_;
  std::vector<Item> items_;
  std::vector<Row> rows_;
  int maxLines_ = 4, cols_ = 0;
  Cell cell_{0, 0};
  const rc::ListView* model_ = nullptr;
};

}  // namespace lvui
