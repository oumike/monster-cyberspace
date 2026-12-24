// SPDX-License-Identifier: GPL-3.0-or-later
#include "lora/lora_web.h"

#include <algorithm>

#include "lora/lora_config.h"

namespace rc::lora {

namespace {

// A number or its text; anything else becomes -1, which validRadio rejects.
float decimal(JsonVariantConst v, float cur) {
  if (v.isNull()) return cur;
  float f = -1.0f;
  if (v.is<const char*>()) {
    if (!parseDecimal(v.as<const char*>(), f)) f = -1.0f;
  } else if (v.is<float>() && !v.is<bool>()) {
    f = v.as<float>();
  }
  return f;
}

// An integer in [lo, hi]; anything else becomes `bad`, which validRadio rejects.
template <typename T>
T integer(JsonVariantConst v, T cur, long lo, long hi, T bad) {
  if (v.isNull()) return cur;
  if (!v.is<long>() || v.is<bool>()) return bad;
  const long n = v.as<long>();
  return n < lo || n > hi ? bad : T(n);
}

}  // namespace

std::string parseLoraJson(JsonVariantConst j, ChatSourceKind& src, LoraSettings& l, bool& changed) {
  changed = false;
  ChatSourceKind s = src;
  if (!j["chatSource"].isNull()) {
    const std::string v = j["chatSource"] | "";
    if (v == "internet")
      s = ChatSourceKind::Internet;
    else if (v == "lora")
      s = ChatSourceKind::Lora;
    else
      return "Chat source: internet or lora";
  }
  LoraSettings n = l;
  n.mhz = decimal(j["mhz"], l.mhz);
  n.bwKhz = decimal(j["bwKhz"], l.bwKhz);
  n.sf = integer<uint8_t>(j["sf"], l.sf, 7, 12, 0);
  n.cr = integer<uint8_t>(j["cr"], l.cr, 5, 8, 0);
  n.txDbm = integer<int8_t>(j["txDbm"], l.txDbm, 2, 22, 0);
  n.catchup = integer<uint8_t>(j["catchup"], l.catchup, 0, kMaxCatchup, 255);
  std::string err;
  if (!validRadio(n, err)) return err;
  std::string key = j["key"] | "";
  if (!key.empty()) {
    Key k;
    const bool ok = keyFromB64(key, k);
    k.fill(0);
    if (!ok) {
      std::fill(key.begin(), key.end(), '\0');
      return "LoRa key: 32 bytes in base64, or empty";
    }
    n.keyB64.swap(key);
    std::fill(key.begin(), key.end(), '\0');  // now the old key
  }
  changed = s != src || n.mhz != l.mhz || n.bwKhz != l.bwKhz || n.sf != l.sf || n.cr != l.cr ||
            n.txDbm != l.txDbm || n.catchup != l.catchup || n.keyB64 != l.keyB64;
  src = s;
  l = n;
  return "";
}

}  // namespace rc::lora
