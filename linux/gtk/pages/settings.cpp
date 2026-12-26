// SPDX-License-Identifier: GPL-3.0-or-later
// Settings (src/screens/settings.cpp, status_lines.cpp, web_config.cpp): the
// status lines, then every setting the desktop build offers.
#include <Arduino.h>

#include <algorithm>
#include <functional>

#include "about.h"
#include "about_qr.h"
#include "app/app_state.h"
#include "app/time_service.h"
#include "app/ui_task.h"
#include "chat/chat_source.h"
#include "core_version.h"
#include "feature_flags.h"
#include "gapp.h"
#include "hal/board.h"
#include "store/backup_store.h"
#include "store/settings.h"
#include "tz/zones.h"
#include "ui/grid.h"
#include "ui/notice_text.h"
#include "ui/qr_image.h"
#include "ui/theme.h"
#include "ui/volume.h"
#include "util/utf8.h"
#if RC_WEB_OPT_IN
#include "web/web_server.h"
#endif

using namespace rc;

namespace gapp {
namespace {

constexpr TextSize kSizeOrder[] = {TextSize::Compact, TextSize::Comfortable, TextSize::Large};
constexpr size_t kMinPassword = 8, kMaxPassword = 63;

std::string u8(const std::u32string& s) { return u32ToUtf8(s); }

// About's website QR code (about_qr.h), px pixels a module, quiet zone included.
GtkWidget* aboutQr(int px) {
  const int n = about::kQrSize, side = (n + 2 * kQrQuiet) * px;
  GdkPixbuf* pb = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, side, side);
  gdk_pixbuf_fill(pb, 0xffffffff);
  guchar* px0 = gdk_pixbuf_get_pixels(pb);
  const int stride = gdk_pixbuf_get_rowstride(pb);
  for (int y = 0; y < side; ++y)
    for (int x = 0; x < side; ++x)
      if (qrDark(about::kQrBits, n, x / px - kQrQuiet, y / px - kQrQuiet)) {
        guchar* p = px0 + y * stride + x * 3;
        p[0] = p[1] = p[2] = 0;
      }
  GtkWidget* img = gtk_image_new_from_pixbuf(pb);
  g_object_unref(pb);
  gtk_widget_set_halign(img, GTK_ALIGN_START);
  return img;
}

void wipe(std::string& s) {
  std::fill(s.begin(), s.end(), '\0');
  s.clear();
}

bool printable(const std::string& s) {
  return std::all_of(s.begin(), s.end(), [](char c) { return c >= 0x20 && c <= 0x7E; });
}

std::vector<ChatStyle> chatStyles() {
  std::vector<ChatStyle> v{ChatStyle::Irc};
  for (ChatStyle s = nextChatStyle(v[0]); s != v[0]; s = nextChatStyle(s)) v.push_back(s);
  return v;
}

std::vector<UnreadFilter> unreadFilters() {
  std::vector<UnreadFilter> v{UnreadFilter::All};
  for (UnreadFilter f = nextUnreadFilter(v[0]); f != v[0]; f = nextUnreadFilter(f)) v.push_back(f);
  return v;
}

int lastSize() { return board::hasLargeText() ? 3 : 2; }

struct StatusLine {
  std::string label, value;
  bool dim = false;
};

// statusFields (src/screens/status_lines.cpp) without the theme colours.
std::vector<StatusLine> statusLines() {
  const AppState& a = app();
  const bool ap = setupApUp();
  const timesvc::Snapshot ts = timesvc::snapshot();
  std::vector<StatusLine> f;
  f.push_back({"account", a.user.empty() ? "not signed in" : "@" + a.user});
  f.push_back({"wi-fi", wifiUp() ? wifiSsid() + "  " + wifiIp() : "not connected"});
#if RC_WEB_OPT_IN
  f.push_back({"config", !a.cfg.webConfig ? std::string("off")
                         : wifiUp()       ? "http://" + wifiIp() + ":" + std::to_string(web::kPort)
                                          : std::string("on, no network")});
#else
  f.push_back({"config", "http://monster-cyberspace.local"});
#endif
  const int bat = batteryShown();
  f.push_back({"battery", bat < 0 ? "unknown" : std::to_string(bat) + "%"});
  f.push_back({"setup AP", ap ? "on" : "off"});
  if (ap) {
    f.push_back({"", setupApSsid()});
    f.push_back({"", setupApHasPassword() ? "password required" : "open network", true});
    f.push_back({"", "http://192.168.4.1"});
  }
  f.push_back({"gps", ts.gps});
  f.push_back({"time", ts.time});
  f.push_back({"zone", ts.zone});
  return f;
}

// Heap closures on widget signals, freed with the widget.
void onChanged(GtkWidget* combo, std::function<void()> f) {
  auto* fn = new std::function<void()>(std::move(f));
  g_signal_connect(combo, "changed", G_CALLBACK(+[](GtkWidget*, gpointer p) {
                     (*static_cast<std::function<void()>*>(p))();
                   }),
                   fn);
  onDestroy(combo, [fn] { delete fn; });
}

void onSwitch(GtkWidget* sw, std::function<void(bool)> f) {
  auto* fn = new std::function<void(bool)>(std::move(f));
  g_signal_connect(sw, "notify::active", G_CALLBACK(+[](GObject* o, GParamSpec*, gpointer p) {
                     (*static_cast<std::function<void(bool)>*>(p))(gtk_switch_get_active(GTK_SWITCH(o)));
                   }),
                   fn);
  onDestroy(sw, [fn] { delete fn; });
}

void onValue(GtkWidget* scale, std::function<void()> f) {
  auto* fn = new std::function<void()>(std::move(f));
  g_signal_connect(scale, "value-changed", G_CALLBACK(+[](GtkRange*, gpointer p) {
                     (*static_cast<std::function<void()>*>(p))();
                   }),
                   fn);
  onDestroy(scale, [fn] { delete fn; });
}

GtkWidget* combo(const std::vector<std::string>& items) {
  GtkWidget* c = gtk_combo_box_text_new();
  for (const auto& s : items) gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c), s.c_str());
  // Long items (time zones) ellipsize, so a narrow window can hold the box.
  GList* cells = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(c));
  for (GList* l = cells; l; l = l->next)
    if (GTK_IS_CELL_RENDERER_TEXT(l->data)) g_object_set(l->data, "ellipsize", PANGO_ELLIPSIZE_END, nullptr);
  g_list_free(cells);
  gtk_widget_set_halign(c, GTK_ALIGN_START);
  return c;
}

GtkWidget* toggle() {
  GtkWidget* s = gtk_switch_new();
  gtk_widget_set_halign(s, GTK_ALIGN_START);
  gtk_widget_set_valign(s, GTK_ALIGN_CENTER);
  return s;
}

void setCombo(GtkWidget* c, int i) {
  if (gtk_combo_box_get_active(GTK_COMBO_BOX(c)) != i) gtk_combo_box_set_active(GTK_COMBO_BOX(c), i);
}

void setSwitch(GtkWidget* s, bool on) {
  if (bool(gtk_switch_get_active(GTK_SWITCH(s))) != on) gtk_switch_set_active(GTK_SWITCH(s), on);
}

void setText(GtkWidget* l, const std::string& t) {
  if (t != gtk_label_get_text(GTK_LABEL(l))) gtk_label_set_text(GTK_LABEL(l), t.c_str());
}

class SettingsPage : public Page {
 public:
  SettingsPage(const std::string&, const std::string&) {
    body_ = vbox(10);
    gtk_container_set_border_width(GTK_CONTAINER(body_), 12);

    pack(label("Status", "mc-heading", false));
    status_ = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(status_), 16);
    gtk_grid_set_row_spacing(GTK_GRID(status_), 2);
    pack(status_);

    pack(label("Display", "mc-heading", false));
    grid_ = newGrid();
    std::vector<std::string> themes;
    for (int i = 0; i < kThemeCount; ++i) themes.push_back(themeLabel(themeFromIndex(i)));
    theme_ = combo(themes);
    addRow("Theme", theme_);
    onChanged(theme_, [this] {
      const int i = gtk_combo_box_get_active(GTK_COMBO_BOX(theme_));
      if (syncing_ || i < 0 || i >= kThemeCount || themeFromIndex(i) == app().cfg.theme) return;
      app().cfg.theme = themeFromIndex(i);
      settings::saveUiPrefs(app().cfg);
      restyleAll();
    });
    if (TextSize only; !board::fixedTextSize(only)) {
      std::vector<std::string> sizes;
      for (int i = 0; i < lastSize(); ++i) sizes.push_back(u8(textSizeLabel(kSizeOrder[i])));
      textSize_ = combo(sizes);
      addRow("Text size", textSize_);
      onChanged(textSize_, [this] {
        const int i = gtk_combo_box_get_active(GTK_COMBO_BOX(textSize_));
        if (syncing_ || i < 0 || i >= lastSize() || kSizeOrder[i] == app().cfg.textSize) return;
        ui::setTextSize(kSizeOrder[i]);
      });
    }
    {
      std::vector<std::string> names;
      for (ChatStyle s : chatStyles()) names.push_back(u8(chatStyleLabel(s)));
      chatStyle_ = combo(names);
      addRow("Chat style", chatStyle_);
      onChanged(chatStyle_, [this] {
        const int i = gtk_combo_box_get_active(GTK_COMBO_BOX(chatStyle_));
        const std::vector<ChatStyle> v = chatStyles();
        if (syncing_ || i < 0 || i >= int(v.size()) || v[i] == app().cfg.chatStyle) return;
        ui::setChatStyle(v[i]);
      });
    }

    pack(label("Notifications", "mc-heading", false));
    grid_ = newGrid();
#if RC_FEAT_UNREAD && RC_FEAT_ENTRIES
    {
      std::vector<std::string> names;
      for (UnreadFilter f : unreadFilters()) names.push_back(u8(unreadFilterLabel(f)));
      unreadFilter_ = combo(names);
      addRow("Unread shows", unreadFilter_);
      onChanged(unreadFilter_, [this] {
        const int i = gtk_combo_box_get_active(GTK_COMBO_BOX(unreadFilter_));
        const std::vector<UnreadFilter> v = unreadFilters();
        if (syncing_ || i < 0 || i >= int(v.size()) || v[i] == app().cfg.unreadFilter) return;
        ui::setUnreadFilter(v[i]);
      });
    }
#endif
    if (board::hasSound()) {
      if (board::hasVolume()) {
        // 0 is off; each step plays at its level and is kept.
        volume_ = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, kVolumeMax, kVolumeStep);
        gtk_scale_set_digits(GTK_SCALE(volume_), 0);
        gtk_scale_set_value_pos(GTK_SCALE(volume_), GTK_POS_RIGHT);
        gtk_widget_set_size_request(volume_, 140, -1);
        gtk_widget_set_halign(volume_, GTK_ALIGN_START);
        g_signal_connect(volume_, "format-value", G_CALLBACK(+[](GtkScale*, gdouble v, gpointer) -> gchar* {
                           return v < 0.5 ? g_strdup("Off") : g_strdup_printf("%d%%", int(v + 0.5));
                         }),
                         nullptr);
        addRow("Alert sound", volume_);
        onValue(volume_, [this] { volumeChanged(); });
      } else {
        sound_ = toggle();
        addRow("Alert sound", sound_);
        onSwitch(sound_, [this](bool on) {
          if (syncing_ || on == app().cfg.buzzer) return;
          app().cfg.buzzer = on;
          settings::saveUiPrefs(app().cfg);
          if (on) board::beep(2000, 80);
        });
      }
    }

    pack(label("Time", "mc-heading", false));
    grid_ = newGrid();
    {
      std::vector<std::string> zones;
      for (size_t i = 0; i < zoneCount(); ++i) zones.push_back(zoneAt(i).label);
      zone_ = combo(zones);
      addRow("Time zone", zone_);
      onChanged(zone_, [this] {
        const int i = gtk_combo_box_get_active(GTK_COMBO_BOX(zone_));
        if (syncing_ || i < 0 || size_t(i) >= zoneCount()) return;
        const Zone& z = zoneAt(size_t(i));
        if (timesvc::snapshot().tzName == z.iana) return;
        settings::saveTz(z.posix, z.iana);
        timesvc::settingsChanged();
        refreshStatus();
      });
    }

#if RC_FEAT_SPELL
    pack(label("Typing", "mc-heading", false));
    grid_ = newGrid();
    spell_ = toggle();
    addRow("Spell check", spell_);
    onSwitch(spell_, [this](bool on) {
      if (syncing_ || on == app().cfg.spellCheck) return;
      app().cfg.spellCheck = on;
      settings::saveSpellCheck(on);
    });
#endif

    buildWebConfig();

    pack(label("Backups", "mc-heading", false));
    if (board::hasSdSlot()) {
      GtkWidget* row = flowBar();
      flowAdd(row, button(std::string("Back up to ") + board::backupPlaceName(), [] {
                const backupstore::Result r = backupstore::saveToSd();
                banner(r.message, !r.ok);
              }));
      flowAdd(row, button(std::string("Restore from ") + board::backupPlaceName() + "\u2026", [] { restore(); }));
      flowAdd(row, button("Delete a backup\u2026", [] { removeBackup(); }));
      pack(row);
      pack(label("Backups hold your passwords and sign-in: keep them private.", "dim"));
    }

    pack(label("Account", "mc-heading", false));
    {
      GtkWidget* row = flowBar();
      flowAdd(row, button("Account settings\u2026", [] { go(PageId::Account); }));
      flowAdd(row, button("Log out", [] {
                if (confirm("Log out of Cyberspace?", "Log out")) chatSource().command(Command{CmdType::Logout});
              }));
      GtkWidget* reset = button("Factory reset\u2026", [] {
        if (!confirm("Erase Wi-Fi, account and settings?", "Erase everything")) return;
        settings::factoryReset();
        delay(100);
        ESP.restart();
      });
      addClass(reset, "mc-error");
      flowAdd(row, reset);
      pack(row);
    }

    pack(label("About", "mc-heading", false));
    grid_ = newGrid();
    addRow("Version", label("v" RC_VERSION, nullptr, false));
    pack(label(RC_ABOUT_MAKER, nullptr, true));
    pack(label(RC_ABOUT_BLURB, nullptr, true));
    pack(label(RC_ABOUT_CYBERSPACE, "dim", true));
    pack(aboutQr(4));
    {
      GtkWidget* link = gtk_link_button_new_with_label(RC_ABOUT_WEBSITE, RC_ABOUT_WEBSITE_LABEL);
      gtk_widget_set_halign(link, GTK_ALIGN_START);
      pack(link);
    }

    root_ = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(root_), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(root_), body_);
    sync();
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return "Settings"; }
  GtkWidget* focusWidget() override { return theme_; }

  void show() override {
#if RC_WEB_OPT_IN
    Settings s;
    settings::load(s);
    hasPassword_ = !s.pagePassword.empty();
    wipe(s.pagePassword);
    wipe(s.apPassword);
    wipe(s.refreshToken);
    gtk_entry_set_text(GTK_ENTRY(password_), "");
    note("", false);
#endif
    sync();
  }

  void hide() override {
#if RC_WEB_OPT_IN
    gtk_entry_set_text(GTK_ENTRY(password_), "");
#endif
  }

  void onEvent(const Event& e) override {
    if (e.type == EvtType::PrefsChanged || e.type == EvtType::AuthState || e.type == EvtType::WifiState) sync();
  }

  void tick(int64_t now) override {
    if (now - lastSync_ >= 1000 || now < lastSync_) sync();
  }

  void restyle() override { sync(); }

 private:
  void pack(GtkWidget* w) { gtk_box_pack_start(GTK_BOX(body_), w, FALSE, FALSE, 0); }

  GtkWidget* newGrid() {
    GtkWidget* g = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(g), 16);
    gtk_grid_set_row_spacing(GTK_GRID(g), 6);
    gtk_widget_set_margin_start(g, 8);
    pack(g);
    rows_ = 0;
    return g;
  }

  void addRow(const std::string& name, GtkWidget* w) {
    GtkWidget* l = label(name, nullptr, false);
    gtk_widget_set_halign(l, GTK_ALIGN_START);
    gtk_widget_set_size_request(l, 120, -1);
    gtk_grid_attach(GTK_GRID(grid_), l, 0, rows_, 1, 1);
    gtk_grid_attach(GTK_GRID(grid_), w, 1, rows_, 1, 1);
    ++rows_;
  }

  void volumeChanged() {
    if (syncing_) return;
    AppState& a = app();
    const int v = int(gtk_range_get_value(GTK_RANGE(volume_)) + 0.5) / kVolumeStep * kVolumeStep;
    const bool on = v > 0;
    if (on == a.cfg.buzzer && (!on || v == a.cfg.volume)) return;
    a.cfg.buzzer = on;
    if (on) a.cfg.volume = uint8_t(v);
    settings::saveUiPrefs(a.cfg);
    board::setVolume(a.cfg.volume);
    if (on) board::beep(2000, 80);
  }

  void refreshStatus() {
    const std::vector<StatusLine> lines = statusLines();
    while (statusLabels_.size() < lines.size()) {
      const int r = int(statusLabels_.size());
      GtkWidget* k = label("", "dim", false);
      GtkWidget* v = label("", nullptr, true);
      gtk_widget_set_halign(k, GTK_ALIGN_START);
      gtk_widget_set_halign(v, GTK_ALIGN_START);
      gtk_label_set_selectable(GTK_LABEL(v), TRUE);
      gtk_grid_attach(GTK_GRID(status_), k, 0, r, 1, 1);
      gtk_grid_attach(GTK_GRID(status_), v, 1, r, 1, 1);
      gtk_widget_show(k);
      gtk_widget_show(v);
      statusLabels_.push_back({k, v});
    }
    for (size_t i = 0; i < statusLabels_.size(); ++i) {
      const bool shown = i < lines.size();
      gtk_widget_set_visible(statusLabels_[i].first, shown);
      gtk_widget_set_visible(statusLabels_[i].second, shown);
      if (!shown) continue;
      setText(statusLabels_[i].first, lines[i].label);
      setText(statusLabels_[i].second, lines[i].value);
      GtkStyleContext* sc = gtk_widget_get_style_context(statusLabels_[i].second);
      if (lines[i].dim) gtk_style_context_add_class(sc, "dim");
      else gtk_style_context_remove_class(sc, "dim");
    }
  }

  // Every control from the saved settings (web config and backups change them too).
  void sync() {
    lastSync_ = nowEpochMs();
    syncing_ = true;
    const Settings& c = app().cfg;
    for (int i = 0; i < kThemeCount; ++i)
      if (themeFromIndex(i) == c.theme) setCombo(theme_, i);
    if (textSize_)
      for (int i = 0; i < lastSize(); ++i)
        if (kSizeOrder[i] == c.textSize) setCombo(textSize_, i);
    {
      const std::vector<ChatStyle> v = chatStyles();
      for (size_t i = 0; i < v.size(); ++i)
        if (v[i] == c.chatStyle) setCombo(chatStyle_, int(i));
    }
    if (unreadFilter_) {
      const std::vector<UnreadFilter> v = unreadFilters();
      for (size_t i = 0; i < v.size(); ++i)
        if (v[i] == c.unreadFilter) setCombo(unreadFilter_, int(i));
    }
    if (volume_ && !gtk_widget_has_grab(volume_)) {
      const double v = c.buzzer ? c.volume : 0;
      if (gtk_range_get_value(GTK_RANGE(volume_)) != v) gtk_range_set_value(GTK_RANGE(volume_), v);
    }
    if (sound_) setSwitch(sound_, c.buzzer);
    if (spell_) setSwitch(spell_, c.spellCheck);
    {
      const std::string tz = timesvc::snapshot().tzName;
      for (size_t i = 0; i < zoneCount(); ++i)
        if (tz == zoneAt(i).iana) setCombo(zone_, int(i));
    }
#if RC_WEB_OPT_IN
    syncWeb();
#endif
    syncing_ = false;
    refreshStatus();
  }

  void buildWebConfig() {
    pack(label("Web config page", "mc-heading", false));
    grid_ = newGrid();
#if RC_WEB_OPT_IN
    web_ = toggle();
    addRow("Page", web_);
    onSwitch(web_, [this](bool on) {
      if (syncing_ || on == app().cfg.webConfig) return;
      if (on && !hasPassword_) {
        note("Type a page password first", true);
        syncing_ = true;
        setSwitch(web_, false);
        syncing_ = false;
        gtk_widget_grab_focus(password_);
        return;
      }
      note("", false);
      turn(on);
    });
    url_ = label("", nullptr, true);
    gtk_label_set_line_wrap_mode(GTK_LABEL(url_), PANGO_WRAP_CHAR);
    gtk_label_set_selectable(GTK_LABEL(url_), TRUE);
    gtk_widget_set_halign(url_, GTK_ALIGN_START);
    addRow("Address", url_);
    GtkWidget* pw = flowBar();
    password_ = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(password_), FALSE);
    gtk_entry_set_input_purpose(GTK_ENTRY(password_), GTK_INPUT_PURPOSE_PASSWORD);
    gtk_entry_set_max_length(GTK_ENTRY(password_), int(kMaxPassword));
    gtk_entry_set_width_chars(GTK_ENTRY(password_), 10);
    flowAdd(pw, password_);
    flowAdd(pw, button("Save password", [this] { savePassword(); }));
    onActivate(password_, [this] { savePassword(); });
    pwLabel_ = label("Page password", nullptr, false);
    gtk_widget_set_halign(pwLabel_, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid_), pwLabel_, 0, rows_, 1, 1);
    gtk_grid_attach(GTK_GRID(grid_), pw, 1, rows_, 1, 1);
    ++rows_;
    note_ = label("", nullptr, true);
    gtk_widget_set_halign(note_, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid_), note_, 1, rows_++, 1, 1);
    pack(label("The page is served only while this is on, and asks for user admin and the page password.",
               "dim"));
#else
    web_ = toggle();
    addRow("Web config", web_);
    onSwitch(web_, [this](bool on) {
      if (syncing_ || on == app().cfg.webConfig) return;
      app().cfg.webConfig = on;
      settings::saveWebConfig(on);
    });
#endif
  }

#if RC_WEB_OPT_IN
  void note(const std::string& text, bool error) {
    setText(note_, text);
    GtkStyleContext* sc = gtk_widget_get_style_context(note_);
    if (error) gtk_style_context_add_class(sc, "mc-error");
    else gtk_style_context_remove_class(sc, "mc-error");
  }

  void turn(bool on) {
    app().cfg.webConfig = on;
    settings::saveWebConfig(on);
    web::apply();
    if (on && !web::running())
      note("Couldn't start the page: is port " + std::to_string(web::kPort) + " in use?", true);
    sync();
  }

  void savePassword() {
    std::string pw = entryText(password_);
    gtk_entry_set_text(GTK_ENTRY(password_), "");
    if (pw.empty()) return;
    if (pw.size() < kMinPassword || pw.size() > kMaxPassword || !printable(pw)) {
      wipe(pw);
      note("8 to 63 printable characters", true);
      return;
    }
    Settings s;
    settings::load(s);
    settings::saveSecurity(pw, s.apPassword);
    wipe(pw);
    wipe(s.pagePassword);
    wipe(s.apPassword);
    wipe(s.refreshToken);
    hasPassword_ = true;
    const bool on = app().cfg.webConfig;
    note(on ? "Password changed" : "Password saved", false);
    if (!on) turn(true);
  }

  void syncWeb() {
    const bool on = app().cfg.webConfig;
    setSwitch(web_, on);
    std::string addr = "off";
    if (on && web::running())
      addr = wifiUp() ? "http://" + wifiIp() + ":" + std::to_string(web::kPort)
                      : std::string("No network: join one in the system's settings");
    else if (on)
      addr = "not running";
    setText(url_, addr);
    setText(pwLabel_, hasPassword_ ? "New page password (set)" : "Page password");
  }
#else
  void syncWeb() { setSwitch(web_, app().cfg.webConfig); }
#endif

  static void restore() {
    std::vector<backupstore::FileInfo> files;
    const backupstore::Result r = backupstore::listSd(files);
    if (!r.ok) {
      banner(r.message, true);
      return;
    }
    if (files.empty()) {
      banner(std::string("No backups in ") + board::backupPlaceName(), false);
      return;
    }
    std::vector<std::string> names;
    for (const auto& f : files) names.push_back(f.name);
    const int i = choose("Restore a backup", names);
    if (i < 0) return;
    if (!confirm("Restore " + names[i] + " and restart?", "Restore")) return;
    std::string yaml;
    backupstore::Result rr = backupstore::readSd(names[i], yaml);
    if (rr.ok) rr = backupstore::applyAndRestart(yaml);
    wipe(yaml);
    banner(rr.message, !rr.ok);
  }

  static void removeBackup() {
    std::vector<backupstore::FileInfo> files;
    const backupstore::Result r = backupstore::listSd(files);
    if (!r.ok) {
      banner(r.message, true);
      return;
    }
    if (files.empty()) {
      banner(std::string("No backups in ") + board::backupPlaceName(), false);
      return;
    }
    std::vector<std::string> names;
    for (const auto& f : files) names.push_back(f.name);
    const int i = choose("Delete a backup", names);
    if (i < 0) return;
    if (!confirm("Delete " + names[i] + "?", "Delete")) return;
    const backupstore::Result d = backupstore::deleteSd(names[i]);
    banner(d.message, !d.ok);
  }

  GtkWidget* root_;
  GtkWidget* body_;
  GtkWidget* status_;
  GtkWidget* grid_ = nullptr;
  int rows_ = 0;
  std::vector<std::pair<GtkWidget*, GtkWidget*>> statusLabels_;
  GtkWidget* theme_ = nullptr;
  GtkWidget* textSize_ = nullptr;
  GtkWidget* chatStyle_ = nullptr;
  GtkWidget* unreadFilter_ = nullptr;
  GtkWidget* volume_ = nullptr;
  GtkWidget* sound_ = nullptr;
  GtkWidget* zone_ = nullptr;
  GtkWidget* spell_ = nullptr;
  GtkWidget* web_ = nullptr;
#if RC_WEB_OPT_IN
  GtkWidget* url_ = nullptr;
  GtkWidget* password_ = nullptr;
  GtkWidget* pwLabel_ = nullptr;
  GtkWidget* note_ = nullptr;
  bool hasPassword_ = false;
#endif
  bool syncing_ = false;
  int64_t lastSync_ = 0;
};

}  // namespace

GAPP_PAGE(PageId::Settings, SettingsPage);

}  // namespace gapp
