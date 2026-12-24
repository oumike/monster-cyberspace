#pragma once

#include "app/messages.h"
#include "store/settings.h"

namespace rc {

// Where screens send commands. The network build posts them to the net
// worker; the demo build (RC_FAKE_API) applies them to scripted fixtures.
class ChatSource {
 public:
  virtual ~ChatSource() = default;
  virtual void command(const Command&) = 0;
};

// Defined by whichever implementation is linked.
ChatSource& chatSource();
// Starts the source's task. The network source also owns Wi-Fi from here on.
// With Settings::chatSource LoRa on a board with a radio, rooms come from the
// LoRa gateway instead, and the net worker runs Wi-Fi only.
void startChatSource(const Settings&);
// True once startChatSource picked LoRa: rooms only, read-only.
bool loraMode();

}  // namespace rc
