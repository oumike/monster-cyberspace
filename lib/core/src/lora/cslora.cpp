// SPDX-License-Identifier: GPL-3.0-or-later
#include "lora/cslora.h"

#include <algorithm>
#include <cstring>

#include "lora/crypto/AES.h"
#include "lora/crypto/GCM.h"

namespace rc::lora {
namespace {

// MSG header strings are cut to this so every chunk keeps room for content.
constexpr size_t kMsgFieldMax = 64;
constexpr size_t kStr8Max = 255;
const char kEllipsis[] = "\xE2\x80\xA6";

bool isCont(uint8_t c) { return (c & 0xC0) == 0x80; }

// Largest length <= max that does not split a UTF-8 sequence of s.
size_t utf8Cut(const std::string& s, size_t from, size_t max) {
  if (s.size() - from <= max) return s.size() - from;
  size_t n = max;
  while (n > 0 && isCont(uint8_t(s[from + n]))) n--;
  return n;
}

std::string cut(const std::string& s, size_t max) { return s.substr(0, utf8Cut(s, 0, max)); }

class Writer {
 public:
  explicit Writer(std::vector<uint8_t>& out) : out_(out) {}
  void u8(uint8_t v) { out_.push_back(v); }
  void u64(int64_t v) {
    for (int i = 0; i < 8; i++) out_.push_back(uint8_t(uint64_t(v) >> (8 * i)));
  }
  void str8(const std::string& s) {
    std::string c = cut(s, kStr8Max);
    u8(uint8_t(c.size()));
    out_.insert(out_.end(), c.begin(), c.end());
  }
  void bytes(const std::string& s) { out_.insert(out_.end(), s.begin(), s.end()); }

 private:
  std::vector<uint8_t>& out_;
};

class Reader {
 public:
  Reader(const uint8_t* p, size_t n) : p_(p), n_(n) {}
  bool u8(uint8_t& v) {
    if (pos_ + 1 > n_) return false;
    v = p_[pos_++];
    return true;
  }
  bool u64(int64_t& v) {
    if (pos_ + 8 > n_) return false;
    uint64_t r = 0;
    for (int i = 0; i < 8; i++) r |= uint64_t(p_[pos_ + i]) << (8 * i);
    pos_ += 8;
    v = int64_t(r);
    return true;
  }
  bool str8(std::string& s) {
    uint8_t len;
    if (!u8(len) || pos_ + len > n_) return false;
    s.assign(reinterpret_cast<const char*>(p_ + pos_), len);
    pos_ += len;
    return true;
  }
  std::string rest() {
    std::string s(reinterpret_cast<const char*>(p_ + pos_), n_ - pos_);
    pos_ = n_;
    return s;
  }
  bool done() const { return pos_ == n_; }

 private:
  const uint8_t* p_;
  size_t n_, pos_ = 0;
};

void putU32(uint8_t* p, uint32_t v) {
  for (int i = 0; i < 4; i++) p[i] = uint8_t(v >> (8 * i));
}
uint32_t getU32(const uint8_t* p) {
  return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}

void writeHeader(uint8_t* p, const Header& h) {
  p[0] = kMagic;
  p[1] = kVersion;
  p[2] = h.type;
  putU32(p + 3, h.sender);
  putU32(p + 7, h.counter);
}

void startGcm(GCM<AES256>& gcm, const Key& key, const uint8_t* header) {
  uint8_t nonce[12] = {};
  std::memcpy(nonce, header + 3, 8);  // sender ‖ counter, both little-endian
  gcm.setKey(key.data(), key.size());
  gcm.setIV(nonce, sizeof nonce);
  gcm.addAuthData(header, kHeaderLen);
}

std::vector<uint8_t> msgPlain(const std::string& room, const std::string& id,
                              const std::string& user, int64_t ts, uint8_t flags, uint8_t index,
                              uint8_t count, const std::string& content) {
  std::vector<uint8_t> p;
  Writer w(p);
  w.str8(room);
  w.str8(id);
  w.str8(user);
  w.u64(ts);
  w.u8(flags);
  w.u8(uint8_t(index << 4 | count));
  w.bytes(content);
  return p;
}

}  // namespace

bool seal(const Key& key, const Header& h, const uint8_t* plain, size_t n,
          std::vector<uint8_t>& out) {
  if (n > kMaxPlain) return false;
  out.assign(kHeaderLen + n + kTagLen, 0);
  writeHeader(out.data(), h);
  GCM<AES256> gcm;
  startGcm(gcm, key, out.data());
  if (n) gcm.encrypt(out.data() + kHeaderLen, plain, n);
  gcm.computeTag(out.data() + kHeaderLen + n, kTagLen);
  gcm.clear();
  return true;
}

bool open(const Key& key, const uint8_t* pkt, size_t n, Header& h, std::vector<uint8_t>& plain) {
  if (n < kHeaderLen + kTagLen || n > kMaxPacket) return false;
  if (pkt[0] != kMagic || pkt[1] != kVersion) return false;
  size_t len = n - kHeaderLen - kTagLen;
  std::vector<uint8_t> buf(len);
  GCM<AES256> gcm;
  startGcm(gcm, key, pkt);
  if (len) gcm.decrypt(buf.data(), pkt + kHeaderLen, len);
  bool ok = gcm.checkTag(pkt + kHeaderLen + len, kTagLen);
  gcm.clear();
  if (!ok) return false;
  h.type = pkt[2];
  h.sender = getU32(pkt + 3);
  h.counter = getU32(pkt + 7);
  plain.swap(buf);
  return true;
}

std::vector<std::vector<uint8_t>> encodeMsg(const std::string& room, const std::string& id,
                                            const std::string& user, int64_t ts, uint8_t flags,
                                            const std::string& content) {
  std::string r = cut(room, kMsgFieldMax), i = cut(id, kMsgFieldMax), u = cut(user, kMsgFieldMax);
  const size_t budget = kMaxPlain - (3 + r.size() + i.size() + u.size() + 8 + 2);

  std::vector<std::string> parts;
  size_t pos = 0;
  while (pos < content.size() && parts.size() < kMaxChunks) {
    size_t n = utf8Cut(content, pos, budget);
    parts.push_back(content.substr(pos, n));
    pos += n;
  }
  if (pos < content.size()) {  // overflow: last chunk ends in "…"
    std::string& last = parts.back();
    last = cut(last, budget - (sizeof kEllipsis - 1)) + kEllipsis;
  }
  if (parts.empty()) parts.emplace_back();

  std::vector<std::vector<uint8_t>> out;
  const uint8_t count = uint8_t(parts.size());
  for (uint8_t k = 0; k < count; k++) out.push_back(msgPlain(r, i, u, ts, flags, k, count, parts[k]));
  return out;
}

bool decodeMsg(const uint8_t* p, size_t n, MsgChunk& out) {
  Reader rd(p, n);
  MsgChunk c;
  uint8_t ic;
  if (!rd.str8(c.room) || !rd.str8(c.id) || !rd.str8(c.user) || !rd.u64(c.ts) ||
      !rd.u8(c.flags) || !rd.u8(ic))
    return false;
  c.index = ic >> 4;
  c.count = ic & 0x0F;
  if (c.count == 0 || c.index >= c.count || c.room.empty() || c.id.empty()) return false;
  c.content = rd.rest();
  out = std::move(c);
  return true;
}

std::vector<uint8_t> encodeDelete(const std::string& room, const std::string& id) {
  std::vector<uint8_t> p;
  Writer w(p);
  w.str8(room);
  w.str8(id);
  return p;
}

bool decodeDelete(const uint8_t* p, size_t n, std::string& room, std::string& id) {
  Reader rd(p, n);
  std::string r, i;
  if (!rd.str8(r) || !rd.str8(i) || !rd.done() || r.empty() || i.empty()) return false;
  room = std::move(r);
  id = std::move(i);
  return true;
}

std::vector<uint8_t> encodeBeacon(const Beacon& b, size_t* dropped) {
  size_t keep = std::min<size_t>(b.rooms.size(), 255);
  std::vector<uint8_t> p;
  for (;; keep--) {
    p.clear();
    Writer w(p);
    w.u8(b.csState);
    w.u64(b.clockMs);
    w.str8(b.user);
    w.u8(uint8_t(keep));
    for (size_t k = 0; k < keep; k++) {
      w.str8(b.rooms[k].slug);
      w.str8(b.rooms[k].name);
      w.u64(b.rooms[k].lastMessageAt);
    }
    if (p.size() <= kMaxPlain || keep == 0) break;
  }
  if (dropped) *dropped = b.rooms.size() - keep;
  return p;
}

bool decodeBeacon(const uint8_t* p, size_t n, Beacon& out) {
  Reader rd(p, n);
  Beacon b;
  uint8_t count;
  if (!rd.u8(b.csState) || !rd.u64(b.clockMs) || !rd.str8(b.user) || !rd.u8(count)) return false;
  for (uint8_t k = 0; k < count; k++) {
    BeaconRoom r;
    if (!rd.str8(r.slug) || !rd.str8(r.name) || !rd.u64(r.lastMessageAt)) return false;
    b.rooms.push_back(std::move(r));
  }
  if (!rd.done()) return false;
  out = std::move(b);
  return true;
}

std::vector<uint8_t> encodeCatchup(const Catchup& c) {
  std::vector<uint8_t> p;
  Writer w(p);
  w.str8(c.room);
  w.u8(c.count);
  w.u64(c.after);
  return p;
}

bool decodeCatchup(const uint8_t* p, size_t n, Catchup& out) {
  Reader rd(p, n);
  Catchup c;
  if (!rd.str8(c.room) || !rd.u8(c.count) || !rd.u64(c.after) || !rd.done()) return false;
  if (c.room.empty() || c.count == 0 || c.count > kMaxCatchup) return false;
  out = std::move(c);
  return true;
}

bool ReplayGuard::accept(uint32_t sender, uint32_t counter) {
  tick_++;
  auto it = windows_.find(sender);
  if (it == windows_.end()) {
    if (windows_.size() >= 8) {
      auto oldest = windows_.begin();
      for (auto w = windows_.begin(); w != windows_.end(); ++w)
        if (w->second.lastUse < oldest->second.lastUse) oldest = w;
      windows_.erase(oldest);
    }
    windows_[sender] = Window{counter, 1, tick_};
    return true;
  }
  Window& w = it->second;
  if (counter > w.newest) {
    uint32_t shift = counter - w.newest;
    w.seen = shift >= 64 ? 0 : w.seen << shift;
    w.seen |= 1;
    w.newest = counter;
  } else {
    uint32_t back = w.newest - counter;
    if (back >= 64) return false;
    uint64_t bit = uint64_t(1) << back;
    if (w.seen & bit) return false;
    w.seen |= bit;
  }
  w.lastUse = tick_;
  return true;
}

bool Reassembler::add(const MsgChunk& chunk, int64_t monoMs, MsgChunk& out) {
  if (chunk.count == 0 || chunk.index >= chunk.count) return false;
  if (chunk.count == 1) {
    out = chunk;
    out.index = 0;
    return true;
  }
  std::string key = chunk.room + '\0' + chunk.id;
  auto it = partials_.find(key);
  if (it != partials_.end() && it->second.parts.size() != chunk.count) {
    partials_.erase(it);
    it = partials_.end();
  }
  if (it == partials_.end()) {
    if (partials_.size() >= 16) {  // a flood of strays can't grow this without bound
      auto oldest = partials_.begin();
      for (auto p = partials_.begin(); p != partials_.end(); ++p)
        if (p->second.startMs < oldest->second.startMs) oldest = p;
      partials_.erase(oldest);
    }
    Partial p;
    p.first = chunk;
    p.parts.resize(chunk.count);
    p.have.assign(chunk.count, false);
    p.startMs = monoMs;
    it = partials_.emplace(key, std::move(p)).first;
  }
  Partial& p = it->second;
  p.parts[chunk.index] = chunk.content;
  p.have[chunk.index] = true;
  for (bool h : p.have)
    if (!h) return false;

  out = p.first;
  out.content.clear();
  for (const auto& s : p.parts) out.content += s;
  out.index = 0;
  out.count = 1;
  partials_.erase(it);
  return true;
}

void Reassembler::expire(int64_t monoMs) {
  for (auto it = partials_.begin(); it != partials_.end();) {
    if (monoMs - it->second.startMs > kTimeoutMs)
      it = partials_.erase(it);
    else
      ++it;
  }
}

}  // namespace rc::lora
