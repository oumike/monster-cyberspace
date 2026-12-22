# About section — design (short)

## Intent

The maintainer wants users to see who made Monster for Cyberspace and where
to find it: an **About** section in Settings on the device, in web config,
and in the CardputerZero desktop app.

## Content (one source)

`lib/core/src/about.h` holds the text every surface shows:

- `Monster for Cyberspace v<RC_VERSION>`
- `Made by @oumike` (user's handle)
- a short line about him (written by the agent at the user's request:
  "I build firmware for small handheld devices; Monster is one of them.")
- `Cyberspace: @oumike` (user's username)
- the website `https://monster.sumat.org`

## The website's QR code (user decision)

The website is shown as a QR **image generated ahead of time**, not drawn at
run time from text glyphs and not with LVGL's QR widget.
`scripts/about_qr.py` (Python `segno==1.6.6`) encodes the URL once and writes
two committed files: `lib/core/src/about_qr.h` (the modules as a packed 1-bit
grid) and `src/web/about_qr_svg.h` (the same code as an SVG string). Rerun it
if the URL changes. Every surface draws that grid: the device in whole pixels
per module (the largest that fits, a 4-module white quiet zone), web config
the SVG, the desktop app a `GdkPixbuf`. The room, entry and guild QR codes
are unchanged (user decision).

## Surfaces

- **Device:** a last Settings item **About** (after Factory reset) opens a
  new `router::Id::About` screen: the lines above, the website URL and the QR
  image under them, or the URL alone where even 1 px per module doesn't fit.
  Back returns to Settings. Built on every board, including the Cardputer
  ADV: the image is a painted box (`lvui::QrImage`, rectangles per run of
  dark modules), so it needs no pixel buffer from LVGL's 48 KB there.
- **Web config:** an `About` section after Device in `src/web/page.h`: the
  same lines, the QR SVG, the website as a link (`target="_blank"`). Its nav entry comes
  from `data-name` like the others.
- **GTK desktop app:** an About block at the end of its Settings page
  (`linux/gtk/pages/settings.cpp`) with the lines and the website as a
  `GtkLinkButton`, the QR image above it.

## Approaches

1. **A screen of its own (picked):** a small screen like `ComingSoonScreen`
   plus `LinkView`. Keeps the already large `SettingsScreen` untouched apart
   from one item.
2. An overlay inside `SettingsScreen`: no new screen, but another mode in a
   1,100-line file with many modes. Rejected.
3. Text only, no QR: simpler, but a device can't open links, so the URL
   would have to be typed. Rejected.

## Non-goals

No network calls, no profile lookups, nothing written. No change to the
flasher site.

## Left to the builder

Exact placement of lines on small panels (wrap with `wrapText`), the hint text.
Tests: the module-size pick (native) and the painted image's pixels
(`native_lv`).
