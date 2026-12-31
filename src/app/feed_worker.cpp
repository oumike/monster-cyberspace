#include "feature_flags.h"
#if RC_FEAT_ENTRIES

#if !RC_FAKE_API

#include "app/feed_worker.h"

#include <esp_timer.h>

#include <algorithm>
#include <cstdlib>

#include "app/queues.h"
#include "feed/compose.h"
#include "feed/markdown_text.h"
#include "store/locked_feed.h"
#if RC_FEAT_NOTES
#include "store/locked_notes.h"
#endif
#if RC_FEAT_PROGRAMS
#include "store/locked_programs.h"
#endif
#if RC_FEAT_SEARCH
#include "store/locked_search.h"
#endif
#include "ui/guild_layout.h"

namespace rc {

namespace {

constexpr int64_t kRefreshMs = 120000;
constexpr int kFeedLimit = 10, kReplyLimit = 20, kBookmarkMapLimit = 50, kBookmarkMapPages = 4,
              kFeedFollowPages = 3;
constexpr int kSideLimit = 10, kAttendeesLimit = 20;
#if RC_LOW_MEM
constexpr size_t kMaxTopics = 60;
#else
constexpr size_t kMaxTopics = 200;
#endif
constexpr size_t kPreviewCodePoints = 80;
constexpr size_t kMaxSeen = 200, kMaxNotices = 50;

int64_t mono() { return esp_timer_get_time() / 1000; }

void post(EvtType t, const std::string& text = "", int code = 0, bool ok = true) {
  postEvent(Event{t, text, code, ok});
}

void banner(const std::string& text, bool ok = false) { post(EvtType::Banner, text, 0, ok); }

// An edit's 403: not a supporter, past the window, or not yours.
std::string editErrorText(const ApiError& e) {
  if (e.http == 403) return "Can't edit: supporters only, within 5 minutes";
  if (e.http == 404) return "Gone";
  if (e.code == "LOCAL_RATE_LIMIT") return e.message;
  if (e.http == 429) return "Slow down";
  return e.message;
}

std::string errorText(const ApiError& e, bool deleteOrFlag) {
  if (deleteOrFlag && e.http == 403) return "Not allowed";
  if (e.code == "LOCAL_RATE_LIMIT") return e.message;  // "Slow down: try in Ns"
  if (e.http == 429) return "Slow down";
  return e.message;
}

// A failed read. TOO_LARGE already showed its banner in fetchList().
void fail(const ApiError& e) {
  if (e.code != "TOO_LARGE") banner(errorText(e, false));
}

// Every list fetch goes through here: on TOO_LARGE it asks again with a
// smaller page (10 → 5 → 2) and gives up at 0. Each attempt is a read.
template <class F>
ApiError fetchList(int limit, F fetch) {
  for (;;) {
    ApiError e = fetch(limit);
    if (e.code != "TOO_LARGE") return e;
    limit = nextSmallerLimit(limit);
    if (limit <= 0) {
      banner("Too large to load");
      return e;
    }
  }
}

}  // namespace

FeedWorker::FeedWorker(CsApi& api) : api_(api) {}

bool FeedWorker::isFeedCommand(CmdType t) {
  switch (t) {
    case CmdType::OpenFeed:
    case CmdType::CloseFeed:
    case CmdType::FeedMore:
    case CmdType::FeedRefresh:
    case CmdType::OpenEntry:
    case CmdType::MoreReplies:
    case CmdType::PostEntry:
    case CmdType::PostReply:
    case CmdType::DeleteEntry:
    case CmdType::DeleteReply:
    case CmdType::EditEntry:
    case CmdType::EditReply:
    case CmdType::FlagEntry:
    case CmdType::FlagReply:
    case CmdType::Bookmark:
    case CmdType::Unbookmark:
    case CmdType::Watch:
    case CmdType::Unwatch:
    case CmdType::OpenWatched:
    case CmdType::Attend:
    case CmdType::Unattend:
    case CmdType::OpenAttendees:
    case CmdType::OpenBookmarks:
    case CmdType::OpenTopics:
    case CmdType::OpenGenres:
    case CmdType::OpenTopic:
    case CmdType::OpenJukebox:
    case CmdType::OpenFeedTab:
    case CmdType::OpenGuilds:
    case CmdType::OpenGuild:
    case CmdType::GuildThreadsMore:
    case CmdType::CloseGuild:
    case CmdType::OpenMembers:
    case CmdType::PostGuildThread:
    case CmdType::JoinGuild:
    case CmdType::LeaveGuild:
    case CmdType::PromoteGuild:
    case CmdType::MarkNoticeRead:
#if RC_FEAT_NOTES
    case CmdType::OpenNotes:
    case CmdType::OpenNote:
    case CmdType::OpenNoteHistory:
    case CmdType::SaveNote:
    case CmdType::DeleteNote:
    case CmdType::CloseNotes:
#endif
#if RC_FEAT_PROGRAMS
    case CmdType::OpenPrograms:
    case CmdType::MorePrograms:
    case CmdType::OpenProgram:
    case CmdType::ClosePrograms:
#endif
#if RC_FEAT_SEARCH
    case CmdType::Search:
    case CmdType::SearchMore:
    case CmdType::CloseSearch:
#endif
      return true;
    default:
      return false;
  }
}

void FeedWorker::handle(const Command& c) {
  switch (c.type) {
    case CmdType::OpenFeed: openFeed(); break;
    case CmdType::CloseFeed: feedOpen_ = false; break;
    case CmdType::FeedMore: more(); break;
    case CmdType::FeedRefresh:
      nextRefresh_ = mono() + kRefreshMs;
      refreshFirst(true, true);
      break;
    case CmdType::OpenEntry: openEntry(c); break;
    case CmdType::MarkNoticeRead: markNoticeRead(c.a); break;
    case CmdType::MoreReplies: moreReplies(); break;
    case CmdType::PostEntry: postEntry(c); break;
    case CmdType::PostReply: postReply(c); break;
    case CmdType::DeleteEntry: remove(c, false); break;
    case CmdType::DeleteReply: remove(c, true); break;
    case CmdType::EditEntry: editEntry(c); break;
    case CmdType::EditReply: editReply(c); break;
    case CmdType::FlagEntry: flag(c, false); break;
    case CmdType::FlagReply: flag(c, true); break;
    case CmdType::Bookmark: bookmark(c); break;
    case CmdType::Unbookmark: unbookmark(c); break;
    case CmdType::Watch: watch(c, true); break;
    case CmdType::Unwatch: watch(c, false); break;
    case CmdType::OpenWatched: openWatched(c.n == 1); break;
    case CmdType::Attend: attend(c, true); break;
    case CmdType::Unattend: attend(c, false); break;
    case CmdType::OpenAttendees: openAttendees(c.a, c.n == 1); break;
    case CmdType::OpenBookmarks: openBookmarks(c.n == 1); break;
    case CmdType::OpenTopics: openTopics(); break;
    case CmdType::OpenGenres: openGenres(); break;
    case CmdType::OpenTopic: openTopic(c.a, c.n == 1); break;
    case CmdType::OpenJukebox: openJukebox(c.a, c.n == 1); break;
    case CmdType::OpenFeedTab: openFeedTab(FeedTab(c.n), c.a == "more"); break;
    case CmdType::OpenGuilds: openGuilds(c.n == 1); break;
    case CmdType::OpenGuild: openGuild(c.a); break;
    case CmdType::GuildThreadsMore: guildThreadsMore(c.a); break;
    case CmdType::CloseGuild:
      lockedFeed().with([](FeedState& s) { s.guilds.closeGuild(); });
      break;
    case CmdType::OpenMembers: openMembers(c.a, c.n == 1); break;
    case CmdType::PostGuildThread: postGuildThread(c); break;
    case CmdType::JoinGuild:
    case CmdType::LeaveGuild:
    case CmdType::PromoteGuild: guildMembership(c); break;
#if RC_FEAT_NOTES
    case CmdType::OpenNotes: openNotes(c.n == 1); break;
    case CmdType::OpenNote: openNote(c.a, int(c.n)); break;
    case CmdType::OpenNoteHistory: openNoteHistory(c.a, c.n == 1); break;
    case CmdType::SaveNote: saveNote(c); break;
    case CmdType::DeleteNote: deleteNote(c.a); break;
    case CmdType::CloseNotes: clearNotes(); break;
#endif
#if RC_FEAT_PROGRAMS
    case CmdType::OpenPrograms: openPrograms(false); break;
    case CmdType::MorePrograms: openPrograms(true); break;
    case CmdType::OpenProgram: openProgram(c.a, int(c.n)); break;
    case CmdType::ClosePrograms: clearPrograms(); break;
#endif
#if RC_FEAT_SEARCH
    case CmdType::Search: search(c.a); break;
    case CmdType::SearchMore: searchMore(c.a, c.n != 0); break;
    case CmdType::CloseSearch: clearSearch(); break;
#endif
    default: break;
  }
}

void FeedWorker::tick(int64_t monoMs, bool screenOn) {
  if (!feedOpen_ || !screenOn || monoMs < nextRefresh_) return;
  nextRefresh_ = monoMs + kRefreshMs;
  refreshFirst(false, false);
}

// FeedList is showing, even if offline: the next tick once online refreshes.
void FeedWorker::markOpen() {
  feedOpen_ = true;
  nextRefresh_ = 0;
}

void FeedWorker::signOut() {
  feedOpen_ = false;
  seen_.clear();
  seenSocial_.clear();
  lockedFeed().with([](FeedState& s) {
    s.store.clear();
    s.guilds.clear();
    s.notices.clear();
    s.topics.clear();
    s.topicsLoaded = false;
    s.genres.clear();
    s.genresLoaded = false;
    s.loading = false;
  });
#if RC_FEAT_NOTES
  clearNotes();
#endif
#if RC_FEAT_PROGRAMS
  clearPrograms();
#endif
#if RC_FEAT_SEARCH
  clearSearch();
#endif
  post(EvtType::FeedUpdated);
}

void FeedWorker::setLoading(bool on) {
  lockedFeed().with([&](FeedState& s) { s.loading = on; });
}

std::string FeedWorker::openPostId() {
  return lockedFeed().with([](FeedState& s) {
    const Entry* e = s.store.entry();
    return e ? e->id : std::string();
  });
}

// ---- feed list ----

void FeedWorker::openFeed() {
  feedOpen_ = true;
  nextRefresh_ = mono() + kRefreshMs;
  refreshFirst(true, false);
  bool loaded = lockedFeed().with([](FeedState& s) { return s.store.bookmarksLoaded(); });
  if (!loaded) loadBookmarkMap();
}

// The timed refresh doesn't report errors (report=false); the palette's also
// reloads the bookmark map.
void FeedWorker::refreshFirst(bool report, bool reloadBookmarks) {
  std::vector<Entry> page;
  std::string next;
  setLoading(true);
  ApiError e = fetchList(kFeedLimit, [&](int limit) {
    page.clear();
    return api_.feed("", limit, page, next);
  });
  setLoading(false);
  if (e.ok()) {
    // An empty first page would wipe a held list (mergeFirstPage replaces it
    // when nothing overlaps), so it is ignored while the list holds entries.
    lockedFeed().with([&](FeedState& s) {
      if (page.empty() && !s.store.feed().empty()) return;
      s.store.mergeFirstPage(std::move(page), next);
    });
    post(EvtType::FeedUpdated);
  } else if (report || e.code == "TOO_LARGE") {
    fail(e);
  }
  if (reloadBookmarks) loadBookmarkMap();
  // The screen may be waiting on the list either way.
  if (!e.ok()) post(EvtType::FeedUpdated);
}

void FeedWorker::more() {
  std::string cursor = lockedFeed().with([](FeedState& s) { return s.store.feedCursor(); });
  if (cursor.empty()) {
    post(EvtType::FeedUpdated);
    return;
  }
  // A page can come back short or empty (guild threads are filtered out) with
  // a cursor still set: follow it a few pages, or nothing new would show.
  setLoading(true);
  for (int i = 0; i < kFeedFollowPages && !cursor.empty(); ++i) {
    std::vector<Entry> page;
    std::string next;
    ApiError e = fetchList(kFeedLimit, [&](int limit) {
      page.clear();
      return api_.feed(cursor, limit, page, next);
    });
    if (!e.ok()) {
      fail(e);
      break;
    }
    bool grew = lockedFeed().with([&](FeedState& s) {
      size_t before = s.store.feed().size();
      s.store.appendPage(std::move(page), next);
      return s.store.feed().size() > before;
    });
    if (grew) break;
    cursor = next;
  }
  setLoading(false);
  post(EvtType::FeedUpdated);
}

void FeedWorker::loadBookmarkMap() {
  std::vector<Bookmark> all;
  std::string cursor;
  for (int i = 0; i < kBookmarkMapPages; ++i) {
    std::vector<Bookmark> page;
    std::string next;
    ApiError e = fetchList(kBookmarkMapLimit, [&](int limit) {
      page.clear();
      return api_.bookmarks(cursor, page, next, limit);
    });
    if (!e.ok()) {
      fail(e);
      return;  // stays unloaded; the next OpenFeed tries again
    }
    all.insert(all.end(), page.begin(), page.end());
    if (next.empty()) break;
    cursor = next;
  }
  lockedFeed().with([&](FeedState& s) { s.store.setBookmarks(all); });
  post(EvtType::FeedUpdated);
}

// ---- entry and replies ----

void FeedWorker::openEntry(const Command& c) {
  if (!c.b.empty()) markNoticeRead(c.b);
  setLoading(true);
  Entry entry;
  ApiError e = api_.entry(c.a, entry);
  if (!e.ok()) {
    setLoading(false);
    banner(e.http == 404 ? "Entry gone" : errorText(e, false));
    post(EvtType::EntryUpdated, "", 0, false);
    return;
  }
  lockedFeed().with([&](FeedState& s) {
    s.store.replaceEntry(entry);  // the feed's and side list's copies, edited since
    s.store.openEntry(std::move(entry));
  });
  post(EvtType::EntryUpdated);

  std::vector<Reply> replies;
  std::string next;
  e = fetchList(kReplyLimit, [&](int limit) {
    replies.clear();
    return api_.replies(c.a, "", limit, replies, next);
  });
  if (e.ok())
    lockedFeed().with([&](FeedState& s) { s.store.appendReplies(std::move(replies), next); });
  else fail(e);
  post(EvtType::RepliesLoaded);

  bool watching = false;
  if (api_.watchStatus(c.a, watching).ok())
    lockedFeed().with([&](FeedState& s) { s.store.setWatching(watching); });
  const bool hasEvent = lockedFeed().with([&](FeedState& s) {
    const Entry* open = s.store.entry();
    return open && open->id == c.a && open->hasEvent;
  });
  Attendance attendance;
  if (hasEvent && api_.attendStatus(c.a, attendance).ok())
    lockedFeed().with([&](FeedState& s) {
      const Entry* open = s.store.entry();
      if (open && open->id == c.a) s.store.setAttendance(attendance);
    });
  setLoading(false);
  post(EvtType::EntryUpdated);
}

// Replies after the held ones: from the cursor, else from the newest held.
void FeedWorker::fetchNewReplies(const std::string& postId) {
  if (postId.empty()) return;
  std::string cursor =
      lockedFeed().with([](FeedState& s) { return s.store.repliesResumeCursor(); });
  std::vector<Reply> replies;
  std::string next;
  ApiError e = fetchList(kReplyLimit, [&](int limit) {
    replies.clear();
    return api_.replies(postId, cursor, limit, replies, next);
  });
  if (e.ok()) {
    lockedFeed().with([&](FeedState& s) {
      const Entry* open = s.store.entry();
      if (open && open->id == postId) s.store.appendReplies(std::move(replies), next);
    });
  } else {
    fail(e);
  }
  post(EvtType::RepliesLoaded);
}

void FeedWorker::moreReplies() { fetchNewReplies(openPostId()); }

// ---- writes (each from a key press, never retried) ----

void FeedWorker::postEntry(const Command& c) {
  std::string postId;
  ApiError e = api_.postEntry(c.a, postId);
  if (!e.ok()) {
    post(EvtType::EntryPosted, errorText(e, false), e.http, false);
    return;
  }
  post(EvtType::EntryPosted, postId);
}

void FeedWorker::postReply(const Command& c) {
  std::string replyId;
  ApiError e = api_.postReply(c.a, replyId);
  if (!e.ok()) {
    post(EvtType::FeedWriteDone, errorText(e, false), e.http, false);
    return;
  }
  post(EvtType::FeedWriteDone);
  fetchNewReplies(openPostId());
}

void FeedWorker::remove(const Command& c, bool reply) {
  ApiError e = reply ? api_.deleteReply(c.a) : api_.deleteEntry(c.a);
  if (!e.ok()) {
    banner(errorText(e, true));
    return;
  }
  lockedFeed().with([&](FeedState& s) { s.store.markDeleted(c.a); });
  if (reply) {
    post(EvtType::RepliesLoaded);
  } else {
    post(EvtType::FeedUpdated);
    post(EvtType::EntryUpdated);
    post(EvtType::SideListUpdated);
  }
}

void FeedWorker::editEntry(const Command& c) {
  ApiError e = api_.editEntry(c.a, c.b);
  if (!e.ok()) {
    post(EvtType::EntryEdited, editErrorText(e), e.http, false);
    return;
  }
  // The Entry screen opens it again, which reads it back and refreshes the
  // lists' copies.
  post(EvtType::EntryEdited, c.a);
}

void FeedWorker::editReply(const Command& c) {
  ApiError e = api_.editReply(c.a, replyPatchJson(c.b));
  if (!e.ok()) {
    post(EvtType::FeedWriteDone, editErrorText(e), e.http, false);
    return;
  }
  lockedFeed().with([&](FeedState& s) { s.store.editReply(c.a, c.b); });
  post(EvtType::FeedWriteDone);
  post(EvtType::RepliesLoaded);
}

void FeedWorker::flag(const Command& c, bool reply) {
  ApiError e = reply ? api_.flagReply(c.a, c.b) : api_.flagEntry(c.a, c.b);
  if (e.ok()) banner("Reported", true);
  else banner(errorText(e, true));
}

void FeedWorker::bookmark(const Command& c) {
  std::string bookmarkId;
  ApiError e = api_.addBookmark(c.a, c.b, bookmarkId);
  if (!e.ok()) {
    banner(errorText(e, false));
    return;
  }
  // Saved, but the reply carried no id: reload the map rather than invite a
  // duplicate press.
  if (bookmarkId.empty()) loadBookmarkMap();
  else lockedFeed().with([&](FeedState& s) { s.store.addBookmark(Bookmark{bookmarkId, c.a, c.b}); });
  post(EvtType::EntryUpdated);
  post(EvtType::FeedUpdated);
}

void FeedWorker::unbookmark(const Command& c) {
  std::string bookmarkId =
      lockedFeed().with([&](FeedState& s) { return s.store.bookmarkIdFor(c.a); });
  if (bookmarkId.empty()) {
    banner("Bookmarks not loaded yet");
    loadBookmarkMap();
    post(EvtType::EntryUpdated);
    return;
  }
  ApiError e = api_.removeBookmark(bookmarkId);
  if (!e.ok()) {
    banner(errorText(e, false));
    return;
  }
  lockedFeed().with([&](FeedState& s) { s.store.removeBookmark(c.a); });
  post(EvtType::EntryUpdated);
  post(EvtType::FeedUpdated);
}

void FeedWorker::watch(const Command& c, bool on) {
  ApiError e = api_.setWatch(c.a, on);
  if (!e.ok()) {
    banner(errorText(e, false));
    return;
  }
  lockedFeed().with([&](FeedState& s) {
    const Entry* open = s.store.entry();
    if (open && open->id == c.a) s.store.setWatching(on);
  });
  post(EvtType::EntryUpdated);
}

// ---- Events ----

void FeedWorker::attend(const Command& c, bool on) {
  Attendance a;
  ApiError e = api_.setAttend(c.a, on, a);
  if (!e.ok()) {
    if (e.http == 409) banner("Attendance has closed");
    else if (e.http == 400) banner("No event on this entry");
    else banner(errorText(e, false));
    return;
  }
  lockedFeed().with([&](FeedState& s) {
    const Entry* open = s.store.entry();
    if (open && open->id == c.a) s.store.setAttendance(a);
  });
  banner(on ? "You're going" : "Not going", true);
  post(EvtType::EntryUpdated);
}

void FeedWorker::openAttendees(const std::string& postId, bool append) {
  std::string cursor;
  if (append) {
    cursor = lockedFeed().with([](FeedState& s) { return s.store.attendeesCursor(); });
    if (cursor.empty()) {
      post(EvtType::AttendeesUpdated);
      return;
    }
  }
  std::vector<std::string> names;
  std::string next;
  ApiError e = fetchList(kAttendeesLimit, [&](int limit) {
    names.clear();
    return api_.attendees(postId, cursor, limit, names, next);
  });
  if (!e.ok()) {
    fail(e);
    post(EvtType::AttendeesUpdated, "", 0, false);
    return;
  }
  lockedFeed().with([&](FeedState& s) {
    const Entry* open = s.store.entry();
    if (open && open->id == postId) s.store.setAttendees(std::move(names), next, append);
  });
  post(EvtType::AttendeesUpdated);
}

// ---- Watched and Bookmarks lists ----

void FeedWorker::openWatched(bool append) {
  std::string cursor;
  if (append) {
    cursor = lockedFeed().with([](FeedState& s) { return s.store.sideCursor(); });
    if (cursor.empty()) {
      post(EvtType::SideListUpdated);
      return;
    }
  }
  std::vector<std::string> postIds;
  std::string next;
  setLoading(true);
  ApiError e = fetchList(kSideLimit, [&](int limit) {
    postIds.clear();
    return api_.watches(cursor, postIds, next, limit);
  });
  if (!e.ok()) {
    setLoading(false);
    fail(e);
    post(EvtType::SideListUpdated, "", 0, false);
    return;
  }
  resolveSide(postIds, next, append);
}

void FeedWorker::openBookmarks(bool append) {
  std::string cursor;
  if (append) {
    cursor = lockedFeed().with([](FeedState& s) { return s.store.sideCursor(); });
    if (cursor.empty()) {
      post(EvtType::SideListUpdated);
      return;
    }
  }
  std::vector<Bookmark> page;
  std::string next;
  setLoading(true);
  ApiError e = fetchList(kSideLimit, [&](int limit) {
    page.clear();
    return api_.bookmarks(cursor, page, next, limit);
  });
  std::vector<std::string> postIds, replyIds;
  if (e.ok()) {
    for (const auto& b : page) {
      std::string postId = b.postId;
      if (postId.empty() && !b.replyId.empty()) {
        // A reply bookmark: the reply names its entry.
        Reply r;
        ApiError re = api_.reply(b.replyId, r);
        if (re.http == 404) continue;
        if (!re.ok()) {
          e = re;
          break;
        }
        postId = r.postId;
      }
      if (postId.empty()) continue;
      postIds.push_back(postId);
      replyIds.push_back(b.replyId);
    }
  }
  if (!e.ok()) {
    setLoading(false);
    fail(e);
    post(EvtType::SideListUpdated, "", 0, false);
    return;
  }
  lockedFeed().with([&](FeedState& s) {
    for (const auto& b : page) s.store.addBookmark(b);
  });
  resolveSide(postIds, next, append, replyIds);
}

// Fetches each listed entry (one read each), dedupes by postId and stores the
// page. A 404 skips that entry; any other error drops the whole page.
bool FeedWorker::resolveSide(const std::vector<std::string>& postIds, const std::string& next,
                             bool append, const std::vector<std::string>& replyIds) {
  std::set<std::string> held;
  if (append) {
    lockedFeed().with([&](FeedState& s) {
      for (const auto& e : s.store.sideList()) held.insert(e.id);
    });
  }
  std::vector<Entry> entries;
  std::vector<std::string> entryReplyIds;
  for (size_t i = 0; i < postIds.size(); ++i) {
    const std::string& id = postIds[i];
    if (!held.insert(id).second) continue;
    Entry entry;
    ApiError e = api_.entry(id, entry);
    if (e.http == 404) continue;
    if (!e.ok()) {
      setLoading(false);
      fail(e);
      post(EvtType::SideListUpdated, "", 0, false);
      return false;
    }
    entries.push_back(std::move(entry));
    entryReplyIds.push_back(i < replyIds.size() ? replyIds[i] : std::string());
  }
  lockedFeed().with([&](FeedState& s) {
    s.store.setSideList(std::move(entries), next, append, std::move(entryReplyIds));
    s.loading = false;
  });
  post(EvtType::SideListUpdated);
  return true;
}

// ---- topics ----

void FeedWorker::openTopics() {
  setLoading(true);
  std::vector<Topic> topics;
  ApiError e = api_.topics(topics, kMaxTopics);
  setLoading(false);
  if (!e.ok()) {
    fail(e);
    post(EvtType::TopicsUpdated, "", 0, false);
    return;
  }
  lockedFeed().with([&](FeedState& s) {
    s.topics = std::move(topics);
    s.topicsLoaded = true;
  });
  post(EvtType::TopicsUpdated);
}

void FeedWorker::openGenres() {
  setLoading(true);
  std::vector<Genre> genres;
  ApiError e = api_.genres(genres);
  setLoading(false);
  if (!e.ok()) {
    fail(e);
    post(EvtType::GenresUpdated, "", 0, false);
    return;
  }
  lockedFeed().with([&](FeedState& s) {
    s.genres = std::move(genres);
    s.genresLoaded = true;
  });
  post(EvtType::GenresUpdated);
}

template <class F>
void FeedWorker::openPaged(bool append, F fetch) {
  std::string cursor;
  if (append) {
    cursor = lockedFeed().with([](FeedState& s) { return s.store.sideCursor(); });
    if (cursor.empty()) {
      post(EvtType::SideListUpdated);
      return;
    }
  } else {
    lockedFeed().with([](FeedState& s) { s.store.setSideList({}, "", false); });
  }
  setLoading(true);
  std::vector<Entry> entries;
  std::string next;
  ApiError e = fetchList(kSideLimit, [&](int limit) {
    entries.clear();
    return fetch(cursor, limit, entries, next);
  });
  if (!e.ok()) {
    setLoading(false);
    fail(e);
    post(EvtType::SideListUpdated, "", 0, false);
    return;
  }
  lockedFeed().with([&](FeedState& s) {
    s.store.setSideList(std::move(entries), next, append);
    s.loading = false;
  });
  post(EvtType::SideListUpdated);
}

void FeedWorker::openTopic(const std::string& name, bool append) {
  openPaged(append, [&](const std::string& cursor, int limit, std::vector<Entry>& out, std::string& next) {
    return api_.topicPosts(name, cursor, limit, out, next);
  });
}

void FeedWorker::openJukebox(const std::string& genre, bool append) {
  openPaged(append, [&](const std::string& cursor, int limit, std::vector<Entry>& out, std::string& next) {
    return api_.jukebox(genre, cursor, limit, out, next);
  });
}

void FeedWorker::openFeedTab(FeedTab tab, bool append) {
  openPaged(append, [&](const std::string& cursor, int limit, std::vector<Entry>& out, std::string& next) {
    return api_.feedTab(tab, cursor, limit, out, next);
  });
}

// ---- guilds ----

void FeedWorker::openGuilds(bool append) {
  std::string cursor;
  if (append) {
    cursor = lockedFeed().with([](FeedState& s) { return s.guilds.browseCursor(); });
    if (cursor.empty()) {
      post(EvtType::GuildsUpdated);
      return;
    }
  }
  bool needMine = lockedFeed().with([](FeedState& s) { return !s.guilds.mineLoaded(); });
  setLoading(true);
  if (needMine || !append) {
    std::vector<MyGuild> mine;
    ApiError me = api_.myGuilds(mine);
    if (!me.ok()) {
      setLoading(false);
      fail(me);
      post(EvtType::GuildsUpdated, "", 0, false);
      return;
    }
    lockedFeed().with([&](FeedState& s) { s.guilds.setMine(std::move(mine)); });
  }
  std::vector<Guild> page;
  std::string next;
  ApiError e = fetchList(20, [&](int limit) {
    page.clear();
    return api_.guilds(cursor, limit, page, next);
  });
  setLoading(false);
  if (!e.ok()) {
    fail(e);
    post(EvtType::GuildsUpdated, "", 0, false);
    return;
  }
  lockedFeed().with([&](FeedState& s) { s.guilds.setBrowse(std::move(page), next, !append); });
  post(EvtType::GuildsUpdated);
}

void FeedWorker::openGuild(const std::string& slug) {
  setLoading(true);
  Guild g;
  ApiError e = api_.guild(slug, g);
  if (!e.ok()) {
    setLoading(false);
    banner(e.http == 404 ? "Guild not found" : errorText(e, false));
    post(EvtType::GuildUpdated, "", e.http == 404 ? 404 : 0, false);
    return;
  }
  bool needMine = lockedFeed().with([](FeedState& s) { return !s.guilds.mineLoaded(); });
  if (needMine) {
    std::vector<MyGuild> mine;
    if (api_.myGuilds(mine).ok())
      lockedFeed().with([&](FeedState& s) { s.guilds.setMine(std::move(mine)); });
  }
  lockedFeed().with([&](FeedState& s) {
    s.guilds.openGuild(std::move(g));
    s.store.setSideList({}, "", false);
  });
  post(EvtType::GuildUpdated);

  std::vector<Entry> entries;
  std::string next;
  e = fetchList(kSideLimit, [&](int limit) {
    entries.clear();
    return api_.guildThreads(slug, "", limit, entries, next);
  });
  if (!e.ok()) {
    setLoading(false);
    fail(e);
    post(EvtType::SideListUpdated, "", 0, false);
    return;
  }
  lockedFeed().with([&](FeedState& s) {
    s.store.setSideList(std::move(entries), next, false);
    s.loading = false;
  });
  post(EvtType::SideListUpdated);
}

void FeedWorker::guildThreadsMore(const std::string& slug) {
  std::string cursor = lockedFeed().with([](FeedState& s) { return s.store.sideCursor(); });
  if (cursor.empty()) {
    post(EvtType::SideListUpdated);
    return;
  }
  std::vector<Entry> entries;
  std::string next;
  setLoading(true);
  ApiError e = fetchList(kSideLimit, [&](int limit) {
    entries.clear();
    return api_.guildThreads(slug, cursor, limit, entries, next);
  });
  if (!e.ok()) {
    setLoading(false);
    fail(e);
    post(EvtType::SideListUpdated, "", 0, false);
    return;
  }
  lockedFeed().with([&](FeedState& s) {
    s.store.setSideList(std::move(entries), next, true);
    s.loading = false;
  });
  post(EvtType::SideListUpdated);
}

void FeedWorker::openMembers(const std::string& slug, bool append) {
  std::string cursor;
  if (append) {
    cursor = lockedFeed().with([](FeedState& s) { return s.guilds.membersCursor(); });
    if (cursor.empty()) {
      post(EvtType::MembersUpdated);
      return;
    }
  }
  std::vector<Member> page;
  std::string next;
  setLoading(true);
  ApiError e = fetchList(20, [&](int limit) {
    page.clear();
    return api_.guildMembers(slug, cursor, limit, page, next);
  });
  setLoading(false);
  if (!e.ok()) {
    fail(e);
    post(EvtType::MembersUpdated, "", 0, false);
    return;
  }
  lockedFeed().with(
      [&](FeedState& s) { s.guilds.appendMembers(std::move(page), next, !append); });
  post(EvtType::MembersUpdated);
}

void FeedWorker::postGuildThread(const Command& c) {
  std::string postId;
  ApiError e = api_.postGuildThread(c.a, c.b, postId);
  if (!e.ok()) {
    post(EvtType::EntryPosted, e.http == 404 ? "Guild not found" : errorText(e, false),
         e.http, false);
    return;
  }
  post(EvtType::EntryPosted, postId);
}

// Reads that follow a successful membership write; a failure here is
// ignored, the write itself succeeded.
void FeedWorker::refreshGuildState() {
  std::vector<MyGuild> mine;
  if (api_.myGuilds(mine).ok())
    lockedFeed().with([&](FeedState& s) { s.guilds.setMine(std::move(mine)); });
  std::string open = lockedFeed().with([](FeedState& s) {
    const Guild* g = s.guilds.guild();
    return g ? g->slug : std::string();
  });
  if (!open.empty()) {
    Guild g;
    if (api_.guild(open, g).ok()) {
      lockedFeed().with([&](FeedState& s) {
        const Guild* cur = s.guilds.guild();
        if (cur && cur->slug == open) s.guilds.openGuild(std::move(g));
      });
    }
  }
  post(EvtType::GuildsUpdated);
  post(EvtType::GuildUpdated);
}

void FeedWorker::guildMembership(const Command& c) {
  std::string name = lockedFeed().with([&](FeedState& s) {
    const Guild* g = s.guilds.guild();
    if (g && g->slug == c.a && !g->name.empty()) return g->name;
    const MyGuild* m = s.guilds.myGuild(c.a);
    if (m && !m->name.empty()) return m->name;
    return c.a;
  });
  std::string role;
  ApiError e;
  if (c.type == CmdType::JoinGuild) e = api_.joinGuild(c.a, role);
  else if (c.type == CmdType::PromoteGuild) e = api_.promoteGuild(c.a, role);
  else e = api_.leaveGuild(c.a);
  if (!e.ok()) {
    std::string text;
    if (e.http == 409 && !e.message.empty()) text = e.message;
    else if (e.http == 403) text = "Manage this on the web";
    else if (e.http == 404) text = "Guild not found";
    else text = errorText(e, false);
    post(EvtType::GuildWriteDone, text, e.http, false);
    return;
  }
  std::string text;
  if (c.type == CmdType::JoinGuild) text = role.empty() ? "Joined" : "Joined as " + role;
  else if (c.type == CmdType::LeaveGuild) text = "Left " + name;
  else text = name + " is now your guild";
  post(EvtType::GuildWriteDone, text);
  refreshGuildState();
}

// ---- notifications ----

void FeedWorker::onNotice(const Mention& m, bool buzzer) {
  const bool social = isSocialNotice(m.type);
  if (social) {
    // Replies & mentions dropped the listed ones: list them again after All.
    bool forget = false;
    const bool off = lockedFeed().with([&](FeedState& s) {
      forget = s.socialDropped;
      s.socialDropped = false;
      return s.unreadFilter == UnreadFilter::Mentions;
    });
    if (forget) seenSocial_.clear();
    if (off) return;
  }
  std::set<std::string>& seen = social ? seenSocial_ : seen_;
  if (!seen.insert(m.id).second) return;
  if (seen.size() > kMaxSeen) {
    seen.clear();
    seen.insert(m.id);
  }
  if (m.type == "post_cooldown") {
    post(EvtType::FeedAlert, "Entry held for review (saved as a note)", 0);
    return;
  }
  NoticeView v = describeNotice(m, kPreviewCodePoints);
  if (v.open == NoticeOpen::None) return;
  if (v.open == NoticeOpen::Entry && !social && m.type != "guild_new_thread" && !isEventNotice(m.type) && m.targetId == openPostId()) {
    // The entry is on screen: refresh its replies instead of alerting.
    api_.markNotificationRead(m.id);
    fetchNewReplies(m.targetId);
    return;
  }
  bool filtered = false;
  bool added = lockedFeed().with([&](FeedState& s) {
    // The filter may have changed since the check above.
    if (social && s.unreadFilter == UnreadFilter::Mentions) {
      filtered = true;
      return false;
    }
    for (const auto& n : s.notices)
      if (n.id == m.id) return false;
    FeedNotice n{m.id, v.open == NoticeOpen::Entry ? m.targetId : std::string(), v.text, m.at};
    n.user = v.user;
    n.account = v.open == NoticeOpen::Text;
    n.social = social;
    s.notices.push_back(std::move(n));
    if (s.notices.size() > kMaxNotices) s.notices.erase(s.notices.begin());
    return true;
  });
  if (filtered) seenSocial_.erase(m.id);
  if (added) {
    std::string text = v.text;
    if (v.open == NoticeOpen::Text) truncateCodePoints(text, kPreviewCodePoints);
    Event ev{EvtType::FeedAlert, text, buzzer ? 1 : 0};
    ev.at = m.at;
    postEvent(std::move(ev));
  }
}

void FeedWorker::markNoticeRead(const std::string& id) {
  api_.markNotificationRead(id);
  lockedFeed().with([&](FeedState& s) {
    auto& n = s.notices;
    n.erase(std::remove_if(n.begin(), n.end(), [&](const FeedNotice& x) { return x.id == id; }), n.end());
  });
}

#if RC_FEAT_NOTES
// ---- notes ----

void FeedWorker::clearNotes() {
  lockedNotes().with([](NotesState& s) { s = NotesState{}; });
}

void FeedWorker::openNotes(bool append) {
  std::string cursor;
  if (append) {
    cursor = lockedNotes().with([](NotesState& s) { return s.listCursor; });
    if (cursor.empty()) {
      post(EvtType::NotesUpdated);
      return;
    }
  }
  std::vector<NoteRow> page;
  std::string next;
  lockedNotes().with([](NotesState& s) { s.loading = true; });
  ApiError e = fetchList(20, [&](int limit) {
    page.clear();
    return api_.notes(cursor, limit, page, next);
  });
  lockedNotes().with([&](NotesState& s) {
    s.loading = false;
    if (!e.ok()) return;
    if (!append) s.list.clear();
    for (auto& r : page) s.list.push_back(std::move(r));
    s.listCursor = next;
  });
  if (!e.ok()) {
    fail(e);
    post(EvtType::NotesUpdated, "", 0, false);
    return;
  }
  post(EvtType::NotesUpdated);
}

void FeedWorker::openNote(const std::string& id, int revision) {
  Note n;
  lockedNotes().with([&](NotesState& s) {
    s.loading = true;
    if (s.open.id != id || s.open.revision != revision) s.open = Note{};
  });
  ApiError e = api_.note(id, revision, n);
  lockedNotes().with([&](NotesState& s) {
    s.loading = false;
    if (!e.ok()) return;
    if (revision == 0) s.latestRevision = n.revision;
    else if (s.open.id != id && s.historyId != id) s.latestRevision = 0;
    s.open = std::move(n);
  });
  if (!e.ok()) {
    fail(e);
    post(EvtType::NoteUpdated, id + "\n" + std::to_string(revision), e.http, false);
    return;
  }
  // Tagged with what was asked for, so a late answer can't fill another view.
  post(EvtType::NoteUpdated, id + "\n" + std::to_string(revision));
}

void FeedWorker::openNoteHistory(const std::string& id, bool append) {
  std::string cursor;
  if (append) {
    cursor = lockedNotes().with(
        [&](NotesState& s) { return s.historyId == id ? s.historyCursor : std::string(); });
    if (cursor.empty()) {
      post(EvtType::NoteHistoryUpdated);
      return;
    }
  }
  std::vector<NoteRow> page;
  std::string next;
  lockedNotes().with([&](NotesState& s) {
    s.loading = true;
    if (!append) {
      s.historyId = id;
      s.history.clear();
      s.historyCursor.clear();
    }
  });
  ApiError e = fetchList(20, [&](int limit) {
    page.clear();
    return api_.noteRevisions(id, cursor, limit, page, next);
  });
  lockedNotes().with([&](NotesState& s) {
    s.loading = false;
    if (!e.ok() || s.historyId != id) return;
    for (auto& r : page) {
      if (r.revision > s.latestRevision && s.open.id == id) s.latestRevision = r.revision;
      s.history.push_back(std::move(r));
    }
    s.historyCursor = next;
  });
  if (!e.ok()) {
    fail(e);
    post(EvtType::NoteHistoryUpdated, "", 0, false);
    return;
  }
  post(EvtType::NoteHistoryUpdated);
}

void FeedWorker::saveNote(const Command& c) {
  std::string id = c.a;
  ApiError e = id.empty() ? api_.createNote(c.b, id) : api_.updateNote(id, c.b);
  if (!e.ok()) {
    std::string text = id.empty() && e.http == 429 && e.code != "LOCAL_RATE_LIMIT"
                           ? "Notes can be created 3 times a minute, 30 a day"
                           : errorText(e, false);
    post(EvtType::NoteSaved, text, e.http, false);
    return;
  }
  post(EvtType::NoteSaved, id);  // the screens fetch the note and the list again
}

void FeedWorker::deleteNote(const std::string& id) {
  ApiError e = api_.deleteNote(id);
  if (!e.ok()) {
    post(EvtType::NoteDeleted, errorText(e, true), e.http, false);
    return;
  }
  lockedNotes().with([&](NotesState& s) {
    s.list.erase(std::remove_if(s.list.begin(), s.list.end(),
                                [&](const NoteRow& r) { return r.id == id; }),
                 s.list.end());
    if (s.open.id == id) s.open = Note{};
  });
  post(EvtType::NoteDeleted);
}
#endif  // RC_FEAT_NOTES

#if RC_FEAT_PROGRAMS
// ---- programs (read only) ----

void FeedWorker::clearPrograms() {
  lockedPrograms().with([](ProgramsState& s) { s = ProgramsState{}; });
}

// The first page, or (more) the next. A page can come back empty with a
// cursor still set: follow it, at most kProgramPages requests a key press.
void FeedWorker::openPrograms(bool more) {
  constexpr int kProgramPages = 5;
  std::string cursor;
  if (more) {
    cursor = lockedPrograms().with([](ProgramsState& s) { return s.cursor; });
    if (cursor.empty()) {
      post(EvtType::ProgramsLoaded);
      return;
    }
  }
  lockedPrograms().with([](ProgramsState& s) { s.loading = true; });
  std::vector<ProgramInfo> got, page;
  ApiError e;
  for (int i = 0; i < kProgramPages; ++i) {
    std::string next;
    page.clear();
    e = api_.programs(cursor, page, next);
    if (!e.ok()) break;
    for (auto& p : page) got.push_back(std::move(p));
    cursor = next;
    if (!got.empty() || cursor.empty()) break;
  }
  lockedPrograms().with([&](ProgramsState& s) {
    s.loading = false;
    if (!e.ok()) return;
    if (!more) s.list.clear();
    for (auto& p : got) s.list.push_back(std::move(p));
    s.cursor = cursor;
    s.loaded = true;
  });
  if (!e.ok()) {
    banner(errorText(e, false));
    post(EvtType::ProgramsLoaded, "", e.http, false);
    return;
  }
  post(EvtType::ProgramsLoaded);
}

void FeedWorker::openProgram(const std::string& id, int release) {
  const std::string tag = id + "\n" + std::to_string(release);
  lockedPrograms().with([&](ProgramsState& s) {
    s.loading = true;
    if (s.open.info.id != id || s.openRelease != release) s.open = ProgramSource{};
  });
  ProgramSource src;
  ApiError e = api_.programSource(id, release, src);
  lockedPrograms().with([&](ProgramsState& s) {
    s.loading = false;
    if (!e.ok()) return;
    s.open = std::move(src);
    s.openRelease = release;
  });
  if (!e.ok()) {
    banner(e.http == 404 ? std::string("Program not found") : errorText(e, false));
    post(EvtType::ProgramLoaded, tag, e.http, false);
    return;
  }
  // Tagged with what was asked for, so a late answer can't fill another view.
  post(EvtType::ProgramLoaded, tag);
}
#endif  // RC_FEAT_PROGRAMS

#if RC_FEAT_SEARCH
// ---- search: one request a key press, never retried ----

void FeedWorker::clearSearch() {
  lockedSearch().with([](SearchState& s) { s = SearchState{}; });
}

void FeedWorker::search(const std::string& typed) {
  const std::string q = searchQuery(typed);
  if (!searchQueryOk(q)) {
    banner(q.empty() ? "Type something to search for" : "Search is too long");
    post(EvtType::SearchUpdated, "all", 0, false);
    return;
  }
  lockedSearch().with([&](SearchState& s) {
    s.loading = true;
    s.query = q;
  });
  std::vector<SearchHit> users, posts, replies;
  ApiError e = api_.searchAll(q, users, posts, replies);
  lockedSearch().with([&](SearchState& s) {
    s.loading = false;
    if (!e.ok() || s.query != q) return;
    s.users = std::move(users);
    s.posts = std::move(posts);
    s.replies = std::move(replies);
    s.searched = true;
  });
  if (!e.ok()) {
    banner(e.http == 429 ? std::string("Too many searches; try again later") : errorText(e, false));
    post(EvtType::SearchUpdated, "all", e.http, false);
    return;
  }
  post(EvtType::SearchUpdated, "all");
}

// The first page of one type's list for the last query, or (next) the
// following page while there is one.
void FeedWorker::searchMore(const std::string& type, bool next) {
  std::string q, cursor;
  lockedSearch().with([&](SearchState& s) {
    q = s.query;
    if (next && s.listType == type) cursor = s.cursor;
  });
  if (q.empty() || (next && cursor.empty())) {
    post(EvtType::SearchUpdated, type);
    return;
  }
  const int page = next ? std::max(0, atoi(cursor.c_str())) : 0;
  lockedSearch().with([&](SearchState& s) {
    s.loading = true;
    if (!next) {
      s.listType = type;
      s.list.clear();
      s.cursor.clear();
      s.listLoaded = false;
    }
  });
  std::vector<SearchHit> got;
  std::string more;
  ApiError e = api_.searchPage(q, type, page, got, more);
  lockedSearch().with([&](SearchState& s) {
    s.loading = false;
    if (!e.ok() || s.listType != type || s.query != q) return;
    for (auto& h : got) s.list.push_back(std::move(h));
    s.cursor = more;
    s.listLoaded = true;
  });
  if (!e.ok()) {
    banner(e.http == 429 ? std::string("Too many searches; try again later") : errorText(e, false));
    post(EvtType::SearchUpdated, type, e.http, false);
    return;
  }
  post(EvtType::SearchUpdated, type);
}
#endif  // RC_FEAT_SEARCH

}  // namespace rc

#endif

#endif  // RC_FEAT_ENTRIES
