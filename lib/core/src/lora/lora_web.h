// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <ArduinoJson.h>

#include <string>

#include "config/settings_model.h"

namespace rc::lora {

// Applies the web page's LoRa part, {"chatSource":"internet"|"lora",
// "mhz":"925.000"|925,"bwKhz":125,"sf":9,"cr":5,"txDbm":20,"key":"","catchup":10},
// every field optional, to src and l. An empty key keeps the saved one.
// Returns "" or a message for the page; `changed` says whether anything differs.
std::string parseLoraJson(JsonVariantConst j, ChatSourceKind& src, LoraSettings& l, bool& changed);

}  // namespace rc::lora
