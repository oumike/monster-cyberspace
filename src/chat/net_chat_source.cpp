#if !RC_FAKE_API

#include "app/net_worker.h"
#include "app/queues.h"
#include "chat/chat_source.h"
#include "chat/lora_chat_source.h"
#include "hal/board.h"

namespace rc {

namespace {

class NetChatSource : public ChatSource {
 public:
  void command(const Command& c) override {
    if (!postCommand(c)) refuseCommand(c);
  }
};

bool gLora = false;

}  // namespace

ChatSource& chatSource() {
#if RC_HAS_LORA
  if (gLora) return loraChatSource();
#endif
  static NetChatSource s;
  return s;
}

bool loraMode() { return gLora; }

void startChatSource(const Settings& s) {
#if RC_HAS_LORA
  if (s.chatSource == ChatSourceKind::Lora && board::hasLora()) {
    gLora = true;
    networker::start(s, false);
    startLoraChatSource(s);
    return;
  }
#endif
  networker::start(s);
}

}  // namespace rc

#endif
