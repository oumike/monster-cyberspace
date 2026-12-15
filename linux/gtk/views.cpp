// SPDX-License-Identifier: GPL-3.0-or-later
#include "views.h"

#include <algorithm>
#include <map>

#include "app/app_state.h"
#include "gapp.h"
#include "ui/text_width.h"
#include "ui/theme.h"
#include "util/utf8.h"

using namespace rc;

namespace gapp {

// ---- LogView --------------------------------------------------------------

LogView::LogView() {
  scroll_ = gtk_scrolled_window_new(nullptr, nullptr);
  // External: the log lays itself out to the width it gets, so it never
  // holds the window wide.
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll_), GTK_POLICY_EXTERNAL, GTK_POLICY_ALWAYS);
  gtk_widget_set_vexpand(scroll_, TRUE);
  gtk_widget_set_hexpand(scroll_, TRUE);
  view_ = gtk_text_view_new();
  addClass(view_, "mc-log");
  gtk_text_view_set_editable(GTK_TEXT_VIEW(view_), FALSE);
  gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(view_), FALSE);
  gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(view_), GTK_WRAP_NONE);
  gtk_text_view_set_left_margin(GTK_TEXT_VIEW(view_), 6);
  gtk_text_view_set_right_margin(GTK_TEXT_VIEW(view_), 6);
  gtk_text_view_set_monospace(GTK_TEXT_VIEW(view_), TRUE);
  buf_ = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view_));
  gtk_container_add(GTK_CONTAINER(scroll_), view_);
  g_signal_connect(scroll_, "size-allocate", G_CALLBACK(sizeAllocated), this);
  adj_ = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(scroll_));
  g_signal_connect(adj_, "value-changed", G_CALLBACK(valueChanged), this);
  g_signal_connect(view_, "button-press-event", G_CALLBACK(pressed), this);
  // Held so the destructor can disconnect even after the page's tree is destroyed.
  g_object_ref(scroll_);
  g_object_ref(view_);
  g_object_ref(adj_);
}

LogView::~LogView() {
  if (colsSource_) g_source_remove(colsSource_);
  if (settleSource_) g_source_remove(settleSource_);
  g_signal_handlers_disconnect_by_data(adj_, this);
  g_signal_handlers_disconnect_by_data(scroll_, this);
  g_signal_handlers_disconnect_by_data(view_, this);
  g_object_unref(adj_);
  g_object_unref(view_);
  g_object_unref(scroll_);
}

void LogView::restyle() {
  pendingCols_ = 0;
  GtkAllocation a;
  gtk_widget_get_allocation(scroll_, &a);
  sizeAllocated(scroll_, &a, this);
}

void LogView::sizeAllocated(GtkWidget*, GdkRectangle* a, gpointer p) {
  auto* self = static_cast<LogView*>(p);
  const int cols = columnsFor(self->view_, a->width - 12 - 16);
  if (cols == self->cols_ || cols == self->pendingCols_) return;
  self->pendingCols_ = cols;
  if (!self->colsSource_) self->colsSource_ = g_idle_add(colsIdle, self);
}

gboolean LogView::colsIdle(gpointer p) {
  auto* self = static_cast<LogView*>(p);
  self->colsSource_ = 0;
  if (self->pendingCols_ && self->pendingCols_ != self->cols_) {
    self->cols_ = self->pendingCols_;
    if (self->onCols) self->onCols();
  }
  self->pendingCols_ = 0;
  return G_SOURCE_REMOVE;
}

bool LogView::atBottom() const { return follow_; }

void LogView::valueChanged(GtkAdjustment* adj, gpointer p) {
  auto* self = static_cast<LogView*>(p);
  if (self->settling_) return;
  const double v = gtk_adjustment_get_value(adj), page = gtk_adjustment_get_page_size(adj),
               upper = gtk_adjustment_get_upper(adj);
  self->follow_ = v + page >= upper - 4;
  if (v <= 1 && upper > page + 1) {
    if (!self->topFired_ && self->onTop) {
      self->topFired_ = true;
      self->onTop();
    }
  } else if (v > 40) {
    self->topFired_ = false;
  }
}

void LogView::scrollToBottom() {
  follow_ = true;
  GtkTextIter end;
  gtk_text_buffer_get_end_iter(buf_, &end);
  GtkTextMark* m = gtk_text_buffer_get_mark(buf_, "mc-end");
  if (!m) m = gtk_text_buffer_create_mark(buf_, "mc-end", &end, FALSE);
  else gtk_text_buffer_move_mark(buf_, m, &end);
  gtk_text_view_scroll_to_mark(GTK_TEXT_VIEW(view_), m, 0, TRUE, 0, 1);
}

gboolean LogView::pressed(GtkWidget* w, GdkEventButton* ev, gpointer p) {
  auto* self = static_cast<LogView*>(p);
  if (ev->type != GDK_BUTTON_PRESS || !self->onClick) return FALSE;
  if (ev->button != 3) return FALSE;
  int bx = 0, by = 0;
  gtk_text_view_window_to_buffer_coords(GTK_TEXT_VIEW(w), GTK_TEXT_WINDOW_WIDGET, int(ev->x), int(ev->y),
                                        &bx, &by);
  GtkTextIter it;
  gtk_text_view_get_iter_at_location(GTK_TEXT_VIEW(w), &it, bx, by);
  const int line = gtk_text_iter_get_line(&it);
  if (line < 0 || size_t(line) >= self->ids_.size() || self->ids_[line].empty()) return FALSE;
  self->onClick(self->ids_[line], reinterpret_cast<GdkEvent*>(ev));
  return TRUE;
}

GtkTextTag* LogView::tag(uint16_t fg, bool bold, int bg) {
  char name[32];
  std::snprintf(name, sizeof name, "f%04x%c%d", fg, bold ? 'b' : 'n', bg);
  GtkTextTagTable* tt = gtk_text_buffer_get_tag_table(buf_);
  if (GtkTextTag* t = gtk_text_tag_table_lookup(tt, name)) return t;
  GtkTextTag* t = gtk_text_buffer_create_tag(buf_, name, "foreground", hex565(fg).c_str(), "weight",
                                             bold ? PANGO_WEIGHT_BOLD : PANGO_WEIGHT_NORMAL, nullptr);
  if (bg >= 0) g_object_set(t, "background", hex565(uint16_t(bg)).c_str(), nullptr);
  return t;
}

GtkTextTag* LogView::lineTag(uint16_t bg) {
  char name[16];
  std::snprintf(name, sizeof name, "l%04x", bg);
  GtkTextTagTable* tt = gtk_text_buffer_get_tag_table(buf_);
  if (GtkTextTag* t = gtk_text_tag_table_lookup(tt, name)) return t;
  return gtk_text_buffer_create_tag(buf_, name, "paragraph-background", hex565(bg).c_str(), nullptr);
}

void LogView::setLines(std::vector<DisplayLine> lines) {
  // Where the view is now, to keep it there.
  std::string topId;
  if (!follow_) {
    GdkRectangle vis;
    gtk_text_view_get_visible_rect(GTK_TEXT_VIEW(view_), &vis);
    GtkTextIter it;
    int lineTop = 0;
    gtk_text_view_get_line_at_y(GTK_TEXT_VIEW(view_), &it, vis.y, &lineTop);
    for (int l = gtk_text_iter_get_line(&it); l >= 0 && size_t(l) < ids_.size(); ++l)
      if (!ids_[l].empty()) {
        topId = ids_[l];
        break;
      }
  }
  settling_ = true;
  const Theme& th = currentTheme();
  gtk_text_buffer_set_text(buf_, "", 0);
  ids_.clear();
  ids_.reserve(lines.size());
  GtkTextIter end;
  struct Cell {
    char32_t c;
    uint16_t fg;
    bool bold;
  };
  std::vector<Cell> cells;
  for (size_t li = 0; li < lines.size(); ++li) {
    DisplayLine& d = lines[li];
    cells.clear();
    for (const Span& s : d.spans)
      for (char32_t c : s.text) cells.push_back(Cell{c, s.fg, s.bold});
    int bubbleFrom = -1, bubbleTo = -1, bubbleBg = -1;
    if (d.bubble != DisplayLine::Bubble::None && !d.bubbleMeta) {
      bubbleFrom = d.bubbleCol;
      bubbleTo = d.bubbleCol + d.bubbleCols;
      bubbleBg = bubbleFill(th, d.bubble == DisplayLine::Bubble::Self);
      while (int(cells.size()) < bubbleTo) cells.push_back(Cell{U' ', th.fg, false});
    }
    gtk_text_buffer_get_end_iter(buf_, &end);
    const int lineStart = gtk_text_iter_get_offset(&end);
    size_t i = 0;
    while (i < cells.size()) {
      const int bgAt = int(i) >= bubbleFrom && int(i) < bubbleTo ? bubbleBg : -1;
      size_t j = i;
      std::u32string run;
      while (j < cells.size() && cells[j].fg == cells[i].fg && cells[j].bold == cells[i].bold &&
             (int(j) >= bubbleFrom && int(j) < bubbleTo ? bubbleBg : -1) == bgAt) {
        if (!isWideTail(cells[j].c)) run += cells[j].c;
        ++j;
      }
      const std::string u = u32ToUtf8(run);
      gtk_text_buffer_get_end_iter(buf_, &end);
      gtk_text_buffer_insert_with_tags(buf_, &end, u.c_str(), int(u.size()),
                                       tag(cells[i].fg, cells[i].bold, bgAt), nullptr);
      i = j;
    }
    gtk_text_buffer_get_end_iter(buf_, &end);
    if (d.mentionTint) {
      GtkTextIter a;
      gtk_text_buffer_get_iter_at_offset(buf_, &a, lineStart);
      gtk_text_buffer_insert(buf_, &end, "\n", 1);
      GtkTextIter e2;
      gtk_text_buffer_get_end_iter(buf_, &e2);
      gtk_text_buffer_get_iter_at_offset(buf_, &a, lineStart);
      gtk_text_buffer_apply_tag(buf_, lineTag(th.mentionBg), &a, &e2);
    } else if (li + 1 < lines.size()) {
      gtk_text_buffer_insert(buf_, &end, "\n", 1);
    }
    ids_.push_back(std::move(d.messageId));
  }
  if (follow_ || topId.empty()) {
    scrollToBottom();
  } else {
    for (size_t l = 0; l < ids_.size(); ++l)
      if (ids_[l] == topId) {
        GtkTextIter it;
        gtk_text_buffer_get_iter_at_line(buf_, &it, int(l));
        GtkTextMark* m = gtk_text_buffer_get_mark(buf_, "mc-top");
        if (!m) m = gtk_text_buffer_create_mark(buf_, "mc-top", &it, TRUE);
        else gtk_text_buffer_move_mark(buf_, m, &it);
        gtk_text_view_scroll_to_mark(GTK_TEXT_VIEW(view_), m, 0, TRUE, 0, 0);
        break;
      }
  }
  // Let the view settle (it lays out in idle) before scrolling counts as the user's.
  if (settleSource_) g_source_remove(settleSource_);
  settleSource_ = g_timeout_add(
      150,
      +[](gpointer p) -> gboolean {
        auto* self = static_cast<LogView*>(p);
        self->settling_ = false;
        self->settleSource_ = 0;
        return G_SOURCE_REMOVE;
      },
      this);
}

// ---- RowList --------------------------------------------------------------

RowList::RowList() {
  scroll_ = gtk_scrolled_window_new(nullptr, nullptr);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll_), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_widget_set_vexpand(scroll_, TRUE);
  gtk_widget_set_hexpand(scroll_, TRUE);
  list_ = gtk_list_box_new();
  gtk_list_box_set_selection_mode(GTK_LIST_BOX(list_), GTK_SELECTION_BROWSE);
  gtk_list_box_set_activate_on_single_click(GTK_LIST_BOX(list_), TRUE);
  empty_ = label("", "dim", true);
  gtk_widget_set_margin_top(empty_, 12);
  gtk_widget_set_margin_start(empty_, 12);
  gtk_widget_show(empty_);
  gtk_list_box_set_placeholder(GTK_LIST_BOX(list_), empty_);
  gtk_container_add(GTK_CONTAINER(scroll_), list_);
  g_signal_connect(list_, "row-activated", G_CALLBACK(activated), this);
  g_signal_connect(list_, "button-press-event", G_CALLBACK(pressed), this);
  g_signal_connect(list_, "key-press-event", G_CALLBACK(keyed), this);
  g_signal_connect(scroll_, "edge-reached", G_CALLBACK(edge), this);
}

void RowList::setEmptyText(const std::string& text) { gtk_label_set_text(GTK_LABEL(empty_), text.c_str()); }

void RowList::setDividers() { gtk_list_box_set_header_func(GTK_LIST_BOX(list_), divider, nullptr, nullptr); }

void RowList::divider(GtkListBoxRow* row, GtkListBoxRow* before, gpointer) {
  if (!before) {
    gtk_list_box_row_set_header(row, nullptr);
  } else if (!gtk_list_box_row_get_header(row)) {
    gtk_list_box_row_set_header(row, gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
  }
}

const Row* RowList::rowAt(GtkListBoxRow* r) const {
  if (!r) return nullptr;
  const int i = gtk_list_box_row_get_index(r);
  return i >= 0 && size_t(i) < rows_.size() ? &rows_[i] : nullptr;
}

std::string RowList::selectedKey() const {
  const Row* r = rowAt(gtk_list_box_get_selected_row(GTK_LIST_BOX(list_)));
  return r ? r->key : std::string();
}

void RowList::focus() {
  GtkListBoxRow* r = gtk_list_box_get_selected_row(GTK_LIST_BOX(list_));
  if (!r) r = gtk_list_box_get_row_at_index(GTK_LIST_BOX(list_), 0);
  if (r) gtk_widget_grab_focus(GTK_WIDGET(r));
  else gtk_widget_grab_focus(list_);
}

void RowList::setRows(std::vector<Row> rows) {
  if (rows == rows_) return;
  const std::string sel = selectedKey();
  GtkAdjustment* adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(scroll_));
  const double v = gtk_adjustment_get_value(adj);
  GtkWidget* f = gtk_window_get_focus(window());
  const bool hadFocus = f && (f == list_ || gtk_widget_is_ancestor(f, list_));
  GList* kids = gtk_container_get_children(GTK_CONTAINER(list_));
  for (GList* k = kids; k; k = k->next) gtk_widget_destroy(GTK_WIDGET(k->data));
  g_list_free(kids);
  rows_ = std::move(rows);
  GtkListBoxRow* reselect = nullptr;
  for (const Row& r : rows_) {
    GtkWidget* row = gtk_list_box_row_new();
    GtkWidget* box = hbox(8);
    GtkWidget* col = vbox(0);
    GtkWidget* t = label(r.text, r.heading ? "dim" : (r.dim ? "dim" : nullptr), true);
    if (r.bold || r.heading) addClass(t, "mc-heading");
    gtk_box_pack_start(GTK_BOX(col), t, FALSE, FALSE, 0);
    if (!r.detail.empty()) gtk_box_pack_start(GTK_BOX(col), label(r.detail, "dim", true), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), col, TRUE, TRUE, 0);
    if (!r.badge.empty()) {
      GtkWidget* b = label(r.badge, "mc-badge", false);
      gtk_widget_set_valign(b, GTK_ALIGN_START);
      gtk_box_pack_end(GTK_BOX(box), b, FALSE, FALSE, 0);
    }
    gtk_container_add(GTK_CONTAINER(row), box);
    if (r.heading) {
      gtk_list_box_row_set_selectable(GTK_LIST_BOX_ROW(row), FALSE);
      gtk_list_box_row_set_activatable(GTK_LIST_BOX_ROW(row), FALSE);
      gtk_widget_set_can_focus(row, FALSE);
    }
    gtk_widget_show_all(row);
    gtk_list_box_insert(GTK_LIST_BOX(list_), row, -1);
    if (!sel.empty() && r.key == sel && !reselect) reselect = GTK_LIST_BOX_ROW(row);
  }
  if (reselect) {
    gtk_list_box_select_row(GTK_LIST_BOX(list_), reselect);
    if (hadFocus) gtk_widget_grab_focus(GTK_WIDGET(reselect));
  }
  gtk_adjustment_set_value(adj, v);
}

void RowList::activated(GtkListBox*, GtkListBoxRow* r, gpointer p) {
  auto* self = static_cast<RowList*>(p);
  const Row* row = self->rowAt(r);
  if (row && !row->heading && self->onActivate) {
    const Row copy = *row;  // the handler may replace the rows
    self->onActivate(copy);
  }
}

gboolean RowList::pressed(GtkWidget*, GdkEventButton* ev, gpointer p) {
  auto* self = static_cast<RowList*>(p);
  if (ev->type != GDK_BUTTON_PRESS || ev->button != 3 || !self->onMenu) return FALSE;
  GtkListBoxRow* r = gtk_list_box_get_row_at_y(GTK_LIST_BOX(self->list_), int(ev->y));
  const Row* row = self->rowAt(r);
  if (!row || row->heading) return FALSE;
  gtk_list_box_select_row(GTK_LIST_BOX(self->list_), r);
  const Row copy = *row;
  self->onMenu(copy, reinterpret_cast<GdkEvent*>(ev));
  return TRUE;
}

gboolean RowList::keyed(GtkWidget*, GdkEventKey* ev, gpointer p) {
  auto* self = static_cast<RowList*>(p);
  const bool menuKey = ev->keyval == GDK_KEY_Menu || (ev->keyval == GDK_KEY_F10 && (ev->state & GDK_SHIFT_MASK));
  if (!menuKey || !self->onMenu) return FALSE;
  const Row* row = self->rowAt(gtk_list_box_get_selected_row(GTK_LIST_BOX(self->list_)));
  if (!row || row->heading) return FALSE;
  const Row copy = *row;
  self->onMenu(copy, reinterpret_cast<GdkEvent*>(ev));
  return TRUE;
}

void RowList::edge(GtkScrolledWindow*, GtkPositionType pos, gpointer p) {
  auto* self = static_cast<RowList*>(p);
  if (pos == GTK_POS_BOTTOM && self->onEnd) self->onEnd();
}

// ---- SlidePanel -----------------------------------------------------------

namespace {

std::vector<SlidePanel*>& slidePanels() {
  static std::vector<SlidePanel*> v;
  return v;
}

void moveInto(GtkWidget* w, GtkWidget* parent) {
  g_object_ref(w);
  if (GtkWidget* old = gtk_widget_get_parent(w)) gtk_container_remove(GTK_CONTAINER(old), w);
  gtk_container_add(GTK_CONTAINER(parent), w);
  g_object_unref(w);
}

}  // namespace

SlidePanel::SlidePanel(GtkWidget* main, GtkWidget* panel, Edge edge, int breakpoint,
                       const char* handleText)
    : panel_(panel), edge_(edge), breakpoint_(breakpoint) {
  overlay_ = gtk_overlay_new();
  gtk_widget_set_hexpand(overlay_, TRUE);
  gtk_widget_set_vexpand(overlay_, TRUE);
  box_ = hbox(0);
  gtk_container_add(GTK_CONTAINER(overlay_), box_);
  gtk_box_pack_start(GTK_BOX(box_), main, TRUE, TRUE, 0);
  gtk_widget_set_hexpand(panel_, FALSE);
  if (edge_ == Edge::Left) {
    gtk_box_pack_start(GTK_BOX(box_), panel_, FALSE, FALSE, 0);
    gtk_box_reorder_child(GTK_BOX(box_), panel_, 0);
  } else {
    gtk_box_pack_end(GTK_BOX(box_), panel_, FALSE, FALSE, 0);
  }

  // Over `main` while folded: a dimming scrim that closes the panel when
  // clicked, the sliding panel, and the handle.
  scrim_ = gtk_event_box_new();
  addClass(scrim_, "mc-scrim");
  gtk_widget_set_no_show_all(scrim_, TRUE);
  gtk_overlay_add_overlay(GTK_OVERLAY(overlay_), scrim_);
  g_signal_connect(scrim_, "button-press-event", G_CALLBACK(+[](GtkWidget*, GdkEventButton*, gpointer p) -> gboolean {
                     static_cast<SlidePanel*>(p)->setOpen(false);
                     return TRUE;
                   }),
                   this);

  revealer_ = gtk_revealer_new();
  gtk_revealer_set_transition_type(GTK_REVEALER(revealer_), edge_ == Edge::Left
                                                                ? GTK_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT
                                                                : GTK_REVEALER_TRANSITION_TYPE_SLIDE_LEFT);
  gtk_revealer_set_transition_duration(GTK_REVEALER(revealer_), 150);
  gtk_widget_set_halign(revealer_, edge_ == Edge::Left ? GTK_ALIGN_START : GTK_ALIGN_END);
  gtk_widget_set_valign(revealer_, GTK_ALIGN_FILL);
  addClass(revealer_, edge_ == Edge::Left ? "mc-slide-left" : "mc-slide-right");
  gtk_overlay_add_overlay(GTK_OVERLAY(overlay_), revealer_);
  gtk_overlay_set_overlay_pass_through(GTK_OVERLAY(overlay_), revealer_, TRUE);

  if (handleText) {
    handle_ = gtk_button_new_with_label(handleText);
    addClass(handle_, "mc-handle");
    gtk_widget_set_can_focus(handle_, FALSE);
    gtk_widget_set_halign(handle_, edge_ == Edge::Left ? GTK_ALIGN_START : GTK_ALIGN_END);
    gtk_widget_set_valign(handle_, GTK_ALIGN_START);
    gtk_widget_set_no_show_all(handle_, TRUE);
    gtk_widget_show(gtk_bin_get_child(GTK_BIN(handle_)));
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay_), handle_);
    g_signal_connect(handle_, "clicked", G_CALLBACK(+[](GtkButton*, gpointer p) {
                       static_cast<SlidePanel*>(p)->toggle();
                     }),
                     this);
  }

  g_signal_connect(overlay_, "size-allocate", G_CALLBACK(allocated), this);
  g_object_ref(overlay_);
  g_object_ref(scrim_);
  if (handle_) g_object_ref(handle_);
  slidePanels().push_back(this);
}

SlidePanel::~SlidePanel() {
  auto& v = slidePanels();
  v.erase(std::remove(v.begin(), v.end(), this), v.end());
  if (idle_) g_source_remove(idle_);
  g_signal_handlers_disconnect_by_data(overlay_, this);
  g_signal_handlers_disconnect_by_data(scrim_, this);
  g_object_unref(scrim_);
  if (handle_) {
    g_signal_handlers_disconnect_by_data(handle_, this);
    g_object_unref(handle_);
  }
  g_object_unref(overlay_);
}

void SlidePanel::allocated(GtkWidget*, GdkRectangle* a, gpointer p) {
  auto* self = static_cast<SlidePanel*>(p);
  self->wantFolded_ = a->width < self->breakpoint_;
  // Moving the panel during allocation would reallocate under GTK: wait.
  if (self->wantFolded_ != self->folded_ && !self->idle_) self->idle_ = g_idle_add(applyIdle, self);
}

gboolean SlidePanel::applyIdle(gpointer p) {
  auto* self = static_cast<SlidePanel*>(p);
  self->idle_ = 0;
  self->apply();
  return G_SOURCE_REMOVE;
}

void SlidePanel::apply() {
  if (wantFolded_ == folded_) return;
  folded_ = wantFolded_;
  open_ = false;
  if (folded_) {
    gtk_revealer_set_transition_type(GTK_REVEALER(revealer_), GTK_REVEALER_TRANSITION_TYPE_NONE);
    gtk_revealer_set_reveal_child(GTK_REVEALER(revealer_), FALSE);
    moveInto(panel_, revealer_);
    gtk_revealer_set_transition_type(GTK_REVEALER(revealer_), edge_ == Edge::Left
                                                                  ? GTK_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT
                                                                  : GTK_REVEALER_TRANSITION_TYPE_SLIDE_LEFT);
  } else {
    g_object_ref(panel_);
    gtk_container_remove(GTK_CONTAINER(revealer_), panel_);
    if (edge_ == Edge::Left) {
      gtk_box_pack_start(GTK_BOX(box_), panel_, FALSE, FALSE, 0);
      gtk_box_reorder_child(GTK_BOX(box_), panel_, 0);
    } else {
      gtk_box_pack_end(GTK_BOX(box_), panel_, FALSE, FALSE, 0);
    }
    g_object_unref(panel_);
  }
  sync();
  if (onFold) onFold(folded_);
}

void SlidePanel::sync() {
  gtk_widget_set_visible(panel_, enabled_);
  gtk_widget_set_visible(revealer_, folded_ && enabled_);
  gtk_revealer_set_reveal_child(GTK_REVEALER(revealer_), folded_ && enabled_ && open_);
  gtk_widget_set_visible(scrim_, folded_ && enabled_ && open_);
  if (handle_) gtk_widget_set_visible(handle_, folded_ && enabled_ && !open_);
}

void SlidePanel::setOpen(bool open) {
  open = open && folded_ && enabled_;
  if (open == open_) return;
  open_ = open;
  sync();
  if (open_) gtk_widget_child_focus(panel_, GTK_DIR_TAB_FORWARD);
}

void SlidePanel::setEnabled(bool on) {
  enabled_ = on;
  if (!on) open_ = false;
  sync();
}

void SlidePanel::setHandleText(const std::string& text) {
  if (handle_) gtk_button_set_label(GTK_BUTTON(handle_), text.c_str());
}

bool SlidePanel::closeAny() {
  for (SlidePanel* p : slidePanels()) {
    if (p->open_) {
      p->setOpen(false);
      return true;
    }
  }
  return false;
}

}  // namespace gapp
