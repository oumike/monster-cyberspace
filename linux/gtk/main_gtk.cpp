// SPDX-License-Identifier: GPL-3.0-or-later
// monster-cyberspace-gtk's entry point: the same setup as linux/replace/main.cpp
// (settings, clock, the network workers, web config), then GTK's main loop
// in place of the LVGL UI task.
#include <Arduino.h>
#include <gtk/gtk.h>
#include <unistd.h>

#include <csignal>
#include <cstdio>

#include "app/app_state.h"
#include "app/time_service.h"
#include "chat/chat_source.h"
#include "core_version.h"
#include "feature_flags.h"
#include "gapp.h"
#include "hal/board.h"
#include "store/backup_store.h"
#include "store/locked_feed.h"
#if RC_FEAT_MASCOT
#include "store/mascot_store.h"
#endif
#include "store/settings.h"

using namespace rc;

namespace {
void onSignal(int) { requestQuit(); }
}  // namespace

int main(int argc, char** argv) {
  gtk_init(&argc, &argv);
  g_set_prgname("monster-cyberspace");
  std::signal(SIGINT, onSignal);
  std::signal(SIGTERM, onSignal);
  Serial.begin(115200);
  Serial.printf("[boot] Monster for Cyberspace %s (GTK) on %s\n", RC_VERSION, board::name());
  board::begin();
  backupstore::begin();
  settings::load(app().cfg);
#if RC_FEAT_ENTRIES
  lockedFeed().with([](FeedState& s) { s.unreadFilter = app().cfg.unreadFilter; });
#endif
  board::setVolume(app().cfg.volume);
#if RC_FEAT_MASCOT
  mascotstore::load(app().mascot);
#endif
  timesvc::start(app().cfg);
  startChatSource(app().cfg);

  gapp::startFrame();
  gtk_main();
  requestQuit();
  Serial.println("[boot] quit");
  std::fflush(stdout);
  // The workers may be blocked in a request: end without waiting for them.
  _exit(0);
}
