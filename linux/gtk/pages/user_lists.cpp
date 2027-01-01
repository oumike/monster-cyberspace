// SPDX-License-Identifier: GPL-3.0-or-later
// A user's replies and the guilds they are in (src/screens/user_lists.cpp),
// opened from their profile; and who I blocked or muted, from Account.
#include "app/app_state.h"
#include "feed/feed_source.h"
#include "feed/markdown_text.h"
#include "gapp.h"
#include "store/locked_people.h"
#include "ui/feed_layout.h"
#include "ui/nick_color.h"
#include "views.h"

using namespace rc;

namespace gapp {
namespace {

// The reply's first non-empty line, as plain text.
std::u32string firstLine(const std::string& md) {
  std::u32string t = markdownToText(md);
  size_t start = 0;
  while (start < t.size()) {
    size_t nl = t.find(U'\n', start);
    if (nl == std::u32string::npos) nl = t.size();
    if (nl > start) return t.substr(start, nl - start);
    start = nl + 1;
  }
  return U"";
}

class UserListPage : public Page {
 public:
  UserListPage(const std::string& user, bool guilds) : user_(user), guilds_(guilds) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    gtk_box_pack_start(GTK_BOX(top), button("Refresh", [this] { request(false); }), FALSE, FALSE, 0);
    status_ = label("", "dim", false);
    gtk_box_pack_end(GTK_BOX(top), status_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);
    list_.onActivate = [this](const Row& r) { open(r.key); };
    list_.onMenu = [this](const Row& r, const GdkEvent* ev) {
      popupMenu({{guilds_ ? "Open guild" : "Open entry", [this, k = r.key] { open(k); }},
                 {"Profile", [this] { go(PageId::Profile, user_); }}},
                nullptr, ev);
    };
    list_.onEnd = [this] {
      if (more_ && !asked_ && !loading_) request(true);
    };
    list_.setDividers();
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return (guilds_ ? "Guilds \u00b7 @" : "Replies \u00b7 @") + user_; }
  GtkWidget* focusWidget() override { return list_.list(); }

  void show() override {
    // Back from an entry or a guild keeps the list (and its pages) when the
    // store still holds this user's.
    const bool same = fetched_ && lockedPeople().with(
                                      [&](PeopleState& s) { return sameUsername(s.listUser, user_); });
    if (!same) request(false);
    refresh(nowEpochMs());
  }

  void onEvent(const Event& e) override {
    if (e.type != (guilds_ ? EvtType::UserGuildsUpdated : EvtType::UserRepliesUpdated)) return;
    asked_ = loading_ = false;
    failed_ = !e.ok;
    refresh(nowEpochMs());
  }

  void tick(int64_t now) override {
    if (now - lastRefresh_ >= 1000) refresh(now);
  }

 private:
  void request(bool append) {
    fetched_ = true;
    asked_ = append;
    loading_ = true;
    failed_ = false;
    Command c{guilds_ ? CmdType::OpenUserGuilds : CmdType::OpenUserReplies};
    c.a = user_;
    c.n = append ? 1 : 0;
    feedSource().command(c);
    refresh(nowEpochMs());
  }

  void open(const std::string& key) {
    if (key.empty()) return;
    if (guilds_) go(PageId::Guild, key);
    else go(PageId::Entry, key);
  }

  const char* emptyText() const {
    return loading_ && app().conn == 0 ? "Offline"
           : failed_                   ? "Couldn't load"
           : loading_                  ? "Loading\u2026"
           : guilds_                   ? "Not in a guild"
                                       : "No replies yet";
  }

  void refresh(int64_t now) {
    lastRefresh_ = now;
    std::vector<UserReply> replies;
    std::vector<UserGuild> guilds;
    lockedPeople().with([&](PeopleState& s) {
      if (!sameUsername(s.listUser, user_)) return;
      if (guilds_) {
        guilds = s.guilds;
        more_ = false;
      } else {
        replies = s.replies;
        more_ = !s.repliesCursor.empty();
      }
    });
    std::vector<Row> rows;
    if (guilds_) {
      for (const auto& g : guilds) {
        Row r;
        r.key = g.slug;
        const std::string name = g.name.empty() ? g.slug : g.name;
        r.text = g.icon.empty() ? name : g.icon + " " + name;
        r.badge = g.role;
        rows.push_back(std::move(r));
      }
    } else {
      for (const auto& rp : replies) {
        Row r;
        r.key = rp.postId.empty() ? std::string() : rp.postId + "\n\n" + rp.replyId;
        r.text = displayUtf8(firstLine(rp.content));
        if (r.text.empty()) r.text = "\u2026";
        if (rp.createdMs >= 0) r.badge = relativeAge(rp.createdMs, nowEpochMs());
        r.dim = rp.postId.empty();
        rows.push_back(std::move(r));
      }
    }
    list_.setEmptyText(emptyText());
    list_.setRows(std::move(rows));
    gtk_label_set_text(GTK_LABEL(status_), asked_ ? "Loading more\u2026" : "");
  }

  std::string user_;
  const bool guilds_;
  GtkWidget* root_;
  GtkWidget* status_;
  RowList list_;
  bool more_ = false, asked_ = false, failed_ = false, loading_ = false, fetched_ = false;
  int64_t lastRefresh_ = 0;
};

class UserRepliesPage : public UserListPage {
 public:
  UserRepliesPage(const std::string& user, const std::string&) : UserListPage(user, false) {}
};

class UserGuildsPage : public UserListPage {
 public:
  UserGuildsPage(const std::string& user, const std::string&) : UserListPage(user, true) {}
};

// Account → Blocked & muted: one row per person; a row opens their profile,
// where Unblock and Unmute are.
class BlocksPage : public Page {
 public:
  BlocksPage(const std::string&, const std::string&) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    gtk_box_pack_start(GTK_BOX(top), button("Refresh", [this] { request(); }), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);
    list_.onActivate = [](const Row& r) {
      if (!r.key.empty()) go(PageId::Profile, r.key);
    };
    list_.setDividers();
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return "Blocked & muted"; }
  GtkWidget* focusWidget() override { return list_.list(); }

  // Each visit reads the lists again: an Unblock on a profile changes them.
  void show() override { request(); }

  void onEvent(const Event& e) override {
    if (e.type != EvtType::BlocksUpdated) return;
    loading_ = false;
    failed_ = !e.ok;
    refresh();
  }

 private:
  void request() {
    loading_ = true;
    failed_ = false;
    feedSource().command(Command{CmdType::OpenBlocks});
    refresh();
  }

  void refresh() {
    std::vector<BlockRow> blocks = lockedPeople().with([](PeopleState& s) { return s.blockRows; });
    std::vector<Row> rows;
    for (const BlockRow& b : blocks) {
      Row r;
      r.key = b.username;
      r.text = "@" + b.username;
      r.badge = b.blocked && b.muted ? "blocked, muted" : b.blocked ? "blocked" : "muted";
      rows.push_back(std::move(r));
    }
    list_.setEmptyText(loading_ && app().conn == 0 ? "Offline"
                       : failed_                   ? "Couldn't load"
                       : loading_                  ? "Loading\u2026"
                                                   : "Nobody blocked or muted");
    list_.setRows(std::move(rows));
  }

  GtkWidget* root_;
  RowList list_;
  bool loading_ = false, failed_ = false;
};

}  // namespace

GAPP_PAGE(PageId::Blocks, BlocksPage);
GAPP_PAGE(PageId::UserReplies, UserRepliesPage);
GAPP_PAGE(PageId::UserGuilds, UserGuildsPage);

}  // namespace gapp
