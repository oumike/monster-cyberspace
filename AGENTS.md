# Monster for Cyberspace — agent instructions

Standalone ESP32 firmware client for [cyberspace.online](https://cyberspace.online),
a retro text-only social network. Milestone 1 is cIRC chat plus a device-served
web config page, on the Elecrow ThinkNode M9. The Seeed Wio Tracker L2 and
the LilyGO T-Deck Plus followed, then the Elecrow CrowPanel Advance 3.5" and
5.0", the LilyGO T-LoRa Pager, the LilyGO T-Deck Pro and the Attaky Mesh Deck
(all built, not yet tried on hardware; the Mesh Deck boots), and the Attaky
Cyber Deck Plus (contributed in PR #6; an early version was used on hardware by
its contributor). The M5Stack Cardputer ADV
(8 MB, no PSRAM, no Guilds) is built, not yet tried on hardware, and so is
the LilyGO T-Display P4 (ESP32-P4, AMOLED). The Tanmatsu (ESP32-P4,
keyboard) runs on hardware and is released and in the flasher. The M5Stack
CardputerZero (Raspberry Pi CM0, Linux) is the first Linux port: an app for
its launcher, packaged as a `.deb`, and runs on hardware; on a monitor its
desktop menu opens a GTK 3 desktop app from the same `.deb` (its hardware check passed). The M5Stack Tab5
(ESP32-P4, touch, optional Tab5 Keyboard) runs on hardware (ST7121
panel; its hardware check passed). More
boards and Cyberspace features come later.

- **Design spec:** `docs/superpowers/specs/2026-10-25-cyberspace-m9-circ-design.md`
- **Milestone 2 (C-Mail):** spec `docs/superpowers/specs/2026-10-25-cyberspace-m9-cmail-design.md`,
  plan `docs/superpowers/plans/2026-10-25-cyberspace-m9-cmail.md`.
- **Guilds:** spec `docs/superpowers/specs/2026-10-30-cyberspace-guilds-design.md`,
  plan `docs/superpowers/plans/2026-10-30-cyberspace-guilds.md`.
- **People (profiles, follow, poke):** spec
  `docs/superpowers/specs/2026-10-31-cyberspace-people-design.md`.
- **Milestone 3 (Feed):** spec `docs/superpowers/specs/2026-10-26-cyberspace-m9-feed-design.md`,
  plan `docs/superpowers/plans/2026-10-26-cyberspace-m9-feed.md`.
- **GPS time:** spec `docs/superpowers/specs/2026-10-26-cyberspace-gps-time-design.md`,
  plan `docs/superpowers/plans/2026-10-26-cyberspace-gps-time.md`.
- **Settings backup:** spec `docs/superpowers/specs/2026-10-26-cyberspace-backup-design.md`,
  plan `docs/superpowers/plans/2026-10-26-cyberspace-backup.md`.
- **Touch UI:** spec `docs/superpowers/specs/2026-10-26-cyberspace-touch-design.md`,
  plan `docs/superpowers/plans/2026-10-26-cyberspace-touch.md`.
- **T-Deck Plus:** spec `docs/superpowers/specs/2026-10-26-cyberspace-tdeck-plus-design.md`,
  plan `docs/superpowers/plans/2026-10-26-cyberspace-tdeck-plus.md`.
- **Mesh Deck:** survey `docs/superpowers/specs/2026-10-29-cyberspace-mesh-deck-design.md`,
  plan `docs/superpowers/plans/2026-10-29-cyberspace-mesh-deck.md`.
- **Attaky Cyber Deck Plus:** spec `docs/superpowers/specs/2026-11-01-cyberspace-cyber-deck-plus-design.md`,
  plan `docs/superpowers/plans/2026-11-01-cyberspace-cyber-deck-plus.md`.
- **M5Stack Cardputer ADV:** spec `docs/superpowers/specs/2026-11-01-cyberspace-cardputer-adv-design.md`,
  plan `docs/superpowers/plans/2026-11-01-cyberspace-cardputer-adv.md`.
- **LilyGO T-Display P4:** spec `docs/superpowers/specs/2026-11-02-cyberspace-tdisplay-p4-design.md`,
  plan `docs/superpowers/plans/2026-11-02-cyberspace-tdisplay-p4.md`.
- **Tanmatsu:** spec `docs/superpowers/specs/2026-11-04-cyberspace-tanmatsu-design.md`,
  plan `docs/superpowers/plans/2026-11-04-cyberspace-tanmatsu.md`.
- **LVGL UI:** spec `docs/superpowers/specs/2026-11-08-cyberspace-lvgl-ui-design.md`,
  plan `docs/superpowers/plans/2026-11-08-cyberspace-lvgl-ui.md`.
- **Chat style (IRC or Bubbles):** spec
  `docs/superpowers/specs/2026-11-09-cyberspace-chat-style-design.md`,
  plan `docs/superpowers/plans/2026-11-09-cyberspace-chat-style.md`.
- **Fuller profiles and Notes (issue #9, items 5 and 2):** spec
  `docs/superpowers/specs/2026-11-10-cyberspace-profiles-notes-design.md`,
  plan `docs/superpowers/plans/2026-11-10-cyberspace-profiles-notes.md`.
- **Search (issue #9 item 1):** spec
  `docs/superpowers/specs/2026-11-13-cyberspace-search-design.md`.
- **CardputerZero (Linux port):** spec
  `docs/superpowers/specs/2026-11-16-cyberspace-cardputer-zero-design.md`,
  plan `docs/superpowers/plans/2026-11-16-cyberspace-cardputer-zero.md`.
- **M5Stack Tab5:** spec `docs/superpowers/specs/2026-11-17-cyberspace-tab5-design.md`,
  plan `docs/superpowers/plans/2026-11-17-cyberspace-tab5.md`.
- **CardputerZero desktop window:** spec
  `docs/superpowers/specs/2026-11-18-cyberspace-cardputer-zero-desktop-design.md`,
  plan `docs/superpowers/plans/2026-11-18-cyberspace-cardputer-zero-desktop.md`
  (superseded on the device by the GTK app; the simulator keeps it).
- **CardputerZero GTK desktop app:** spec
  `docs/superpowers/specs/2026-12-08-cyberspace-gtk-desktop-design.md`.
- **Fluffy Generator (custom mascot):** spec
  `docs/superpowers/specs/2026-10-31-cyberspace-fluffy-generator-design.md`,
  plan `docs/superpowers/plans/2026-10-31-cyberspace-fluffy-generator.md`.
  The presets and default phrases have one source, `site/mascots.json`.
- **About (Settings):** spec `docs/superpowers/specs/2026-12-21-cyberspace-about-design.md`,
  plan `docs/superpowers/plans/2026-12-21-cyberspace-about.md`.
- **Sign up (login page):** spec `docs/superpowers/specs/2026-12-21-cyberspace-signup-design.md`,
  plan `docs/superpowers/plans/2026-12-21-cyberspace-signup.md`.
- **API 0.9.8 catch-up:** spec `docs/superpowers/specs/2026-12-25-cyberspace-api-098-design.md`,
  plan `docs/superpowers/plans/2026-12-25-cyberspace-api-098.md`.
- **API 1.0.0 catch-up:** spec `docs/superpowers/specs/2026-12-31-cyberspace-api-100-design.md`,
  plan `docs/superpowers/plans/2026-12-31-cyberspace-api-100.md`.
- **User guide:** `docs/USE.md`. **Testing and the live checklist:** `docs/TESTING.md`.
- **Implementation plan:** `docs/superpowers/plans/2026-10-25-cyberspace-m9-circ.md`.
  Work its tasks in order, tick each `- [ ]` box as you finish a step, and
  commit once per task. The plan's "Global Constraints" apply to every task.

## Hard rules

- **Never call the live Cyberspace API** (`api.cyberspace.online` or its
  Firebase RTDB) from tests, scripts, or an AI agent session. The API terms ban
  bots, scraping, and LLM-driven agents. Use the host-test fixtures. A human
  runs the live checklist in `docs/TESTING.md`. Reading the API docs
  (`https://api.cyberspace.online/docs.md`) is allowed: do it whenever API
  behaviour matters, without asking.
- Every write the firmware makes must come from a user's key press. No
  automation, and no automatic retries of sends.
- **No captive portal.** The setup AP (`Monster-Cyberspace-<BOARD>-Setup`,
  without `-Setup` when that passes 32 characters) is open unless a password
  is configured in web config. The page is served at
  `http://192.168.4.1`, with no DNS hijacking and nothing that pops up.
- Never log or store passwords, except that backup files
  (`docs/superpowers/specs/2026-10-26-cyberspace-backup-design.md`) deliberately
  contain the Wi-Fi, page and setup-AP passwords and the refresh token. Never
  log them, or tokens.
- **More boards are planned.** Keep Cyberspace logic board-agnostic: portable
  logic in `lib/core`, and hardware access outside `src/hal/` only through
  `src/hal/board.h`. Never include `src/hal/<board>/` headers elsewhere or
  hard-code panel size, pins or key codes.
- **Contributions** follow [CONTRIBUTING.md](CONTRIBUTING.md): sign off
  commits (`git commit -s`), an SPDX header on new source files, exact
  dependency versions. Only the maintainer and GitHub Actions push to `main`
  directly; an agent does so only when told to for that change.
- **Long-term idea, not to be built yet:** a LoRa gateway that bridges cIRC to
  other devices. It needs the Cyberspace operator's permission first (spec §12).

## Commands

```sh
pio test -e native          # host unit tests (lib/core)
pio test -e native_lv       # host tests for the LVGL UI (lib/lvui, test_lv_*)
PLATFORMIO_BUILD_FLAGS="-DRC_LV_LEAN=1 -DRC_LOW_MEM=1" pio test -e native_lv  # the same, built lean as the Cardputer ADV
node --test site/*.test.mjs # flasher site tests (not `node --test site/`)
python3 -m unittest discover -s tools -p 'test_*.py'  # tools/ tests (the PR checker)
python3 tools/pr_guidelines.py origin/main HEAD      # CI's CONTRIBUTING.md check, run locally
python3 tools/flash_headroom.py      # free app-slot space of each built env, tightest first (CI fails under 1 MiB)
pio run -e m9               # firmware
pio run -e wio_l2           # Seeed Wio Tracker L2 firmware
pio run -e tdeck            # LilyGO T-Deck Plus firmware
pio run -e crowpanel35      # Elecrow CrowPanel Advance 3.5" (crowpanel50: the 5.0")
pio run -e pager            # LilyGO T-LoRa Pager
pio run -e tdeck_pro        # LilyGO T-Deck Pro (e-paper)
pio run -e mesh_deck        # Attaky Mesh Deck
pio run -e cyber_deck_plus  # Attaky Cyber Deck Plus
pio run -e cardputer_adv    # M5Stack Cardputer ADV (8 MB, no PSRAM, no Guilds)
pio run -e tdisplay_p4      # LilyGO T-Display P4 (ESP32-P4, AMOLED)
pio run -e tanmatsu         # Tanmatsu (ESP32-P4, keyboard)
pio run -e tab5             # M5Stack Tab5 (ESP32-P4, touch, optional keyboard)
scripts/build-upload-monitor.sh m9   # flash + serial monitor (115200); -w for the Wio L2, -t for the T-Deck Plus, -3/-5 for the CrowPanels, -P for the Pager, -D for the T-Deck Pro, -M for the Mesh Deck, -K for the Cyber Deck Plus, -C for the Cardputer ADV, -4 for the T-Display P4, -T for the Tanmatsu, -b for the Tab5, -Z -H USER@HOST to build and install the CardputerZero .deb (-Z -B builds it only); --help for options
scripts/build-upload-monitor.sh -B   # build every firmware env, no device needed
scripts/screenshot.py PORT [--watch]  # PNG screenshots over the serial console (no device writes)
# demo build for screenshots, no network (never release): docs/BUILD.md "Screenshots"
PLATFORMIO_BUILD_DIR=.pio/demo PLATFORMIO_BUILD_FLAGS=-DRC_FAKE_API=1 pio run -e mesh_deck
scripts/release.sh --dist-only       # release images into dist/; releasing itself is the user's call (docs/BUILD.md)
scripts/build-cardputer-zero.sh [--deb]   # CardputerZero (aarch64, Docker container); --deb packages it into dist/
scripts/build-cardputer-zero.sh --install USER@HOST  # --deb, then installs it on that CardputerZero over SSH (only when asked)
scripts/build-cardputer-zero.sh --sim --fake  # its SDL2 simulator, demo build (the only way an agent runs it)
cd linux && cmake --preset sim && cmake --build --preset sim && ctest --preset sim  # Linux compat tests
# GTK desktop app demo (in the cp0 container; run it under Xvfb): cmake --preset cp0 -B build/cp0-gtkfake -DMC_FAKE_API=ON && cmake --build build/cp0-gtkfake --target monster-cyberspace-gtk
```

## Layout

`lib/core/` holds portable, Arduino-free logic with native tests in `test/`.
`lib/lvui/` is the LVGL 9.5 UI every board draws with (config
`lib/lvui/conf/lv_conf.h`; host tests `test/test_lv_*`, env `native_lv`). It
never includes `board.h` or Arduino. It holds the Terminus cell fonts and Noto
Emoji halves as `lv_font_t`s (`cell_font`, bold a 1 px smear), one style per
`Role` built from the theme (`styles`, `applyTheme`), the display (`display`: a
whole RGB565 frame drawn in direct mode, or a strip without PSRAM, pushed
through a `pushRows` callback; `frame()` for screenshots), the allocator
(`lv_init`: PSRAM, or internal RAM capped at `RC_LV_HEAP`), the pointer and
the key sink (`input`: views turn taps into the `KeyEvent`s screens' `onKey`
already takes), `ScreenHost` (`host`: builds a screen's tree beside the old one
and swaps only if it fit; without PSRAM the old tree goes first; out of memory
it shows "Out of memory" and retries once a second), the views (`views/`:
`TopBar`, `HintBar`, `CellText`, `ListBox`, `LogBox`, `EntryListBox`,
`TextBox`, `InputField`, `MenuOverlay`, `TileGrid`, `Keyboard`, `SymbolBox`,
`SpellBar`, `Banner`, `DrawerPanel`, `SideNavStrip`, `SliderBox`, `QrBox`,
`QrImage` (a QR grid made ahead of time, drawn as an image);
`RowGestures` gives lists and logs the tap map's drag and hold rules) and `TreeViews`
(`tree_views.h`: a screen's views on the heap only while its tree is up).
`RC_LV_LEAN` (on without PSRAM) leaves spans, label selection and the default
theme out of LVGL, and paints `LogBox` and `ListBox`: one object draws every
row, with the same pixels and taps. The views mirror the models in
`lib/core`'s `ui/widgets` (list, log, overlay, drawer, OSK …).
`src/ui/lv/` is the board glue (`board_glue`: `lvglBegin` hands lvui
`board::panelWidth`/`panelHeight`/`pushRows` and touch, a strip of
`RC_LV_STRIP_ROWS` rows and one tree at a time on boards without PSRAM, and an
assert handler that logs and aborts; `lvglResize` follows a rotation).
Screens in `src/screens/` `build` their tree, `update` it each frame and
`sync` their views; `router` owns the `ScreenHost`. `src/app/ui_task.cpp`
runs the frame: events, touch, keys, `update`, `lv_timer_handler`, then the
taps the views queued, through `handleKey`. Its global layers (banner, symbol
tray, docked keyboard, F10 help, screensaver) sit on
`lv_layer_top()`, most made on first use.
`src/` holds networking, tasks, screens, and the web server; each board's HAL
sits behind `src/hal/board.h` in `src/hal/<board>/` (boards return portable
keys from `board::pollKey`). M9 hardware references live in the sibling
projects `../../camillia/camillia-mt/src/hal/hw_m9.h` and `../../rhino-moshi/firmware/`.
`src/hal/wio_l2/` is the Seeed Wio Tracker L2, ported from
`../../camillia/camillia-mt` (`src/hal/hw_wio_tracker_l2.h`, `wio_tracker_l2_io.cpp`)
and `../../platy/platy-aprs/src/hal/` (`pins_wio_l2.h`, `wio_l2_io.cpp`, `audio.cpp`).
`src/hal/tdeck/` is the LilyGO T-Deck Plus (from camillia-mt's `hw_tdeck.h`). It
reuses the M9's `st7789` and the Wio's `gt911` drivers through config structs,
and sets the `hasKeyboard`, `backspaceIsBack` and `anyInputWakes` flags; its
input rules (`keymap_tdeck`, `backspace`, `click_timer`) live in `lib/core`.
`src/hal/crowpanel/` is the Elecrow CrowPanel Advance 3.5" (ILI9488 through
LovyanGFX, SD, optional GPS) and 5.0" (800x480 RGB through ESP-IDF's
`esp_lcd`, rotated in software; backlight and touch reset on a PCA9557 or a
board MCU, probed at boot), from camillia-mt's `hw_crowpanel_35.h`,
`hw_crowpanel_50.h` and `crowpanel_50_display.h`. Both reuse the `gt911`
driver and are touch only, with no buttons, battery sense, buzzer or RTC.
`src/hal/pager/` is the LilyGO T-LoRa Pager (from camillia-mt's pager HAL):
an ST7796 480x222 through the shared `st7789` driver (offsets and an init
list in its `Config`), an XL9555 expander for power rails, a TCA8418
keyboard, the side wheel as Up/Down, the Wio's `es8311` speaker driver,
BQ25896 battery, PCF85063 RTC, GPS and SD. No touch; its input rules
(`keymap_pager`, `rotary`) live in `lib/core`.
`src/hal/tdeck_pro/` is the LilyGO T-Deck Pro (from camillia-mt's
`hw_tdeck_pro.h`/`tdeck_pro_display.h` and platy-aprs's `display_eink.cpp`,
`tdeck_pro_io.cpp`): a GDEQ031T10 240x320 e-paper through GxEPD2, with frames
packed to 1 bit and refresh timing by `ui/eink` in `lib/core`; a TCA8418
keyboard (`keymap_tdeck_pro`), raw CST328/CST3530 touch, the side button as
ScreenOff, BQ27220/BQ25896 battery, GPS and SD. `board::eink()` makes the app
use `paperTheme()` (outlined selections, `Theme::outlined`), hide the Theme
item, and keep the splash cursor and screensaver still.
`src/hal/attaky/` is the Attaky Core both Attaky decks share
(`pins_attaky_core.h`, `attaky_core.{h,cpp}`: panel pins, bus recovery, the
AW9523 front expander and keyboard module, FT6636, MAX17048, LEDs).
`src/hal/mesh_deck/` is the Attaky Mesh Deck 1.0 (from camillia-mt's
`hw_mesh_deck.h` and platy-aprs's `mesh_deck_io.cpp`, `pins_mesh_deck.h`; its
GPS and SX1262 sleep, the rest through `src/hal/attaky/`): an
ST7789 through the shared `st7789` driver (MADCTL 0xA0, panel mounted 180°),
FT6636 touch, the AW9523 front buttons (`MeshDeckPad`) and keyboard module
(`MeshDeckKeys`, both in `input/keymap_mesh_deck`), MAX17048 gauge and GPS; no
RTC, SD or buzzer. The LoRa module's SX1262, when fitted, is unused: `radioSleep()`
puts it to sleep at boot (awake, it whines). Console: UART0 (CH340). Its RGB LEDs are the notification
light (`board::hasNotifyLight`/`notifyLight`; the blinker, colours and
timeouts in `ui/notify_light`, settings `notifyLight`/`notifyTimeoutSecs`):
the front LED for rooms and mentions, and while each keyboard half is fitted
its LED for C-Mail (left) and the Feed (right) (`board::cmailLight`/`feedLight`,
`attaky_core::setFrontLed`/`setKbLed`); the Cyber Deck Plus lights all together.
`src/hal/cyber_deck_plus/` is the Attaky Cyber Deck Plus 1.0 (PR #6, from the
Attaky "cyberdeck plus 1.0" datasheet): the Mesh Deck's Core through
`src/hal/attaky/`, plus a gamepad of two TCA9555s at 0x22/0x26
(`CyberDeckGamepad` in `input/keymap_cyber_deck`: D-pad arrows, A Select, B and
L1 Back, holds as the Core's), Media I/O's NS4168 amplifier on I2S
(IO17/18/21; the channel idles after 1 s of silence) and microSD over 1-bit
SDMMC. No GPS, LoRa or RTC; `wakeHint()` is R2.
With `RC_LOW_MEM` the room log keeps no laid-out lines: it indexes
which message each line belongs to and lays out only what is on screen,
drawing each line as it comes (`LogView::beginLines`, `layoutRoomEach`), and
`loadOlder` stops below 68 KB free. `RC_FEAT_CIRC=0` (no rooms) still exists
for a board that wants the rest without them.
`src/hal/cardputer_adv/` is the M5Stack Cardputer ADV (ESP32-S3FN8, 8 MB, no
PSRAM; `partitions_8mb.csv`: one factory app, `nvs` at 0x7D0000): an ST7789
240x135 through the shared `st7789` driver (MADCTL 0x60, offsets col 40 /
row 53), a TCA8418 keyboard (`CardputerKeys` in `input/keymap_cardputer_adv`:
Fn+; . , / arrows, plain ones outside text fields; ` leaves a text field, else Back; Fn+Backspace Home), the Wio's `es8311` driver
clocked from BCLK (`mclkFromBclk`), battery ADC and SD; no touch, RTC or GPS.
Text is fixed at Compact 6x12 (`board::fixedTextSize`; Text size hidden in
Settings and web config). Feature flags in `lib/core/src/feature_flags.h`
(`RC_FEAT_CIRC`/`CMAIL`/`FEED`/`GUILDS`/`PEOPLE`/`UNREAD`/`SPELL`/`EMOJI`/`OTA`/`MASCOT`,
all 1 by default; `RC_FEAT_ENTRIES`/`COMPOSER` follow): there `GUILDS`,
`SPELL`, `EMOJI`, `OTA` and `MASCOT` are 0, so it has cIRC, C-Mail, the Feed,
People and Unread, and a wide emoji draws `?`. Unread's Home count is
`countUnread()` (no copies, it runs every frame) and its screen rebuilds its
rows only when the count changes or once a second. `RC_MONO_CELLS` (default `RC_LOW_MEM`) is 0 so
it keeps colour; `src/sys/string_instances.cpp` keeps Matter/BLE out of the
link. `NO_OTA_ENVS` in `scripts/release.sh` ships it a factory image only,
and the flasher hides Make your Fluffy and Phrases for it. It draws LVGL
lean (`RC_LV_LEAN`): a 4-row strip (`RC_LV_STRIP_ROWS`), one screen tree at a
time, the room log and lists painted, LVGL capped at `RC_LV_HEAP` (48 KB) of
internal RAM, and no screenshots (no frame). Every 30 s its console prints a
`[mem]` line: internal free, largest block and minimum, the UI stack's
headroom, and LVGL's use and peak against its budget.
`src/hal/tdisplay_p4/` is the LilyGO T-Display P4 with the 4.1" AMOLED (ESP32-P4,
`esp32p4_es`, 32 MB PSRAM; ported from `../../wadamesh` `variants/tdisplay_p4/`,
pins as camillia-mt's `hw_tdisplay_p4.h`): an XL9535 expander at 0x20 on Wire
7/8 (`io_xl9535`; rails, resets, GPS wake bit 9, C6 enable, SD power), the
RM69A10 over MIPI-DSI (`esp_lcd_rm69a10`, `panel_rm69a10`) whose native
568x1232 frame the UI fills at 2x as a 284x616 panel (`ui/scale2x`), GT9895
touch, the clip-on keyboard expansion (`keyboard_tdisplay_p4`: XL9555 +
TCA8418 on Wire1 46/45, found once in `board::begin()`; `TdisplayP4Keys` in
`input/keymap_tdisplay_p4`, F11 steps the light, `Action::KbLightStep`,
`nextKbLight`), the ES8311 speaker through the Wio's `es8311` driver (44.1 kHz,
`wire`/`tryLock` config) and the AW86224 haptic driver (`haptic_aw86224`, on
its own task) and the accelerometer (`imu_tdisplay_p4`: ICM20948, or QMI8658 on
later boards; Auto orientation as the Tab5's, without the keyboard) taking
turns on Wire1 20/21 (`i2c1_tdisplay_p4`), GPS, PCF8563
RTC, BQ27220 gauge and 4-bit SD mounted with ESP-IDF's
`esp_vfs_fat_sdmmc_mount` (Arduino `SD_MMC` drives GPIO45, the keyboard's SCL)
in `peripherals_tdisplay_p4.cpp`. Rotation 1, portrait, is its first-boot
default (`board::defaultRotation()`); with the keyboard fitted it locks to
rotation 2 (landscape above the keys) and leaves the saved one alone. The UI
is drawn `CORNER_INSET` (16 px) in from every edge, clear of the rounded corners.
`board::hasHaptic`/`haptic` drive tap (`ui/haptics` `tapBuzz`, 15 ms) and alert
(120 ms) buzzes, switched by settings `tapVibrate`/`alertVibrate`. Wi-Fi goes
through the on-board ESP32-C6 running ESP-Hosted 2.12.13 (docs/BUILD.md);
P4 OTA never updates the C6. Its ROM loads the bootloader from 0x2000
(`env_boot_offset` in `scripts/release.sh`).
`src/hal/tanmatsu/` is the Nicolai Electronics Tanmatsu (ESP32-P4 `esp32p4_es`,
32 MB PSRAM; from wadamesh's `tanmatsu/` and its badge-bsp, tanmatsu_coprocessor,
mipi_dsi_abstraction and es8156 components). Standalone: the image replaces the
Tanmatsu launcher. A CH32V203 coprocessor at 0x5F on Wire 9/10
(`coproc_tanmatsu`, one mutex for every I2C user) owns the keyboard (9-byte
bitfield, `TanmatsuKeys` in `input/keymap_tanmatsu`: held modifiers, AltGr
layer, F1–F6 and Fn+F1/F4/F5, Meta tapped for Home), display and keyboard
backlights, six RGB LEDs (LED 2 the notification light, LEDs 4 and 5 ("A", "B")
C-Mail's and the Feed's (`board::cmailLight`/`feedLight`), LED 0 lit dim green
since manual mode stops the power LED), the power button (unused; volume down is ScreenOff), the C6's
power, battery and RTC. The ST7701 480x800 over MIPI-DSI (`panel_st7701`) is
drawn at 2x as a 400x240 landscape panel (`ui/scale2x`, `PANEL_ROTATION`);
no touch, no rotation. Wi-Fi is the C6's own esp-hosted-tanmatsu image,
restarted through the coprocessor before `hostedSetPins`. ES8156 speaker
(`audio_es8156`, own task, amplifier on only around a beep), SD_MMC 4-bit,
no GPS. `board::functionKeys()` gives the F10 help its own table. Released
and in the flasher since 2026-11-04.
`src/hal/tab5/` is the M5Stack Tab5 (ESP32-P4 `esp32p4_es`, 32 MB PSRAM; from
M5GFX, M5Unified and M5's Tab5 and Tab5 Keyboard sources): two PI4IOE5V6408
expanders at 0x43/0x44 on Wire 31/32 (`io_tab5`: resets, speaker amplifier,
C6 power, charger), a 720x1280 MIPI-DSI panel, ST7123, ST7121 or ILI9881C by
revision, found through its touch controller (`touch_tab5::detect`) and
started from M5GFX's init lists (`panel_tab5`, `panel_tab5_init.h`), drawn at
2x as a 360x640 panel in four rotations (`ui/scale2x`); ST7123/ST7121 touch at
0x55 or the shared `gt911`. The Tab5 Keyboard on Wire1 0/1 at 0x6D
(`keyboard_tab5`, Normal mode: one byte per key change; `Tab5Keys` in
`input/keymap_tab5` applies Aa, Sym, Ctrl and Alt+digit F-keys), found at
boot: it locks the rotation to landscape (rotation 2, `kKeyboardRotation`)
and turns on `hasKeyboard`, `hasKeys` and `backspaceIsBack`; its LED 0 shows Aa, LED 1 is the notification light.
Without it the Tab5 is a touch board (double tap wakes). ES8388 speaker
(`audio_es8388`), INA226 battery (`rc::tab5BatteryPercent`), RX8130 RTC
(remapped to the PCF8563 layout), SD through ESP-IDF with LDO 4, no GPS.
A BMI270 accelerometer (`imu_tab5`, Bosch's config blob in `bmi270_config.h`,
BSD-3-Clause) gives `board::hasTilt`/`readTilt` without the keyboard:
Orientation's Auto (setting `autoRotate`, NVS `autorot`, default on) turns
the panel through `ui/tilt_rotate` in `ui_task`; a fixed pick locks it.
Wi-Fi is the C6's factory ESP-Hosted image, power-cycled before
`hostedSetPins`; restarts go through the RTC watchdog as on the other P4s.
`linux/` is the Linux build (CMake, `CMakePresets.json`: `cp0` for the
M5Stack CardputerZero, `sim` for the SDL2 desktop simulator). It compiles
`lib/core`, `lib/lvui` and `src/` unchanged except a few `RC_LINUX` guards,
through shims for the Arduino, FreeRTOS and ESP-IDF calls the app makes
(`linux/compat/`: `Preferences` as files in `~/.config/monster-cyberspace`,
`fs::FS` rooted at `~/monster-cyberspace` and mounted at
`/monster-cyberspace`, `esp_http_server` on port 8765) and Linux versions of
the ESP-only files (`linux/replace/`: `main()`, curl HTTPS and SSE, Wi-Fi
status, clock, mascot file). Its CTest suite is `linux/tests/`.
`RC_FEAT_WIFI_MGMT=0` drops the setup AP and Wi-Fi screens, and
`RC_WEB_OPT_IN=1` makes web config an opt-in with a required password
(`src/screens/web_config.cpp`). `src/hal/cardputer_zero/` is the device HAL
(fbdev, raw evdev without a grab so the launcher sees a long Esc, battery and
backlight sysfs, a PulseAudio beep with ALSA as fallback); `src/hal/linux_sim/` the simulator's; both build
`flags_cardputer_zero.cpp` and use `lib/core`'s `input/keymap_cardputer_zero`.
`scripts/build-cardputer-zero.sh` builds the device in a Debian trixie arm64
container (`linux/docker/Dockerfile`; `--deb` packages it with CPack into
`dist/`), or the simulator with `--sim`. Never copy the repo into a container
(`.pio-core` alone fills the disk): bind-mount it.
On the Raspberry Pi desktop (`WAYLAND_DISPLAY`/`DISPLAY` set, or
`MONSTER_DISPLAY=window`) the `cp0` binary execs `monster-cyberspace-gtk`
from its own directory (before taking the lock) instead of using the LCD;
the LCD build links no SDL2. The GTK app (`linux/gtk/`, GTK 3, target
`monster-cyberspace-gtk`, built with `MC_GTK`: required on `cp0`, skipped on
`sim` without GTK) is a native window over the same workers, stores,
settings and web config, with no LVGL or `src/screens/`: `main_gtk` runs the
app's tasks, `src/hal/gtk/board_gtk` the board, `ui_shim` stands in for the router and
`ui_task` calls the rest of `src/` makes (built with `RC_UI_GTK`), and
`gapp` is the frame (status bar, banner, sidebar of sections with counts,
a `GtkStack` page stack, dialogs, popup menus, theme CSS from `rc::Theme`
with Terminus). Pages in `linux/gtk/pages/` register with `GAPP_PAGE(id, Type)`
and get `show`/`hide`/`onEvent`/`tick`/`restyle`/`canLeave` (unsent text asks
before a user Back or section change, `userBack`/`userSection`); `GAPP_LISTENER`
hooks see every event before the top page. `views` has `LogView` (a
`GtkTextView` log, laid out by `lib/core` as rooms are), `RowList` and
`SlidePanel` (the sections and a room's users dock while there's room and
fold behind **≡** or a tab when the window is narrow; button rows are
`flowBar`s that wrap, so the window shrinks to about 320 px). The
simulator keeps the old LVGL desktop window (`src/hal/linux_sim/`: `sdl_window`,
`sdl_keys`, `desktop_mode`; Zoom, `board::homeStatus`). Both binaries lock
`~/.config/monster-cyberspace/.lock` so one copy runs.
The `.deb` ships a desktop menu entry in `/usr/share/monster-cyberspace/`
(the store allows nothing in `usr/share/applications`), which runs
`monster-cyberspace-gtk`; each start of either binary copies it to
`~/.local/share/applications` (`installMenuEntryForUser`). The deb depends on
libcurl, ALSA and GTK 3 and recommends `fonts-terminus-otb`.
Touch: `ui_task` reads one sample a frame for LVGL's pointer and for
`lib/core`'s edge swipes (`input/gestures`: Back, Options). The views hit-test
their own rows and buttons and queue the same `KeyEvent`s the grid's tap map
gave; `ui_task` runs them through `handleKey` after `lv_timer_handler`, and
docks the `Keyboard` (the `Osk` layouts) below a screen that takes text, whose
root shrinks above it. On touch boards without a keyboard or keys the status
bar is 1.5 rows tall in the big font (`lvui::touchHeader`); where
`board::tallTouchBar()` (the Tab5) it is 2 rows tall and stays with a
keyboard fitted (`lvui::touchHeader(ts, tall)`). On every touch board `‹`
covers the title up to the status icons and `⋯` covers the icons. `ui/tap_map` and
`input/touch_resolve` stay in `lib/core`. Boards without
touch make no pointer.

## Progress (hand-off from Claude Code, 2026-10-25)

Work is on **`main`** at https://github.com/oumike/monster-cyberspace. All 22 tasks of the M1 plan, all 6 of the
M2 (C-Mail) plan and all 12 of the M3 (Feed) plan are done and committed, with
their boxes ticked. The room-screen, C-Mail, web config and Feed (`m9_fake`)
hardware checks passed on the device (2026-10-26).
Also done since: themes (Default / Black & white / White & black plus
cyberspace.online's twelve, Dark … Top8, then our Bubblegum Dark, Top8 Dark, Sepia Dark and C64 Dark, from the site's colours; picked in a
Settings box and web config; saved by index, so append new ones), and the Wio Tracker L2 HAL with env `wio_l2`
(bring-up only, untested on hardware).
All 8 tasks of the GPS time plan are done and committed: NTP, GPS and RTC
clock sources (`src/app/time_service.cpp`), the GPS powering itself off,
the offline automatic time zone, the NTP server field, and the gps, time and
zone lines in Settings and web config (built without flashing).
All 8 tasks of the backup plan are done and committed: backup YAML in
`lib/core/src/config/`, SD access in the HAL (mounted per operation, the card
is removable), `src/store/backup_store.cpp`, Settings/Setup items and the web
Backup section (built without flashing).
All 12 tasks of the touch plan are done and committed: gestures, tap map,
`Overlay` menus, touch status bar and Home tiles, the docked on-screen
keyboard and four orientations (built without flashing).
All 7 tasks of the T-Deck Plus plan are done and committed: shared panel and
touch drivers, keyboard, Backspace-as-Back, any-input wake, trackball, GPS,
battery, speaker and SD, with env `tdeck` (built without flashing;
`PANEL_MADCTL` and `TOUCH_ROT` await the hardware check).
The CrowPanel Advance 3.5" and 5.0" HALs (envs `crowpanel35`, `crowpanel50`)
were added on 2026-10-27 (built without flashing; the 5.0"'s portrait
direction and both touch mappings await the hardware check).
The scripted fake-API builds (`*_fake` envs) were removed on 2026-10-27 at
the user's request; every firmware env talks to the real API. The fake
sources came back on 2026-10-29 as an unreleased demo build for screenshots
(`RC_FAKE_API` through `PLATFORMIO_BUILD_FLAGS`, no env), driven with the
console's `key`/`type` commands.
The LilyGO T-LoRa Pager HAL (env `pager`) was added on 2026-10-27 (built
without flashing; `PANEL_MADCTL` and the row offset await the hardware
check; the wheel direction was flipped after a hardware check on 2026-10-28).
The LilyGO T-Deck Pro HAL (env `tdeck_pro`) was added on 2026-10-28 (built
without flashing).
The Attaky Mesh Deck HAL (env `mesh_deck`) and the notification light were
added on 2026-10-29 (flashed: it boots and finds touch, gauge and keyboard;
the panel, touch mapping, keys and LEDs await the hardware check).
**Still open:** the unticked items under "Open hardware checks" in
`docs/TESTING.md` (themes, device Settings, touch UI, LVGL UI, Wio L2, T-Deck Plus, CrowPanels, Pager, T-Deck Pro, Mesh Deck, Cyber Deck Plus, Cardputer ADV, T-Display P4, Tanmatsu, GPS time, API
assumptions, settings backup, OTA, Fluffy Generator), then the human live checklist on the `m9` build.
CI (`.github/workflows/build.yml`) runs on GitHub.
OTA updates were added on 2026-10-28 (built without flashing): signed images
straight from GitHub releases over HTTPS (`src/app/ota_service.cpp`,
`lib/core/src/ota/`), and `partitions_16mb.csv` moves NVS past the app slots
so installs keep settings (`src/store/nvs_migrate.cpp`; docs/BUILD.md).
The T-Deck Pro (env `tdeck_pro`, e-paper) uses the touch-only paradigm plus a
▲ ● ▼ side strip on list screens (`board::sideNav()`, `ui/widgets/side_nav`);
its and the T-Deck Plus's mic key opens the emoji tray (`board::textEntry`).
A browser flasher (GitHub Pages, `site/`, `.github/workflows/pages.yml`)
serves the latest release (docs/BUILD.md).
Guilds were added on 2026-10-30 (built without flashing): browse, threads,
info, members, join, leave, make my guild, new thread and alerts, opened by
the M9's Map button or Home.
People were added on 2026-10-31 (not built yet): profiles, follow, unfollow,
poke and a user's entries, opened from rooms, conversations, entries and
guild members (`lib/core/src/people/`, `src/app/people_worker.cpp`,
`src/screens/profile.cpp`). Block and mute came with API 1.0.0.
My profile was added on 2026-11-01 (branch `my-profile`, its own PR and
release): a Home **Profile** tile and row (with People) opening your own
profile, whose Entries lists your posts; with eight tiles Unread no longer
spans the top row (`ui/home_items` `homeSpanFirst`).
Unread (issue #3) was added on 2026-10-31 (not built yet): one screen of unread
C-Mail, mentions and Feed notices, newest first (`ui/unread_inbox`,
`src/screens/notifications.cpp`, `router::goFrom` for Back), from Home on every board.
The Attaky Cyber Deck Plus (env `cyber_deck_plus`) came in PR #6 on
2026-11-01 with three app changes for every board: a pinned "+ New entry" row
first in the Feed, the connection state reaching live with no room open (and
staying offline while signed out), and Tab opening the entry menu; plus
Friends (device-only; removed on 2026-11-03 to stay in line with
cyberspace.online). Home's Following item lists Feed entries by people you
follow (`FeedListScreen::Kind::Following`); since API 1.0.0 it reads the
Feed's Following tab (`CmdType::OpenFeedTab`). The maintainer review moved the Core code both
Attaky decks share into `src/hal/attaky/`; the Mesh Deck and Cyber Deck Plus
hardware checks are open (docs/TESTING.md).
The Fluffy Generator was added on 2026-10-31 (built without flashing; the
T-Deck Plus hardware check and the flasher browser check are open): custom
mascot art and phrases in a 4 KB `mascot` partition at 0xcb0000
(`lib/core/src/mascot/`, `src/store/mascot_store.cpp`), set from the
flasher's Make your Fluffy and Phrases modals or web config's Mascot section.
The M5Stack Cardputer ADV (env `cardputer_adv`) was added on 2026-11-01
(built without flashing; RAM 61,368 B, flash 1,953,452 B then; 68,904 B and
2,435,424 B with the LVGL UI): compile-time
feature flags (`lib/core/src/feature_flags.h`) cut it to cIRC rooms, with no OTA
or mascot partition. Its panel offsets, ES8311 clock, push speed, key map and
TLS heap headroom await the hardware check (docs/TESTING.md).
The LilyGO T-Display P4 (env `tdisplay_p4`) was added on 2026-11-02 (built
without flashing): portrait, landscape, or landscape with the keyboard
expansion; tap and alert vibration settings (`tapVibrate`/`alertVibrate`, shown
only where `board::hasHaptic()`). Its panel, touch axes, keyboard, haptics,
speaker, C6 Wi-Fi, GPS, RTC, gauge and SD await the hardware check
(docs/TESTING.md). Also on 2026-11-02: the T-Deck Pro draws 6 px in from the
left (`PANEL_LEFT_INSET` in `pins_tdeck_pro.h`, `packMono` x0) so the bezel
doesn't cover text; its check is open too.
The Tanmatsu (env `tanmatsu`) was added on 2026-11-04 (built without
flashing): landscape at 2x with its keyboard. It runs on hardware; brightness,
LED and status-light settings followed, and it joined releases and the
flasher the same day. The rest of its hardware check is open (docs/TESTING.md).
The LVGL UI was done on 2026-11-08 on branch `lvgl-ui` (built without
flashing; all 16 plan tasks): every board draws with LVGL 9.5
through `lib/lvui` and `src/ui/lv`, with the same screens, keys, touch, themes
and Terminus fonts; the grid renderer, `draw.h` and every screen's `render`
are gone (the Xteink X4, which kept a frozen copy, was dropped on
2026-12-11). Static RAM
grew by about 1.4 KB on the M9 (68,916 B) and the T-Deck Plus (69,868 B); the
Cardputer ADV is at 68,904 B (main 67,760 B), and a device model of its
static RAM plus UI heap with Home or a room open puts it 3–5 KB under main's.
The "LVGL UI" hardware check in docs/TESTING.md is open, the Cardputer's
`[mem]` reading with it.
Chat style (IRC or Bubbles) was added on 2026-11-09 for 2.1.0 (built without
flashing): Settings and web config pick it (NVS `cstyle`, backup
`chatStyle`); in Bubbles, rooms, C-Mail and entry replies lay out as messenger
bubbles (`DisplayLine::bubble*` from `layoutRoomEach`, fill
`rc::bubbleFill`), which `lvui::LogBox` draws in both its object and painted
modes. Its hardware check in docs/TESTING.md is open.
Fuller profiles and Notes (issue #9, items 5 and 2) were added on 2026-11-10
(built without flashing): a profile's Replies and Guilds lists and your own
Edit profile (`src/screens/user_lists.cpp`, `profile_edit.cpp`,
`lib/core/src/people/profile_edit`), and Notes from Home (`RC_FEAT_NOTES`,
default `RC_FEAT_FEED`, 0 on the Cardputer ADV): list, read, write,
history and delete (`src/screens/notes.cpp`, `lib/core/src/notes/`,
`src/store/locked_notes`, commands on `FeedWorker`). Their hardware check in
docs/TESTING.md is open.
Editing your own entries and replies (issue #9 item 3) was added on
2026-11-11 (built without flashing): Edit in an entry's and a reply's menu
while `feed/compose` `editWindowOpen` (5 minutes; the API allows supporters
only). Entries edit in the Composer (`composerEditEntry`, PATCH JSON from
`entryPatchJson`), replies in the Entry screen's input line
(`editReplyId_`); `CmdType::EditEntry`/`EditReply` on `FeedWorker`,
`EvtType::EntryEdited`, `makeEditLimiter` (5 a minute, 30 a day). Its
hardware check in docs/TESTING.md is open.
More Unread notification types (issue #9 item 4) were added on 2026-11-11
(built without flashing): new followers, pokes, bookmarks and new entries by
people you follow (`new_post_following`/`new_post_friend`), described by
`ui/notice_text` (`describeNotice`); followers and pokes are `UnreadKind::People`
rows that open the profile and send `CmdType::MarkNoticeRead`. Settings and
web config's Unread shows (`UnreadFilter`, NVS `unrflt`, backup
`unreadFilter`) picks All or Replies & mentions; `FeedState::unreadFilter`
hands it to the poll (`noticeTypes`). Its hardware check is open.
Slash commands (issue #9 item 6) were added on 2026-11-12 (built without
flashing; spec `docs/superpowers/specs/2026-11-12-cyberspace-slash-programs-design.md`):
`/` on an empty line in a room or conversation opens a filtered list of
commands with hints (`ui/widgets/palette`: `paletteMatches`, `paletteInsert`;
`RoomScreen::slash_`); the commands button (`Action::Palette`) opens the room
menu, and the symbol tray's **commands…** types `/`
(`Screen::paletteTypesSlash`). C-Mail sends show `/help`'s reply as rooms do.
Item 7 (guild badge) already existed as Make my guild. Its hardware check is open.
Programs (issue #9 item 8) were added on 2026-11-12 (built without flashing):
a read-only gallery from Home (`RC_FEAT_PROGRAMS`, default `RC_FEAT_FEED`, 0
with `RC_LOW_MEM`): the list and one program's source with its releases
(`src/screens/programs.cpp`, `lib/core/src/programs/`, `src/store/locked_programs`,
commands on `FeedWorker`). Source shows unwrapped through `TextView`'s code
mode (`setCode`, `left`/`right`), cut at 32 KB; wasm shows its size. Its
hardware check in docs/TESTING.md is open.
Search (issue #9 item 1) was added on 2026-11-13 (built without flashing;
spec `docs/superpowers/specs/2026-11-13-cyberspace-search-design.md`): Home's
Search, just above Settings (`RC_FEAT_SEARCH`, `RC_FEAT_PEOPLE &&
RC_FEAT_ENTRIES`, 0 with `RC_LOW_MEM`), a query line and People, Entries and
Replies groups under dim headings (`ItemTone::Dim`, skipped by the cursor),
each group's **More…** opening a paged list (`src/screens/search.cpp`,
`lib/core/src/search/`, `src/store/locked_search`, `CmdType::Search`/
`SearchMore`/`CloseSearch` on `FeedWorker`). Only a key press searches; no
device-side limiter (user decision). Its hardware check in docs/TESTING.md is open.
The CardputerZero Linux port was added on 2026-11-16 (plan
`docs/superpowers/plans/2026-11-16-cyberspace-cardputer-zero.md`, all 10
tasks): every feature but OTA, an aarch64 `.deb` for M5's
APPLaunch launcher (binary in `/usr/share/APPLaunch/bin/`, no maintainer
scripts), `release.sh`'s `LINUX_TARGETS`, `release.yml`'s `linux` job and
`.github/workflows/linux.yml`. The simulator's demo build is the only way an
agent runs the app. Task 10, its hardware check in docs/TESTING.md, passed
on the device on 2026-11-17.
The M5Stack Tab5 (env `tab5`) was added on 2026-11-17 (plan
`docs/superpowers/plans/2026-11-17-cyberspace-tab5.md`; built without
flashing): released and in the flasher from the start. On 2026-11-17 a unit
with the ST7121 panel booted, drew and took touch in all four rotations, after
fixes: the touch report read in full (every slot, else it stays latched), a
factory-style touch reset, system I2C at 100 kHz, the ST7121 at 965 Mbps with
SWRESET first, and screen off driving the backlight only. Its whole
hardware check in docs/TESTING.md passed on 2026-11-18.
The CardputerZero desktop window was added on 2026-11-18 (spec
`docs/superpowers/specs/2026-11-18-cyberspace-cardputer-zero-desktop-design.md`,
plan `docs/superpowers/plans/2026-11-18-cyberspace-cardputer-zero-desktop.md`,
all 6 tasks; built, run in the simulator, not yet tried on a monitor).
On the device it was replaced on 2026-12-08 by the GTK 3 desktop app
(`monster-cyberspace-gtk`, `linux/gtk/`, every feature, in the same `.deb`;
spec `docs/superpowers/specs/2026-12-08-cyberspace-gtk-desktop-design.md`):
built in the container, its demo run under Xvfb; its hardware check in
docs/TESTING.md is open.
Home's touch layout changed on 2026-11-19 (issue #13; built for the Tab5):
two columns of one-line buttons, one size (`rc::homeButtons`, in px), the
left against the left edge with right-aligned text and the right mirrored,
6 px apart, with double the padding above and below the label where
that still fits (`padY`, tried first by `lvui::homeFit`); no count lines, and a button with something unread is filled in
`selectBg` (a 2 px outline on outlined themes). Unread no longer spans a row
there (`homeSpanFirst` and `homeLayout` remain in `lib/core`); the
scrolling column (`homeColumn`) is still the fallback.
Settings' status lines (`src/screens/status_lines.{h,cpp}`: `statusFields`,
`layoutStatus`) move to Home where `board::homeStatus()` (default false; the
Tab5, Tanmatsu and Wio L2, and the T-Display P4 and CrowPanels in
landscape): between the button columns, below them where the middle is
under 24 cells (Fluffy, `drawMascot`, then fills the middle if it fits), or
right of the fields and menu in list mode. When the middle holds neither
(no `homeStatus`, or no room for Fluffy) `rc::widenHomeButtons` stretches the
side buttons to meet `kHomeGapPx` apart. Settings then leaves them out
(`homeShowsStatus()`), so they are never in both. Where `board::systemStatus()` (the
system's status bar shows the clock, Wi-Fi and battery: iPhone, iPad, Mac)
`statusFields` keeps only config (if any; Home's divider goes with no lines
above it), `syncStatus` leaves the
top bar's Wi-Fi bars (`wifiBars = -1`), battery and clock out, and Settings
has no Wi-Fi or Time zone. `board::largerText()` moves every text size a rung up
`rc::textRung`'s ladder (`rc::rungCell`, `lvui::rungFont`): Compact 10x18,
Comfortable 12x24, Large 16x28 (8x14 drawn 2x2). Under them a `─` divider
and the Unread rows (`HomeScreen::syncAside`, a `ListBox` with
`ListId::Aside`; a tap opens the item through `openUnread`, shared with
`NotificationsScreen`). There `tiles()` and `listItems()` drop Unread, Messages
spans the top row (`homeButtons` `spanFirst`, `HomeButtons::side`;
arrows by position, `buttonMove`), and
the buttons and unread rows sit on `page_`, drawn `pageTop_` rows up: drags
(Up/Down from the `TileGrid`, whose `bg` then covers the page, and from the
`ListBox`, `setDragKeys`) scroll it; keys bring it back to the top.
Launcher support (issue #14) was added on 2026-11-19 (branch
`launcher-support`, PR #15): the firmware spots
bmorcelli's Launcher's partition table (`launcher::hosted()`,
`src/sys/launcher.cpp`, `rc::launcherHosted`) and then turns OTA off ("Update
through Launcher"), keeps the default mascot and never touches the raw
`0xCB0000` fallback; `release.sh`'s `LAUNCHER_ENVS` lists the boards, and
the Cardputer ADV gets an `-app.bin` (docs/BUILD.md "Launcher"). Its hardware
check passed on 2026-11-20 except the flasher (factory image) item.
About and Sign up were added on 2026-12-21 (built without flashing): Settings'
About (`src/screens/about.cpp`, text in `lib/core/src/about.h`) and the login
form's **No account? Sign up** row opening Sign up (`signup.cpp`; the API has
no signup endpoint, `lib/core/src/signup.h`) both show a QR code generated
ahead of time by `scripts/about_qr.py` (`about_qr.h`, `signup_qr.h`,
`web/about_qr_svg.h`), laid out by `src/screens/qr_page`; web config and the
GTK app get the About section and a signup link. Their hardware check in
docs/TESTING.md is open.
The API 0.9.8 catch-up was added on 2026-12-25 (flashed to the Tanmatsu, not
yet checked there): deleting your own C-Mail messages; an editor for messages
of several lines inside `RoomScreen` (`View::Write`, limits in
`lib/core/src/chat/message_draft`), which `/art` opens too, now also in C-Mail;
No replies in the Composer (`EntryDraft::noReplies`); Settings' Account
(`src/screens/account.cpp`, `lib/core/src/people/account_settings`; sends the
whole `notifications` map); the Jukebox (`FeedListScreen::Kind::Jukebox`,
`Entry::song`, `layoutSongRow`); Pin to profile (`CmdType::PinEntry`,
`PeopleState::pinned`); and notices about your account (`isAccountNotice`,
`NoticeOpen::Text`, `src/screens/notice.cpp`). `noticeTypes(All)` now holds 30
types, the most the API takes: a new one needs an old one dropped. Their
hardware check in docs/TESTING.md is open.
The API 1.0.0 catch-up was added on 2026-12-31 (built for the T-Deck Plus,
not flashed): an authenticator code at sign-in (`cs/totp`, `kAuthNeedCode`, the form's steps in `ui/widgets/login_flow`, `TextKind::Code`;
device login form, web config and the GTK app), the Feed's tabs as lists
(`feed/feed_tab`, `CmdType::OpenFeedTab`; Following no longer scans the
Feed), block and mute from a profile and Settings → Account → Blocked & muted
(`people/block_rows`, `makeBlockLimiter`, `PeopleState::muted`/`blockRows`,
`UserListScreen::Kind::Blocks`), and the Jukebox's Genres
(`parseGenres`, `layoutGenreRow`, `TopicsScreen::Kind::Genres`). Its hardware
check in docs/TESTING.md is open.
The login form shows web config's address as a QR code above the fields
while Wi-Fi is up and it fits (`LoginFormScreen::syncQrCode`, `rc::qrToBits`),
and a sign-in token the API rejects (e.g. a restored backup's) is a real
sign-out: `AuthState` 0, then the note, shown on Setup and the login form.
The native suite is green: 912/912
(`pio test -e native`), and so is the LVGL one: 97/97 (`pio test -e
native_lv`, and built lean). `scripts/build-upload-monitor.sh -B` builds all
thirteen firmware envs.

Notes for whoever continues:
- Each task follows test-driven development: write the plan's tests first, run
  them and watch them fail, implement, run them green, then commit with the
  plan's commit message.
- OTA signing: `ota_signing_key.pem` is git-ignored and must never be
  committed, logged or changed; `src/app/ota_signing_pubkey.h` must stay its
  public half. Each HAL's `board::otaSlug()` must match the release file name.
  The update check talks to github.com only, never the Cyberspace API.
- Cell fonts: `src/ui/fonts/cell*.h` are generated by `scripts/bdf2cells.py`
  from Terminus 4.49.1, every glyph it has (download outside the repo, run
  with `python3 -I`). UI glyphs Terminus lacks are aliased in
  `lib/core/src/ui/glyph_set.h`. LVGL reads them as they are, through
  `lvui/cell_font` (no converted LVGL fonts).
- Emoji: every Noto Emoji code point Terminus lacks (`lib/core/src/ui/emoji_wide.h`)
  takes two cells; the right one holds a private-use tail code point
  (`ui/text_width.h`). `emoji_wide.h`, `src/ui/fonts/emoji_cells.h` and its
  per-size tables (`emoji<W>x<H>.h`) are
  generated by `scripts/emoji2cells.py` from Noto Emoji and a Terminus BDF
  (needs Pillow and fontTools; download the fonts outside the repo). The
  tray's 40 are in `ui/emoji_set.h`.
- Spell check (from camillia-mt): the engine is `lib/core/src/spell/`, the
  strip `ui/widgets/spell_strip.h`. `tools/gen_spell_dict.py` (a `pre:` script
  in every firmware env) builds the git-ignored `src/spell_dict_en.h` from
  `dict/en.txt` (CC-BY-SA-4.0; rebuild it with `tools/build_spell_wordlist.py`).
- Time zone (user decision): manual only, no GPS auto-zone. The curated list
  is `lib/core/src/tz/zones.cpp`; picked on the setup page, in web config and
  in device Settings.
- Wake (user decision): holding centre wakes the screen. A centre tap while
  dark shows a 10 s read-only screensaver (`src/app/ui_task.cpp`, spec §5).
- C-Mail reuses `RoomScreen` (`RoomScreen{true}` is `Id::Conversation`) and the
  net worker's room channel (`dm_`: `dm_messages`, plus `dm_presence` for typing).
  Typing writes come only from key presses (`RoomScreen::noteTyping`).
- Setup mode (user decision): there is no boot gesture. It runs at boot with
  no Wi-Fi saved, from Home → Settings → "Turn setup AP on", or by itself
  after the saved networks fail for 5 minutes (`rc::ApFallback`; that AP drops
  once Wi-Fi is back and nobody is joined). Factory reset lives in Home →
  Settings and in web config. The M9 HAL no longer reads BOOT (GPIO0).
- If the first `pio run` fails with
  `FileNotFoundError: 'package-postinstall.py'` while installing
  `esptoolpy`, run it again. It's a one-off PlatformIO install glitch.
- The design mockups the user approved are described in spec §5–§6. The
  original HTML lives in the git-ignored `.superpowers/brainstorm/` folder.
