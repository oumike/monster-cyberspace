// SPDX-License-Identifier: GPL-3.0-or-later
#include <unity.h>

#include <string>
#include <vector>

#include "lora/cslora.h"
#include "vectors.h"

using namespace rc::lora;

void setUp() {}
void tearDown() {}

static Key testKey() {
  Key k;
  for (int i = 0; i < 32; i++) k[i] = uint8_t(i);
  return k;
}

static Header vecHeader(PktType t) { return Header{uint8_t(t), kVecSender, kVecCounter}; }

static std::vector<uint8_t> sealed(PktType t, const uint8_t* plain, size_t n) {
  std::vector<uint8_t> out;
  TEST_ASSERT_TRUE(seal(testKey(), vecHeader(t), plain, n, out));
  return out;
}

static bool validUtf8(const std::string& s) {
  size_t i = 0;
  while (i < s.size()) {
    uint8_t c = uint8_t(s[i]);
    size_t len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
    if (len == 0 || i + len > s.size()) return false;
    for (size_t k = 1; k < len; k++)
      if ((uint8_t(s[i + k]) & 0xC0) != 0x80) return false;
    i += len;
  }
  return true;
}

static std::string reassemble(const std::vector<std::vector<uint8_t>>& plains, MsgChunk& whole) {
  Reassembler r;
  bool done = false;
  for (const auto& p : plains) {
    MsgChunk c;
    TEST_ASSERT_TRUE(decodeMsg(p.data(), p.size(), c));
    TEST_ASSERT_TRUE(validUtf8(c.content));
    TEST_ASSERT_LESS_OR_EQUAL(kMaxPlain, p.size());
    done = r.add(c, 0, whole);
  }
  TEST_ASSERT_TRUE(done);
  return whole.content;
}

void test_seal_matches_vectors() {
  auto msg = sealed(PktType::Msg, kVec_msg_plain, sizeof kVec_msg_plain);
  TEST_ASSERT_EQUAL(sizeof kVec_msg_packet, msg.size());
  TEST_ASSERT_EQUAL_HEX8_ARRAY(kVec_msg_packet, msg.data(), msg.size());
  auto bc = sealed(PktType::Beacon, kVec_beacon_plain, sizeof kVec_beacon_plain);
  TEST_ASSERT_EQUAL_HEX8_ARRAY(kVec_beacon_packet, bc.data(), sizeof kVec_beacon_packet);
  auto cu = sealed(PktType::Catchup, kVec_catchup_plain, sizeof kVec_catchup_plain);
  TEST_ASSERT_EQUAL_HEX8_ARRAY(kVec_catchup_packet, cu.data(), sizeof kVec_catchup_packet);
}

void test_encoders_match_vectors() {
  auto m = encodeMsg("general", "m1", "rain", 1782900000000LL, 0, "hello");
  TEST_ASSERT_EQUAL(1, m.size());
  TEST_ASSERT_EQUAL(sizeof kVec_msg_plain, m[0].size());
  TEST_ASSERT_EQUAL_HEX8_ARRAY(kVec_msg_plain, m[0].data(), m[0].size());

  Beacon b;
  b.csState = 2;
  b.clockMs = 1782900000000LL;
  b.user = "oumike";
  b.rooms.push_back({"general", "General", 1782900000000LL});
  auto bp = encodeBeacon(b);
  TEST_ASSERT_EQUAL(sizeof kVec_beacon_plain, bp.size());
  TEST_ASSERT_EQUAL_HEX8_ARRAY(kVec_beacon_plain, bp.data(), bp.size());

  auto cp = encodeCatchup(Catchup{"general", 10, 0});
  TEST_ASSERT_EQUAL(sizeof kVec_catchup_plain, cp.size());
  TEST_ASSERT_EQUAL_HEX8_ARRAY(kVec_catchup_plain, cp.data(), cp.size());
}

void test_open_roundtrip() {
  Header h;
  std::vector<uint8_t> plain;
  TEST_ASSERT_TRUE(open(testKey(), kVec_msg_packet, sizeof kVec_msg_packet, h, plain));
  TEST_ASSERT_EQUAL_HEX8(0x01, h.type);
  TEST_ASSERT_EQUAL_HEX32(kVecSender, h.sender);
  TEST_ASSERT_EQUAL_UINT32(kVecCounter, h.counter);
  TEST_ASSERT_EQUAL(sizeof kVec_msg_plain, plain.size());
  TEST_ASSERT_EQUAL_HEX8_ARRAY(kVec_msg_plain, plain.data(), plain.size());

  MsgChunk c;
  TEST_ASSERT_TRUE(decodeMsg(plain.data(), plain.size(), c));
  TEST_ASSERT_EQUAL_STRING("general", c.room.c_str());
  TEST_ASSERT_EQUAL_STRING("m1", c.id.c_str());
  TEST_ASSERT_EQUAL_STRING("rain", c.user.c_str());
  TEST_ASSERT_EQUAL_STRING("hello", c.content.c_str());
  TEST_ASSERT_TRUE(c.ts == 1782900000000LL);

  TEST_ASSERT_TRUE(open(testKey(), kVec_beacon_packet, sizeof kVec_beacon_packet, h, plain));
  Beacon b;
  TEST_ASSERT_TRUE(decodeBeacon(plain.data(), plain.size(), b));
  TEST_ASSERT_EQUAL(2, b.csState);
  TEST_ASSERT_EQUAL_STRING("oumike", b.user.c_str());
  TEST_ASSERT_EQUAL(1, b.rooms.size());
  TEST_ASSERT_EQUAL_STRING("General", b.rooms[0].name.c_str());

  TEST_ASSERT_TRUE(open(testKey(), kVec_catchup_packet, sizeof kVec_catchup_packet, h, plain));
  Catchup cu;
  TEST_ASSERT_TRUE(decodeCatchup(plain.data(), plain.size(), cu));
  TEST_ASSERT_EQUAL_STRING("general", cu.room.c_str());
  TEST_ASSERT_EQUAL(10, cu.count);
}

void test_open_rejects_garbage() {
  Header h;
  std::vector<uint8_t> plain;
  std::vector<uint8_t> good(kVec_msg_packet, kVec_msg_packet + sizeof kVec_msg_packet);

  Key wrong = testKey();
  wrong[0] ^= 1;
  TEST_ASSERT_FALSE(open(wrong, good.data(), good.size(), h, plain));

  // A flipped byte anywhere (header, ciphertext or tag) fails the tag.
  for (size_t i : {size_t(2), size_t(5), size_t(12), good.size() - 1}) {
    auto bad = good;
    bad[i] ^= 0x40;
    TEST_ASSERT_FALSE(open(testKey(), bad.data(), bad.size(), h, plain));
  }
  auto magic = good;
  magic[0] = 0xC4;
  TEST_ASSERT_FALSE(open(testKey(), magic.data(), magic.size(), h, plain));
  auto ver = good;
  ver[1] = 2;
  TEST_ASSERT_FALSE(open(testKey(), ver.data(), ver.size(), h, plain));
  TEST_ASSERT_FALSE(open(testKey(), good.data(), kHeaderLen + kTagLen - 1, h, plain));
  TEST_ASSERT_FALSE(open(testKey(), good.data(), 0, h, plain));

  // Decoders never read past a truncated plaintext.
  MsgChunk c;
  for (size_t n = 0; n < sizeof kVec_msg_plain - 5; n++)
    TEST_ASSERT_FALSE(decodeMsg(kVec_msg_plain, n, c));
  Beacon b;
  for (size_t n = 0; n < sizeof kVec_beacon_plain; n++)
    TEST_ASSERT_FALSE(decodeBeacon(kVec_beacon_plain, n, b));
}

void test_chunk_utf8_boundaries() {
  std::string content;
  for (int i = 0; i < 600; i++) content += "\xF0\x9F\x98\x80";  // 😀, 2400 bytes
  auto plains = encodeMsg("general", "m2", "rain", 1, kAdmin, content);
  TEST_ASSERT_GREATER_THAN(1, plains.size());
  TEST_ASSERT_LESS_OR_EQUAL(kMaxChunks, plains.size());
  MsgChunk whole;
  TEST_ASSERT_TRUE(content == reassemble(plains, whole));
  TEST_ASSERT_EQUAL(kAdmin, whole.flags);
  TEST_ASSERT_EQUAL(0, whole.index);
  TEST_ASSERT_EQUAL(1, whole.count);
}

void test_chunk_cap_15() {
  std::string content(5000, 'a');
  auto plains = encodeMsg("general", "m3", "rain", 1, 0, content);
  TEST_ASSERT_EQUAL(kMaxChunks, plains.size());
  MsgChunk whole;
  std::string got = reassemble(plains, whole);
  TEST_ASSERT_LESS_THAN(content.size(), got.size());
  TEST_ASSERT_TRUE(got.size() >= 3 && got.compare(got.size() - 3, 3, "\xE2\x80\xA6") == 0);
  TEST_ASSERT_TRUE(got.compare(0, got.size() - 3, content, 0, got.size() - 3) == 0);
}

void test_empty_content_is_one_chunk() {
  auto plains = encodeMsg("general", "m4", "rain", 1, kAttachment, "");
  TEST_ASSERT_EQUAL(1, plains.size());
  MsgChunk c;
  TEST_ASSERT_TRUE(decodeMsg(plains[0].data(), plains[0].size(), c));
  TEST_ASSERT_EQUAL(kAttachment, c.flags);
  TEST_ASSERT_TRUE(c.content.empty());
}

void test_delete_roundtrip() {
  auto p = encodeDelete("general", "m1");
  std::string room, id;
  TEST_ASSERT_TRUE(decodeDelete(p.data(), p.size(), room, id));
  TEST_ASSERT_EQUAL_STRING("general", room.c_str());
  TEST_ASSERT_EQUAL_STRING("m1", id.c_str());
}

void test_beacon_drops_rooms_to_fit() {
  Beacon b;
  b.csState = 2;
  b.user = "oumike";
  for (int i = 0; i < 40; i++) {
    char slug[32];
    snprintf(slug, sizeof slug, "room-%015d", i);  // 20 chars
    b.rooms.push_back({slug, std::string("Name ") + slug, i});
  }
  size_t dropped = 0;
  auto p = encodeBeacon(b, &dropped);
  TEST_ASSERT_LESS_OR_EQUAL(kMaxPlain, p.size());
  TEST_ASSERT_GREATER_THAN(0, dropped);
  Beacon got;
  TEST_ASSERT_TRUE(decodeBeacon(p.data(), p.size(), got));
  TEST_ASSERT_EQUAL(40 - dropped, got.rooms.size());
  TEST_ASSERT_EQUAL_STRING(b.rooms[0].slug.c_str(), got.rooms[0].slug.c_str());
  TEST_ASSERT_TRUE(got.rooms.back().lastMessageAt == int64_t(got.rooms.size() - 1));
}

void test_catchup_bounds() {
  Catchup c;
  for (int n : {0, 51}) {
    auto p = encodeCatchup(Catchup{"general", uint8_t(n), 0});
    TEST_ASSERT_FALSE(decodeCatchup(p.data(), p.size(), c));
  }
  auto p = encodeCatchup(Catchup{"general", 50, 1234});
  TEST_ASSERT_TRUE(decodeCatchup(p.data(), p.size(), c));
  TEST_ASSERT_EQUAL(50, c.count);
  TEST_ASSERT_TRUE(c.after == 1234);
}

void test_replay_guard() {
  ReplayGuard g;
  const uint32_t s = 0xAAAA, t = 0xBBBB;
  TEST_ASSERT_TRUE(g.accept(s, 5));
  TEST_ASSERT_FALSE(g.accept(s, 5));
  TEST_ASSERT_TRUE(g.accept(s, 4));
  TEST_ASSERT_TRUE(g.accept(s, 70));
  TEST_ASSERT_FALSE(g.accept(s, 5));  // older than newest - 64
  TEST_ASSERT_TRUE(g.accept(t, 5));
  TEST_ASSERT_FALSE(g.accept(s, 70));
}

void test_reassembler_timeout() {
  auto plains = encodeMsg("general", "m5", "rain", 1, 0, std::string(400, 'x'));
  TEST_ASSERT_EQUAL(2, plains.size());
  MsgChunk c0, c1, out;
  TEST_ASSERT_TRUE(decodeMsg(plains[0].data(), plains[0].size(), c0));
  TEST_ASSERT_TRUE(decodeMsg(plains[1].data(), plains[1].size(), c1));
  Reassembler r;
  TEST_ASSERT_FALSE(r.add(c0, 0, out));
  r.expire(60001);
  TEST_ASSERT_FALSE(r.add(c1, 60001, out));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_seal_matches_vectors);
  RUN_TEST(test_encoders_match_vectors);
  RUN_TEST(test_open_roundtrip);
  RUN_TEST(test_open_rejects_garbage);
  RUN_TEST(test_chunk_utf8_boundaries);
  RUN_TEST(test_chunk_cap_15);
  RUN_TEST(test_empty_content_is_one_chunk);
  RUN_TEST(test_delete_roundtrip);
  RUN_TEST(test_beacon_drops_rooms_to_fit);
  RUN_TEST(test_catchup_bounds);
  RUN_TEST(test_replay_guard);
  RUN_TEST(test_reassembler_timeout);
  return UNITY_END();
}
