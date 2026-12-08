// SPDX-License-Identifier: GPL-3.0-or-later
// The GTK desktop app's board: a desktop with a keyboard and a mouse, no
// panel, lights or sensors. On the CardputerZero the battery and beeps come
// from its HAL's power and audio files; elsewhere (the simulator build) the
// beep is the display's bell and the battery is unknown. Built only into
// monster-cyberspace-gtk (linux/CMakeLists.txt, RC_UI_GTK).
#if defined(RC_UI_GTK)
#include <FS.h>
#include <Preferences.h>
#include <gtk/gtk.h>

#include <chrono>
#include <memory>

#include "hal/board.h"
#include "hal/linux_sim/desktop_mode.h"

#if defined(BOARD_CARDPUTER_ZERO)
#include "hal/cardputer_zero/cp0_internal.h"
#endif

namespace {
const auto started = std::chrono::steady_clock::now();
}  // namespace

#if defined(BOARD_CARDPUTER_ZERO)
namespace cp0 {
uint32_t nowMs() {
  return uint32_t(
      std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started)
          .count());
}
int currentBacklight() { return 255; }
}  // namespace cp0
#endif

namespace board {

void begin() {
  // One Monster at a time, LCD or desktop: they share settings and read marks.
  linuxhal::lockOrExit();
  linuxhal::installMenuEntryForUser();
#if defined(BOARD_CARDPUTER_ZERO)
  cp0::powerBegin();
  cp0::audioBegin();
#endif
}

const char* name() { return "CardputerZero"; }
const char* otaSlug() { return "cardputer-zero"; }

// No panel: GTK draws the window.
int panelWidth() { return 960; }
int panelHeight() { return 540; }
void pushRows(const uint16_t*, int, int) {}
void backlight(bool) {}
void backlightLevel(uint8_t) {}
void displaySleep(bool) {}

bool hasKbLight() { return false; }
uint8_t kbLightDefault() { return 0; }
void kbLight(uint8_t, bool) {}
bool hasNotifyLight() { return false; }
void notifyLight(uint8_t) {}
const char* wakeHint() { return ""; }
bool pollKey(rc::KeyEvent&) { return false; }

#if !defined(BOARD_CARDPUTER_ZERO)
int batteryPercent() { return -1; }
bool externalPower() { return true; }
void beep(int, int) {
  if (GdkDisplay* d = gdk_display_get_default()) gdk_display_beep(d);
}
bool hasVolume() { return false; }
#else
bool hasVolume() { return true; }
#endif
bool hasSound() { return true; }

bool hasTouch() { return false; }
bool readTouch(int16_t&, int16_t&) { return false; }
bool canRotate() { return false; }
void setRotation(uint8_t) {}
bool hasKeyboard() { return true; }
bool hasKeys() { return true; }
bool backspaceIsBack() { return false; }
bool anyInputWakes() { return true; }
bool doubleTapWakes() { return false; }
bool upDownOnly() { return false; }
bool sideNav() { return false; }
void textEntry(bool) {}
bool eink() { return false; }

bool hasGps() { return false; }
void gpsPower(bool) {}
size_t gpsRead(uint8_t*, size_t) { return 0; }
bool rtcRead(int64_t&) { return false; }
bool rtcWrite(int64_t) { return false; }

// Backups go to ~/monster-cyberspace, as the LCD app's (spec 2026-11-16 §8).
bool hasSdSlot() { return true; }
fs::FS* sdMount() {
  static std::unique_ptr<fs::FS> dir;
  const std::string root = compat::dataDir();
  if (!compat::makeDirs(root)) return nullptr;
  if (!dir || dir->root() != root) dir = std::make_unique<fs::FS>(root, "/monster-cyberspace");
  return dir.get();
}
void sdUnmount() {}
const char* backupPlaceName() { return "~/monster-cyberspace"; }

}  // namespace board

#endif  // RC_UI_GTK
