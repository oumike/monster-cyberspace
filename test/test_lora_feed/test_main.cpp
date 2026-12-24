// SPDX-License-Identifier: GPL-3.0-or-later
#include <unity.h>

#include <string>

#include "lora/lora_feed.h"

using namespace rc;
using namespace rc::lora;

void setUp() {}
void tearDown() {}

static MsgChunk msg(const std::string& id, int64_t ts, const std::string& content = "hello",
                    uint8_t flags = 0, const std::string& room = "general",
                    const std::string& user = "rain") {
  MsgChunk m;
  m.room = room;
  m.id = id;
  m.user = user;
  m.content = content;
  m.ts = ts;
  m.flags = flags;
  return m;
}

static Beacon beacon(uint8_t state, const std::string& user = "oumike") {
  Beacon b;
  b.csState = state;
  b.clockMs = 1700000000000;
  b.user = user;
  b.rooms = {{"general", "General", 5}, {"random", "Random", 3}};
  return b;
}

void test_msg_adds_to_room() {
  LoraFeed f;
  FeedChange c = f.onMsg(msg("a1", 100, "hey", MsgFlag::kAdmin | MsgFlag::kAction), 0);
  TEST_ASSERT_EQUAL_STRING("general", c.room.c_str());
  const ChatStore* s = f.room("general");
  TEST_ASSERT_NOT_NULL(s);
  TEST_ASSERT_EQUAL(1, int(s->size()));
  const CircMessage& m = s->messages().front();
  TEST_ASSERT_EQUAL_STRING("a1", m.id.c_str());
  TEST_ASSERT_EQUAL_STRING("rain", m.username.c_str());
  TEST_ASSERT_EQUAL_STRING("", m.userId.c_str());
  TEST_ASSERT_EQUAL_STRING("hey", m.content.c_str());
  TEST_ASSERT_EQUAL(100, int(m.timestamp));
  TEST_ASSERT_TRUE(m.isChatAdmin);
  TEST_ASSERT_TRUE(m.isAction);
  TEST_ASSERT_FALSE(m.deleted);
  TEST_ASSERT_NULL(f.room("random"));
}

void test_attachment_only_shows_placeholder() {
  LoraFeed f;
  f.onMsg(msg("a1", 100, "", MsgFlag::kAttachment), 0);
  TEST_ASSERT_EQUAL_STRING("[attachment]", f.room("general")->messages().front().content.c_str());
}

void test_catchup_merges_without_duplicates() {
  LoraFeed f;
  f.onMsg(msg("a1", 100), 0);
  f.onMsg(msg("a1", 100, "hello", MsgFlag::kCatchup), 10);
  TEST_ASSERT_EQUAL(1, int(f.room("general")->size()));
}

void test_catchup_never_mentions() {
  LoraFeed f;
  f.onBeacon(beacon(2), 0);
  FeedChange c = f.onMsg(msg("a1", 100, "hi @oumike", MsgFlag::kCatchup), 0);
  TEST_ASSERT_FALSE(c.mention);
  c = f.onMsg(msg("a2", 200, "hi @oumike"), 0);
  TEST_ASSERT_TRUE(c.mention);
  TEST_ASSERT_EQUAL_STRING("@rain in #general: hi @oumike", c.mentionText.c_str());
  TEST_ASSERT_EQUAL(200, int(c.mentionAt));
}

void test_own_message_never_mentions() {
  LoraFeed f;
  f.onBeacon(beacon(2), 0);
  FeedChange c = f.onMsg(msg("a1", 100, "ping @oumike", 0, "general", "oumike"), 0);
  TEST_ASSERT_FALSE(c.mention);
}

void test_delete_marks_deleted() {
  LoraFeed f;
  f.onMsg(msg("a1", 100), 0);
  FeedChange c = f.onDelete("general", "a1");
  TEST_ASSERT_EQUAL_STRING("general", c.room.c_str());
  TEST_ASSERT_TRUE(f.room("general")->messages().front().deleted);
  c = f.onDelete("general", "nope");
  TEST_ASSERT_EQUAL_STRING("", c.room.c_str());
  c = f.onDelete("nowhere", "a1");
  TEST_ASSERT_EQUAL_STRING("", c.room.c_str());
}

void test_beacon_sets_rooms_self() {
  LoraFeed f;
  FeedChange c = f.onBeacon(beacon(2), 0);
  TEST_ASSERT_TRUE(c.rooms);
  TEST_ASSERT_TRUE(c.self);
  TEST_ASSERT_TRUE(c.conn);
  TEST_ASSERT_EQUAL_STRING("oumike", f.self().c_str());
  TEST_ASSERT_EQUAL(2, int(f.rooms().size()));
  TEST_ASSERT_EQUAL_STRING("general", f.rooms()[0].slug.c_str());
  TEST_ASSERT_EQUAL_STRING("General", f.rooms()[0].name.c_str());
  TEST_ASSERT_EQUAL(5, int(f.rooms()[0].lastMessageAt));
  TEST_ASSERT_EQUAL_STRING("random", f.rooms()[1].slug.c_str());
  TEST_ASSERT_EQUAL(1700000000000LL, f.lastBeaconClockMs());
  c = f.onBeacon(beacon(2), 1000);
  TEST_ASSERT_FALSE(c.rooms);
  TEST_ASSERT_FALSE(c.self);
  TEST_ASSERT_FALSE(c.conn);
}

void test_conn_state_ages_out() {
  LoraFeed f;
  TEST_ASSERT_EQUAL(0, f.connState(0));
  f.onBeacon(beacon(2), 0);
  TEST_ASSERT_EQUAL(2, f.connState(719999));
  TEST_ASSERT_EQUAL(0, f.connState(720001));
  LoraFeed g;
  g.onBeacon(beacon(1), 0);
  TEST_ASSERT_EQUAL(1, g.connState(1000));
  TEST_ASSERT_EQUAL(0, g.connState(720001));
}

void test_catchup_for() {
  LoraFeed f;
  Catchup c = f.catchupFor("general", 10);
  TEST_ASSERT_EQUAL_STRING("general", c.room.c_str());
  TEST_ASSERT_EQUAL(0, int(c.after));
  TEST_ASSERT_EQUAL(10, c.count);
  f.onMsg(msg("a1", 1234), 0);
  c = f.catchupFor("general", 7);
  TEST_ASSERT_EQUAL(1234, int(c.after));
  TEST_ASSERT_EQUAL(7, c.count);
}

void test_room_cap() {
  LoraFeed f;
  for (int i = 0; i < 201; ++i) f.onMsg(msg("m" + std::to_string(i), 1000 + i), 0);
  TEST_ASSERT_EQUAL(200, int(f.room("general")->size()));
  TEST_ASSERT_EQUAL(1001, int(f.room("general")->oldestTimestamp()));
}

void test_plan_catchup_zero_sends_nothing() {
  LoraFeed f;
  Catchup c;
  TEST_ASSERT_FALSE(f.planCatchup("general", 0, 0, c));
}

void test_plan_catchup_first_since_boot_asks_from_start() {
  LoraFeed f;
  f.onMsg(msg("a1", 5000), 0);
  Catchup c;
  TEST_ASSERT_TRUE(f.planCatchup("general", 10, 0, c));
  TEST_ASSERT_EQUAL_STRING("general", c.room.c_str());
  TEST_ASSERT_EQUAL_UINT8(10, c.count);
  TEST_ASSERT_EQUAL_INT64(0, c.after);
}

void test_plan_catchup_rate_limited_per_room() {
  LoraFeed f;
  Catchup c;
  TEST_ASSERT_TRUE(f.planCatchup("general", 10, 1000, c));
  TEST_ASSERT_FALSE(f.planCatchup("general", 10, 30999, c));
  TEST_ASSERT_TRUE(f.planCatchup("random", 10, 30999, c));
  f.onMsg(msg("a1", 7000), 0);
  TEST_ASSERT_TRUE(f.planCatchup("general", 10, 31000, c));
  TEST_ASSERT_EQUAL_INT64(7000, c.after);
}

void test_plan_catchup_clamps_amount() {
  LoraFeed f;
  Catchup c;
  TEST_ASSERT_TRUE(f.planCatchup("general", 200, 0, c));
  TEST_ASSERT_EQUAL_UINT8(kMaxCatchup, c.count);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_msg_adds_to_room);
  RUN_TEST(test_attachment_only_shows_placeholder);
  RUN_TEST(test_catchup_merges_without_duplicates);
  RUN_TEST(test_catchup_never_mentions);
  RUN_TEST(test_own_message_never_mentions);
  RUN_TEST(test_delete_marks_deleted);
  RUN_TEST(test_beacon_sets_rooms_self);
  RUN_TEST(test_conn_state_ages_out);
  RUN_TEST(test_catchup_for);
  RUN_TEST(test_room_cap);
  RUN_TEST(test_plan_catchup_zero_sends_nothing);
  RUN_TEST(test_plan_catchup_first_since_boot_asks_from_start);
  RUN_TEST(test_plan_catchup_rate_limited_per_room);
  RUN_TEST(test_plan_catchup_clamps_amount);
  return UNITY_END();
}
