#include <ArduinoJson.h>
#include <unity.h>

#include <string>
#include <vector>

#include "feed/compose.h"
#include "feed/entry.h"
#include "feed/event_form.h"
#include "feed/feed_parse.h"

using namespace rc;

void setUp() {}
void tearDown() {}

void test_split_topics() {
  auto t = splitTopics(" Music, #Linux ,, ");
  TEST_ASSERT_EQUAL(2, (int)t.size());
  TEST_ASSERT_EQUAL_STRING("music", t[0].c_str());
  TEST_ASSERT_EQUAL_STRING("linux", t[1].c_str());
  TEST_ASSERT_EQUAL(0, (int)splitTopics(" # , ").size());
}

void test_validate_limits() {
  EntryDraft d;
  d.body = "hi";
  TEST_ASSERT_EQUAL_STRING("", validateDraft(d).c_str());
  d.title = std::string(100, 'a');
  TEST_ASSERT_EQUAL_STRING("", validateDraft(d).c_str());
  d.title = std::string(101, 'a');
  TEST_ASSERT_EQUAL_STRING("Title over 100 characters", validateDraft(d).c_str());
  d.title = "";
  d.topics = "a,b,c";
  TEST_ASSERT_EQUAL_STRING("", validateDraft(d).c_str());
  d.topics = "a,b,c,d";
  TEST_ASSERT_EQUAL_STRING("At most 3 topics", validateDraft(d).c_str());
  d.topics = "";
  d.cw = std::string(60, 'w');
  TEST_ASSERT_EQUAL_STRING("", validateDraft(d).c_str());
  d.cw = std::string(61, 'w');
  TEST_ASSERT_EQUAL_STRING("Warning over 60 characters", validateDraft(d).c_str());
  d.cw = "";
  d.body.clear();
  for (int i = 0; i < 4096; ++i) d.body += "é";
  TEST_ASSERT_EQUAL_STRING("", validateDraft(d).c_str());  // 4096 code points, 8192 bytes
  d.body += "é";
  TEST_ASSERT_EQUAL_STRING("Body over 4096 characters", validateDraft(d).c_str());
}

void test_validate_counts_code_points() {
  EntryDraft d;
  d.body = "hi";
  d.title.clear();
  for (int i = 0; i < 100; ++i) d.title += "é";
  TEST_ASSERT_EQUAL_STRING("", validateDraft(d).c_str());
  d.title.clear();
  for (int i = 0; i < 60; ++i) d.cw += "é";
  TEST_ASSERT_EQUAL_STRING("", validateDraft(d).c_str());
}

void test_validate_order() {
  EntryDraft d;
  d.title = std::string(101, 'a');
  d.topics = "a,b,c,d";
  d.cw = std::string(61, 'w');
  TEST_ASSERT_EQUAL_STRING("Body is empty", validateDraft(d).c_str());
  d.body = "x";
  TEST_ASSERT_EQUAL_STRING("Title over 100 characters", validateDraft(d).c_str());
  d.title = "";
  TEST_ASSERT_EQUAL_STRING("At most 3 topics", validateDraft(d).c_str());
}

void test_whitespace_body_rejected() {
  EntryDraft d;
  d.body = " \n\t ";
  TEST_ASSERT_EQUAL_STRING("Body is empty", validateDraft(d).c_str());
}

void test_whitespace_reply_rejected() {
  TEST_ASSERT_EQUAL_STRING("Reply is empty", validateReply("").c_str());
  TEST_ASSERT_EQUAL_STRING("Reply is empty", validateReply(" \t\n ").c_str());
  TEST_ASSERT_EQUAL_STRING("", validateReply("  hi ").c_str());
}

void test_entry_json_omits_empties() {
  EntryDraft d;
  d.body = "hi";
  TEST_ASSERT_EQUAL_STRING("{\"content\":\"hi\"}", entryJson(d).c_str());
  d.topics = " , #";
  TEST_ASSERT_EQUAL_STRING("{\"content\":\"hi\"}", entryJson(d).c_str());
  d.title = "T";
  d.topics = "Music";
  d.cw = "cw";
  d.isPublic = true;
  d.nsfw = true;
  JsonDocument doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, entryJson(d)));
  TEST_ASSERT_EQUAL_STRING("hi", doc["content"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("T", doc["title"].as<const char*>());
  TEST_ASSERT_EQUAL(1, (int)doc["topics"].size());
  TEST_ASSERT_EQUAL_STRING("music", doc["topics"][0].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("cw", doc["contentWarning"].as<const char*>());
  TEST_ASSERT_TRUE(doc["isPublic"].as<bool>());
  TEST_ASSERT_TRUE(doc["isNSFW"].as<bool>());
}

void test_reply_flag_bookmark_json() {
  TEST_ASSERT_EQUAL_STRING("{\"postId\":\"p1\",\"content\":\"yo\"}",
                           replyJson("p1", "yo", "").c_str());
  JsonDocument doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, replyJson("p1", "yo", "r1")));
  TEST_ASSERT_EQUAL_STRING("p1", doc["postId"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("yo", doc["content"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("r1", doc["parentReplyId"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("{}", flagJson("").c_str());
  TEST_ASSERT_EQUAL_STRING("{\"reason\":\"spam \\\"x\\\"\"}", flagJson("spam \"x\"").c_str());
  TEST_ASSERT_EQUAL_STRING("{\"postId\":\"p1\",\"type\":\"post\"}", bookmarkJson("p1", "").c_str());
  TEST_ASSERT_EQUAL_STRING("{\"replyId\":\"r1\",\"type\":\"reply\"}", bookmarkJson("", "r1").c_str());
}

void test_title_and_cw_trimmed() {
  EntryDraft d;
  d.body = "hi";
  d.title = " \t ";
  d.cw = "  \n";
  TEST_ASSERT_EQUAL_STRING("{\"content\":\"hi\"}", entryJson(d).c_str());
  d.title = "  T ";
  d.cw = " cw  ";
  JsonDocument doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, entryJson(d)));
  TEST_ASSERT_EQUAL_STRING("T", doc["title"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("cw", doc["contentWarning"].as<const char*>());
  // Lengths count the trimmed text.
  d.title = " " + std::string(100, 'a') + " ";
  d.cw = " " + std::string(60, 'w') + " ";
  TEST_ASSERT_EQUAL_STRING("", validateDraft(d).c_str());
}

void test_guild_thread_json_minimal() {
  EntryDraft d;
  d.body = "hi";
  TEST_ASSERT_EQUAL_STRING("{\"content\":\"hi\"}", guildThreadJson(d).c_str());
}

void test_guild_thread_json_full() {
  EntryDraft d;
  d.body = "hi";
  d.title = "  T ";
  d.topics = "A, #b";
  JsonDocument doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, guildThreadJson(d)));
  TEST_ASSERT_EQUAL_STRING("T", doc["title"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("a", doc["topics"][0].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("b", doc["topics"][1].as<const char*>());
  TEST_ASSERT_EQUAL(2, doc["topics"].size());
}

void test_guild_thread_json_ignores_flags() {
  EntryDraft d;
  d.body = "hi";
  d.isPublic = true;
  d.nsfw = true;
  d.cw = "warn";
  TEST_ASSERT_EQUAL_STRING("{\"content\":\"hi\"}", guildThreadJson(d).c_str());
}

void test_no_replies_only_in_a_new_entry() {
  EntryDraft d;
  d.body = "hi";
  d.noReplies = true;
  TEST_ASSERT_EQUAL_STRING("{\"content\":\"hi\",\"repliesDisabled\":true}", entryJson(d).c_str());
  TEST_ASSERT_EQUAL_STRING("{\"content\":\"hi\"}", guildThreadJson(d).c_str());
  JsonDocument doc;  // fixed once published: the API answers 400
  deserializeJson(doc, entryPatchJson(d, false));
  TEST_ASSERT_TRUE(doc["repliesDisabled"].isUnbound());
  deserializeJson(doc, entryPatchJson(d, true));
  TEST_ASSERT_TRUE(doc["repliesDisabled"].isUnbound());
}

void test_entry_patch_json_sends_everything() {
  EntryDraft d;
  d.body = "new body";
  d.title = "  ";
  d.topics = "";
  d.cw = "";
  JsonDocument doc;
  deserializeJson(doc, entryPatchJson(d, false));
  TEST_ASSERT_EQUAL_STRING("new body", doc["content"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("", doc["title"].as<const char*>());
  TEST_ASSERT_TRUE(doc["topics"].is<JsonArray>());
  TEST_ASSERT_EQUAL(0, doc["topics"].size());
  TEST_ASSERT_EQUAL_STRING("", doc["contentWarning"].as<const char*>());
  TEST_ASSERT_TRUE(doc["isPublic"].is<bool>());
  TEST_ASSERT_FALSE(doc["isPublic"].as<bool>());
  TEST_ASSERT_TRUE(doc["isNSFW"].is<bool>());
  TEST_ASSERT_FALSE(doc["isNSFW"].as<bool>());
  TEST_ASSERT_FALSE(doc["slug"].is<const char*>());
}

void test_entry_patch_json_full() {
  EntryDraft d;
  d.body = "b";
  d.title = " T ";
  d.topics = "#A, b";
  d.cw = " cw ";
  d.isPublic = true;
  d.nsfw = true;
  JsonDocument doc;
  deserializeJson(doc, entryPatchJson(d, false));
  TEST_ASSERT_EQUAL_STRING("T", doc["title"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("a", doc["topics"][0].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("b", doc["topics"][1].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("cw", doc["contentWarning"].as<const char*>());
  TEST_ASSERT_TRUE(doc["isPublic"].as<bool>());
  TEST_ASSERT_TRUE(doc["isNSFW"].as<bool>());
}

void test_entry_patch_json_guild_thread() {
  EntryDraft d;
  d.body = "b";
  d.cw = "warn";
  d.isPublic = true;
  d.nsfw = true;
  TEST_ASSERT_EQUAL_STRING("{\"content\":\"b\",\"title\":\"\",\"topics\":[]}",
                           entryPatchJson(d, true).c_str());
}

void test_reply_patch_json() {
  TEST_ASSERT_EQUAL_STRING("{\"content\":\"hi \\\"x\\\"\"}", replyPatchJson("hi \"x\"").c_str());
}

void test_edit_window() {
  const int64_t t = 1800000000000LL;  // 2027
  TEST_ASSERT_TRUE(editWindowOpen(t, t));
  TEST_ASSERT_TRUE(editWindowOpen(t, t + 5 * 60000));
  TEST_ASSERT_FALSE(editWindowOpen(t, t + 5 * 60000 + 1));
  TEST_ASSERT_TRUE(editWindowOpen(t, t - 30000));       // our clock a little behind
  TEST_ASSERT_TRUE(editWindowOpen(t, 5000));            // clock not set: let the API decide
  TEST_ASSERT_TRUE(editWindowOpen(-1, t));              // no publish time
}

void test_draft_from_entry() {
  Entry e;
  e.title = "T";
  e.body = "body";
  e.topics = {"a", "b"};
  e.contentWarning = "cw";
  e.isPublic = true;
  e.nsfw = true;
  EntryDraft d = draftFromEntry(e);
  TEST_ASSERT_EQUAL_STRING("T", d.title.c_str());
  TEST_ASSERT_EQUAL_STRING("body", d.body.c_str());
  TEST_ASSERT_EQUAL_STRING("a, b", d.topics.c_str());
  TEST_ASSERT_EQUAL_STRING("cw", d.cw.c_str());
  TEST_ASSERT_TRUE(d.isPublic);
  TEST_ASSERT_TRUE(d.nsfw);
}

static EntryEvent meetup() {
  EntryEvent e;
  e.title = " Winter meetup ";
  e.location = "The Basement";
  e.link = "";
  e.startMs = 1798135200000LL;  // 2026-12-24T18:00Z
  e.endMs = e.startMs + 3 * 3600000LL;
  e.utcOffsetMin = 60;
  return e;
}

void test_entry_json_event() {
  EntryDraft d;
  d.body = "b";
  JsonDocument doc;
  deserializeJson(doc, entryJson(d));
  TEST_ASSERT_FALSE(doc["event"].is<JsonObject>());
  d.hasEvent = true;
  d.event = meetup();
  deserializeJson(doc, entryJson(d));
  TEST_ASSERT_EQUAL_STRING("Winter meetup", doc["event"]["title"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("The Basement", doc["event"]["location"].as<const char*>());
  TEST_ASSERT_FALSE(doc["event"]["link"].is<const char*>());
  TEST_ASSERT_EQUAL_STRING("2026-12-24T18:00:00.000Z", doc["event"]["startAt"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("2026-12-24T21:00:00.000Z", doc["event"]["endAt"].as<const char*>());
  TEST_ASSERT_EQUAL(60, doc["event"]["utcOffsetMinutes"].as<int>());
  d.event.endMs = -1;
  deserializeJson(doc, guildThreadJson(d));
  TEST_ASSERT_EQUAL_STRING("Winter meetup", doc["event"]["title"].as<const char*>());
  TEST_ASSERT_FALSE(doc["event"]["endAt"].is<const char*>());
}

static bool hasKey(const JsonDocument& doc, const char* key) {
  for (JsonPairConst kv : doc.as<JsonObjectConst>())
    if (kv.key() == key) return true;
  return false;
}

void test_entry_patch_json_event() {
  EntryDraft d;
  d.body = "b";
  JsonDocument doc;
  deserializeJson(doc, entryPatchJson(d, false));
  TEST_ASSERT_FALSE(hasKey(doc, "event"));
  d.hadEvent = true;  // removed
  deserializeJson(doc, entryPatchJson(d, false));
  TEST_ASSERT_TRUE(hasKey(doc, "event"));
  TEST_ASSERT_TRUE(doc["event"].isNull());
  d.hasEvent = true;
  d.event = meetup();
  deserializeJson(doc, entryPatchJson(d, true));
  TEST_ASSERT_EQUAL_STRING("Winter meetup", doc["event"]["title"].as<const char*>());
}

void test_draft_from_entry_event() {
  Entry e;
  e.body = "b";
  e.topics = {"events", "music"};
  e.hasEvent = true;
  e.event = meetup();
  EntryDraft d = draftFromEntry(e);
  TEST_ASSERT_EQUAL_STRING("music", d.topics.c_str());
  TEST_ASSERT_TRUE(d.hasEvent);
  TEST_ASSERT_TRUE(d.hadEvent);
  TEST_ASSERT_TRUE(d.event.startMs == e.event.startMs);
}

void test_validate_event() {
  const int64_t now = 1798000000000LL;  // before the start
  EntryEvent e = meetup();
  TEST_ASSERT_EQUAL_STRING("", validateEvent(e, now).c_str());
  e.title = "  ";
  TEST_ASSERT_EQUAL_STRING("Event needs a title", validateEvent(e, now).c_str());
  e.title = std::string(101, 'x');
  TEST_ASSERT_EQUAL_STRING("Event title over 100 characters", validateEvent(e, now).c_str());
  e = meetup();
  e.location = std::string(101, 'x');
  TEST_ASSERT_EQUAL_STRING("Location over 100 characters", validateEvent(e, now).c_str());
  e = meetup();
  e.link = "http://x";
  TEST_ASSERT_EQUAL_STRING("Event link must start https://", validateEvent(e, now).c_str());
  e.link = "https://" + std::string(493, 'x');
  TEST_ASSERT_EQUAL_STRING("Event link over 500 characters", validateEvent(e, now).c_str());
  e = meetup();
  e.endMs = e.startMs;
  TEST_ASSERT_EQUAL_STRING("Event ends before it starts", validateEvent(e, now).c_str());
  e = meetup();
  e.utcOffsetMin = 900;
  TEST_ASSERT_EQUAL_STRING("Bad time zone", validateEvent(e, now).c_str());
  e = meetup();
  TEST_ASSERT_EQUAL_STRING("Event start is in the past", validateEvent(e, e.startMs).c_str());
  // An edit may keep its own start, and an unset clock can't tell.
  TEST_ASSERT_EQUAL_STRING("", validateEvent(e, e.startMs + 1, e.startMs).c_str());
  TEST_ASSERT_EQUAL_STRING("", validateEvent(e, 5000).c_str());
}

void test_event_steppers() {
  const int64_t kMin = 60000, kHour = 60 * kMin, kDay = 24 * kHour;
  const int64_t now = 1798135200000LL - 30 * kMin;  // 2026-12-24 17:30Z = 18:30 at UTC+1
  const int64_t start = defaultEventStart(now, 60);
  TEST_ASSERT_EQUAL_STRING("2026-12-25T18:00:00.000Z", isoFromMs(start).c_str());  // 19:00 UTC+1
  // 23:30Z is already the 25th at UTC+1: tomorrow is the 26th.
  TEST_ASSERT_EQUAL_STRING("2026-12-26T18:00:00.000Z",
                           isoFromMs(defaultEventStart(now + 6 * kHour, 60)).c_str());

  TEST_ASSERT_TRUE(stepEventStart(start, EventPart::Day, 1, 60) == start + kDay);
  TEST_ASSERT_TRUE(stepEventStart(start, EventPart::Day, -2, 60) == start - 2 * kDay);
  TEST_ASSERT_TRUE(stepEventStart(start, EventPart::Hour, 1, 60) == start + kHour);
  // 19:00 + 5h wraps to 00:00 on the same day.
  TEST_ASSERT_TRUE(stepEventStart(start, EventPart::Hour, 5, 60) == start - 19 * kHour);
  TEST_ASSERT_TRUE(stepEventStart(start, EventPart::Minute, -1, 60) == start + 55 * kMin);
  TEST_ASSERT_TRUE(stepEventStart(start + 7 * kMin, EventPart::Minute, 1, 60) == start + 10 * kMin);
  TEST_ASSERT_TRUE(stepEventStart(start, EventPart::LenHours, 1, 60) == start);
  // A half-hour offset keeps its own minutes.
  const int64_t india = defaultEventStart(now, 330);
  TEST_ASSERT_EQUAL_STRING("2026-12-25T13:30:00.000Z", isoFromMs(india).c_str());

  TEST_ASSERT_EQUAL(60, stepEventLength(0, EventPart::LenHours, 1));
  TEST_ASSERT_EQUAL(0, stepEventLength(30, EventPart::LenHours, -1));
  TEST_ASSERT_EQUAL(45, stepEventLength(30, EventPart::LenMinutes, 1));
  TEST_ASSERT_EQUAL(30, stepEventLength(40, EventPart::LenMinutes, -1));
  TEST_ASSERT_EQUAL(0, stepEventLength(10, EventPart::LenMinutes, -1));
  TEST_ASSERT_EQUAL(kEventMaxLenMin, stepEventLength(kEventMaxLenMin, EventPart::LenHours, 1));

  TEST_ASSERT_EQUAL_STRING("no end", eventLengthText(0).c_str());
  TEST_ASSERT_EQUAL_STRING("45m", eventLengthText(45).c_str());
  TEST_ASSERT_EQUAL_STRING("3h", eventLengthText(180).c_str());
  TEST_ASSERT_EQUAL_STRING("1h 30m", eventLengthText(90).c_str());
  TEST_ASSERT_EQUAL_STRING("1969-12-31T23:59:59.999Z", isoFromMs(-1).c_str());
  TEST_ASSERT_TRUE(parseIsoMs(isoFromMs(start + 123)) == start + 123);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_split_topics);
  RUN_TEST(test_validate_limits);
  RUN_TEST(test_validate_counts_code_points);
  RUN_TEST(test_validate_order);
  RUN_TEST(test_whitespace_body_rejected);
  RUN_TEST(test_whitespace_reply_rejected);
  RUN_TEST(test_entry_json_omits_empties);
  RUN_TEST(test_reply_flag_bookmark_json);
  RUN_TEST(test_title_and_cw_trimmed);
  RUN_TEST(test_guild_thread_json_minimal);
  RUN_TEST(test_guild_thread_json_full);
  RUN_TEST(test_guild_thread_json_ignores_flags);
  RUN_TEST(test_no_replies_only_in_a_new_entry);
  RUN_TEST(test_entry_patch_json_sends_everything);
  RUN_TEST(test_entry_patch_json_full);
  RUN_TEST(test_entry_patch_json_guild_thread);
  RUN_TEST(test_reply_patch_json);
  RUN_TEST(test_edit_window);
  RUN_TEST(test_draft_from_entry);
  RUN_TEST(test_entry_json_event);
  RUN_TEST(test_entry_patch_json_event);
  RUN_TEST(test_draft_from_entry_event);
  RUN_TEST(test_validate_event);
  RUN_TEST(test_event_steppers);
  return UNITY_END();
}
