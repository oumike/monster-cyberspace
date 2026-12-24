#include "store/settings.h"

#include <Preferences.h>

#include "feature_flags.h"
#include "hal/board.h"
#include "lora/lora_config.h"
#include "tz/zones.h"
#include "ui/rotation.h"
#include "ui/screen_timeout.h"

namespace {

constexpr const char* kNs = "rcfg";
constexpr const char* kReadNs = "rcread";

std::string getStr(Preferences& p, const char* key, const std::string& def) {
  if (!p.isKey(key)) return def;
  return p.getString(key, def.c_str()).c_str();
}

// Left by the automatic time zone, which is gone; erased on the first load.
constexpr const char* kStaleKeys[] = {"tzmode", "tzaname", "tzaposix"};

// Keys must be at most 15 characters.
void ssidKey(char* buf, size_t n, size_t i) { snprintf(buf, n, "ws%u", unsigned(i)); }
void passKey(char* buf, size_t n, size_t i) { snprintf(buf, n, "wp%u", unsigned(i)); }

}  // namespace

namespace settings {

void load(rc::Settings& s) {
  s = rc::Settings{};
  Preferences p;
  if (!p.begin(kNs, true)) return;  // nothing saved yet
  size_t n = p.getUChar("wn", 0);
  if (n > rc::kMaxWifiNets) n = rc::kMaxWifiNets;
  char k[8];
  for (size_t i = 0; i < n; ++i) {
    rc::WifiNet w;
    ssidKey(k, sizeof k, i);
    w.ssid = getStr(p, k, "");
    passKey(k, sizeof k, i);
    w.password = getStr(p, k, "");
    if (!w.ssid.empty()) s.wifi.push_back(std::move(w));
  }
  s.email = getStr(p, "email", "");
  s.refreshToken = getStr(p, "rtok", "");
  s.tz = getStr(p, "tz", s.tz);
  if (p.isKey("tzname")) {
    s.tzName = getStr(p, "tzname", "");
  } else {  // saved before zone names: name it from the list when it matches
    const rc::Zone* z = rc::findZoneByPosix(s.tz);
    s.tzName = z ? z->iana : "";
  }
  s.ntpServer = getStr(p, "ntp", s.ntpServer);
  s.pagePassword = getStr(p, "pagepw", "");
  s.apPassword = getStr(p, "appw", "");
  s.textSize = rc::textSizeFromIndex(p.getUChar("tsize", 1));
  // A board with one text size keeps it whatever was saved or restored.
  if (rc::TextSize only; board::fixedTextSize(only)) s.textSize = only;
  if (s.textSize == rc::TextSize::Large && !board::hasLargeText()) s.textSize = rc::TextSize::Comfortable;
  s.drawerOpen = p.getBool("drawer", false);
  s.usersHidden = p.getBool("usershide", false);
  s.buzzer = p.getBool("buzz", true);
  s.volume = rc::snapVolume(p.getUChar("vol", rc::kVolumeDefault));
  s.autoUpdate = p.getBool("otaauto", false);
  s.screenOnSecs = p.getUInt("scrsecs", 30);
  if (!rc::validScreenTimeout(s.screenOnSecs)) s.screenOnSecs = 30;
  s.screenSaver = p.getBool("scrsaver", true);
  s.spellCheck = p.getBool("spell", true);
  s.chatStyle = rc::chatStyleFromIndex(p.getUChar("cstyle", 0));
  s.unreadFilter = rc::unreadFilterFromIndex(p.getUChar("unrflt", 0));
  s.tapVibrate = p.getBool("tapVib", true);
  s.alertVibrate = p.getBool("alertVib", true);
  s.kbLight = rc::kbLightFromIndex(p.getUChar("kblight", board::kbLightDefault()),
                                   rc::kbLightFromIndex(board::kbLightDefault()));
  {
    const rc::Settings d;
    auto colour = [&p](const char* key, rc::LedColor def) {
      return rc::ledColorFromIndex(p.getUChar(key, uint8_t(def)), def);
    };
    s.ledLevel = rc::ledLevelFromIndex(p.getUChar("ledlevel", uint8_t(d.ledLevel)), d.ledLevel);
    s.powerLight = colour("pwrcolor", d.powerLight);
    s.wifiJoined = colour("wifijoin", d.wifiJoined);
    s.wifiSetup = colour("wifiap", d.wifiSetup);
    s.wifiLooking = colour("wifilook", d.wifiLooking);
    s.notifyMention = colour("ledmention", d.notifyMention);
    s.notifyFeed = colour("ledfeed", d.notifyFeed);
    s.notifyCmail = colour("ledcmail", d.notifyCmail);
  }
  s.brightness = rc::snapBrightness(p.getUChar("bright", rc::kBrightnessDefault));
  s.notifyLight = rc::ledColorFromIndex(p.getUChar("ledcolor", uint8_t(rc::LedColor::Blue)),
                                       rc::LedColor::Blue);
  s.notifyTimeoutSecs = rc::snapNotifyTimeout(p.getUShort("ledtime", 15));
  s.theme = rc::themeFromIndex(p.getUChar("theme", 0));
  s.rotation = rc::rotationFromIndex(p.getUChar("rot", board::defaultRotation()));
  s.autoRotate = p.getBool("autorot", true);
  s.zoom = rc::winfit::zoomSetting(p.getUChar("zoom", rc::winfit::kZoomDefault));
  s.lastRoom = getStr(p, "room", s.lastRoom);
  s.webConfig = p.getBool("webcfg", !RC_WEB_OPT_IN);
  s.chatSource = p.getUChar("chatsrc", 0) == 1 ? rc::ChatSourceKind::Lora : rc::ChatSourceKind::Internet;
  // Frequency in kHz and bandwidth in tenths of a kHz: the Linux shim has no floats.
  s.lora.mhz = p.getUInt("lkhz", uint32_t(s.lora.mhz * 1000 + 0.5f)) / 1000.0f;
  s.lora.bwKhz = p.getUInt("lbw10", uint32_t(s.lora.bwKhz * 10 + 0.5f)) / 10.0f;
  s.lora.sf = p.getUChar("lsf", s.lora.sf);
  s.lora.cr = p.getUChar("lcr", s.lora.cr);
  s.lora.txDbm = int8_t(p.getUChar("ltx", uint8_t(s.lora.txDbm)));
  s.lora.keyB64 = getStr(p, "lkey", "");
  s.lora.catchup = p.getUChar("lcatch", s.lora.catchup);
  if (std::string err; !rc::lora::validRadio(s.lora, err)) {
    std::string key = s.lora.keyB64;
    s.lora = rc::LoraSettings{};
    s.lora.keyB64 = key;
  }
  p.end();
}

void saveUiPrefs(const rc::Settings& s) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUChar("tsize", static_cast<uint8_t>(s.textSize));
  p.putBool("drawer", s.drawerOpen);
  p.putBool("usershide", s.usersHidden);
  p.putBool("buzz", s.buzzer);
  p.putUChar("vol", s.volume);
  p.putUChar("theme", static_cast<uint8_t>(s.theme));
  p.putUChar("rot", s.rotation);
  p.putBool("autorot", s.autoRotate);
  p.putUChar("zoom", s.zoom);
  p.putUChar("kblight", static_cast<uint8_t>(s.kbLight));
  p.putUChar("ledlevel", static_cast<uint8_t>(s.ledLevel));
  p.putUChar("pwrcolor", static_cast<uint8_t>(s.powerLight));
  p.putUChar("wifijoin", static_cast<uint8_t>(s.wifiJoined));
  p.putUChar("wifiap", static_cast<uint8_t>(s.wifiSetup));
  p.putUChar("wifilook", static_cast<uint8_t>(s.wifiLooking));
  p.putUChar("bright", s.brightness);
  p.putString("room", s.lastRoom.c_str());
  p.end();
}

void saveWifi(const std::vector<rc::WifiNet>& nets) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  size_t n = nets.size() < rc::kMaxWifiNets ? nets.size() : rc::kMaxWifiNets;
  char k[8];
  for (size_t i = 0; i < rc::kMaxWifiNets; ++i) {
    ssidKey(k, sizeof k, i);
    if (i < n) p.putString(k, nets[i].ssid.c_str()); else if (p.isKey(k)) p.remove(k);
    passKey(k, sizeof k, i);
    if (i < n) p.putString(k, nets[i].password.c_str()); else if (p.isKey(k)) p.remove(k);
  }
  p.putUChar("wn", uint8_t(n));
  p.end();
}

void saveTz(const std::string& tz, const std::string& tzName) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putString("tz", tz.c_str());
  p.putString("tzname", tzName.c_str());
  // Left over from the automatic zone; unread, cleared on the next zone save.
  for (const char* k : kStaleKeys)
    if (p.isKey(k)) p.remove(k);
  p.end();
}

void saveNtpServer(const std::string& host) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putString("ntp", host.c_str());
  p.end();
}

void saveSecurity(const std::string& pagePassword, const std::string& apPassword) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putString("pagepw", pagePassword.c_str());
  p.putString("appw", apPassword.c_str());
  p.end();
}

void saveAutoUpdate(bool on) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putBool("otaauto", on);
  p.end();
}

void saveScreen(uint32_t onSecs, bool saver) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUInt("scrsecs", onSecs);
  p.putBool("scrsaver", saver);
  p.end();
}

void saveVolume(uint8_t pct) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUChar("vol", pct);
  p.end();
}

void saveBrightness(uint8_t pct) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUChar("bright", pct);
  p.end();
}

void saveStatusLights(const rc::Settings& s) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUChar("ledlevel", static_cast<uint8_t>(s.ledLevel));
  p.putUChar("pwrcolor", static_cast<uint8_t>(s.powerLight));
  p.putUChar("wifijoin", static_cast<uint8_t>(s.wifiJoined));
  p.putUChar("wifiap", static_cast<uint8_t>(s.wifiSetup));
  p.putUChar("wifilook", static_cast<uint8_t>(s.wifiLooking));
  p.end();
}

void saveKbLight(rc::KbLight level) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUChar("kblight", static_cast<uint8_t>(level));
  p.end();
}

void saveNotifyLights(const rc::Settings& s) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUChar("ledcolor", static_cast<uint8_t>(s.notifyLight));
  p.putUChar("ledmention", static_cast<uint8_t>(s.notifyMention));
  p.putUChar("ledfeed", static_cast<uint8_t>(s.notifyFeed));
  p.putUChar("ledcmail", static_cast<uint8_t>(s.notifyCmail));
  p.end();
}

void saveNotifyTimeout(uint16_t secs) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUShort("ledtime", secs);
  p.end();
}

void saveChatStyle(rc::ChatStyle style) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUChar("cstyle", static_cast<uint8_t>(style));
  p.end();
}

void saveUnreadFilter(rc::UnreadFilter f) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUChar("unrflt", static_cast<uint8_t>(f));
  p.end();
}

void saveSpellCheck(bool on) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putBool("spell", on);
  p.end();
}

void saveVibrate(bool tap, bool alert) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putBool("tapVib", tap);
  p.putBool("alertVib", alert);
  p.end();
}

void saveWebConfig(bool on) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putBool("webcfg", on);
  p.end();
}

void saveToken(const std::string& refreshToken) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putString("rtok", refreshToken.c_str());
  p.end();
}

void saveChatSource(rc::ChatSourceKind src) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUChar("chatsrc", static_cast<uint8_t>(src));
  p.end();
}

void saveLora(const rc::LoraSettings& l) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUInt("lkhz", uint32_t(l.mhz * 1000 + 0.5f));
  p.putUInt("lbw10", uint32_t(l.bwKhz * 10 + 0.5f));
  p.putUChar("lsf", l.sf);
  p.putUChar("lcr", l.cr);
  p.putUChar("ltx", uint8_t(l.txDbm));
  p.putString("lkey", l.keyB64.c_str());
  p.putUChar("lcatch", l.catchup);
  p.end();
}

void saveAccount(const std::string& email, const std::string& refreshToken) {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putString("email", email.c_str());
  p.putString("rtok", refreshToken.c_str());
  p.end();
}

void clearToken() {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.remove("rtok");
  p.end();
}

void saveAll(const rc::Settings& s) {
  saveWifi(s.wifi);
  saveTz(s.tz, s.tzName);
  saveNtpServer(s.ntpServer);
  saveSecurity(s.pagePassword, s.apPassword);
  saveUiPrefs(s);
  if (RC_FEAT_OTA) saveAutoUpdate(s.autoUpdate);
  saveScreen(s.screenOnSecs, s.screenSaver);
  if (RC_FEAT_SPELL) saveSpellCheck(s.spellCheck);
  saveChatStyle(s.chatStyle);
  saveUnreadFilter(s.unreadFilter);
  saveVibrate(s.tapVibrate, s.alertVibrate);
  saveNotifyLights(s);
  saveNotifyTimeout(s.notifyTimeoutSecs);
  saveWebConfig(s.webConfig);
  saveChatSource(s.chatSource);
  saveLora(s.lora);
  saveAccount(s.email, s.refreshToken);
  if (s.refreshToken.empty()) clearToken();
}

std::string loadReadMarks() {
  Preferences p;
  if (!p.begin(kReadNs, true)) return "";
  std::string text = getStr(p, "rooms", "");
  p.end();
  return text;
}

void saveReadMarks(const std::string& text) {
  Preferences p;
  if (!p.begin(kReadNs, false)) return;
  p.putString("rooms", text.c_str());
  p.end();
}

void factoryReset() {
  Preferences p;
  if (p.begin(kReadNs, false)) {
    p.clear();
    p.end();
  }
  if (!p.begin(kNs, false)) return;
  p.clear();
  p.end();
}

}  // namespace settings
