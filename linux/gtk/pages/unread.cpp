// SPDX-License-Identifier: GPL-3.0-or-later
// Unread (src/screens/notifications.cpp): unread C-Mail, cIRC mentions, Feed
// notices and people notices, newest first; each opens its item.
#include "feature_flags.h"

#if RC_FEAT_UNREAD

#include <algorithm>

#include "app/app_state.h"
#include "chat/chat_source.h"
#include "feed/feed_source.h"
#include "gapp.h"
#include "store/locked_chat.h"
#include "store/locked_feed.h"
#include "store/settings.h"
#include "ui/unread_inbox.h"
#include "views.h"

using namespace rc;

namespace gapp {
namespace {

const char* kindName(UnreadKind k) {
  switch (k) {
    case UnreadKind::Cmail: return "C-Mail";
    case UnreadKind::Mention: return "Mention";
    case UnreadKind::Feed: return "Feed";
    case UnreadKind::People: return "People";
    case UnreadKind::Account: return "Account";
  }
  return "";
}

// The three sources as UnreadItems, each newest first, then merged. Each lock
// is short.
std::vector<UnreadItem> gather() {
  std::vector<UnreadItem> cmail, mentions, feed;
  lockedChat().with([&](ChatState& s) {
    for (const auto& c : s.conversations) {
      if (c.unread <= 0 || c.partnerDeleted) continue;
      cmail.push_back(UnreadItem{UnreadKind::Cmail, c.id, "@" + c.partner + ": " + c.lastMessage,
                                 c.lastMessageAt, c.unread});
    }
  });
  const auto& ms = app().mentions;
  for (auto it = ms.rbegin(); it != ms.rend(); ++it)
    mentions.push_back(UnreadItem{UnreadKind::Mention, it->slug, it->text, it->at, 1});
#if RC_FEAT_ENTRIES
  lockedFeed().with([&](FeedState& s) {
    for (auto it = s.notices.rbegin(); it != s.notices.rend(); ++it)
      if (it->account)
        feed.push_back(UnreadItem{UnreadKind::Account, it->id, it->text, it->at, 1});
      else if (!it->user.empty())
        feed.push_back(UnreadItem{UnreadKind::People, it->user + '\n' + it->id, it->text, it->at, 1});
      else
        feed.push_back(UnreadItem{UnreadKind::Feed, it->postId + '\n' + it->id, it->text, it->at, 1});
  });
#endif
  return mergeUnread(std::move(cmail), std::move(mentions), std::move(feed));
}

std::string rowKey(const UnreadItem& it) { return std::to_string(int(it.kind)) + '\t' + it.target; }

void openItem(const UnreadItem& it) {
  switch (it.kind) {
    case UnreadKind::Cmail:
      go(PageId::Conversation, it.target);
      break;
    case UnreadKind::Mention: {
      // A mention without a room opens the last one; it is read once seen here.
      std::string slug = it.target;
      if (slug.empty()) {
        auto& ms = app().mentions;
        ms.erase(std::remove_if(ms.begin(), ms.end(), [](const MentionNote& m) { return m.slug.empty(); }),
                 ms.end());
        slug = app().cfg.lastRoom;
      }
      app().cfg.lastRoom = slug;
      settings::saveUiPrefs(app().cfg);
      go(PageId::Room, slug);
      break;
    }
    case UnreadKind::Feed: {
      const size_t nl = it.target.find('\n');
      go(PageId::Entry, it.target.substr(0, nl), nl == std::string::npos ? "" : it.target.substr(nl + 1));
      break;
    }
    case UnreadKind::Account:
#if RC_FEAT_ENTRIES
      feedSource().command(Command{CmdType::MarkNoticeRead, it.target});
#endif
      info("Notice", it.text);
      break;
    case UnreadKind::People: {
      // Read once opened, as an entry's notice is when Entry opens it.
      const size_t nl = it.target.find('\n');
#if RC_FEAT_ENTRIES
      if (nl != std::string::npos)
        feedSource().command(Command{CmdType::MarkNoticeRead, it.target.substr(nl + 1)});
#endif
      go(PageId::Profile, it.target.substr(0, nl));
      break;
    }
  }
}

class UnreadPage : public Page {
 public:
  UnreadPage(const std::string&, const std::string&) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    markAll_ = button("\u2713 Mark all read", [this] { markAll(); });
    gtk_box_pack_start(GTK_BOX(top), markAll_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);
    list_.setEmptyText("Nothing unread");
    list_.onActivate = [this](const Row& r) { open(r.key); };
    list_.onMenu = [this](const Row& r, const GdkEvent* ev) {
      popupMenu({{"Open", [this, k = r.key] { open(k); }},
                 {"", nullptr},
                 {"Mark all read", [this] { markAll(); }, !items_.empty() && !marking_}},
                nullptr, ev);
    };
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return "Unread"; }
  GtkWidget* focusWidget() override { return list_.list(); }

  void show() override { refresh(); }

  void onEvent(const Event& e) override {
    if (e.type == EvtType::AllRead) marking_ = false;
    refresh();
  }

  void tick(int64_t now) override {
    if (now - lastRefresh_ >= 1000 || now < lastRefresh_) refresh();
  }

 private:
  void refresh() {
    lastRefresh_ = nowEpochMs();
    items_ = gather();
    std::vector<Row> rows;
    rows.reserve(items_.size());
    for (const auto& it : items_) {
      Row r;
      r.key = rowKey(it);
      r.text = it.text;
      r.detail = kindName(it.kind);
      r.badge = it.kind == UnreadKind::Cmail ? std::to_string(it.count) : "";
      r.bold = true;
      rows.push_back(std::move(r));
    }
    list_.setRows(std::move(rows));
    gtk_widget_set_sensitive(markAll_, !items_.empty() && !marking_);
    gtk_button_set_label(GTK_BUTTON(markAll_), marking_ ? "Marking all read\u2026" : "\u2713 Mark all read");
  }

  void open(const std::string& key) {
    for (const auto& it : items_)
      if (rowKey(it) == key) {
        const UnreadItem copy = it;  // opening may change items_
        openItem(copy);
        return;
      }
  }

  void markAll() {
    if (marking_ || items_.empty()) return;
    if (!confirm("Mark all " + std::to_string(unreadTotal(items_)) +
                     " read? (C-Mail, mentions and Feed, also on the website)",
                 "Mark all read"))
      return;
    if (app().conn == 0) {
      banner("Offline: not sent", true);
      return;
    }
    marking_ = true;
    chatSource().command(Command{CmdType::MarkAllRead});
    refresh();
  }

  GtkWidget* root_;
  GtkWidget* markAll_;
  RowList list_;
  std::vector<UnreadItem> items_;
  bool marking_ = false;
  int64_t lastRefresh_ = 0;
};

}  // namespace

GAPP_PAGE(PageId::Unread, UnreadPage);

}  // namespace gapp

#endif  // RC_FEAT_UNREAD
