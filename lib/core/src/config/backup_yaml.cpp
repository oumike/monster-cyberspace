#include "config/backup_yaml.h"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <set>
#include <vector>

#include "feature_flags.h"
#include "config/yaml_scalar.h"
#include "lora/lora_config.h"
#include "tz/zones.h"
#include "ui/rotation.h"
#include "ui/screen_timeout.h"
#include "ui/brightness.h"
#include "ui/kb_light.h"
#include "ui/notify_light.h"
#include "ui/theme.h"
#include "web/web_util.h"

namespace rc {

namespace {
constexpr const char* kFormat = "monster-cyberspace-backup";
// Written under the project's earlier names; still read.
constexpr const char* kOldFormat = "platy-cyberspace-backup";
constexpr const char* kOlderFormat = "rhino-cyberspace-backup";
constexpr int kVersion = 1;
constexpr int64_t kMinClock = 1700000000;

std::string created(int64_t epochSec) {
  if (epochSec < kMinClock) return "";
  time_t t = static_cast<time_t>(epochSec);
  struct tm tm;
  gmtime_r(&t, &tm);
  char b[24];
  strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%SZ", &tm);
  return b;
}

const char* boolStr(bool b) { return b ? "true" : "false"; }

struct Line {
  int no;
  size_t indent;
  bool tab;  // a tab in the indent
  std::string_view text;
};

struct Str {
  bool has = false;
  int line = 0;
  std::string v;
  ScalarKind kind = ScalarKind::Plain;
};
struct Bool {
  bool has = false;
  bool v = false;
};

struct Item {
  int dashLine = 0;
  Str ssid, password;
};

struct Staged {
  Str format, version, timezone, tzName, ntpServer, pagePassword, apPassword, textSize, chatStyle, unreadFilter, theme,
      rotation, zoom, lastRoom, email, refreshToken, screenOnSecs, kbLight,
      notifyLight, notifyMention, notifyFeed, notifyCmail, notifyTimeout, volume, brightness, powerLight, wifiJoined, wifiSetup, wifiLooking, ledLevel;
  Bool drawerOpen, usersHidden, buzzer, autoRotate, tapVibrate, alertVibrate, autoUpdate, screenSaver, spellCheck, webConfig;
  Str chatSource, loraMhz, loraBw, loraSf, loraCr, loraTx, loraKey, loraCatchup;
  bool hasWifi = false;
  std::vector<Item> wifi;
};

std::string at(int line, const std::string& msg) { return "line " + std::to_string(line) + ": " + msg; }

bool printable(std::string_view s) {
  for (char c : s)
    if (c < 0x20 || c > 0x7E) return false;
  return true;
}

bool splitKey(std::string_view text, std::string_view& key, std::string_view& rest) {
  size_t c = text.find(':');
  if (c == std::string_view::npos || c == 0) return false;
  if (c + 1 < text.size() && text[c + 1] != ' ') return false;
  if (text[0] == '-' && (text.size() == 1 || text[1] == ' ')) return false;
  key = text.substr(0, c);
  while (!key.empty() && key.back() == ' ') key.remove_suffix(1);
  if (key.empty()) return false;
  rest = text.substr(c + 1);
  return true;
}

// The value after "key:". Empty or comment-only gives "" with empty = true.
bool readValue(std::string_view rest, int line, Str& out, bool& empty, std::string& err) {
  size_t i = 0;
  while (i < rest.size() && rest[i] == ' ') i++;
  rest.remove_prefix(i);
  out.has = true;
  out.line = line;
  empty = rest.empty() || rest[0] == '#';
  if (empty) {
    out.v.clear();
    out.kind = ScalarKind::Plain;
    return true;
  }
  std::string e;
  if (!yamlScalar(rest, out.v, out.kind, e)) {
    err = at(line, e);
    return false;
  }
  if (out.v.find('\0') != std::string::npos) {
    err = at(line, "value contains a NUL");
    return false;
  }
  return true;
}

bool readBool(std::string_view rest, int line, Bool& out, std::string& err) {
  Str s;
  bool empty;
  if (!readValue(rest, line, s, empty, err)) return false;
  if (empty || s.kind != ScalarKind::Plain || (s.v != "true" && s.v != "false")) {
    err = at(line, "expected true or false");
    return false;
  }
  out.has = true;
  out.v = s.v == "true";
  return true;
}

bool parseWifi(const std::vector<Line>& ls, size_t from, size_t to, std::vector<Item>& items,
               std::string& err) {
  size_t itemIndent = 0;
  for (size_t k = from; k < to; k++) {
    const Line& l = ls[k];
    if (l.tab) {
      err = at(l.no, "bad indent");
      return false;
    }
    std::string_view t = l.text;
    bool dash = t[0] == '-' && (t.size() == 1 || t[1] == ' ');
    if (dash) {
      if (items.empty()) {
        itemIndent = l.indent;
      } else if (l.indent != itemIndent) {
        err = at(l.no, "bad indent");
        return false;
      }
      if (t.size() < 3 || t[2] == ' ') {
        err = at(l.no, t.size() < 3 ? "expected \"key: value\"" : "bad indent");
        return false;
      }
      t.remove_prefix(2);
      items.emplace_back();
      items.back().dashLine = l.no;
    } else if (items.empty() || l.indent != itemIndent + 2) {
      err = at(l.no, "bad indent");
      return false;
    }
    std::string_view key, rest;
    if (!splitKey(t, key, rest)) {
      err = at(l.no, "expected \"key: value\"");
      return false;
    }
    Item& it = items.back();
    Str* dst = key == "ssid" ? &it.ssid : key == "password" ? &it.password : nullptr;
    Str ignored;
    if (!dst) dst = &ignored;
    if (dst != &ignored && dst->has) {
      err = at(l.no, "duplicate key \"" + std::string(key) + "\"");
      return false;
    }
    bool empty;
    if (!readValue(rest, l.no, *dst, empty, err)) return false;
  }
  return true;
}

bool parseAccount(const std::vector<Line>& ls, size_t from, size_t to, Staged& st,
                  std::string& err) {
  std::set<std::string> seen;
  size_t indent = ls[from].indent;
  for (size_t k = from; k < to; k++) {
    const Line& l = ls[k];
    if (l.tab || l.indent != indent) {
      err = at(l.no, "bad indent");
      return false;
    }
    std::string_view key, rest;
    if (!splitKey(l.text, key, rest)) {
      err = at(l.no, "expected \"key: value\"");
      return false;
    }
    if (!seen.insert(std::string(key)).second) {
      err = at(l.no, "duplicate key \"" + std::string(key) + "\"");
      return false;
    }
    Str ignored;
    Str* dst = key == "email" ? &st.email : key == "refreshToken" ? &st.refreshToken : &ignored;
    bool empty;
    if (!readValue(rest, l.no, *dst, empty, err)) return false;
  }
  return true;
}

bool parseLora(const std::vector<Line>& ls, size_t from, size_t to, Staged& st, std::string& err) {
  std::set<std::string> seen;
  size_t indent = ls[from].indent;
  for (size_t k = from; k < to; k++) {
    const Line& l = ls[k];
    if (l.tab || l.indent != indent) {
      err = at(l.no, "bad indent");
      return false;
    }
    std::string_view key, rest;
    if (!splitKey(l.text, key, rest)) {
      err = at(l.no, "expected \"key: value\"");
      return false;
    }
    if (!seen.insert(std::string(key)).second) {
      err = at(l.no, "duplicate key \"" + std::string(key) + "\"");
      return false;
    }
    Str ignored;
    Str* dst = key == "mhz"       ? &st.loraMhz
               : key == "bwKhz"   ? &st.loraBw
               : key == "sf"      ? &st.loraSf
               : key == "cr"      ? &st.loraCr
               : key == "txDbm"   ? &st.loraTx
               : key == "key"     ? &st.loraKey
               : key == "catchup" ? &st.loraCatchup
                                  : &ignored;
    bool empty;
    if (!readValue(rest, l.no, *dst, empty, err)) return false;
  }
  return true;
}

bool parse(std::string_view yaml, Staged& st, std::string& err) {
  if (yaml.size() >= 3 && yaml.substr(0, 3) == "\xEF\xBB\xBF") yaml.remove_prefix(3);
  std::vector<Line> ls;
  int no = 0;
  while (!yaml.empty()) {
    size_t nl = yaml.find('\n');
    std::string_view raw = yaml.substr(0, nl);
    yaml = nl == std::string_view::npos ? std::string_view{} : yaml.substr(nl + 1);
    no++;
    if (!raw.empty() && raw.back() == '\r') raw.remove_suffix(1);
    Line l{no, 0, false, {}};
    while (l.indent < raw.size() && (raw[l.indent] == ' ' || raw[l.indent] == '\t')) {
      if (raw[l.indent] == '\t') l.tab = true;
      l.indent++;
    }
    l.text = raw.substr(l.indent);
    if (l.text.empty() || l.text[0] == '#') continue;
    ls.push_back(l);
  }

  std::set<std::string> seen;
  for (size_t i = 0; i < ls.size();) {
    const Line& l = ls[i];
    if (l.tab || l.indent > 0) {
      err = at(l.no, "bad indent");
      return false;
    }
    std::string_view key, rest;
    if (!splitKey(l.text, key, rest)) {
      err = at(l.no, "expected \"key: value\"");
      return false;
    }
    if (!seen.insert(std::string(key)).second) {
      err = at(l.no, "duplicate key \"" + std::string(key) + "\"");
      return false;
    }
    size_t b = i + 1, e = b;
    while (e < ls.size() && (ls[e].indent > 0 || ls[e].tab)) e++;
    i = e;

    Str* s = key == "format"         ? &st.format
             : key == "version"      ? &st.version
             : key == "timezone"     ? &st.timezone
             : key == "tzName"       ? &st.tzName
             : key == "ntpServer"    ? &st.ntpServer
             : key == "pagePassword" ? &st.pagePassword
             : key == "apPassword"   ? &st.apPassword
             : key == "textSize"     ? &st.textSize
             : key == "chatStyle"    ? &st.chatStyle
             : key == "unreadFilter" ? &st.unreadFilter
             : key == "theme"        ? &st.theme
             : key == "rotation"     ? &st.rotation
             : key == "zoom"         ? &st.zoom
             : key == "screenOnSecs" ? &st.screenOnSecs
             : key == "kbLight"      ? &st.kbLight
             : key == "notifyLight"  ? &st.notifyLight
             : key == "notifyMention" ? &st.notifyMention
             : key == "notifyFeed"   ? &st.notifyFeed
             : key == "notifyCmail"  ? &st.notifyCmail
             : key == "notifyTimeout" ? &st.notifyTimeout
             : key == "lastRoom"     ? &st.lastRoom
             : key == "volume"       ? &st.volume
             : key == "brightness"   ? &st.brightness
             : key == "powerLight"   ? &st.powerLight
             : key == "wifiJoined"   ? &st.wifiJoined
             : key == "wifiSetup"    ? &st.wifiSetup
             : key == "wifiLooking"  ? &st.wifiLooking
             : key == "ledLevel"     ? &st.ledLevel
             : key == "chatSource"   ? &st.chatSource
                                     : nullptr;
    Str ignored;
    bool isBool = key == "drawerOpen" || key == "usersHidden" || key == "buzzer" || key == "tapVibrate" ||
                  key == "autoRotate" || key == "alertVibrate" || key == "autoUpdate" ||
                  key == "screenSaver" || key == "spellCheck" || key == "webConfig";
    bool known = s || isBool;
    if (key == "board" || key == "firmware" || key == "created") {
      s = &ignored;
      known = true;
    }
    if (known) {
      if (e > b) {
        err = at(ls[b].no, "bad indent");
        return false;
      }
      if (isBool) {
        Bool& dst = key == "buzzer"         ? st.buzzer
                    : key == "autoRotate"   ? st.autoRotate
                    : key == "tapVibrate"   ? st.tapVibrate
                    : key == "alertVibrate" ? st.alertVibrate
                    : key == "autoUpdate"   ? st.autoUpdate
                    : key == "screenSaver"  ? st.screenSaver
                    : key == "spellCheck"   ? st.spellCheck
                    : key == "webConfig"    ? st.webConfig
                    : key == "usersHidden"  ? st.usersHidden
                                            : st.drawerOpen;
        if (!readBool(rest, l.no, dst, err)) return false;
      } else {
        bool empty;
        if (!readValue(rest, l.no, *s, empty, err)) return false;
      }
    } else if (key == "wifi") {
      Str v;
      bool empty;
      if (!readValue(rest, l.no, v, empty, err)) return false;
      if (empty) {
        if (e > b) {
          st.hasWifi = true;
          if (!parseWifi(ls, b, e, st.wifi, err)) return false;
        }
      } else if (v.kind == ScalarKind::Plain && v.v == "[]" && e == b) {
        st.hasWifi = true;
      } else {
        err = at(l.no, e > b && v.v == "[]" ? "bad indent" : "expected \"key: value\"");
        return false;
      }
    } else if (key == "account") {
      Str v;
      bool empty;
      if (!readValue(rest, l.no, v, empty, err)) return false;
      if (!empty) {
        err = at(l.no, "expected \"key: value\"");
        return false;
      }
      if (e > b && !parseAccount(ls, b, e, st, err)) return false;
    } else if (key == "lora") {
      Str v;
      bool empty;
      if (!readValue(rest, l.no, v, empty, err)) return false;
      if (!empty) {
        err = at(l.no, "expected \"key: value\"");
        return false;
      }
      if (e > b && !parseLora(ls, b, e, st, err)) return false;
    }
  }
  return true;
}

bool positiveInt(const Str& s, int& out) {
  if (!s.has || s.kind != ScalarKind::Plain || s.v.empty() || s.v.size() > 6) return false;
  int n = 0;
  for (char c : s.v) {
    if (c < '0' || c > '9') return false;
    n = n * 10 + (c - '0');
  }
  out = n;
  return n > 0;
}

// A plain integer, optionally negative.
bool plainInt(const Str& s, int& out) {
  if (s.kind != ScalarKind::Plain || s.v.empty() || s.v.size() > 6) return false;
  size_t i = s.v[0] == '-' ? 1 : 0;
  if (i == s.v.size()) return false;
  int n = 0;
  for (; i < s.v.size(); ++i) {
    if (s.v[i] < '0' || s.v[i] > '9') return false;
    n = n * 10 + (s.v[i] - '0');
  }
  out = s.v[0] == '-' ? -n : n;
  return true;
}
}  // namespace

std::string backupToYaml(const Settings& s, const BackupMeta& m) {
  std::string o =
      "# Monster for Cyberspace settings backup.\n"
      "# Contains Wi-Fi and device passwords and a Cyberspace sign-in token.\n"
      "# Anyone with this file can use your account: keep it private.\n";
  o += std::string("format: ") + kFormat + "\n";
  o += "version: " + std::to_string(kVersion) + "\n";
  o += "board: " + yamlQuote(m.board) + "\n";
  o += "firmware: " + yamlQuote(m.firmware) + "\n";
  o += "created: " + yamlQuote(created(m.epochSec)) + "\n";
  if (s.wifi.empty()) {
    o += "wifi: []\n";
  } else {
    o += "wifi:\n";
    for (const WifiNet& n : s.wifi) {
      o += "  - ssid: " + yamlQuote(n.ssid) + "\n";
      o += "    password: " + yamlQuote(n.password) + "\n";
    }
  }
  o += "timezone: " + yamlQuote(s.tz) + "\n";
  o += "tzName: " + yamlQuote(s.tzName) + "\n";
  o += "ntpServer: " + yamlQuote(s.ntpServer) + "\n";
  o += "pagePassword: " + yamlQuote(s.pagePassword) + "\n";
  o += "apPassword: " + yamlQuote(s.apPassword) + "\n";
  o += std::string("textSize: ") + textSizeKey(s.textSize) + "\n";
  o += std::string("chatStyle: ") + chatStyleKey(s.chatStyle) + "  # irc | bubbles\n";
  o += std::string("unreadFilter: ") + unreadFilterKey(s.unreadFilter) + "  # all | mentions\n";
  o += std::string("theme: ") + themeKey(s.theme) +
       "  # default | bw | wb | dark | light | lcd | c64 | vt320 | matrix | poetry | brutalist | grid |"
       " crypt | bubblegum | top8 | bubblegumdark | top8dark | sepiadark | c64dark\n";
  o += "rotation: " + std::to_string(s.rotation) +
       "  # 0 landscape, 1 portrait, 2 landscape 180, 3 portrait 180\n";
  o += std::string("autoRotate: ") + boolStr(s.autoRotate) + "  # follow the accelerometer, where there is one\n";
  o += "zoom: " + std::to_string(s.zoom) + "  # 0 (auto) | 1 | 2 | 3: desktop window\n";
  o += std::string("drawerOpen: ") + boolStr(s.drawerOpen) + "\n";
  o += std::string("usersHidden: ") + boolStr(s.usersHidden) + "  # the docked user list in rooms\n";
  o += std::string("buzzer: ") + boolStr(s.buzzer) + "\n";
  o += std::string("tapVibrate: ") + boolStr(s.tapVibrate) + "\n";
  o += std::string("alertVibrate: ") + boolStr(s.alertVibrate) + "\n";
  o += "volume: " + std::to_string(s.volume) + "  # alert sound: 10 to 100 in steps of 10\n";
  o += std::string("autoUpdate: ") + boolStr(s.autoUpdate) + "  # install firmware updates on its own\n";
  o += "brightness: " + std::to_string(s.brightness) + "  # screen: 10 to 100 in steps of 10\n";
  o += "screenOnSecs: " + std::to_string(s.screenOnSecs) + "  # screen timeout; 0 never\n";
  o += std::string("screenSaver: ") + boolStr(s.screenSaver) + "  # at the timeout; false: screen off\n";
  o += std::string("spellCheck: ") + boolStr(s.spellCheck) + "  # suggestions while typing\n";
  o += std::string("kbLight: ") + kbLightKey(s.kbLight) + "  # off | low | medium | high\n";
  o += std::string("ledLevel: ") + ledLevelKey(s.ledLevel) + "  # off | dim | low | medium | high\n";
  o += std::string("powerLight: ") + ledColorKey(s.powerLight) + "  # a notifyLight colour\n";
  o += std::string("wifiJoined: ") + ledColorKey(s.wifiJoined) + "  # a notifyLight colour\n";
  o += std::string("wifiSetup: ") + ledColorKey(s.wifiSetup) + "  # a notifyLight colour\n";
  o += std::string("wifiLooking: ") + ledColorKey(s.wifiLooking) + "  # a notifyLight colour\n";
  o += std::string("notifyLight: ") + ledColorKey(s.notifyLight) +
       "  # the last room: off | red | green | blue | yellow | cyan | magenta | white\n";
  o += std::string("notifyMention: ") + ledColorKey(s.notifyMention) + "  # a notifyLight colour\n";
  o += std::string("notifyFeed: ") + ledColorKey(s.notifyFeed) + "  # a notifyLight colour\n";
  o += std::string("notifyCmail: ") + ledColorKey(s.notifyCmail) + "  # a notifyLight colour\n";
  o += "notifyTimeout: " + std::to_string(s.notifyTimeoutSecs) + "  # seconds, 0 until read\n";
  o += "lastRoom: " + yamlQuote(s.lastRoom) + "\n";
  o += std::string("webConfig: ") + boolStr(s.webConfig) +
       "  # serve web config on the Wi-Fi network (the setup AP always does)\n";
  o += std::string("chatSource: ") + (s.chatSource == ChatSourceKind::Lora ? "lora" : "internet") +
       "  # internet | lora (boards with a LoRa radio)\n";
  char mhz[16], bw[16];
  snprintf(mhz, sizeof mhz, "%.3f", double(s.lora.mhz));
  snprintf(bw, sizeof bw, "%g", double(s.lora.bwKhz));
  o += "lora:\n";
  o += std::string("  mhz: ") + mhz + "\n";
  o += std::string("  bwKhz: ") + bw + "  # 62.5 | 125 | 250 | 500\n";
  o += "  sf: " + std::to_string(s.lora.sf) + "  # 7 to 12\n";
  o += "  cr: " + std::to_string(s.lora.cr) + "  # 5 to 8 (4/5 to 4/8)\n";
  o += "  txDbm: " + std::to_string(s.lora.txDbm) + "  # 2 to 22\n";
  o += "  key: " + yamlQuote(s.lora.keyB64) + "  # secret: the gateway's key\n";
  o += "  catchup: " + std::to_string(s.lora.catchup) + "  # messages asked for when a room opens; 0 never\n";
  o += "account:\n";
  o += "  email: " + yamlQuote(s.email) + "\n";
  o += "  refreshToken: " + yamlQuote(s.refreshToken) + "\n";
  return o;
}

bool backupFromYaml(std::string_view yaml, Settings& inOut, std::string& err, std::string& note) {
  err.clear();
  note.clear();
  if (yaml.size() > kMaxBackupBytes) {
    err = "Backup is over 16 KB";
    return false;
  }
  Staged st;
  if (!parse(yaml, st, err)) return false;

  int version = 0;
  if (!st.format.has || (st.format.v != kFormat && st.format.v != kOldFormat && st.format.v != kOlderFormat) || !positiveInt(st.version, version)) {
    err = "Not a Monster for Cyberspace backup";
    return false;
  }
  if (version > kVersion) {
    err = "Backup version " + std::to_string(version) + " is newer than this firmware";
    return false;
  }

  std::string wifiNote;
  if (st.wifi.size() > kMaxWifiNets) {
    wifiNote = "Kept the first " + std::to_string(kMaxWifiNets) + " of " +
               std::to_string(st.wifi.size()) + " networks.";
    st.wifi.resize(kMaxWifiNets);
  }
  for (size_t i = 0; i < st.wifi.size(); i++) {
    const Item& it = st.wifi[i];
    if (it.ssid.v.empty() || it.ssid.v.size() > 32) {
      err = at(it.ssid.has ? it.ssid.line : it.dashLine, "network name: 1-32 bytes");
      return false;
    }
    size_t pl = it.password.v.size();
    if (pl != 0 && (pl < 8 || pl > 63)) {
      err = at(it.password.line, "Wi-Fi password: 8-63 characters, or empty");
      return false;
    }
    for (size_t j = 0; j < i; j++) {
      if (st.wifi[j].ssid.v == it.ssid.v) {
        err = at(it.ssid.line, "duplicate network \"" + it.ssid.v + "\"");
        return false;
      }
    }
  }

  ThemeId theme = inOut.theme;
  KbLight kbLight = inOut.kbLight;
  LedLevel ledLevel = inOut.ledLevel;
  LedColor notifyLight = inOut.notifyLight, notifyMention = inOut.notifyMention,
           notifyFeed = inOut.notifyFeed, notifyCmail = inOut.notifyCmail, powerLight = inOut.powerLight,
           wifiJoined = inOut.wifiJoined, wifiSetup = inOut.wifiSetup,
           wifiLooking = inOut.wifiLooking;
  constexpr const char* kNotifyColours =
      "notify light: off, red, green, blue, yellow, cyan, magenta or white";
  constexpr const char* kWifiColours =
      "wi-fi light: off, red, green, blue, yellow, cyan, magenta or white";
  int rotation = 0, zoom = 0, screenOnSecs = 0, notifyTimeout = 0, volume = 0,
      brightness = 0;
  if (st.apPassword.has && !validApPassword(st.apPassword.v)) {
    err = at(st.apPassword.line, "setup-AP password: 8-63 printable characters, or empty");
  } else if (st.pagePassword.has &&
             (st.pagePassword.v.size() > 63 || !printable(st.pagePassword.v))) {
    err = at(st.pagePassword.line, "page password: up to 63 printable characters");
  } else if (TextSize ts; st.textSize.has && !parseTextSize(st.textSize.v, ts)) {
    err = at(st.textSize.line, "text size: compact, comfortable or large");
  } else if (ChatStyle cs; st.chatStyle.has && !parseChatStyle(st.chatStyle.v, cs)) {
    err = at(st.chatStyle.line, "chat style: irc or bubbles");
  } else if (UnreadFilter uf; st.unreadFilter.has && !parseUnreadFilter(st.unreadFilter.v, uf)) {
    err = at(st.unreadFilter.line, "unread filter: all or mentions");
  } else if (st.theme.has && !parseThemeId(st.theme.v, theme)) {
    err = at(st.theme.line, "theme: default, bw or wb");
  } else if (st.rotation.has && !plainInt(st.rotation, rotation)) {
    err = at(st.rotation.line, "orientation: 0 to 3");
  } else if (st.zoom.has && (!plainInt(st.zoom, zoom) || zoom < winfit::kZoomAuto || zoom > winfit::kZoomMax)) {
    err = at(st.zoom.line, "zoom: 0 (auto), 1, 2 or 3");
  } else if (st.screenOnSecs.has && (!plainInt(st.screenOnSecs, screenOnSecs) || screenOnSecs < 0 ||
                                     !validScreenTimeout(uint32_t(screenOnSecs)))) {
    err = at(st.screenOnSecs.line,
             "screen timeout: 15, 30, 60, 120, 300, 600, 1800, 3600 or 0 (never)");
  } else if (st.kbLight.has && !parseKbLight(st.kbLight.v, kbLight)) {
    err = at(st.kbLight.line, "keyboard light: off, low, medium or high");
  } else if (st.ledLevel.has && !parseLedLevel(st.ledLevel.v, ledLevel)) {
    err = at(st.ledLevel.line, "LED brightness: off, dim, low, medium or high");
  } else if (st.powerLight.has && !parseLedColor(st.powerLight.v, powerLight)) {
    err = at(st.powerLight.line,
             "power light: off, red, green, blue, yellow, cyan, magenta or white");
  } else if (st.wifiJoined.has && !parseLedColor(st.wifiJoined.v, wifiJoined)) {
    err = at(st.wifiJoined.line, kWifiColours);
  } else if (st.wifiSetup.has && !parseLedColor(st.wifiSetup.v, wifiSetup)) {
    err = at(st.wifiSetup.line, kWifiColours);
  } else if (st.wifiLooking.has && !parseLedColor(st.wifiLooking.v, wifiLooking)) {
    err = at(st.wifiLooking.line, kWifiColours);
  } else if (st.notifyLight.has && !parseLedColor(st.notifyLight.v, notifyLight)) {
    err = at(st.notifyLight.line, kNotifyColours);
  } else if (st.notifyMention.has && !parseLedColor(st.notifyMention.v, notifyMention)) {
    err = at(st.notifyMention.line, kNotifyColours);
  } else if (st.notifyFeed.has && !parseLedColor(st.notifyFeed.v, notifyFeed)) {
    err = at(st.notifyFeed.line, kNotifyColours);
  } else if (st.notifyCmail.has && !parseLedColor(st.notifyCmail.v, notifyCmail)) {
    err = at(st.notifyCmail.line, kNotifyColours);
  } else if (st.notifyTimeout.has &&
             (!plainInt(st.notifyTimeout, notifyTimeout) || notifyTimeout < 0 ||
              !validNotifyTimeout(uint32_t(notifyTimeout)))) {
    err = at(st.notifyTimeout.line, "light timeout: 15, 30, 60, 300 or 0 (until read)");
  } else if (st.volume.has && (!plainInt(st.volume, volume) || !validVolume(volume))) {
    err = at(st.volume.line, "volume: 10 to 100 in steps of 10");
  } else if (st.brightness.has && (!plainInt(st.brightness, brightness) || !validBrightness(brightness))) {
    err = at(st.brightness.line, "brightness: 10 to 100 in steps of 10");
  } else if (st.timezone.has && !validPosixTz(st.timezone.v)) {
    err = at(st.timezone.line, "time zone: 1-63 printable characters");
  } else if (st.tzName.has && (st.tzName.v.size() > 63 || !printable(st.tzName.v))) {
    err = at(st.tzName.line, "time zone name: up to 63 printable characters");
  } else if (st.ntpServer.has && !validNtpServer(st.ntpServer.v)) {
    err = at(st.ntpServer.line, "NTP server: a host name, 1-63 characters");
  } else if (st.lastRoom.has && (st.lastRoom.v.empty() || st.lastRoom.v.size() > 63 ||
                                 !printable(st.lastRoom.v))) {
    err = at(st.lastRoom.line, "last room: 1-63 printable characters");
  }
  ChatSourceKind chatSource = inOut.chatSource;
  LoraSettings lora = inOut.lora;
  if (err.empty()) {
    int n = 0;
    float f = 0;
    std::string radioErr;
    lora::Key key;
    auto intIn = [&](const Str& v, int lo, int hi) { return plainInt(v, n) && n >= lo && n <= hi; };
    if (st.chatSource.has) {
      if (st.chatSource.v == "internet") chatSource = ChatSourceKind::Internet;
      else if (st.chatSource.v == "lora") chatSource = ChatSourceKind::Lora;
      else err = at(st.chatSource.line, "chat source: internet or lora");
    }
    // Out-of-range numbers are caught by validRadio below, with its message.
    if (err.empty() && st.loraMhz.has)
      lora.mhz = lora::parseDecimal(st.loraMhz.v, f) ? f : -1.0f;
    if (err.empty() && st.loraBw.has)
      lora.bwKhz = lora::parseDecimal(st.loraBw.v, f) ? f : -1.0f;
    if (err.empty() && st.loraSf.has) lora.sf = intIn(st.loraSf, 0, 255) ? uint8_t(n) : 0;
    if (err.empty() && st.loraCr.has) lora.cr = intIn(st.loraCr, 0, 255) ? uint8_t(n) : 0;
    if (err.empty() && st.loraTx.has) lora.txDbm = intIn(st.loraTx, -128, 127) ? int8_t(n) : 0;
    if (err.empty() && st.loraCatchup.has)
      lora.catchup = intIn(st.loraCatchup, 0, 255) ? uint8_t(n) : 255;
    if (err.empty() && st.loraKey.has) {
      if (!st.loraKey.v.empty() && !lora::keyFromB64(st.loraKey.v, key))
        err = at(st.loraKey.line, "LoRa key: 32 bytes in base64, or empty");
      else
        lora.keyB64 = st.loraKey.v;
    }
    if (err.empty() && !lora::validRadio(lora, radioErr)) {
      const Str* src = radioErr.find("frequency") != std::string::npos   ? &st.loraMhz
                       : radioErr.find("bandwidth") != std::string::npos ? &st.loraBw
                       : radioErr.find("spreading") != std::string::npos ? &st.loraSf
                       : radioErr.find("coding") != std::string::npos    ? &st.loraCr
                       : radioErr.find("TX power") != std::string::npos  ? &st.loraTx
                                                                         : &st.loraCatchup;
      err = at(src->line, radioErr);
    }
  }
  if (!err.empty()) return false;

  if (st.hasWifi) {
    inOut.wifi.clear();
    for (Item& it : st.wifi) inOut.wifi.push_back({it.ssid.v, it.password.v});
  }
  if (st.timezone.has) {
    inOut.tz = st.timezone.v;
    if (!st.tzName.has) {
      const Zone* z = findZoneByPosix(st.timezone.v);
      inOut.tzName = z ? z->iana : "";
    }
  }
  if (st.tzName.has) inOut.tzName = st.tzName.v;
  if (st.ntpServer.has) inOut.ntpServer = st.ntpServer.v;
  if (st.pagePassword.has) inOut.pagePassword = st.pagePassword.v;
  if (st.apPassword.has) inOut.apPassword = st.apPassword.v;
  if (st.textSize.has)
    parseTextSize(st.textSize.v, inOut.textSize);
  if (st.chatStyle.has) parseChatStyle(st.chatStyle.v, inOut.chatStyle);
  if (st.unreadFilter.has) parseUnreadFilter(st.unreadFilter.v, inOut.unreadFilter);
  if (st.theme.has) inOut.theme = theme;
  if (st.rotation.has) inOut.rotation = rotationFromIndex(rotation);
  if (st.zoom.has) inOut.zoom = uint8_t(zoom);
  if (st.drawerOpen.has) inOut.drawerOpen = st.drawerOpen.v;
  if (st.usersHidden.has) inOut.usersHidden = st.usersHidden.v;
  if (st.buzzer.has) inOut.buzzer = st.buzzer.v;
  if (st.volume.has) inOut.volume = uint8_t(volume);
  if (st.autoRotate.has) inOut.autoRotate = st.autoRotate.v;
  if (st.tapVibrate.has) inOut.tapVibrate = st.tapVibrate.v;
  if (st.alertVibrate.has) inOut.alertVibrate = st.alertVibrate.v;
  // A board built without a feature ignores its setting.
  if (RC_FEAT_OTA && st.autoUpdate.has) inOut.autoUpdate = st.autoUpdate.v;
  if (st.screenOnSecs.has) inOut.screenOnSecs = uint32_t(screenOnSecs);
  if (st.screenSaver.has) inOut.screenSaver = st.screenSaver.v;
  if (RC_FEAT_SPELL && st.spellCheck.has) inOut.spellCheck = st.spellCheck.v;
  if (st.kbLight.has) inOut.kbLight = kbLight;
  if (st.ledLevel.has) inOut.ledLevel = ledLevel;
  if (st.powerLight.has) inOut.powerLight = powerLight;
  if (st.wifiJoined.has) inOut.wifiJoined = wifiJoined;
  if (st.wifiSetup.has) inOut.wifiSetup = wifiSetup;
  if (st.wifiLooking.has) inOut.wifiLooking = wifiLooking;
  if (st.brightness.has) inOut.brightness = uint8_t(brightness);
  if (st.notifyLight.has) inOut.notifyLight = notifyLight;
  if (st.notifyMention.has) inOut.notifyMention = notifyMention;
  if (st.notifyFeed.has) inOut.notifyFeed = notifyFeed;
  if (st.notifyCmail.has) inOut.notifyCmail = notifyCmail;
  if (st.notifyTimeout.has) inOut.notifyTimeoutSecs = uint16_t(notifyTimeout);
  if (st.lastRoom.has) inOut.lastRoom = st.lastRoom.v;
  if (st.webConfig.has) inOut.webConfig = st.webConfig.v;
  inOut.chatSource = chatSource;
  inOut.lora = lora;
  if (st.email.has) inOut.email = st.email.v;
  if (st.refreshToken.has) inOut.refreshToken = st.refreshToken.v;
  note = wifiNote;
  return true;
}

namespace {
constexpr std::string_view kPrefix = "rc-backup-";
constexpr std::string_view kExt = ".yaml";

bool allDigits(std::string_view v) {
  if (v.empty()) return false;
  for (char c : v)
    if (c < '0' || c > '9') return false;
  return true;
}

// Stem between prefix and ".yaml", or nullopt-like false.
bool stemOf(std::string_view name, std::string_view& stem) {
  if (name.size() <= kPrefix.size() + kExt.size()) return false;
  if (name.substr(0, kPrefix.size()) != kPrefix) return false;
  if (name.substr(name.size() - kExt.size()) != kExt) return false;
  stem = name.substr(kPrefix.size(), name.size() - kPrefix.size() - kExt.size());
  return true;
}

// Dated: "YYYYMMDD-HHMMSS" or "YYYYMMDD-HHMMSS-N". stamp = the 15 chars, seq = N (1 when absent).
bool datedParts(std::string_view name, std::string_view& stamp, long& seq) {
  std::string_view stem;
  if (!stemOf(name, stem) || stem.size() < 15) return false;
  if (!allDigits(stem.substr(0, 8)) || stem[8] != '-' || !allDigits(stem.substr(9, 6))) return false;
  stamp = stem.substr(0, 15);
  seq = 1;
  if (stem.size() == 15) return true;
  if (stem[15] != '-' || !allDigits(stem.substr(16)) || stem.size() > 25) return false;
  seq = std::stol(std::string(stem.substr(16)));
  return true;
}

bool numbered(std::string_view name, long& n) {
  std::string_view stem;
  if (!stemOf(name, stem) || !allDigits(stem) || stem.size() > 9) return false;
  n = std::stol(std::string(stem));
  return true;
}
}  // namespace

std::string backupFileName(int64_t epochSec, const std::vector<std::string>& existing) {
  auto has = [&](const std::string& n) { return std::find(existing.begin(), existing.end(), n) != existing.end(); };
  if (epochSec >= kMinClock) {
    time_t t = static_cast<time_t>(epochSec);
    struct tm tm;
    gmtime_r(&t, &tm);
    char b[16];
    strftime(b, sizeof b, "%Y%m%d-%H%M%S", &tm);
    std::string base = std::string(kPrefix) + b;
    std::string name = base + std::string(kExt);
    for (int n = 2; has(name); ++n) name = base + "-" + std::to_string(n) + std::string(kExt);
    return name;
  }
  long maxN = 0;
  for (const auto& e : existing) {
    long n;
    if (numbered(e, n)) maxN = std::max(maxN, n);
  }
  return std::string(kPrefix) + std::to_string(maxN + 1) + std::string(kExt);
}

bool validBackupName(std::string_view name) {
  if (name.size() <= kExt.size() || name.size() > 64) return false;
  if (name.substr(name.size() - kExt.size()) != kExt) return false;
  for (char c : name) {
    bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' ||
              c == '_' || c == '-';
    if (!ok) return false;
  }
  return true;
}

void sortBackupNames(std::vector<std::string>& names) {
  auto rank = [](const std::string& s, std::string_view& stamp, long& n) {
    if (datedParts(s, stamp, n)) return 0;
    if (numbered(s, n)) return 1;
    return 2;
  };
  std::sort(names.begin(), names.end(), [&](const std::string& a, const std::string& b) {
    std::string_view sa, sb;
    long na = 0, nb = 0;
    int ra = rank(a, sa, na), rb = rank(b, sb, nb);
    if (ra != rb) return ra < rb;
    if (ra == 0) return sa != sb ? sa > sb : na > nb;
    if (ra == 1) return na != nb ? na > nb : a < b;
    return a < b;
  });
}

}  // namespace rc
