// SPDX-License-Identifier: GPL-3.0-or-later
// A new thread in a guild (src/screens/composer.cpp with a "guild:" key):
// title, body and topics, posted with PostGuildThread after a confirm.
#include <map>

#include "app/app_state.h"
#include "feed/compose.h"
#include "feed/feed_source.h"
#include "gapp.h"
#include "store/locked_feed.h"

using namespace rc;

namespace gapp {
namespace {

// Drafts outlive the page, one per guild; only Post and Discard clear them.
std::map<std::string, EntryDraft> gDrafts;
// A PostGuildThread waits for its EntryPosted; the slug it was for.
std::string gPostingSlug;
// The last post that settled with success, for the page if it is on top.
std::string gPostedSlug, gPostedId;

// Settles a post whatever page is on top (registered with GAPP_LISTENER).
void newThreadBackgroundEvent(const Event& e) {
  if (e.type != EvtType::EntryPosted || gPostingSlug.empty()) return;
  const std::string slug = gPostingSlug;
  gPostingSlug.clear();
  if (!e.ok) {  // the draft stays, to post again by hand
    banner(e.text.empty() ? std::string("Not posted") : e.text, true);
    return;
  }
  gDrafts.erase(slug);
  gPostedSlug = slug;
  gPostedId = e.text;
}

bool emptyDraft(const EntryDraft& d) { return d.title.empty() && d.body.empty() && d.topics.empty(); }

class NewThreadPage : public Page {
 public:
  NewThreadPage(const std::string& slug, const std::string&) : slug_(slug) {
    root_ = vbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(root_), 8);
    GtkWidget* grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 6);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    auto lbl = [](const char* t) {
      GtkWidget* l = label(t, nullptr, false);
      gtk_label_set_xalign(GTK_LABEL(l), 1);
      return l;
    };
    title_ = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(title_), "optional");
    gtk_widget_set_hexpand(title_, TRUE);
    gtk_grid_attach(GTK_GRID(grid), lbl("Title"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), title_, 1, 0, 1, 1);
    topics_ = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(topics_), "comma-separated, optional");
    gtk_grid_attach(GTK_GRID(grid), lbl("Topics"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), topics_, 1, 1, 1, 1);
    gtk_box_pack_start(GTK_BOX(root_), grid, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(root_), label("Body (markdown)", "dim", false), FALSE, FALSE, 0);
    body_ = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(body_), GTK_WRAP_WORD_CHAR);
    addClass(body_, "mc-log");
    GtkWidget* scroll = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_EXTERNAL, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(scroll), GTK_SHADOW_IN);
    gtk_container_add(GTK_CONTAINER(scroll), body_);
    gtk_box_pack_start(GTK_BOX(root_), scroll, TRUE, TRUE, 0);
    g_signal_connect(gtk_text_view_get_buffer(GTK_TEXT_VIEW(body_)), "changed",
                     G_CALLBACK(+[](GtkTextBuffer*, gpointer p) { static_cast<NewThreadPage*>(p)->counted(); }),
                     this);
    g_signal_connect(body_, "key-press-event", G_CALLBACK(+[](GtkWidget*, GdkEventKey* k, gpointer p) -> gboolean {
                       if ((k->state & GDK_CONTROL_MASK) &&
                           (k->keyval == GDK_KEY_Return || k->keyval == GDK_KEY_KP_Enter)) {
                         static_cast<NewThreadPage*>(p)->post();
                         return TRUE;
                       }
                       noteInput();
                       return FALSE;
                     }),
                     this);

    GtkWidget* bar = hbox(6);
    count_ = label("", "dim", false);
    gtk_box_pack_start(GTK_BOX(bar), count_, FALSE, FALSE, 0);
    post_ = button("Post thread", [this] { post(); });
    gtk_box_pack_end(GTK_BOX(bar), post_, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bar), button("Discard", [this] { discard(); }), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), bar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), label("Ctrl+Enter posts.", "dim", false),
                       FALSE, FALSE, 0);
  }

  GtkWidget* widget() override { return root_; }
  GtkWidget* focusWidget() override { return title_; }

  std::string title() const override {
    std::string name = lockedFeed().with([&](FeedState& s) {
      const Guild* g = s.guilds.guild();
      return g && g->slug == slug_ ? (g->name.empty() ? g->slug : g->name) : std::string();
    });
    return "New thread \u00b7 " + (name.empty() ? slug_ : name);
  }

  void show() override {
    gPostedSlug.clear();
    load();
  }

  void hide() override { store(); }

  void onEvent(const Event& e) override {
    if (e.type != EvtType::EntryPosted) return;
    sync();
    if (gPostedSlug != slug_) return;
    const std::string id = gPostedId;
    gPostedSlug.clear();
    load();  // the cleared draft
    replace(PageId::Entry, id);
  }

  // Back or a section change: a post in flight keeps the draft until it settles.
  bool canLeave() override {
    if (!gPostingSlug.empty() || emptyDraft(read())) return true;
    if (!confirm("Discard draft?", "Discard")) return false;
    gDrafts.erase(slug_);
    load();
    return true;
  }

  void tick(int64_t) override { sync(); }

 private:
  EntryDraft read() const {
    EntryDraft d;
    d.title = entryText(title_);
    d.topics = entryText(topics_);
    GtkTextBuffer* b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(body_));
    GtkTextIter s, e;
    gtk_text_buffer_get_bounds(b, &s, &e);
    gchar* t = gtk_text_buffer_get_text(b, &s, &e, FALSE);
    d.body = t ? t : "";
    g_free(t);
    return d;
  }

  void store() {
    EntryDraft d = read();
    if (emptyDraft(d)) gDrafts.erase(slug_);
    else gDrafts[slug_] = d;
  }

  void load() {
    auto it = gDrafts.find(slug_);
    const EntryDraft d = it == gDrafts.end() ? EntryDraft{} : it->second;
    gtk_entry_set_text(GTK_ENTRY(title_), d.title.c_str());
    gtk_entry_set_text(GTK_ENTRY(topics_), d.topics.c_str());
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(body_)), d.body.c_str(), -1);
    sync();
  }

  void counted() {
    GtkTextBuffer* b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(body_));
    const int n = gtk_text_buffer_get_char_count(b);
    const std::string t = std::to_string(n) + " / " + std::to_string(kBodyMaxChars);
    gtk_label_set_text(GTK_LABEL(count_), t.c_str());
  }

  void sync() {
    const bool posting = !gPostingSlug.empty();
    gtk_widget_set_sensitive(post_, !posting);
    gtk_button_set_label(GTK_BUTTON(post_), posting ? "Posting\u2026" : "Post thread");
    for (GtkWidget* w : {title_, topics_, body_}) gtk_widget_set_sensitive(w, !posting);
    counted();
  }

  void post() {
    if (!gPostingSlug.empty()) {
      banner("Still posting\u2026", true);
      return;
    }
    const EntryDraft d = read();
    const std::string err = validateDraft(d);
    if (!err.empty()) {
      banner(err, true);
      return;
    }
    if (app().conn == 0) {
      banner("Offline: not posted", true);
      return;
    }
    if (!confirm("Post thread? (2 per minute, 24 per day)", "Post")) return;
    if (!gPostingSlug.empty()) return;
    if (app().conn == 0) {
      banner("Offline: not posted", true);
      return;
    }
    gDrafts[slug_] = d;
    gPostingSlug = slug_;
    feedSource().command(Command{CmdType::PostGuildThread, slug_, guildThreadJson(d)});
    sync();
  }

  void discard() {
    const EntryDraft d = read();
    if (!gPostingSlug.empty()) return back();
    if (!emptyDraft(d) && !confirm("Discard draft?", "Discard"))
      return;
    gDrafts.erase(slug_);
    load();
    back();
  }

  const std::string slug_;
  GtkWidget *root_, *title_, *topics_, *body_, *count_, *post_;
};

}  // namespace

GAPP_PAGE(PageId::NewThread, NewThreadPage);
GAPP_LISTENER(newThreadBackgroundEvent);

}  // namespace gapp
