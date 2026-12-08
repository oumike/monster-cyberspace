// SPDX-License-Identifier: GPL-3.0-or-later
// Guilds (src/screens/guild_list.cpp), one guild's threads with its info and
// membership actions (feed_list.cpp, Kind::Guild) and its members
// (guild_members.cpp).
#include <algorithm>
#include <cctype>

#include "app/app_state.h"
#include "feed/feed_source.h"
#include "gapp.h"
#include "store/locked_feed.h"
#include "ui/feed_layout.h"
#include "ui/guild_layout.h"
#include "views.h"

using namespace rc;

namespace gapp {
namespace {

// Rows are laid out wide; GTK cuts what doesn't fit.
constexpr int kRowCols = 200;
constexpr int64_t kAgeRefreshMs = 30000;

std::string lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

Row feedRow(const std::string& key, const FeedRow& f) {
  Row r;
  r.key = key;
  r.text = displayUtf8(f.line1);
  r.detail = displayUtf8(f.line2);
  return r;
}

void packTop(GtkWidget* root, GtkWidget* top) {
  gtk_container_set_border_width(GTK_CONTAINER(top), 4);
  gtk_box_pack_start(GTK_BOX(root), top, FALSE, FALSE, 0);
}

// ---- the guild list ----

class GuildsPage : public Page {
 public:
  GuildsPage(const std::string&, const std::string&) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    filter_ = gtk_search_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(filter_), "Filter guilds");
    gtk_box_pack_start(GTK_BOX(top), filter_, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(top), button("Refresh", [this] { open(); }), FALSE, FALSE, 0);
    packTop(root_, top);
    list_.onActivate = [](const Row& r) {
      if (!r.key.empty()) go(PageId::Guild, r.key);
    };
    list_.onMenu = [](const Row& r, const GdkEvent* ev) {
      if (r.key.empty()) return;
      popupMenu({{"Open", [s = r.key] { go(PageId::Guild, s); }},
                 {"Members", [s = r.key] { go(PageId::Members, s); }}},
                nullptr, ev);
    };
    list_.onEnd = [this] { requestMore(); };
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
    more_btn_ = button("Load more guilds", [this] { requestMore(); });
    gtk_widget_set_no_show_all(more_btn_, TRUE);
    gtk_box_pack_start(GTK_BOX(root_), more_btn_, FALSE, FALSE, 4);
    g_signal_connect(filter_, "search-changed", G_CALLBACK(+[](GtkSearchEntry*, gpointer p) {
                       static_cast<GuildsPage*>(p)->refresh();
                     }),
                     this);
    onActivate(filter_, [this] {
      for (const auto& r : list_.rows())
        if (!r.heading && !r.key.empty()) return list_.onActivate(r);
    });
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return "Guilds"; }
  GtkWidget* focusWidget() override { return list_.list(); }

  void show() override {
    asked_ = false;
    feedSource().command(Command{CmdType::CloseGuild});
    open();
  }

  void onEvent(const Event& e) override {
    if (e.type != EvtType::GuildsUpdated && e.type != EvtType::GuildUpdated) return;
    if (e.type == EvtType::GuildsUpdated) {
      asked_ = false;
      failed_ = !e.ok;
    }
    refresh();
  }

  void tick(int64_t now) override {
    if (now - lastRefresh_ >= 1000) refresh();
  }

 private:
  void open() {
    failed_ = false;
    feedSource().command(Command{CmdType::OpenGuilds});
    refresh();
  }

  void requestMore() {
    if (asked_ || !more_) return;
    asked_ = true;
    Command c{CmdType::OpenGuilds};
    // Without a first browse page there is no cursor to continue from.
    c.n = lockedFeed().with([](FeedState& s) { return s.guilds.browseLoaded(); }) ? 1 : 0;
    feedSource().command(c);
    refresh();
  }

  void refresh() {
    lastRefresh_ = nowEpochMs();
    std::vector<Guild> pinned, others;
    bool loading = false;
    lockedFeed().with([&](FeedState& s) {
      pinned = s.guilds.pinned();
      others = s.guilds.others();
      more_ = !s.guilds.browseEnd();
      loading = s.loading;
    });
    const Theme& t = currentTheme();
    const std::string f = lower(entryText(filter_));
    auto match = [&](const Guild& g) {
      return f.empty() || lower(g.slug).find(f) != std::string::npos ||
             lower(g.name).find(f) != std::string::npos || lower(g.bio).find(f) != std::string::npos;
    };
    std::vector<Row> rows;
    auto add = [&](const char* heading, const std::vector<Guild>& gs) {
      bool first = true;
      for (const auto& g : gs) {
        if (!match(g)) continue;
        if (first) {
          Row h;
          h.text = heading;
          h.heading = true;
          rows.push_back(std::move(h));
          first = false;
        }
        Row r = feedRow(g.slug, layoutGuildRow(g, kRowCols, t));
        r.bold = !g.role.empty();
        rows.push_back(std::move(r));
      }
    };
    add("\u2500\u2500 my guilds \u2500\u2500", pinned);
    add("\u2500\u2500 all guilds \u2500\u2500", others);
    const bool waiting = loading || more_;
    list_.setEmptyText(waiting && app().conn == 0 ? "Offline"
                       : failed_                  ? "Couldn't load: Refresh"
                       : !f.empty() && !waiting   ? "No guilds match"
                       : waiting                  ? "Loading\u2026"
                                                  : "No guilds");
    list_.setRows(std::move(rows));
    gtk_widget_set_visible(more_btn_, more_ && (!pinned.empty() || !others.empty()));
    gtk_widget_set_sensitive(more_btn_, !asked_);
    gtk_button_set_label(GTK_BUTTON(more_btn_), asked_ ? "Loading more\u2026" : "Load more guilds");
  }

  GtkWidget* root_;
  GtkWidget* filter_;
  GtkWidget* more_btn_;
  RowList list_;
  bool asked_ = false, failed_ = false, more_ = false;
  int64_t lastRefresh_ = 0;
};

// ---- one guild: its threads ----

class GuildPage : public Page {
 public:
  GuildPage(const std::string& slug, const std::string&) : slug_(slug) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    newBtn_ = button("+ New thread", [this] { go(PageId::NewThread, slug_); });
    gtk_box_pack_start(GTK_BOX(top), newBtn_, FALSE, FALSE, 0);
    infoBtn_ = button("Info", [this] { showInfo(); });
    gtk_box_pack_start(GTK_BOX(top), infoBtn_, FALSE, FALSE, 0);
    membersBtn_ = button("Members", [this] { go(PageId::Members, slug_); });
    gtk_box_pack_start(GTK_BOX(top), membersBtn_, FALSE, FALSE, 0);
    joinBtn_ = button("Join", [this] { membership(CmdType::JoinGuild); });
    gtk_box_pack_start(GTK_BOX(top), joinBtn_, FALSE, FALSE, 0);
    mineBtn_ = button("Make my guild", [this] { membership(CmdType::PromoteGuild); });
    gtk_box_pack_start(GTK_BOX(top), mineBtn_, FALSE, FALSE, 0);
    leaveBtn_ = button("Leave", [this] { membership(CmdType::LeaveGuild); });
    gtk_box_pack_start(GTK_BOX(top), leaveBtn_, FALSE, FALSE, 0);
    for (GtkWidget* b : {joinBtn_, mineBtn_, leaveBtn_}) gtk_widget_set_no_show_all(b, TRUE);
    gtk_box_pack_end(GTK_BOX(top), button("\u22ef", [this] { menu(nullptr); }), FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(top), button("Refresh", [this] {
                       loaded_ = false;
                       open();
                     }),
                     FALSE, FALSE, 0);
    packTop(root_, top);
    summary_ = label("", "dim", true);
    gtk_label_set_xalign(GTK_LABEL(summary_), 0);
    gtk_widget_set_margin_start(summary_, 8);
    gtk_box_pack_start(GTK_BOX(root_), summary_, FALSE, FALSE, 0);
    list_.onActivate = [](const Row& r) {
      if (!r.key.empty()) go(PageId::Entry, r.key);
    };
    list_.onMenu = [this](const Row& r, const GdkEvent* ev) {
      if (r.key.empty()) return menu(ev);
      popupMenu({{"Open thread", [k = r.key] { go(PageId::Entry, k); }}, {"", nullptr},
                 {"New thread", [this] { go(PageId::NewThread, slug_); }, have_},
                 {"Info", [this] { showInfo(); }, have_}},
                nullptr, ev);
    };
    list_.onEnd = [this] { requestMore(); };
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
    moreBtn_ = button("Load more threads", [this] { requestMore(); });
    gtk_widget_set_no_show_all(moreBtn_, TRUE);
    gtk_box_pack_start(GTK_BOX(root_), moreBtn_, FALSE, FALSE, 4);
  }

  GtkWidget* widget() override { return root_; }
  GtkWidget* focusWidget() override { return list_.list(); }

  std::string title() const override {
    std::string t = lockedFeed().with([](FeedState& s) {
      const Guild* g = s.guilds.guild();
      if (!g) return std::string();
      std::string n = g->name.empty() ? g->slug : g->name;
      return g->icon.empty() ? n : g->icon + " " + n;
    });
    return t.empty() ? std::string("Guild") : t;
  }

  void show() override {
    asked_ = false;
    loaded_ = false;
    open();
  }

  void onEvent(const Event& e) override {
    switch (e.type) {
      case EvtType::FeedUpdated:
        refresh();
        break;
      case EvtType::GuildUpdated:
        if (!e.ok && e.code == 404) return back();
        if (!e.ok && !loaded_) failed_ = true;
        retitle();
        refresh();
        break;
      case EvtType::GuildWriteDone:
        banner(e.text, !e.ok);
        if (!e.ok && e.code == 404) return back();
        refresh();
        break;
      case EvtType::SideListUpdated:
        asked_ = false;
        // A failed load leaves the other list (they share the store) hidden.
        if (e.ok) loaded_ = true;
        else if (!loaded_) failed_ = true;
        refresh();
        break;
      default:
        break;
    }
  }

  void tick(int64_t now) override {
    if (now - lastRefresh_ >= (dirtyRole_ ? 1000 : kAgeRefreshMs)) refresh();
  }

 private:
  void open() {
    failed_ = false;
    feedSource().command(Command{CmdType::OpenGuild, slug_});
    refresh();
  }

  void requestMore() {
    if (asked_ || !more_ || !loaded_) return;
    asked_ = true;
    feedSource().command(Command{CmdType::GuildThreadsMore, slug_});
    refresh();
  }

  bool current(Guild& g) {
    return lockedFeed().with([&](FeedState& s) {
      const Guild* cur = s.guilds.guild();
      if (cur) g = *cur;
      return cur != nullptr;
    });
  }

  void showInfo() {
    Guild g;
    if (!current(g)) return;
    std::string head = g.name.empty() ? g.slug : g.name;
    info(head, displayUtf8(guildInfoText(g)));
  }

  void membership(CmdType type) {
    Guild g;
    if (!current(g)) return;
    const std::string name = g.name.empty() ? g.slug : g.name;
    std::string text, yes;
    if (type == CmdType::JoinGuild) {
      text = "Join " + name + "? (3 per minute, 15 per day)";
      yes = "Join";
    } else if (type == CmdType::LeaveGuild) {
      text = "Leave " + name + "? (3 per minute, 15 per day)";
      if (g.role == "member") text += " Your badge will be cleared.";
      yes = "Leave";
    } else {
      text = "Make " + name + " my guild? (3 per minute, 15 per day)";
      yes = "Make my guild";
    }
    if (!confirm(text, yes)) return;
    if (app().conn == 0) {
      banner("Offline: not sent", true);
      return;
    }
    feedSource().command(Command{type, slug_});
  }

  void menu(const GdkEvent* ev) {
    std::vector<MenuItem> items;
    if (have_) {
      items.push_back({"New thread", [this] { go(PageId::NewThread, slug_); }});
      items.push_back({"Info", [this] { showInfo(); }});
      items.push_back({"Members", [this] { go(PageId::Members, slug_); }});
      if (!link_.empty()) items.push_back({"Open guild link", [this] { openLinkAsk(link_); }});
      // Founders manage membership on the web, so they get no membership items.
      if (role_.empty()) items.push_back({"Join", [this] { membership(CmdType::JoinGuild); }});
      if (role_ == "apprentice")
        items.push_back({"Make my guild", [this] { membership(CmdType::PromoteGuild); }});
      if (role_ == "apprentice" || role_ == "member")
        items.push_back({"Leave", [this] { membership(CmdType::LeaveGuild); }});
      items.push_back({"", nullptr});
    }
    items.push_back({"Refresh", [this] {
                       loaded_ = false;
                       open();
                     }});
    popupMenu(items, ev ? nullptr : list_.widget(), ev);
  }

  void refresh() {
    lastRefresh_ = nowEpochMs();
    std::vector<Entry> entries;
    std::vector<bool> marked;
    bool loading = false;
    Guild g;
    lockedFeed().with([&](FeedState& s) {
      const Guild* cur = s.guilds.guild();
      have_ = cur != nullptr && cur->slug == slug_;
      if (have_) g = *cur;
      more_ = !s.store.sideCursor().empty();
      loading = s.loading;
      if (!loaded_) return;
      entries = s.store.sideList();
      marked.reserve(entries.size());
      for (const auto& e : entries) marked.push_back(!s.store.bookmarkIdFor(e.id).empty());
    });
    if (!loaded_) more_ = false;
    dirtyRole_ = !have_;
    role_ = have_ ? g.role : std::string();
    link_ = have_ ? g.link : std::string();
    const Theme& t = currentTheme();
    const int64_t now = nowEpochMs();
    std::vector<Row> rows;
    rows.reserve(entries.size());
    for (size_t i = 0; i < entries.size(); ++i)
      rows.push_back(feedRow(entries[i].id, layoutFeedRow(entries[i], marked[i], now, kRowCols, t)));
    const bool waiting = !loaded_ || loading;
    list_.setEmptyText(waiting && app().conn == 0 ? "Offline"
                       : !loaded_ && failed_      ? "Couldn't load: Refresh"
                       : waiting                  ? "Loading\u2026"
                                                  : "No threads yet");
    list_.setRows(std::move(rows));

    std::string sum;
    if (have_) {
      sum = std::to_string(g.members) + (g.members == 1 ? " member" : " members");
      if (g.apprentices > 0) sum += " \u00b7 " + std::to_string(g.apprentices) + " apprentices";
      if (!g.founder.empty()) sum += " \u00b7 founded by @" + g.founder;
      if (!g.role.empty()) sum += " \u00b7 you: " + g.role;
    }
    gtk_label_set_text(GTK_LABEL(summary_), sum.c_str());
    for (GtkWidget* b : {newBtn_, infoBtn_, membersBtn_}) gtk_widget_set_sensitive(b, have_);
    gtk_widget_set_visible(joinBtn_, have_ && role_.empty());
    gtk_widget_set_visible(mineBtn_, have_ && role_ == "apprentice");
    gtk_widget_set_visible(leaveBtn_, have_ && (role_ == "apprentice" || role_ == "member"));
    gtk_widget_set_visible(moreBtn_, more_ && !entries.empty());
    gtk_widget_set_sensitive(moreBtn_, !asked_);
    gtk_button_set_label(GTK_BUTTON(moreBtn_), asked_ ? "Loading more\u2026" : "Load more threads");
    const std::string tt = title();
    if (tt != shownTitle_) {
      shownTitle_ = tt;
      retitle();
    }
  }

  const std::string slug_;
  GtkWidget* root_;
  GtkWidget* summary_;
  GtkWidget *newBtn_, *infoBtn_, *membersBtn_, *joinBtn_, *mineBtn_, *leaveBtn_, *moreBtn_;
  RowList list_;
  std::string role_, link_, shownTitle_;
  bool have_ = false, loaded_ = false, failed_ = false, more_ = false, asked_ = false;
  bool dirtyRole_ = true;
  int64_t lastRefresh_ = 0;
};

// ---- a guild's members ----

class MembersPage : public Page {
 public:
  MembersPage(const std::string& slug, const std::string&) : slug_(slug) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    gtk_box_pack_start(GTK_BOX(top), button("Refresh", [this] { open(); }), FALSE, FALSE, 0);
    packTop(root_, top);
    list_.onActivate = [](const Row& r) {
      if (!r.key.empty()) go(PageId::Profile, r.key);
    };
    list_.onMenu = [](const Row& r, const GdkEvent* ev) {
      if (r.key.empty()) return;
      popupMenu({{"Profile", [n = r.key] { go(PageId::Profile, n); }}}, nullptr, ev);
    };
    list_.onEnd = [this] { requestMore(); };
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
    moreBtn_ = button("Load more members", [this] { requestMore(); });
    gtk_widget_set_no_show_all(moreBtn_, TRUE);
    gtk_box_pack_start(GTK_BOX(root_), moreBtn_, FALSE, FALSE, 4);
  }

  GtkWidget* widget() override { return root_; }
  GtkWidget* focusWidget() override { return list_.list(); }
  std::string title() const override { return name_.empty() ? "Members" : "Members \u00b7 " + name_; }

  void show() override { open(); }

  void onEvent(const Event& e) override {
    if (e.type == EvtType::MembersUpdated) {
      asked_ = false;
      failed_ = !e.ok;
    }
    if (e.type == EvtType::MembersUpdated || e.type == EvtType::GuildUpdated) refresh();
  }

  void tick(int64_t now) override {
    if (now - lastRefresh_ >= 1000) refresh();
  }

 private:
  void open() {
    asked_ = failed_ = false;
    Command c{CmdType::OpenMembers};
    c.a = slug_;
    feedSource().command(c);
    refresh();
  }

  void requestMore() {
    if (asked_ || !more_) return;
    asked_ = true;
    Command c{CmdType::OpenMembers};
    c.a = slug_;
    c.n = 1;
    feedSource().command(c);
    refresh();
  }

  void refresh() {
    lastRefresh_ = nowEpochMs();
    std::vector<Member> members;
    std::string name;
    bool loading = false;
    lockedFeed().with([&](FeedState& s) {
      more_ = !s.guilds.membersCursor().empty();
      members = s.guilds.members();
      loading = s.loading;
      const Guild* g = s.guilds.guild();
      if (g) name = g->name.empty() ? g->slug : g->name;
    });
    std::vector<Row> rows;
    rows.reserve(members.size());
    for (const auto& m : members) {
      const ListItem it = memberItem(m, lastRefresh_);
      Row r;
      r.key = m.username;
      r.text = displayUtf8(it.label);
      r.badge = displayUtf8(it.right);
      r.bold = m.role == "founder";
      rows.push_back(std::move(r));
    }
    list_.setEmptyText(loading && app().conn == 0 ? "Offline"
                       : failed_                  ? "Couldn't load: Refresh"
                       : loading                  ? "Loading\u2026"
                                                  : "No members");
    list_.setRows(std::move(rows));
    gtk_widget_set_visible(moreBtn_, more_ && !members.empty());
    gtk_widget_set_sensitive(moreBtn_, !asked_);
    gtk_button_set_label(GTK_BUTTON(moreBtn_), asked_ ? "Loading more\u2026" : "Load more members");
    if (name != name_) {
      name_ = name;
      retitle();
    }
  }

  const std::string slug_;
  GtkWidget* root_;
  GtkWidget* moreBtn_;
  RowList list_;
  std::string name_;
  bool asked_ = false, failed_ = false, more_ = false;
  int64_t lastRefresh_ = 0;
};

}  // namespace

GAPP_PAGE(PageId::Guilds, GuildsPage);
GAPP_PAGE(PageId::Guild, GuildPage);
GAPP_PAGE(PageId::Members, MembersPage);

}  // namespace gapp
