// SPDX-License-Identifier: GPL-3.0-or-later
// The rooms list and the C-Mail list (src/screens/room_list.cpp,
// cmail_list.cpp).
#include <algorithm>

#include "app/app_state.h"
#include "chat/chat_source.h"
#include "chat/room_read.h"
#include "gapp.h"
#include "store/locked_chat.h"
#include "store/settings.h"
#include "views.h"

using namespace rc;

namespace gapp {
namespace {

class RoomsPage : public Page {
 public:
  RoomsPage(const std::string&, const std::string&) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    filter_ = gtk_search_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(filter_), "Filter rooms");
    gtk_entry_set_width_chars(GTK_ENTRY(filter_), 8);
    gtk_box_pack_start(GTK_BOX(top), filter_, TRUE, TRUE, 0);
    GtkWidget* buttons = flowBar();
    markAll_ = button("\u2713 Mark all read", [this] { markAll(); });
    flowAdd(buttons, markAll_);
    flowAdd(buttons, button("Refresh", [] { chatSource().command(Command{CmdType::RefreshRooms}); }));
    gtk_box_pack_start(GTK_BOX(top), buttons, FALSE, FALSE, 0);
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);
    list_.setEmptyText("Loading rooms\u2026");
    list_.onActivate = [](const Row& r) {
      app().cfg.lastRoom = r.key;
      settings::saveUiPrefs(app().cfg);
      go(PageId::Room, r.key);
    };
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
    g_signal_connect(filter_, "search-changed", G_CALLBACK(+[](GtkSearchEntry*, gpointer p) {
                       static_cast<RoomsPage*>(p)->refresh();
                     }),
                     this);
    onActivate(filter_, [this] {
      if (!list_.rows().empty()) list_.onActivate(list_.rows().front());
    });
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return "Rooms"; }
  GtkWidget* focusWidget() override { return list_.list(); }

  void show() override {
    marking_ = false;
    chatSource().command(Command{CmdType::RefreshRooms});
    refresh();
  }

  void onEvent(const Event& e) override {
    if (e.type == EvtType::RoomsRead) marking_ = false;
    if (e.type == EvtType::RoomsUpdated || e.type == EvtType::RoomsRead) refresh();
  }

  void tick(int64_t now) override {
    if (now - lastRefresh_ >= 1000) refresh();
  }

 private:
  void refresh() {
    lastRefresh_ = nowEpochMs();
    const std::string f = entryText(filter_);
    std::vector<Row> rows;
    lockedChat().with([&](ChatState& s) {
      unread_ = int(unreadRooms(s.rooms, s.readAt).size());
      std::vector<RoomInfo> rooms = s.rooms;
      std::stable_sort(rooms.begin(), rooms.end(), [](const RoomInfo& a, const RoomInfo& b) {
        if (a.sortOrder != b.sortOrder) return a.sortOrder < b.sortOrder;
        return a.lastMessageAt > b.lastMessageAt;
      });
      for (const auto& r : rooms) {
        if (!f.empty() && r.slug.find(f) == std::string::npos && r.name.find(f) == std::string::npos)
          continue;
        const bool unread = roomUnread(r, s.readAt);
        Row row;
        row.key = r.slug;
        row.text = (unread ? "\u2022 #" : "  #") + r.slug;
        if (!r.name.empty() && r.name != r.slug) row.detail = "  " + r.name;
        row.badge = std::to_string(r.onlineCount) + " online";
        row.bold = unread;
        rows.push_back(std::move(row));
      }
    });
    list_.setRows(std::move(rows));
    gtk_widget_set_sensitive(markAll_, unread_ > 0 && !marking_);
    gtk_button_set_label(GTK_BUTTON(markAll_), marking_ ? "Marking all read\u2026" : "\u2713 Mark all read");
  }

  void markAll() {
    if (marking_ || unread_ == 0) return;
    if (!confirm("Mark all " + std::to_string(unread_) + " rooms read? (also on the website)",
                 "Mark all read"))
      return;
    if (app().conn == 0) {
      banner("Offline: not sent", true);
      return;
    }
    marking_ = true;
    chatSource().command(Command{CmdType::MarkRoomsRead});
    refresh();
  }

  GtkWidget* root_;
  GtkWidget* filter_;
  GtkWidget* markAll_;
  RowList list_;
  int unread_ = 0;
  bool marking_ = false;
  int64_t lastRefresh_ = 0;
};

class ConversationsPage : public Page {
 public:
  ConversationsPage(const std::string&, const std::string&) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    gtk_box_pack_start(GTK_BOX(top), button("New conversation\u2026", [this] { start(); }), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top), button("Refresh", [] {
                         chatSource().command(Command{CmdType::RefreshConversations});
                       }),
                       FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);
    list_.setEmptyText("No conversations yet");
    list_.onActivate = [](const Row& r) { go(PageId::Conversation, r.key); };
    list_.onMenu = [](const Row& r, const GdkEvent* ev) {
      const std::string partner = r.text.substr(r.text.find('@') + 1);
      const std::string name = partner.substr(0, partner.find(' '));
      popupMenu({{"Open", [id = r.key] { go(PageId::Conversation, id); }},
                 {"Profile", [name] { go(PageId::Profile, name); }}},
                nullptr, ev);
    };
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return "C-Mail"; }
  GtkWidget* focusWidget() override { return list_.list(); }

  void show() override {
    busy_ = false;
    chatSource().command(Command{CmdType::RefreshConversations});
    refresh();
  }

  void onEvent(const Event& e) override {
    if (e.type == EvtType::ConversationsUpdated) refresh();
    if (e.type != EvtType::ConversationStarted || !busy_) return;
    busy_ = false;
    if (e.ok) go(PageId::Conversation, e.text);
    else banner(e.text.empty() ? std::string("Couldn't start a conversation") : e.text, true);
  }

  void tick(int64_t now) override {
    if (now - lastRefresh_ >= 1000) refresh();
  }

 private:
  void refresh() {
    lastRefresh_ = nowEpochMs();
    std::vector<Row> rows;
    lockedChat().with([&](ChatState& s) {
      for (const auto& c : s.conversations) {
        Row r;
        r.key = c.id;
        r.text = "@" + c.partner + (c.partnerDeleted ? " (deleted)" : "");
        r.detail = c.lastMessage;
        r.badge = c.unread > 0 ? std::to_string(c.unread) : "";
        r.bold = c.unread > 0;
        rows.push_back(std::move(r));
      }
    });
    list_.setRows(std::move(rows));
  }

  void start() {
    if (busy_) return;
    std::string name;
    if (!askText("New conversation", "C-Mail who? (username)", name)) return;
    name.erase(std::remove_if(name.begin(), name.end(), [](char c) { return c == ' ' || c == '@'; }),
               name.end());
    if (name.empty()) return;
    if (app().conn == 0) {
      banner("Offline: not sent", true);
      return;
    }
    busy_ = true;
    chatSource().command(Command{CmdType::StartConversation, name});
  }

  GtkWidget* root_;
  RowList list_;
  bool busy_ = false;
  int64_t lastRefresh_ = 0;
};

}  // namespace

GAPP_PAGE(PageId::Rooms, RoomsPage);
GAPP_PAGE(PageId::Conversations, ConversationsPage);

}  // namespace gapp
