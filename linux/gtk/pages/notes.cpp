// SPDX-License-Identifier: GPL-3.0-or-later
// Notes (src/screens/notes.cpp): the list, one note or an old revision, its
// history, and the editor with a draft that outlives it until saved or discarded.
#include "feature_flags.h"
#if RC_FEAT_NOTES

#include <algorithm>
#include <cstdlib>

#include "app/app_state.h"
#include "feed/feed_source.h"
#include "gapp.h"
#include "store/locked_notes.h"
#include "ui/feed_layout.h"
#include "views.h"

using namespace rc;

namespace gapp {
namespace {

std::string age(int64_t ms) { return ms >= 0 ? relativeAge(ms, nowEpochMs()) : std::string(); }

// A NoteEdit's text outlives the page until it is saved or discarded.
struct NoteDraft {
  std::string user;  // whose draft: another sign-in starts afresh
  std::string id;    // the note it edits; "" for a new one
  std::string text;
  bool set = false;
} gNoteDraft;
bool gEditOnTop = false;

GtkWidget* textView(GtkWidget** scrollOut, bool editable) {
  GtkWidget* tv = gtk_text_view_new();
  gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), editable);
  gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(tv), editable);
  gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(tv), GTK_WRAP_WORD_CHAR);
  gtk_text_view_set_left_margin(GTK_TEXT_VIEW(tv), 6);
  gtk_text_view_set_right_margin(GTK_TEXT_VIEW(tv), 6);
  if (!editable) addClass(tv, "mc-log");
  GtkWidget* sc = gtk_scrolled_window_new(nullptr, nullptr);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
  gtk_container_add(GTK_CONTAINER(sc), tv);
  *scrollOut = sc;
  return tv;
}

std::string bufferText(GtkWidget* tv) {
  GtkTextBuffer* b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));
  GtkTextIter s, e;
  gtk_text_buffer_get_bounds(b, &s, &e);
  gchar* t = gtk_text_buffer_get_text(b, &s, &e, FALSE);
  std::string out = t ? t : "";
  g_free(t);
  return out;
}

// ---- the list and the history ----

class NoteListPage : public Page {
 public:
  NoteListPage(const std::string& id, bool history) : id_(id), history_(history) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    if (!history_)
      gtk_box_pack_start(GTK_BOX(top), button("+ New note", [] { go(PageId::NoteEdit, ""); }), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top), button("Refresh", [this] { request(false); }), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);
    list_.onActivate = [this](const Row& r) {
      if (history_) go(PageId::Note, id_, r.key);
      else go(PageId::Note, r.key);
    };
    list_.onEnd = [this] {
      if (more_ && !asked_ && !loading_) request(true);
    };
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
  }

  ~NoteListPage() override {
    if (!history_) feedSource().command(Command{CmdType::CloseNotes});
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return history_ ? "Note history" : "Notes"; }
  GtkWidget* focusWidget() override { return list_.list(); }

  void show() override {
    failed_ = false;
    request(false);
    refresh();
  }

  void onEvent(const Event& e) override {
    if (e.type != (history_ ? EvtType::NoteHistoryUpdated : EvtType::NotesUpdated)) return;
    asked_ = loading_ = false;
    failed_ = !e.ok;
    refresh();
  }

  void tick(int64_t now) override {
    if (now - lastRefresh_ >= 1000) refresh();
  }

 private:
  void request(bool append) {
    asked_ = append;
    loading_ = true;
    Command c{history_ ? CmdType::OpenNoteHistory : CmdType::OpenNotes};
    c.a = id_;
    c.n = append ? 1 : 0;
    feedSource().command(c);
  }

  void refresh() {
    lastRefresh_ = nowEpochMs();
    std::vector<NoteRow> notes;
    lockedNotes().with([&](NotesState& s) {
      if (history_) {
        if (s.historyId == id_) notes = s.history;
        more_ = s.historyId == id_ && !s.historyCursor.empty();
      } else {
        notes = s.list;
        more_ = !s.listCursor.empty();
      }
    });
    std::vector<Row> rows;
    for (const auto& n : notes) {
      Row r;
      if (history_) {
        r.key = std::to_string(n.revision);
        r.text = "rev " + r.key;
      } else {
        r.key = n.id;
        r.text = n.title.empty() ? std::string("(empty)") : n.title;
      }
      r.badge = age(n.updatedMs);
      rows.push_back(std::move(r));
    }
    if (asked_ && !rows.empty()) {
      Row r;
      r.key = "\x01loading";
      r.text = "loading more\u2026";
      r.dim = true;
      rows.push_back(std::move(r));
    }
    list_.setEmptyText(loading_ && app().conn == 0 ? "Offline"
                       : failed_                   ? "Couldn't load"
                       : loading_                  ? "Loading\u2026"
                       : history_                  ? "No revisions"
                                                   : "No notes yet");
    list_.setRows(std::move(rows));
  }

  std::string id_;
  bool history_;
  GtkWidget* root_;
  RowList list_;
  bool more_ = false, asked_ = false, loading_ = false, failed_ = false;
  int64_t lastRefresh_ = 0;
};

class NotesPage : public NoteListPage {
 public:
  NotesPage(const std::string&, const std::string&) : NoteListPage("", false) {}
};
class NoteHistoryPage : public NoteListPage {
 public:
  NoteHistoryPage(const std::string& id, const std::string&) : NoteListPage(id, true) {}
};

// ---- one note ----

class NotePage : public Page {
 public:
  NotePage(const std::string& id, const std::string& rev)
      : id_(id), revision_(rev.empty() ? 0 : std::max(0, std::atoi(rev.c_str()))) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    edit_ = button("Edit", [this] { go(PageId::NoteEdit, id_); });
    history_ = button("History", [this] { go(PageId::NoteHistory, id_); });
    delete_ = button("Delete\u2026", [this] { remove(); });
    gtk_box_pack_start(GTK_BOX(top), edit_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top), history_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top), delete_, FALSE, FALSE, 0);
    status_ = label("", "dim", false);
    gtk_box_pack_end(GTK_BOX(top), status_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);
    GtkWidget* sc;
    text_ = textView(&sc, false);
    gtk_box_pack_start(GTK_BOX(root_), sc, TRUE, TRUE, 0);
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return title_; }
  GtkWidget* focusWidget() override { return text_; }

  void show() override {
    // Back from the editor or the history: the note again, as it may have changed.
    busy_ = failed_ = false;
    Command c{CmdType::OpenNote, id_};
    c.n = revision_;
    feedSource().command(c);
    sync();
  }

  void onEvent(const Event& e) override {
    if (e.type == EvtType::NoteUpdated) {
      if (e.text != id_ + "\n" + std::to_string(revision_)) return;
      std::string content;
      bool mine = false;
      lockedNotes().with([&](NotesState& s) {
        mine = s.open.id == id_ && (revision_ == 0 || s.open.revision == revision_);
        if (mine) content = s.open.content;
      });
      if (e.ok && mine) {
        loaded_ = true;
        failed_ = false;
        gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_)), content.c_str(), -1);
      } else if (!e.ok) {
        failed_ = true;
      }
      sync();
    } else if (e.type == EvtType::NoteDeleted && busy_) {
      busy_ = false;
      if (e.ok) {
        banner("Note deleted", false);
        back();
      } else {
        banner(e.text.empty() ? std::string("Couldn't delete") : e.text, true);
      }
      sync();
    }
  }

  void tick(int64_t now) override {
    if (now - lastSync_ >= 1000) sync();
  }

 private:
  void remove() {
    if (revision_ != 0 || !loaded_ || busy_) return;
    if (!confirm("Delete this note and all its revisions?", "Delete")) return;
    if (app().conn == 0) {
      banner("Offline: not deleted", true);
      return;
    }
    busy_ = true;
    feedSource().command(Command{CmdType::DeleteNote, id_});
    sync();
  }

  void sync() {
    lastSync_ = nowEpochMs();
    int rev = 0, latest = 0;
    int64_t updated = -1;
    lockedNotes().with([&](NotesState& s) {
      if (s.open.id != id_) return;
      rev = s.open.revision;
      updated = s.open.updatedMs;
      latest = s.latestRevision;
    });
    std::string t = "Note";
    if (loaded_ && rev > 0) {
      t += " \u00b7 rev " + std::to_string(rev);
      if (revision_ != 0 && latest > 0) t += " of " + std::to_string(latest);
      if (updated >= 0) t += " \u00b7 " + age(updated);
    }
    if (t != title_) {
      title_ = t;
      retitle();
    }
    const bool latestRev = revision_ == 0;
    gtk_widget_set_visible(edit_, latestRev);
    gtk_widget_set_visible(history_, latestRev);
    gtk_widget_set_visible(delete_, latestRev);
    const bool can = loaded_ && !busy_;
    gtk_widget_set_sensitive(edit_, can);
    gtk_widget_set_sensitive(history_, can);
    gtk_widget_set_sensitive(delete_, can);
    const char* s = busy_     ? "deleting\u2026"
                    : loaded_ ? ""
                    : failed_ ? (app().conn == 0 ? "offline" : "couldn't load")
                              : "loading\u2026";
    gtk_label_set_text(GTK_LABEL(status_), s);
  }

  std::string id_;
  int revision_;
  std::string title_ = "Note";
  GtkWidget *root_, *text_, *edit_, *history_, *delete_, *status_;
  bool loaded_ = false, failed_ = false, busy_ = false;
  int64_t lastSync_ = 0;
};

// ---- writing ----

class NoteEditPage : public Page {
 public:
  NoteEditPage(const std::string& id, const std::string&) : id_(id) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    save_ = button("Save", [this] { save(); });
    discard_ = button("Discard\u2026", [this] { askDiscard(); });
    gtk_widget_set_tooltip_text(save_, "Ctrl+S");
    gtk_box_pack_start(GTK_BOX(top), save_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top), discard_, FALSE, FALSE, 0);
    count_ = label("", "dim", false);
    gtk_box_pack_end(GTK_BOX(top), count_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);
    GtkWidget* sc;
    body_ = textView(&sc, true);
    gtk_box_pack_start(GTK_BOX(root_), sc, TRUE, TRUE, 0);

    // Keep a draft of this same note; else start from the note (or empty).
    if (!gNoteDraft.set || gNoteDraft.id != id_ || gNoteDraft.user != app().user) {
      gNoteDraft = NoteDraft{app().user, id_, "", true};
      if (!id_.empty())
        lockedNotes().with([&](NotesState& s) {
          if (s.open.id == id_) gNoteDraft.text = s.open.content;
        });
    }
    g_object_ref(body_);
    GtkTextBuffer* b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(body_));
    gtk_text_buffer_set_text(b, gNoteDraft.text.c_str(), -1);
    g_signal_connect(b, "changed", G_CALLBACK(+[](GtkTextBuffer*, gpointer p) {
                       static_cast<NoteEditPage*>(p)->changed();
                     }),
                     this);
    g_signal_connect(body_, "key-press-event", G_CALLBACK(+[](GtkWidget*, GdkEventKey* k, gpointer p) -> gboolean {
                       if ((k->state & GDK_CONTROL_MASK) && (k->keyval == GDK_KEY_s || k->keyval == GDK_KEY_S)) {
                         static_cast<NoteEditPage*>(p)->save();
                         return TRUE;
                       }
                       return FALSE;
                     }),
                     this);
    sync();
  }

  ~NoteEditPage() override {
    // The frame destroys the widgets before the page; the ref keeps body_ valid here.
    g_signal_handlers_disconnect_by_data(gtk_text_view_get_buffer(GTK_TEXT_VIEW(body_)), this);
    g_signal_handlers_disconnect_by_data(body_, this);
    g_object_unref(body_);
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return id_.empty() ? "New note" : "Edit note"; }
  GtkWidget* focusWidget() override { return body_; }
  void show() override { gEditOnTop = true; }
  void hide() override { gEditOnTop = false; }

  // Back or another section: unchanged text just goes; changed text asks.
  bool canLeave() override {
    if (saving_) return true;
    if (bufferText(body_) != original() && !confirm("Discard changes?", "Discard")) return false;
    gNoteDraft = NoteDraft{};
    return true;
  }

  void onEvent(const Event& e) override {
    if (e.type != EvtType::NoteSaved || !saving_) return;
    saving_ = false;
    if (!e.ok) {
      banner(e.text.empty() ? std::string("Not saved") : e.text, true);
      sync();
      return;
    }
    gNoteDraft = NoteDraft{};
    banner("Note saved", false);
    if (id_.empty()) replace(PageId::Note, e.text);
    else back();  // to the note, which loads it again
  }

 private:
  void changed() {
    if (gNoteDraft.set && gNoteDraft.id == id_) gNoteDraft.text = bufferText(body_);
    else gNoteDraft = NoteDraft{app().user, id_, bufferText(body_), true};
    sync();
  }

  void save() {
    if (saving_) return;
    const std::string text = bufferText(body_);
    if (const char* err = noteError(text)) {
      banner(err, true);
      return;
    }
    if (app().conn == 0) {
      banner("Offline: not saved", true);
      return;
    }
    saving_ = true;
    feedSource().command(Command{CmdType::SaveNote, id_, noteBodyJson(text)});
    sync();
  }

  void askDiscard() {
    if (saving_) return;
    const std::string text = bufferText(body_);
    if (!text.empty() && text != original() && !confirm("Discard changes?", "Discard")) return;
    gNoteDraft = NoteDraft{};
    back();
  }

  std::string original() {
    std::string o;
    if (!id_.empty())
      lockedNotes().with([&](NotesState& s) {
        if (s.open.id == id_) o = s.open.content;
      });
    return o;
  }

  void sync() {
    const std::string text = bufferText(body_);
    const std::string count =
        std::to_string(g_utf8_strlen(text.c_str(), -1)) + "/" + std::to_string(kNoteMaxChars);
    gtk_label_set_text(GTK_LABEL(count_), saving_ ? ("saving\u2026  " + count).c_str() : count.c_str());
    gtk_text_view_set_editable(GTK_TEXT_VIEW(body_), !saving_);
    gtk_widget_set_sensitive(save_, !saving_);
    gtk_widget_set_sensitive(discard_, !saving_);
  }

  std::string id_;
  GtkWidget *root_, *body_, *save_, *discard_, *count_;
  bool saving_ = false;
};

// A save that settles after the editor was left still clears its draft.
void noteBackgroundEvent(const Event& e) {
  if (!gEditOnTop && e.type == EvtType::NoteSaved && e.ok) gNoteDraft = NoteDraft{};
}

}  // namespace

GAPP_LISTENER(noteBackgroundEvent);

GAPP_PAGE(PageId::Notes, NotesPage);
GAPP_PAGE(PageId::NoteHistory, NoteHistoryPage);
GAPP_PAGE(PageId::Note, NotePage);
GAPP_PAGE(PageId::NoteEdit, NoteEditPage);

}  // namespace gapp

#endif  // RC_FEAT_NOTES
