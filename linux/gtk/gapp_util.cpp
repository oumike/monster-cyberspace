// SPDX-License-Identifier: GPL-3.0-or-later
// The GTK desktop app's small helpers: dialogs, menus, widget shortcuts and
// text conversions shared by the pages.
#include <pango/pangocairo.h>

#include <cstdio>

#include "app/app_state.h"
#include "gapp.h"
#include "ui/text_width.h"
#include "util/utf8.h"

using namespace rc;

namespace gapp {

namespace {

struct Closure {
  std::function<void()> f;
};

void runClosure(GtkWidget*, gpointer p) { static_cast<Closure*>(p)->f(); }
void freeClosure(gpointer p, GClosure*) { delete static_cast<Closure*>(p); }

}  // namespace

std::string hex565(uint16_t c) {
  const int r = (c >> 11) & 0x1f, g = (c >> 5) & 0x3f, b = c & 0x1f;
  char buf[8];
  std::snprintf(buf, sizeof buf, "#%02x%02x%02x", (r * 255 + 15) / 31, (g * 255 + 31) / 63,
                (b * 255 + 15) / 31);
  return buf;
}

std::string displayUtf8(std::u32string_view s) {
  std::u32string out;
  out.reserve(s.size());
  for (char32_t c : s)
    if (!isWideTail(c)) out += c;
  return u32ToUtf8(out);
}

int fontPx() {
  switch (app().cfg.textSize) {
    case TextSize::Comfortable: return 16;
    case TextSize::Large: return 20;
    default: return 14;
  }
}

int columnsFor(GtkWidget* w, int widthPx) {
  PangoLayout* l = gtk_widget_create_pango_layout(w, "MMMMMMMMMM");
  int pw = 0, ph = 0;
  pango_layout_get_pixel_size(l, &pw, &ph);
  g_object_unref(l);
  const double cw = pw > 0 ? pw / 10.0 : fontPx() * 0.5;
  const int cols = int(widthPx / cw);
  return cols < 20 ? 20 : cols;
}

void addClass(GtkWidget* w, const char* cssClass) {
  if (cssClass && *cssClass) gtk_style_context_add_class(gtk_widget_get_style_context(w), cssClass);
}

GtkWidget* label(const std::string& text, const char* cssClass, bool wrap) {
  GtkWidget* l = gtk_label_new(text.c_str());
  gtk_label_set_xalign(GTK_LABEL(l), 0);
  if (wrap) {
    gtk_label_set_line_wrap(GTK_LABEL(l), TRUE);
    gtk_label_set_line_wrap_mode(GTK_LABEL(l), PANGO_WRAP_WORD_CHAR);
  }
  addClass(l, cssClass);
  return l;
}

void onClicked(GtkWidget* b, std::function<void()> f) {
  g_signal_connect_data(b, "clicked", G_CALLBACK(runClosure), new Closure{std::move(f)}, freeClosure,
                        GConnectFlags(0));
}

GtkWidget* button(const std::string& text, std::function<void()> onClick) {
  GtkWidget* b = gtk_button_new_with_label(text.c_str());
  onClicked(b, std::move(onClick));
  return b;
}

void onActivate(GtkWidget* entry, std::function<void()> f) {
  g_signal_connect_data(entry, "activate", G_CALLBACK(runClosure), new Closure{std::move(f)},
                        freeClosure, GConnectFlags(0));
}

void onDestroy(GtkWidget* w, std::function<void()> f) {
  g_signal_connect_data(w, "destroy", G_CALLBACK(runClosure), new Closure{std::move(f)}, freeClosure,
                        GConnectFlags(0));
}

std::string entryText(GtkWidget* entry) { return gtk_entry_get_text(GTK_ENTRY(entry)); }

GtkWidget* vbox(int spacing) {
  GtkWidget* b = gtk_box_new(GTK_ORIENTATION_VERTICAL, spacing);
  return b;
}

GtkWidget* hbox(int spacing) { return gtk_box_new(GTK_ORIENTATION_HORIZONTAL, spacing); }

GtkWidget* flowBar() {
  GtkWidget* f = gtk_flow_box_new();
  gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(f), GTK_SELECTION_NONE);
  gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(f), FALSE);
  gtk_flow_box_set_column_spacing(GTK_FLOW_BOX(f), 6);
  gtk_flow_box_set_row_spacing(GTK_FLOW_BOX(f), 4);
  gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(f), 32);
  gtk_widget_set_valign(f, GTK_ALIGN_CENTER);
  return f;
}

void flowAdd(GtkWidget* flow, GtkWidget* w) {
  gtk_container_add(GTK_CONTAINER(flow), w);
  GtkWidget* child = gtk_widget_get_parent(w);
  if (!GTK_IS_FLOW_BOX_CHILD(child)) return;
  gtk_widget_set_can_focus(child, FALSE);
  // A hidden button hides its cell too, so it leaves no gap.
  gtk_widget_set_no_show_all(child, gtk_widget_get_no_show_all(w));
  gtk_widget_set_visible(child, gtk_widget_get_visible(w) || !gtk_widget_get_no_show_all(w));
  g_signal_connect(w, "notify::visible", G_CALLBACK(+[](GObject* o, GParamSpec*, gpointer c) {
                     gtk_widget_set_visible(GTK_WIDGET(c), gtk_widget_get_visible(GTK_WIDGET(o)));
                   }),
                   child);
}

namespace {

GtkWidget* dialog(const std::string& title, const char* yes) {
  GtkWidget* d = gtk_dialog_new_with_buttons(title.c_str(), window(),
                                             GtkDialogFlags(GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT),
                                             "Cancel", GTK_RESPONSE_CANCEL, yes, GTK_RESPONSE_OK, nullptr);
  gtk_dialog_set_default_response(GTK_DIALOG(d), GTK_RESPONSE_OK);
  GtkWidget* area = gtk_dialog_get_content_area(GTK_DIALOG(d));
  gtk_container_set_border_width(GTK_CONTAINER(area), 10);
  gtk_box_set_spacing(GTK_BOX(area), 8);
  return d;
}

}  // namespace

bool confirm(const std::string& question, const std::string& yes) {
  GtkWidget* d = dialog("Monster for Cyberspace", yes.c_str());
  GtkWidget* area = gtk_dialog_get_content_area(GTK_DIALOG(d));
  gtk_box_pack_start(GTK_BOX(area), label(question), TRUE, TRUE, 0);
  gtk_widget_show_all(d);
  const bool ok = gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_OK;
  gtk_widget_destroy(d);
  return ok;
}

bool askText(const std::string& title, const std::string& prompt, std::string& text, bool password,
             bool multiline) {
  GtkWidget* d = dialog(title, "OK");
  GtkWidget* area = gtk_dialog_get_content_area(GTK_DIALOG(d));
  if (!prompt.empty()) gtk_box_pack_start(GTK_BOX(area), label(prompt), FALSE, FALSE, 0);
  GtkWidget* in = nullptr;
  if (multiline) {
    GtkWidget* sw = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_widget_set_size_request(sw, 520, 220);
    in = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(in), GTK_WRAP_WORD_CHAR);
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(in)), text.c_str(), -1);
    gtk_container_add(GTK_CONTAINER(sw), in);
    gtk_box_pack_start(GTK_BOX(area), sw, TRUE, TRUE, 0);
  } else {
    in = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(in), text.c_str());
    gtk_entry_set_visibility(GTK_ENTRY(in), !password);
    gtk_entry_set_activates_default(GTK_ENTRY(in), TRUE);
    gtk_entry_set_width_chars(GTK_ENTRY(in), 40);
    gtk_box_pack_start(GTK_BOX(area), in, FALSE, FALSE, 0);
  }
  gtk_widget_show_all(d);
  gtk_widget_grab_focus(in);
  const bool ok = gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_OK;
  if (ok) {
    if (multiline) {
      GtkTextBuffer* b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(in));
      GtkTextIter s, e;
      gtk_text_buffer_get_bounds(b, &s, &e);
      gchar* t = gtk_text_buffer_get_text(b, &s, &e, FALSE);
      text = t;
      g_free(t);
    } else {
      text = gtk_entry_get_text(GTK_ENTRY(in));
    }
  }
  if (password && !multiline) gtk_entry_set_text(GTK_ENTRY(in), "");
  gtk_widget_destroy(d);
  return ok;
}

int choose(const std::string& title, const std::vector<std::string>& options) {
  GtkWidget* d = dialog(title, "OK");
  GtkWidget* area = gtk_dialog_get_content_area(GTK_DIALOG(d));
  GtkWidget* sw = gtk_scrolled_window_new(nullptr, nullptr);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_widget_set_size_request(sw, 360, std::min<int>(400, 40 + int(options.size()) * 28));
  GtkWidget* list = gtk_list_box_new();
  for (const std::string& o : options) gtk_list_box_insert(GTK_LIST_BOX(list), label(o, nullptr, false), -1);
  if (!options.empty())
    gtk_list_box_select_row(GTK_LIST_BOX(list), gtk_list_box_get_row_at_index(GTK_LIST_BOX(list), 0));
  g_signal_connect(list, "row-activated", G_CALLBACK(+[](GtkListBox*, GtkListBoxRow*, gpointer dd) {
                     gtk_dialog_response(GTK_DIALOG(dd), GTK_RESPONSE_OK);
                   }),
                   d);
  gtk_container_add(GTK_CONTAINER(sw), list);
  gtk_box_pack_start(GTK_BOX(area), sw, TRUE, TRUE, 0);
  gtk_widget_show_all(d);
  int pick = -1;
  if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_OK) {
    GtkListBoxRow* r = gtk_list_box_get_selected_row(GTK_LIST_BOX(list));
    if (r) pick = gtk_list_box_row_get_index(r);
  }
  gtk_widget_destroy(d);
  return pick;
}

void info(const std::string& title, const std::string& text) {
  GtkWidget* d = gtk_dialog_new_with_buttons(title.c_str(), window(),
                                             GtkDialogFlags(GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT),
                                             "Close", GTK_RESPONSE_OK, nullptr);
  GtkWidget* area = gtk_dialog_get_content_area(GTK_DIALOG(d));
  gtk_container_set_border_width(GTK_CONTAINER(area), 10);
  GtkWidget* sw = gtk_scrolled_window_new(nullptr, nullptr);
  gtk_widget_set_size_request(sw, 560, 320);
  GtkWidget* l = label(text);
  gtk_label_set_selectable(GTK_LABEL(l), TRUE);
  gtk_widget_set_valign(l, GTK_ALIGN_START);
  gtk_container_add(GTK_CONTAINER(sw), l);
  gtk_box_pack_start(GTK_BOX(area), sw, TRUE, TRUE, 0);
  gtk_widget_show_all(d);
  gtk_dialog_run(GTK_DIALOG(d));
  gtk_widget_destroy(d);
}

void popupMenu(const std::vector<MenuItem>& items, GtkWidget* anchor, const GdkEvent* trigger) {
  GtkWidget* menu = gtk_menu_new();
  for (const MenuItem& it : items) {
    GtkWidget* mi;
    if (!it.run) {
      mi = gtk_separator_menu_item_new();
    } else {
      mi = gtk_menu_item_new_with_label(it.label.c_str());
      gtk_widget_set_sensitive(mi, it.sensitive);
      g_signal_connect_data(mi, "activate", G_CALLBACK(+[](GtkMenuItem*, gpointer p) {
                              // Run after the menu has gone, so a dialog it opens gets the grab.
                              auto* c = new Closure{static_cast<Closure*>(p)->f};
                              g_idle_add(
                                  +[](gpointer q) -> gboolean {
                                    auto* cc = static_cast<Closure*>(q);
                                    cc->f();
                                    delete cc;
                                    return G_SOURCE_REMOVE;
                                  },
                                  c);
                            }),
                            new Closure{it.run}, freeClosure, GConnectFlags(0));
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);
  }
  gtk_widget_show_all(menu);
  gtk_menu_attach_to_widget(GTK_MENU(menu), GTK_WIDGET(window()), nullptr);
  g_signal_connect(menu, "deactivate", G_CALLBACK(+[](GtkMenuShell* m, gpointer) {
                     g_idle_add(
                         +[](gpointer w) -> gboolean {
                           gtk_widget_destroy(GTK_WIDGET(w));
                           return G_SOURCE_REMOVE;
                         },
                         m);
                   }),
                   nullptr);
  if (trigger && gdk_event_get_event_type(trigger) == GDK_BUTTON_PRESS) {
    gtk_menu_popup_at_pointer(GTK_MENU(menu), trigger);
  } else if (anchor) {
    gtk_menu_popup_at_widget(GTK_MENU(menu), anchor, GDK_GRAVITY_SOUTH_WEST, GDK_GRAVITY_NORTH_WEST,
                             trigger);
  } else {
    gtk_menu_popup_at_pointer(GTK_MENU(menu), trigger);
  }
}

}  // namespace gapp
