#pragma once

#include "config/settings_model.h"

// NVS namespace "rcfg". Wi-Fi beyond kMaxWifiNets is dropped on save.
namespace settings {
void load(rc::Settings&);
// Each saver writes only its own keys, so the UI task and the web server
// never overwrite each other's changes.
// The UI's own preferences: text size, theme, orientation, drawer, buzzer,
// volume, keyboard and power lights, brightness, last room.
void saveUiPrefs(const rc::Settings&);
// Web config only. Networks beyond kMaxWifiNets are dropped.
void saveWifi(const std::vector<rc::WifiNet>&);
// The device's Settings and web config. tzName is empty for a custom string.
void saveTz(const std::string& tz, const std::string& tzName);
void saveNtpServer(const std::string& host);
void saveSecurity(const std::string& pagePassword, const std::string& apPassword);
// The device's Settings and web config: install updates without asking.
void saveAutoUpdate(bool on);
// The device's Settings and web config: the screen timeout and what it does.
void saveScreen(uint32_t onSecs, bool saver);
// The device's Settings and web config: the keyboard light.
void saveKbLight(rc::KbLight level);
// The device's Settings and web config: the status LEDs' level, the power
// light's colour and the Wi-Fi light's three colours.
void saveStatusLights(const rc::Settings& s);
// The device's Settings and web config: the screen's brightness, a percent
// from ui/brightness.h.
void saveBrightness(uint8_t pct);
// The alert sound's volume, a percent from ui/volume.h.
void saveVolume(uint8_t pct);
// The device's Settings and web config: the new-message light's colours (the
// last room, mentions, Feed, C-Mail) and how long it blinks
// (board::hasNotifyLight).
void saveNotifyLights(const rc::Settings& s);
void saveNotifyTimeout(uint16_t secs);
// The device's Settings and web config: spell suggestions while typing.
void saveSpellCheck(bool on);
// The device's Settings and web config: IRC lines or chat bubbles.
void saveChatStyle(rc::ChatStyle style);
// The device's Settings and web config: which notifications Unread takes.
void saveUnreadFilter(rc::UnreadFilter f);
// The device's Settings and web config: buzz on a tap and on an alert
// (board::hasHaptic).
void saveVibrate(bool tap, bool alert);
// The device's Settings and web config: serve web config on the joined network.
void saveWebConfig(bool on);
// Web config and the device's Settings (board::hasLora): Internet or LoRa.
// The caller restarts.
void saveChatSource(rc::ChatSourceKind src);
// Web config: the radio, the gateway's key and the catch-up amount.
void saveLora(const rc::LoraSettings& l);
void saveToken(const std::string& refreshToken);
void clearToken();
// Saves the email and refresh token after a login.
void saveAccount(const std::string& email, const std::string& refreshToken);
// Restore path: writes every field from s. An empty refreshToken clears the
// saved token instead of writing one.
void saveAll(const rc::Settings& s);
// Rooms' read marks (chat/room_read encodeReadMarks), in their own NVS
// namespace "rcread" so a mark doesn't rewrite the settings.
std::string loadReadMarks();
void saveReadMarks(const std::string& text);
// Erases every saved setting. The caller restarts; with no Wi-Fi saved the
// device then comes up in setup mode.
void factoryReset();
}  // namespace settings
