// SPDX-License-Identifier: GPL-3.0-or-later
// The GTK desktop app's frame: window, sidebar, status header, page stack,
// banner, theme CSS and the event pump that ui_task runs on the LVGL builds.
#include "gapp.h"

#include <string>

#include <algorithm>
#include <cstdio>
#include <map>

#include "app/app_state.h"
#include "app/queues.h"
#include "chat/chat_source.h"
#include "feature_flags.h"
#include "hal/board.h"
#include "views.h"
#include "store/locked_chat.h"
#include "store/locked_feed.h"
#include "store/settings.h"
#include "ui/text_width.h"
#include "ui/theme.h"
#include "ui/unread_inbox.h"
#include "chat/room_read.h"
#include "config/phrases.h"
#if RC_FEAT_MASCOT
#include "store/mascot_store.h"
#endif
#include "util/utf8.h"

using namespace rc;

namespace gapp {

namespace {

constexpr size_t kMaxMentionNotes = 50;  // as ui_task: the oldest go first

std::map<PageId, PageFactory>& registry() {
  static std::map<PageId, PageFactory> r;
  return r;
}

std::vector<EventListener>& listeners() {
  static std::vector<EventListener> l;
  return l;
}

struct Entry {
  PageId id;
  std::unique_ptr<Page> page;
  std::string name;  // the GtkStack child's name
};

struct NavOp {
  enum Kind { Go, Back, Section, Replace } kind;
  PageId id;
  std::string arg, arg2;
};

GtkWidget* win = nullptr;
GtkWidget* stack = nullptr;
GtkWidget* sidebar = nullptr;
GtkWidget* sideScroll = nullptr;
GtkWidget* backBtn = nullptr;
GtkWidget* menuBtn = nullptr;
SlidePanel* navPanel = nullptr;
GtkWidget* titleLbl = nullptr;
GtkWidget* statusLbl = nullptr;
GtkWidget* bannerRev = nullptr;
GtkWidget* bannerLbl = nullptr;
GtkCssProvider* css = nullptr;
std::vector<Entry> pages;
std::vector<NavOp> navOps;
guint navIdle = 0;
guint bannerTimer = 0;
int pageSerial = 0;
std::string openRoom;
bool sideSyncing = false;
int64_t lastActivity = 0;
std::string lastStatus;

struct SideItem {
  PageId id;
  const char* label;
  GtkWidget* row = nullptr;
  GtkWidget* badge = nullptr;
};
std::vector<SideItem> sideItems;

Page* top() { return pages.empty() ? nullptr : pages.back().page.get(); }

// ---- CSS -----------------------------------------------------------------

void applyCss() {
  const Theme& t = currentTheme();
  const int px = fontPx();
  const std::string bg = hex565(t.bg), fg = hex565(t.fg), dim = hex565(t.dim);
  const std::string barBg = hex565(t.barBg), barFg = hex565(t.barFg);
  const std::string selBg = hex565(t.selectBg), selFg = hex565(t.selectFg);
  const std::string drawerBg = hex565(t.drawerBg), edge = hex565(t.drawerEdge);
  const std::string inputBg = hex565(t.inputBg), err = hex565(t.error);
  const std::string hintBg = hex565(t.hintBg), hintFg = hex565(t.hintFg);
  const std::string cursor = hex565(t.cursorBg), sys = hex565(t.sys), time = hex565(t.time);
  char buf[8192];
  std::snprintf(buf, sizeof buf, R"css(
* { font-family: "Terminus", "xos4 Terminus", "Terminus (TTF)", monospace; font-size: %dpx;
    border-radius: 0; text-shadow: none; -gtk-icon-shadow: none; }
window, .mc-page, stack, scrolledwindow, viewport { background-color: %s; color: %s; }
box, grid, label { background-color: transparent; }
label { color: inherit; }
.dim, .dim label { color: %s; }
.mc-sys { color: %s; }
.mc-time { color: %s; }
.mc-error { color: %s; }
.mc-heading { font-weight: bold; }
.mc-bar, .mc-bar box, .mc-bar label { background-color: %s; color: %s; }
.mc-bar { padding: 2px 6px; border-bottom: 1px solid %s; }
.mc-bar button { background-color: %s; color: %s; border: none; padding: 0 8px; }
.mc-side, .mc-side list, .mc-side row, .mc-side viewport { background-color: %s; color: %s; }
.mc-side { border-right: 1px solid %s; }
.mc-side row { padding: 4px 10px; }
.mc-side row:selected, .mc-side row:selected label { background-color: %s; color: %s; }
.mc-badge { color: %s; font-weight: bold; }
list, row { background-color: %s; color: %s; }
row { padding: 2px 6px; }
row:selected, row:selected label, row:hover, row:hover label { background-color: %s; color: %s; }
entry, textview, textview text, spinbutton, combobox, combobox box, combobox button {
  background-color: %s; color: %s; caret-color: %s; border: 1px solid %s; box-shadow: none;
  background-image: none; }
textview.mc-log, textview.mc-log text { border: none; background-color: %s; }
entry selection, textview text selection, label selection { background-color: %s; color: %s; }
button { background-color: %s; color: %s; border: 1px solid %s; padding: 2px 10px;
  background-image: none; box-shadow: none; }
button:hover, button:focus, button:checked { background-color: %s; color: %s; }
button:disabled, button:disabled label { color: %s; }
checkbutton, radiobutton, switch { color: %s; }
switch { background-color: %s; border: 1px solid %s; }
switch:checked { background-color: %s; }
switch slider { background-color: %s; border: 1px solid %s; }
check, radio { background-color: %s; border: 1px solid %s; color: %s; background-image: none; }
check:checked, radio:checked { background-color: %s; color: %s; }
menu, menuitem, popover, popover box, .popup, .context-menu, dialog, dialog box, messagedialog .dialog-action-box {
  background-color: %s; color: %s; }
menu, popover { border: 1px solid %s; }
menuitem:hover, menuitem:hover label, modelbutton:hover { background-color: %s; color: %s; }
modelbutton { color: %s; }
.mc-banner, .mc-banner label { background-color: %s; color: %s; padding: 3px 8px; }
.mc-banner.error, .mc-banner.error label { background-color: %s; color: %s; }
scrollbar, scrollbar trough { background-color: %s; border: none; }
scrollbar slider { background-color: %s; min-width: 6px; min-height: 6px; border: none; }
separator { background-color: %s; }
headerbar, .titlebar { background-color: %s; color: %s; background-image: none; border: none; box-shadow: none; }
)css",
                px, bg.c_str(), fg.c_str(), dim.c_str(), sys.c_str(), time.c_str(), err.c_str(),
                barBg.c_str(), barFg.c_str(), edge.c_str(), barBg.c_str(), barFg.c_str(),
                drawerBg.c_str(), fg.c_str(), edge.c_str(), selBg.c_str(), selFg.c_str(),
                err.c_str(), bg.c_str(), fg.c_str(), selBg.c_str(), selFg.c_str(),
                inputBg.c_str(), fg.c_str(), cursor.c_str(), edge.c_str(), bg.c_str(),
                selBg.c_str(), selFg.c_str(), barBg.c_str(), barFg.c_str(), edge.c_str(),
                selBg.c_str(), selFg.c_str(), dim.c_str(), fg.c_str(), inputBg.c_str(),
                edge.c_str(), selBg.c_str(), barFg.c_str(), edge.c_str(), inputBg.c_str(),
                edge.c_str(), fg.c_str(), selBg.c_str(), selFg.c_str(), drawerBg.c_str(),
                fg.c_str(), edge.c_str(), selBg.c_str(), selFg.c_str(), fg.c_str(),
                hintBg.c_str(), hintFg.c_str(), err.c_str(), bg.c_str(), bg.c_str(),
                dim.c_str(), edge.c_str(), barBg.c_str(), barFg.c_str());
  if (!css) {
    css = gtk_css_provider_new();
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css),
                                              GTK_STYLE_PROVIDER_PRIORITY_USER);
  }
  char extra[1024];
  std::snprintf(extra, sizeof extra, R"css(
combobox button, combobox box, combobox cellview { background-color: %s; color: %s; }
combobox box, combobox cellview, combobox button button { border: none; }
combobox button:focus, combobox button:hover { border-color: %s; }
scale trough { background-color: %s; border: 1px solid %s; min-height: 4px; background-image: none; }
scale highlight { background-color: %s; border: none; background-image: none; }
scale slider { background-color: %s; border: 1px solid %s; background-image: none; box-shadow: none; }
flowbox, flowboxchild { background-color: transparent; padding: 0; }
.mc-scrim { background-color: rgba(0, 0, 0, 0.45); }
.mc-users { border-left: 1px solid %s; }
button.mc-handle { background-color: %s; color: %s; border: 1px solid %s; padding: 2px 8px; margin: 4px; }
)css",
                inputBg.c_str(), fg.c_str(), selBg.c_str(), inputBg.c_str(), edge.c_str(),
                selBg.c_str(), fg.c_str(), edge.c_str(), edge.c_str(), barBg.c_str(), barFg.c_str(),
                edge.c_str());
  const std::string all = std::string(buf) + extra;
  gtk_css_provider_load_from_data(css, all.c_str(), -1, nullptr);
}

// ---- header and sidebar ---------------------------------------------------

void updateTitle() {
  Page* p = top();
  gtk_label_set_text(GTK_LABEL(titleLbl), p ? p->title().c_str() : "");
  gtk_widget_set_visible(backBtn, pages.size() > 1);
}

int unreadTotal() {
  std::vector<ConversationInfo> convs =
      lockedChat().with([](ChatState& s) { return s.conversations; });
  size_t notices = 0;
#if RC_FEAT_ENTRIES
  notices = lockedFeed().with([](FeedState& s) { return s.notices.size(); });
#endif
  return unreadCount(convs, app().mentions.size(), notices);
}

void updateStatus() {
  std::string s;
  const int unread = app().auth == 1 ? unreadTotal() : 0;
  int rooms = 0, mail = 0;
  if (app().auth == 1) {
    rooms = lockedChat().with([](ChatState& st) { return int(unreadRooms(st.rooms, st.readAt).size()); });
    mail = cmailUnread();
  }
  for (SideItem& it : sideItems) {
    int n = 0;
    if (it.id == PageId::Rooms) n = rooms;
    if (it.id == PageId::Conversations) n = mail;
    if (it.id == PageId::Unread) n = unread;
    const std::string b = n > 0 ? std::to_string(n) : "";
    if (b != gtk_label_get_text(GTK_LABEL(it.badge))) gtk_label_set_text(GTK_LABEL(it.badge), b.c_str());
  }
  if (unread > 0) s += "\u2709" + std::to_string(unread) + "  ";
  if (!app().user.empty()) s += "@" + app().user + "  ";
  s += app().conn == 2 ? "\u25CF live" : app().conn == 1 ? "\u25CC reconnecting" : "\u2715 offline";
  const int bat = batteryShown();
  if (bat >= 0) s += "  " + std::to_string(bat) + "%";
  s += "  " + clockText();
  if (s != lastStatus) {
    lastStatus = s;
    gtk_label_set_text(GTK_LABEL(statusLbl), s.c_str());
  }
  const bool signedIn = app().auth == 1;
  if (navPanel) {
    navPanel->setEnabled(signedIn);
    gtk_widget_set_visible(menuBtn, signedIn && navPanel->folded());
  }
}

void syncSidebar() {
  if (pages.empty()) return;
  sideSyncing = true;
  const PageId root = pages.front().id;
  GtkListBoxRow* sel = nullptr;
  for (SideItem& it : sideItems)
    if (it.id == root) sel = GTK_LIST_BOX_ROW(it.row);
  if (sel) gtk_list_box_select_row(GTK_LIST_BOX(sidebar), sel);
  else gtk_list_box_unselect_all(GTK_LIST_BOX(sidebar));
  sideSyncing = false;
}

// ---- navigation -----------------------------------------------------------

std::unique_ptr<Page> make(PageId id, const std::string& a, const std::string& b) {
  auto it = registry().find(id);
  if (it == registry().end()) {
    std::fprintf(stderr, "[gtk] no page %d\n", int(id));
    return nullptr;
  }
  return it->second(a, b);
}

void showTop() {
  Page* p = top();
  if (!p) return;
  gtk_stack_set_visible_child_name(GTK_STACK(stack), pages.back().name.c_str());
  p->show();
  updateTitle();
  syncSidebar();
  if (GtkWidget* f = p->focusWidget()) gtk_widget_grab_focus(f);
}

void popEntry() {
  Entry e = std::move(pages.back());
  pages.pop_back();
  // Keep the tree alive until the page's destructor has disconnected its handlers.
  GtkWidget* w = GTK_WIDGET(g_object_ref(e.page->widget()));
  gtk_container_remove(GTK_CONTAINER(stack), w);
  e.page.reset();
  gtk_widget_destroy(w);
  g_object_unref(w);
}

void push(PageId id, const std::string& a, const std::string& b) {
  std::unique_ptr<Page> p = make(id, a, b);
  if (!p) return;
  std::string name = "p" + std::to_string(++pageSerial);
  GtkWidget* w = p->widget();
  addClass(w, "mc-page");
  gtk_widget_show_all(w);
  gtk_stack_add_named(GTK_STACK(stack), w, name.c_str());
  pages.push_back(Entry{id, std::move(p), name});
}

void runNav() {
  std::vector<NavOp> ops = std::move(navOps);
  navOps.clear();
  for (const NavOp& op : ops) {
    if (Page* p = top()) p->hide();
    switch (op.kind) {
      case NavOp::Go:
        push(op.id, op.arg, op.arg2);
        break;
      case NavOp::Back:
        if (pages.size() > 1) popEntry();
        break;
      case NavOp::Replace:
        if (!pages.empty()) popEntry();
        push(op.id, op.arg, op.arg2);
        break;
      case NavOp::Section:
        while (!pages.empty()) popEntry();
        push(op.id, op.arg, op.arg2);
        break;
    }
    showTop();
  }
}

gboolean navIdleCb(gpointer) {
  navIdle = 0;
  runNav();
  return G_SOURCE_REMOVE;
}

void queueNav(NavOp op) {
  navOps.push_back(std::move(op));
  if (!navIdle) navIdle = g_idle_add(navIdleCb, nullptr);
}

// ---- events ---------------------------------------------------------------

void handleEvent(const Event& e) {
  switch (e.type) {
    case EvtType::ConnState:
      app().conn = e.code;
      break;
    case EvtType::AuthState:
      if (e.ok) {
        app().auth = e.code;
        app().user = e.code == 0 ? std::string() : e.text;
        if (e.code == 0) app().mentions.clear();
        app().authNote.clear();
      } else {
        app().authNote = e.text;
      }
      if (e.ok && e.code == 0 && (pages.empty() || pages.front().id != PageId::Login))
        section(PageId::Login);
      if (e.ok && e.code != 0 && !pages.empty() && pages.front().id == PageId::Login) {
        section(PageId::Rooms);
        go(PageId::Room, app().cfg.lastRoom);
      }
      break;
    case EvtType::PrefsChanged: {
      app().cfg.buzzer = e.ok;
      parseThemeId(e.text, app().cfg.theme);
      app().cfg.textSize = textSizeFromIndex(e.code);
      settings::saveUiPrefs(app().cfg);
      restyleAll();
      break;
    }
    case EvtType::Banner:
      banner(e.text, !e.ok);
      break;
    case EvtType::WifiState:
      if (e.code >= 0) {
        Settings s;
        settings::load(s);
        app().cfg.wifi = std::move(s.wifi);
      }
      break;
    case EvtType::AllRead:
      if (e.ok) app().mentions.clear();
      banner(e.text, !e.ok);
      break;
    case EvtType::RoomsRead:
      banner(e.text, !e.ok);
      break;
    case EvtType::MentionAlert: {
      auto& ms = app().mentions;
      const int64_t at = e.at ? e.at : nowEpochMs();
      const bool open = !openRoom.empty() && openRoom == e.arg;
      const bool dup = std::any_of(ms.begin(), ms.end(), [&](const MentionNote& m) {
        return m.at == at && m.slug == e.arg && m.text == e.text;
      });
      if (!open && !dup) ms.push_back(MentionNote{e.arg, e.text, at});
      if (ms.size() > kMaxMentionNotes) ms.erase(ms.begin());
      if (app().cfg.buzzer) board::beep(2000, 80);
      banner(e.text, false);
      break;
    }
    case EvtType::CmailAlert:
      if (app().cfg.buzzer) board::beep(1600, 80);
      banner(e.text, false);
      break;
    case EvtType::PhrasesChanged:
      app().cfg.phrases = splitPhrases(e.text);
      break;
#if RC_FEAT_MASCOT
    case EvtType::MascotChanged:
      mascotstore::load(app().mascot);
      break;
#endif
    case EvtType::FeedAlert:
      if (e.code == 1 && app().cfg.buzzer) board::beep(1800, 80);
      banner(e.text, false);
      break;
    default:
      break;
  }
  for (EventListener l : listeners()) l(e);
  if (Page* p = top()) p->onEvent(e);
}

gboolean pump(gpointer) {
  if (quitRequested()) {
    gtk_main_quit();
    return G_SOURCE_REMOVE;
  }
  Event e;
  for (int i = 0; i < 64 && nextEvent(e); ++i) handleEvent(e);
  if (Page* p = top()) p->tick(nowEpochMs());
  static int64_t lastStatusMs = 0;
  const int64_t now = nowEpochMs();
  if (now - lastStatusMs >= 500 || now < lastStatusMs) {
    lastStatusMs = now;
    updateStatus();
  }
  return G_SOURCE_CONTINUE;
}

gboolean bannerHide(gpointer) {
  bannerTimer = 0;
  gtk_revealer_set_reveal_child(GTK_REVEALER(bannerRev), FALSE);
  return G_SOURCE_REMOVE;
}

bool mayLeave() { return !top() || top()->canLeave(); }

void userBack() {
  if (mayLeave()) back();
}

void userSection(PageId id) {
  if (mayLeave()) section(id);
}

void onSideRow(GtkListBox*, GtkListBoxRow* row, gpointer) {
  if (sideSyncing || !row) return;
  const int i = gtk_list_box_row_get_index(row);
  if (i < 0 || size_t(i) >= sideItems.size()) return;
  if (navPanel) navPanel->onPicked();
  userSection(sideItems[i].id);
}

gboolean onKey(GtkWidget*, GdkEventKey* k, gpointer) {
  noteInput();
  const bool alt = k->state & GDK_MOD1_MASK;
  if (k->keyval == GDK_KEY_Escape && SlidePanel::closeAny()) return TRUE;
  if (k->keyval == GDK_KEY_Escape || (alt && k->keyval == GDK_KEY_Left) || k->keyval == GDK_KEY_Back) {
    if (pages.size() > 1) {
      userBack();
      return TRUE;
    }
  }
  if (k->keyval == GDK_KEY_F11) {
    GdkWindowState st = gdk_window_get_state(gtk_widget_get_window(win));
    if (st & GDK_WINDOW_STATE_FULLSCREEN) gtk_window_unfullscreen(GTK_WINDOW(win));
    else gtk_window_fullscreen(GTK_WINDOW(win));
    return TRUE;
  }
  // Alt+1..9: the sidebar's sections.
  if (alt && app().auth == 1 && k->keyval >= GDK_KEY_1 && k->keyval <= GDK_KEY_9) {
    const size_t i = k->keyval - GDK_KEY_1;
    if (i < sideItems.size()) userSection(sideItems[i].id);
    return TRUE;
  }
  return FALSE;
}

void addSide(PageId id, const char* text) {
  if (!registry().count(id)) return;  // a page this build lacks
  GtkWidget* row = gtk_list_box_row_new();
  GtkWidget* box = hbox(8);
  GtkWidget* l = label(text, nullptr, false);
  gtk_widget_set_halign(l, GTK_ALIGN_START);
  gtk_widget_set_hexpand(l, TRUE);
  GtkWidget* b = label("", "mc-badge", false);
  gtk_box_pack_start(GTK_BOX(box), l, TRUE, TRUE, 0);
  gtk_box_pack_end(GTK_BOX(box), b, FALSE, FALSE, 0);
  gtk_container_add(GTK_CONTAINER(row), box);
  gtk_list_box_insert(GTK_LIST_BOX(sidebar), row, -1);
  sideItems.push_back(SideItem{id, text, row, b});
}

}  // namespace

// ---- public ---------------------------------------------------------------

bool registerPage(PageId id, PageFactory f) {
  registry()[id] = f;
  return true;
}

bool registerListener(EventListener f) {
  listeners().push_back(f);
  return true;
}

void go(PageId id, const std::string& arg, const std::string& arg2) { queueNav({NavOp::Go, id, arg, arg2}); }
void back() { queueNav({NavOp::Back, PageId::Login, "", ""}); }
void section(PageId id) { queueNav({NavOp::Section, id, "", ""}); }
void replace(PageId id, const std::string& arg, const std::string& arg2) {
  queueNav({NavOp::Replace, id, arg, arg2});
}
void retitle() {
  if (titleLbl) updateTitle();
}

GtkWindow* window() { return GTK_WINDOW(win); }

void banner(const std::string& text, bool error) {
  if (!bannerLbl) return;
  gtk_label_set_text(GTK_LABEL(bannerLbl), text.c_str());
  GtkStyleContext* sc = gtk_widget_get_style_context(gtk_widget_get_parent(bannerLbl));
  if (error) gtk_style_context_add_class(sc, "error");
  else gtk_style_context_remove_class(sc, "error");
  gtk_revealer_set_reveal_child(GTK_REVEALER(bannerRev), TRUE);
  if (bannerTimer) g_source_remove(bannerTimer);
  bannerTimer = g_timeout_add(error ? 6000 : 4000, bannerHide, nullptr);
}

void setOpenRoom(const std::string& slug) {
  openRoom = slug;
  if (slug.empty()) return;
  auto& ms = app().mentions;
  ms.erase(std::remove_if(ms.begin(), ms.end(), [&](const MentionNote& m) { return m.slug == slug; }),
           ms.end());
}

void restyleAll() {
  applyCss();
  for (Entry& e : pages) e.page->restyle();
}

void noteInput() {
  const int64_t now = nowEpochMs();
  if (now - lastActivity < 5000 && now >= lastActivity) return;
  lastActivity = now;
  chatSource().command(Command{CmdType::Activity, "", "", now});
}

void startFrame() {
  applyCss();
  win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_title(GTK_WINDOW(win), "Monster for Cyberspace");
  gtk_window_set_default_size(GTK_WINDOW(win), 1100, 720);
  gtk_window_set_icon_name(GTK_WINDOW(win), "monster-cyberspace");
  g_signal_connect(win, "destroy", G_CALLBACK(+[](GtkWidget*, gpointer) { requestQuit(); }), nullptr);
  g_signal_connect(win, "key-press-event", G_CALLBACK(onKey), nullptr);

  GtkWidget* outer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_container_add(GTK_CONTAINER(win), outer);

  GtkWidget* bar = hbox(8);
  addClass(bar, "mc-bar");
  backBtn = gtk_button_new_with_label("\u2039 Back");
  gtk_widget_set_can_focus(backBtn, FALSE);
  g_signal_connect(backBtn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer) { userBack(); }), nullptr);
  // While the window is too narrow for the sidebar it folds away; this
  // button slides it out.
  menuBtn = gtk_button_new_with_label("\u2261");
  gtk_widget_set_can_focus(menuBtn, FALSE);
  gtk_widget_set_tooltip_text(menuBtn, "Sections");
  g_signal_connect(menuBtn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer) {
                     if (navPanel) navPanel->toggle();
                   }),
                   nullptr);
  titleLbl = label("", "mc-heading", false);
  gtk_label_set_ellipsize(GTK_LABEL(titleLbl), PANGO_ELLIPSIZE_END);
  gtk_widget_set_halign(titleLbl, GTK_ALIGN_START);
  statusLbl = label("", nullptr, false);
  // Narrow, the status gives up its start first; the clock stays.
  gtk_label_set_ellipsize(GTK_LABEL(statusLbl), PANGO_ELLIPSIZE_START);
  gtk_box_pack_start(GTK_BOX(bar), menuBtn, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(bar), backBtn, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(bar), titleLbl, TRUE, TRUE, 0);
  gtk_box_pack_end(GTK_BOX(bar), statusLbl, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(outer), bar, FALSE, FALSE, 0);

  bannerRev = gtk_revealer_new();
  GtkWidget* bannerBox = hbox(0);
  addClass(bannerBox, "mc-banner");
  bannerLbl = label("", nullptr, true);
  gtk_widget_set_halign(bannerLbl, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(bannerBox), bannerLbl, TRUE, TRUE, 0);
  gtk_container_add(GTK_CONTAINER(bannerRev), bannerBox);
  gtk_box_pack_start(GTK_BOX(outer), bannerRev, FALSE, FALSE, 0);

  sidebar = gtk_list_box_new();
  gtk_list_box_set_selection_mode(GTK_LIST_BOX(sidebar), GTK_SELECTION_SINGLE);
  sideScroll = gtk_scrolled_window_new(nullptr, nullptr);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sideScroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_container_add(GTK_CONTAINER(sideScroll), sidebar);
  addClass(sideScroll, "mc-side");
  addClass(sidebar, "mc-side");
  gtk_widget_set_size_request(sideScroll, 190, -1);
  gtk_widget_set_hexpand(sideScroll, FALSE);

  addSide(PageId::Rooms, "Rooms");
  addSide(PageId::Conversations, "C-Mail");
  addSide(PageId::Feed, "Feed");
  addSide(PageId::Following, "Following");
  addSide(PageId::Guilds, "Guilds");
  addSide(PageId::Unread, "Unread");
  addSide(PageId::Notes, "Notes");
  addSide(PageId::Programs, "Programs");
  addSide(PageId::Search, "Search");
  addSide(PageId::Profile, "Profile");
  addSide(PageId::Settings, "Settings");
  g_signal_connect(sidebar, "row-activated", G_CALLBACK(onSideRow), nullptr);
  g_signal_connect(sidebar, "row-selected", G_CALLBACK(onSideRow), nullptr);

  stack = gtk_stack_new();
  gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_NONE);
  // Only the shown page sets how narrow the window can go.
  gtk_stack_set_hhomogeneous(GTK_STACK(stack), FALSE);
  gtk_stack_set_vhomogeneous(GTK_STACK(stack), FALSE);
  // Docked at 190 px while the window has room for it and a page beside it.
  navPanel = new SlidePanel(stack, sideScroll, SlidePanel::Edge::Left, 720, nullptr);
  navPanel->onFold = [](bool folded) { gtk_widget_set_visible(menuBtn, folded && app().auth == 1); };
  gtk_box_pack_start(GTK_BOX(outer), navPanel->widget(), TRUE, TRUE, 0);

  gtk_widget_show_all(win);
  gtk_widget_set_visible(backBtn, FALSE);
  gtk_widget_set_visible(menuBtn, FALSE);

  if (app().cfg.refreshToken.empty()) {
    section(PageId::Login);
  } else {
    section(PageId::Rooms);
    go(PageId::Room, app().cfg.lastRoom);
  }
  updateStatus();
  g_timeout_add(50, pump, nullptr);
}

PageId rootSection() { return pages.empty() ? PageId::Login : pages.front().id; }

}  // namespace gapp
