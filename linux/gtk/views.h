// SPDX-License-Identifier: GPL-3.0-or-later
// Reusable GTK views for the pages: LogView draws lib/core's laid-out
// DisplayLines (rooms, C-Mail, entries) in a monospace text view, and RowList
// is a selectable list of one- or two-line rows (rooms, Feed, guilds …).
#pragma once

#include <gtk/gtk.h>

#include <functional>
#include <string>
#include <vector>

#include "ui/room_layout.h"

namespace gapp {

class LogView {
 public:
  LogView();
  ~LogView();
  GtkWidget* widget() const { return scroll_; }
  // Replaces every line. Following the bottom stays there; otherwise the
  // line at the top of the view stays at the top (older lines prepended).
  void setLines(std::vector<rc::DisplayLine> lines);
  // The width the page should lay out at, in columns.
  int cols() const { return cols_; }
  bool atBottom() const;
  void scrollToBottom();
  // The column count changed (window resized, text size): lay out again.
  std::function<void()> onCols;
  // Scrolled to the very top: load older lines.
  std::function<void()> onTop;
  // A click on a message line (any button), with the event for a menu.
  std::function<void(const std::string& messageId, const GdkEvent* ev)> onClick;
  void restyle();

 private:
  static void sizeAllocated(GtkWidget*, GdkRectangle*, gpointer);
  static void valueChanged(GtkAdjustment*, gpointer);
  static gboolean pressed(GtkWidget*, GdkEventButton*, gpointer);
  static gboolean colsIdle(gpointer);
  GtkTextTag* tag(uint16_t fg, bool bold, int bg);  // bg -1: none
  GtkTextTag* lineTag(uint16_t bg);

  GtkWidget* scroll_ = nullptr;
  GtkAdjustment* adj_ = nullptr;
  GtkWidget* view_ = nullptr;
  GtkTextBuffer* buf_ = nullptr;
  std::vector<std::string> ids_;
  int cols_ = 80;
  int pendingCols_ = 0;
  guint colsSource_ = 0;
  guint settleSource_ = 0;
  bool follow_ = true;
  bool topFired_ = false;
  bool settling_ = false;
};

struct Row {
  std::string key;     // what the page knows the row by (slug, id …)
  std::string text;    // the first line
  std::string detail;  // a dim second line, or ""
  std::string badge;   // right-aligned, or ""
  bool bold = false;
  bool dim = false;       // the whole row dim; still selectable
  bool heading = false;   // a group heading: not selectable
  bool operator==(const Row& o) const {
    return key == o.key && text == o.text && detail == o.detail && badge == o.badge &&
           bold == o.bold && dim == o.dim && heading == o.heading;
  }
};

class RowList {
 public:
  RowList();
  GtkWidget* widget() const { return scroll_; }
  GtkWidget* list() const { return list_; }
  // Rebuilds only when the rows differ; keeps the selection by key and the
  // scroll position.
  void setRows(std::vector<Row> rows);
  const std::vector<Row>& rows() const { return rows_; }
  // Enter or a double click (single click activates too, as GTK does).
  std::function<void(const Row&)> onActivate;
  // Right click, the Menu key or Shift+F10.
  std::function<void(const Row&, const GdkEvent* ev)> onMenu;
  // Scrolled to the end: load the next page.
  std::function<void()> onEnd;
  // Placeholder shown while there are no rows ("Loading…", "Nothing here").
  void setEmptyText(const std::string& text);
  std::string selectedKey() const;
  void focus();

 private:
  static void activated(GtkListBox*, GtkListBoxRow*, gpointer);
  static gboolean pressed(GtkWidget*, GdkEventButton*, gpointer);
  static gboolean keyed(GtkWidget*, GdkEventKey*, gpointer);
  static void edge(GtkScrolledWindow*, GtkPositionType, gpointer);
  const Row* rowAt(GtkListBoxRow* r) const;

  GtkWidget* scroll_ = nullptr;
  GtkWidget* list_ = nullptr;
  GtkWidget* empty_ = nullptr;
  std::vector<Row> rows_;
};

}  // namespace gapp
