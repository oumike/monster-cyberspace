// SPDX-License-Identifier: GPL-3.0-or-later
#include "lora/lora_config.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "util/base64.h"

namespace rc::lora {

bool keyFromB64(const std::string& b64, Key& out) {
  std::string raw;
  const bool ok = !b64.empty() && base64Decode(b64, raw) && raw.size() == out.size();
  if (ok) std::memcpy(out.data(), raw.data(), out.size());
  std::fill(raw.begin(), raw.end(), '\0');
  return ok;
}

bool nearBusyPreset(float mhz) {
  return std::fabs(mhz - kMeshtasticUsMhz) <= kBusyMarginMhz ||
         std::fabs(mhz - kMeshCoreUsMhz) <= kBusyMarginMhz;
}

bool validRadio(const LoraSettings& s, std::string& err) {
  bool bwOk = false;
  for (float bw : {62.5f, 125.0f, 250.0f, 500.0f})
    if (std::fabs(s.bwKhz - bw) < 0.01f) bwOk = true;
  if (!(s.mhz >= 902.0f && s.mhz <= 928.0f))
    err = "LoRa frequency: 902 to 928 MHz";
  else if (!bwOk)
    err = "LoRa bandwidth: 62.5, 125, 250 or 500 kHz";
  else if (s.sf < 7 || s.sf > 12)
    err = "LoRa spreading factor: 7 to 12";
  else if (s.cr < 5 || s.cr > 8)
    err = "LoRa coding rate: 5 to 8 (4/5 to 4/8)";
  else if (s.txDbm < 2 || s.txDbm > 22)
    err = "LoRa TX power: 2 to 22 dBm";
  else if (s.catchup > kMaxCatchup)
    err = "LoRa catch-up: 0 to 50 messages";
  else
    return true;
  return false;
}

bool parseDecimal(std::string_view s, float& out) {
  if (s.empty() || s.size() > 10) return false;
  double whole = 0, frac = 0, scale = 1;
  bool dot = false, digit = false;
  for (char c : s) {
    if (c == '.') {
      if (dot) return false;
      dot = true;
    } else if (c >= '0' && c <= '9') {
      digit = true;
      if (dot) {
        scale /= 10;
        frac += (c - '0') * scale;
      } else {
        whole = whole * 10 + (c - '0');
      }
    } else {
      return false;
    }
  }
  if (!digit) return false;
  out = float(whole + frac);
  return true;
}

}  // namespace rc::lora
