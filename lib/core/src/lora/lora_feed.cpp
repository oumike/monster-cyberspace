// SPDX-License-Identifier: GPL-3.0-or-later
#include "lora/lora_feed.h"

#include "chat/mention.h"

namespace rc {
namespace lora {

LoraFeed::LoraFeed(size_t perRoomCap) : cap_(perRoomCap) {}

FeedChange LoraFeed::onMsg(const MsgChunk& w, int64_t) {
  FeedChange c;
  if (w.room.empty() || w.id.empty()) return c;
  auto it = stores_.find(w.room);
  if (it == stores_.end()) it = stores_.emplace(w.room, ChatStore(cap_)).first;
  ChatStore& s = it->second;
  const bool fresh = s.find(w.id) == nullptr;

  CircMessage m;
  m.id = w.id;
  m.username = w.user;
  m.content = w.content;
  if (m.content.empty() && (w.flags & kAttachment)) m.content = "[attachment]";
  m.timestamp = w.ts;
  m.isChatAdmin = w.flags & kAdmin;
  m.isAction = w.flags & kAction;
  m.deleted = w.flags & kDeleted;
  s.upsert(m);
  c.room = w.room;

  if (fresh && !(w.flags & kCatchup) && !m.deleted && !self_.empty() && w.user != self_ &&
      mentionsUser(m.content, self_)) {
    c.mention = true;
    c.mentionText = "@" + w.user + " in #" + w.room + ": " + m.content;
    c.mentionAt = w.ts;
  }
  return c;
}

FeedChange LoraFeed::onDelete(const std::string& room, const std::string& id) {
  FeedChange c;
  auto it = stores_.find(room);
  if (it == stores_.end()) return c;
  CircMessage* m = it->second.find(id);
  if (!m) return c;
  CircMessage copy = *m;
  copy.deleted = true;
  it->second.upsert(std::move(copy));
  c.room = room;
  return c;
}

FeedChange LoraFeed::onBeacon(const Beacon& b, int64_t monoMs) {
  FeedChange c;
  std::vector<RoomInfo> rooms;
  rooms.reserve(b.rooms.size());
  int order = 0;
  for (const BeaconRoom& r : b.rooms) {
    RoomInfo ri;
    ri.id = r.slug;
    ri.slug = r.slug;
    ri.name = r.name;
    ri.lastMessageAt = r.lastMessageAt;
    ri.sortOrder = order++;
    rooms.push_back(std::move(ri));
  }
  auto same = [](const std::vector<RoomInfo>& a, const std::vector<RoomInfo>& o) {
    if (a.size() != o.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
      if (a[i].slug != o[i].slug || a[i].name != o[i].name || a[i].lastMessageAt != o[i].lastMessageAt)
        return false;
    return true;
  };
  if (!heard_ || !same(rooms, rooms_)) {
    rooms_ = std::move(rooms);
    c.rooms = true;
  }
  if (b.user != self_) {
    self_ = b.user;
    c.self = true;
  }
  heard_ = true;
  csState_ = b.csState;
  beaconMono_ = monoMs;
  beaconClockMs_ = b.clockMs;
  const int conn = connState(monoMs);
  if (conn != lastConn_) {
    lastConn_ = conn;
    c.conn = true;
  }
  return c;
}

int LoraFeed::connState(int64_t monoMs) const {
  if (!heard_ || monoMs - beaconMono_ > kBeaconTtlMs) return 0;
  return csState_ == 2 ? 2 : 1;
}

const ChatStore* LoraFeed::room(const std::string& slug) const {
  auto it = stores_.find(slug);
  return it == stores_.end() ? nullptr : &it->second;
}

Catchup LoraFeed::catchupFor(const std::string& slug, uint8_t amount) const {
  Catchup c;
  c.room = slug;
  c.count = amount;
  const ChatStore* s = room(slug);
  c.after = (s && s->size()) ? s->newestTimestamp() : 0;
  return c;
}

bool LoraFeed::planCatchup(const std::string& slug, uint8_t amount, int64_t monoMs, Catchup& out) {
  if (amount == 0) return false;
  auto it = lastCatchup_.find(slug);
  const bool first = it == lastCatchup_.end();
  if (!first && monoMs - it->second < kCatchupGapMs) return false;
  lastCatchup_[slug] = monoMs;
  out = catchupFor(slug, amount < kMaxCatchup ? amount : kMaxCatchup);
  if (first) out.after = 0;
  return true;
}

}  // namespace lora
}  // namespace rc
