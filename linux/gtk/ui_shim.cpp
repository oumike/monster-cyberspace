// SPDX-License-Identifier: GPL-3.0-or-later
// The rc::ui calls code outside the UI makes (web config, the workers), for
// the GTK app. There is no ui_task here: the GTK main loop is the UI.
#include <algorithm>

#include "app/app_state.h"
#include "app/ui_task.h"
#include "feature_flags.h"
#include "gapp.h"
#include "hal/board.h"
#include "store/locked_feed.h"
#include "store/settings.h"

namespace rc::ui {

void start() {}
bool stopped() { return true; }

void setTextSize(TextSize s) {
  app().cfg.textSize = s;
  settings::saveUiPrefs(app().cfg);
  gapp::restyleAll();
}

void setChatStyle(ChatStyle s) {
  app().cfg.chatStyle = s;
  settings::saveChatStyle(s);
  gapp::restyleAll();
}

void setZoom(uint8_t) {}

// Called by web config on its HTTP thread too: the change to the GTK side
// is only the saved setting and the Feed's filter, both lock-safe.
void setUnreadFilter(UnreadFilter f) {
  app().cfg.unreadFilter = f;
  settings::saveUnreadFilter(f);
#if RC_FEAT_ENTRIES
  lockedFeed().with([f](FeedState& s) {
    s.unreadFilter = f;
    if (f != UnreadFilter::Mentions) return;
    s.socialDropped = true;
    auto& n = s.notices;
    n.erase(std::remove_if(n.begin(), n.end(), [](const FeedNotice& x) { return x.social; }), n.end());
  });
#endif
}

std::u32string textSizeItem() { return U"Text size: " + textSizeLabel(nextTextSize(app().cfg.textSize)); }
void cycleTextSize() { setTextSize(nextTextSize(app().cfg.textSize)); }
void setRotation(uint8_t) {}
void setAutoRotate(bool) {}
void banner(const std::string& text, bool error) { gapp::banner(text, error); }
bool fromTouch() { return false; }
uint32_t inputSeq() { return 0; }
std::string monsterWord() { return ""; }
void showKeyboard() {}
bool typingElsewhere(const char*) { return false; }

// Web config's Send box is for boards that can't type (the X4); a desktop types.
ComposeView composeView() { return ComposeView{}; }
std::string webCompose(ComposeReq) { return "Type it in the app"; }

void previewBrightness(int) {}
void previewLedLevel(int) {}
void redrawAll() { gapp::restyleAll(); }
void notifyLightPreview(LedColor, NotifySource) {}

}  // namespace rc::ui
