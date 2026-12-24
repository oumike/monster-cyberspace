// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// LoRa settings checks shared by web config, backups and the radio.

#include <string>
#include <string_view>

#include "config/settings_model.h"
#include "lora/cslora.h"

namespace rc::lora {

constexpr float kMeshtasticUsMhz = 906.875f;  // Meshtastic US LongFast
constexpr float kMeshCoreUsMhz = 910.525f;    // MeshCore US/Canada
constexpr float kBusyMarginMhz = 0.5f;

// Exactly 32 bytes of standard base64.
bool keyFromB64(const std::string& b64, Key& out);
// Within kBusyMarginMhz of a busy mesh preset's frequency.
bool nearBusyPreset(float mhz);
// err names the first bad field: 902-928 MHz, bw 62.5/125/250/500, sf 7-12,
// cr 5-8, tx 2-22 dBm, catch-up 0-50.
bool validRadio(const LoraSettings& s, std::string& err);
// Unsigned decimal ("925.000", "62.5", "125"), up to 10 characters.
bool parseDecimal(std::string_view s, float& out);

}  // namespace rc::lora
