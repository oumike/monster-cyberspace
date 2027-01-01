// SPDX-License-Identifier: GPL-3.0-or-later
// The Feed's lists (src/screens/feed_list.cpp): the Feed with its pinned
// "+ New entry" row, Watched, Bookmarks, a topic, the Feed's tabs and a
// user's entries; and the Topics and Genres lists (src/screens/topics.cpp).
#include <algorithm>
#include <map>

#include "app/app_state.h"
#include "feed/feed_source.h"
#include "feed/feed_tab.h"
#include "gapp.h"
#include "store/locked_feed.h"
#include "ui/feed_layout.h"
#include "ui/nick_color.h"
#include "util/utf8.h"
#include "views.h"

using namespace rc;

namespace gapp {
namespace {

constexpr int64_t kAgeRefreshMs = 30000;  // re-lay rows so "3m" keeps up
constexpr int kRowCols = 120;             // RowList wraps; this only cuts the preview line
const char* const kNewKey = "\x01new";

enum class Kind { Feed, Watched, Bookmarks, User, Topic, Following, Jukebox, Friends, Interests, Discussions };

FeedTab tabOf(Kind k) {
  return k == Kind::Friends       ? FeedTab::Friends
         : k == Kind::Interests   ? FeedTab::Interests
         : k == Kind::Discussions ? FeedTab::Discussions
                                  : FeedTab::Following;
}

class FeedListPage : public Page {
 public:
  FeedListPage(Kind kind, const std::string& arg) : kind_(kind) {
    if (kind_ == Kind::User || kind_ == Kind::Topic || kind_ == Kind::Jukebox) slug_ = arg;
    root_ = vbox(4);
    GtkWidget* top = flowBar();
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    auto add = [&](const char* text, std::function<void()> f) {
      GtkWidget* b = button(text, std::move(f));
      flowAdd(top, b);
      return b;
    };
    if (kind_ == Kind::Feed) add("+ New entry", [] { go(PageId::Composer); });
    if (kind_ == Kind::User) add("Profile", [this] { go(PageId::Profile, slug_); });
    add("Refresh", [this] { refreshCmd(); });
    if (kind_ == Kind::Feed) {
      add("Watched", [] { go(PageId::Watched); });
      add("Bookmarks", [] { go(PageId::Bookmarks); });
      add("Friends", [] { go(PageId::Friends); });
      add("Interests", [] { go(PageId::Interests); });
      add("Discussions", [] { go(PageId::Discussions); });
      add("Topics", [] { go(PageId::Topics); });
      add("Jukebox", [] { go(PageId::Jukebox); });
    }
    if (kind_ == Kind::Jukebox && !slug_.empty()) add("All genres", [] { go(PageId::Jukebox); });
    if (kind_ == Kind::Jukebox) add("Genres", [] { go(PageId::Genres); });
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);
    list_.onActivate = [this](const Row& r) { openRow(r); };
    list_.onMenu = [this](const Row& r, const GdkEvent* ev) { rowMenu(r, ev); };
    list_.onEnd = [this] {
      if (more_ && !asked_) requestMore();
    };
    list_.setDividers();
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
    status_ = label("", "dim", true);
    gtk_widget_set_margin_start(status_, 8);
    gtk_box_pack_start(GTK_BOX(root_), status_, FALSE, FALSE, 2);
  }

  GtkWidget* widget() override { return root_; }
  GtkWidget* focusWidget() override { return list_.list(); }

  std::string title() const override {
    switch (kind_) {
      case Kind::Feed: return "Feed";
      case Kind::Watched: return "Watched";
      case Kind::Bookmarks: return "Bookmarks";
      case Kind::User: return "Entries \u00b7 @" + slug_;
      case Kind::Topic: return "#" + slug_;
      case Kind::Following: return "Following";
      case Kind::Friends: return "Friends";
      case Kind::Interests: return "Interests";
      case Kind::Discussions: return "Discussions";
      case Kind::Jukebox: return slug_.empty() ? "Jukebox" : "Jukebox \u00b7 " + slug_;
    }
    return "Feed";
  }

  void show() override {
    asked_ = false;
    dirty_ = true;
    // The Feed shows what it holds at once; a side list waits for its own
    // list, since every side kind shares the store's side list.
    loaded_ = kind_ == Kind::Feed;
    open();
    refresh(nowEpochMs());
  }

  void hide() override {
    if (kind_ == Kind::Feed) feedSource().command(Command{CmdType::CloseFeed});
  }

  void restyle() override { dirty_ = true; }

  void onEvent(const Event& e) override {
    switch (e.type) {
      case EvtType::FeedUpdated:
        dirty_ = true;  // bookmark marks may have changed, for every kind
        if (kind_ == Kind::Feed) asked_ = false;
        break;
      case EvtType::SideListUpdated:
        if (kind_ == Kind::Feed) break;
        dirty_ = true;
        asked_ = false;
        if (e.ok) loaded_ = true;
        else if (!loaded_) failed_ = true;
        break;
      case EvtType::EntryPosted:
        // The store doesn't insert a posted entry; the first page brings it.
        if (kind_ == Kind::Feed && e.ok) feedSource().command(Command{CmdType::FeedRefresh});
        break;
      default:
        break;
    }
  }

  void tick(int64_t now) override {
    if (dirty_ || now - builtAt_ >= kAgeRefreshMs) refresh(now);
    else if (now - statusAt_ >= 1000) updateStatus(now);
  }

 private:
  void open() {
    failed_ = false;
    switch (kind_) {
      case Kind::Feed: feedSource().command(Command{CmdType::OpenFeed}); break;
      case Kind::Watched: feedSource().command(Command{CmdType::OpenWatched}); break;
      case Kind::Bookmarks: feedSource().command(Command{CmdType::OpenBookmarks}); break;
      case Kind::User: feedSource().command(Command{CmdType::OpenUserPosts, slug_}); break;
      case Kind::Topic: feedSource().command(Command{CmdType::OpenTopic, slug_}); break;
      case Kind::Jukebox: feedSource().command(Command{CmdType::OpenJukebox, slug_}); break;
      case Kind::Following:
      case Kind::Friends:
      case Kind::Interests:
      case Kind::Discussions: {
        Command c{CmdType::OpenFeedTab};
        c.n = int(tabOf(kind_));
        feedSource().command(c);
        break;
      }
    }
  }

  void refreshCmd() {
    if (kind_ == Kind::Feed) feedSource().command(Command{CmdType::FeedRefresh});
    else open();
    updateStatus(nowEpochMs());
  }

  void requestMore() {
    asked_ = true;
    Command c{CmdType::FeedMore};
    switch (kind_) {
      case Kind::Feed: break;
      case Kind::Watched: c = Command{CmdType::OpenWatched}; c.n = 1; break;
      case Kind::Bookmarks: c = Command{CmdType::OpenBookmarks}; c.n = 1; break;
      case Kind::User: c = Command{CmdType::OpenUserPosts, slug_}; c.n = 1; break;
      case Kind::Topic: c = Command{CmdType::OpenTopic, slug_}; c.n = 1; break;
      case Kind::Jukebox: c = Command{CmdType::OpenJukebox, slug_}; c.n = 1; break;
      case Kind::Following:
      case Kind::Friends:
      case Kind::Interests:
      case Kind::Discussions: c = Command{CmdType::OpenFeedTab, "more"}; c.n = int(tabOf(kind_)); break;
    }
    feedSource().command(c);
    updateStatus(nowEpochMs());
  }

  void openRow(const Row& r) {
    if (r.key == kNewKey) {
      go(PageId::Composer);
      return;
    }
    // A bookmarked reply ("postId\nreplyId") opens its entry at that reply.
    const size_t nl = r.key.find('\n');
    if (nl == std::string::npos) go(PageId::Entry, r.key);
    else go(PageId::Entry, r.key.substr(0, nl) + "\n\n" + r.key.substr(nl + 1));
  }

  void rowMenu(const Row& r, const GdkEvent* ev) {
    if (r.key == kNewKey) {
      popupMenu({{"New entry", [] { go(PageId::Composer); }}}, nullptr, ev);
      return;
    }
    std::vector<MenuItem> items{{"Open", [this, r] { openRow(r); }}};
    auto it = authors_.find(r.key);
    if (it != authors_.end() && !it->second.empty())
      items.push_back({"Author's profile", [a = it->second] { go(PageId::Profile, a); }});
    auto genre = genres_.find(r.key);
    if (slug_.empty() && genre != genres_.end() && !genre->second.empty())
      items.push_back({"More " + genre->second, [g = genre->second] { go(PageId::Jukebox, g); }});
    items.push_back({"Refresh", [this] { refreshCmd(); }});
    popupMenu(items, nullptr, ev);
  }

  void refresh(int64_t now) {
    dirty_ = false;
    builtAt_ = now;
    const bool side = kind_ != Kind::Feed;
    std::vector<Entry> entries;
    std::vector<std::string> replyIds;
    std::vector<bool> marked;
    lockedFeed().with([&](FeedState& s) {
      more_ = side ? !s.store.sideCursor().empty() : !s.store.feedEnd();
      if (!loaded_) return;
      entries = side ? s.store.sideList() : s.store.feed();
      if (kind_ == Kind::Bookmarks) replyIds = s.store.sideReplyIds();
      marked.reserve(entries.size());
      for (const auto& e : entries) marked.push_back(!s.store.bookmarkIdFor(e.id).empty());
    });
    if (!loaded_) {
      more_ = false;
      // Back from an entry: keep the old rows until the reload arrives.
      if (shown_) {
        updateStatus(now);
        return;
      }
    }
    const Theme& t = currentTheme();
    std::vector<Row> rows;
    authors_.clear();
    genres_.clear();
    if (kind_ == Kind::Feed) {
      Row r;
      r.key = kNewKey;
      r.text = "+ New entry";
      r.detail = "click to write a post";
      r.bold = true;
      rows.push_back(std::move(r));
    }
    empty_ = entries.empty();
    for (size_t i = 0; i < entries.size(); ++i) {
      const FeedRow fr = kind_ == Kind::Jukebox
                             ? layoutSongRow(entries[i], now, kRowCols, t, kRowCols)
                             : layoutFeedRow(entries[i], marked[i], now, kRowCols, t, kRowCols);
      Row r;
      r.key = entries[i].id;
      if (i < replyIds.size() && !replyIds[i].empty()) r.key += "\n" + replyIds[i];
      r.text = displayUtf8(fr.line1);
      r.detail = displayUtf8(fr.line2);
      r.dim = entries[i].deleted;
      if (i < replyIds.size() && !replyIds[i].empty()) r.badge = "reply";
      authors_[r.key] = entries[i].author;
      if (kind_ == Kind::Jukebox) genres_[r.key] = entries[i].song.genre;
      rows.push_back(std::move(r));
    }
    if (loaded_) shown_ = true;
    list_.setRows(std::move(rows));
    updateStatus(now);
  }

  std::string emptyText(bool loading) const {
    const bool waiting = !loaded_ || loading || (kind_ == Kind::Feed && more_);
    const bool self = kind_ == Kind::User && !app().user.empty() && sameUsername(slug_, app().user);
    if (waiting && app().conn == 0) return "Offline";
    if (!loaded_ && failed_) return "Couldn't load: Refresh to try again";
    if (waiting) return "Loading\u2026";
    switch (kind_) {
      case Kind::Feed: return "No entries yet";
      case Kind::Watched: return "No watched threads";
      case Kind::User: return self ? "No entries yet" : "No public entries";
      case Kind::Topic: return "No entries";
      case Kind::Jukebox: return "No songs";
      case Kind::Following:
      case Kind::Friends:
      case Kind::Interests:
      case Kind::Discussions: return "Nothing here yet";
      case Kind::Bookmarks: return "No bookmarks";
    }
    return "";
  }

  void updateStatus(int64_t now) {
    statusAt_ = now;
    const bool loading = lockedFeed().with([](FeedState& s) { return s.loading; });
    const std::string empty = emptyText(loading);
    if (kind_ != Kind::Feed) list_.setEmptyText(empty);
    std::string msg;
    if (asked_) msg = "Loading more\u2026";
    else if (kind_ == Kind::Feed && empty_) msg = empty;  // below its New entry row
    else if (!loaded_ && shown_) msg = app().conn == 0 ? "Offline" : "Loading\u2026";
    else if (app().conn == 0) msg = "Offline";
    if (msg != statusText_) {
      statusText_ = msg;
      gtk_label_set_text(GTK_LABEL(status_), msg.c_str());
      gtk_widget_set_visible(status_, !msg.empty());
    }
  }

  Kind kind_;
  std::string slug_, statusText_ = "\x01";
  GtkWidget* root_;
  GtkWidget* status_;
  RowList list_;
  std::map<std::string, std::string> authors_, genres_;
  bool loaded_ = false, failed_ = false, asked_ = false, more_ = false, empty_ = true;
  bool dirty_ = true, shown_ = false;
  int64_t builtAt_ = 0, statusAt_ = 0;
};

#define FEED_KIND_PAGE(Name, K)                                                  \
  class Name : public FeedListPage {                                             \
   public:                                                                       \
    Name(const std::string& a, const std::string&) : FeedListPage(Kind::K, a) {} \
  }

FEED_KIND_PAGE(FeedPage, Feed);
FEED_KIND_PAGE(WatchedPage, Watched);
FEED_KIND_PAGE(BookmarksPage, Bookmarks);
FEED_KIND_PAGE(UserPostsPage, User);
FEED_KIND_PAGE(TopicPage, Topic);
FEED_KIND_PAGE(FollowingPage, Following);
FEED_KIND_PAGE(FriendsPage, Friends);
FEED_KIND_PAGE(InterestsPage, Interests);
FEED_KIND_PAGE(DiscussionsPage, Discussions);
FEED_KIND_PAGE(JukeboxPage, Jukebox);
#undef FEED_KIND_PAGE

// Topics, or the Jukebox's genres (genres true).
class TopicsPage : public Page {
 public:
  TopicsPage(const std::string&, const std::string&, bool genres = false) : genres_(genres) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    gtk_box_pack_start(GTK_BOX(top), button("Refresh", [this] { open(); }), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);
    list_.onActivate = [this](const Row& r) { go(genres_ ? PageId::Jukebox : PageId::Topic, r.key); };
    list_.setDividers();
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return genres_ ? "Genres" : "Topics"; }
  GtkWidget* focusWidget() override { return list_.list(); }

  void show() override {
    // The list is fetched once per sign-in; Refresh fetches it again.
    if (!lockedFeed().with([&](FeedState& s) { return genres_ ? s.genresLoaded : s.topicsLoaded; }))
      open();
    refresh();
  }

  void onEvent(const Event& e) override {
    if (e.type != (genres_ ? EvtType::GenresUpdated : EvtType::TopicsUpdated)) return;
    waiting_ = false;
    failed_ = !e.ok;
    refresh();
  }

  void tick(int64_t now) override {
    if (now - lastRefresh_ >= 1000) refresh();
  }

 private:
  void open() {
    failed_ = false;
    waiting_ = true;
    feedSource().command(Command{genres_ ? CmdType::OpenGenres : CmdType::OpenTopics});
    refresh();
  }

  void refresh() {
    lastRefresh_ = nowEpochMs();
    std::vector<Topic> topics;
    std::vector<Genre> genres;
    lockedFeed().with([&](FeedState& s) {
      if (genres_) genres = s.genres;
      else topics = s.topics;
    });
    const Theme& t = currentTheme();
    std::vector<Row> rows;
    for (const auto& g : genres) {
      const FeedRow fr = layoutGenreRow(g, kRowCols, t, kRowCols);
      Row r;
      r.key = g.slug;
      r.text = displayUtf8(fr.line1);
      r.detail = displayUtf8(fr.line2);
      rows.push_back(std::move(r));
    }
    for (const auto& tp : topics) {
      const FeedRow fr = layoutTopicRow(tp, kRowCols, t, kRowCols);
      Row r;
      r.key = tp.name;
      r.text = displayUtf8(fr.line1);
      r.detail = displayUtf8(fr.line2);
      rows.push_back(std::move(r));
    }
    list_.setRows(std::move(rows));
    list_.setEmptyText(waiting_ && app().conn == 0 ? "Offline"
                       : failed_                   ? "Couldn't load: Refresh to try again"
                       : waiting_                  ? "Loading\u2026"
                       : genres_                   ? "No genres"
                                                   : "No topics");
  }

  const bool genres_;
  GtkWidget* root_;
  RowList list_;
  bool waiting_ = false, failed_ = false;
  int64_t lastRefresh_ = 0;
};

class GenresPage : public TopicsPage {
 public:
  GenresPage(const std::string& a, const std::string& b) : TopicsPage(a, b, true) {}
};

}  // namespace

GAPP_PAGE(PageId::Feed, FeedPage);
GAPP_PAGE(PageId::Watched, WatchedPage);
GAPP_PAGE(PageId::Bookmarks, BookmarksPage);
GAPP_PAGE(PageId::UserPosts, UserPostsPage);
GAPP_PAGE(PageId::Topic, TopicPage);
GAPP_PAGE(PageId::Following, FollowingPage);
GAPP_PAGE(PageId::Friends, FriendsPage);
GAPP_PAGE(PageId::Interests, InterestsPage);
GAPP_PAGE(PageId::Discussions, DiscussionsPage);
GAPP_PAGE(PageId::Jukebox, JukeboxPage);
GAPP_PAGE(PageId::Topics, TopicsPage);
GAPP_PAGE(PageId::Genres, GenresPage);

}  // namespace gapp
