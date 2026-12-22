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

## Surfaces

- **Device:** a last Settings item **About** (after Factory reset) opens a
  new `router::Id::About` screen: the lines above, the website URL and its QR
  code (the `LinkView`/`QrBox` the room uses), or "(no room for a QR code
  here)". Back returns to Settings. Built on every board, including the
  Cardputer ADV (`qr_cells` is already in its build).
- **Web config:** an `About` section after Device in `src/web/page.h`: the
  same lines, the website as a link (`target="_blank"`). Its nav entry comes
  from `data-name` like the others.
- **GTK desktop app:** an About block at the end of its Settings page
  (`linux/gtk/pages/settings.cpp`) with the lines and the website as a
  `GtkLinkButton`.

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

Exact placement of lines on small panels (wrap with `wrapText`; the QR is
dropped when it doesn't fit), the hint text, and tests: a native test that
`about.h`'s lines are what the screens use isn't worth it (constants); the
check is building every env and the `native_lv` suite.
