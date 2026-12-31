#include "feature_flags.h"
#if RC_FEAT_ENTRIES

#if RC_FAKE_API

#include <ArduinoJson.h>
#include <esp_timer.h>
#include <sys/time.h>

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <map>
#include <mutex>
#include <set>
#include <vector>

#include "app/queues.h"
#include "cs/rate_limiter.h"
#include "feed/compose.h"
#include "feed/event_form.h"
#include "feed/feed_parse.h"
#include "feed/feed_source.h"
#include "feed/markdown_text.h"
#include "store/locked_feed.h"
#include "store/locked_people.h"
#if RC_FEAT_PROGRAMS
#include "store/locked_programs.h"
#endif
#if RC_FEAT_SEARCH
#include "store/locked_search.h"
#endif

// The scripted fake Feed for the demo build (RC_FAKE_API): no network, no account.
// 15 entries, newest first, served 10 to a page (Down at the end loads the
// last 5, then the list is complete):
//   1 oumike's own entry (deletable); a `reply` notice on it every 90 s
//   2 bookmarked, with 25 replies (two reply pages), some of them threaded
//   3 contentWarning "spiders"
//   4 two attachments ([img], [song])
//   5 NSFW only
//   6 watched
//   7 about 6 KB of Markdown: headings, a list, a link, an image, a code fence
//   8 an event a day out (UTC+1), five going; Attend and Attendees work
//   8–15 everyday entries with 0–12 replies; oumike has replies on a few
// One reply on entry 2 is bookmarked too. The 90 s notice timer starts with
// the fake chat source at boot. Posts, replies, bookmarks, watches,
// deletes and flags apply locally under the real client limiters, with the
// same banners as CsApi. Deleting someone else's item gives "Not allowed".
// Two guilds are seeded too: Night Owls (the user is a member) and Deep Divers,
// three threads and three members each; join, leave and promote apply locally
// under the membership limiter. Every name has a made-up profile (the user
// follows rain; troll is blocked); follow, unfollow and poke apply locally
// under the client limiters. Commands are applied inline on the caller's task, as in fake_chat_source.

namespace rc {

namespace {

constexpr const char* kSelf = "oumike";

bool hasKey(const JsonDocument& doc, const char* key) {
  for (JsonPairConst kv : doc.as<JsonObjectConst>())
    if (kv.key() == key) return true;
  return false;
}

// A post's or patch's event as the API keeps it: null removes it; the
// server's "events" topic follows it. "" or the API's 400 message.
std::string applyEvent(JsonVariantConst v, Entry& e, int64_t nowMs) {
  auto& t = e.topics;
  if (v.isNull()) {
    e.hasEvent = false;
    e.event = EntryEvent{};
    t.erase(std::remove(t.begin(), t.end(), std::string("events")), t.end());
    return "";
  }
  EntryEvent ev;
  ev.title = v["title"] | "";
  ev.location = v["location"] | "";
  ev.link = v["link"] | "";
  ev.startMs = parseIsoMs(v["startAt"] | "");
  ev.endMs = v["endAt"].is<const char*>() ? parseIsoMs(v["endAt"].as<const char*>()) : -1;
  ev.utcOffsetMin = v["utcOffsetMinutes"] | 0;
  if (ev.startMs < 0) return "Invalid event";
  std::string why = validateEvent(ev, nowMs, e.hasEvent ? e.event.startMs : -1);
  if (!why.empty()) return why;
  e.hasEvent = true;
  e.event = ev;
  if (std::find(t.begin(), t.end(), "events") == t.end()) t.push_back("events");
  return "";
}
constexpr int64_t kMin = 60000;
constexpr int kFeedPage = 10, kReplyPage = 20, kSidePage = 10;
constexpr size_t kPreviewCodePoints = 80, kMaxNotices = 50;
constexpr uint64_t kNoticeEveryUs = 90ULL * 1000 * 1000;

int64_t mono() { return esp_timer_get_time() / 1000; }

int64_t epochMs() {
  timeval tv;
  gettimeofday(&tv, nullptr);
  int64_t ms = int64_t(tv.tv_sec) * 1000 + tv.tv_usec / 1000;
  // No SNTP in this build: start the clock at a fixed date if unset.
  return ms < 1700000000000LL ? 1782900000000LL + ms : ms;
}

void post(EvtType t, const std::string& text = "", int code = 0, bool ok = true) {
  postEvent(Event{t, text, code, ok});
}

void banner(const std::string& text, bool ok = false) { post(EvtType::Banner, text, 0, ok); }

// CsApi's local limit message: "Slow down: try in Ns".
bool limited(RateLimiter& l, std::string& why) {
  int64_t now = mono();
  if (l.tryAcquire(now)) return false;
  int64_t s = (l.retryAfterMs(now) + 999) / 1000;
  if (s < 1) s = 1;
  why = "Slow down: try in " + std::to_string(s) + "s";
  return true;
}

const char* kNicks[] = {"bytewren", "rain", "genghis", "zed",   "moth", "kiwi",
                        "ferrous",   "lumen", "quill",  "orbit", "sable"};

const char* kReplyLines[] = {
    "this is great, thanks for writing it up",
    "hard agree",
    "i had the same thing happen last week",
    "can you say more about the second part?",
    "bookmarking this for later",
    "ha! yes",
    "not sure i follow, but i like it",
    "the old ways were better, fight me",
    "did you try turning it off and on again",
    "reading this on a tiny screen and it still works",
};

std::string longMarkdown() {
  std::string md =
      "# Notes from a week on a handheld\n\n"
      "I spent a week reading Cyberspace on nothing but a **ThinkNode M9**. "
      "Here is what I learned, in no particular order.\n\n"
      "## The good\n\n"
      "- The keyboard is small but *accurate*.\n"
      "- Battery lasts a full day of chat.\n"
      "- Text-only is a feature, not a limit.\n\n"
      "More at [the project page](https://example.invalid/rhino).\n\n"
      "![a photo of the device on a desk](https://example.invalid/m9.jpg)\n\n"
      "## A snippet\n\n"
      "```\n"
      "for (;;) {\n"
      "  read();\n"
      "  think();\n"
      "  reply();\n"
      "}\n"
      "```\n\n"
      "> Small screens make you choose your words.\n\n";
  static const char* paras[] = {
      "The first day was mostly about the keys. Thumbs find the letters faster than "
      "you expect, and the trackball-style centre key becomes second nature. By the "
      "evening I was keeping up with #general without falling behind.",
      "Reading long entries is where the scroll matters. A line at a time is slow, a "
      "page at a time is fast, and the mix of both is just right for a feed like "
      "this one. Headings break the wall of text up nicely.",
      "I missed images less than I thought I would. A little [img] marker is enough "
      "to know something was there, and I could look later on a bigger screen if it "
      "mattered. Most of the time it did not.",
  };
  for (int part = 1; md.size() < 6000; ++part) {
    md += "## Part " + std::to_string(part) + "\n\n";
    for (const char* p : paras) {
      md += p;
      md += "\n\n";
    }
  }
  md += "That's all. Thanks for reading!\n";
  return md;
}

struct FakeGuild {
  Guild info;  // role is filled in from the user's guilds on every read
  std::vector<Member> members;
  std::vector<Entry> threads;  // newest first
};

class FakeFeedSource : public FeedSource {
 public:
  FakeFeedSource();
  void command(const Command& c) override;

 private:
  static void onTimer(void* self) { static_cast<FakeFeedSource*>(self)->notice(); }
  void seed();
  void seedGuilds();
  void notice();

  // Each pulls from the script under mu_, then touches lockedFeed() once.
  std::vector<Entry> feedPage(const std::string& cursor, std::string& next);
  std::vector<Reply> replyPage(const std::string& postId, const std::string& cursor,
                               std::string& next);
  Entry* findEntry(const std::string& id);
  Reply* findReply(const std::string& id, std::string* postId = nullptr);
  std::string openPostId();

  void refreshFirst(bool reloadBookmarks);
  void more();
  void loadBookmarkMap();
  void openEntry(const Command& c);
  void fetchNewReplies(const std::string& postId);
  void postEntry(const Command& c);
  void postReply(const Command& c);
  void remove(const Command& c, bool reply);
  void editEntry(const Command& c);
  void editReply(const Command& c);
  void flag();
  void bookmark(const Command& c);
  void unbookmark(const Command& c);
  void watch(const Command& c, bool on);
  void attend(const Command& c, bool on);
  void openAttendees(const std::string& postId);
  Attendance attendanceOf(const std::string& postId);  // caller holds mu_
  void openSide(bool bookmarks, bool append);

  FakeGuild* findGuild(const std::string& slug);
  Guild guildView(const FakeGuild& g);  // caller holds mu_
  std::vector<MyGuild> mineCopy();
  void openGuilds();
  void openGuild(const std::string& slug);
  void openMembers(const std::string& slug);
  void postGuildThread(const Command& c);
  void guildMembership(const Command& c);
  // People.
  void openProfile(const std::string& username);
  void follow(const Command& c, bool on);
  void poke(const Command& c);
  void setRelation(const Command& c, bool block, bool on);
  void openBlocks();
  void openUserPosts(const std::string& username);
  void openFeedTab();
  void openTopics();
  void openGenres();
  void openTopic(const std::string& name);
  void openJukebox(const std::string& genre);
#if RC_FEAT_PROGRAMS
  void openPrograms();
  void openProgram(const std::string& id, int release);
#endif
#if RC_FEAT_SEARCH
  void search(const std::string& typed);
  void searchMore(const std::string& type);
  void searchHits(const std::string& q, std::vector<SearchHit>& users, std::vector<SearchHit>& posts,
                  std::vector<SearchHit>& replies);
#endif

  // Lock order: mu_, then lockedFeed(); never the other way round.
  std::mutex mu_;  // guards everything below
  std::vector<Entry> entries_;                    // newest first, full bodies
  std::map<std::string, std::vector<Reply>> replies_;  // postId → oldest first
  std::vector<Bookmark> bookmarks_;               // newest first
  std::vector<std::string> watched_;              // postIds, newest first
  std::map<std::string, std::vector<std::string>> attendees_;  // postId → usernames, earliest first
  std::vector<FakeGuild> guilds_;
  std::vector<MyGuild> mine_;                     // the user's guilds
  RateLimiter entryL_ = makeEntryLimiter();
  RateLimiter replyL_ = makeReplyLimiter();
  RateLimiter deleteL_ = makeDeleteLimiter();
  RateLimiter editL_ = makeEditLimiter();
  RateLimiter flagL_ = makeFlagLimiter();
  RateLimiter bookmarkL_ = makeBookmarkLimiter();
  RateLimiter watchL_ = makeWatchLimiter();
  RateLimiter attendL_ = makeAttendLimiter();
  RateLimiter membershipL_ = makeMembershipLimiter();
  RateLimiter followL_ = makeFollowLimiter();
  RateLimiter unfollowL_ = makeFollowLimiter();
  RateLimiter pokeL_ = makePokeLimiter();
  std::set<std::string> followed_{"id-rain"};  // user ids
  std::set<std::string> blocked_{"troll"}, muted_;  // usernames
  RateLimiter blockL_ = makeBlockLimiter();
  int seq_ = 0, noticeN_ = 0;
  esp_timer_handle_t timer_ = nullptr;
};

FakeFeedSource::FakeFeedSource() {
  seed();
  seedGuilds();
  esp_timer_create_args_t args = {};
  args.callback = &FakeFeedSource::onTimer;
  args.arg = this;
  args.name = "fakefeed";
  if (esp_timer_create(&args, &timer_) == ESP_OK) esp_timer_start_periodic(timer_, kNoticeEveryUs);
}

void FakeFeedSource::seed() {
  struct Script {
    const char* author;
    const char* title;
    const char* body;
    int replies;
  };
  static const Script script[] = {
      {kSelf, "first post from the m9",
       "Typing this on a pocket terminal. Replies welcome, I'll see them come in.", 3},
      {"rain", "what are you reading this week?",
       "Drop a book, a zine, a long post, anything. I'm halfway through *The Dispossessed* "
       "and it is wonderful.",
       25},
      {"moth", "found one in the bath",
       "It was the size of a coin and it did not care that I was there. I named it Gerald.", 4},
      {"kiwi", "desk setup", "New desk, old keyboard, one plant. Photo and the song I had on.",
       5},
      {"zed", "", "late night thoughts, not for work. you know the drill.", 2},
      {"genghis", "watching this thread",
       "Has anyone got the old BBS door games running on modern hardware? Asking for "
       "everyone.",
       7},
      {"bytewren", "", "", 6},  // the long Markdown entry
      {"ferrous", "rainy sunday", "Tea, a blanket, and the feed on a tiny screen.", 0},
      {"lumen", "", "Is it just me or is everything quieter today?", 2},
      {"quill", "a small poem", "screen glows green\nkeys click soft\nthe network hums", 12},
      {"orbit", "", "Launch window opens at dawn. Wish us luck.", 1},
      {"sable", "lost: one cat", "Black, answers to nothing, last seen judging me.", 4},
      {"rain", "", "Second post of the day, sorry, I have a lot of thoughts.", 0},
      {"moth", "soup", "Made too much soup. Come over.", 3},
      {"zed", "hello cyberspace", "First post! Be gentle.", 9},
  };
  int64_t now = epochMs();
  int n = 0;
  for (const Script& s : script) {
    ++n;
    Entry e;
    e.id = std::string("p") + (n < 10 ? "0" : "") + std::to_string(n);
    e.author = s.author;
    e.title = s.title;
    e.slug = e.id;
    e.body = s.body;
    e.createdMs = now - int64_t(n) * 37 * kMin;
    e.isPublic = n % 3 != 0;
    if (n == 3) e.contentWarning = "spiders";
    if (n == 5) e.nsfw = true;
    if (n == 4) e.attachments = {"[img]", "[song] Boards of Canada \xE2\x80\x93 Roygbiv"};
    if (n == 4) e.song = Song{"Boards of Canada", "Roygbiv", "ambient", "https://youtu.be/demo-one"};
    if (n == 6) {
      e.attachments = {"[song] Kraftwerk \xE2\x80\x93 Computer World"};
      e.song = Song{"Kraftwerk", "Computer World", "electronic", "https://youtu.be/demo-two"};
    }
    if (n == 7) {
      e.title = "a week on a handheld";
      e.body = longMarkdown();
      e.topics = {"hardware", "longread"};
    }
    if (n == 2) e.topics = {"books"};
    if (n == 8) {
      e.topics = {"events"};
      e.hasEvent = true;
      e.event.title = "Night market meetup";
      e.event.location = "The old tram depot";
      e.event.link = "https://cyberspace.online";
      e.event.utcOffsetMin = 60;
      // Tomorrow 19:00 at UTC+1, for three hours.
      const int64_t day = 24 * 60 * kMin, off = 60 * kMin;
      e.event.startMs = ((now + off) / day + 1) * day + 19 * 60 * kMin - off;
      e.event.endMs = e.event.startMs + 3 * 60 * kMin;
      attendees_[e.id] = {"rain", "moth", "kiwi", "genghis", "zed"};
    }
    std::vector<Reply>& rs = replies_[e.id];
    for (int i = 0; i < s.replies; ++i) {
      Reply r;
      r.id = e.id + "-r" + std::to_string(i + 1);
      r.postId = e.id;
      // oumike chimes in on a few entries, so Delete can be tried on a reply.
      bool mine = (i == 2 && n % 2 == 0) || (n == 10 && i == 5);
      r.author = mine ? kSelf : kNicks[(n * 3 + i * 5) % 11];
      if (r.author == e.author && !mine) r.author = kNicks[(n * 3 + i * 5 + 1) % 11];
      r.body = kReplyLines[(n + i) % 10];
      r.createdMs = e.createdMs + int64_t(i + 1) * 3 * kMin;
      // Every fourth reply answers an earlier one.
      if (i >= 2 && i % 4 == 3) {
        const Reply& parent = rs[i - 2];
        r.parentId = parent.id;
        r.parentAuthor = parent.author;
      }
      if (n == 2 && i == 0) r.attachments = {"[img]"};
      if (n == 2 && i == 10)
        r.body = "Long one, sorry. " + std::string(kReplyLines[0]) + ". " + kReplyLines[3] +
                 " " + kReplyLines[7] + ". " + kReplyLines[2] + ", and " + kReplyLines[9] + ".";
      rs.push_back(std::move(r));
    }
    e.replies = s.replies;
    entries_.push_back(std::move(e));
  }
  bookmarks_ = {Bookmark{"b-p02-r4", "", "p02-r4"}, Bookmark{"b-p02", "p02", ""}};
  watched_ = {"p06"};
}

void FakeFeedSource::seedGuilds() {
  struct Script {
    const char *slug, *name, *icon, *founder, *bio;
  };
  static const Script script[] = {
      {"night-owls", "Night Owls", "\xF0\x9F\xA6\x89", "moth",
       "For everyone still up. Posts after midnight, tea optional."},
      {"deep-divers", "Deep Divers", "\xF0\x9F\x90\xB3", "kiwi",
       "Long reads, slow replies, and the occasional sea creature."},
  };
  static const char* titles[] = {"welcome aboard", "what are you up to?", "weekly check-in"};
  static const char* roles[] = {"founder", "member", "apprentice"};
  int64_t now = epochMs();
  int g = 0;
  for (const Script& s : script) {
    FakeGuild fg;
    fg.info.id = std::string("g") + std::to_string(g + 1);
    fg.info.slug = s.slug;
    fg.info.name = s.name;
    fg.info.icon = s.icon;
    fg.info.founder = s.founder;
    fg.info.bio = s.bio;
    fg.info.createdMs = now - int64_t(g + 5) * 24 * 60 * kMin;
    for (int i = 0; i < 3; ++i) {
      Member m;
      m.id = fg.info.id + "-m" + std::to_string(i + 1);
      m.username = i == 0 ? s.founder : kNicks[(g * 4 + i * 3) % 11];
      m.role = roles[i];
      m.joinedMs = fg.info.createdMs + int64_t(i) * 60 * kMin;
      fg.members.push_back(std::move(m));

      Entry e;
      e.id = fg.info.id + "-t" + std::to_string(i + 1);
      e.slug = e.id;
      e.guildSlug = s.slug;
      e.author = fg.members[i].username;
      e.title = titles[i];
      e.body = std::string("A thread for ") + s.name + ".";
      e.createdMs = now - int64_t(g * 3 + i + 1) * 53 * kMin;
      e.isPublic = true;
      replies_[e.id];
      fg.threads.push_back(std::move(e));
    }
    guilds_.push_back(std::move(fg));
    ++g;
  }
  mine_ = {MyGuild{"night-owls", "Night Owls", guilds_[0].info.icon, "member"}};
}

Entry* FakeFeedSource::findEntry(const std::string& id) {
  for (auto& e : entries_)
    if (e.id == id) return &e;
  for (auto& g : guilds_)
    for (auto& e : g.threads)
      if (e.id == id) return &e;
  return nullptr;
}

Reply* FakeFeedSource::findReply(const std::string& id, std::string* postId) {
  for (auto& [pid, rs] : replies_) {
    for (auto& r : rs) {
      if (r.id != id) continue;
      if (postId) *postId = pid;
      return &r;
    }
  }
  return nullptr;
}

std::string FakeFeedSource::openPostId() {
  return lockedFeed().with([](FeedState& s) {
    const Entry* e = s.store.entry();
    return e ? e->id : std::string();
  });
}

// The cursor is the id of the last entry sent, so a new entry on top doesn't
// shift the next page.
std::vector<Entry> FakeFeedSource::feedPage(const std::string& cursor, std::string& next) {
  std::lock_guard<std::mutex> g(mu_);
  size_t i = 0;
  if (!cursor.empty()) {
    while (i < entries_.size() && entries_[i].id != cursor) ++i;
    ++i;
  }
  std::vector<Entry> out;
  for (; i < entries_.size() && out.size() < size_t(kFeedPage); ++i) out.push_back(entries_[i]);
  next = i < entries_.size() && !out.empty() ? out.back().id : "";
  return out;
}

// Replies after the cursor reply (oldest first); "" starts at the oldest.
std::vector<Reply> FakeFeedSource::replyPage(const std::string& postId, const std::string& cursor,
                                             std::string& next) {
  std::lock_guard<std::mutex> g(mu_);
  const std::vector<Reply>& rs = replies_[postId];
  size_t i = 0;
  if (!cursor.empty()) {
    while (i < rs.size() && rs[i].id != cursor) ++i;
    i = i < rs.size() ? i + 1 : rs.size();
  }
  std::vector<Reply> out;
  for (; i < rs.size() && out.size() < size_t(kReplyPage); ++i) out.push_back(rs[i]);
  next = i < rs.size() && !out.empty() ? out.back().id : "";
  return out;
}

void FakeFeedSource::command(const Command& c) {
  switch (c.type) {
    case CmdType::OpenFeed: {
      refreshFirst(false);
      bool loaded = lockedFeed().with([](FeedState& s) { return s.store.bookmarksLoaded(); });
      if (!loaded) loadBookmarkMap();
      break;
    }
    case CmdType::CloseFeed: break;  // the fake has no timed refresh to stop
    case CmdType::FeedMore: more(); break;
    case CmdType::FeedRefresh: refreshFirst(true); break;
    case CmdType::OpenEntry: openEntry(c); break;
    case CmdType::MoreReplies: fetchNewReplies(openPostId()); break;
    case CmdType::PostEntry: postEntry(c); break;
    case CmdType::PostReply: postReply(c); break;
    case CmdType::DeleteEntry: remove(c, false); break;
    case CmdType::DeleteReply: remove(c, true); break;
    case CmdType::EditEntry: editEntry(c); break;
    case CmdType::EditReply: editReply(c); break;
    case CmdType::FlagEntry:
    case CmdType::FlagReply: flag(); break;
    case CmdType::Bookmark: bookmark(c); break;
    case CmdType::Unbookmark: unbookmark(c); break;
    case CmdType::Watch: watch(c, true); break;
    case CmdType::Unwatch: watch(c, false); break;
    case CmdType::OpenWatched: openSide(false, c.n == 1); break;
    case CmdType::Attend: attend(c, true); break;
    case CmdType::Unattend: attend(c, false); break;
    case CmdType::OpenAttendees: openAttendees(c.a); break;
    case CmdType::OpenBookmarks: openSide(true, c.n == 1); break;
    case CmdType::OpenGuilds: openGuilds(); break;
    case CmdType::OpenGuild: openGuild(c.a); break;
    case CmdType::GuildThreadsMore: post(EvtType::SideListUpdated); break;  // one page
    case CmdType::CloseGuild: lockedFeed().with([](FeedState& s) { s.guilds.closeGuild(); }); break;
    case CmdType::OpenMembers: openMembers(c.a); break;
    case CmdType::PostGuildThread: postGuildThread(c); break;
    case CmdType::JoinGuild:
    case CmdType::LeaveGuild:
    case CmdType::PromoteGuild: guildMembership(c); break;
    case CmdType::OpenProfile: openProfile(c.a); break;
    case CmdType::Follow: follow(c, true); break;
    case CmdType::Unfollow: follow(c, false); break;
    case CmdType::Poke: poke(c); break;
    case CmdType::Block: setRelation(c, true, true); break;
    case CmdType::Unblock: setRelation(c, true, false); break;
    case CmdType::Mute: setRelation(c, false, true); break;
    case CmdType::Unmute: setRelation(c, false, false); break;
    case CmdType::OpenTopics: openTopics(); break;
    case CmdType::OpenGenres: openGenres(); break;
    case CmdType::OpenTopic:
      if (c.n == 1) post(EvtType::SideListUpdated);  // one page
      else openTopic(c.a);
      break;
    case CmdType::OpenUserPosts:
      if (c.n == 1) post(EvtType::SideListUpdated);  // one page
      else openUserPosts(c.a);
      break;
    case CmdType::OpenJukebox:
      if (c.n == 1) post(EvtType::SideListUpdated);  // one page
      else openJukebox(c.a);
      break;
    case CmdType::OpenFeedTab:
      if (c.a == "more") post(EvtType::SideListUpdated);  // one page
      else openFeedTab();
      break;
    case CmdType::OpenUserReplies: post(EvtType::UserRepliesUpdated, "", 0, false); break;
    case CmdType::OpenUserGuilds: post(EvtType::UserGuildsUpdated, "", 0, false); break;
    case CmdType::OpenBlocks: openBlocks(); break;
    case CmdType::OpenAccount: post(EvtType::AccountLoaded); break;  // everything on
    case CmdType::SaveAccount: post(EvtType::AccountSaved, "Not in the demo", 0, false); break;
    case CmdType::PinEntry:
      lockedPeople().with([&](PeopleState& s) {
        s.pinned = c.a;
        if (s.loaded && s.profile.username == c.b) s.profile.pinnedPostId = c.a;
      });
      banner(c.a.empty() ? "Unpinned" : "Pinned to your profile", true);
      post(EvtType::ProfileUpdated);
      break;
    case CmdType::SaveProfile: post(EvtType::ProfileSaved, "Not in the demo", 0, false); break;
    case CmdType::OpenNotes: post(EvtType::NotesUpdated); break;  // no notes in the demo
    case CmdType::OpenNote: post(EvtType::NoteUpdated, "", 0, false); break;
    case CmdType::OpenNoteHistory: post(EvtType::NoteHistoryUpdated, "", 0, false); break;
    case CmdType::SaveNote: post(EvtType::NoteSaved, "Not in the demo", 0, false); break;
    case CmdType::DeleteNote: post(EvtType::NoteDeleted, "Not in the demo", 0, false); break;
#if RC_FEAT_PROGRAMS
    case CmdType::OpenPrograms:
    case CmdType::MorePrograms: openPrograms(); break;
    case CmdType::OpenProgram: openProgram(c.a, int(c.n)); break;
#endif
#if RC_FEAT_SEARCH
    case CmdType::Search: search(c.a); break;
    case CmdType::SearchMore: searchMore(c.a); break;
    case CmdType::CloseSearch: lockedSearch().with([](SearchState& s) { s = SearchState{}; }); break;
#endif
    default: break;
  }
}

// ---- feed list ----

void FakeFeedSource::refreshFirst(bool reloadBookmarks) {
  std::string next;
  std::vector<Entry> page = feedPage("", next);
  lockedFeed().with([&](FeedState& s) {
    s.store.mergeFirstPage(std::move(page), next);
    s.loading = false;
  });
  post(EvtType::FeedUpdated);
  if (reloadBookmarks) loadBookmarkMap();
}

void FakeFeedSource::more() {
  std::string cursor = lockedFeed().with([](FeedState& s) { return s.store.feedCursor(); });
  if (!cursor.empty()) {
    std::string next;
    std::vector<Entry> page = feedPage(cursor, next);
    lockedFeed().with([&](FeedState& s) { s.store.appendPage(std::move(page), next); });
  }
  post(EvtType::FeedUpdated);
}

void FakeFeedSource::loadBookmarkMap() {
  std::vector<Bookmark> all;
  {
    std::lock_guard<std::mutex> g(mu_);
    all = bookmarks_;
  }
  lockedFeed().with([&](FeedState& s) { s.store.setBookmarks(all); });
  post(EvtType::FeedUpdated);
}

// ---- entry and replies ----

void FakeFeedSource::openEntry(const Command& c) {
  if (!c.b.empty()) {
    lockedFeed().with([&](FeedState& s) {
      auto& n = s.notices;
      n.erase(std::remove_if(n.begin(), n.end(), [&](const FeedNotice& x) { return x.id == c.b; }),
              n.end());
    });
  }
  Entry entry;
  bool found;
  {
    std::lock_guard<std::mutex> g(mu_);
    Entry* e = findEntry(c.a);
    found = e != nullptr;
    if (found) entry = *e;
  }
  if (!found) {
    banner("Entry gone");
    post(EvtType::EntryUpdated, "", 0, false);
    return;
  }
  lockedFeed().with([&](FeedState& s) { s.store.openEntry(std::move(entry)); });
  post(EvtType::EntryUpdated);

  std::string next;
  std::vector<Reply> page = replyPage(c.a, "", next);
  lockedFeed().with([&](FeedState& s) { s.store.appendReplies(std::move(page), next); });
  post(EvtType::RepliesLoaded);

  bool watching;
  {
    std::lock_guard<std::mutex> g(mu_);
    watching = std::find(watched_.begin(), watched_.end(), c.a) != watched_.end();
  }
  Attendance attendance;
  {
    std::lock_guard<std::mutex> g(mu_);
    if (const Entry* e = findEntry(c.a); e && e->hasEvent) attendance = attendanceOf(c.a);
  }
  lockedFeed().with([&](FeedState& s) {
    s.store.setWatching(watching);
    s.store.setAttendance(attendance);
    s.loading = false;
  });
  post(EvtType::EntryUpdated);
}

// Replies after the held ones: from the cursor, else from the newest held.
void FakeFeedSource::fetchNewReplies(const std::string& postId) {
  if (postId.empty()) return;
  std::string cursor =
      lockedFeed().with([](FeedState& s) { return s.store.repliesResumeCursor(); });
  std::string next;
  std::vector<Reply> page = replyPage(postId, cursor, next);
  lockedFeed().with([&](FeedState& s) {
    const Entry* open = s.store.entry();
    if (open && open->id == postId) s.store.appendReplies(std::move(page), next);
  });
  post(EvtType::RepliesLoaded);
}

// ---- writes (each from a key press, never retried) ----

void FakeFeedSource::postEntry(const Command& c) {
  JsonDocument doc;
  EntryDraft d;
  if (!deserializeJson(doc, c.a)) {
    d.body = doc["content"] | "";
    d.title = doc["title"] | "";
    d.cw = doc["contentWarning"] | "";
    d.isPublic = doc["isPublic"] | false;
    d.nsfw = doc["isNSFW"] | false;
    d.noReplies = doc["repliesDisabled"] | false;
    for (JsonVariantConst t : doc["topics"].as<JsonArrayConst>()) {
      if (!d.topics.empty()) d.topics += ",";
      d.topics += t.as<const char*>() ? t.as<const char*>() : "";
    }
  }
  std::string why = validateDraft(d);
  if (!why.empty()) {
    post(EvtType::EntryPosted, why, 400, false);
    return;
  }
  std::string id;
  {
    std::lock_guard<std::mutex> g(mu_);
    if (limited(entryL_, why)) {
      post(EvtType::EntryPosted, why, 429, false);
      return;
    }
    Entry e;
    e.id = "n" + std::to_string(++seq_);
    e.slug = e.id;
    e.author = kSelf;
    e.title = d.title;
    e.body = d.body;
    e.contentWarning = d.cw;
    e.topics = splitTopics(d.topics);
    e.isPublic = d.isPublic;
    e.nsfw = d.nsfw;
    e.repliesDisabled = d.noReplies;
    e.createdMs = epochMs();
    if (doc["event"].is<JsonObjectConst>()) {
      why = applyEvent(doc["event"], e, e.createdMs);
      if (!why.empty()) {
        post(EvtType::EntryPosted, why, 400, false);
        return;
      }
    }
    replies_[e.id];
    id = e.id;
    entries_.insert(entries_.begin(), std::move(e));
  }
  post(EvtType::EntryPosted, id);
}

void FakeFeedSource::postReply(const Command& c) {
  JsonDocument doc;
  std::string postId, body, parentId;
  if (!deserializeJson(doc, c.a)) {
    postId = doc["postId"] | "";
    body = doc["content"] | "";
    parentId = doc["parentReplyId"] | "";
  }
  EntryDraft d;
  d.body = body;
  std::string why = validateDraft(d);
  if (!why.empty()) {
    post(EvtType::FeedWriteDone, why, 400, false);
    return;
  }
  {
    std::lock_guard<std::mutex> g(mu_);
    if (limited(replyL_, why)) {
      post(EvtType::FeedWriteDone, why, 429, false);
      return;
    }
    Entry* e = findEntry(postId);
    if (!e || e->deleted) {
      post(EvtType::FeedWriteDone, "Entry gone", 404, false);
      return;
    }
    Reply r;
    r.id = postId + "-m" + std::to_string(++seq_);
    r.postId = postId;
    r.author = kSelf;
    r.body = body;
    r.createdMs = epochMs();
    if (!parentId.empty()) {
      if (Reply* p = findReply(parentId)) {
        r.parentId = parentId;
        r.parentAuthor = p->author;
      }
    }
    replies_[postId].push_back(std::move(r));
    ++e->replies;
  }
  post(EvtType::FeedWriteDone);
  fetchNewReplies(openPostId());
}

void FakeFeedSource::remove(const Command& c, bool reply) {
  std::string why;
  {
    std::lock_guard<std::mutex> g(mu_);
    if (limited(deleteL_, why)) {
      banner(why);
      return;
    }
    if (reply) {
      Reply* r = findReply(c.a);
      if (!r) why = "Not found";
      else if (r->author != kSelf) why = "Not allowed";
      else r->deleted = true;
    } else {
      Entry* e = findEntry(c.a);
      if (!e) why = "Not found";
      else if (e->author != kSelf) why = "Not allowed";
      else e->deleted = true;
    }
  }
  if (!why.empty()) {
    banner(why);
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

void FakeFeedSource::editEntry(const Command& c) {
  JsonDocument doc;
  if (deserializeJson(doc, c.b)) {
    post(EvtType::EntryEdited, "Bad request", 400, false);
    return;
  }
  std::string why;
  {
    std::lock_guard<std::mutex> g(mu_);
    Entry* e = findEntry(c.a);
    if (limited(editL_, why)) {
    } else if (!e || e->deleted) {
      why = "Gone";
    } else if (e->author != kSelf || !editWindowOpen(e->createdMs, epochMs())) {
      why = "Can't edit: supporters only, within 5 minutes";
    } else {
      e->body = doc["content"] | e->body.c_str();
      if (doc["title"].is<const char*>()) e->title = doc["title"].as<const char*>();
      if (doc["topics"].is<JsonArray>()) {
        e->topics.clear();
        for (JsonVariant t : doc["topics"].as<JsonArray>()) e->topics.push_back(t.as<const char*>());
      }
      if (doc["contentWarning"].is<const char*>())
        e->contentWarning = doc["contentWarning"].as<const char*>();
      if (doc["isPublic"].is<bool>()) e->isPublic = doc["isPublic"];
      if (doc["isNSFW"].is<bool>()) e->nsfw = doc["isNSFW"];
      if (hasKey(doc, "event")) {
        Entry next = *e;
        why = applyEvent(doc["event"], next, epochMs());
        if (why.empty()) *e = std::move(next);
      }
      if (why.empty()) e->edited = true;
    }
  }
  if (!why.empty()) {
    post(EvtType::EntryEdited, why, 403, false);
    return;
  }
  post(EvtType::EntryEdited, c.a);
}

void FakeFeedSource::editReply(const Command& c) {
  std::string why = validateReply(c.b);
  if (why.empty()) {
    std::lock_guard<std::mutex> g(mu_);
    Reply* r = findReply(c.a);
    if (limited(editL_, why)) {
    } else if (!r || r->deleted) {
      why = "Gone";
    } else if (r->author != kSelf || !editWindowOpen(r->createdMs, epochMs())) {
      why = "Can't edit: supporters only, within 5 minutes";
    } else {
      r->body = c.b;
      r->edited = true;
    }
  }
  if (!why.empty()) {
    post(EvtType::FeedWriteDone, why, 403, false);
    return;
  }
  lockedFeed().with([&](FeedState& s) { s.store.editReply(c.a, c.b); });
  post(EvtType::FeedWriteDone);
  post(EvtType::RepliesLoaded);
}

void FakeFeedSource::flag() {
  std::string why;
  {
    std::lock_guard<std::mutex> g(mu_);
    if (limited(flagL_, why)) {
      banner(why);
      return;
    }
  }
  banner("Reported", true);
}

void FakeFeedSource::bookmark(const Command& c) {
  Bookmark b;
  {
    std::lock_guard<std::mutex> g(mu_);
    std::string why;
    if (limited(bookmarkL_, why)) {
      banner(why);
      return;
    }
    const std::string& target = c.b.empty() ? c.a : c.b;
    for (const auto& x : bookmarks_) {
      if ((c.b.empty() ? x.postId : x.replyId) == target) b = x;
    }
    if (b.id.empty()) {
      b = c.b.empty() ? Bookmark{"b" + std::to_string(++seq_), c.a, ""}
                      : Bookmark{"b" + std::to_string(++seq_), "", c.b};
      bookmarks_.insert(bookmarks_.begin(), b);
    }
  }
  lockedFeed().with([&](FeedState& s) { s.store.addBookmark(b); });
  post(EvtType::EntryUpdated);
  post(EvtType::FeedUpdated);
}

void FakeFeedSource::unbookmark(const Command& c) {
  std::string bookmarkId =
      lockedFeed().with([&](FeedState& s) { return s.store.bookmarkIdFor(c.a); });
  if (bookmarkId.empty()) {
    banner("Bookmarks not loaded yet");
    loadBookmarkMap();
    post(EvtType::EntryUpdated);
    return;
  }
  {
    std::lock_guard<std::mutex> g(mu_);
    std::string why;
    if (limited(bookmarkL_, why)) {
      banner(why);
      return;
    }
    auto& v = bookmarks_;
    v.erase(std::remove_if(v.begin(), v.end(), [&](const Bookmark& b) { return b.id == bookmarkId; }),
            v.end());
  }
  lockedFeed().with([&](FeedState& s) { s.store.removeBookmark(c.a); });
  post(EvtType::EntryUpdated);
  post(EvtType::FeedUpdated);
}

void FakeFeedSource::watch(const Command& c, bool on) {
  {
    std::lock_guard<std::mutex> g(mu_);
    std::string why;
    if (limited(watchL_, why)) {
      banner(why);
      return;
    }
    auto& v = watched_;
    v.erase(std::remove(v.begin(), v.end(), c.a), v.end());
    if (on) v.insert(v.begin(), c.a);
  }
  lockedFeed().with([&](FeedState& s) {
    const Entry* open = s.store.entry();
    if (open && open->id == c.a) s.store.setWatching(on);
  });
  post(EvtType::EntryUpdated);
}

// ---- Events ----

Attendance FakeFeedSource::attendanceOf(const std::string& postId) {
  Attendance a;
  const Entry* e = findEntry(postId);
  if (!e) return a;
  const auto& v = attendees_[postId];
  a.known = true;
  a.attending = std::find(v.begin(), v.end(), kSelf) != v.end();
  a.count = int(v.size());
  const int64_t closes = e->event.endMs >= 0 ? e->event.endMs : e->event.startMs;
  a.open = e->hasEvent && epochMs() < closes;
  return a;
}

void FakeFeedSource::attend(const Command& c, bool on) {
  Attendance a;
  {
    std::lock_guard<std::mutex> g(mu_);
    const Entry* e = findEntry(c.a);
    if (!e) {
      banner("Entry gone");
      return;
    }
    if (!e->hasEvent) {
      banner("No event on this entry");
      return;
    }
    std::string why;
    if (limited(attendL_, why)) {
      banner(why);
      return;
    }
    if (on && !attendanceOf(c.a).open) {
      banner("Attendance has closed");
      return;
    }
    auto& v = attendees_[c.a];
    v.erase(std::remove(v.begin(), v.end(), std::string(kSelf)), v.end());
    if (on) v.push_back(kSelf);
    a = attendanceOf(c.a);
  }
  lockedFeed().with([&](FeedState& s) {
    const Entry* open = s.store.entry();
    if (open && open->id == c.a) s.store.setAttendance(a);
  });
  banner(on ? "You're going" : "Not going", true);
  post(EvtType::EntryUpdated);
}

void FakeFeedSource::openAttendees(const std::string& postId) {
  std::vector<std::string> names;
  {
    std::lock_guard<std::mutex> g(mu_);
    auto it = attendees_.find(postId);
    if (it != attendees_.end()) names = it->second;
  }
  lockedFeed().with([&](FeedState& s) {
    const Entry* open = s.store.entry();
    if (open && open->id == postId) s.store.setAttendees(std::move(names), "", false);
  });
  post(EvtType::AttendeesUpdated);
}

// ---- Watched and Bookmarks lists ----

// Pages of kSidePage items; the cursor is the index of the next item. Reply
// bookmarks resolve to their entry, and entries already listed are skipped.
void FakeFeedSource::openSide(bool bookmarks, bool append) {
  std::string cursor;
  std::set<std::string> held;
  if (append) {
    lockedFeed().with([&](FeedState& s) {
      cursor = s.store.sideCursor();
      for (const auto& e : s.store.sideList()) held.insert(e.id);
    });
    if (cursor.empty()) {
      post(EvtType::SideListUpdated);
      return;
    }
  }
  std::vector<Entry> entries;
  std::vector<std::string> replyIds;
  std::vector<Bookmark> marks;
  std::string next;
  {
    std::lock_guard<std::mutex> g(mu_);
    size_t start = cursor.empty() ? 0 : size_t(strtoul(cursor.c_str(), nullptr, 10));
    size_t total = bookmarks ? bookmarks_.size() : watched_.size();
    size_t end = std::min(total, start + kSidePage);
    for (size_t i = start; i < end; ++i) {
      std::string postId, replyId;
      if (bookmarks) {
        const Bookmark& b = bookmarks_[i];
        marks.push_back(b);
        postId = b.postId;
        replyId = b.replyId;
        if (postId.empty()) findReply(b.replyId, &postId);
      } else {
        postId = watched_[i];
      }
      if (postId.empty() || !held.insert(postId).second) continue;
      if (const Entry* e = findEntry(postId)) {
        entries.push_back(*e);
        replyIds.push_back(replyId);
      }
    }
    next = end < total ? std::to_string(end) : "";
  }
  lockedFeed().with([&](FeedState& s) {
    for (const auto& b : marks) s.store.addBookmark(b);
    s.store.setSideList(std::move(entries), next, append, std::move(replyIds));
    s.loading = false;
  });
  post(EvtType::SideListUpdated);
}

// ---- guilds ----

FakeGuild* FakeFeedSource::findGuild(const std::string& slug) {
  for (auto& g : guilds_)
    if (g.info.slug == slug) return &g;
  return nullptr;
}

Guild FakeFeedSource::guildView(const FakeGuild& fg) {
  Guild g = fg.info;
  g.members = int(fg.members.size());
  g.apprentices = 0;
  g.role = "";
  for (const auto& m : mine_) {
    if (m.slug != g.slug) continue;
    g.role = m.role;
    if (m.role == "apprentice") ++g.apprentices;
    else ++g.members;
  }
  return g;
}

std::vector<MyGuild> FakeFeedSource::mineCopy() {
  std::lock_guard<std::mutex> g(mu_);
  return mine_;
}

void FakeFeedSource::openGuilds() {
  std::vector<Guild> all;
  {
    std::lock_guard<std::mutex> g(mu_);
    for (const auto& fg : guilds_) all.push_back(guildView(fg));
  }
  std::vector<MyGuild> mine = mineCopy();
  lockedFeed().with([&](FeedState& s) {
    s.guilds.setMine(std::move(mine));
    s.guilds.setBrowse(std::move(all), "", true);
    s.loading = false;
  });
  post(EvtType::GuildsUpdated);
}

void FakeFeedSource::openGuild(const std::string& slug) {
  Guild info;
  std::vector<Entry> threads;
  bool found;
  {
    std::lock_guard<std::mutex> g(mu_);
    const FakeGuild* fg = findGuild(slug);
    found = fg != nullptr;
    if (found) {
      info = guildView(*fg);
      threads = fg->threads;
    }
  }
  if (!found) {
    lockedFeed().with([](FeedState& s) { s.loading = false; });
    banner("Guild not found");
    post(EvtType::GuildUpdated, "", 404, false);
    return;
  }
  std::vector<MyGuild> mine = mineCopy();
  lockedFeed().with([&](FeedState& s) {
    s.guilds.setMine(std::move(mine));
    s.guilds.openGuild(std::move(info));
    s.store.setSideList({}, "", false);
  });
  post(EvtType::GuildUpdated);
  lockedFeed().with([&](FeedState& s) {
    s.store.setSideList(std::move(threads), "", false);
    s.loading = false;
  });
  post(EvtType::SideListUpdated);
}

void FakeFeedSource::openMembers(const std::string& slug) {
  std::vector<Member> members;
  {
    std::lock_guard<std::mutex> g(mu_);
    if (const FakeGuild* fg = findGuild(slug)) members = fg->members;
  }
  lockedFeed().with([&](FeedState& s) {
    s.guilds.appendMembers(std::move(members), "", true);
    s.loading = false;
  });
  post(EvtType::MembersUpdated);
}

void FakeFeedSource::postGuildThread(const Command& c) {
  JsonDocument doc;
  EntryDraft d;
  if (!deserializeJson(doc, c.b)) {
    d.body = doc["content"] | "";
    d.title = doc["title"] | "";
    d.isPublic = true;
    for (JsonVariantConst t : doc["topics"].as<JsonArrayConst>()) {
      if (!d.topics.empty()) d.topics += ",";
      d.topics += t.as<const char*>() ? t.as<const char*>() : "";
    }
  }
  std::string why = validateDraft(d);
  if (!why.empty()) {
    post(EvtType::EntryPosted, why, 400, false);
    return;
  }
  std::string id;
  {
    std::lock_guard<std::mutex> g(mu_);
    FakeGuild* fg = findGuild(c.a);
    if (!fg) {
      post(EvtType::EntryPosted, "Guild not found", 404, false);
      return;
    }
    if (limited(entryL_, why)) {
      post(EvtType::EntryPosted, why, 429, false);
      return;
    }
    Entry e;
    e.id = "n" + std::to_string(++seq_);
    e.slug = e.id;
    e.guildSlug = c.a;
    e.author = kSelf;
    e.title = d.title;
    e.body = d.body;
    e.topics = splitTopics(d.topics);
    e.isPublic = true;
    e.createdMs = epochMs();
    if (doc["event"].is<JsonObjectConst>()) {
      why = applyEvent(doc["event"], e, e.createdMs);
      if (!why.empty()) {
        post(EvtType::EntryPosted, why, 400, false);
        return;
      }
    }
    replies_[e.id];
    id = e.id;
    fg->threads.insert(fg->threads.begin(), std::move(e));
  }
  post(EvtType::EntryPosted, id);
}

void FakeFeedSource::guildMembership(const Command& c) {
  std::string name = lockedFeed().with([&](FeedState& s) {
    const Guild* g = s.guilds.guild();
    if (g && g->slug == c.a && !g->name.empty()) return g->name;
    const MyGuild* m = s.guilds.myGuild(c.a);
    if (m && !m->name.empty()) return m->name;
    return c.a;
  });
  std::string text, why;
  int code = 0;
  {
    std::lock_guard<std::mutex> g(mu_);
    FakeGuild* fg = findGuild(c.a);
    auto mine = std::find_if(mine_.begin(), mine_.end(),
                             [&](const MyGuild& m) { return m.slug == c.a; });
    if (limited(membershipL_, why)) {
      code = 429;
      text = why;
    } else if (!fg) {
      code = 404;
      text = "Guild not found";
    } else if (c.type == CmdType::JoinGuild) {
      if (mine != mine_.end()) {
        code = 409;
        text = "You are already in this guild";
      } else if (std::count_if(mine_.begin(), mine_.end(),
                               [](const MyGuild& m) { return m.role == "apprentice"; }) >= 5) {
        code = 409;
        text = "You can hold at most five apprenticeships";
      } else {
        mine_.push_back(MyGuild{fg->info.slug, fg->info.name, fg->info.icon, "apprentice"});
        text = "Joined as apprentice";
      }
    } else if (mine == mine_.end()) {
      code = 404;
      text = "Guild not found";
    } else if (c.type == CmdType::LeaveGuild) {
      mine_.erase(mine);
      text = "Left " + name;
    } else {
      for (auto& m : mine_)
        if (m.role == "member") m.role = "apprentice";
      mine->role = "member";
      text = name + " is now your guild";
    }
  }
  if (code) {
    post(EvtType::GuildWriteDone, text, code, false);
    return;
  }
  post(EvtType::GuildWriteDone, text);

  std::vector<MyGuild> mine = mineCopy();
  std::string open = lockedFeed().with([](FeedState& s) {
    const Guild* g = s.guilds.guild();
    return g ? g->slug : std::string();
  });
  Guild info;
  bool reopen = false;
  if (!open.empty()) {
    std::lock_guard<std::mutex> g(mu_);
    if (const FakeGuild* fg = findGuild(open)) {
      info = guildView(*fg);
      reopen = true;
    }
  }
  lockedFeed().with([&](FeedState& s) {
    s.guilds.setMine(std::move(mine));
    const Guild* cur = s.guilds.guild();
    if (reopen && cur && cur->slug == open) s.guilds.openGuild(std::move(info));
  });
  post(EvtType::GuildsUpdated);
  post(EvtType::GuildUpdated);
}

// ---- the 90 s reply notice on entry 1 ----

// Runs on the esp_timer task, never inside lockedFeed().with(): a new reply
// lands on entry 1, then either shows (entry 1 open) or raises an alert.
void FakeFeedSource::notice() {
  static const char* lines[] = {
      "welcome to the feed!",
      "the m9 looks so cute, how is the keyboard?",
      "replying from my own handheld",
      "nice. what font is that?",
  };
  const std::string postId = "p01";
  std::string who, text, noticeId;
  bool first = false;
  {
    std::lock_guard<std::mutex> g(mu_);
    Entry* e = findEntry(postId);
    if (!e || e->deleted) return;
    int k = noticeN_++;
    first = k == 0;
    who = kNicks[(k * 4 + 1) % 11];
    text = lines[k % 4];
    Reply r;
    r.id = postId + "-n" + std::to_string(++seq_);
    r.postId = postId;
    r.author = who;
    r.body = text;
    r.createdMs = epochMs();
    replies_[postId].push_back(std::move(r));
    ++e->replies;
    noticeId = "fn" + std::to_string(seq_);
  }
  if (openPostId() == postId) {
    fetchNewReplies(postId);
    return;
  }
  std::string preview = text;
  truncateCodePoints(preview, kPreviewCodePoints);
  std::string alert = "@" + who + " replied: " + preview;
  lockedFeed().with([&](FeedState& s) {
    s.notices.push_back(FeedNotice{noticeId, postId, alert, epochMs()});
    if (first) {
      FeedNotice gift{noticeId + "-you", "", "You're a supporter now: thanks for keeping the lights on", epochMs()};
      gift.account = true;
      s.notices.push_back(std::move(gift));
    }
    if (s.notices.size() > kMaxNotices) s.notices.erase(s.notices.begin());
  });
  // The UI decides on the beep with its buzzer setting.
  post(EvtType::FeedAlert, alert, 1);
}

}  // namespace

FeedSource& feedSource() {
  static FakeFeedSource s;
  return s;
}

// ---- people ----

void FakeFeedSource::openProfile(const std::string& username) {
  if (username == "nobody") {
    post(EvtType::Banner, "No such user", 0, false);
    post(EvtType::ProfileUpdated, "", 404, false);
    return;
  }
  Profile p;
  p.userId = "id-" + username;
  p.username = username;
  unsigned h = 0;
  for (char c : username) h = h * 31 + static_cast<unsigned char>(c);
  if (username == kSelf) p.displayName = "Mike";
  p.bio = username == kSelf ? "Building **Monster for Cyberspace**."
                            : "Hello from @" + username + ". I mostly post at night.";
  p.serial = int(h % 900) + 100;
  p.createdMs = epochMs() - int64_t(h % 400 + 30) * 86400000LL;
  p.lastActiveMs = epochMs() - int64_t(h % 300) * kMin;
  p.publicPosts = 0;
  p.following = int(h % 40);
  p.supporter = h % 3 == 0;
  if (h % 2 == 0) {
    p.guildSlug = "night-owls";
    p.guildName = "Night Owls";
    p.guildIcon = "\xF0\x9F\xA6\x89";
  }
  if (h % 5 == 0) p.websiteUrl = "https://" + username + ".example";
  bool following;
  std::vector<std::string> mine, blocked, muted;
  {
    std::lock_guard<std::mutex> g(mu_);
    blocked.assign(blocked_.begin(), blocked_.end());
    muted.assign(muted_.begin(), muted_.end());
    for (const Entry& e : entries_)
      if (e.author == username) ++p.publicPosts;
    following = followed_.count(p.userId) > 0;
    for (const std::string& id : followed_) mine.push_back(id);
  }
  p.followers = int(h % 60) + (following ? 1 : 0);
  lockedPeople().with([&](PeopleState& s) {
    s.wanted = username;
    if (username == kSelf) p.pinnedPostId = s.pinned;
    s.profile = std::move(p);
    s.loaded = true;
    s.loading = false;
    s.blocked = std::move(blocked);
    s.muted = std::move(muted);
    s.follows.clear();
    std::vector<Follow> page;
    for (const std::string& id : mine) page.push_back(Follow{"f-" + id, "id-oumike", id});
    s.follows.addPage(page, "");
  });
  post(EvtType::ProfileUpdated);
}

void FakeFeedSource::follow(const Command& c, bool on) {
  std::string why;
  {
    std::lock_guard<std::mutex> g(mu_);
    bool already = followed_.count(c.a) > 0;
    if (on && already) why = "Already following @" + c.b;
    else if (!on && !already) why = "Not following @" + c.b;
    else if (!limited(on ? followL_ : unfollowL_, why)) {
      if (on) followed_.insert(c.a);
      else followed_.erase(c.a);
    }
  }
  if (!why.empty()) {
    post(EvtType::PeopleWriteDone, why, 0, false);
    return;
  }
  post(EvtType::PeopleWriteDone, (on ? "Following @" : "Unfollowed @") + c.b);
  openProfile(c.b);
}

void FakeFeedSource::openBlocks() {
  std::vector<UserRef> blocked, muted;
  {
    std::lock_guard<std::mutex> g(mu_);
    for (const std::string& n : blocked_) blocked.push_back(UserRef{"id-" + n, n});
    for (const std::string& n : muted_) muted.push_back(UserRef{"id-" + n, n});
  }
  lockedPeople().with([&](PeopleState& s) { s.blockRows = mergeBlockRows(blocked, muted); });
  post(EvtType::BlocksUpdated);
}

// Block and mute apply locally; a block ends my follow of them.
void FakeFeedSource::setRelation(const Command& c, bool block, bool on) {
  std::string why;
  {
    std::lock_guard<std::mutex> g(mu_);
    if (!limited(blockL_, why)) {
      std::set<std::string>& set = block ? blocked_ : muted_;
      if (on) set.insert(c.a);
      else set.erase(c.a);
      if (block && on) followed_.erase("id-" + c.a);
    }
  }
  if (!why.empty()) {
    post(EvtType::PeopleWriteDone, why, 0, false);
    return;
  }
  post(EvtType::PeopleWriteDone,
       std::string(on ? (block ? "Blocked @" : "Muted @") : (block ? "Unblocked @" : "Unmuted @")) + c.a);
  openProfile(c.a);
}

void FakeFeedSource::poke(const Command& c) {
  std::string why;
  if (c.a == kSelf) why = "Can't poke yourself";
  else if (c.a == "troll") why = "Can't poke @troll";
  if (why.empty()) {
    std::lock_guard<std::mutex> g(mu_);
    int64_t now = mono();
    int64_t wait = pokeL_.retryAfterMs(now);
    if (wait > 0) why = "Slow down: try in " + std::to_string((wait + 59999) / 60000) + "m";
    else pokeL_.tryAcquire(now);
  }
  if (!why.empty()) {
    post(EvtType::PeopleWriteDone, why, 0, false);
    return;
  }
  post(EvtType::PeopleWriteDone, "Poked @" + c.a);
}

void FakeFeedSource::openUserPosts(const std::string& username) {
  std::vector<Entry> entries;
  {
    std::lock_guard<std::mutex> g(mu_);
    for (const Entry& e : entries_)
      if (e.author == username && entries.size() < size_t(kSidePage)) entries.push_back(e);
  }
  lockedFeed().with([&](FeedState& s) {
    s.store.setSideList(std::move(entries), "", false);
    s.loading = false;
  });
  post(EvtType::SideListUpdated);
}

// Every Feed tab: the scripted entries by the users followed here (ids "id-<name>").
void FakeFeedSource::openFeedTab() {
  std::vector<Entry> entries;
  {
    std::lock_guard<std::mutex> g(mu_);
    for (const Entry& e : entries_)
      if (followed_.count("id-" + e.author)) entries.push_back(e);
  }
  lockedFeed().with([&](FeedState& s) {
    s.store.setSideList(std::move(entries), "", false);
    s.loading = false;
  });
  post(EvtType::SideListUpdated);
}

// Genres: counted from the scripted songs, most tracks first.
void FakeFeedSource::openGenres() {
  std::map<std::string, int> counts;
  {
    std::lock_guard<std::mutex> g(mu_);
    for (const Entry& e : entries_)
      if (!e.song.genre.empty()) ++counts[e.song.genre];
  }
  std::vector<Genre> genres;
  for (const auto& kv : counts) genres.push_back(Genre{kv.first, kv.first, kv.second});
  std::stable_sort(genres.begin(), genres.end(),
                   [](const Genre& a, const Genre& b) { return a.tracks > b.tracks; });
  lockedFeed().with([&](FeedState& s) {
    s.genres = std::move(genres);
    s.genresLoaded = true;
  });
  post(EvtType::GenresUpdated);
}

// Topics: counted from the scripted entries, most entries first.
void FakeFeedSource::openTopics() {
  std::map<std::string, int> counts;
  {
    std::lock_guard<std::mutex> g(mu_);
    for (const Entry& e : entries_)
      for (const auto& t : e.topics) ++counts[t];
  }
  std::vector<Topic> topics;
  for (const auto& kv : counts) topics.push_back(Topic{kv.first, kv.second});
  std::stable_sort(topics.begin(), topics.end(),
                   [](const Topic& a, const Topic& b) { return a.posts > b.posts; });
  lockedFeed().with([&](FeedState& s) {
    s.topics = std::move(topics);
    s.topicsLoaded = true;
  });
  post(EvtType::TopicsUpdated);
}

void FakeFeedSource::openJukebox(const std::string& genre) {
  std::vector<Entry> entries;
  {
    std::lock_guard<std::mutex> g(mu_);
    for (const Entry& e : entries_)
      if (!e.song.src.empty() && (genre.empty() || e.song.genre == genre)) entries.push_back(e);
  }
  lockedFeed().with([&](FeedState& s) {
    s.store.setSideList(std::move(entries), "", false);
    s.loading = false;
  });
  post(EvtType::SideListUpdated);
}

void FakeFeedSource::openTopic(const std::string& name) {
  std::vector<Entry> entries;
  {
    std::lock_guard<std::mutex> g(mu_);
    for (const Entry& e : entries_) {
      if (entries.size() >= size_t(kSidePage)) break;
      if (std::find(e.topics.begin(), e.topics.end(), name) != e.topics.end()) entries.push_back(e);
    }
  }
  lockedFeed().with([&](FeedState& s) {
    s.store.setSideList(std::move(entries), "", false);
    s.loading = false;
  });
  post(EvtType::SideListUpdated);
}

#if RC_FEAT_PROGRAMS
// ---- programs: two made-up ones, one page ----

void FakeFeedSource::openPrograms() {
  const int64_t now = int64_t(time(nullptr)) * 1000;
  std::vector<ProgramInfo> list{
      {"demo-hello", "hello", "neon", "Greets whoever runs it", "term", 2, now - 3600000},
      {"demo-dice", "dice", "pixel", "Rolls dice in the browser terminal", "web", 1, now - 86400000},
  };
  lockedPrograms().with([&](ProgramsState& s) {
    s.list = std::move(list);
    s.cursor.clear();
    s.loaded = true;
    s.loading = false;
  });
  post(EvtType::ProgramsLoaded);
}

void FakeFeedSource::openProgram(const std::string& id, int release) {
  ProgramSource src;
  lockedPrograms().with([&](ProgramsState& s) {
    for (const auto& p : s.list)
      if (p.id == id) src.info = p;
  });
  if (src.info.id.empty()) {
    post(EvtType::ProgramLoaded, id + "\n" + std::to_string(release), 404, false);
    return;
  }
  if (release > 0) src.info.release = release;
  src.text = src.info.runtime == "term"
                 ? "export default async (p) => {\n\tp.print('hello, ' + (p.args[0] || 'cyberspace'))\n\treturn 0\n}\n"
                 : "export default {\n\tname: 'dice',\n\tdescription: 'Rolls dice',\n\trun(ctx, args) {\n"
                   "\t\tctx.print(String(1 + Math.floor(Math.random() * 6)))\n\t},\n}\n";
  src.bytes = src.text.size();
  lockedPrograms().with([&](ProgramsState& s) {
    s.open = std::move(src);
    s.openRelease = release;
  });
  post(EvtType::ProgramLoaded, id + "\n" + std::to_string(release));
}
#endif

#if RC_FEAT_SEARCH
// ---- search: a case-blind match over the script, every hit on one page ----

namespace {
std::string lower(std::string s) {
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
  return s;
}
std::string firstLineOf(const std::string& body) {
  std::string s = body.substr(0, body.find('\n'));
  truncateUtf8(s, kSearchLineMax);
  return s;
}
}  // namespace

void FakeFeedSource::searchHits(const std::string& q, std::vector<SearchHit>& users,
                                std::vector<SearchHit>& posts, std::vector<SearchHit>& replies) {
  const std::string lq = lower(q);
  auto has = [&](const std::string& s) { return lower(s).find(lq) != std::string::npos; };
  std::set<std::string> seen;
  auto person = [&](const std::string& u) {
    if (!u.empty() && has(u) && seen.insert(u).second) {
      SearchHit h;
      h.kind = SearchKind::User;
      h.user = u;
      users.push_back(h);
    }
  };
  std::lock_guard<std::mutex> g(mu_);
  for (const Entry& e : entries_) {
    person(e.author);
    if (!has(e.title) && !has(e.body)) continue;
    SearchHit h;
    h.kind = SearchKind::Post;
    h.id = e.id;
    h.user = e.author;
    h.title = e.title;
    h.line = firstLineOf(e.body);
    h.createdMs = e.createdMs;
    h.replies = int(replies_[e.id].size());
    posts.push_back(h);
  }
  for (auto& [pid, rs] : replies_)
    for (const Reply& r : rs) {
      person(r.author);
      if (!has(r.body)) continue;
      SearchHit h;
      h.kind = SearchKind::Reply;
      h.id = r.id;
      h.postId = pid;
      h.user = r.author;
      h.line = firstLineOf(r.body);
      h.createdMs = r.createdMs;
      replies.push_back(h);
    }
}

void FakeFeedSource::search(const std::string& typed) {
  const std::string q = searchQuery(typed);
  if (!searchQueryOk(q)) {
    banner("Type something to search for");
    post(EvtType::SearchUpdated, "all", 0, false);
    return;
  }
  std::vector<SearchHit> users, posts, replies;
  searchHits(q, users, posts, replies);
  for (auto* v : {&users, &posts, &replies})
    if (v->size() > 8) v->resize(8);
  lockedSearch().with([&](SearchState& s) {
    s.query = q;
    s.users = std::move(users);
    s.posts = std::move(posts);
    s.replies = std::move(replies);
    s.searched = true;
    s.loading = false;
  });
  post(EvtType::SearchUpdated, "all");
}

void FakeFeedSource::searchMore(const std::string& type) {
  const std::string q = lockedSearch().with([](SearchState& s) { return s.query; });
  std::vector<SearchHit> users, posts, replies;
  if (!q.empty()) searchHits(q, users, posts, replies);
  std::vector<SearchHit>& got = type == "users" ? users : type == "replies" ? replies : posts;
  lockedSearch().with([&](SearchState& s) {
    s.listType = type;
    s.list = std::move(got);
    s.cursor.clear();
    s.listLoaded = true;
    s.loading = false;
  });
  post(EvtType::SearchUpdated, type);
}
#endif

}  // namespace rc

#endif

#endif  // RC_FEAT_ENTRIES
