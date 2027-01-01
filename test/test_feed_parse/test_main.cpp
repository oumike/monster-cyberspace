#include <unity.h>

#include <string>
#include <vector>

#include "../fixtures/feed_fixtures.h"
#include "feed/feed_parse.h"
#include "feed/feed_tab.h"

using namespace rc;

void setUp() {}
void tearDown() {}

void test_iso_ms() {
  TEST_ASSERT_EQUAL_INT64(1774606321516LL, parseIsoMs("2026-03-27T10:12:01.516Z"));
  TEST_ASSERT_EQUAL_INT64(1774606321000LL, parseIsoMs("2026-03-27T10:12:01Z"));
  TEST_ASSERT_EQUAL_INT64(-1, parseIsoMs("yesterday"));
  TEST_ASSERT_EQUAL_INT64(0, parseIsoMs("1970-01-01T00:00:00Z"));
  TEST_ASSERT_EQUAL_INT64(-1, parseIsoMs("2026-13-27T10:12:01Z"));
  TEST_ASSERT_EQUAL_INT64(-1, parseIsoMs(""));
}

void test_parse_feed_page() {
  std::vector<Entry> v;
  std::string cursor;
  TEST_ASSERT_TRUE(parseFeedPage(fx::kFeedPage, v, cursor));
  TEST_ASSERT_EQUAL(3, (int)v.size());
  TEST_ASSERT_EQUAL_STRING("p3", cursor.c_str());
  TEST_ASSERT_EQUAL_STRING("p1", v[0].id.c_str());
  TEST_ASSERT_EQUAL_STRING("tardibyte", v[0].author.c_str());
  TEST_ASSERT_EQUAL_STRING("u1", v[0].authorId.c_str());
  TEST_ASSERT_EQUAL_STRING("first entry", v[0].body.c_str());
  TEST_ASSERT_EQUAL(2, v[0].replies);
  TEST_ASSERT_TRUE(v[0].isPublic);
  TEST_ASSERT_FALSE(v[0].nsfw);
  TEST_ASSERT_EQUAL_INT64(1774606321516LL, v[0].createdMs);
  const Entry& e = v[1];
  TEST_ASSERT_EQUAL_STRING("On spiders", e.title.c_str());
  TEST_ASSERT_EQUAL_STRING("on-spiders", e.slug.c_str());
  TEST_ASSERT_EQUAL(2, (int)e.topics.size());
  TEST_ASSERT_EQUAL_STRING("linux", e.topics[1].c_str());
  TEST_ASSERT_TRUE(e.nsfw);
  TEST_ASSERT_EQUAL_STRING("spiders", e.contentWarning.c_str());
  TEST_ASSERT_FALSE(e.edited);
  TEST_ASSERT_FALSE(e.repliesDisabled);
  TEST_ASSERT_EQUAL_STRING("synths", v[2].guildSlug.c_str());

  v.clear();
  cursor = "stale";
  TEST_ASSERT_TRUE(parseFeedPage(fx::kFeedLast, v, cursor));
  TEST_ASSERT_EQUAL(1, (int)v.size());
  TEST_ASSERT_EQUAL_STRING("", cursor.c_str());
}

void test_parse_entry_attachments_and_edit() {
  Entry e;
  TEST_ASSERT_TRUE(parseEntry(fx::kEntry, e));
  TEST_ASSERT_EQUAL_STRING("p5", e.id.c_str());
  TEST_ASSERT_TRUE(e.edited);
  TEST_ASSERT_TRUE(e.repliesDisabled);
  TEST_ASSERT_FALSE(e.truncated);
  TEST_ASSERT_EQUAL(2, (int)e.attachments.size());
  TEST_ASSERT_EQUAL_STRING("[song] Boards \xE2\x80\x93 Roygbiv", e.attachments[0].c_str());
  TEST_ASSERT_EQUAL_STRING("[img]", e.attachments[1].c_str());
}

void test_parse_song() {
  Entry e;
  TEST_ASSERT_TRUE(parseEntry("{\"data\":{\"postId\":\"p1\",\"attachments\":[{\"type\":\"image\",\"src\":\"i\"},"
                              "{\"type\":\"audio\",\"src\":\"https://youtu.be/x\",\"artist\":\"A\",\"title\":\"T\","
                              "\"genre\":\"ambient\"}]}}", e));
  TEST_ASSERT_EQUAL_STRING("A", e.song.artist.c_str());
  TEST_ASSERT_EQUAL_STRING("T", e.song.title.c_str());
  TEST_ASSERT_EQUAL_STRING("ambient", e.song.genre.c_str());
  TEST_ASSERT_EQUAL_STRING("https://youtu.be/x", e.song.src.c_str());
  TEST_ASSERT_TRUE(parseEntry(fx::kEntrySparse, e));  // a reused Entry starts over
  TEST_ASSERT_EQUAL_STRING("", e.song.src.c_str());
}

void test_parse_sparse_and_deleted() {
  Entry e;
  TEST_ASSERT_TRUE(parseEntry(fx::kEntrySparse, e));
  TEST_ASSERT_TRUE(e.deleted);
  TEST_ASSERT_TRUE(e.title.empty());
  TEST_ASSERT_EQUAL(0, (int)e.topics.size());
  TEST_ASSERT_EQUAL_STRING("[attachment]", e.attachments[0].c_str());
}

void test_parse_replies_threading() {
  std::vector<Reply> v;
  std::string cursor;
  TEST_ASSERT_TRUE(parseReplies(fx::kReplies, v, cursor));
  TEST_ASSERT_EQUAL(3, (int)v.size());
  TEST_ASSERT_EQUAL_STRING("r3", cursor.c_str());
  TEST_ASSERT_EQUAL_STRING("r1", v[0].id.c_str());
  TEST_ASSERT_EQUAL_STRING("p1", v[0].postId.c_str());
  TEST_ASSERT_TRUE(v[0].parentId.empty());
  TEST_ASSERT_TRUE(v[1].edited);
  TEST_ASSERT_EQUAL_STRING("r1", v[2].parentId.c_str());
  TEST_ASSERT_EQUAL_STRING("tardibyte", v[2].parentAuthor.c_str());
  TEST_ASSERT_EQUAL_STRING("[song]", v[2].attachments[0].c_str());

  Reply r;
  TEST_ASSERT_TRUE(parseReply(fx::kReply, r));
  TEST_ASSERT_EQUAL_STRING("r7", r.id.c_str());
  TEST_ASSERT_EQUAL_STRING("p4", r.postId.c_str());
  TEST_ASSERT_EQUAL_STRING("a reply", r.body.c_str());
  TEST_ASSERT_TRUE(r.createdMs > 0);
}

void test_parse_created_ids() {
  std::string id;
  TEST_ASSERT_TRUE(parseCreatedId(fx::kCreatedPost, id));
  TEST_ASSERT_EQUAL_STRING("p10", id.c_str());
  TEST_ASSERT_TRUE(parseCreatedId(fx::kCreatedReply, id));
  TEST_ASSERT_EQUAL_STRING("r11", id.c_str());
  TEST_ASSERT_TRUE(parseCreatedId(fx::kCreatedBookmark, id));
  TEST_ASSERT_EQUAL_STRING("b12", id.c_str());
  TEST_ASSERT_FALSE(parseCreatedId("{\"data\":{\"slug\":\"x\"}}", id));
}

void test_parse_bookmarks_watches() {
  std::vector<Bookmark> b;
  std::string cursor = "stale";
  TEST_ASSERT_TRUE(parseBookmarks(fx::kBookmarks, b, cursor));
  TEST_ASSERT_EQUAL(2, (int)b.size());
  TEST_ASSERT_EQUAL_STRING("", cursor.c_str());
  TEST_ASSERT_EQUAL_STRING("b1", b[0].id.c_str());
  TEST_ASSERT_EQUAL_STRING("p1", b[0].postId.c_str());
  TEST_ASSERT_TRUE(b[0].replyId.empty());
  TEST_ASSERT_EQUAL_STRING("b2", b[1].id.c_str());
  TEST_ASSERT_EQUAL_STRING("r2", b[1].replyId.c_str());
  TEST_ASSERT_TRUE(b[1].postId.empty());

  std::vector<std::string> w;
  TEST_ASSERT_TRUE(parseWatches(fx::kWatches, w, cursor));
  TEST_ASSERT_EQUAL(2, (int)w.size());
  TEST_ASSERT_EQUAL_STRING("p1", w[0].c_str());
  TEST_ASSERT_EQUAL_STRING("p5", w[1].c_str());
  TEST_ASSERT_EQUAL_STRING("w2", cursor.c_str());

  bool watching = false;
  TEST_ASSERT_TRUE(parseWatching(fx::kWatching, watching));
  TEST_ASSERT_TRUE(watching);
}

void test_parse_topics() {
  std::vector<Topic> t{Topic{"stale", 1}};
  TEST_ASSERT_TRUE(parseTopics(fx::kTopics, t, 10));
  TEST_ASSERT_EQUAL(3, (int)t.size());
  TEST_ASSERT_EQUAL_STRING("music", t[0].name.c_str());
  TEST_ASSERT_EQUAL(42, t[0].posts);
  TEST_ASSERT_EQUAL_STRING("linux", t[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("synths", t[2].name.c_str());
  TEST_ASSERT_EQUAL(0, t[2].posts);

  TEST_ASSERT_TRUE(parseTopics(fx::kTopics, t, 2));
  TEST_ASSERT_EQUAL(2, (int)t.size());
  TEST_ASSERT_EQUAL_STRING("linux", t[1].name.c_str());

  TEST_ASSERT_FALSE(parseTopics("<html>", t, 10));
  TEST_ASSERT_FALSE(parseTopics("{\"data\":null}", t, 10));
}

void test_parse_genres() {
  std::vector<Genre> g{Genre{"stale", "Stale", 1}};
  TEST_ASSERT_TRUE(parseGenres(
      "{\"data\":[{\"slug\":\"hip-hop\",\"name\":\"Hip Hop\",\"tracksCount\":7}],\"cursor\":null}", g));
  TEST_ASSERT_EQUAL(1, (int)g.size());
  TEST_ASSERT_EQUAL_STRING("hip-hop", g[0].slug.c_str());
  TEST_ASSERT_EQUAL_STRING("Hip Hop", g[0].name.c_str());
  TEST_ASSERT_EQUAL(7, g[0].tracks);
  TEST_ASSERT_TRUE(parseGenres("{\"data\":[]}", g));
  TEST_ASSERT_EQUAL(0, (int)g.size());
  TEST_ASSERT_FALSE(parseGenres("<html>", g));
}

void test_parse_event_and_attendance() {
  Entry e;
  TEST_ASSERT_TRUE(parseEntry(fx::kEventEntry, e));
  TEST_ASSERT_TRUE(e.hasEvent);
  TEST_ASSERT_EQUAL_STRING("Winter meetup", e.event.title.c_str());
  TEST_ASSERT_EQUAL_STRING("The Basement", e.event.location.c_str());
  TEST_ASSERT_EQUAL_STRING("https://example.org/meetup", e.event.link.c_str());
  TEST_ASSERT_TRUE(e.event.startMs == 1798135200000LL);
  TEST_ASSERT_TRUE(e.event.endMs == 1798146000000LL);
  TEST_ASSERT_EQUAL(60, e.event.utcOffsetMin);

  Entry plain;
  TEST_ASSERT_TRUE(parseEntry(fx::kEntry, plain));
  TEST_ASSERT_FALSE(plain.hasEvent);
  Entry untitled;
  TEST_ASSERT_TRUE(parseEntry(fx::kEventNoTitle, untitled));
  TEST_ASSERT_FALSE(untitled.hasEvent);

  Attendance a;
  TEST_ASSERT_TRUE(parseAttendance(fx::kAttendance, a));
  TEST_ASSERT_TRUE(a.known);
  TEST_ASSERT_TRUE(a.attending);
  TEST_ASSERT_TRUE(a.open);
  TEST_ASSERT_EQUAL(12, a.count);

  std::vector<std::string> names;
  std::string cursor;
  TEST_ASSERT_TRUE(parseAttendees(fx::kAttendees, names, cursor));
  TEST_ASSERT_EQUAL(2, (int)names.size());
  TEST_ASSERT_EQUAL_STRING("tardibyte", names[0].c_str());
  TEST_ASSERT_EQUAL_STRING("genghis_khan", names[1].c_str());
  TEST_ASSERT_EQUAL_STRING("a3", cursor.c_str());
}

void test_parse_rejects_garbage() {
  const char* bad[] = {"<html>", "{\"data\":null}"};
  for (const char* body : bad) {
    std::vector<Entry> es;
    std::vector<Reply> rs;
    std::vector<Bookmark> bs;
    std::vector<std::string> ws;
    std::string cursor, id;
    Entry e;
    Reply r;
    bool watching = false;
    TEST_ASSERT_FALSE(parseFeedPage(body, es, cursor));
    TEST_ASSERT_FALSE(parseEntry(body, e));
    TEST_ASSERT_FALSE(parseReplies(body, rs, cursor));
    TEST_ASSERT_FALSE(parseReply(body, r));
    TEST_ASSERT_FALSE(parseCreatedId(body, id));
    TEST_ASSERT_FALSE(parseBookmarks(body, bs, cursor));
    TEST_ASSERT_FALSE(parseWatches(body, ws, cursor));
    TEST_ASSERT_FALSE(parseWatching(body, watching));
    Attendance a;
    TEST_ASSERT_FALSE(parseAttendance(body, a));
    TEST_ASSERT_FALSE(a.known);
    TEST_ASSERT_FALSE(parseAttendees(body, ws, cursor));
  }
}

void test_feed_tab_path() {
  TEST_ASSERT_EQUAL_STRING("/v1/posts?limit=20&feed=friends",
                           rc::feedTabPath(rc::FeedTab::Friends, "", 20).c_str());
  TEST_ASSERT_EQUAL_STRING("/v1/posts?limit=10&feed=discussions&cursor=abc",
                           rc::feedTabPath(rc::FeedTab::Discussions, "abc", 10).c_str());
  TEST_ASSERT_EQUAL_STRING("/v1/posts?limit=5&feed=following&cursor=a%2Bb%3D",
                           rc::feedTabPath(rc::FeedTab::Following, "a+b=", 5).c_str());
  TEST_ASSERT_EQUAL_STRING("interests", rc::feedTabName(rc::FeedTab::Interests));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_iso_ms);
  RUN_TEST(test_parse_feed_page);
  RUN_TEST(test_parse_entry_attachments_and_edit);
  RUN_TEST(test_parse_song);
  RUN_TEST(test_parse_sparse_and_deleted);
  RUN_TEST(test_parse_replies_threading);
  RUN_TEST(test_parse_created_ids);
  RUN_TEST(test_parse_bookmarks_watches);
  RUN_TEST(test_parse_topics);
  RUN_TEST(test_parse_genres);
  RUN_TEST(test_parse_event_and_attendance);
  RUN_TEST(test_parse_rejects_garbage);
  RUN_TEST(test_feed_tab_path);
  return UNITY_END();
}
