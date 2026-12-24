#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "feature_flags.h"
#include "ui/brightness.h"
#include "ui/led_level.h"
#include "ui/notice_text.h"
#include "ui/grid.h"
#include "ui/kb_light.h"
#include "ui/notify_light.h"
#include "ui/theme.h"
#include "ui/volume.h"
#include "ui/window_fit.h"

namespace rc {

struct WifiNet {
  std::string ssid, password;
};

// Where cIRC comes from: the Internet, or only the owner's LoRa gateway
// (docs/superpowers/specs/2026-12-23-cyberspace-lora-design.md).
enum class ChatSourceKind : uint8_t { Internet = 0, Lora = 1 };

// Boards with a LoRa radio (board::hasLora). txDbm is the radio chip's output.
struct LoraSettings {
  float mhz = 925.0f, bwKhz = 125.0f;
  uint8_t sf = 9, cr = 5;
  int8_t txDbm = 20;
  std::string keyB64;   // the gateway's 32-byte key, base64
  uint8_t catchup = 10;  // messages asked for when a room opens; 0 never
};

struct Settings {
  std::vector<WifiNet> wifi;
  std::string email, refreshToken, tz = "UTC0", pagePassword, apPassword;
  TextSize textSize = TextSize::Compact;
  ChatStyle chatStyle = ChatStyle::Irc;
  UnreadFilter unreadFilter = UnreadFilter::All;  // Mentions: no follows, pokes, bookmarks, new entries
  bool drawerOpen = false, buzzer = true;
  bool usersHidden = false;  // the docked user list in rooms, hidden
  uint8_t volume = kVolumeDefault;  // alert sound, percent (ui/volume.h)
  bool tapVibrate = true, alertVibrate = true;  // boards with a vibration motor
  bool autoUpdate = false;  // install a newer release without asking
  uint32_t screenOnSecs = 30;  // screen timeout (ui/screen_timeout.h); 0 never
  bool screenSaver = true;     // at the timeout: the screensaver, else screen off
  bool spellCheck = true;      // spell suggestions while typing (ui/widgets/spell_strip.h)
  // Boards with a lit keyboard (board::hasKbLight); the saved value falls back
  // to board::kbLightDefault().
  KbLight kbLight = KbLight::Off;
  // Boards with dimmable status LEDs (board::hasLedLevel): one level for all.
  LedLevel ledLevel = LedLevel::Medium;
  // Boards with a power light (board::hasPowerLight): its colour.
  LedColor powerLight = LedColor::Green;
  // Boards with a Wi-Fi light (board::hasWifiLight): its colour while joined,
  // while the setup AP is up with nothing joined, and while looking.
  LedColor wifiJoined = LedColor::Green;
  LedColor wifiSetup = LedColor::Blue;
  LedColor wifiLooking = LedColor::Yellow;
  // The screen's backlight, percent (ui/brightness.h); not on e-paper.
  uint8_t brightness = kBrightnessDefault;
  // Boards with a new-message light (board::hasNotifyLight): its colour for
  // each source (notifyLight is the last room's), and how long it blinks after
  // the last message (ui/notify_light.h); 0 until read.
  LedColor notifyLight = LedColor::Blue;
  LedColor notifyMention = LedColor::Yellow;
  LedColor notifyFeed = LedColor::Green;
  LedColor notifyCmail = LedColor::Magenta;
  uint16_t notifyTimeoutSecs = 15;
  ThemeId theme = ThemeId::Default;
  uint8_t rotation = 0;  // touch boards: see ui/rotation.h
  bool autoRotate = true;  // boards with an accelerometer: follow it (board::hasTilt)
  uint8_t zoom = winfit::kZoomDefault;  // boards drawn into a desktop window (board::canZoom)
  std::string lastRoom = "cyberspace";
  // tz is the POSIX string applied; tzName its IANA name from the zone list,
  // empty for a custom string.
  std::string tzName = "Etc/UTC";
  std::string ntpServer = "pool.ntp.org";  // SNTP server 0; time.google.com is server 1
  // Serve web config on the joined network; the setup AP always serves it.
  // Off by default where it is an opt-in (RC_WEB_OPT_IN).
  bool webConfig = !RC_WEB_OPT_IN;
  ChatSourceKind chatSource = ChatSourceKind::Internet;
  LoraSettings lora;
};

constexpr size_t kMaxWifiNets = 5;

}  // namespace rc
