# About Section Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** An About section (maker, a line about him, Cyberspace handle, the website with a pre-generated QR image) in device Settings, web config and the GTK desktop app's Settings.

**Architecture:** Constants and a generated QR module grid in `lib/core`; a painted LVGL view that draws the grid; a small device screen (`router::Id::About`); a static web config section with a generated SVG; a block in the GTK Settings page.

**Tech Stack:** C++17, LVGL 9.5 via `lib/lvui`, PlatformIO, GTK 3, Python 3 + `segno==1.6.6` (generator only).

**Spec:** `docs/superpowers/specs/2026-12-21-cyberspace-about-design.md`

## Global Constraints

- Text, exactly: `Monster for Cyberspace v` + `RC_VERSION`; `Made by @oumike`; `I build firmware for small handheld devices; Monster is one of them.`; `Cyberspace: @oumike`; website `https://monster.sumat.org`.
- The QR is generated ahead of time; never LVGL's QR widget, and the room/entry/guild QR codes stay as they are.
- No network calls, no writes. Board-agnostic. SPDX headers on new files; `git commit -s`.

## Review Focus

- Cardputer ADV (240x135, strip mode, 48 KB LVGL heap): About must build and fit; the QR draws without a pixel buffer — covered by the `native_lv` strip-mode test and building `cardputer_adv`.
- A space too small for 1 px per module: no QR, the URL stays — `qrModulePx` returns 0 test.
- Touch-only Settings (buttons): About is a button; `‹` returns to Settings.
- Web config: the About section adds no inputs to the save bar.
- Desktop app narrow window (~320 px): labels wrap.

---

### Task 1: The QR grid and its view

**Files:** Create `scripts/about_qr.py`, `lib/core/src/about.h`, `lib/core/src/about_qr.h`, `src/web/about_qr_svg.h`, `lib/core/src/ui/qr_image.{h,cpp}`, `lib/lvui/src/lvui/views/qr_image.{h,cpp}`. Test: `test/test_qr_image/test_main.cpp`, `test/test_lv_views_text/test_main.cpp`.

**Interfaces (produces):**
- `about.h`: macros `RC_ABOUT_TITLE` (`"Monster for Cyberspace v" RC_VERSION`), `RC_ABOUT_MAKER`, `RC_ABOUT_BLURB`, `RC_ABOUT_CYBERSPACE`, `RC_ABOUT_WEBSITE`, `RC_ABOUT_WEBSITE_LABEL` (`"monster.sumat.org"`).
- `about_qr.h` (generated): `namespace rc::about { constexpr int kQrSize; constexpr uint8_t kQrBits[]; }` row-major, MSB first, each row padded to a byte, no quiet zone.
- `ui/qr_image.h`: `constexpr int kQrQuiet = 4;` `int qrModulePx(int modules, int w, int h);` (largest px with `(modules + 2*kQrQuiet)*px` ≤ both, else 0); `bool qrDark(const uint8_t* bits, int size, int x, int y);`
- `lvui::QrImage` (painted box): `create(lv_obj_t* parent)`, `set(const uint8_t* bits, int size, int px)`, `obj()`, `side()` (px, quiet zone included). White fill, black rect per run of dark modules.

- [x] Write `test_qr_image`: `qrModulePx(25, 132, 132) == 4`, `(25, 32, 200) == 0`, `(25, 33, 33) == 1`; `qrDark` reads bit (x,y) of a 9-module hand-made grid (row padding to 2 bytes). Run `pio test -e native -f test_qr_image` → FAIL (missing header).
- [x] Implement `ui/qr_image`. Run → PASS.
- [x] Write the generator (`segno.make(url, error='m', micro=False)`, `matrix`), run it, commit its outputs; add a native assertion that `about::kQrSize` is 21 + 4k and the three finder corners are dark.
- [x] Write `test_qr_image_paints`: a `QrImage` of a 9-module grid at px 3 on the screen; the frame pixel at a dark module is black, at a light module and in the quiet zone white. Run `pio test -e native_lv -f test_lv_views_text` → FAIL, implement, → PASS; also with `PLATFORMIO_BUILD_FLAGS="-DRC_LV_LEAN=1 -DRC_LOW_MEM=1"`.
- [x] Commit `Add the About QR grid and its view`.

### Task 2: Device About screen

**Files:** Modify `src/screens/router.{h,cpp}`, `src/screens/screens.h`, `src/screens/settings.cpp`; create `src/screens/about.cpp`.

- [x] `router::Id::About` appended; `AboutScreen` (pattern `ComingSoonScreen`): status `about`; title (selectBg), maker, blurb wrapped (`wrapText`), Cyberspace (dim), website label; QR centred under them with `qrModulePx(kQrSize, cols*cw, rowsLeft*ch)`, hidden when 0. Back/Left/Select → Settings. Hint `back: settings` / `‹ settings`.
- [x] Settings: `kAbout` last; row `About`; activate → `router::go(router::Id::About)`.
- [x] `pio run -e m9`, `-e cardputer_adv`, `-e tab5` → SUCCESS. Commit `Add an About screen to Settings`.

### Task 3: Web config About

- [x] `src/web/page.h`: `<section id="about" data-name="About">` after Device: the lines, `<div class="qr">` + `RC_ABOUT_QR_SVG`, and `<a href=RC_ABOUT_WEBSITE target="_blank" rel="noopener">`. `pio run -e m9` → SUCCESS. Commit `Add About to web config`.

### Task 4: Desktop app About

- [x] `linux/gtk/pages/settings.cpp`: after Version, heading `About`, wrapped labels, a `GtkImage` from a `GdkPixbuf` drawn from `kQrBits` (px 4), `gtk_link_button_new_with_label`. Build the cp0 GTK target in the container and the sim CTest. Commit `Add About to the desktop app's Settings`.

### Task 5: Docs

- [x] `docs/USE.md` (Settings, web config), `docs/TESTING.md` open hardware check, `AGENTS.md` layout line. Commit `Document About`.
