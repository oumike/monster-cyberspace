#include "app/app_state.h"

#include <esp_timer.h>
#include <sys/time.h>

#include <atomic>


#include "hal/board.h"
#if !RC_UI_GTK
#include "lvui/views/top_bar.h"
#endif
#include "net/wifi_mgr.h"
#include "power/battery_meter.h"
#if !RC_UI_GTK
#include "screens/router.h"
#endif
#include "ui/timefmt.h"
#include "ui/widgets/status_bar.h"

namespace rc {

namespace {
std::atomic<bool> quitting{false};
}  // namespace

void requestQuit() { quitting = true; }
bool quitRequested() { return quitting; }

AppState& app() {
  static AppState a;
  return a;
}

const Theme& currentTheme() { return board::eink() ? paperTheme() : theme(app().cfg.theme); }

int64_t nowEpochMs() {
  timeval tv;
  gettimeofday(&tv, nullptr);
  return int64_t(tv.tv_sec) * 1000 + tv.tv_usec / 1000;
}

int batteryShown() {
  static BatteryMeter meter;
  const int64_t now = esp_timer_get_time() / 1000;
  if (meter.due(now)) meter.feed(board::batteryPercent(), now);
  return meter.shown();
}

std::string clockText() {
  int64_t ms = nowEpochMs();
  return ms < 1700000000000LL ? std::string("--:--") : formatHHMM(ms);
}

#if RC_FAKE_API
bool wifiUp() { return true; }
std::string wifiSsid() { return "fake-net"; }
std::string wifiIp() { return "10.0.0.42"; }
int wifiBars() { return 3; }
bool setupApUp() { return false; }
std::string setupApSsid() { return ""; }
bool setupApHasPassword() { return false; }
#else
bool wifiUp() { return wifimgr::connected(); }
std::string wifiSsid() { return wifimgr::ssid(); }
std::string wifiIp() { return wifimgr::ip(); }
int wifiBars() { return wifimgr::rssiBars(); }
bool setupApUp() { return wifimgr::mode() == wifimgr::Mode::Setup; }
std::string setupApSsid() { return wifimgr::apSsid(); }
bool setupApHasPassword() { return wifimgr::apHasPassword(); }
#endif

namespace {
char32_t connMarker() { return app().conn == 2 ? U'\u25CF' : app().conn == 1 ? U'\u25CC' : U'\u2715'; }
}  // namespace

#if !RC_UI_GTK
void drawStatus(Grid& g, const Theme& t, std::u32string_view title, int count, bool menu) {
  const char32_t marker = connMarker();
  StatusTouch touch{board::hasTouch(), router::current() != router::Id::Home, menu};
  renderStatusBar(g, t, title, count, marker, wifiBars(), batteryShown(), clockText(),
                  touch);
}

#endif

#if !RC_UI_GTK
void syncStatus(lvui::TopBar& bar, std::u32string_view title, int count, bool menu) {
  lvui::TopBarData d;
  d.title = std::u32string(title);
  d.count = count;
  d.conn = connMarker();
  if (board::systemStatus()) {
    d.wifiBars = -1;
  } else {
    d.wifiBars = wifiBars();
    d.batteryPct = batteryShown();
    d.clock = clockText();
  }
  d.touch = StatusTouch{board::hasTouch(), router::current() != router::Id::Home, menu};
  bar.sync(d);
}

StatusInputs statusInputs() {
  const int64_t ms = nowEpochMs();
  return StatusInputs{connMarker(), wifiBars(), batteryShown(), ms < 1700000000000LL ? -1 : ms / 60000};
}
#endif

}  // namespace rc
