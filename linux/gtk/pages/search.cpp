// SPDX-License-Identifier: GPL-3.0-or-later
// Search (src/screens/search.cpp): a query line, People, Entries and Replies
// under headings, and each group's More… as a paged list.
#include "feature_flags.h"
#if RC_FEAT_SEARCH

#include "app/app_state.h"
#include "feed/feed_source.h"
#include "gapp.h"
#include "store/locked_search.h"
#include "ui/feed_layout.h"
#include "views.h"

using namespace rc;

namespace gapp {
namespace {

constexpr size_t kGroupMax = 8;  // type=all's cap per group

// The query line keeps its text across visits, as the screen's did.
std::string gQuery;

// A row's key: "u<username>", "e<postId>", "r<postId>\n\n<replyId>" or
// "m<type>" (More…).
std::string keyOf(const SearchHit& h) {
  switch (h.kind) {
    case SearchKind::User: return "u" + h.user;
    case SearchKind::Post: return "e" + h.id;
    case SearchKind::Reply: return "r" + h.postId + "\n\n" + h.id;
  }
  return {};
}

Row rowOf(const SearchHit& h, int64_t now) {
  Row r;
  r.key = keyOf(h);
  if (h.kind == SearchKind::User) {
    r.text = "@" + h.user + (h.title.empty() ? "" : "  " + h.title);
    return r;
  }
  r.text = h.kind == SearchKind::Post && !h.title.empty() ? h.title : h.line;
  if (h.kind == SearchKind::Post && !h.title.empty() && !h.line.empty()) r.detail = h.line;
  r.badge = "@" + h.user;
  if (h.createdMs > 0) r.badge += " \u00b7 " + relativeAge(h.createdMs, now);
  return r;
}

void openKey(const std::string& key) {
  if (key.size() < 2) return;
  const std::string rest = key.substr(1);
  switch (key[0]) {
    case 'u': go(PageId::Profile, rest); break;
    case 'e':
    case 'r': go(PageId::Entry, rest); break;
    case 'm': go(PageId::SearchList, rest); break;
    default: break;
  }
}

std::string groupName(const std::string& type) {
  return type == "users" ? "People" : type == "replies" ? "Replies" : "Entries";
}

class SearchPage : public Page {
 public:
  SearchPage(const std::string&, const std::string&) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    entry_ = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(entry_), 8);
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_), "Search people, entries and replies");
    gtk_entry_set_max_length(GTK_ENTRY(entry_), int(kSearchQueryMax) + 64);
    gtk_entry_set_text(GTK_ENTRY(entry_), gQuery.c_str());
    gtk_box_pack_start(GTK_BOX(top), entry_, TRUE, TRUE, 0);
    go_ = button("Search", [this] { run(); });
    gtk_box_pack_start(GTK_BOX(top), go_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);
    onActivate(entry_, [this] { run(); });
    g_signal_connect(entry_, "key-press-event", G_CALLBACK(+[](GtkWidget*, GdkEventKey* k, gpointer p) -> gboolean {
                       if (k->keyval != GDK_KEY_Down) return FALSE;
                       static_cast<SearchPage*>(p)->list_.focus();
                       return TRUE;
                     }),
                     this);
    list_.onActivate = [](const Row& r) { openKey(r.key); };
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
  }

  ~SearchPage() override { feedSource().command(Command{CmdType::CloseSearch}); }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return "Search"; }
  GtkWidget* focusWidget() override { return list_.rows().empty() ? entry_ : list_.list(); }

  void show() override { refresh(); }

  void onEvent(const Event& e) override {
    if (e.type != EvtType::SearchUpdated || e.text != "all" || !busy_) return;
    busy_ = false;
    failed_ = !e.ok;
    refresh();
    // Hits: down to the first. None: keep typing.
    if (e.ok && !list_.rows().empty()) list_.focus();
  }

  void tick(int64_t now) override {
    if (now - lastRefresh_ >= 1000) refresh();
  }

 private:
  void run() {
    if (busy_) return;
    const std::string q = searchQuery(entryText(entry_));
    if (q.empty()) return banner("Type something to search for", true);
    if (!searchQueryOk(q)) return banner("Search is too long", true);
    if (app().conn == 0) return banner("Offline: not searched", true);
    gQuery = q;
    busy_ = true;
    failed_ = false;
    feedSource().command(Command{CmdType::Search, q});
    refresh();
  }

  void refresh() {
    const int64_t now = lastRefresh_ = nowEpochMs();
    std::vector<Row> rows;
    bool searched = false;
    lockedSearch().with([&](SearchState& s) {
      searched = s.searched;
      if (!s.searched) return;
      auto group = [&](const char* heading, const std::vector<SearchHit>& hits, const char* type) {
        if (hits.empty()) return;
        Row h;
        h.key = std::string("h") + type;
        h.text = heading;
        h.heading = true;
        rows.push_back(std::move(h));
        for (const auto& hit : hits) rows.push_back(rowOf(hit, now));
        if (hits.size() >= kGroupMax) {
          Row m;
          m.key = std::string("m") + type;
          m.text = "More\u2026";
          m.dim = true;
          rows.push_back(std::move(m));
        }
      };
      group("People", s.users, "users");
      group("Entries", s.posts, "posts");
      group("Replies", s.replies, "replies");
    });
    list_.setEmptyText(busy_ && app().conn == 0 ? "Offline"
                       : busy_                  ? "Searching\u2026"
                       : failed_                ? "Couldn't search"
                       : searched               ? "Nothing found"
                                                : "People, entries and replies");
    list_.setRows(std::move(rows));
    gtk_widget_set_sensitive(go_, !busy_);
    gtk_button_set_label(GTK_BUTTON(go_), busy_ ? "Searching\u2026" : "Search");
  }

  GtkWidget *root_, *entry_, *go_;
  RowList list_;
  bool busy_ = false, failed_ = false;
  int64_t lastRefresh_ = 0;
};

class SearchListPage : public Page {
 public:
  SearchListPage(const std::string& type, const std::string&) : type_(type) {
    root_ = vbox(4);
    list_.onActivate = [this](const Row& r) {
      if (r.key == "\x01more") {
        if (more_ && !asked_) request(true);
      } else {
        openKey(r.key);
      }
    };
    list_.onEnd = [this] {
      if (more_ && !asked_ && !loading_) request(true);
    };
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override {
    const std::string q = lockedSearch().with([](SearchState& s) { return s.query; });
    return groupName(type_) + " \u00b7 " + q;
  }
  GtkWidget* focusWidget() override { return list_.list(); }

  void show() override {
    // Back from a hit: the list as it was.
    if (!requested_) {
      requested_ = true;
      request(false);
    }
    refresh();
  }

  void onEvent(const Event& e) override {
    if (e.type != EvtType::SearchUpdated || e.text != type_) return;
    asked_ = loading_ = false;
    failed_ = !e.ok;
    refresh();
  }

  void tick(int64_t now) override {
    if (now - lastRefresh_ >= 1000) refresh();
  }

 private:
  void request(bool next) {
    asked_ = next;
    loading_ = true;
    failed_ = false;
    Command c{CmdType::SearchMore, type_};
    c.n = next ? 1 : 0;
    feedSource().command(c);
  }

  void refresh() {
    const int64_t now = lastRefresh_ = nowEpochMs();
    std::vector<Row> rows;
    lockedSearch().with([&](SearchState& s) {
      if (s.listType != type_) return;
      more_ = !s.cursor.empty();
      for (const auto& h : s.list) rows.push_back(rowOf(h, now));
    });
    if (more_ && !rows.empty()) {
      Row r;
      r.key = "\x01more";
      r.text = asked_ ? "loading more\u2026" : "More\u2026";
      r.dim = true;
      rows.push_back(std::move(r));
    }
    list_.setEmptyText(loading_ && app().conn == 0 ? "Offline"
                       : failed_                   ? "Couldn't load"
                       : loading_                  ? "Loading\u2026"
                                                   : "Nothing found");
    list_.setRows(std::move(rows));
  }

  std::string type_;
  GtkWidget* root_;
  RowList list_;
  bool requested_ = false, more_ = false, asked_ = false, loading_ = false, failed_ = false;
  int64_t lastRefresh_ = 0;
};

}  // namespace

GAPP_PAGE(PageId::Search, SearchPage);
GAPP_PAGE(PageId::SearchList, SearchListPage);

}  // namespace gapp

#endif  // RC_FEAT_SEARCH
