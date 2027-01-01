#include "feature_flags.h"
#if RC_FEAT_ENTRIES

#include "screens/entry.h"

#include <algorithm>
#include <cctype>

#include "app/app_state.h"
#include "app/ui_task.h"
#include "feed/compose.h"
#include "feed/feed_source.h"
#include "lvui/views/view_util.h"
#include "screens/lv_draw.h"
#if RC_FEAT_COMPOSER
#include "screens/composer.h"
#endif
#include "screens/people_nav.h"
#include "store/locked_feed.h"
#include "store/locked_people.h"
#include "ui/feed_layout.h"

namespace rc {

namespace {

constexpr int64_t kAgeRefreshMs = 60000;  // re-lay so "3m" keeps up
constexpr size_t kReasonMaxChars = 500;
// Pages of a block past the first are tagged "<id>\x1f<n>" so the log can
// step through a long body or reply a screen at a time.
constexpr char kPageSep = '\x1f';

// The entry or reply id behind a (possibly paged) log id.
std::string baseId(const std::string& id) {
  size_t p = id.find(kPageSep);
  return p == std::string::npos ? id : id.substr(0, p);
}

bool compact() { return app().cfg.textSize == TextSize::Compact; }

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
  return isSelf(r.author) && !r.deleted && !r.truncated &&
         r.body.find('\n') == std::string::npos && r.body.size() <= InputLine::kMaxBytes &&
         editWindowOpen(r.createdMs, nowEpochMs());
}

std::string entryUrl(const Entry& e) {
  return "https://cyberspace.online/" + e.author + "/" + e.slug;
}

}  // namespace

void EntryScreen::enter(const std::string& arg) {
  spell_.hide();
  std::string parts[3];
  size_t start = 0;
  for (int i = 0; i < 3; ++i) {
    size_t nl = i < 2 ? arg.find('\n', start) : std::string::npos;
    parts[i] = arg.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
    if (nl == std::string::npos) break;
    start = nl + 1;
  }
  postId_ = parts[0];
  noticeId_ = parts[1];
  wantReply_ = parts[2];
  input_.clear();
  open();
}

// leave closed the entry: open it again, keeping a reply being typed.
void EntryScreen::resume() { open(); }

void EntryScreen::open() {
  repliesArrived_ = false;
  log_.setLines({});
  log_.follow();
  view_ = View::None;
  reasonMode_ = false;
  loaded_ = hidden_ = revealed_ = sending_ = moreAsked_ = closed_ = false;
  title_.clear();
  authors_.clear();
  dirty_ = true;
  feedSource().command(Command{CmdType::OpenEntry, postId_, noticeId_});
}

void EntryScreen::leave() {
  stopEditing();
  view_ = View::None;
  box_.close();
  reasonMode_ = false;
  sending_ = false;
  log_.setLines({});
  authors_.clear();
  lockedFeed().with([](FeedState& s) { s.store.closeEntry(); });
}

// Back to the reply that was being typed before Edit.
void EntryScreen::stopEditing() {
  if (editReplyId_.empty()) return;
  editReplyId_.clear();
  input_.setText(editSavedInput_);
  editSavedInput_.clear();
}

bool EntryScreen::hasOverlay() const {
  return view_ != View::None || reasonMode_ || !log_.following();
}

void EntryScreen::closeOverlays() {
  view_ = View::None;
  box_.close();
  if (reasonMode_) {
    reasonMode_ = false;
    input_.setText(savedInput_);
  }
  log_.follow();
}

void EntryScreen::leaveToList() {
  if (router::backToOrigin()) return;
  const router::Place base = router::lastBase();
  if (base.id == router::Id::Guild || base.id == router::Id::UserPosts ||
      base.id == router::Id::Topic || base.id == router::Id::Jukebox ||
      base.id == router::Id::Following || base.id == router::Id::Friends ||
      base.id == router::Id::Interests || base.id == router::Id::Discussions ||
      base.id == router::Id::UserReplies || base.id == router::Id::Profile)
    router::go(base.id, base.arg);
  else router::go(router::Id::FeedList);
}

std::string EntryScreen::selectedReply() const {
  std::string id = baseId(log_.selectedId());
  return id == postId_ ? std::string() : id;
}

// ---- keys ----

void EntryScreen::onKey(const KeyEvent& k) {
  if (view_ == View::Menu) return menuKey(k);
  if (view_ == View::Link) {
    if (k.action == Action::Back || k.action == Action::Select || k.action == Action::Left)
      view_ = View::None;
    return;
  }
  if (reasonMode_) return reasonKey(k);
  typingKey(k);
}

void EntryScreen::typingKey(const KeyEvent& k) {
  if (spell_.key(k, input_)) return;
  switch (k.action) {
    case Action::Char:
      if (sending_ || repliesOff()) break;
      input_.insert(k.ch);
#if RC_FEAT_SPELL
      spell_.typed(input_, spell::english(), app().cfg.spellCheck);
#endif
      break;
    case Action::Backspace:
      if (!sending_) input_.backspace();
      break;
    case Action::ClearLine:
      if (!sending_) input_.clear();
      break;
    case Action::Up:
      log_.up();
      break;
    case Action::Down:
      down();
      break;
    case Action::Left:
      input_.left();
      break;
    case Action::Right:
      input_.right();
      break;
    case Action::Activate:
      if (k.target == uint8_t(ListId::Log) && log_.selectMessage(k.index)) onKey(KeyEvent{k.then});
      break;
    case Action::Focus:
      input_.setCursor(k.index);
      break;
    case Action::Select:
      select();
      break;
    // Tab opens the same menu as Options: on a keyboard-only deck it is the
    // only key that can reach Reply without emptying the input line.
    case Action::Palette:
    case Action::Options:
      openEntryMenu();
      break;
    case Action::Back:
      if (!editReplyId_.empty()) {
        if (!sending_) stopEditing();
      } else if (!log_.following()) {
        log_.follow();
      } else {
        leaveToList();
      }
      break;
    default:
      break;
  }
}

// Steps to newer blocks; at the end, asks for the next page of replies.
void EntryScreen::down() {
  if (!log_.following()) {
    log_.down();
    return;
  }
  if (!loaded_ || moreAsked_) return;
  bool end = lockedFeed().with([](FeedState& s) { return s.store.repliesEnd(); });
  if (end) return;
  moreAsked_ = true;
  feedSource().command(Command{CmdType::MoreReplies});
}

void EntryScreen::select() {
  if (!loaded_) return;
  if (!editReplyId_.empty()) {
    sendEdit();
    return;
  }
  if (!input_.text().empty()) {
    send();
    return;
  }
  if (sending_) return;
  std::string reply = selectedReply();
  if (!reply.empty()) {
    openReplyMenu(reply);
  } else if (hidden_ && !revealed_) {
    revealed_ = true;
    dirty_ = true;
  } else {
    openEntryMenu();
  }
}

void EntryScreen::send() {
  if (sending_) {
    ui::banner("Still sending\u2026", true);
    return;
  }
  std::string body = input_.utf8();
  std::string err = validateReply(body);
  if (!err.empty()) {
    ui::banner(err, true);
    return;
  }
  if (app().conn == 0) {
    ui::banner("Offline: not sent", true);
    return;
  }
  sending_ = true;
  feedSource().command(
      Command{CmdType::PostReply, replyJson(postId_, body, selectedReply())});
}

void EntryScreen::sendEdit() {
  if (sending_) {
    ui::banner("Still sending\u2026", true);
    return;
  }
  std::string body = input_.utf8();
  std::string err = validateReply(body);
  if (!err.empty()) {
    ui::banner(err, true);
    return;
  }
  if (app().conn == 0) {
    ui::banner("Offline: not saved", true);
    return;
  }
  sending_ = true;
  feedSource().command(Command{CmdType::EditReply, editReplyId_, body});
}

void EntryScreen::reasonKey(const KeyEvent& k) {
  switch (k.action) {
    case Action::Char:
      if (input_.text().size() < kReasonMaxChars) input_.insert(k.ch);
      break;
    case Action::Backspace:
      input_.backspace();
      break;
    case Action::ClearLine:
      input_.clear();
      break;
    case Action::Left:
      input_.left();
      break;
    case Action::Right:
      input_.right();
      break;
    case Action::Focus:
      input_.setCursor(k.index);
      break;
    case Action::Select: {
      std::string reason = input_.utf8();
      reasonMode_ = false;
      input_.setText(savedInput_);
      feedSource().command(
          Command{targetReply_ ? CmdType::FlagReply : CmdType::FlagEntry, target_, reason});
      break;
    }
    case Action::Back:
      reasonMode_ = false;
      input_.setText(savedInput_);
      break;
    default:
      break;
  }
}

// ---- menus ----

void EntryScreen::openMenu(Menu m, std::u32string title, std::vector<ListItem> items) {
  menu_ = m;
  // Every entry menu acts on the entry or a reply: buttons on touch-only boards.
  box_.openButtons(std::move(title), std::move(items));
  view_ = View::Menu;
}

void EntryScreen::openEntryMenu() {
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
    e.deleted = p->deleted;
    e.repliesDisabled = p->repliesDisabled;
    editable = entryEditable(*p);
    hasEvent = p->hasEvent;
    marked = !s.store.bookmarkIdFor(postId_).empty();
    watching = s.store.watching();
    if (p->hasEvent) attendance = s.store.attendance();
  });
  if (!found) return;
  target_ = postId_;
  targetReply_ = false;
  url_ = entryUrl(e);
  author_ = e.author;
  std::vector<ListItem> items;
  menuKeys_.clear();
  auto add = [&](const char32_t* label, const char* key, ItemTone tone = ItemTone::Normal) {
    items.push_back(ListItem{label, U"", tone});
    menuKeys_.push_back(key);
  };
  if (!e.deleted && !e.repliesDisabled) add(U"Reply", "reply");
  if (editable) add(U"Edit", "edit");
#if RC_FEAT_COMPOSER
  if (editable) add(hasEvent ? U"Edit event\u2026" : U"Add event\u2026", "event");
  if (editable && hasEvent) add(U"Remove event\u2026", "unevent");
#endif
  add(marked ? U"Unbookmark" : U"Bookmark", marked ? "unbookmark" : "bookmark");
  add(watching ? U"Unwatch" : U"Watch", watching ? "unwatch" : "watch");
  if (attendance.known) {
    if (attendance.attending) add(U"Stop attending", "unattend");
    else if (attendance.open && !e.deleted) add(U"Attend", "attend");
    items.push_back(ListItem{U"Attendees (" + utf8ToU32(std::to_string(attendance.count)) + U")", U""});
    menuKeys_.push_back("attendees");
  }
#if RC_FEAT_PEOPLE
  if (isSelf(e.author) && !e.deleted && e.guildSlug.empty()) {
    const bool pinned = lockedPeople().with([&](PeopleState& s) { return s.pinned == postId_; });
    add(pinned ? U"Unpin from profile" : U"Pin to profile", pinned ? "unpin" : "pin");
  }
#endif
  add(U"Show link", "link");
  song_ = e.deleted || (hidden_ && !revealed_) ? std::string() : e.song.src;
  if (!song_.empty()) add(U"Show song link", "song");
  if (RC_FEAT_PEOPLE && !e.author.empty()) add(U"Author's profile", "author");
  if (!e.deleted) {
    if (isSelf(e.author)) add(U"Delete\u2026", "delete", ItemTone::Error);
    else add(U"Report\u2026", "report", ItemTone::Error);
  }
  const std::u32string sizeItem = ui::textSizeItem();
  add(sizeItem.c_str(), "size");
  openMenu(Menu::Entry, U"entry", std::move(items));
}

void EntryScreen::openReplyMenu(const std::string& replyId) {
  std::string author, link;
  bool found = false, deleted = false, marked = false, editable = false;
  lockedFeed().with([&](FeedState& s) {
    const Entry* p = s.store.entry();
    if (!p || p->id != postId_) return;
    for (const auto& r : s.store.replies()) {
      if (r.id != replyId) continue;
      found = true;
      author = r.author;
      deleted = r.deleted;
      editable = replyEditable(r);
      link = entryUrl(*p) + "#" + r.id;
      marked = !s.store.bookmarkIdFor(r.id).empty();
      break;
    }
  });
  if (!found) return;
  target_ = replyId;
  targetReply_ = true;
  url_ = link;
  author_ = author;
  std::vector<ListItem> items;
  menuKeys_.clear();
  auto add = [&](const char32_t* label, const char* key, ItemTone tone = ItemTone::Normal) {
    items.push_back(ListItem{label, U"", tone});
    menuKeys_.push_back(key);
  };
  if (!deleted && !closed_) add(U"Reply", "reply");
  if (editable && editReplyId_.empty()) add(U"Edit", "edit");
  add(marked ? U"Unbookmark" : U"Bookmark", marked ? "unbookmark" : "bookmark");
  add(U"Show link", "link");
  if (RC_FEAT_PEOPLE && !author.empty()) add(U"Author's profile", "author");
  if (!deleted) {
    if (isSelf(author)) add(U"Delete\u2026", "delete", ItemTone::Error);
    else add(U"Report\u2026", "report", ItemTone::Error);
  }
  openMenu(Menu::Reply, utf8ToU32(author.empty() ? std::string("reply") : author),
           std::move(items));
}

// Edit from a menu: the entry in the Composer, a reply in the input line.
// event: straight to the entry's event form; removeEvent: the Composer with
// the event taken off.
void EntryScreen::editTarget(bool event, bool removeEvent) {
  if (!targetReply_) {
#if RC_FEAT_COMPOSER
    EntryDraft d;
    std::string guild;
    bool ok = lockedFeed().with([&](FeedState& s) {
      const Entry* p = s.store.entry();
      if (!p || p->id != postId_ || !entryEditable(*p)) return false;
      d = draftFromEntry(*p);
      guild = p->guildSlug;
      return true;
    });
    if (!ok) return;
    if (event || removeEvent) composerEditEntryEvent(postId_, guild, d, removeEvent);
    else composerEditEntry(postId_, guild, d);
#endif
    return;
  }
  if (sending_ || !editReplyId_.empty()) return;
  std::string body;
  bool ok = lockedFeed().with([&](FeedState& s) {
    for (const auto& r : s.store.replies()) {
      if (r.id != target_) continue;
      if (!replyEditable(r)) return false;
      body = r.body;
      return true;
    }
    return false;
  });
  if (!ok) return;
  editSavedInput_ = input_.text();
  input_.setText(utf8ToU32(body));
  editReplyId_ = target_;
  ui::showKeyboard();
}

void EntryScreen::menuKey(const KeyEvent& k) {
  switch (box_.key(k)) {
    case Overlay::Result::Picked:
      pickMenu();
      break;
    case Overlay::Result::Closed:
      view_ = View::None;
      break;
    case Overlay::Result::None:
      break;
  }
}

void EntryScreen::pickMenu() {
  int i = box_.selected();
  if (i < 0 || i >= int(menuKeys_.size())) return;
  const std::string key = menuKeys_[i];
  view_ = View::None;
  switch (menu_) {
    case Menu::Entry:
    case Menu::Reply:
      if (key == "reply") {
        // The selection stays, so the next send answers this reply (or the entry).
        if (menu_ == Menu::Entry) log_.follow();
        ui::showKeyboard();
      } else if (key == "edit" || key == "event" || key == "unevent") {
        editTarget(key == "event", key == "unevent");
        return;
      } else if (key == "bookmark") {
        feedSource().command(
            Command{CmdType::Bookmark, postId_, targetReply_ ? target_ : std::string()});
      } else if (key == "unbookmark") {
        feedSource().command(Command{CmdType::Unbookmark, target_});
      } else if (key == "watch" || key == "unwatch") {
        feedSource().command(Command{key == "watch" ? CmdType::Watch : CmdType::Unwatch, postId_});
      } else if (key == "attend" || key == "unattend") {
        feedSource().command(Command{key == "attend" ? CmdType::Attend : CmdType::Unattend, postId_});
      } else if (key == "attendees") {
        attendeesAsked_ = true;
        attendeesRow_ = 0;
        feedSource().command(Command{CmdType::OpenAttendees, postId_});
#if RC_FEAT_PEOPLE
      } else if (key == "pin" || key == "unpin") {
        feedSource().command(Command{CmdType::PinEntry, key == "pin" ? postId_ : std::string(), app().user});
      } else if (key == "author") {
        people::openProfile(author_);
        return;
#endif
      } else if (key == "song") {
        link_.open(song_);
        view_ = View::Link;
      } else if (key == "link") {
        link_.open(url_);
        view_ = View::Link;
      } else if (key == "report") {
        menuKeys_ = {"cancel", "report"};
        openMenu(Menu::ConfirmReport, targetReply_ ? U"report this reply?" : U"report this entry?",
                 {ListItem{U"Cancel", U""}, ListItem{U"Report\u2026", U"", ItemTone::Error}});
      } else if (key == "delete") {
        menuKeys_ = {"cancel", "delete"};
        openMenu(Menu::ConfirmDelete, targetReply_ ? U"delete this reply?" : U"delete this entry?",
                 {ListItem{U"Cancel", U""}, ListItem{U"Delete", U"", ItemTone::Error}});
      } else if (key == "size") {
        ui::cycleTextSize();
      }
      break;
    case Menu::Attendees:
      if (key == "more") {
        attendeesAsked_ = true;
        attendeesRow_ = i;
        Command c{CmdType::OpenAttendees, postId_};
        c.n = 1;
        feedSource().command(c);
#if RC_FEAT_PEOPLE
      } else if (!key.empty()) {
        people::openProfile(key);
        return;
#endif
      }
      break;
    case Menu::ConfirmDelete:
      if (key == "delete")
        feedSource().command(
            Command{targetReply_ ? CmdType::DeleteReply : CmdType::DeleteEntry, target_});
      break;
    case Menu::ConfirmReport:
      if (key == "report") {
        savedInput_ = input_.text();
        input_.clear();
        reasonMode_ = true;
      }
      break;
  }
}

void EntryScreen::openAttendees(int selected) {
  std::vector<ListItem> items;
  int count = 0;
  menuKeys_.clear();
  lockedFeed().with([&](FeedState& s) {
    count = s.store.attendance().count;
    for (const auto& name : s.store.attendees()) {
      items.push_back(ListItem{U"@" + utf8ToU32(name), U""});
      menuKeys_.push_back(name);
    }
    if (!s.store.attendeesCursor().empty()) {
      items.push_back(ListItem{U"More\u2026", U""});
      menuKeys_.push_back("more");
    }
  });
  if (items.empty()) {
    ui::banner("Nobody going yet", false);
    return;
  }
  count = std::max(count, int(menuKeys_.size()) - (menuKeys_.back() == "more" ? 1 : 0));
  menu_ = Menu::Attendees;
  box_.open(utf8ToU32(std::to_string(count) + " going"), std::move(items),
            std::min(selected, int(menuKeys_.size()) - 1));
  view_ = View::Menu;
}

// ---- events ----

void EntryScreen::onEvent(const Event& e) {
  switch (e.type) {
    case EvtType::EntryUpdated:
      // Gone or failed to load: back to the list (leave() closes the entry).
      if (!e.ok) leaveToList();
      else dirty_ = true;
      break;
    case EvtType::AttendeesUpdated:
      if (!attendeesAsked_) break;
      attendeesAsked_ = false;
      // Still on the entry with nothing else open.
      if (e.ok && view_ == View::None && !reasonMode_) openAttendees(attendeesRow_);
      break;
    case EvtType::RepliesLoaded:
      moreAsked_ = false;
      repliesArrived_ = true;
      dirty_ = true;
      break;
    case EvtType::EntryEdited:
      if (e.ok && e.text == postId_) open();  // saved after the Composer was left
      break;
    case EvtType::FeedWriteDone:
      dirty_ = true;
      if (!sending_) break;
      sending_ = false;
      if (!editReplyId_.empty()) {
        if (e.ok) {
          stopEditing();
          ui::banner("Reply saved", false);
        } else {  // the text stays, to save again by hand
          ui::banner(e.text.empty() ? std::string("Not saved") : e.text, true);
        }
        break;
      }
      if (e.ok) {
        input_.clear();
        log_.follow();
      } else {
        // The text stays so it can be sent again by hand.
        ui::banner(e.text.empty() ? std::string("Not sent") : e.text, true);
      }
      break;
    default:
      break;
  }
}

// ---- drawing ----

void EntryScreen::rebuild(int cols, int logRows, const Theme& t) {
  const int page = std::max(1, logRows - 1);  // one line of the last page stays in view
  std::vector<DisplayLine> lines;
  std::map<std::string, std::string> authors;
  bool present = false;
  // Lay out under the lock: copying a long entry and its replies would cost
  // more memory than the layout takes time.
  lockedFeed().with([&](FeedState& s) {
    const Entry* e = s.store.entry();
    if (!e || e->id != postId_) return;
    present = true;
    hidden_ = !e->deleted && (!e->contentWarning.empty() || e->nsfw);
    closed_ = e->repliesDisabled;
    title_ = utf8ToU32(e->title.empty() ? "@" + e->author : e->title);
    EntryLayoutOptions o;
    o.cols = cols;
    o.size = app().cfg.textSize;
    o.nowMs = nowEpochMs();
    o.self = app().user;
    o.revealed = revealed_;
    o.theme = &t;
    o.style = app().cfg.chatStyle;
    o.attendance = &s.store.attendance();
    lines = layoutEntry(*e, s.store.replies(), o);
    for (const auto& r : s.store.replies()) authors[r.id] = r.author;
  });
  // A block's lines are consecutive; count them per block.
  std::string block;
  int n = 0;
  for (auto& l : lines) {
    if (l.divider) continue;
    if (l.messageId != block) {
      block = l.messageId;
      n = 0;
    }
    int p = n++ / page;
    if (p > 0) l.messageId = block + kPageSep + std::to_string(p);
  }
  // The entry opens at its top: the header and the first page of the body.
  if (present && !loaded_) {
    log_.setLines(std::move(lines));
    selectBlock(postId_);
  } else {
    log_.setLines(std::move(lines));
  }
  loaded_ = present;
  authors_ = std::move(authors);

  // A bookmarked reply: select it if the first page brought it.
  if (!wantReply_.empty() && repliesArrived_) {
    if (authors_.count(wantReply_)) selectBlock(wantReply_);
    wantReply_.clear();
  }
}

// LogView only steps, so walk up from the end to the block (its first page:
// the untagged id).
void EntryScreen::selectBlock(const std::string& id) {
  log_.follow();
  while (log_.selectedId() != id) {
    std::string before = log_.selectedId();
    log_.up();
    if (log_.selectedId() == before) break;
  }
  if (log_.selectedId() != id) log_.follow();
}

void EntryScreen::refresh(int logCols, int logRows, const Theme& t, int64_t nowMs, bool sameTheme) {
  if (dirty_ || logCols != cols_ || logRows != logRows_ || app().cfg.textSize != size_ ||
      app().cfg.chatStyle != style_ || !sameTheme || nowMs - builtAt_ >= kAgeRefreshMs) {
    rebuild(logCols, logRows, t);
    dirty_ = false;
    cols_ = logCols;
    logRows_ = logRows;
    size_ = app().cfg.textSize;
    style_ = app().cfg.chatStyle;
    theme_ = &t;
    builtAt_ = nowMs;
  }
}

std::string EntryScreen::replyLine(const std::string& reply) const {
  auto it = authors_.find(reply);
  return "\u21b3 @" + (it == authors_.end() ? std::string("?") : it->second);
}

void EntryScreen::hints(const std::string& reply, bool offline, const char32_t*& hint,
                        const char32_t*& touch) const {
  if (spell_.visible()) {
    hint = U"\u2190\u2192 spelling  \u25CF keep";
    touch = U"tap a spelling, or keep typing";
  } else if (reasonMode_) {
    hint = U"type a reason (optional)  \u25CF report  back: cancel";
    touch = U"type a reason (optional)  enter: report";
  } else if (view_ == View::Menu) {
    hint = U"\u2191\u2193 pick  \u25CF choose  back: close";
    touch = U"tap: choose  outside: close";
  } else if (sending_) {
    hint = touch = editReplyId_.empty() ? U"sending\u2026" : U"saving\u2026";
  } else if (!editReplyId_.empty()) {
    hint = U"editing reply  \u25CF save  back: cancel";
    touch = U"editing reply  enter: save  \u2039 cancel";
  } else if (moreAsked_) {
    hint = touch = U"loading replies\u2026";
  } else if (offline) {
    hint = touch = U"offline: reading only";
  } else if (!reply.empty() && !closed_) {
    hint = U"type to answer  \u25CF reply menu  back: unselect";
    touch = U"type to answer  \u2039 unselect";
  } else if (hidden_ && !revealed_) {
    hint = U"\u25CF reveal  \u2191\u2193 scroll";
    touch = U"tap to reveal  tap a reply for actions";
  } else if (closed_) {
    hint = U"replies are off  \u25CF menu  \u2191\u2193 scroll";
    touch = U"replies are off  tap a reply for actions";
  } else if (!log_.following()) {
    hint = U"\u25CF send / menu  \u2191\u2193 scroll  back: unselect";
    touch = U"tap the line to type  tap a reply for actions";
  } else {
    hint = U"\u25CF send / menu  \u2191\u2193 scroll  back: feed";
    touch = U"tap the line to type  tap a reply for actions";
  }
}

// ---- LVGL ----

void EntryScreen::build(lv_obj_t* root) {
  v_.make(root);
  v_->root_ = root;
  v_->text_.create(root);
  v_->body_ = lvui::plainBox(root);
  v_->logView_.create(v_->body_);
  v_->navView_.create(v_->body_);
  v_->qrView_.create(root);
  v_->spellView_.create(root);
  v_->inputView_.create(root);
  v_->hint_.create(root);
  v_->status_.create(root);
  v_->menuView_.create(root);
  themeSerial_ = ~0u;
  sync(nowMs_);
}

void EntryScreen::update(int64_t nowMs) {
  nowMs_ = nowMs;
  // The entry and its replies change with EntryUpdated, RepliesLoaded and
  // FeedWriteDone, which ui::inputSeq() counts; the ages show with the
  // once-a-second refresh.
  if (v_->gate_.due(v_->root_, nowMs,
                {int64_t(app().conn), int64_t(view_), int64_t(reasonMode_) | int64_t(!editReplyId_.empty()) << 1,
                 int64_t(sending_),
                 int64_t(log_.following())}))
    sync(nowMs);
}

void EntryScreen::sync(int64_t nowMs) {
  const Theme& t = lvui::currentTheme();
  const bool small = compact();
  const int cols = v_->text_.cols(), rows = v_->text_.rows();
  const int inputRow = small ? rows - 2 : rows - 1;
  const int logRows = inputRow - 1;
  const int nav = sideNavWidth(v_->text_);
  const int logCols = cols - nav - LogView::kBarCols;
  // The lines bake the theme's colours: lvui's theme is one object, so its
  // serial tells a change.
  const bool sameTheme = &t == theme_ && lvui::themeSerial() == themeSerial_;
  themeSerial_ = lvui::themeSerial();
  refresh(logCols, logRows, t, nowMs, sameTheme);

  syncStatus(v_->status_, title_.empty() ? std::u32string(U"entry") : title_, -1, true);
  const bool typing = view_ != View::Link;
  lvui::setHidden(v_->inputView_.obj(), !typing);
  if (typing) lvui::setHidden(v_->qrView_.obj(), true);
  v_->text_.begin();
  if (!typing) {
    lvui::setHidden(v_->body_, true);
    lvui::setHidden(v_->spellView_.obj(), true);
    lvui::setHidden(v_->hint_.obj(), false);
    link_.sync(v_->text_, v_->qrView_, v_->hint_);
    v_->text_.end();
    v_->menuView_.sync(box_);
    return;
  }

  int logBottom = inputRow;
  std::string reply = selectedReply();
  if (!reply.empty()) {
    // The reply the input line answers.
    --logBottom;
    v_->text_.line(1, logBottom, replyLine(reply), t.dim);
  }
#if RC_FEAT_SPELL
  if (spell_.visible() && view_ == View::None && !reasonMode_) {
    --logBottom;
    placeCells(v_->spellView_.obj(), 0, logBottom, cols, logBottom + 1);
    v_->spellView_.sync(spell_);
  } else {
    lvui::setHidden(v_->spellView_.obj(), true);
  }
#else
  lvui::setHidden(v_->spellView_.obj(), true);
#endif
  const bool offline = app().conn == 0;
  if (!loaded_) v_->text_.line(1, 2, offline ? "offline" : "loading\u2026", t.dim);
  v_->text_.end();
  lvui::setHidden(v_->body_, !loaded_);
  if (loaded_) {
    placeCells(v_->body_, 0, 1, cols, logBottom);
    placeCells(v_->logView_.obj(), 0, 0, cols - nav, logBottom - 1);
    v_->logView_.sync(log_);
    v_->navView_.sync(nav, 0, logBottom - 1, cols);
  }

  const lvui::Cell c = v_->text_.cell();
  v_->menuView_.setPlace(OverlayPlace::BottomRight, logBottom * c.h, nav * c.w, c.h);
  v_->menuView_.sync(box_);

  input_.setDisabled(offline || view_ != View::None || sending_ || !loaded_ || repliesOff());
  input_.setEmojiButton(RC_FEAT_EMOJI != 0);
  placeCells(v_->inputView_.obj(), 0, inputRow, cols, inputRow + 1);
  v_->inputView_.sync(input_, reasonMode_ ? U"reason> " : U"> ");

  lvui::setHidden(v_->hint_.obj(), !small);
  if (small) {
    const char32_t* hint;
    const char32_t* touch;
    hints(reply, offline, hint, touch);
    syncHint(v_->hint_, hint, touch);
  }
}

}  // namespace rc

#endif  // RC_FEAT_ENTRIES
