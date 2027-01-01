// SPDX-License-Identifier: GPL-3.0-or-later
// The GTK desktop app's frame (spec 2026-12-08): one window with a sidebar of
// sections, a header (Back, title, connection, clock) and a stack of pages.
// Pages are the GTK counterparts of src/screens/: they send the same
// Commands, read the same locked stores and take the same Events.
#pragma once

#include <gtk/gtk.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "app/messages.h"

namespace gapp {

enum class PageId {
  Login,
  Rooms,
  Room,           // arg = slug
  Conversations,  // C-Mail
  Conversation,   // arg = conversation id
  Feed,
  Entry,          // arg = postId, arg2 = notification id or ""
  Composer,       // arg = "" new entry, or a postId to edit
  Watched,
  Bookmarks,
  Topics,
  Genres,         // the Jukebox's genres
  Topic,          // arg = topic name
  Following,      // the Feed's tabs
  Friends,
  Interests,
  Discussions,
  Jukebox,        // arg = genre, "" for all
  Guilds,
  Guild,          // arg = slug
  Members,        // arg = slug
  NewThread,      // arg = guild slug
  Profile,        // arg = username
  ProfileEdit,
  UserPosts,      // arg = username
  UserReplies,    // arg = username
  UserGuilds,     // arg = username
  Blocks,         // Account → Blocked & muted
  Notes,
  Note,           // arg = id, arg2 = revision ("" the latest)
  NoteHistory,    // arg = id
  NoteEdit,       // arg = id, "" for a new note
  Programs,
  Program,        // arg = id, arg2 = release ("" the current one)
  Search,
  SearchList,     // arg = type: "users", "posts" or "replies"
  Unread,
  Settings,
  Account,
};

class Page {
 public:
  virtual ~Page() = default;
  // The page's top widget, made in the constructor; the frame owns a ref.
  virtual GtkWidget* widget() = 0;
  virtual std::string title() const = 0;
  // Shown: when pushed and again when a page above it is popped. Opens what
  // the page reads (OpenRoom, OpenFeed …).
  virtual void show() {}
  // Hidden: covered by another page or popped. Closes what show opened.
  virtual void hide() {}
  // Every event, after the frame's own handling, while the page is on top.
  virtual void onEvent(const rc::Event&) {}
  // About 20 times a second while on top: polls stores, the clock, timers.
  virtual void tick(int64_t nowMs) { (void)nowMs; }
  // The theme or text size changed: redraw anything drawn in theme colours.
  virtual void restyle() {}
  // Where the keyboard goes when the page is shown; null for none.
  virtual GtkWidget* focusWidget() { return nullptr; }
  // The user pressed Back or picked a section: false keeps the page (it
  // asked, and the answer was no). back() from code doesn't ask.
  virtual bool canLeave() { return true; }
};

using PageFactory = std::unique_ptr<Page> (*)(const std::string& arg, const std::string& arg2);
// Each page file registers itself: GAPP_PAGE(PageId::Feed, FeedPage).
bool registerPage(PageId id, PageFactory f);
#define GAPP_PAGE_CAT2(a, b) a##b
#define GAPP_PAGE_CAT(a, b) GAPP_PAGE_CAT2(a, b)
#define GAPP_PAGE(id, Type)                                                                     \
  static const bool GAPP_PAGE_CAT(gapp_page_reg_, __LINE__) = ::gapp::registerPage(             \
      id, [](const std::string& a, const std::string& b) -> std::unique_ptr<::gapp::Page> {     \
        return std::make_unique<Type>(a, b);                                                    \
      })

// Every event, before the top page's onEvent and whatever page is on top:
// for work that settles after its page closed (a post's draft, say).
// GAPP_LISTENER(myBackgroundEvent);
using EventListener = void (*)(const rc::Event&);
bool registerListener(EventListener f);
#define GAPP_LISTENER(fn) \
  static const bool GAPP_PAGE_CAT(gapp_listener_reg_, __LINE__) = ::gapp::registerListener(fn)

// Navigation. go pushes a page; back pops the top one; section (the sidebar)
// clears the stack down to a fresh section page. Safe to call from a page's
// own handlers: the change happens at the next idle, never under the caller.
void go(PageId id, const std::string& arg = "", const std::string& arg2 = "");
void back();
void section(PageId id);
// Replaces the top page (a new entry posted: the Composer becomes the Entry).
void replace(PageId id, const std::string& arg = "", const std::string& arg2 = "");
// Asks the frame to read title() again.
void retitle();

GtkWindow* window();
void banner(const std::string& text, bool error);
// The open room's slug ("" none), so mentions there aren't kept as unread.
void setOpenRoom(const std::string& slug);

// Modal helpers on the main window.
bool confirm(const std::string& question, const std::string& yes = "OK");
// False when cancelled. `password` hides the text; `multiline` gives a text box.
bool askText(const std::string& title, const std::string& prompt, std::string& text,
             bool password = false, bool multiline = false);
// One of `options` (index), -1 when cancelled.
int choose(const std::string& title, const std::vector<std::string>& options);
void info(const std::string& title, const std::string& text);
// Asks, then opens url in the browser (defined in pages/room.cpp).
void openLinkAsk(const std::string& url);

struct MenuItem {
  std::string label;
  std::function<void()> run;  // null: a separator
  bool sensitive = true;
};
// A popup menu at the pointer (from a click) or under `anchor`.
void popupMenu(const std::vector<MenuItem>& items, GtkWidget* anchor = nullptr,
               const GdkEvent* trigger = nullptr);

// Theme colours as CSS hex ("#rrggbb"), from RGB565.
std::string hex565(uint16_t c);
// Wide emoji carry a private-use tail cell (ui/text_width.h): dropped here.
std::string displayUtf8(std::u32string_view s);
// The CSS font size, px, for the saved text size.
int fontPx();
// The width in columns of `w` at the log's monospace font, at least 20.
int columnsFor(GtkWidget* w, int widthPx);

// Small widget helpers, styled by the frame's CSS.
GtkWidget* label(const std::string& text, const char* cssClass = nullptr, bool wrap = true);
GtkWidget* button(const std::string& text, std::function<void()> onClick);
void addClass(GtkWidget* w, const char* cssClass);
// A page body: a vertical box with the frame's padding.
GtkWidget* vbox(int spacing = 6);
GtkWidget* hbox(int spacing = 6);
// A row of buttons that wraps onto more lines when the window is narrow.
GtkWidget* flowBar();
void flowAdd(GtkWidget* flow, GtkWidget* w);
// Calls f when the widget is destroyed (frees a heap closure).
void onDestroy(GtkWidget* w, std::function<void()> f);
void onClicked(GtkWidget* b, std::function<void()> f);
// Enter in a GtkEntry.
void onActivate(GtkWidget* entry, std::function<void()> f);
std::string entryText(GtkWidget* entry);

// The theme or text size changed: new CSS, and every page's restyle().
void restyleAll();
// The section at the bottom of the stack.
PageId rootSection();
// Builds the window and shows the first page (main_gtk.cpp).
void startFrame();

// One throttled Activity command (the worker's presence), from key presses.
void noteInput();

}  // namespace gapp
