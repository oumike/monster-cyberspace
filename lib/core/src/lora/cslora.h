// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// LoRa wire format v1 (docs/superpowers/specs/2026-12-23-cyberspace-lora-design.md
// §6): framing, AES-256-GCM, MSG chunking, beacon, catch-up and replay checks.
// Kept byte-identical in the monster-cyberspace-lora gateway.

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace rc::lora {

constexpr uint8_t kMagic = 0xC5, kVersion = 1;
constexpr size_t kHeaderLen = 11, kTagLen = 8, kMaxPacket = 255;
constexpr size_t kMaxPlain = kMaxPacket - kHeaderLen - kTagLen;  // 236
constexpr uint8_t kMaxChunks = 15;
constexpr uint8_t kMaxCatchup = 50;

enum class PktType : uint8_t { Msg = 0x01, Delete = 0x02, Beacon = 0x03, Catchup = 0x80 };
enum MsgFlag : uint8_t { kAdmin = 1, kDeleted = 2, kAttachment = 4, kCatchup = 8, kAction = 16 };

using Key = std::array<uint8_t, 32>;

struct Header {
  uint8_t type = 0;
  uint32_t sender = 0;
  uint32_t counter = 0;
};

// out = header ‖ ciphertext ‖ 8-byte tag. False if plain is longer than kMaxPlain.
bool seal(const Key& key, const Header& h, const uint8_t* plain, size_t n,
          std::vector<uint8_t>& out);
// False for a short packet, unknown magic or version, or a bad tag.
bool open(const Key& key, const uint8_t* pkt, size_t n, Header& h, std::vector<uint8_t>& plain);

struct MsgChunk {
  std::string room, id, user, content;
  int64_t ts = 0;
  uint8_t flags = 0, index = 0, count = 1;
};

// Plaintexts for one message, each <= kMaxPlain, split on UTF-8 boundaries.
// Content past kMaxChunks chunks is cut and ends in "…".
std::vector<std::vector<uint8_t>> encodeMsg(const std::string& room, const std::string& id,
                                            const std::string& user, int64_t ts, uint8_t flags,
                                            const std::string& content);
bool decodeMsg(const uint8_t* p, size_t n, MsgChunk& out);

std::vector<uint8_t> encodeDelete(const std::string& room, const std::string& id);
bool decodeDelete(const uint8_t* p, size_t n, std::string& room, std::string& id);

struct BeaconRoom {
  std::string slug, name;
  int64_t lastMessageAt = 0;
};
struct Beacon {
  uint8_t csState = 0;  // 0 offline, 1 reconnecting, 2 live
  int64_t clockMs = 0;
  std::string user;
  std::vector<BeaconRoom> rooms;
};
// Drops rooms from the end until it fits kMaxPlain; *dropped = how many.
std::vector<uint8_t> encodeBeacon(const Beacon& b, size_t* dropped = nullptr);
bool decodeBeacon(const uint8_t* p, size_t n, Beacon& out);

struct Catchup {
  std::string room;
  uint8_t count = 0;
  int64_t after = 0;
};
std::vector<uint8_t> encodeCatchup(const Catchup& c);
bool decodeCatchup(const uint8_t* p, size_t n, Catchup& out);  // false if count is 0 or > 50

// Remembers the last 64 counters of up to 8 senders (least recently heard
// evicted). accept() is true the first time a (sender, counter) is seen.
class ReplayGuard {
 public:
  bool accept(uint32_t sender, uint32_t counter);

 private:
  struct Window {
    uint32_t newest = 0;
    uint64_t seen = 0;  // bit i = newest - i accepted
    uint64_t lastUse = 0;
  };
  std::map<uint32_t, Window> windows_;
  uint64_t tick_ = 0;
};

// Joins MSG chunks into whole messages.
class Reassembler {
 public:
  static constexpr int64_t kTimeoutMs = 60000;
  // True when chunk completes a message: out = whole message (index 0, count 1).
  bool add(const MsgChunk& chunk, int64_t monoMs, MsgChunk& out);
  void expire(int64_t monoMs);  // drops partials older than kTimeoutMs

 private:
  struct Partial {
    MsgChunk first;
    std::vector<std::string> parts;
    std::vector<bool> have;
    int64_t startMs = 0;
  };
  std::map<std::string, Partial> partials_;  // key: room + '\0' + id
};

}  // namespace rc::lora
