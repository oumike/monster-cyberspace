// SPDX-License-Identifier: GPL-3.0-or-later
#include "chat/lora_chat_source.h"

#if RC_HAS_LORA && !RC_FAKE_API

#include <Arduino.h>
#include <Preferences.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <sys/time.h>

#include <algorithm>
#include <atomic>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "app/queues.h"
#include "hal/board.h"
#include "lora/cslora.h"
#include "lora/lora_config.h"
#include "lora/lora_feed.h"
#include "store/locked_chat.h"

namespace rc {

namespace {

constexpr const char* kReadOnly = "Read-only over LoRa";
constexpr const char* kNotHere = "Not available over LoRa";
constexpr const char* kNoKey = "Set the LoRa key in web config";
constexpr const char* kNoRadio = "LoRa radio not found";
constexpr const char* kNoNvs = "LoRa off: couldn't save its counter";
// The counter is reserved in NVS this many packets ahead, so a reboot never
// reuses a nonce.
constexpr uint32_t kCtrStep = 64;
constexpr int64_t kClockUnsetMs = 1700000000000LL;

int64_t mono() { return esp_timer_get_time() / 1000; }

int64_t epochMs() {
  timeval tv;
  gettimeofday(&tv, nullptr);
  return int64_t(tv.tv_sec) * 1000 + tv.tv_usec / 1000;
}

void banner(const char* text) { postEvent(Event{EvtType::Banner, text, 0, false}); }

class LoraChatSource : public ChatSource {
 public:
  void command(const Command& c) override;
  void start(const Settings& s);

 private:
  static void taskMain(void* self) { static_cast<LoraChatSource*>(self)->run(); }
  void run();
  void receive(const uint8_t* pkt, size_t n);
  void apply(const lora::FeedChange& ch);
  void fillOpenRoom();
  void sendCatchup(const lora::Catchup& c);
  void setConn(int code);
  bool loadIds();
  bool reserve(uint32_t upTo);

  std::mutex mu_;  // feed_, open_, pending_
  lora::LoraFeed feed_;
  std::string open_;
  std::vector<lora::Catchup> pending_;
  uint8_t catchup_ = 10;
  std::atomic<bool> up_{false};  // the radio is running

  // The LoRa task only.
  lora::Key key_{};
  lora::ReplayGuard guard_;
  lora::Reassembler parts_;
  uint32_t id_ = 0, ctr_ = 0, reserved_ = 0;
  int conn_ = -1;
  std::string self_;
};

LoraChatSource& source() {
  static LoraChatSource s;
  return s;
}

void LoraChatSource::start(const Settings& s) {
  catchup_ = s.lora.catchup;
  postEvent(Event{EvtType::AuthState, "lora", 1});
  if (!lora::keyFromB64(s.lora.keyB64, key_)) {
    setConn(0);
    banner(kNoKey);
    Serial.println("[lora] no key: radio off");
    return;
  }
  board::LoraParams p{s.lora.mhz, s.lora.bwKhz, s.lora.sf, s.lora.cr, s.lora.txDbm};
  if (!board::loraBegin(p)) {
    setConn(0);
    banner(kNoRadio);
    return;
  }
  // Without a saved reservation a reboot could reuse a nonce: stay off.
  if (!loadIds()) {
    setConn(0);
    banner(kNoNvs);
    Serial.println("[lora] counter not saved: radio idle");
    return;
  }
  setConn(0);
  up_ = true;
  xTaskCreatePinnedToCore(taskMain, "lora", 8192, this, 3, nullptr, 0);
}

bool LoraChatSource::loadIds() {
  Preferences prefs;
  if (!prefs.begin("rclora", false)) return false;
  id_ = prefs.getUInt("id", 0);
  bool ok = true;
  if (id_ == 0) {
    while (id_ == 0) id_ = esp_random();
    ok = prefs.putUInt("id", id_) == sizeof(uint32_t);
  }
  ctr_ = prefs.getUInt("ctr", 0);
  prefs.end();
  return ok && reserve(ctr_ + kCtrStep);
}

// Saves `upTo` as the first counter the next boot may use; reserved_ moves
// only once it is on flash.
bool LoraChatSource::reserve(uint32_t upTo) {
  Preferences prefs;
  if (!prefs.begin("rclora", false)) return false;
  const bool ok = prefs.putUInt("ctr", upTo) == sizeof(uint32_t);
  prefs.end();
  if (ok) reserved_ = upTo;
  return ok;
}

void LoraChatSource::setConn(int code) {
  if (code == conn_) return;
  conn_ = code;
  postEvent(Event{EvtType::ConnState, "", code});
}

void LoraChatSource::run() {
  uint8_t buf[lora::kMaxPacket];
  int64_t nextCheck = 0;
  for (;;) {
    int16_t rssi = 0;
    size_t n;
    while ((n = board::loraReceive(buf, sizeof buf, &rssi)) > 0) receive(buf, n);

    std::vector<lora::Catchup> out;
    {
      std::lock_guard<std::mutex> g(mu_);
      out.swap(pending_);
    }
    for (const auto& c : out) sendCatchup(c);

    const int64_t now = mono();
    if (now >= nextCheck) {
      nextCheck = now + 1000;
      parts_.expire(now);
      int conn;
      {
        std::lock_guard<std::mutex> g(mu_);
        conn = feed_.connState(now);
      }
      setConn(conn);
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

void LoraChatSource::receive(const uint8_t* pkt, size_t n) {
  lora::Header h;
  std::vector<uint8_t> plain;
  if (!lora::open(key_, pkt, n, h, plain)) return;  // a stranger's packet, or noise
  if (h.sender == id_ || !guard_.accept(h.sender, h.counter)) return;
  const int64_t now = mono();
  lora::FeedChange ch;
  switch (static_cast<lora::PktType>(h.type)) {
    case lora::PktType::Msg: {
      lora::MsgChunk chunk, whole;
      if (!lora::decodeMsg(plain.data(), plain.size(), chunk)) return;
      if (!parts_.add(chunk, now, whole)) return;
      std::lock_guard<std::mutex> g(mu_);
      ch = feed_.onMsg(whole, now);
      break;
    }
    case lora::PktType::Delete: {
      std::string room, id;
      if (!lora::decodeDelete(plain.data(), plain.size(), room, id)) return;
      std::lock_guard<std::mutex> g(mu_);
      ch = feed_.onDelete(room, id);
      break;
    }
    case lora::PktType::Beacon: {
      lora::Beacon b;
      if (!lora::decodeBeacon(plain.data(), plain.size(), b)) return;
      if (epochMs() < kClockUnsetMs && b.clockMs >= kClockUnsetMs) {
        timeval tv{time_t(b.clockMs / 1000), suseconds_t((b.clockMs % 1000) * 1000)};
        settimeofday(&tv, nullptr);
      }
      std::lock_guard<std::mutex> g(mu_);
      ch = feed_.onBeacon(b, now);
      break;
    }
    default:
      return;  // newer gateways may send types this build doesn't know
  }
  apply(ch);
}

// Copies what changed into the UI's state and tells the screens.
void LoraChatSource::apply(const lora::FeedChange& ch) {
  if (ch.rooms || ch.self) {
    std::lock_guard<std::mutex> g(mu_);
    const auto rooms = feed_.rooms();
    const std::string self = feed_.self();
    lockedChat().with([&](ChatState& s) {
      // Keep a room's newest message time when it is newer than the beacon's.
      std::map<std::string, int64_t> last;
      for (const auto& r : s.rooms) last[r.slug] = r.lastMessageAt;
      s.rooms = rooms;
      for (auto& r : s.rooms) r.lastMessageAt = std::max(r.lastMessageAt, last[r.slug]);
      s.self = self;
    });
  }
  if (ch.self) {
    std::lock_guard<std::mutex> g(mu_);
    self_ = feed_.self();
    postEvent(Event{EvtType::AuthState, self_.empty() ? std::string("lora") : self_, 1});
  }
  if (ch.rooms) postEvent(Event{EvtType::RoomsUpdated});
  if (!ch.room.empty()) {
    bool open;
    int64_t newest = -1;
    {
      std::lock_guard<std::mutex> g(mu_);
      open = ch.room == open_;
      if (const ChatStore* st = feed_.room(ch.room)) newest = st->newestTimestamp();
    }
    bool bumped = lockedChat().with([&](ChatState& s) {
      for (auto& r : s.rooms)
        if (r.slug == ch.room && newest > r.lastMessageAt) {
          r.lastMessageAt = newest;
          return true;
        }
      return false;
    });
    if (open) fillOpenRoom();
    if (bumped) postEvent(Event{EvtType::RoomsUpdated});
  }
  if (ch.mention) {
    Event ev{EvtType::MentionAlert, ch.mentionText};
    ev.arg = ch.room;
    ev.at = ch.mentionAt;
    postEvent(std::move(ev));
  }
}

// The open room's messages into the UI's store.
void LoraChatSource::fillOpenRoom() {
  std::vector<CircMessage> msgs;
  std::string slug;
  {
    std::lock_guard<std::mutex> g(mu_);
    slug = open_;
    if (const ChatStore* st = feed_.room(slug))
      msgs.assign(st->messages().begin(), st->messages().end());
  }
  if (slug.empty()) return;
  const bool done = lockedChat().with([&](ChatState& s) {
    if (s.roomSlug != slug || s.dm) return false;
    s.store.replaceAll(std::move(msgs));
    s.noOlder = true;
    return true;
  });
  if (done) postEvent(Event{EvtType::RoomChanged});
}

void LoraChatSource::sendCatchup(const lora::Catchup& c) {
  if (ctr_ >= reserved_ && !reserve(ctr_ + kCtrStep)) {
    Serial.println("[lora] counter not saved: catch-up not sent");
    return;
  }
  lora::Header h;
  h.type = static_cast<uint8_t>(lora::PktType::Catchup);
  h.sender = id_;
  h.counter = ctr_++;
  const std::vector<uint8_t> plain = lora::encodeCatchup(c);
  std::vector<uint8_t> pkt;
  if (!lora::seal(key_, h, plain.data(), plain.size(), pkt)) return;
  board::loraSend(pkt.data(), pkt.size());
}

void LoraChatSource::command(const Command& c) {
  switch (c.type) {
    case CmdType::OpenRoom: {
      {
        std::lock_guard<std::mutex> g(mu_);
        open_ = c.a;
      }
      lockedChat().with([&](ChatState& s) {
        s.roomSlug = c.a;
        s.dm = false;
        s.store.clear();
        s.presence.clear();
        s.typing.clear();
        s.noOlder = true;
      });
      fillOpenRoom();
      lockedChat().with([&](ChatState& s) { s.readAt[c.a] = s.store.newestTimestamp(); });
      if (up_) {
        std::lock_guard<std::mutex> g(mu_);
        lora::Catchup req;
        if (feed_.planCatchup(c.a, catchup_, mono(), req)) pending_.push_back(req);
      }
      postEvent(Event{EvtType::RoomChanged});
      postEvent(Event{EvtType::PresenceUpdated});
      break;
    }
    case CmdType::CloseRoom:
      {
        std::lock_guard<std::mutex> g(mu_);
        open_.clear();
      }
      lockedChat().with([](ChatState& s) {
        s.roomSlug.clear();
        s.dm = false;
        s.store.clear();
        s.presence.clear();
        s.typing.clear();
      });
      postEvent(Event{EvtType::RoomChanged});
      break;
    case CmdType::MarkRead:
      lockedChat().with([&](ChatState& s) {
        const std::string slug = c.a.empty() ? s.roomSlug : c.a;
        if (!slug.empty()) s.readAt[slug] = std::max(s.readAt[slug], s.store.newestTimestamp());
      });
      break;
    case CmdType::MarkRoomsRead:
      lockedChat().with([](ChatState& s) {
        for (const auto& r : s.rooms) s.readAt[r.slug] = std::max(s.readAt[r.slug], r.lastMessageAt);
      });
      postEvent(Event{EvtType::RoomsRead, "Marked all rooms read"});
      break;
    case CmdType::RefreshRooms:
      postEvent(Event{EvtType::RoomsUpdated});
      break;
    case CmdType::WifiScan:
    case CmdType::WifiJoin:
    case CmdType::WifiForget:
    case CmdType::SetupAp:
    case CmdType::ScreenOff:
    case CmdType::ScreenOn:
    case CmdType::Activity:
      if (!postCommand(c)) refuseCommand(c);
      break;
    // Sent by the room on its own (the user list, scrolling to the top):
    // nothing to say, and nothing to load.
    case CmdType::OpenPresence:
    case CmdType::ClosePresence:
      postEvent(Event{EvtType::PresenceUpdated});
      break;
    case CmdType::LoadOlder:
      postEvent(Event{EvtType::OlderLoaded, "", 0});
      break;
    case CmdType::Send:
      postEvent(Event{EvtType::SendDone, kReadOnly, 0, false});
      banner(kReadOnly);
      break;
    case CmdType::Delete:
    case CmdType::Flag:
    case CmdType::Typing:
      banner(kReadOnly);
      break;
    default:
      banner(kNotHere);
      break;
  }
}

}  // namespace

ChatSource& loraChatSource() { return source(); }
void startLoraChatSource(const Settings& s) { source().start(s); }

}  // namespace rc

#endif
