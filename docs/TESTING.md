# Testing

## Host unit tests

```sh
pio test -e native
pio test -e native_lv
```

These cover the portable logic in `lib/core` (`native`) and the LVGL UI in
`lib/lvui` (`native_lv`, the `test_lv_*` tests):

- response parsing, from fixtures written from the API docs
- the SSE parser and the put/patch merge
- the chat store, wrapping and the room layout
- nick colours, the rate limiter and token timing
- the keymap, art decoding, QR codes and web helpers

They never touch the network.

The CardputerZero's Linux layer has its own CTest suite (`linux/tests/`: the
`Preferences`, file system, FreeRTOS, mascot file and `esp_http_server`
shims, and the SSE client against a local server; loopback only):

```sh
cd linux && cmake --preset sim && cmake --build --preset sim && ctest --preset sim
```

## Open hardware checks

These were built without flashing and still need a run on the device. The
scripted fake-API builds (`m9_fake`, `wio_l2_fake`, `tdeck_fake`) were removed
on 2026-10-27; the sections marked `m9_fake` passed on it before then.

**Catching up with API 1.0.0 (every board; the T-Deck Plus first):**

- [ ] An account with two-factor sign-in: Log in on this device asks for the Authenticator code after the password; a wrong code says so and lets you retry; the right one signs in; Back from the code returns to email and password
- [ ] Web config and the CardputerZero desktop app: the Authenticator code line appears only when needed, and signs in
- [ ] An account without two-factor sign-in still signs in with email and password alone
- [ ] Feed palette: Friends, Interests and Discussions match the website's tabs; Down on the last loads more; Back returns to the Feed
- [ ] Home → Following matches the website's Following tab and pages with Down
- [ ] A profile's Mute then Unmute, Block then Unblock: each asks first, the website agrees, the profile says `you blocked them` while blocked; follows both ways end on a block
- [ ] Settings → Account → Blocked & muted… lists them with `blocked`/`muted`; Centre opens the profile; with nobody, `Nobody blocked or muted`; with unsaved switches it says "Save or discard changes first"
- [ ] Feed → Jukebox → Genres: names and track counts match the website; a genre opens its songs; Back returns to Genres, then the Jukebox
- [ ] CardputerZero desktop app: Mute/Block on a profile, Blocked & muted… on the Account page, the Feed tabs and the Jukebox's Genres button
- [ ] Restore an old backup (its sign-in token already used): after the restart the device goes to the setup screen saying "Signed out: please log in again", the login form keeps the email and says the same, and signing in (with the code, if asked) works
- [ ] Log in on this device with Wi-Fi up: a QR code above the email field scans to web config (`http://<device IP>`); it is left out where it doesn't fit (larger text, the Cardputer ADV), and the fields don't overlap it

**Catching up with API 0.9.8 (every board; the Tanmatsu, m9 and Cardputer ADV first):**

- [ ] C-Mail: Delete on your own message asks, then the message goes on both sides; someone else's has no Delete
- [ ] Room and conversation menus: Write more lines… opens with what was typed; new lines, Send, and the lines arrive on the website; an 11th line is refused and the text stays
- [ ] The editor: Back asks with several lines, puts one line back on the input line; leaving for Home and coming back to the room keeps the text; a failed send brings it back
- [ ] `/art` in a room and in C-Mail opens the editor and posts the art
- [ ] The typing indicator shows on the other side while the editor is used in C-Mail
- [ ] New entry: No replies posts an entry without Reply; Edit has no such box; narrow boards (T-Deck Pro, T-Display P4 portrait) show it on its own row
- [ ] Settings → Account: the values match the website; Save changes them there; muted notifications of types not listed keep their state
- [ ] Feed → Jukebox: songs, More <genre>, All genres, paging with Down; Show song link scans
- [ ] Pin to profile, then Unpin: the website's profile follows; a profile's Pinned opens the entry and Back returns to the profile
- [ ] An account notice (when one comes) shows as `you` in Unread, opens its text and is read on the website; the poll still works with 30 types
- [ ] CardputerZero desktop app: the same, with Account settings… in Settings
- [ ] Cardputer ADV: the `[mem]` line with the editor and Account open stays within its budget

**About and Sign up (every board; the m9, Cardputer ADV and Tab5 first):**

- [ ] Settings → About shows the title and version, maker, blurb and a QR code that a phone scans to `https://monster.sumat.org`; Back returns to Settings; the code fits on the Cardputer ADV and in each Tab5 rotation
- [ ] The QR codes of rooms, entries and guilds look and scan as before
- [ ] Web config's About section shows the same text, a link and a scannable QR code; the Account section's signup link opens `https://cyberspace.online/?signup=1`
- [ ] Log in on this device: Down from the password highlights **No account? Sign up** (typing does nothing there); Select or a tap opens Sign up, whose QR code scans to the signup page; Back returns with the email still typed
- [ ] CardputerZero desktop app: Settings' About shows the QR code and link; the login page's **No account? Sign up** opens the browser

**Events (API 0.9.6; the m9 and Tab5 first):**

- [ ] An entry with an event shows `◆ title`, its time and offset, `your time`
  when the zones differ, the location, link and attendance above the body.
- [ ] Entry menu → Attend, then Stop attending: the banner, and the count
  changes; Attendees (N) lists names, Centre opens a profile, More… pages.
- [ ] Unread: "@x is going to …", "Starting now", "Moved", "Cancelled" open
  their entry.
- [ ] New entry: a long press on the Body opens the menu with Add event…;
  so do Sym/Ctrl and `⋯`.
- [ ] New entry (touch): a tap anywhere in an empty Body, or on Topics or
  CW, focuses it.
- [ ] The event form: Up/Down between text rows; on Starts and Length,
  Left/Right pick the part, Up/Down step it (minutes by 5, length by 15,
  0h 00m reads "no end"); by touch the `-`/`+` step each part.
- [ ] Saving with no title, an `http://` link or a past start shows the error
  and stays; Back with changes asks "Discard changes?".
- [ ] The draft shows `◆ title`; Edit event… brings the values back; Remove
  event clears it; posting opens the entry with its event.
- [ ] Your own entry within 5 minutes: Add event… / Edit event… / Remove
  event… open the Composer; Save… updates the entry.
- [ ] A guild thread: Add event… and posting work there too.

**Enter on the on-screen keyboard sends (issue #21; a touch board without a keyboard, the Tab5 first):**

- [ ] In a room and in a C-Mail conversation, type with the on-screen keyboard
  and tap enter: the message is sent; no menu (the actions) opens.
- [ ] Tap enter at its right edge, and tap it with a little sideways slide:
  still sent, never the room menu or the who's here list.
- [ ] With the who's here list open (an edge swipe from the right), tap the
  input line and type: the list lets go of the keys, and enter sends.
- [ ] An edge swipe from the right that starts above the keyboard still
  brings up options; one from the left still goes back.

**Launcher (issue #14; each board in `LAUNCHER_ENVS`, a Tab5 first):**

Passed on hardware on 2026-11-20 (a Tab5 and a T-Deck Plus first, then the
other Launcher boards), except the flasher check below.

- [x] With bmorcelli's Launcher on the board, its SD install of the release's
  `-ota.bin` (`-app.bin` on the Cardputer ADV) succeeds, and the app boots
  from Launcher's boot screen.
- [x] The console prints `[launcher] installed by Launcher` and `[ota]
  installed by Launcher`; Settings → Firmware shows the version, a press
  says "Update through Launcher", and there is no Auto update.
- [x] `[mascot] default (no mascot partition under Launcher)`; the splash
  shows Fluffy; web config has no Mascot section, and Save works.
- [x] Settings save, survive a restart and the 20 KB shared NVS holds them
  (signed in, a few Wi-Fi networks, read marks); no `nvs` errors on the
  console. Launcher's own settings are still there afterwards.
- [x] Factory reset clears this firmware's settings and leaves Launcher's.
- [x] A power cycle shows Launcher's boot screen, and a key or tap enters
  Launcher; reinstalling a newer release keeps the settings.
- [x] ESP32-P4s (T-Display P4, Tab5): Wi-Fi through the C6 works under
  Launcher's bootloader.
- [ ] Installed from the flasher (factory image), the same build still
  offers OTA, Auto update and the Mascot section.

**Home buttons meet in an empty middle (touch boards; a CrowPanel in portrait and the Tab5):**

- [ ] Where Home's middle holds nothing (no status lines and no room for Fluffy: a portrait CrowPanel or T-Display P4, the Mesh Deck), the two button columns stretch to a small gap apart, labels still against the inner edges; taps and the arrows still pick the right button
- [ ] Where the status lines or Fluffy fit between the columns (the Tab5, Tanmatsu, a landscape CrowPanel), the buttons stay as narrow as the longest label

**Slash commands (issue #9 item 6; the M9, the T-Deck Plus and a touch board):**

- [ ] In a room, `/` on an empty line lists the commands with hints; `/mu`
  narrows it; Centre or a tap fills in `/mute ` and the list closes; a space
  or Back closes it and keeps the text.
- [ ] `/localtime` fills in the device's time; `/help` shows the server's
  answer in a banner, in a room and in a conversation.
- [ ] In a conversation the list has no `/art`, `/localtime` or muting.
- [ ] The commands button (M9 Sym, Tanmatsu Tab, a hold on touch) opens the
  room menu; the symbol tray's **commands…** types `/`.

**Programs (issue #9 item 8; the M9 and a touch board):**

- [ ] Home → Programs (tile and row): the list loads, newest first, with
  name, `@owner` and runtime; **Older…** loads more; Back goes Home.
- [ ] A program: header, rule and source; Up/Down and Left/Right scroll,
  Left at the edge returns to the list; **Wrap long lines** folds them.
- [ ] A wasm program shows "wasm binary, N bytes: can't be shown here"; a
  source over 32 KB ends "… cut off at 32 KB".
- [ ] **Releases…** opens an older release (status bar "release N");
  **Author's profile** opens the profile.
- [ ] Cardputer ADV build: no Programs on Home.

**Search (issue #9 item 1; the M9 and a touch board):**

- [ ] Home → Search (tile and row, just above Settings): the query line is
  open for typing; an empty query or offline shows a banner and sends nothing.
- [ ] A search shows People, Entries and Replies under dim headings the
  cursor skips; empty groups are left out; "no results" when nothing matched.
- [ ] A hit opens a profile, an entry, or a reply's entry; Back returns to
  the results with the query kept. Up from the first hit returns to the line.
- [ ] **More…** (a group with 8 hits) opens that kind's list; Down on the
  last row loads the next page; Back returns to Search.
- [ ] Cardputer ADV build: no Search on Home.

**Fuller profiles and Notes (the M9 and the Wio L2):**

- [ ] Profile → Replies: someone's replies, newest first with ages; Centre
  opens the entry at that reply; the end loads more; "no replies yet".
- [ ] Profile → Guilds: name and role; Centre opens the guild; "not in a guild".
- [ ] Your profile → Edit profile: change Name and Bio, save, the profile
  shows them; empty Location clears it; a website without `http` and a
  65-character Name are refused with a banner; Back with changes asks.
- [ ] Home → Notes (tile and row): list, "+ New note", write two lines, save
  (opens the note); Edit adds a revision; History lists both, an old one is
  read-only with "rev 1 of 2"; Delete asks, then the list no longer has it.
- [ ] Notes: Back with text asks "Discard changes?"; leave the editor
  another way (Home) and reopen — the text is kept; Discard drops it. Offline: saving says "Offline: not saved".
- [ ] Cardputer ADV build: no Notes on Home.

**Edit entries and replies (issue #9 item 3; a supporter account, the M9 and the Wio L2):**

- [ ] Post an entry: its menu has Edit; change the title, body and topics,
  Save… asks, then the entry reopens with the changes and the Feed list shows
  them. Clear the title: the entry has none.
- [ ] Reply, then the reply's menu → Edit: the line holds its text and the
  hint says "editing reply"; change it, Centre saves ("Reply saved"); Edit
  again, Back cancels and the earlier draft is back.
- [ ] After 5 minutes (or on others' items) there is no Edit; a non-supporter
  account gets "Can't edit: supporters only, within 5 minutes".
- [ ] Editing an entry, Back with changes asks "Discard changes?"; Discard
  returns to the entry unchanged. Offline, Save says why and keeps the edit.

**Chat style (2.1.0; the M9 and the Wio L2):**

- [ ] Chat style: Bubbles on the M9 and Wio L2 — room, C-Mail, entry with
  replies; three themes; each text size; switch style with a room open
  (Settings and web config). Yours on the right, others on the left, the meta
  line above each; the selection outline hugs the bubble; IRC looks as before.

**LVGL UI (branch `lvgl-ui`; every board, the M9 first):**

The UI was redrawn with LVGL (built without flashing). Compare each board
with `main` on the same board: the flow, the look and the keys should match.
"Every screen" means Splash, Setup, Login, Wi-Fi, Home, the room list, a room,
the C-Mail list and a conversation, Unread, the Feed, the Feed lists (Watched,
Bookmarks, Following, a user's entries, Topics and a topic), an entry, the
composer, Guilds (a guild and its members), a profile, Settings and Coming
soon, wherever the board has them.

- [ ] M9 (`m9`): every screen is reached as on `main`, and Back from each goes
      where it did.
- [ ] M9: each of the 19 themes in Settings recolours the screen at once,
      open menus too; colours, selections and nick colours match `main`.
- [ ] M9: Compact, Comfortable and Large: every screen rebuilds at the new
      size with no cut or overlapping rows; Splash keeps its own size.
- [ ] M9: the palette, menus and confirms, the symbol table, the emoji tray,
      F10's help, banners, the reader, Settings' backup picker and the
      link/QR view open over the screen and close with Back as on `main`.
      F10's help is a framed box that hides the rows beneath it.
- [ ] M9: screen off, the screensaver and wake as on `main`; `screenshot`
      (`scripts/screenshot.py`) saves the screen as shown.
- [ ] Settings parity (the M9, then each board): every Settings item,
      picker and slider `main` has is there and acts the same; a change from
      web config shows on the device at once.
- [ ] First open: the room menu, the reader, a QR code,
      the member drawer, the side strip, the symbol table, the emoji tray
      and F10's help open with no visible pause the first time (they are
      made on first open).
- [ ] Wio Tracker L2 (`wio_l2`, touch only): every screen and Back, each
      theme, each text size; every tap, hold and drag gives what it did on
      `main` (lists, logs, tiles, menus, the status bar, edge swipes).
- [ ] T-Deck Plus (`tdeck`): every screen and Back, each theme, each text
      size; keyboard, trackball and touch as on `main`.
- [ ] CrowPanel Advance 3.5" (`crowpanel35`) and 5.0" (`crowpanel50`): every
      screen and Back, each theme, each text size, each orientation; touch
      as on `main`.
- [ ] T-LoRa Pager (`pager`, no touch): every screen and Back, each theme,
      each text size; keyboard and wheel as on `main`.
- [ ] T-Deck Pro (`tdeck_pro`, e-paper): every screen and Back, each text
      size, keys and touch, the ▲ ● ▼ side strip; selections stay outlined
      and text clears the bezel.
- [ ] T-Deck Pro: moving a cursor, typing and a new message refresh
      partially, full refreshes come no more often than on `main`, and the
      screensaver is drawn once, still.
- [ ] Mesh Deck (`mesh_deck`) and Cyber Deck Plus (`cyber_deck_plus`): every
      screen and Back, each theme, each text size; front buttons, gamepad,
      keyboard module and touch as on `main`.
- [ ] Cardputer ADV (`cardputer_adv`, Compact only): every screen and Back,
      each theme; keys as on `main`. `screenshot` answers that there is no
      frame.
- [ ] Cardputer ADV: compare the console's `[mem]` line with `main`'s
      build on the same device, on Home and in a room after a minute: the
      `int` and `min` figures are no lower than `main`'s, rooms load and
      messages send (TLS still fits), `ui stack free` stays well above 0
      after opening every screen, and `lvgl … max` stays under 49152.
- [ ] Cardputer ADV: scrolling a room, typing and moving a list cursor
      redraw as quickly as on `main` (it draws in 4-row strips), with no
      tearing.
- [ ] Out of memory (the Cardputer ADV, if it happens): "Out of memory"
      shows, the screen stays or comes back within a second or two, keys do
      nothing meanwhile, and the device doesn't restart.
- [ ] T-Display P4 (`tdisplay_p4`): portrait, landscape and landscape with the
      keyboard: every screen and Back, each theme, each text size; text is
      sharp at 2x, clear of the rounded corners, and taps land where
      pressed; turning the screen redraws everything at the new size.
- [ ] Tanmatsu (`tanmatsu`): landscape at 2x: every screen and Back, each
      theme, each text size; keyboard and function keys as on `main`.
- [x] Tab5 (`tab5`): each rotation at 2x and landscape with the keyboard:
      every screen and Back, each theme, each text size.
- [ ] Touch status bar (touch boards lacking a keyboard or keys, such as the
      Wio L2 and the CrowPanels): the bar is 1.5 rows tall in the bigger font with its
      text centred, the rows below line up, `‹` and `⋯` respond across the
      whole bar, and with a menu open a tap on the bar closes the menu.
      Known: with a Settings slider open, a tap on the bar reaches `‹` or
      `⋯`.
      On the Tab5 (`board::tallTouchBar()`) the bar is 2 rows tall, with
      its keyboard fitted too.
- [ ] On-screen keyboard (touch boards without a keyboard): a key lights as
      the finger goes down, not on release, and stays lit while held; a tap
      types once; a finger that slides on or off a key types nothing; it docks below a text field
      and the screen above it shrinks, not covered.

**M9 keyboard (doubled letters):**

- [ ] Type a sentence slowly, holding each key a moment: no letter comes out
      twice. Words with real doubles ("bookkeeper", "hello") keep them, typed
      slowly or quickly. Held Backspace and quick taps on the arrows still
      repeat (`input/m9_key_guard`).

**Text size choice (any board but the Cardputer ADV):**

- [ ] Settings → Text size opens a box listing Compact, Comfortable and
      Large (no Compact on low-memory boards) with a marker on the current
      one, as Theme does. Picking one applies it at once; Back leaves it.
      Web config's Text size is a three-stop range that shows the size's
      name and saves it.

**Feed selection box (any board):**

- [ ] With Text size Comfortable and then Large, the selected Feed, Topics
      or guild row is one plain rectangle, a 1 px outline in the theme's
      selection colour around the whole row: its big head line and its
      second line, the full width, with straight sides (`lvui::EntryListBox`;
      not the grid's L shape). Compact the same, around its two lines.

**Scroll bars (any board):**

- [ ] A list, room log, Feed list, entry, composer body, member drawer or
      button grid longer than the screen shows a thin bar on the right edge;
      the thumb moves as it scrolls and reaches the ends at the top and bottom.
- [ ] The bar never covers text, outlines or the side strip; screens that
      fit show none.

**Web config unified save (any board):**

- [ ] The page wears the device's theme; picking another theme recolours the
      page at once, and Discard puts the old one back on the page and device.
- [ ] Changing fields in several sections (theme, screen timeout, time zone,
      mascot) marks each row, adds `*` to those sections in the left list,
      and the bar says "N unsaved: …"; Save changes (and Ctrl/⌘+S) applies
      them all on the device and the bar says "Saved".
- [ ] An NTP server with a space plus a theme change: the bar says "Nothing
      was saved. NTP server: …" and the device keeps its old theme.
- [ ] A new page password saves and the browser asks for it; ticking "Turn
      the page password off" and saving turns it off. Untouched password
      boxes leave both passwords alone.
- [ ] Unticking "Serve it on the joined Wi-Fi" asks before saving.
- [ ] Reloading with unsaved changes asks first. Only the rows this board
      has show (no Orientation without touch, no Lights and sound when empty).
- [ ] Phone width: no sideways scroll, the bar's buttons sit under its text.

**Room list Mark all read (any board):**

- [ ] With rooms marked unread, the top row is "✓ Mark all read"; it asks
      "Mark all N rooms read?", then clears every room's mark, says "Marked
      all rooms read", and the website shows the rooms read. Cancel sends
      nothing; offline it says "Offline: not sent". Typing a filter hides
      the row, and it is gone once nothing is unread.

**Unread (any board):**

- [ ] Have a second account send a C-Mail, mention you in a room and reply to
      your entry, a minute or more apart: all three show on Unread, newest
      first, tagged `mail`, `irc` and `feed`; the C-Mail row shows its count.
- [ ] Opening each clears it from Unread, and Back returns to Unread (not the
      C-Mail list, room list or Feed).
- [ ] The Home item (`Unread  N`) or tile (`N unread`) matches the status
      bar total on Unread, and the mentions count on Home drops only by the
      mentions of the room you opened.
- [ ] With items waiting, the top row is "✓ Mark all read"; it asks first,
      then empties Unread, says "Marked all read", and the website shows
      the notifications and C-Mail read. Cancel sends nothing.
- [ ] Touch Home: the unread tile spans the top row; Up from either tile of
      the next row goes to it and Down from it goes to the left tile; taps
      open every tile. With nothing unread, Unread says "nothing unread".
- [ ] More notification types (issue #9 item 4): have a second account follow
      you, poke you, bookmark your entry and post an entry while you follow
      it: Unread shows `people  @x followed you`, `people  @x poked you`,
      `feed  @x bookmarked your entry` and `feed  @x posted: <title>`; the
      people rows open the profile (Back returns to Unread), the feed rows the
      entry, and each is then read on the website. Home's Feed tile skips the
      people rows.
- [ ] Settings → Unread shows: Replies & mentions drops those four kinds from
      Unread, the Home count and the light at once and fetches no more of
      them; All brings new ones back. Web config's Unread shows follows it
      both ways, and it survives a reboot and a backup restore
      (`unreadFilter: all | mentions`).
- [ ] Settings → Alert sound (boards with a speaker or buzzer): switching it on beeps once and mentions beep; off, they don't; web config's Sound on alerts follows it both ways; the item and the checkbox are absent on the Mesh Deck, T-Deck Pro and CrowPanels
- [ ] Brightness (every board but the e-paper ones): Settings → Brightness opens a slider from 10% to 100%; each step changes the backlight at once, Set keeps it, Cancel and Back restore it; dimming and the screensaver stay at or below it; waking from screen off comes back at it, not full; it survives a reboot and a backup restore; web config's slider applies it within a second
- [ ] Alert sound volume (Wio L2, T-Deck Plus, Pager, Cyber Deck Plus, Cardputer ADV, T-Display P4, Tanmatsu, Tab5): Settings → Alert sound opens a slider; Left/Right and taps on the bar, "-" and "+" move it in 10% steps, each beeping at that loudness, 100% without clipping, 10% still audible; Set keeps it, Cancel and Back restore the old level; the level survives a reboot and a backup restore; web config shows a slider instead of the checkbox (far left Off), saving a new level beeps once; the M9 keeps the on/off toggle
- [ ] Touch boards (the T-Display P4 too): every Settings picker and confirm,
      and Restore from SD card (Settings and Setup), opens as full-screen
      buttons (one column when labels are long, the time zones too); a tap
      sets it, Back cancels; on boards with keys the cursor starts on the
      current value
- [ ] Touch boards: the new-entry Title has a padded row above and below;
      tapping the padding focuses the title, cursor at the end
- [ ] Touch boards (the T-Display P4 too): Unread's rows are two-line buttons
      (C-Mail, Mention, Feed or People over the text, the C-Mail count on the right),
      "✓ Mark all read" first; a tap opens one, a drag scrolls; with keys
      (T-Deck Plus, the P4's keyboard) the arrows move a cursor and Centre opens.

**Wi-Fi on the device (any board):**

- [ ] Settings → Wi-Fi lists the networks in range with bars, the joined one
  first; Scan again refreshes it.
- [ ] A new network with the right password joins and is saved; with a wrong
  one it fails after about 12 s, isn't kept, and the old network comes back.
- [ ] Other network… joins a hidden network by name.
- [ ] A saved network's Connect, New password and Forget work; forgetting the
  last one brings the setup AP up.
- [ ] After a factory reset, Join Wi-Fi on this device joins, returns to the
  setup screen, and the setup AP goes down.
- [ ] With 5 saved, a sixth is refused.

**Spell check (any board):**

- [ ] In a room, `teh ` opens the strip; Left/Right and Up/Down (wheel, side buttons) swap
  the word in the input; Centre keeps it without sending; a tap takes one.
- [ ] Centre on the untouched strip sends; typing on closes it.
- [ ] Works in a C-Mail, a Feed reply, and a new entry's title and body.
- [ ] Settings → Spell check off (and web config) stops it; survives a restart
  and a backup and restore.
- [ ] Suggestions appear without a noticeable pause after the space.

**Keyboard light (`m9`, `tdeck`, `tdeck_pro`, `pager`):**

- [ ] Settings → Keyboard light: Low, Medium and High are visibly different
  steps, and Off darkens the keys.
- [ ] The keys go dark with the screen and come back when it wakes
  (not the M9, whose keyboard lights itself on a press).
- [ ] The level survives a restart and a backup and restore.

**Themes (`m9`):**

- [x] Settings → Theme cycles Default → Black & white → White & black → Default; each redraws at once and survives a restart
- [ ] Settings → Theme opens a box listing all 19 themes with a marker on the current one; it scrolls, picking one redraws at once and survives a restart
- [ ] Each site theme (Dark … Top8, Bubblegum Dark, Top8 Dark, Sepia Dark, C64 Dark) is readable, with per-user nick colours (only Black & white and White & black keep grey nicks), on Home, room, drawer, menus, Settings and the keyboard; the web config select offers them all
- [ ] Web config Display → Theme changes the device at once; the select shows the saved theme on reload
- [ ] In both mono themes: Home, room, drawer, menus, palette, Feed list, Entry, Composer, login and Settings are readable; nicks use the text colour
- [ ] Link view QR stays black on white

**Room list filter (`m9`, `tdeck`, `pager`):**

- [ ] Typing on the room list narrows it to matching rooms (any case), the filter shows on the bottom line, Backspace erases a letter, Back clears it, and Enter opens the selected match
- [ ] With the filter empty, Back still goes Home (and Backspace does on the T-Deck and Pager); leaving and returning clears the filter

**Room screen (`m9_fake`):**

- [x] Typing never stalls or freezes, including fast typing while messages arrive
- [x] Comfortable and Compact sizes; the drawer opens in each, and the log doesn't reflow
- [x] Ctrl palette: pick a command; pick a text size
- [x] Room menu: Who's here, Mute…, Unmute…, Mark read, Text size, Leave room
- [x] Muting a nick hides their messages; unmuting brings them back
- [x] Message menu: Reply inserts `@name `, Reveal unmasks a spoiler, Show full opens art
- [x] Show link displays the URL and a scannable QR code (try a GIF link)
- [x] Delete own message (with confirm) → `[deleted]`
- [x] Report (with confirm), with a reason typed in the input line
- [x] `/dice x` → error banner, and the text is back in the input line
- [x] The 16th fast send → "Slow down" banner, and the text stays
- [x] Up at the top loads older history; Down past the newest returns to typing
- [x] Screen off (hold centre), a tap shows the screensaver for 10 s, a hold wakes; other keys are ignored

**C-Mail (`m9_fake`):**

- [x] Fn under Home opens the list; rain shows bold with 2; Home shows "c-mail 2 unread"
- [x] Opening rain clears its unread; the title is `@rain` and Right opens no drawer
- [x] Send → echo, then "rain is typing…" for about 2 s, then rain's reply
- [x] Conversation menu: Mark read, Text size, Close conversation; the message menu has no Reply, Delete or Report
- [x] The Ctrl palette has no `/art` or `/muted`
- [x] In a cIRC room, wait for rain's 45 s DM: a banner plus the buzzer, and the list shows it unread
- [x] New conversation… → `kiwi` opens it; `zed` creates a new one; `nobody` → "User not found" and you stay in the input
- [x] Fn in a conversation goes to the list; Back from the list goes Home

**Feed (`m9_fake`):**

- [x] The list scrolls and pages
- [x] The CW row reads `CW: spiders`
- [x] `★` follows bookmarks
- [x] The 90 s reply alert shows a banner and beeps once
- [x] Entry: Centre reveals the CW
- [x] Entry: the long Markdown entry renders and scrolls
- [x] Entry: a threaded reply shows `↳`
- [x] Entry: replying to a reply sets the `↳ @name` marker
- [x] Entry: bookmark, watch and delete (own) work; delete on others' entries is refused
- [x] Composer: a multi-line body; the `n/4096` counter
- [x] Composer: 4 topics are rejected
- [x] Composer: the third post within a minute shows "Slow down"
- [x] Composer: posting opens the new entry
- [x] Composer: Back asks to discard

**Guilds (M9):**

- [ ] Map opens the guild list from Home, a room and the Feed; signed out it does nothing
- [ ] Map in the Composer asks "Discard draft?"
- [ ] The list shows my guilds first under `── my guilds ──`, then all guilds, with roles
- [ ] Down pages in more guilds and then wraps
- [ ] Centre opens a guild and lists its threads below a pinned + New thread row; Centre or a tap on that row opens New thread
- [ ] A thread opens in Entry; a reply posts
- [ ] Back from the thread returns to the guild, and Back again to the list
- [ ] New thread: Title, Body and Topics only; Post asks "Post thread?" and opens it
- [ ] Join asks with the limit and joins; the role shows in the list
- [ ] Leave asks (member guild adds "Your badge will be cleared."), then leaves
- [ ] Make my guild works for an apprenticeship
- [ ] Join on a full account shows the server's message; Leave as founder shows "Manage this on the web"
- [ ] Info shows the details; Centre on the link shows its QR code
- [ ] Members lists `@name · role · age` and pages
- [ ] A new thread in one of my guilds shows a banner and beeps
- [ ] Home → Guilds opens the list (every board)

**People (M9):**

- [ ] A room's person menu and a message's menu open the Profile; Back returns to the room
- [ ] A conversation's room menu → Profile opens the partner
- [ ] An entry's and a reply's menu → Author's profile; Back returns to the entry, and Back again to its list
- [ ] Guild Members: Centre on a member opens their profile
- [ ] The profile shows name, guild, number, joined, active, counts, website and bio, and scrolls
- [ ] Follow asks with the limit, then shows "Following @name" and `you follow them`; Unfollow undoes it
- [ ] Follow on someone already followed (from the website) shows "Already following"
- [ ] Message opens a C-Mail conversation
- [ ] Poke asks, then "Poked @name"; a second within the hour shows "Slow down"
- [ ] Entries lists their public entries and pages; an entry opens and Back returns to the list
- [ ] A user blocked on the website shows `you blocked them` and no Follow, Message or Poke
- [ ] My own profile has no Follow, Message or Poke
- [ ] An unknown username shows "No such user"

**Web config (`m9`):**

- [x] With no Wi-Fi saved: the setup AP appears, `http://192.168.4.1` loads, and nothing pops up
- [x] Scan lists networks; saving one restarts the device onto it
- [x] `http://monster-cyberspace.local` and the IP both load the page
- [x] Status shows the version, IP, signal, battery and chat state
- [x] Removing a saved network works; with five saved, adding a sixth is refused
- [x] Display: text size and buzzer change on the device at once; the time zone changes the clock
- [x] Setting a page password → the browser asks for Basic auth (user `admin`); clearing it removes the prompt
- [x] Setting an AP password → WPA2 after a factory reset; clearing it → open again
- [x] Restart works; Factory reset (two confirms) → setup mode with everything erased
- [x] Home screen → Factory reset… → Erase everything does the same (now under Home → Settings)

**Device Settings (`m9`):**

- [x] Home → Settings: Turn setup AP on → the AP appears with `http://192.168.4.1` while Wi-Fi stays up; Turn off removes it
- [x] Log out → confirm → Setup screen; Wi-Fi kept; signing in again works
- [x] Factory reset… → Erase everything → setup mode with everything erased
- [x] With the saved network switched off for 5 minutes, the setup AP comes up; when the network returns (nobody joined) it goes away

**Touch UI regression (`m9`):**

- [ ] Every menu and confirm in Room, Entry, Composer, Feed and Settings behaves as before the touch UI: Up/Down wrap, Centre/Right pick, Back/Left close, Cancel preselected
- [ ] Settings and web config show no Orientation; Home is the usual list

**Open hardware checks (Wio Tracker L2, `wio_l2`):**

Buttons: BOOT tap = Back, BOOT hold (0.6 s) = Home; Wake tap = screen off
(while dark: the 10 s screensaver), Wake hold (1 s) = screen off / wake.

- [x] Boots: the serial log shows `[boot] … on WioL2`, `[wio-io] ready`, and `[touch] GT911 … at 0x5D`
- [x] Splash shows `· WioL2`
- [x] Display: landscape, right way up, nothing cut off at the edges; colours right (red is red, not blue; no inverted black)
- [ ] Backlight comes on at boot, and goes off and back on with Wake hold
- [ ] Battery %: Settings and the web Status page show a sensible value; it's `-1`/blank with no cell
- [ ] Beep: a mention or C-Mail alert plays a tone with the buzzer on, with no click between sounds
- [ ] Buttons: BOOT tap goes back, BOOT hold goes Home; Wake tap turns the screen off, a Wake tap while dark shows the screensaver for 10 s, Wake hold wakes it
- [ ] Tap accuracy: in each of the four orientations, the `‹` (top-left), `⋯` (top-right, in a room) and the bottom-left and bottom-right Home tiles or keyboard keys respond where tapped (this confirms the Portrait and Portrait 180 touch direction)
- [ ] Every screen by touch: Home tiles, Rooms, Room (tap a message, hold for the menu, the drawer, the menus), C-Mail, Feed (drag, swipe a page, load more at the end), Entry, Composer (fields, checkboxes, `⋯` Post/Discard), Settings, Login
- [ ] Keyboard: tapping a field docks it and hides it again with `▼`; all three pages (`?123`, `#+=`, `ABC`); the emoji key beside `?123` opens the emoji tray; `⇧` one-shot and double-tap caps lock; `⌫`; enter sends in a room and makes a new line in the Composer Body; the keys span the screen's full width in every orientation and text size (on the Wio L2 in portrait too, where they were narrower)
- [ ] Bezel strip: after the screen goes off and wakes, in each orientation, the 4 px edge outside the UI stays black (it showed as a grey bar at the top until a reboot)
- [ ] Keyboard goes away on Back out of a room, on a screen change and when the screen turns off
- [ ] `‹` tap goes back and hold goes Home; `⋯` opens the screen menu; a swipe right from the left edge goes back; a tap on a banner dismisses it; tapping outside a menu closes it
- [ ] Touch never wakes a dark screen, and a finger left down across a screen change fires nothing on the new screen
- [ ] Orientation from Settings and from web config (Display) applies at once and survives a reboot; in portrait no screen has text cut or overlapping (Settings and Setup lines wrap)
- [ ] Wi-Fi setup (`wio_l2`, nothing saved): the AP is named `Monster-Cyberspace-WioL2-Setup` and `http://192.168.4.1` loads

**T-Deck Plus (`tdeck`):**

- [ ] Boots: the serial log shows `[boot] … on TDeck`, `[kb] keyboard found` and `[touch] GT911 … at 0x5D`
- [ ] Splash shows `· TDeck`
- [ ] Display: landscape with the keyboard below, right way up, nothing cut off; colours right. If it's mirrored or upside down, change `PANEL_MADCTL` in `src/hal/tdeck/pins_tdeck.h` (0x60 now; try 0xA0, 0x00 or 0xC0 with MV for landscape)
- [ ] Touch: the `‹` (top-left), `⋯` (top-right, in a room) and the four corner Home tiles respond where tapped. If taps land mirrored or a half turn off, change `TOUCH_ROT` in `pins_tdeck.h` (2 now)
- [ ] Every key types the right character, with Shift, Alt and Sym
- [ ] Backspace deletes while typing; with nothing to delete it goes back; holding it in a room clears the input and then stays in the room
- [ ] Trackball: each roll moves the matching way (lists and Home tiles); a click selects; rolling then clicking opens the tile it stopped on
- [ ] Holding the click 2 s turns the screen off, and releasing it selects nothing
- [ ] With the screen off, a key, a roll, a click and a touch each wake it, and none of them types, moves, selects or taps
- [ ] Tapping a text field focuses it without the on-screen keyboard; there's no Orientation item in Settings
- [ ] `⋯` and a long-press open the palette in a room
- [ ] Beep: a mention or C-Mail alert plays a tone with the buzzer on
- [ ] Battery %: Settings shows a sensible value; the charging state follows the USB cable
- [ ] GPS: outdoors with Wi-Fi off, `[gps] fix, …` and `[time] set from GPS` within 15 min, then `[gps] off`; no log line shows coordinates
- [ ] SD (FAT32 card): Settings → Back up to SD card, then Restore from SD card…, both work
- [ ] Pulling the card mid-backup gives "SD write failed", and the panel keeps drawing
- [ ] Wi-Fi setup (`tdeck`, nothing saved): the AP is named `Monster-Cyberspace-TDeck-Setup` and `http://192.168.4.1` loads
- [ ] Regression after the shared-driver change: the M9 panel, the Wio touch and both boards' battery % still work as before

**CrowPanel Advance 3.5" (`crowpanel35`) and 5.0" (`crowpanel50`):**

- [ ] Boots: the serial log (115200, the CH340 port) shows `[boot] … on CrowPanel35` / `CrowPanel50` and `[touch] GT911 … at 0x5D` (or 0x14)
- [ ] 5.0": the log names the board revision (`V1.0 board (PCA9557)` or `V1.1+ board (MCU)`) and the backlight comes on
- [ ] Display: landscape, right way up, colours right, nothing cut off. On the 3.5" a wrong half turn is `offset_rotation` in `src/hal/crowpanel/panel_ili9488.cpp` (3 now)
- [ ] Touch: `‹`, `⋯` and the four corner Home tiles respond where tapped, in every orientation. 3.5": `readTouch` in `board_crowpanel35.cpp`; 5.0": `readTouch` in `board_crowpanel50.cpp` and the rotate-copy in `panel_rgb800.cpp`
- [ ] Settings → Orientation: all four turns draw upright and full size (on the 5.0", note which portrait is the right way up)
- [ ] The status bar is taller, with bigger text and icons, and easy to tap
- [ ] The on-screen keyboard docks and types in every orientation
- [ ] 5.0": scrolling a long room log redraws without tearing or stale rows
- [ ] 3.5" SD (FAT32 card): Back up to SD card, then Restore from SD card…, both work
- [ ] 3.5" GPS (module on UART1, optional): `[time] set from GPS` outdoors with Wi-Fi off
- [ ] Wi-Fi setup (nothing saved): the AP is named `Monster-Cyberspace-CrowPanel35` / `…-CrowPanel50` and `http://192.168.4.1` loads

**T-LoRa Pager (`pager`):**

- [ ] Boots: the serial log (USB) shows `[boot] … on Pager`, `[pager-io] 0x…` (the expander) and `[kb] keyboard found`
- [ ] Display: landscape, right way up, colours right, nothing cut off or shifted. Mirrored or upside down: `PANEL_MADCTL` in `src/hal/pager/pins_pager.h` (0xB8 now); a band of noise or a cut edge: `PANEL_ROW_OFFSET` (49 now)
- [ ] Wheel: turning it up moves the selection up, one row per detent, in lists and on Home. If reversed, flip `kPositiveIsUp` in `src/hal/pager/wheel_pager.cpp`
- [ ] Wheel click selects; holding it 2 s turns the screen off and selects nothing
- [ ] Every key types the right character, with Shift and Sym; Space, Enter and Backspace work; holding Backspace repeats
- [ ] Sym + Backspace goes Home; Sym + Enter opens the palette on the Feed list
- [ ] While typing, Sym opens the symbol table: the wheel steps one symbol at a time and wraps, a click inserts, a letter types its Sym character and closes it; Sym again switches to the emoji tray, where a click inserts; Backspace or a BOOT tap closes either
- [ ] BOOT: a tap goes back, a hold goes Home
- [ ] With the screen off, a key, a wheel turn and a click each wake it, and none of them types, moves or selects
- [ ] Beep: a mention or C-Mail alert plays a tone on the speaker with the buzzer on
- [ ] Battery %: Settings shows a sensible value; the charging state follows the USB cable
- [ ] RTC: after a reboot with Wi-Fi off, the clock is right at once (`[time] set from RTC`)
- [ ] GPS: outdoors with Wi-Fi off, `[time] set from GPS` within 15 min, then `[gps] off`; no log line shows coordinates
- [ ] SD (FAT32 card): Back up to SD card, then Restore from SD card…, both work
- [ ] Wi-Fi setup (`pager`, nothing saved): the AP is named `Monster-Cyberspace-Pager-Setup` and `http://192.168.4.1` loads
- [ ] Regression after the shared-driver change: the Wio L2 speaker and the M9/T-Deck panels still work as before

**T-Deck Pro (`tdeck_pro`):**

- [ ] Boots: the serial log (USB) shows `[boot] … on TDeckPro`, `[kb] keyboard found` and `[touch] CST328` or `[touch] CST3530`
- [ ] E-paper: portrait, black on white, nothing cut off; the first frame is a full refresh, typing updates with partial refreshes once you pause, and ghosting clears every so often
- [ ] The left edge of the text clears the bezel (`PANEL_LEFT_INSET`, 6 px, in `pins_tdeck_pro.h`), and taps still land on what they touch
- [ ] Selections, the Home tiles, the symbol table and error banners are outlined, not filled; the splash cursor doesn't blink
- [ ] Settings and web config show no Theme item
- [ ] Every key types the right character, with Shift and Sym; holding Backspace repeats; Alt + W/A/S/D move, and repeat when held
- [ ] Sym/Alt + Backspace go back, Sym/Alt + Enter open the palette, Sym + Space and Alt + H go Home, Alt + C/M/F open cIRC, C-Mail and Feed
- [ ] Keys typed quickly during a refresh are not lost
- [ ] Touch: a tap lands where the finger is, and a swipe scrolls
- [ ] The setup screen shows "Log in on device" and "Restore from SD" (with a backup on the card) as buttons, side by side or stacked at bigger text sizes, and each works
- [ ] Confirms (Restore, Log out, Factory reset…) show Cancel and the action as two buttons above the hint; each works, and a tap outside cancels
- [ ] C-Mail shows one button per conversation: `@name` (and the unread count) on the first line, the last message cut to one line in dim under it; tapping opens it, and "New conversation…" opens the username line
- [ ] The room list and Settings are buttons; the status bar shows `‹` and `⋯`; holding a log row opens its menu, shown as label-wide buttons two a row at the bottom left, over the log (Reply, Report… and their confirms; entries and replies too); tapping a Feed row opens the entry
- [ ] Nicks in the room log and entry replies are bold and still legible at every text size
- [ ] Side strip (room, conversation, C-Mail, Feed, entry): ▲/▼ move the selection, ● sends or opens the room menu when nothing is selected and opens the reply/report menu on a selected message; it steps aside when the member drawer is open and nothing on the screen is cut off
- [ ] Mic key while typing opens the emoji tray; Sym + Mic types `0`; elsewhere the Mic key does nothing
- [ ] Side button: turns the screen off (the panel keeps the still splash), and on again; keys don't wake it
- [ ] Battery %: Settings shows a sensible value; the charging state follows the USB cable
- [ ] GPS: outdoors with Wi-Fi off, `[time] set from GPS` within 15 min, then `[gps] off`
- [ ] SD (FAT32 card): Back up to SD card, then Restore from SD card…, both work
- [ ] Wi-Fi setup (nothing saved): the AP is named `Monster-Cyberspace-TDeckPro` and `http://192.168.4.1` loads

**Mesh Deck (`mesh_deck`):**

- [x] Boots: the serial log (UART0, CH340) shows the `[INFO] [APP] … on Mesh Deck 1.0` banner, `[meshdeck] FT6636 ready`, `MAX17048 ready` and both keyboard halves found (2026-10-29)
- [ ] Panel: landscape, upright, not mirrored, colours right (`PANEL_MADCTL` 0xA0, inverted)
- [ ] Touch: a tap lands where the finger is in every corner (`TOUCH_ROT` 0), and a swipe scrolls
- [ ] D-pad arrows move the right way and repeat when held; Select selects, held turns the screen off and on; L1 goes back, held goes Home; R2 and BOOT turn the screen off and on; the power button does nothing in the UI
- [ ] Every key types the right character, with Shift, Sym and Alt held or tapped; Del deletes and repeats, then goes back; Tab opens the palette; Mic opens the emoji tray while typing; Sym opens the symbol table while typing (Sym again: emoji); Alt/Fn + W/A/S/D, Del, Enter, H, C, M, F
- [ ] Unplugging and replugging the keyboard module: `keyboard … half lost` / `found`, and the on-screen keyboard shows only while it's out
- [ ] Notification light: a mention blinks the front LED twice a second in the chosen colour; it stops once read or after the timeout; Off keeps it dark; picking a colour in Settings or web config blinks it once
- [ ] Separate lights (2026-11-09): with the keyboard module, a new C-Mail blinks only the left half's LED and a Feed notice only the right half's, neither on the front LED; Settings and web config name them Left light (C-Mail) and Right light (Feed), and picking their colour previews on that LED; with the keyboard unplugged at boot both blink on the front LED and Settings says C-Mail light and Feed light
- [ ] Battery %: Settings shows a sensible value; the charging state follows the USB cable
- [ ] GPS: outdoors with Wi-Fi off, `[time] set from GPS` within 15 min, then `[gps] off`
- [ ] With the LoRa/GPS module: the log shows `[meshdeck] LoRa radio asleep` and the high-pitched whine is gone; without one, `[meshdeck] no LoRa radio`
- [ ] After flashing, the board restarts on its own; if the screen stays dark, note it (camillia-mt needed a power cycle there)
- [ ] Wi-Fi setup (nothing saved): the AP is named `Monster-Cyberspace-MeshDeck` and `http://192.168.4.1` loads
- [ ] Home is eight tiles in a 4x2 grid (unread first), in every text size and orientation, with and without the keyboard module (messages shows `N mentions` while unread); Settings is a button grid: the d-pad moves the highlighted outline and scrolls to it, Select opens, Left from the first column and L1 go Home, taps work; dragging or tapping hides the outline (Settings and Home), and the next d-pad press only brings it back

**My profile from Home (any board with People):**

- [ ] Touch boards: Home is eight tiles, two to a row, with `profile` and `@you` before settings; no tile is alone on a row; the d-pad moves between them in the grid (no wide first row); a build without People (none today) still has unread across the top
- [ ] Keyed boards (M9, Pager, T-Deck Pro list, Cardputer ADV): the Home list has **Profile** before Settings
- [ ] Profile opens your own profile, with no Follow, Message or Poke and no ⋯; Back goes Home
- [ ] Under the bio (any profile): touch boards show Entries, Guild (with a guild), Website (with a website) and Refresh as one row of outlined buttons, or two rows when the labels don't fit (Large text, narrow panels); each tap opens it; keyed boards show them as a list
- [ ] With keys (M9, Mesh Deck, T-Deck Plus, Pager, Cardputer ADV): Down scrolls the profile, then at its end moves into the links (outlined); the arrows pick, Centre opens; Up from the first link goes back to scrolling; Centre on your own profile goes straight to the links
- [ ] Someone else's profile: Centre or ⋯ opens only Follow/Unfollow, Message and Poke; Entries, Guild, Website and Refresh are no longer in that menu
- [ ] A long bio still scrolls fully above the links (drag and keys), and the links never cover it; a profile that fails to load says "couldn't load: try Refresh" and Refresh works
- [ ] Entries lists your entries, newest first, pages with Down, and Centre opens one; Back returns to the list, then the profile
- [ ] Live (human only): does the list include your non-public entries? (`GET /v1/users/<you>/posts`; note the answer in docs/USE.md's People section)
- [ ] With no entries, the list says "no entries yet"; signed out, Profile shows "Not signed in"

- [ ] After the shared Attaky Core code (`src/hal/attaky/`, 2026-11-01): it still boots with `[meshdeck] FT6636 ready`, `MAX17048 ready` and both keyboard halves found, and the d-pad, keyboard, touch, LEDs and battery behave as before

**Cyber Deck Plus (`cyber_deck_plus`):**

The contributor flashed PR #6's first version and used the panel, touch,
keyboard, gamepad and the Feed on the device (2026-11-02); the HAL has
changed since (shared Core code, audio idle, key queue), so every line below
is open.

- [ ] Boots: the serial log (UART0, CH340) shows the `[INFO] [APP] … on Cyber Deck Plus 1.0` banner, `[cyberdeck] FT6636 ready`, `MAX17048 ready`, `NS4168 ready`, both keyboard halves and both gamepad halves found, and `microSD card mounted` with a card in
- [ ] Panel: landscape, upright, not mirrored, colours right (`PANEL_MADCTL` 0xA0, inverted)
- [ ] Touch: a tap lands where the finger is in every corner (`TOUCH_ROT` 0), and a swipe scrolls
- [ ] Core buttons as on the Mesh Deck: d-pad, Select (held: screen off and on), L1 (held: Home), R2 and BOOT toggle the screen; the screen-off hint reads "press R2 to wake" and R2 does wake it
- [ ] Gamepad: the D-pad moves and repeats when held; A selects, held turns the screen off and on; B and L1 go back, held go Home; A never also moves Right; X, Y, L2, R1, R2 and the FN keys do nothing
- [ ] Unplugging and replugging the gamepad: input keeps working from the Core and keyboard; after replugging, `gamepad … half found` and it works again
- [ ] Keyboard module: every key as on the Mesh Deck; unplug and replug as there
- [ ] Mashing keys on the keyboard, the gamepad and the Core at once drops nothing that matters and never hangs
- [ ] Speaker: with the buzzer on, a mention and a C-Mail beep cleanly (no click at the start or end); with nothing playing there is no hiss, hum or pop, including the moment, 1 s after a beep, when the I2S channel stops, and the next beep after it
- [ ] Speaker at boot: no pop or noise from power-on to the splash
- [ ] SD (FAT32 card): Back up to SD card, then Restore from SD card…, both work; with no card, Settings says so
- [ ] Notification light: as on the Mesh Deck
- [ ] Battery %: Settings shows a sensible value; the charging state follows the USB cable
- [ ] Wi-Fi setup (nothing saved): the AP is named `Monster-Cyberspace-CyberDeckPlus` and `http://192.168.4.1` loads
- [ ] The flasher (GitHub Pages and monster.sumat.org) lists "Attaky Cyber Deck Plus" and flashes the release image; OTA finds `cyber-deck-plus` images

**Feed New entry row, connection state and Following (any board, PR #6):**

- [ ] The Feed opens with **+ New entry** selected; Centre (or a tap) opens New entry; Down moves to the newest entry; the empty, loading and offline lines show under the row, not over it, in every text size
- [ ] Returning from an entry to the Feed keeps that entry selected, not the New entry row
- [ ] With Wi-Fi up, signed in and no room open (after boot, and after the screen goes off and on), the status marker is ● and the Feed, Entry, Composer and C-Mail don't say "offline"
- [ ] Signed out (Log out, Wi-Fi up), the marker is ✕, not ◌
- [ ] In a room, the marker goes ◌ while the stream reconnects and ● once it's live
- [ ] Entry: Tab (on keyboard boards) opens the entry menu, also with text in the line, and the text stays
- [ ] Messages no longer offer Add friend / Remove friend (device friends were removed)
- [ ] Home → Following: lists recent Feed entries by people you follow (as on the website), newest first; Down at the end (⋯ Load older on touch) reads further back; opening an entry and Back shows the list without reloading; Refresh reloads it; after following or unfollowing someone the next visit reloads; Back goes Home

**Feed Topics (any board with the Feed; the demo build first):**

- [ ] The Feed's palette (Ctrl/Sym, ⋯ on touch boards) has **Topics** after Bookmarks; it opens a list titled `Topics`, busiest first, each row `#name` (one size up) over `N entries` (`1 entry` for one)
- [ ] While it loads it says "loading…"; offline it says "offline"; a failed fetch says "couldn't load: Ctrl, Refresh" (`⋯, Refresh` on touch) and Refresh works
- [ ] Leaving and reopening Topics doesn't fetch again; Refresh does; after Log out and back in it fetches again
- [ ] Centre, Right or a tap opens a topic: the title is `#name`, its entries newest first; Down on the last loads the next page; an empty topic says "no entries"
- [ ] Back: entry → the topic → Topics (same topic selected) → the Feed
- [ ] Palette in a topic's list has only Refresh and Text size; in Topics, Refresh and Text size
- [ ] Every text size, and the T-Deck Pro's side strip and Cardputer ADV: rows fit and nothing overlaps
- [ ] Live (human only): Topics matches the website's topics and counts; is `GET /v1/topics` paged (does the device list stop short of the website's)? A topic's entries match the website

**Cardputer ADV (`cardputer_adv`):**

- [ ] Boots: the USB-CDC log shows `[boot] Monster for Cyberspace … on Cardputer` and no TCA8418 or ES8311 errors
- [ ] Panel: landscape, upright, not mirrored, colours right, nothing cut off at any edge (`PANEL_MADCTL` 0x60, column offset 40, row offset 53, inverted); colour themes show in colour (`RC_MONO_CELLS=0`)
- [ ] Panel push speed with no PSRAM: scrolling a room and moving through lists redraw without visible tearing or lag (frames go out a strip of rows at a time)
- [ ] Keyboard map: every key types the right character, with Shift held; Fn + `;` `.` `,` `/` are Up, Down, Left, Right; `` ` `` is Back; Enter selects; Backspace deletes and repeats when held, then goes back; Fn + Backspace goes Home; Ctrl opens the screen's commands (the Composer's Post…, the Feed's and a room's menus); Fn, Opt, Alt and Tab alone type nothing
- [ ] Backlight: on at boot; off after the screen timeout and back on with any key (that key does nothing else)
- [ ] Battery %: Settings shows a sensible value; the charging state follows the USB cable
- [ ] Beep: a mention beeps through the speaker (ES8311 clocked from BCLK, no MCLK line: reg 0x01 = 0xB5, 0x02 = 0x18); if silent or distorted, log the codec's register reads
- [ ] SD (FAT32 card): Back up to SD card, then Restore from SD card…, both work; restoring another board's backup keeps Compact and skips OTA, mascot and text-size keys
- [ ] TLS heap headroom: after signing in, the log's `[mem] signed in: heap free … largest …` line; note both, then open a room and send, and watch for out-of-memory or TLS errors
- [ ] Room read and send: the room list loads, a room shows its messages and new ones arrive live; a typed message sends once; a wide emoji in a message shows `?` in two cells and the line stays aligned
- [ ] C-Mail: the list loads, a conversation shows its messages and new ones arrive live, a typed message sends once, and a new conversation starts from the list; the heap stays clear of out-of-memory or TLS errors
- [ ] Feed and profiles: the Feed loads, an entry opens with its replies (30 at most), a reply and a new post send once; Author's profile opens, and follow, unfollow and poke work; the heap stays clear of out-of-memory or TLS errors
- [ ] Home and Settings show no Guilds, Auto-update, Mascot, Text size, spell or emoji entries (Settings' Firmware line shows only the version), and web config has none of their sections
- [ ] Wi-Fi setup (nothing saved): the AP is named `Monster-Cyberspace-Cardputer` and `http://192.168.4.1` loads
- [ ] Unread: Home lists `Unread  N` second (after Messages); it opens the Unread screen with C-Mail, mentions and Feed notices newest first; opening one goes there and Back returns; Mark all read asks, then clears them
- [ ] Unread heap: with a full inbox (several unread C-Mails, mentions and Feed notices), sit on Home, then on the Unread screen, for a minute each with Wi-Fi up; the `[mem]` free and largest-block numbers stay steady (no slow fall), and a room still opens and sends without out-of-memory or TLS errors
- [ ] Flasher: picking M5Stack Cardputer ADV hides Make your Fluffy and Phrases, and Install writes the 8 MB factory image; a reflash without erase keeps the settings

**T-Display P4 (`tdisplay_p4`):**

- [ ] Boots: the USB log shows `[boot] … on TDisplayP4`, `[tdp4] RM69A10 up 568x1232`, `[haptic] AW86224 up …` and `[tdp4] LoRa radio asleep` (or `no LoRa radio`), and no `XL9535 not found`, `no GT9895 touch` or Wire1 errors
- [ ] Panel: lights at boot, colours right (no red/blue swap), nothing cut off; every logical pixel is a clean 2x2 block in all four rotations
- [ ] Rounded corners: in every rotation (and with the keyboard), the status bar, hint line and button corners sit clear of the glass's corner arcs, with no wider black border than needed; tune `CORNER_INSET` in `pins_tdisplay_p4.h` (16 native px, 32 panel px); taps in the black margin land on the nearest edge
- [ ] Tearing: scrolling a room or a long list and switching screens show no torn or half-drawn frames (the DPI frame buffer is written with no vsync); note any in the log of this check
- [ ] Panel sleep: the screen timeout and the side button turn it dark and back on, lit and correct (`displaySleep` sends display off 0x28 and sleep in 0x10, then sleep out 0x11 and display on 0x29; wadamesh used only 0x28/0x29); if it stays dark after waking, try dropping 0x10/0x11
- [ ] Restart: Settings → Restart, an OTA install and web config's restart all bring the panel back lit (`[tdp4] restarted (full reset)` in the log)
- [ ] First boot (factory reset): portrait (rotation 1), the right way up
- [ ] Touch axes: in each of the four orientations (no keyboard), a tap lands where the finger is at all four corners and the middle, and a swipe scrolls the right way
- [ ] Touch address: the GT9895 answers at 0x5D (the probe tries only that; the log says `no GT9895 touch at 0x5D` otherwise, then try 0x14)
- [ ] Wi-Fi through the C6 (ESP-Hosted 2.12.13 image, docs/BUILD.md): Settings → Wi-Fi scans and joins; web config loads; the setup AP is named `Monster-Cyberspace-TDisplayP4` and `http://192.168.4.1` loads; a P4 OTA install leaves Wi-Fi working
- [ ] Keyboard expansion fitted with the power off: the log shows `[tdp4] keyboard expansion found`; the screen is landscape above the keys and the right way up (rotation 2); Settings and web config show no Orientation; a cursor is drawn and no on-screen keyboard docks
- [ ] Keyboard removed with the power off: `no keyboard expansion`, and the orientation saved before comes back
- [ ] Auto orientation (without the keyboard): the log shows `[tdp4] IMU: ICM20948` (or `QMI8658`) at boot; Settings → Orientation lists Auto first and shows Auto by default; held in each of the four ways, the screen turns upright within about half a second (the log shows `[tilt] g x y z: <rotation>`); lying flat or at a diagonal it stays put; picking a fixed orientation locks it, and Auto follows the tilt again; with the keyboard fitted there is no `IMU` line and it stays landscape. If a way comes out wrong, flip `IMU_SX`/`IMU_SY` (or swap `IMU_AX`/`IMU_AY`) in `pins_tdisplay_p4.h`
- [ ] Keys: every key types the right character, with Shift, Sym and Caps Lock (Caps Lock lights the keyboard's LEDs); modifiers lapse after 1.5 s; arrows move and repeat; Backspace deletes, repeats, then goes back; Esc and Alt + Backspace go back; Enter selects; Tab opens the palette; the emoji key opens the tray while typing
- [ ] Keyboard light: F11 steps Low, Medium, High, Off (Medium on first boot); Settings → Keyboard light matches; the keys go dark with the screen and come back when it wakes
- [ ] Keyboard with an SD card fitted: keys still work while the slot is unpowered between backups (SD power off, GPIO45 is the keyboard's SCL), and after a backup and a restore
- [ ] Haptics: a tap on a button, row or tile buzzes briefly (about 15 ms); a tap on nothing doesn't; a mention, C-Mail and Feed reply each buzz longer (about 120 ms), with the buzzer on or off
- [ ] Haptics settings: Settings → Tap vibration and Alert vibration off stop each buzz; web config's Vibrate on tap and Vibrate on alerts (Display) do the same; both survive a restart and a backup and restore; no other board shows them
- [ ] Speaker: with the buzzer on, a mention and a C-Mail beep through the speaker (ES8311 at 44.1 kHz on Wire1), clean, with no click between beeps; beeps and buzzes together don't stall the UI
- [ ] GPS: outdoors with Wi-Fi off, `[time] set from GPS` within 15 min, then `[gps] off` (wake on XL9535 bit 9)
- [ ] RTC: the time set by NTP or GPS survives a power cycle with Wi-Fi off
- [ ] Battery gauge (BQ27220): Settings shows a sensible percentage; the charging state follows the USB cable
- [ ] SD (FAT32 card, 4-bit, mounted through ESP-IDF): Back up to SD card, then Restore from SD card…, both work
- [ ] Side button: turns the screen off, and on again; without the keyboard a touch doesn't wake it, with it any key or touch does (and does nothing else)
- [ ] Keyboard: F1 Home, F2 messages (again: the room list), F3 C-Mail, F4 Feed, F5 Guilds, F6 your profile, F7 Settings, from any screen (while typing, and with the emoji tray open too); F10 shows the function-key table, lined up on every screen (Home and the Feed too), and any key or tap closes it
- [ ] Keyboard: Settings pickers (Theme and the rest) show a cursor the arrows move; Enter sets, Esc cancels
- [ ] Flasher: picking LilyGO T-Display P4 installs the factory image (ESP32-P4 chip family, bootloader at 0x2000) and it boots; a reflash without erase keeps the settings

**Tanmatsu (`tanmatsu`; flashing it replaces the launcher):**

- [ ] Boots: the USB log shows `[boot] … on Tanmatsu` and `[tanmatsu] ST7701 up 480x800`, with no `ST7701 … failed`
- [ ] Panel: lights at boot (backlight through the coprocessor), landscape above the keys and the right way up (else change `PANEL_ROTATION` in `pins_tanmatsu.h`), colours right (no red/blue swap), nothing cut off, every logical pixel a clean 2x2 block; if the panel stays dark, try the DSI PHY LDO at 1830 mV (`DSI_LDO_MV`) as on the T-Display P4
- [ ] Tearing: scrolling a room or a long list shows no torn or half-drawn frames
- [ ] Screen off and on: the bottom side button and the screen timeout turn it dark and back, lit and correct; Settings brightness levels look right
- [ ] Restart: Settings → Restart, an OTA install and web config's restart bring the panel back lit
- [ ] Wi-Fi through the C6 (its own esp-hosted-tanmatsu image): the log shows the hosted link up; Settings → Wi-Fi scans and joins; web config loads; the setup AP is named `Monster-Cyberspace-Tanmatsu` and `http://192.168.4.1` loads. If the link never comes up, note the log: the C6 image may not match Arduino's ESP-Hosted host
- [ ] Keys: every key types the right character, with Shift held (either side); AltGr and Shift+AltGr give the accented letters; holding Ctrl, left Alt or the logo key types nothing; arrows and Backspace repeat; Backspace deletes, then goes back; Esc goes back; Return selects; Tab opens the palette; the logo key tapped alone goes Home
- [ ] Function keys: F1 Home, F2 messages (again: the room list), F3 C-Mail, F4 Feed, F5 Guilds, F6 your profile, Fn+F1 Settings, from any screen; Fn+F4 shows the Tanmatsu's function-key table with its Ctrl row, lined up, and any key closes it; Fn+Space and Ctrl tapped alone open the emoji tray while typing; Ctrl tapped alone elsewhere opens the palette, and Ctrl held with a key does neither
- [ ] Tab opens Post / Discard in New entry and New thread and the commands elsewhere; the hints say "tab post" and "tab cmds"; Fn+F4 lists Tab
- [ ] Volume up moves Up in lists and repeats when held
- [ ] Rooms: the user list is docked on the right at first; the ✕ at its top right, Right while in it (Right moves in, Right again closes), and the room menu's Hide user list each close it (messages take the full width; Left or Back in the list returns to the chat and leaves it open); Right at the end of the line, an edge swipe and Show user list bring it back, and the choice survives other rooms and a reboot
- [ ] Keyboard light: Fn+F5 steps Low, Medium, High, Off (Medium on first boot); Settings → Keyboard light matches; the keys go dark with the screen
- [ ] Brightness: the backlight runs on a 6% to 28% duty band (as wadamesh does), so 100% looks as bright as before, 10% is dim but readable, and each Settings → Brightness step shows a change
- [ ] LEDs: the power LED is dim green (Settings → Power light changes its colour at once); the radio LED is yellow while Wi-Fi looks, green once joined, blue with only the setup AP up, and the Wi-Fi joined / setup AP / looking colours change each within a second; Settings → LED brightness dims all three LEDs together at each stop, Dim still visible, Cancel restores it; all of these survive a reboot and a backup restore; a mention blinks the messages LED in the Mention light colour, a new C-Mail the A LED (middle right) in the C-Mail light colour and a Feed notice the B LED (bottom right) in the Feed light colour, and none of C-Mail or Feed on the messages LED; picking the C-Mail or Feed colour previews on A or B; Light timeout and Off work
- [ ] Bottom side button (volume down): a press turns the screen off and on; keys (Enter too) do nothing while dark or on the screensaver; the power button does nothing in the UI, and holding it 2 s still cuts the power
- [ ] Speaker: with Alert sound on, a mention and a C-Mail beep through the ES8156, clean, with no hiss between beeps (the amplifier is off between them); the Alert sound slider changes the loudness
- [ ] Battery: Settings shows a sensible percentage that doesn't jump around (a half-full cell near 50%, not near 0%); the charging state follows the USB cable; with no cell fitted it shows no percentage
- [ ] RTC: the time set by NTP survives a power cycle with Wi-Fi off
- [ ] SD (FAT32 card, 4-bit): Back up to SD card, then Restore from SD card…, both work
- [ ] Back to the launcher: reinstalling it from Nicolai Electronics' web installer brings the Tanmatsu launcher back

**Tab5 (`tab5`; spec 2026-11-17 §9):**

Checked on a Tab5 with the ST7121 panel and the Tab5 Keyboard
(2026-11-17/18): every item below passed but Auto orientation, added
later. The ST7123 and ILI9881C panels are untried.

- [x] Boots: the USB log shows `[boot] … on Tab5` and `[tab5] panel ST7123` (or ST7121, ILI9881C), with no `[tab5] no panel`
- [x] Panel: lights at boot, upright, colours right (no red/blue swap), nothing cut off, every logical pixel a clean 2x2 block, in all four rotations (Settings → Orientation, without the keyboard); landscape by default; if it stays dark or rolls, note the panel and try its timings in `panel_tab5.cpp`
- [ ] Auto orientation (without the keyboard): the log shows `[tab5] imu: BMI270 at 0x68` (or 0x69) at boot; Settings → Orientation lists Auto first and shows Auto by default; held in each of the four ways, the screen turns upright within about half a second (the log shows `[tilt] g x y z: <rotation>`); lying flat or held at a diagonal it stays put; picking Landscape (or any fixed one) locks it, and Auto follows the tilt again; web config's Orientation offers Auto too; with the keyboard fitted there is no `imu` line and it stays landscape. If a way comes out wrong, flip `IMU_SX`/`IMU_SY` (or swap `IMU_AX`/`IMU_AY`) in `pins_tab5.h`
- [x] Touch: taps land under the finger in each rotation; the docked on-screen keyboard types without the keyboard; a double tap wakes a dark screen
- [x] Brightness: each Settings → Brightness step changes the backlight; screen off and on comes back lit
- [x] Restart: Settings → Restart, an OTA install and web config's restart bring the panel back lit (the log shows `[tab5] restarted (full reset)`)
- [x] Wi-Fi through the C6 (M5Stack's ESP-Hosted image): the log shows the host and slave versions and the link up; Settings → Wi-Fi scans and joins; web config loads; the setup AP is named `Monster-Cyberspace-Tab5` and `http://192.168.4.1` loads. If the link never comes up, note the log
- [x] Keyboard (fitted with the power off): found at boot; the screen locks to landscape above it, right way up (else change `kKeyboardRotation` in `board_tab5.cpp`) and Orientation is hidden; every key types its character; Sym held and tapped gives the second layer; Aa tapped (one capital, LED 0 dim), tapped twice (Caps Lock, LED 0 bright) and held; arrows, Backspace and del repeat; Backspace deletes, then goes back; Esc back; Enter selects; Tab opens Post / Discard in New entry and the commands elsewhere, hints saying "tab"
- [x] Keyboard: Alt+1…7 open Home, messages (again: the room list), C-Mail, Feed, Guilds, your profile and Settings from any screen; Alt+0 shows the Tab5's key table; Ctrl tapped alone opens the emoji tray while typing and the palette elsewhere; Ctrl or Alt held with a key types nothing; any key wakes a dark screen
- [x] Keyboard LEDs: LED 1 blinks for the last room and mentions in their colours; Light timeout and Off work; both LEDs are dark otherwise
- [x] Speaker: with Alert sound on, a mention and a C-Mail beep through the ES8388, clean, with no hiss between beeps; the Alert sound slider changes the loudness
- [x] Battery (with the battery pack): Settings shows a sensible percentage; the charging state follows the USB cable (else tune the shunt threshold in `peripherals_tab5.cpp`); without the pack it shows no percentage
- [x] RTC: the time set by NTP survives a power cycle with Wi-Fi off
- [x] SD (FAT32 card, 4-bit, mounted through ESP-IDF): Back up to SD card, then Restore from SD card…, both work
- [x] Flasher: picking M5Stack Tab5 installs the factory image (ESP32-P4, bootloader at 0x2000) and it boots; a reflash without erase keeps the settings; an OTA update installs

**CardputerZero (`scripts/build-cardputer-zero.sh --deb`; spec 2026-11-16 §10–§11):**

The probes' answers are in the spec's §11 (read over SSH on 2026-11-17):

- [x] Framebuffer: `cat /proc/fb` lists `fb_st7789v`; `fbset -i -fb /dev/fbN` for it gives 320x170 and the depth (16 or 32); the launcher's user can open it *(it is `panel-mipi-dbid` on `/dev/fb0`, also `/dev/fb_lcd`; 16 bpp; `root:video` 0660)*
- [x] Keyboard codes (`evtest` isn't installed; there is no `modifier_state` file): `evtest` on `/dev/input/by-path/platform-3f804000.i2c-event`: letters, digits, the `sym` layer and the `fn` layer send what spec §2 says; note what a one-shot and a locked shift, `fn` + U/I, `fn` + H, `fn` + S/D and the media keys send *(covered by the app's Keys item below, 2026-11-17)*
- [x] `ls /sys/class/backlight /sys/class/power_supply`: the names and `max_brightness` *(`backlight`, 0–100; `bq27220-0`)*
- [x] `aplay -l`: the default PCM plays through the speaker *(no: ALSA's default is HDMI and PipeWire owns the ES8389, so the beep goes through PulseAudio)*
- [x] `cat /etc/os-release` and `ldd --version`: Debian trixie and its glibc, as the build container *(trixie, glibc 2.41)*
- [x] `ps -o user= -p <pid>` while the app runs: which user the launcher runs it as (its `~/.config` holds the settings) *(APPLaunch runs as the login user)*

Then the app:

- [x] Install: `sudo apt install ./monster-cyberspace-cardputer-zero-vX.Y.Z_arm64.deb` pulls in nothing unexpected; **Monster for Cyberspace** shows in the launcher within a few seconds, with its icon
- [x] Start: full screen (320x170, nothing of the launcher's showing), colours right, not mirrored, nothing cut off (the UI is inset 2 px from the sides and top)
- [x] Keys: every key types the right character with `shift` held, one-shot and locked, and with `sym`; `fn` + F X Z C are arrows, `fn` + L/M Up/Down, `fn` + K Home, `fn` + 1…7 F1…F7 and `fn` + 0 / `fn` + H the key help; Enter selects; Tab opens menus; Ctrl tapped alone opens the actions (then the emoji tray) while typing and the menu elsewhere; Backspace deletes, repeats when held, then goes back; held arrows repeat
- [x] Esc: a short press goes back; holding it three seconds quits to the launcher, which redraws its home; the launcher's own long Esc also ends the app (no kill needed)
- [x] First start (nothing saved): no setup AP and no Wi-Fi screen; setup offers Log in on this device and Restore backup; Settings' wi-fi line shows the network and address
- [x] Sign-in and the live checklist below, on this build
- [x] Beep: a mention beeps; `fn` + S/D change its volume, mute silences it
- [x] Battery: Settings shows a sensible percentage; the charging state follows the USB cable
- [x] Backlight: Brightness in Settings changes it; `fn` + U/I step it; the screen timeout turns it off and a key brings it back (that key does nothing else); after quitting, the launcher has its brightness back
- [x] Web config: off at first; the setup screen offers Web config page and shows `http://<address>:8765` once it is on; Settings → Web config page refuses to switch on without a page password; with one, `http://<address>:8765` loads after `admin` and the password, shows no Wi-Fi section, and saving works; switching it off stops the page
- [x] Backup: Back up to ~/monster-cyberspace writes a file in `~/monster-cyberspace/backups/` readable by its owner only (0600); Restore from ~/monster-cyberspace… lists and restores it
- [x] Relaunch keeps the settings and the sign-in; Restart app in Settings comes back; factory reset clears the settings and keeps the backups
- [x] Remove: `sudo apt remove monster-cyberspace` drops it from the launcher and leaves `~/.config/monster-cyberspace` and the backups

**CardputerZero GTK desktop app (spec 2026-12-08):**

- [x] Install: the desktop menu shows **Monster for Cyberspace** under Internet, with its icon; APPLaunch still lists it; `fonts-terminus-otb` comes in as a recommend
- [x] The desktop entry opens the GTK window (`[boot] Monster for Cyberspace … (GTK)`); APPLaunch's start still opens on the LCD (`[boot] display: LCD`); the LCD binary started from a desktop terminal hands over to the GTK app
- [x] A second start while one runs (from either) does nothing (`[boot] already running`)
- [x] Text is Terminus in the app's theme; changing Theme and Text size in Settings restyles the window at once
- [x] Sign in (fresh config), then Rooms, a room (log, user list, sending, a mention, slash commands with Tab), C-Mail and a conversation
- [x] Feed, an entry with replies, a reply, the Composer (new entry, edit within 5 min), Watched, Bookmarks, Topics and Following
- [x] Guilds (browse, a thread, info, members, join/leave, new thread), Unread (opening each kind marks it read), Notes (write, history, delete), Programs, Search (each group's More…)
- [x] Profile: your own, Edit profile, someone else's (follow, unfollow, poke), their Entries, Replies and Guilds
- [x] Settings: each item applies and is kept after a restart; web config switches on with a page password; backup, restore and delete; factory reset
- [x] Right click and the Menu key open the same menus as `⋯`; Esc and Alt+Left go back; leaving unsent text asks first; Alt+1–9 switch sections
- [x] F11 goes full screen and back; maximise and resize keep the layout; closing the window quits cleanly (`[boot] quit`)
- [x] Narrow window: it shrinks to about 320 px; under ~720 px the sections fold behind **≡** (slides out, a pick or Esc or a click beside it slides it back); under ~600 px a room's users fold behind the **‹ N here** tab (Hide user list hides the tab too); button rows wrap; widening docks both again
- [x] The built-in keyboard and a USB keyboard both type every character (desktop keymap); a mention beeps
- [x] No GTK warnings on the console through all of the above

**GPS time, RTC and time zone (`m9`):**

- [ ] With Wi-Fi in range, `[time] NTP sync` and `[time] RTC written` appear, then `[gps] off`
- [ ] A Wi-Fi drop and rejoin logs a fresh `[time] NTP sync`
- [ ] After a reboot with the saved network switched off, the status-bar clock is right at once (`[time] set from RTC`), and `[gps] on` follows
- [ ] Outdoors with Wi-Fi off, a GPS fix sets the clock: `[gps] fix, …` and `[time] set from GPS` within 15 min
- [ ] Setup page: the Wi-Fi section's Time zone starts on the browser's zone; saving Wi-Fi saves it, and the clock shows local time after the restart
- [ ] Settings → Time zone: the list opens on the current zone; Centre picks another and the status-bar clock changes at once; Back leaves it unchanged
- [ ] A Wi-Fi network that only appears after boot (switch it on 2 min in): `[wifi] connected` is followed by `[time] NTP sync`
- [ ] The GPS turns off afterwards: `[gps] off` once the time is set
- [ ] No log line shows coordinates
- [ ] The Settings screen shows gps, time and zone in both text sizes; with the setup AP on at Comfortable size nothing overlaps the menu
- [ ] The web Status page shows the same three lines
- [ ] Web config Time: picking a zone applies it at once; Custom shows the POSIX field and a typed string applies
- [ ] NTP server field: a bad server shows the error; `time.cloudflare.com` logs `[time] NTP sync` after a Wi-Fi rejoin

**GPS time and time zone (`wio_l2`, no RTC):**

- [ ] Outdoors with Wi-Fi off, a GPS fix sets the clock: `[gps] fix, …` and `[time] set from GPS` within 15 min
- [ ] The GPS turns off afterwards: `[gps] off` once the time is set
- [ ] No log line shows coordinates

**Settings backup (`m9`, then `wio_l2`; FAT32 card):**

- [ ] Settings → Back up to SD card shows `Saved rc-backup-….yaml`, and the file is in `/monster-cyberspace/backups/`
- [ ] The file opens on a computer and holds every setting (Wi-Fi, time zone, NTP server, passwords, preferences, account)
- [ ] Settings → Restore from SD card… lists backups newest first, Cancel is preselected, and Restore restarts with the same settings
- [ ] After a factory reset, with the card holding backups, Setup offers Restore from SD card and the device comes back signed in
- [ ] Web config, with a page password set: Download backup, then Restore from file… with that file restarts with the same settings
- [ ] Web config: Save backup to SD card, then the list's restore, download and delete each work (restore and delete confirm)
- [ ] `curl -u admin:<pw> -X POST 'http://<ip>/api/backup/sd/delete?name=..%2Fx.yaml'` gives `Bad file name`
- [ ] Uploading a 17 KB file gives `Backup is over 16 KB`
- [ ] With the card out, every path (both Settings items and the web SD block) says `No SD card`; putting it back in works without a restart

**OTA updates and the flash layout (`m9`, then each board):**

- [ ] A board on the old layout (flashed with `pio run -t upload` before this change) keeps Wi-Fi, sign-in and preferences after `pio run -t upload` of this build; the log shows `[nvs] moved N settings`, and the next boot does not
- [ ] The same with a release's factory image through `flash.sh`
- [ ] A factory image through `flash.sh` on a board already on the new layout keeps the settings
- [ ] Settings → Firmware: `checking…`, then `vX up to date` (or `vX available` with a newer release), and the log shows `[ota] latest …`
- [ ] With a newer release published: Install shows `installing N%`, restarts into it, settings kept, and the log shows `[ota] new firmware is running fine` after 30 s
- [ ] A release whose `.sig` does not match (edit one byte locally and host it, or test against a release with the `.sig` removed) fails with `signature check failed` / `signature: HTTP 404`, and the device keeps running the old firmware
- [ ] Auto-update on: the daily check (or 20 s after joining Wi-Fi) installs by itself; off: it only shows `available`
- [ ] Web config Firmware: Check, Install and the auto-update checkbox work and match the device
- [ ] Off Wi-Fi, Settings → Firmware says `Can't check now: is Wi-Fi up?`
- [ ] Rollback (seen once on the Wio L2, 2026-11-13, not reproduced): after an OTA install, a later reboot went back to the previous firmware. The bootloader does that when the new image restarts before `[ota] new firmware is running fine` (30 s, `kValidAfterMs`): a reboot or crash in those first 30 s. If it happens again, note how long the new image ran and catch the serial log of that boot (a panic?)

**Fluffy Generator, flasher (a Chromium browser):**

- [ ] Make your Fluffy: the editor stops at 13 columns and 6 rows and drops non-ASCII as you type; the preview follows; each preset (Fluffy, cat, dog, rhino, platypus) fills it; Reset to Fluffy and Done work
- [ ] Phrases: ten rows, the six defaults then four blank, each with an `n/80` counter; Reset to defaults and Done work
- [ ] Both choices survive a page reload, and the line under Install says what will be flashed
- [ ] With only defaults, Install offers the normal one-part manifest

**Fluffy Generator (`tdeck`):**

- [ ] From the flasher with the cat and three custom phrases: the splash and the screensaver show the cat, and the bubble uses only those phrases; the log shows one `[mascot]` line
- [ ] Web config Mascot: the section shows the cat and the phrases; another preset and new phrases, then Save changes, show on the next screensaver without a restart
- [ ] Web config Put Fluffy back, then Save changes, brings back Fluffy and his six phrases
- [ ] A bad mascot (a 14-character line, or 11 phrases) is refused with the reason, and the device keeps the old one
- [ ] A factory reset keeps the mascot; a backup file has no mascot in it
- [ ] An OTA update keeps the mascot, including on a board whose partition table predates the `mascot` partition

**CrowPanel double-tap wake (`crowpanel35`, `crowpanel50`):**

- [ ] With the screen locked or off, one tap does nothing; two taps within half a second wake it, and neither tap acts on the screen

**Long-press outline (`wio_l2`, `crowpanel35`, `crowpanel50`):**

- [ ] A long press on a room message or a Feed entry outlines it while its menu is open; picking an action or closing the menu removes the outline
- [ ] That long press doesn't scroll the room, entry or Feed; a drag afterwards scrolls on from where the view was

**Touch emoji button (`wio_l2`, `tdeck`, `crowpanel35`, `crowpanel50`):**

- [ ] The room, conversation and Feed reply inputs show an emoji button left of the prompt; tapping it opens the emoji tray
- [ ] Tapping an emoji inserts it and the tray stays open; tapping outside the tray closes it; the C-Mail "to>" line and the M9/Pager inputs show no button

**T-Deck Plus mic key (`tdeck`):**

- [ ] While typing, the mic key opens the emoji tray once per press; outside text entry it does nothing, and the other keys still type normally (it reads the keyboard's raw matrix only while typing; `micPressed` in `src/hal/tdeck/keyboard_tdeck.cpp`)

**Room wrapping (every board):**

- [ ] At every text size, a long room message's second and later lines start under the nick

**Large emoji tray (every board):**

- [ ] Where there's room (portrait panels, the CrowPanels, Compact text) the tray draws emoji four cells by two, legible and evenly spaced; the selection outline wraps the whole emoji and a tap anywhere on it inserts; on short screens it falls back to two-cell emoji

**M9 emoji tray (`m9`):**

- [ ] Sym opens the command palette everywhere, as before
- [ ] While typing, Ctrl opens the emoji tray (six or more a row, one blank cell apart, a blank row between rows); on the Feed list Ctrl opens the palette
- [ ] Emoji tray: Centre inserts and the tray stays open, Back closes it, other keys do nothing; emoji are legible at each text size and fill two cells in the input line, the log and the composer
- [ ] A received message with tray emoji (and with `❤️`, which carries a variation selector) shows them; so do others (🚀 🎉 🐱 🍕), and skin-toned ones (👍🏽) show plain
- [ ] Received Greek, Cyrillic, accented Latin and symbols (α Ж ő ↔ ♥ ☺ ≈) show; CJK shows as `�`

**Screen timeout and screensaver (each board):**

- [ ] With a 15 s timeout and no input, the backlight dims at 5 s and the screensaver (bouncing monster, dim) starts at 15 s; a key or touch during the dim brings full brightness back
- [ ] Input in the first 3 s after the lock is ignored; after that the board's wake input wakes, and does nothing else
- [ ] On the M9 and Wio L2, a centre/Wake tap on the screensaver shows the last messages for 10 s, then the screensaver comes back
- [ ] At timeout: screen off goes dark instead; Never keeps the screen on
- [ ] An incoming message does not wake the screen or restart the timeout
- [ ] Settings and web config show and save both settings; a backup holds `screenOnSecs` and `screenSaver`
- [ ] Dimming works on each board (the CrowPanel 5.0" V1.0 PCA9557 is on/off only, so it doesn't dim)

**API assumptions to confirm (watch the serial log during the live checklist):**

- [ ] `GET /v1/users/me` shape: Home shows the right username and verified state
- [ ] `mutedUsersByRoom` shape: mutes made on the website hide messages on the device
- [ ] An expired or revoked token signs the device out cleanly, without a loop
- [ ] Rooms open whether the list gives an id or a slug

## Live checklist (human only)

Agents and scripts must never call the live Cyberspace API. A person runs
this checklist on the `m9` build with their own account.

- [x] Web login: sign in from the web page; Home shows the account
- [x] Join a room; history loads and new messages stream in
- [x] Send a plain message, a `/me` action, and a bad `/dice` (an error banner, and the text stays in the input line)
- [x] Scroll back past the first page of history
- [x] Open the drawer and see yourself in it
- [ ] Turn the screen off, have another account mention you from the website, and hear the buzzer within a minute (mentions are polled every 60 s; mentioning yourself makes no notification)
- [ ] Delete one of your own messages; the website shows the tombstone
- [ ] Turn Wi-Fi off and back on: ✕, then ● again, with no lost or duplicated messages
- [ ] Leave it running more than 70 minutes so it crosses a token refresh; chat keeps working

**C-Mail (live):**

- [x] The list matches the website's C-Mail, with the right unread counts
- [ ] Open a conversation: history loads; a message sent from the website streams in
- [ ] Send from the device; the website shows it. Typing on the device shows "…is typing" on the website, and it clears when you empty the line
- [ ] Typing on the website shows "name is typing…" on the device, and it goes away within ~9 s of stopping
- [ ] Opening a conversation marks it read on the website too
- [ ] Start a conversation by username; an unknown name shows a clear error
- [ ] With the screen off, a C-Mail from another account sounds the buzzer within a minute
- [ ] Names, previews and senders are right in the list and the log (this confirms the assumed field names, such as `senderUsername`)

**Feed (live):**

- [ ] Read the feed: entries, previews and reply counts match the website
- [ ] Post a test entry, then delete it; the website shows both
- [ ] Reply to an entry, and reply to a reply; the website threads them
- [ ] Bookmark and unbookmark an entry; the website agrees
- [ ] Watch and unwatch an entry; the website agrees
- [ ] A reply from a second account shows a banner (and the buzzer) within a minute
- [ ] With the Feed list open, auto-refresh shows a new entry within 2 minutes

**Unread (live):**

- [ ] A C-Mail, a mention and a Feed reply from a second account all show on Unread in time order; opening each marks it read on the website too
