// SPDX-License-Identifier: GPL-3.0-or-later
// The entry Composer (src/screens/composer.cpp): Title, Body, Topics, Public,
// NSFW and CW. The draft lives in RAM across visits until posted or discarded.
#include "app/app_state.h"
#include "feed/compose.h"
#include "feed/feed_source.h"
#include "feed/markdown_text.h"
#include "feed_pages.h"
#include "gapp.h"
#include "util/utf8.h"

using namespace rc;

namespace gapp {
namespace {

// The draft outlives the page; only Post and Discard clear it.
EntryDraft gDraft;
bool gPosting = false;      // a PostEntry or EditEntry waits for its result
bool gPostingEdit = false;  // the one in flight is an EditEntry
// Editing an entry (composerEditEntry): its id and guild, and a draft of its
// own, so the new-entry draft stays as it was.
std::string gEditId, gEditGuild;
EntryDraft gEditDraft, gEditOrig;

bool sameDraft(const EntryDraft& a, const EntryDraft& b) {
  return a.title == b.title && a.body == b.body && a.topics == b.topics && a.cw == b.cw &&
         a.isPublic == b.isPublic && a.nsfw == b.nsfw;
}

// True when the event settles the post (or edit) in flight.
bool settle(const Event& e) {
  if (!gPosting) return false;
  const bool edit = gPostingEdit;
  if (e.type != (edit ? EvtType::EntryEdited : EvtType::EntryPosted)) return false;
  gPosting = false;
  if (!edit) {
    if (e.ok) gDraft = EntryDraft{};
    else banner(e.text.empty() ? std::string("Not posted") : e.text, true);  // the draft stays
    return true;
  }
  if (e.ok) {
    gEditDraft = gEditOrig = EntryDraft{};
    gEditId.clear();
    banner("Entry saved", false);
  } else {
    banner(e.text.empty() ? std::string("Not saved") : e.text, true);
  }
  return true;
}

// Set by the listener for the event it just settled, which the Composer's
// own onEvent (called after it) then follows.
bool gJustSettled = false;

std::string textViewText(GtkWidget* tv) {
  GtkTextBuffer* b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));
  GtkTextIter s, e;
  gtk_text_buffer_get_bounds(b, &s, &e);
  gchar* t = gtk_text_buffer_get_text(b, &s, &e, FALSE);
  std::string out = t ? t : "";
  g_free(t);
  return out;
}

class ComposerPage : public Page {
 public:
  ComposerPage(const std::string& arg, const std::string&) {
    editing_ = !arg.empty() && arg == gEditId;
    guild_ = editing_ && !gEditGuild.empty();
    root_ = vbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(root_), 8);

    GtkWidget* grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 6);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    int row = 0;
    auto field = [&](const char* name, GtkWidget* w) {
      GtkWidget* l = label(name, "dim", false);
      gtk_widget_set_halign(l, GTK_ALIGN_END);
      gtk_grid_attach(GTK_GRID(grid), l, 0, row, 1, 1);
      gtk_widget_set_hexpand(w, TRUE);
      gtk_grid_attach(GTK_GRID(grid), w, 1, row, 1, 1);
      ++row;
    };
    title_ = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(title_), "Optional");
    field("Title", title_);
    gtk_box_pack_start(GTK_BOX(root_), grid, FALSE, FALSE, 0);

    GtkWidget* bodyHead = hbox(6);
    gtk_box_pack_start(GTK_BOX(bodyHead), label("Body", "dim", false), FALSE, FALSE, 0);
    count_ = label("", "dim", false);
    gtk_box_pack_end(GTK_BOX(bodyHead), count_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), bodyHead, FALSE, FALSE, 0);
    body_ = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(body_), GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(body_), 6);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(body_), 6);
    GtkWidget* sc = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_EXTERNAL, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(sc), GTK_SHADOW_IN);
    gtk_container_add(GTK_CONTAINER(sc), body_);
    gtk_widget_set_vexpand(sc, TRUE);
    gtk_box_pack_start(GTK_BOX(root_), sc, TRUE, TRUE, 0);

    GtkWidget* grid2 = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid2), 6);
    gtk_grid_set_column_spacing(GTK_GRID(grid2), 8);
    grid = grid2;
    row = 0;
    topics_ = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(topics_), "comma-separated, e.g. music, retro");
    field("Topics", topics_);
    if (!guild_) {
      GtkWidget* checks = hbox(12);
      public_ = gtk_check_button_new_with_label("Public");
      nsfw_ = gtk_check_button_new_with_label("NSFW");
      gtk_box_pack_start(GTK_BOX(checks), public_, FALSE, FALSE, 0);
      gtk_box_pack_start(GTK_BOX(checks), nsfw_, FALSE, FALSE, 0);
      field("", checks);
      cw_ = gtk_entry_new();
      gtk_entry_set_placeholder_text(GTK_ENTRY(cw_), "Content warning (optional)");
      field("CW", cw_);
    }
    gtk_box_pack_start(GTK_BOX(root_), grid2, FALSE, FALSE, 0);

    GtkWidget* bar = hbox(6);
    status_ = label("", "dim", true);
    gtk_box_pack_start(GTK_BOX(bar), status_, TRUE, TRUE, 0);
    discard_ = button("Discard\u2026", [this] { discard(); });
    gtk_box_pack_end(GTK_BOX(bar), discard_, FALSE, FALSE, 0);
    post_ = button(editing_ ? "Save\u2026" : "Post\u2026", [this] { post(); });
    gtk_box_pack_end(GTK_BOX(bar), post_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), bar, FALSE, FALSE, 0);

    load();
    auto changed = +[](GtkWidget*, gpointer p) { static_cast<ComposerPage*>(p)->save(); };
    for (GtkWidget* e : {title_, topics_, cw_})
      if (e) g_signal_connect(e, "changed", G_CALLBACK(changed), this);
    for (GtkWidget* c : {public_, nsfw_})
      if (c) g_signal_connect(c, "toggled", G_CALLBACK(changed), this);
    g_signal_connect(gtk_text_view_get_buffer(GTK_TEXT_VIEW(body_)), "changed",
                     G_CALLBACK(+[](GtkTextBuffer*, gpointer p) { static_cast<ComposerPage*>(p)->save(); }),
                     this);
    sync();
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override {
    if (editing_) return guild_ ? "Edit thread" : "Edit entry";
    return "New entry";
  }
  GtkWidget* focusWidget() override { return title_; }

  void show() override { sync(); }

  // Back or the sidebar: a post in flight keeps the draft until it settles;
  // otherwise leaving with text asks, and leaving discards.
  bool canLeave() override {
    if (gPosting || !hasText()) return true;
    if (!confirm(editing_ ? "Discard changes?" : "Discard draft?", "Discard")) return false;
    clearDraft();
    return true;
  }

  void onEvent(const Event& e) override {
    if (!gJustSettled) return;
    gJustSettled = false;
    sync();
    if (!e.ok) return;
    if (editing_) {
      editing_ = false;
      back();  // the Entry below opens again, edited
    } else {
      load();
      replace(PageId::Entry, e.text);
    }
  }

 private:
  EntryDraft& D() { return editing_ ? gEditDraft : gDraft; }

  bool hasText() {
    if (editing_) return !sameDraft(gEditDraft, gEditOrig);
    return !gDraft.title.empty() || !gDraft.body.empty() || !gDraft.topics.empty() ||
           !gDraft.cw.empty();
  }

  void load() {
    loading_ = true;
    const EntryDraft d = D();
    gtk_entry_set_text(GTK_ENTRY(title_), d.title.c_str());
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(body_)), d.body.c_str(), -1);
    gtk_entry_set_text(GTK_ENTRY(topics_), d.topics.c_str());
    if (cw_) gtk_entry_set_text(GTK_ENTRY(cw_), d.cw.c_str());
    if (public_) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(public_), d.isPublic);
    if (nsfw_) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(nsfw_), d.nsfw);
    loading_ = false;
  }

  void save() {
    if (loading_) return;
    noteInput();
    EntryDraft& d = D();
    d.title = entryText(title_);
    d.body = textViewText(body_);
    d.topics = entryText(topics_);
    if (cw_) d.cw = entryText(cw_);
    if (public_) d.isPublic = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(public_));
    if (nsfw_) d.nsfw = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(nsfw_));
    sync();
  }

  void sync() {
    const size_t n = utf8ToU32(D().body).size();
    const std::string c = std::to_string(n) + "/" + std::to_string(kBodyMaxChars);
    gtk_label_set_text(GTK_LABEL(count_), c.c_str());
    gtk_label_set_text(GTK_LABEL(status_), gPosting ? (gPostingEdit ? "Saving\u2026" : "Posting\u2026")
                                           : app().conn == 0 ? "Offline"
                                                             : "");
    // No edits while the post is in flight.
    for (GtkWidget* w : {title_, body_, topics_, cw_, public_, nsfw_, post_, discard_})
      if (w) gtk_widget_set_sensitive(w, !gPosting);
  }

  void post() {
    if (gPosting) {
      banner("Still posting\u2026", true);
      return;
    }
    const std::string err = validateDraft(D());
    if (!err.empty()) {
      banner(err, true);
      return;
    }
    if (app().conn == 0) {
      banner("Offline: not posted", true);
      return;
    }
    if (editing_) {
      if (!confirm("Save changes? (5 per minute, 30 per day)", "Save")) return;
    } else if (!confirm("Post entry? (2 per minute, 24 per day)", "Post")) {
      return;
    }
    if (gPosting) return;
    if (app().conn == 0) {
      banner("Offline: not posted", true);
      return;
    }
    gPosting = true;
    gPostingEdit = editing_;
    if (editing_) feedSource().command(Command{CmdType::EditEntry, gEditId, entryPatchJson(D(), guild_)});
    else feedSource().command(Command{CmdType::PostEntry, entryJson(D())});
    sync();
  }

  void discard() {
    if (gPosting) return;
    if (hasText() && !confirm(editing_ ? "Discard changes?" : "Discard draft?", "Discard")) return;
    clearDraft();
    back();
  }

  void clearDraft() {
    if (editing_) {
      gEditId.clear();
      gEditDraft = gEditOrig = EntryDraft{};
      editing_ = false;
    } else {
      gDraft = EntryDraft{};
      load();
    }
  }

  bool editing_ = false, guild_ = false, loading_ = false;
  GtkWidget* root_;
  GtkWidget* title_;
  GtkWidget* body_;
  GtkWidget* topics_;
  GtkWidget* public_ = nullptr;
  GtkWidget* nsfw_ = nullptr;
  GtkWidget* cw_ = nullptr;
  GtkWidget* count_;
  GtkWidget* status_;
  GtkWidget* post_;
  GtkWidget* discard_;
};

}  // namespace

void composerEditEntry(const std::string& postId, const std::string& guildSlug, const EntryDraft& draft) {
  if (gPosting) {
    banner("Still posting\u2026", true);
    return;
  }
  gEditId = postId;
  gEditGuild = guildSlug;
  gEditDraft = gEditOrig = draft;
  go(PageId::Composer, postId);
}

void composerBackgroundEvent(const Event& e) { gJustSettled = settle(e); }
GAPP_LISTENER(composerBackgroundEvent);

GAPP_PAGE(PageId::Composer, ComposerPage);

}  // namespace gapp
