# Monster for Cyberspace: GTK desktop app (CardputerZero)

Date: 2026-12-08. Replaces the desktop window of
`2026-11-18-cyberspace-cardputer-zero-desktop-design.md` on the device; the
SDL2 simulator keeps that window.

## 1. Goal

On the CardputerZero's Raspberry Pi desktop (a monitor on HDMI), Monster runs
as a native GTK 3 application instead of the LCD's LVGL UI scaled into an SDL
window. Every feature of the LCD app is there, laid out for a mouse, a full
keyboard and a big screen. It ships in the same `.deb`.

User decisions: GTK 3; every feature; a separate binary,
`monster-cyberspace-gtk`, which the desktop menu entry starts; the retro look
(the app's themes and Terminus) applied through CSS.

## 2. Shape

- `linux/gtk/` holds the UI: `gapp` (the window, a sidebar of sections with
  unread badges, a header with Back, the title and the status line, a
  `GtkStack` of pages, the banner, the theme CSS and the event pump),
  `views` (`LogView` for room and C-Mail logs laid out by `lib/core`'s
  `layoutRoomEach`; `RowList` for lists), `pages/` (one `Page` per LVGL
  screen, self-registered with `GAPP_PAGE`), `ui_shim` (the `rc::ui::`
  calls the workers and web config make), `src/hal/gtk/board_gtk` (the `board::` HAL, which also takes the lock)
  and `main_gtk`.
- Everything below the screens is shared unchanged: the workers, queues,
  locked stores, settings, backup, web config and `lib/core`. `ui_task.cpp`,
  `src/screens/` and `src/ui/` are left out; `app_state` hides its LVGL bits
  behind `RC_UI_GTK`.
- The pump runs every 50 ms on the GTK main loop: it drains the event queue
  (as `ui_task`'s event handling: alerts, beeps, banners, auth), hands each
  event to the page on top, and ticks it. Pages read state with the locked
  stores' `with()` and send commands outside the lock.
- Theme: each of the app's themes becomes CSS (background, text, dim,
  accent, selection, mention and bubble colours); text size picks 14, 16 or
  20 px Terminus, falling back to the desktop's monospace.

## 3. Behaviour

- Same rules as everywhere: every write comes from a user action (click,
  key, menu), no automatic retries, no passwords or tokens logged.
- Signed out: the Login page. Signed in: the sidebar (Rooms, C-Mail, Feed,
  Following, Guilds, Unread, Notes, Programs, Search, Profile, Settings;
  Alt+1…9) and the last room.
- Back: the header button, Escape or Alt+Left. F11: full screen. Right click
  (or the Menu key) opens a row's or message's menu; `⋯` opens the page's.
- Narrow windows (added 2026-12-09): the window shrinks to about 320 px.
  Side panels are `SlidePanel`s (`linux/gtk/views`): docked while their
  container is at least a breakpoint wide (the sections 720 px, a room's
  users 600 px), folded otherwise, sliding out over the page from **≡** in
  the header or a tab at the panel's edge, closed by a pick, Escape or a
  click on the dimmed page. Button rows are `flowBar`s that wrap; text views
  scroll with `GTK_POLICY_EXTERNAL` so their content never holds the window
  wide; the page stack is not homogeneous.
- The keyboard is the desktop's: GTK reads the built-in keyboard and any USB
  or Bluetooth one through the desktop's keymap; no evdev grab.
- One copy runs (the same lock as the LCD app). Web config, backups,
  settings and the sign-in are shared with the LCD app (same files).

## 4. Hand-over and packaging

- The LCD binary, started with a desktop display (`WAYLAND_DISPLAY` or
  `DISPLAY`, or `MONSTER_DISPLAY=window`), execs `monster-cyberspace-gtk`
  from its own directory before taking the lock, and stays on the LCD if
  that fails. The device build no longer links SDL2.
- The `.deb` installs both binaries in `/usr/share/APPLaunch/bin/`; the
  desktop menu entry runs the GTK one. It depends on GTK 3 instead of SDL2
  and recommends `fonts-terminus-otb`.

## 5. Testing

The demo build (`-DMC_FAKE_API=ON`) is the only one an agent runs, under
Xvfb in the Debian container. The hardware check is in `docs/TESTING.md`.
