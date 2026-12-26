// SPDX-License-Identifier: GPL-3.0-or-later
// One Feed entry (src/screens/entry.cpp): the header and body laid out by
// lib/core's layoutEntry, its replies, a reply line, and the entry and reply
// menus (reply, edit, bookmark, watch, attend, link, profile, delete, report).
#include <algorithm>
#include <cctype>
#include <map>

#include "app/app_state.h"
#include "feature_flags.h"
#include "feed/compose.h"
#include "feed/feed_source.h"
#include "feed/markdown_text.h"
#include "feed_pages.h"
#include "gapp.h"
#include "store/locked_feed.h"
#include "store/locked_people.h"
#include "ui/feed_layout.h"
#include "ui/widgets/input_line.h"
#include "util/utf8.h"
#include "views.h"

using namespace rc;

namespace gapp {
namespace {

constexpr int64_t kAgeRefreshMs = 60000;  // re-lay so "3m" keeps up
constexpr size_t kReasonMaxChars = 500;
constexpr int64_t kScrollDelayMs = 250;  // past the LogView's settling after setLines

std::string lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

bool isSelf(const std::string& author) {
  return !app().user.empty() && lower(author) == lower(app().user);
}

// Your own entry, as the Composer can take it, still in the API's edit window.
bool entryEditable(const Entry& e) {
  return RC_FEAT_COMPOSER && isSelf(e.author) && !e.deleted && !e.truncated &&
         utf8ToU32(e.body).size() <= kBodyMaxChars && editWindowOpen(e.createdMs, nowEpochMs());
}

// Your own reply, as the one-line input can take it, still in the window.
bool replyEditable(const Reply& r) {
  return isSelf(r.author) && !r.deleted && !r.truncated && r.body.find('\n') == std::string::npos &&
         r.body.size() <= InputLine::kMaxBytes && editWindowOpen(r.createdMs, nowEpochMs());
}

std::string entryUrl(const Entry& e) { return "https://cyberspace.online/" + e.author + "/" + e.slug; }

void copyText(const std::string& s) {
  gtk_clipboard_set_text(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD), s.c_str(), -1);
}

class EntryPage : public Page {
 public:
  // arg: "postId", "postId\nnoticeId" or "postId\nnoticeId\nreplyId" (the
  // reply to show once loaded), as the LVGL screen takes; arg2, when set,
  // is the notification id.
  EntryPage(const std::string& arg, const std::string& arg2) {
    std::string parts[3];
    size_t start = 0;
    for (int i = 0; i < 3; ++i) {
      const size_t nl = i < 2 ? arg.find('\n', start) : std::string::npos;
      parts[i] = arg.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
      if (nl == std::string::npos) break;
      start = nl + 1;
    }
    postId_ = parts[0];
    noticeId_ = arg2.empty() ? parts[1] : arg2;
    wantReply_ = parts[2];

    root_ = vbox(0);
    gtk_box_pack_start(GTK_BOX(root_), log_.widget(), TRUE, TRUE, 0);

    replyBar_ = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(replyBar_), 2);
    replyLbl_ = label("", "dim", false);
    gtk_widget_set_margin_start(replyLbl_, 8);
    gtk_box_pack_start(GTK_BOX(replyBar_), replyLbl_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(replyBar_), button("\u2715", [this] { cancelTarget(); }), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), replyBar_, FALSE, FALSE, 0);

    hint_ = label("", "dim", true);
    gtk_widget_set_margin_start(hint_, 8);
    gtk_box_pack_start(GTK_BOX(root_), hint_, FALSE, FALSE, 0);

    GtkWidget* in = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(in), 4);
    reveal_ = button("Reveal", [this] { reveal(); });
    gtk_box_pack_start(GTK_BOX(in), reveal_, FALSE, FALSE, 0);
    entry_ = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(entry_), 8);
    gtk_box_pack_start(GTK_BOX(in), entry_, TRUE, TRUE, 0);
    send_ = button("Send", [this] { send(); });
    gtk_box_pack_start(GTK_BOX(in), send_, FALSE, FALSE, 0);
    more_ = button("More replies", [this] { moreReplies(); });
    gtk_box_pack_start(GTK_BOX(in), more_, FALSE, FALSE, 0);
    menuBtn_ = button("\u22ef", [this] { entryMenu(nullptr); });
    gtk_widget_set_tooltip_text(menuBtn_, "Entry menu");
    gtk_box_pack_start(GTK_BOX(in), menuBtn_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), in, FALSE, FALSE, 0);

    onActivate(entry_, [this] { send(); });
    g_signal_connect(entry_, "key-press-event", G_CALLBACK(+[](GtkWidget*, GdkEventKey* k, gpointer p) -> gboolean {
                       return static_cast<EntryPage*>(p)->entryKey(k);
                     }),
                     this);
    g_signal_connect(log_.widget(), "edge-reached", G_CALLBACK(+[](GtkScrolledWindow*, GtkPositionType pos, gpointer p) {
                       if (pos == GTK_POS_BOTTOM) static_cast<EntryPage*>(p)->moreReplies();
                     }),
                     this);
    log_.onCols = [this] { dirty_ = true; };
    log_.onClick = [this](const std::string& id, const GdkEvent* ev) {
      if (id == postId_) entryMenu(ev);
      else replyMenu(id, ev);
    };
  }

  ~EntryPage() override {
    g_signal_handlers_disconnect_by_data(log_.widget(), this);
    g_signal_handlers_disconnect_by_data(entry_, this);
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return title_.empty() ? std::string("Entry") : title_; }
  GtkWidget* focusWidget() override { return entry_; }

  // Back from a page above (a profile, the Composer): open it again,
  // keeping a reply being typed.
  void show() override { open(); }

  void hide() override {
    stopEditing();
    sending_ = false;
    scrollTo_.clear();
    lockedFeed().with([](FeedState& s) { s.store.closeEntry(); });
  }

  void restyle() override {
    dirty_ = true;
    log_.restyle();
  }

  void onEvent(const Event& e) override {
    switch (e.type) {
      case EvtType::EntryUpdated:
        if (!e.ok) back();  // gone or failed to load
        else dirty_ = true;
        break;
      case EvtType::AttendeesUpdated:
        if (!attendeesAsked_) break;
        attendeesAsked_ = false;
        if (e.ok) showAttendees();
        break;
      case EvtType::RepliesLoaded:
        moreAsked_ = false;
        repliesArrived_ = true;
        dirty_ = true;
        break;
      case EvtType::EntryEdited:
        if (e.ok && e.text == postId_) open();
        break;
      case EvtType::FeedWriteDone:
        dirty_ = true;
        if (!sending_) break;
        sending_ = false;
        if (!editReplyId_.empty()) {
          if (e.ok) {
            stopEditing();
            banner("Reply saved", false);
          } else {  // the text stays, to save again by hand
            banner(e.text.empty() ? std::string("Not saved") : e.text, true);
          }
          break;
        }
        if (e.ok) {
          gtk_entry_set_text(GTK_ENTRY(entry_), "");
          replyTo_.clear();
          log_.scrollToBottom();
        } else {  // the text stays so it can be sent again by hand
          banner(e.text.empty() ? std::string("Not sent") : e.text, true);
        }
        break;
      default:
        break;
    }
    sync();
  }

  void tick(int64_t now) override {
    if (dirty_ || log_.cols() != cols_ || app().cfg.chatStyle != style_ || now - builtAt_ >= kAgeRefreshMs)
      rebuild(now);
    if (!scrollTo_.empty() && now >= scrollAt_) {
      scrollToBlock(scrollTo_);
      scrollTo_.clear();
    }
    if (now - syncedAt_ >= 1000) sync();
  }

 private:
  void open() {
    repliesArrived_ = false;
    loaded_ = hidden_ = revealed_ = sending_ = moreAsked_ = closed_ = false;
    authors_.clear();
    lineIds_.clear();
    log_.setLines({});
    dirty_ = true;
    feedSource().command(Command{CmdType::OpenEntry, postId_, noticeId_});
    sync();
  }

  void rebuild(int64_t now) {
    dirty_ = false;
    builtAt_ = now;
    cols_ = log_.cols();
    style_ = app().cfg.chatStyle;
    std::vector<DisplayLine> lines;
    std::map<std::string, std::string> authors;
    bool present = false;
    std::string title;
    const Theme& t = currentTheme();
    // Lay out under the lock: copying a long entry and its replies would
    // cost more than the layout.
    lockedFeed().with([&](FeedState& s) {
      const Entry* e = s.store.entry();
      if (!e || e->id != postId_) return;
      present = true;
      hidden_ = !e->deleted && (!e->contentWarning.empty() || e->nsfw);
      closed_ = e->repliesDisabled;
      title = e->title.empty() ? "@" + e->author : e->title;
      EntryLayoutOptions o;
      o.cols = cols_;
      o.size = TextSize::Compact;
      o.nowMs = now;
      o.self = app().user;
      o.revealed = revealed_;
      o.theme = &t;
      o.style = style_;
      o.attendance = &s.store.attendance();
      lines = layoutEntry(*e, s.store.replies(), o);
      for (const auto& r : s.store.replies()) authors[r.id] = r.author;
    });
    lineIds_.clear();
    for (const auto& l : lines) lineIds_.push_back(l.messageId);
    log_.setLines(std::move(lines));
    // The entry opens at its top.
    if (present && !loaded_) scrollSoon(postId_);
    loaded_ = present;
    authors_ = std::move(authors);
    if (!replyTo_.empty() && !authors_.count(replyTo_)) replyTo_.clear();
    // A reply asked for (a bookmark, a notice): show it once the replies came.
    if (!wantReply_.empty() && repliesArrived_) {
      if (authors_.count(wantReply_)) scrollSoon(wantReply_);
      wantReply_.clear();
    }
    if (!title.empty() && title != title_) {
      title_ = displayUtf8(utf8ToU32(title));
      retitle();
    }
    sync();
  }

  void scrollSoon(const std::string& id) {
    scrollTo_ = id;
    scrollAt_ = nowEpochMs() + kScrollDelayMs;
  }

  // Puts the block's first line at the top of the view.
  void scrollToBlock(const std::string& id) {
    auto it = std::find(lineIds_.begin(), lineIds_.end(), id);
    if (it == lineIds_.end()) return;
    GtkWidget* view = gtk_bin_get_child(GTK_BIN(log_.widget()));
    if (!GTK_IS_TEXT_VIEW(view)) return;
    GtkTextBuffer* buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));
    GtkTextIter iter;
    gtk_text_buffer_get_iter_at_line(buf, &iter, int(it - lineIds_.begin()));
    GtkTextMark* m = gtk_text_buffer_get_mark(buf, "mc-entry-at");
    if (!m) m = gtk_text_buffer_create_mark(buf, "mc-entry-at", &iter, TRUE);
    else gtk_text_buffer_move_mark(buf, m, &iter);
    gtk_text_view_scroll_to_mark(GTK_TEXT_VIEW(view), m, 0, TRUE, 0, 0);
  }

  std::string authorOf(const std::string& reply) const {
    auto it = authors_.find(reply);
    return it == authors_.end() ? std::string("?") : it->second;
  }

  void sync() {
    syncedAt_ = nowEpochMs();
    const bool offline = app().conn == 0;
    const bool editing = !editReplyId_.empty();
    const bool off = closed_ && !editing;
    std::string bar;
    if (editing) bar = "Editing your reply";
    else if (!replyTo_.empty()) bar = "\u21b3 replying to @" + authorOf(replyTo_);
    gtk_label_set_text(GTK_LABEL(replyLbl_), bar.c_str());
    gtk_widget_set_visible(replyBar_, !bar.empty());

    std::string h;
    if (sending_) h = editing ? "Saving\u2026" : "Sending\u2026";
    else if (!loaded_) h = offline ? "Offline" : "Loading\u2026";
    else if (moreAsked_) h = "Loading replies\u2026";
    else if (offline) h = "Offline: reading only";
    else if (off) h = "Replies are off";
    if (h != hintText_) {
      hintText_ = h;
      gtk_label_set_text(GTK_LABEL(hint_), h.c_str());
      gtk_widget_set_visible(hint_, !h.empty());
    }
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_), editing ? "Your reply" : off ? "Replies are off" : "Write a reply\u2026");
    gtk_widget_set_sensitive(entry_, loaded_ && !sending_ && !off);
    gtk_widget_set_sensitive(send_, loaded_ && !sending_ && !off);
    gtk_button_set_label(GTK_BUTTON(send_), editing ? "Save" : "Send");
    gtk_widget_set_visible(reveal_, loaded_ && hidden_ && !revealed_);
    const bool end = lockedFeed().with([](FeedState& s) { return s.store.repliesEnd(); });
    gtk_widget_set_visible(more_, loaded_ && !end);
    gtk_widget_set_sensitive(more_, !moreAsked_);
  }

  gboolean entryKey(GdkEventKey* k) {
    noteInput();
    if (k->keyval == GDK_KEY_Page_Up || k->keyval == GDK_KEY_Page_Down) {
      GtkAdjustment* a = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(log_.widget()));
      const double step = gtk_adjustment_get_page_size(a) * 0.9;
      gtk_adjustment_set_value(a, gtk_adjustment_get_value(a) + (k->keyval == GDK_KEY_Page_Up ? -step : step));
      return TRUE;
    }
    if (k->keyval == GDK_KEY_Menu) {
      entryMenu(nullptr);
      return TRUE;
    }
    return FALSE;
  }

  void moreReplies() {
    if (!loaded_ || moreAsked_) return;
    if (lockedFeed().with([](FeedState& s) { return s.store.repliesEnd(); })) return;
    moreAsked_ = true;
    feedSource().command(Command{CmdType::MoreReplies});
    sync();
  }

  void reveal() {
    revealed_ = true;
    dirty_ = true;
  }

  // The ✕ on the reply bar: stops editing, or answers the entry again.
  void cancelTarget() {
    if (!editReplyId_.empty()) {
      if (!sending_) stopEditing();
    } else {
      replyTo_.clear();
    }
    sync();
  }

  void send() {
    if (!loaded_) return;
    if (sending_) {
      banner("Still sending\u2026", true);
      return;
    }
    const std::string body = entryText(entry_);
    const std::string err = validateReply(body);
    if (!err.empty()) {
      banner(err, true);
      return;
    }
    const bool edit = !editReplyId_.empty();
    if (app().conn == 0) {
      banner(edit ? "Offline: not saved" : "Offline: not sent", true);
      return;
    }
    sending_ = true;
    if (edit) feedSource().command(Command{CmdType::EditReply, editReplyId_, body});
    else feedSource().command(Command{CmdType::PostReply, replyJson(postId_, body, replyTo_)});
    sync();
  }

  void stopEditing() {
    if (editReplyId_.empty()) return;
    editReplyId_.clear();
    gtk_entry_set_text(GTK_ENTRY(entry_), savedInput_.c_str());
    gtk_editable_set_position(GTK_EDITABLE(entry_), -1);
    savedInput_.clear();
  }

  void startReply(const std::string& replyId) {
    replyTo_ = replyId;
    if (replyId.empty()) log_.scrollToBottom();
    gtk_widget_grab_focus(entry_);
    gtk_editable_set_position(GTK_EDITABLE(entry_), -1);
    sync();
  }

  void entryMenu(const GdkEvent* ev) {
    Entry e;
    bool found = false, marked = false, watching = false, editable = false, hasEvent = false;
    Attendance attendance;
    lockedFeed().with([&](FeedState& s) {
      const Entry* p = s.store.entry();
      if (!p || p->id != postId_) return;
      found = true;
      e.author = p->author;
      e.slug = p->slug;
      e.guildSlug = p->guildSlug;
      e.song.src = p->song.src;
      e.body = p->body;
      e.deleted = p->deleted;
      e.repliesDisabled = p->repliesDisabled;
      editable = entryEditable(*p);
      hasEvent = p->hasEvent;
      marked = !s.store.bookmarkIdFor(postId_).empty();
      watching = s.store.watching();
      if (p->hasEvent) attendance = s.store.attendance();
    });
    if (!found) return;
    const std::string url = entryUrl(e);
    std::vector<MenuItem> items;
    if (!e.deleted && !e.repliesDisabled) items.push_back({"Reply", [this] { startReply(""); }});
    if (hidden_ && !revealed_) items.push_back({"Reveal", [this] { reveal(); }});
    if (editable) items.push_back({"Edit", [this] { editEntry(); }});
    if (editable)
      items.push_back({hasEvent ? "Edit event\u2026" : "Add event\u2026", [this] { editEntry(true); }});
    if (editable && hasEvent) items.push_back({"Remove event\u2026", [this] { editEntry(false, true); }});
    if (marked) {
      items.push_back({"Unbookmark", [this] { feedSource().command(Command{CmdType::Unbookmark, postId_}); }});
    } else {
      items.push_back({"Bookmark", [this] { feedSource().command(Command{CmdType::Bookmark, postId_, ""}); }});
    }
    items.push_back({watching ? "Unwatch" : "Watch", [this, watching] {
                       feedSource().command(Command{watching ? CmdType::Unwatch : CmdType::Watch, postId_});
                     }});
    if (attendance.known) {
      if (attendance.attending)
        items.push_back({"Stop attending", [this] { feedSource().command(Command{CmdType::Unattend, postId_}); }});
      else if (attendance.open && !e.deleted)
        items.push_back({"Attend", [this] { feedSource().command(Command{CmdType::Attend, postId_}); }});
      items.push_back({"Attendees (" + std::to_string(attendance.count) + ")", [this] {
                         attendeesAsked_ = true;
                         feedSource().command(Command{CmdType::OpenAttendees, postId_});
                       }});
    }
    if (isSelf(e.author) && !e.deleted && e.guildSlug.empty()) {
      const bool pinned = lockedPeople().with([&](PeopleState& s) { return s.pinned == postId_; });
      items.push_back({pinned ? "Unpin from profile" : "Pin to profile", [this, pinned] {
                         feedSource().command(
                             Command{CmdType::PinEntry, pinned ? std::string() : postId_, app().user});
                       }});
    }
    items.push_back({"Show link", [url] { openLinkAsk(url); }});
    items.push_back({"Copy link", [url] { copyText(url); }});
    if (!e.deleted && !e.song.src.empty() && !(hidden_ && !revealed_))
      items.push_back({"Show song link", [src = e.song.src] { openLinkAsk(src); }});
    if (!e.deleted) items.push_back({"Copy text", [b = e.body] { copyText(u32ToUtf8(markdownToText(b))); }});
    if (RC_FEAT_PEOPLE && !e.author.empty())
      items.push_back({"Author's profile", [a = e.author] { go(PageId::Profile, a); }});
    if (!e.deleted) {
      items.push_back({});
      if (isSelf(e.author)) items.push_back({"Delete\u2026", [this] { remove(postId_, false); }});
      else items.push_back({"Report\u2026", [this] { report(postId_, false); }});
    }
    popupMenu(items, ev ? nullptr : menuBtn_, ev);
  }

  // Who is going, earliest first; More… asks for the next page and comes back.
  void showAttendees() {
    std::vector<std::string> names;
    bool more = false;
    int count = 0;
    lockedFeed().with([&](FeedState& s) {
      names = s.store.attendees();
      more = !s.store.attendeesCursor().empty();
      count = s.store.attendance().count;
    });
    if (names.empty()) {
      banner("Nobody going yet", false);
      return;
    }
    std::vector<std::string> options;
    for (const auto& n : names) options.push_back("@" + n);
    if (more) options.push_back("More\u2026");
    const int i = choose(std::to_string(std::max(count, int(names.size()))) + " going", options);
    if (i < 0) return;
    if (i >= int(names.size())) {
      attendeesAsked_ = true;
      Command c{CmdType::OpenAttendees, postId_};
      c.n = 1;
      feedSource().command(c);
      return;
    }
    if (RC_FEAT_PEOPLE) go(PageId::Profile, names[i]);
  }

  void replyMenu(const std::string& replyId, const GdkEvent* ev) {
    std::string author, link, body;
    bool found = false, deleted = false, marked = false, editable = false;
    lockedFeed().with([&](FeedState& s) {
      const Entry* p = s.store.entry();
      if (!p || p->id != postId_) return;
      for (const auto& r : s.store.replies()) {
        if (r.id != replyId) continue;
        found = true;
        author = r.author;
        body = r.body;
        deleted = r.deleted;
        editable = replyEditable(r);
        link = entryUrl(*p) + "#" + r.id;
        marked = !s.store.bookmarkIdFor(r.id).empty();
        break;
      }
    });
    if (!found) return;
    std::vector<MenuItem> items;
    if (!deleted && !closed_) items.push_back({"Reply", [this, replyId] { startReply(replyId); }});
    if (editable && editReplyId_.empty()) items.push_back({"Edit", [this, replyId] { editReply(replyId); }});
    if (marked) {
      items.push_back({"Unbookmark", [replyId] { feedSource().command(Command{CmdType::Unbookmark, replyId}); }});
    } else {
      items.push_back({"Bookmark", [this, replyId] {
                         feedSource().command(Command{CmdType::Bookmark, postId_, replyId});
                       }});
    }
    items.push_back({"Show link", [link] { openLinkAsk(link); }});
    items.push_back({"Copy link", [link] { copyText(link); }});
    if (!deleted) items.push_back({"Copy text", [body] { copyText(u32ToUtf8(markdownToText(body))); }});
    if (RC_FEAT_PEOPLE && !author.empty())
      items.push_back({"Author's profile", [author] { go(PageId::Profile, author); }});
    if (!deleted) {
      items.push_back({});
      if (isSelf(author)) items.push_back({"Delete\u2026", [this, replyId] { remove(replyId, true); }});
      else items.push_back({"Report\u2026", [this, replyId] { report(replyId, true); }});
    }
    popupMenu(items, nullptr, ev);
  }

  void editEntry(bool event = false, bool removeEvent = false) {
    EntryDraft d;
    std::string guild;
    const bool ok = lockedFeed().with([&](FeedState& s) {
      const Entry* p = s.store.entry();
      if (!p || p->id != postId_ || !entryEditable(*p)) return false;
      d = draftFromEntry(*p);
      guild = p->guildSlug;
      return true;
    });
    if (!ok) return;
    if (event || removeEvent) composerEditEntryEvent(postId_, guild, d, removeEvent);
    else composerEditEntry(postId_, guild, d);
  }

  void editReply(const std::string& replyId) {
    if (sending_ || !editReplyId_.empty()) return;
    std::string body;
    const bool ok = lockedFeed().with([&](FeedState& s) {
      for (const auto& r : s.store.replies())
        if (r.id == replyId) {
          if (!replyEditable(r)) return false;
          body = r.body;
          return true;
        }
      return false;
    });
    if (!ok) return;
    savedInput_ = entryText(entry_);
    editReplyId_ = replyId;
    gtk_entry_set_text(GTK_ENTRY(entry_), body.c_str());
    gtk_widget_grab_focus(entry_);
    gtk_editable_set_position(GTK_EDITABLE(entry_), -1);
    sync();
  }

  void remove(const std::string& id, bool reply) {
    if (!confirm(reply ? "Delete this reply?" : "Delete this entry?", "Delete")) return;
    feedSource().command(Command{reply ? CmdType::DeleteReply : CmdType::DeleteEntry, id});
  }

  void report(const std::string& id, bool reply) {
    if (!confirm(reply ? "Report this reply?" : "Report this entry?", "Report\u2026")) return;
    std::string reason;
    if (!askText("Report", "Reason (optional)", reason)) return;
    truncateCodePoints(reason, kReasonMaxChars);
    feedSource().command(Command{reply ? CmdType::FlagReply : CmdType::FlagEntry, id, reason});
  }

  std::string postId_, noticeId_, wantReply_, title_;
  std::string replyTo_;      // the reply the next send answers; "" the entry
  std::string editReplyId_;  // set: the input holds this reply's new text
  std::string savedInput_;   // what the input held before Edit
  std::string hintText_ = "\x01", scrollTo_;
  std::map<std::string, std::string> authors_;  // reply id → author
  std::vector<std::string> lineIds_;            // the log's line ids, as laid out
  GtkWidget* root_;
  GtkWidget* replyBar_;
  GtkWidget* replyLbl_;
  GtkWidget* hint_;
  GtkWidget* reveal_;
  GtkWidget* entry_;
  GtkWidget* send_;
  GtkWidget* more_;
  GtkWidget* menuBtn_;
  LogView log_;
  bool loaded_ = false, hidden_ = false, revealed_ = false, closed_ = false, sending_ = false;
  bool moreAsked_ = false, repliesArrived_ = false, dirty_ = true;
  bool attendeesAsked_ = false;  // Attendees picked: show them when they arrive
  int cols_ = 0;
  ChatStyle style_ = ChatStyle::Irc;
  int64_t builtAt_ = 0, scrollAt_ = 0, syncedAt_ = 0;
};

}  // namespace

GAPP_PAGE(PageId::Entry, EntryPage);

}  // namespace gapp
