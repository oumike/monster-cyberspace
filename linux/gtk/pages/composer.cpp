// SPDX-License-Identifier: GPL-3.0-or-later
// The entry Composer (src/screens/composer.cpp): Title, Body, Topics, Public,
// NSFW and CW. The draft lives in RAM across visits until posted or discarded.
#include "app/app_state.h"
#include "feed/compose.h"
#include "feed/event_form.h"
#include "feed/event_text.h"
#include "feed/feed_source.h"
#include "feed/markdown_text.h"
#include "feed_pages.h"
#include "gapp.h"
#include "time/civil.h"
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

bool sameEvent(const EntryEvent& a, const EntryEvent& b) {
  return a.title == b.title && a.location == b.location && a.link == b.link &&
         a.startMs == b.startMs && a.endMs == b.endMs && a.utcOffsetMin == b.utcOffsetMin;
}

bool sameDraft(const EntryDraft& a, const EntryDraft& b) {
  return a.title == b.title && a.body == b.body && a.topics == b.topics && a.cw == b.cw &&
         a.isPublic == b.isPublic && a.nsfw == b.nsfw && a.noReplies == b.noReplies && a.hasEvent == b.hasEvent &&
         (!a.hasEvent || sameEvent(a.event, b.event));
}

constexpr int64_t kMinMs = 60000, kDayMs = 86400000;

int64_t floorDiv(int64_t a, int64_t b) { return a / b - ((a % b != 0) && ((a < 0) != (b < 0))); }

GtkWidget* spin(int lo, int hi, int step, int value) {
  GtkWidget* s = gtk_spin_button_new_with_range(lo, hi, step);
  gtk_spin_button_set_value(GTK_SPIN_BUTTON(s), value);
  gtk_spin_button_set_wrap(GTK_SPIN_BUTTON(s), hi < 100);
  return s;
}

// The event dialog: title, location, link, the start's day and time (at
// the event's offset: its own when editing, else this machine's then) and
// the length (0 for no end). False when cancelled.
bool editEvent(EntryEvent& ev, bool had, int64_t keptStartMs) {
  const int64_t now = nowEpochMs();
  if (!had) {
    ev = EntryEvent{};
    ev.utcOffsetMin = localOffsetMinutes(defaultEventStart(now, localOffsetMinutes(now)));
    ev.startMs = defaultEventStart(now, ev.utcOffsetMin);
    ev.endMs = ev.startMs + 120 * kMinMs;
  }
  const int64_t local = ev.startMs + int64_t(ev.utcOffsetMin) * kMinMs;
  const int64_t day = floorDiv(local, kDayMs);
  const int minute = int((local - day * kDayMs) / kMinMs);
  int y, m, d;
  civilFromDays(day, y, m, d);
  const int len = ev.endMs > ev.startMs ? int(std::min<int64_t>((ev.endMs - ev.startMs) / kMinMs, kEventMaxLenMin)) : 0;

  GtkWidget* dlg = gtk_dialog_new_with_buttons(had ? "Edit event" : "Add event", window(), GTK_DIALOG_MODAL,
                                               "Cancel", GTK_RESPONSE_CANCEL, "OK", GTK_RESPONSE_OK, nullptr);
  gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_OK);
  GtkWidget* grid = gtk_grid_new();
  gtk_container_set_border_width(GTK_CONTAINER(grid), 10);
  gtk_grid_set_row_spacing(GTK_GRID(grid), 6);
  gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
  int row = 0;
  auto field = [&](const char* name, GtkWidget* w) {
    GtkWidget* l = label(name, "dim", false);
    gtk_widget_set_halign(l, GTK_ALIGN_END);
    gtk_widget_set_valign(l, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), l, 0, row, 1, 1);
    gtk_widget_set_hexpand(w, TRUE);
    gtk_grid_attach(GTK_GRID(grid), w, 1, row, 1, 1);
    ++row;
  };
  auto entry = [](const std::string& text, const char* hint) {
    GtkWidget* e = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(e), text.c_str());
    gtk_entry_set_placeholder_text(GTK_ENTRY(e), hint);
    gtk_entry_set_activates_default(GTK_ENTRY(e), TRUE);
    return e;
  };
  GtkWidget* title = entry(ev.title, "Required, up to 100 characters");
  GtkWidget* where = entry(ev.location, "Optional");
  GtkWidget* link = entry(ev.link, "Optional, https://\u2026");
  field("Title", title);
  field("Location", where);
  field("Link", link);
  GtkWidget* cal = gtk_calendar_new();
  gtk_calendar_select_month(GTK_CALENDAR(cal), unsigned(m - 1), unsigned(y));
  gtk_calendar_select_day(GTK_CALENDAR(cal), unsigned(d));
  field("Day", cal);
  GtkWidget* at = hbox(4);
  GtkWidget* hour = spin(0, 23, 1, minute / 60);
  GtkWidget* min = spin(0, 59, 5, minute % 60);
  gtk_box_pack_start(GTK_BOX(at), hour, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(at), label(":", nullptr, false), FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(at), min, FALSE, FALSE, 0);
  const std::string zone = had ? utcOffsetLabel(ev.utcOffsetMin) : std::string("your time");
  gtk_box_pack_start(GTK_BOX(at), label(zone, "dim", false), FALSE, FALSE, 4);
  field("Starts", at);
  GtkWidget* lenBox = hbox(4);
  GtkWidget* lenH = spin(0, kEventMaxLenMin / 60, 1, len / 60);
  GtkWidget* lenM = spin(0, 59, 15, len % 60);
  gtk_box_pack_start(GTK_BOX(lenBox), lenH, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(lenBox), label("h", "dim", false), FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(lenBox), lenM, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(lenBox), label("m  (0 for no end)", "dim", false), FALSE, FALSE, 0);
  field("Length", lenBox);
  GtkWidget* err = label("", "error", true);
  gtk_grid_attach(GTK_GRID(grid), err, 0, row, 2, 1);
  gtk_container_add(GTK_CONTAINER(gtk_dialog_get_content_area(GTK_DIALOG(dlg))), grid);
  gtk_widget_show_all(dlg);

  bool ok = false;
  while (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
    EntryEvent e = ev;
    e.title = entryText(title);
    e.location = entryText(where);
    e.link = entryText(link);
    guint cy, cm, cd;
    gtk_calendar_get_date(GTK_CALENDAR(cal), &cy, &cm, &cd);
    const int64_t wall = daysFromCivil(cy, int(cm) + 1, int(cd)) * kDayMs +
                         int64_t(gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(hour)) * 60 +
                                 gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(min))) * kMinMs;
    // A new event takes this machine's offset on its day.
    if (!had) e.utcOffsetMin = localOffsetMinutes(wall - int64_t(localOffsetMinutes(wall)) * kMinMs);
    e.startMs = wall - int64_t(e.utcOffsetMin) * kMinMs;
    const int lm = std::min(kEventMaxLenMin, gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lenH)) * 60 +
                                                 gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lenM)));
    e.endMs = lm > 0 ? e.startMs + int64_t(lm) * kMinMs : -1;
    const std::string bad = validateEvent(e, nowEpochMs(), keptStartMs);
    if (bad.empty()) {
      ev = e;
      ok = true;
      break;
    }
    gtk_label_set_text(GTK_LABEL(err), bad.c_str());
  }
  gtk_widget_destroy(dlg);
  return ok;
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
  ComposerPage(const std::string& arg, const std::string& arg2) {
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
      if (!editing_) {  // fixed once published
        noReplies_ = gtk_check_button_new_with_label("No replies");
        gtk_box_pack_start(GTK_BOX(checks), noReplies_, FALSE, FALSE, 0);
      }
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
    unevent_ = button("Remove event", [this] { removeEvent(); });
    gtk_box_pack_end(GTK_BOX(bar), unevent_, FALSE, FALSE, 0);
    event_ = button("Add event\u2026", [this] { openEvent(); });
    gtk_box_pack_end(GTK_BOX(bar), event_, FALSE, FALSE, 0);
    post_ = button(editing_ ? "Save\u2026" : "Post\u2026", [this] { post(); });
    gtk_box_pack_end(GTK_BOX(bar), post_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), bar, FALSE, FALSE, 0);

    load();
    auto changed = +[](GtkWidget*, gpointer p) { static_cast<ComposerPage*>(p)->save(); };
    for (GtkWidget* e : {title_, topics_, cw_})
      if (e) g_signal_connect(e, "changed", G_CALLBACK(changed), this);
    for (GtkWidget* c : {public_, nsfw_, noReplies_})
      if (c) g_signal_connect(c, "toggled", G_CALLBACK(changed), this);
    g_signal_connect(gtk_text_view_get_buffer(GTK_TEXT_VIEW(body_)), "changed",
                     G_CALLBACK(+[](GtkTextBuffer*, gpointer p) { static_cast<ComposerPage*>(p)->save(); }),
                     this);
    // The body's context menu (right click, or a long press) carries the event's items.
    g_signal_connect(body_, "populate-popup", G_CALLBACK(+[](GtkTextView*, GtkWidget* menu, gpointer p) {
                       static_cast<ComposerPage*>(p)->addEventItems(menu);
                     }),
                     this);
    sync();
    // From the Entry's menu: straight to the event dialog.
    if (editing_ && arg2 == "event")
      g_idle_add(+[](gpointer p) -> gboolean {
        static_cast<ComposerPage*>(p)->openEvent();
        return G_SOURCE_REMOVE;
      }, this);
  }

  ~ComposerPage() override {
    // A pending idle open must not outlive the page.
    g_idle_remove_by_data(this);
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
           !gDraft.cw.empty() || gDraft.hasEvent;
  }

  int64_t keptStart() const {
    return editing_ && gEditOrig.hadEvent ? gEditOrig.event.startMs : -1;
  }

  void openEvent() {
    if (gPosting) return;
    EntryEvent e = D().event;
    if (!editEvent(e, D().hasEvent, keptStart())) return;
    D().event = e;
    D().hasEvent = true;
    sync();
  }

  void removeEvent() {
    if (gPosting) return;
    D().hasEvent = false;
    sync();
  }

  void addEventItems(GtkWidget* menu) {
    if (gPosting || !GTK_IS_MENU(menu)) return;
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
    auto item = [&](const char* text, void (*f)(GtkMenuItem*, gpointer)) {
      GtkWidget* it = gtk_menu_item_new_with_label(text);
      g_signal_connect(it, "activate", G_CALLBACK(f), this);
      gtk_menu_shell_append(GTK_MENU_SHELL(menu), it);
    };
    item(D().hasEvent ? "Edit event\u2026" : "Add event\u2026",
         +[](GtkMenuItem*, gpointer p) { static_cast<ComposerPage*>(p)->openEvent(); });
    if (D().hasEvent)
      item("Remove event", +[](GtkMenuItem*, gpointer p) { static_cast<ComposerPage*>(p)->removeEvent(); });
    gtk_widget_show_all(menu);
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
    if (noReplies_) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(noReplies_), d.noReplies);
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
    if (noReplies_) d.noReplies = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(noReplies_));
    sync();
  }

  void sync() {
    const size_t n = utf8ToU32(D().body).size();
    std::string c = std::to_string(n) + "/" + std::to_string(kBodyMaxChars);
    if (D().hasEvent)
      c = "\u25C6 " + D().event.title + " \u00b7 " +
          eventTimeAt(D().event.startMs, D().event.endMs, D().event.utcOffsetMin) + " " +
          utcOffsetLabel(D().event.utcOffsetMin) + "    " + c;
    gtk_label_set_text(GTK_LABEL(count_), c.c_str());
    gtk_button_set_label(GTK_BUTTON(event_), D().hasEvent ? "Edit event\u2026" : "Add event\u2026");
    gtk_widget_set_visible(unevent_, D().hasEvent);
    gtk_label_set_text(GTK_LABEL(status_), gPosting ? (gPostingEdit ? "Saving\u2026" : "Posting\u2026")
                                           : app().conn == 0 ? "Offline"
                                                             : "");
    // No edits while the post is in flight.
    for (GtkWidget* w : {title_, body_, topics_, cw_, public_, nsfw_, noReplies_, post_, discard_, event_, unevent_})
      if (w) gtk_widget_set_sensitive(w, !gPosting);
  }

  void post() {
    if (gPosting) {
      banner("Still posting\u2026", true);
      return;
    }
    std::string err = validateDraft(D());
    if (err.empty() && D().hasEvent) err = validateEvent(D().event, nowEpochMs(), keptStart());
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
  GtkWidget* noReplies_ = nullptr;
  GtkWidget* cw_ = nullptr;
  GtkWidget* count_;
  GtkWidget* status_;
  GtkWidget* post_;
  GtkWidget* discard_;
  GtkWidget* event_;
  GtkWidget* unevent_;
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

void composerEditEntryEvent(const std::string& postId, const std::string& guildSlug, const EntryDraft& draft,
                            bool remove) {
  if (gPosting) {
    banner("Still posting\u2026", true);
    return;
  }
  gEditId = postId;
  gEditGuild = guildSlug;
  gEditDraft = gEditOrig = draft;
  if (remove) {
    gEditDraft.hasEvent = false;
    go(PageId::Composer, postId);
    banner("Event removed: Save to keep it so", false);
    return;
  }
  go(PageId::Composer, postId, "event");
}

void composerBackgroundEvent(const Event& e) { gJustSettled = settle(e); }
GAPP_LISTENER(composerBackgroundEvent);

GAPP_PAGE(PageId::Composer, ComposerPage);

}  // namespace gapp
