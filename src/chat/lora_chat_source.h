// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "chat/chat_source.h"

#if RC_HAS_LORA && !RC_FAKE_API

namespace rc {

// cIRC rooms from the owner's LoRa gateway (spec §7): read-only, no
// Cyberspace account. Wi-Fi commands go on to the net worker, which runs
// Wi-Fi only (networker::start(s, false)).
ChatSource& loraChatSource();
void startLoraChatSource(const Settings& s);

}  // namespace rc

#endif
