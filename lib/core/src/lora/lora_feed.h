// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "chat/chat_store.h"
#include "cs/api_parse.h"
#include "lora/cslora.h"

namespace rc {
namespace lora {

// What a packet changed, for the UI to refresh.
struct FeedChange {
  bool rooms = false, conn = false, self = false;
  std::string room;  // room whose messages changed, "" none
  bool mention = false;
  std::string mentionText;
  int64_t mentionAt = 0;
};

// Rooms and messages as heard from the gateway. Portable: no radio, no clock.
class LoraFeed {
 public:
  static constexpr int64_t kBeaconTtlMs = 720000;

  explicit LoraFeed(size_t perRoomCap = 200);

  // `whole` is a reassembled message. Catch-up messages never mention.
  FeedChange onMsg(const MsgChunk& whole, int64_t monoMs);
  FeedChange onDelete(const std::string& room, const std::string& id);
  FeedChange onBeacon(const Beacon& b, int64_t monoMs);

  // 2 live, 1 gateway reconnecting, 0 nothing heard within kBeaconTtlMs.
  int connState(int64_t monoMs) const;
  const ChatStore* room(const std::string& slug) const;
  const std::vector<RoomInfo>& rooms() const { return rooms_; }
  const std::string& self() const { return self_; }
  Catchup catchupFor(const std::string& slug, uint8_t amount) const;
  // The catch-up to send when `slug` opens: false when amount is 0 or the
  // room asked within kCatchupGapMs. The first ask per room since boot is
  // from the start (after 0), so a reboot's gap fills; later ones resume
  // after the newest message held. amount is capped at kMaxCatchup.
  static constexpr int64_t kCatchupGapMs = 30000;
  bool planCatchup(const std::string& slug, uint8_t amount, int64_t monoMs, Catchup& out);
  int64_t lastBeaconClockMs() const { return beaconClockMs_; }

 private:
  size_t cap_;
  std::map<std::string, ChatStore> stores_;
  std::vector<RoomInfo> rooms_;
  std::string self_;
  bool heard_ = false;
  uint8_t csState_ = 0;
  int64_t beaconMono_ = 0, beaconClockMs_ = 0;
  int lastConn_ = 0;
  std::map<std::string, int64_t> lastCatchup_;
};

}  // namespace lora
}  // namespace rc
