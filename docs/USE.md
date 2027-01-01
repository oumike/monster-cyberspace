# Using Monster for Cyberspace

On the Elecrow ThinkNode M9 (keyboard and d-pad), the Seeed Wio Tracker L2
(touch screen; see Touch below) and the LilyGO T-Deck Plus (keyboard,
trackball and touch; see T-Deck Plus below), and the Elecrow CrowPanel
Advance 3.5" and 5.0" (touch only; see CrowPanel below), and the Attaky Mesh
Deck (d-pad, touch and keyboard; see Mesh Deck below), and the Attaky Cyber
Deck Plus (the Mesh Deck's d-pad, touch and keyboard plus a gamepad, speaker
and microSD; see Cyber Deck Plus below), and
the M5Stack Cardputer ADV (keyboard; no Guilds; see Cardputer ADV
below), and the LilyGO T-Display P4 (touch, in portrait or landscape, or
landscape with its keyboard expansion; see T-Display P4 below), and the
Tanmatsu (keyboard, landscape; see Tanmatsu below), the M5Stack Tab5
(touch, with or without its keyboard; see Tab5 below), and the M5Stack
CardputerZero (a Linux handheld: an app for its launcher, not firmware; see
CardputerZero below). Key names in this guide are the M9's.

## First setup

(The CardputerZero has its own steps; see CardputerZero below.)

1. Power on. With no Wi-Fi saved, the device starts its setup access point,
   **`Monster-Cyberspace-M9-Setup`** (`…-WioL2-Setup` on the Wio Tracker L2,
   `…-TDeck-Setup` on the T-Deck Plus, `Monster-Cyberspace-CrowPanel35`
   and `Monster-Cyberspace-CrowPanel50` on the CrowPanels, whose names would
   pass Wi-Fi's 32-character limit with `-Setup`), and the screen shows its name and the
   address to browse.
2. Join that network from a phone or laptop. It is open unless you set a
   setup-AP password earlier, in which case the screen says a password is
   required.
3. Browse to **`http://192.168.4.1`**. Nothing pops up on its own: there is no
   captive portal, so type the address in.
4. Under **Wi-Fi**, scan or type your network name, enter its password,
   check the **Time zone** (it starts on your browser's zone) and save. The device restarts and joins that network.
5. On your LAN, open **`http://monster-cyberspace.local`** (or the IP shown on the
   Home screen). Under **Cyberspace account**, sign in with your email and
   password. The device signs in, keeps only a refresh token, and discards the
   password. With two-factor sign-in on your account, an **Authenticator
   code** line appears: type the 6-digit code from your app (spaces or a dash
   are fine) and sign in again. No account yet? Accounts are made on the website: the section
   links to **cyberspace.online/?signup=1**.

If you can't use the web page, the setup screen also has **Join Wi-Fi on this
device** (see Wi-Fi on the device below) and **Log in on this device**, which
takes your email and password on the keyboard or the on-screen keyboard.
While Wi-Fi is up (and, on the CardputerZero, the web config page is on),
the login form shows a QR code above the fields: scan it with your phone to
open web config and sign in there instead. It shows only where it fits; on
small screens and with larger text the form goes without it.
With two-factor sign-in on, a third line, **Authenticator code**, follows
once the password is accepted: type the 6-digit code and Select. Anything but
six digits says "Enter the 6-digit code"; Back clears the password and goes
back to email and password. The code is never saved.
Below the password, **No account? Sign up** (arrow down to it and Select, or
tap it) opens Sign up: Cyberspace has no way to make an account from a
device, so it shows a QR code of the website's signup page
(`https://cyberspace.online/?signup=1`) to scan with your phone. Back returns
to the login form with your email still typed. A
network joined there takes you back to the setup screen, and the setup AP goes
down once nobody is joined to it.

## Wi-Fi on the device

**Home** → **Settings** → **Wi-Fi** (or **Join Wi-Fi on this device** during
setup) scans and lists the networks in range, strongest first, with signal
bars. The connected one comes first, and saved networks out of range are
listed as `away`. Below them are **Other network…**, for a hidden network you
name yourself, and **Scan again**.

- A new network asks for its password (an open one joins at once). Leave the
  password empty for an open hidden network. The password is shown as you
  type.
- The device tries it at once, for up to 12 seconds, and says whether it
  joined. A new network that fails isn't kept. If it fails, the device goes
  back to the other saved networks.
- A saved network offers **Connect**, **New password** and **Forget**.
- Up to 5 networks are saved, as in web config: with 5 saved, forget one
  before adding another.

## Buttons

Dedicated buttons work from anywhere and close whatever is open first.

| Button | Action |
|---|---|
| Messages (far left) | cIRC: the last room. Press it again in a room for the room list |
| Home | Home dashboard |
| Fn under Home | C-Mail: the conversation list. Press it again in a conversation for the list |
| Fn under Back | Feed: the entry list. Press it again anywhere in the Feed for the list |
| Map | Guilds: the guild list, once you are signed in. In the composer it asks "Discard draft?" first |
| Back | Up one level, or closes a menu or drawer. It never deletes text |
| Sym | The screen's menu (the room menu in a room or conversation, the palette in the Feed) |
| Ctrl | While typing: the actions (the room menu, or Save/Post in a note or new entry); Ctrl again while they're open: the emoji tray. Elsewhere (the Feed list): the palette |
| Hold Back/Del | Clear the input line |
| Hold d-pad centre | Screen off; with the screen off, screen on |

**Emoji tray:** Ctrl twice, while you're typing, opens 40 emoji (camillia-mt's tray):
the d-pad moves, Centre inserts one and keeps the tray open for more, and Back
closes it; other keys do nothing while it's open. Emoji take two cells.

**Screen off:** only holding the d-pad centre wakes the screen. A centre tap
while it's dark shows the last few messages for 10 s, then goes dark again.
Every other key is ignored while the screen is off, so pocket presses can't
send anything.

**Lists:** Up/Down select and wrap round at the ends, Centre or Right open,
Left goes back.

## Touch (Seeed Wio Tracker L2)

Every screen works by touch. Touch never wakes a dark screen.

- **Tap** a row to open it, or a field to type in it. **Hold** a row (half a
  second) to select it and open the screen's menu, as `⋯` does.
- **Scrolling views** (room and conversation messages, an entry and its
  replies) on boards with no keys (the Wio Tracker L2 and the CrowPanels): a
  tap does nothing, so scrolling never acts by accident. Hold an item still
  for **half a second** to open its menu. A tap on a Feed row opens it.
- **Status bar:** `‹` at the left goes back; holding it goes Home. The title
  beside it works the same, so a tap anywhere left of the status icons will
  do. `⋯` at the right opens the screen's menu (the palette in a room,
  Post/Discard in the Composer); a tap anywhere on the status icons opens it.
  On boards without a keyboard the status bar is 1.5 times a row's height,
  in a bigger font, so it's easier to tap; on the Tab5 it is two rows tall,
  with or without its keyboard.
- **Edge swipes:** a swipe towards the centre from the left eighth of the
  screen goes back. One from the right eighth brings up options: in a room it
  slides in the who's here list (or the room menu when the list is already
  showing), elsewhere the screen's menu. Edge swipes may be slower than other
  swipes (up to 0.8 s). A swipe that starts on the on-screen keyboard is
  typing, not an edge swipe. Tapping
  outside an open menu or confirm closes it. A tap on a banner dismisses it.
- **Scroll:** drag a list or log to move line by line; swipe up or down to
  move a page. Dragging past the end of a list stops there.
- **Home** shows buttons in two columns: unread, messages, rooms, c-mail,
  feed, following, notes, guilds, programs, profile, search and settings.
  The left column's buttons touch the left edge of the screen, with their
  labels on the right; the right column's touch the right edge, with their
  labels on the left. Every button is the same size, just wide enough for
  the longest label, and they stack from the top with a small gap; where
  the screen has room they are taller, with more space above and below the
  label. When nothing sits between the columns (no status lines, and no room
  for Fluffy), the buttons stretch toward the middle until the two columns
  are a small gap apart. A button
  with something waiting (unread, mentions in messages, c-mail, feed) is
  filled in the theme's highlight colour (on e-paper, a thicker outline).
  The profile button opens your own profile (see [People](#people)). If two
  columns don't fit (a short screen at a large text size), the buttons stand
  in one column of wide tiles that scrolls: drag it, or use Up and Down. The
  selected button has a highlighted outline.

**Keyboard.** Tapping a text field docks a keyboard at the bottom; the screen
above it gets shorter. Picking Reply in a chat message's, feed entry's or
reply's menu, or Mention in a person's, docks it too.

- `⇧` shifts the next letter; tap it twice quickly to lock caps, and once
  more to unlock.
- `?123` shows digits and common symbols, `#+=` the rest, and `ABC` returns to
  letters. The emoji key beside `?123` opens the emoji tray in the
  keyboard's place; the keyboard returns when the tray closes.
- `⌫` deletes, and enter sends or moves on, as Enter does on a keyboard. In the
  Composer Body enter starts a new line.
- `▼` hides the keyboard; tap the field to bring it back. It also goes away
  when you leave the screen or the screen turns off.

**Emoji.** On touch screens (Wio Tracker L2, T-Deck Plus, CrowPanels) the
message input in rooms, C-Mail conversations and Feed replies has an emoji
button to the left of the prompt. Tap it for the emoji tray, tap an emoji to
insert it (the tray stays open), and tap outside the tray to close it.

**Buttons.**

| Button | Tap | Hold |
|---|---|---|
| BOOT | Back | Home (0.6 s) |
| Wake | Screen off; with the screen off, shows the last few messages for 10 s | Screen off; with the screen off, wakes it (1 s) |

**Orientation.** **Settings** → **Orientation** (or Screen in web config)
turns the screen: Landscape, Landscape 180, Portrait or Portrait 180. It
applies at once and is kept across restarts and in backups. In portrait, long
lines on the Settings and Setup screens wrap.

On boards with an accelerometer (the M5Stack Tab5 and the LilyGO T-Display P4, each without its keyboard) the
list starts with **Auto**, the default: the screen turns to whichever way up
you hold the device, after it has stayed that way for half a second, and
keeps its way while the device lies flat. Picking any of the four fixed
orientations locks the screen there until you pick Auto again.

## T-Deck Plus

The keyboard types, the trackball moves, and the touch screen works as on the
Wio Tracker L2 (taps, `‹`, `⋯`, the edge swipe and the Home tiles), except
that tapping a text field doesn't bring up the on-screen keyboard: you type
on the real one.

| Input | Action |
|---|---|
| Keys | Type. The keyboard handles Shift, Alt and Sym itself |
| Enter, or a trackball click | Select (send, in a room) |
| Backspace | Deletes while there's text to delete; otherwise Back. Holding it to clear a line stops at the empty line instead of leaving the screen |
| Trackball roll | Up, Down, Left, Right (moves between Home tiles too) |
| Hold the trackball click 2 s | Screen off |
| `⋯`, or a long-press | The screen's menu (there's no Sym key) |
| Mic key (left of Space), while typing | The emoji tray |

**Screen off:** any key, trackball roll or touch wakes the screen. The press
that wakes it does nothing else, so it never types, selects or taps.

The screen stays landscape (there is no Orientation item). The setup AP is
**`Monster-Cyberspace-TDeck-Setup`**.

## T-LoRa Pager

The Pager has a keyboard and a scroll wheel on its side, and no touch screen,
so it works like the M9 with a keyboard: Home is a menu, and lists move with
the wheel.

| Input | Action |
|---|---|
| Keys | Type. Shift and Sym apply to the next key (press twice to cancel; they lapse after 1.5 s). While typing, Sym also opens the symbol table: turn the wheel to step through it and click or Enter to insert, or type a key to get its Sym character. Sym again switches to the emoji tray. Backspace closes either |
| Wheel turn | Up and Down |
| Wheel click, or Enter | Select (send, in a room) |
| Backspace | Deletes while there's text to delete; otherwise Back. Hold it to repeat |
| Sym + Backspace, or hold BOOT | Home |
| Sym + Enter | The screen's menu (while typing, Sym then **commands…** types `/`) |
| BOOT tap | Back |
| Hold the wheel click 2 s | Screen off |

**Screen off:** any key, wheel turn or click wakes the screen. The input that
wakes it does nothing else.

The screen stays landscape (there is no Orientation item). The Pager has an
RTC, a GPS that powers off fully once the time is set, a microSD slot for
backups and a speaker for beeps. The setup AP is
**`Monster-Cyberspace-Pager-Setup`**.

## T-Deck Pro

The T-Deck Pro has a keyboard, a touch screen and a side button. Its screen is
e-paper, so the firmware keeps it calm: one black-on-white theme (no Theme
item, on the device or in web config), selections drawn as outlines rather
than filled bars, no blinking cursor and no moving screensaver. The screen
updates a moment after you stop typing, and redraws fully now and then to
clear ghosting.

Navigation works as on the touch-only boards: the room list and Settings are
buttons, the status bar has `‹` and `⋯`, log rows act on a hold rather
than a tap, and a tap on a Feed row opens it. A message's, entry's or
reply's menu (Reply, Report…) and its confirms are buttons, two a row at
the bottom left, drawn over the conversation. Screens with a list (a room or conversation, C-Mail, the
Feed and an entry) also show a narrow strip of three buttons on the right: ▲ and ▼
move up and down, and ● between them acts as Enter on the selected item, so
on a message in a room it opens the reply/report menu. Nicks in the room
log and replies are drawn bold, since the panel has no colours.

| Input | Action |
|---|---|
| Keys | Type. Shift and Sym apply to the next key (press twice to cancel; they lapse after 1.5 s). While typing, Sym also opens the symbol table; Sym again switches to the emoji tray. Backspace closes either |
| Mic key, while typing | The emoji tray (Sym + Mic still types `0`) |
| ▲ ● ▼ strip | Up, Enter, Down |
| Alt + W / A / S / D | Up, Left, Down, Right (hold to repeat) |
| Enter | Select (send, in a room) |
| Backspace | Deletes while there's text to delete; otherwise Back. Hold it to repeat |
| Sym + Backspace, or Alt + Backspace | Back |
| Sym + Enter, or Alt + Enter | The screen's menu (the room menu, the Feed palette) |
| Sym + Space, or Alt + H | Home |
| Alt + C / M / F | cIRC, C-Mail, Feed |
| Touch | Tap and swipe as on the other touch boards |
| Side button | Screen off, and on again |

**Screen off:** the panel keeps showing the Monster for Cyberspace splash. Only
the side button wakes it.

The screen stays portrait (there is no Orientation item). The frontlight and
the keyboard light stay off. There is no RTC or speaker: the clock comes from
Wi-Fi or the GPS, which powers off once the time is set. Backups go to the
microSD slot. The setup AP is **`Monster-Cyberspace-TDeckPro`**.

## Mesh Deck

The Attaky Mesh Deck has a d-pad with Select, two shoulder buttons (L1, R2),
a touch screen and, with the keyboard module attached, a 48-key keyboard.
Without the keyboard module it works as a touch board, with the on-screen
keyboard; the module can be plugged in while it runs.

| Input | Action |
|---|---|
| D-pad | Up, Down, Left, Right (hold to repeat) |
| Select | Select; hold it to turn the screen off, and on again |
| L1 | Back; hold it for Home |
| R2 or BOOT | Screen off, and on again |
| Keys | Type. Shift, Sym and Alt work held, or tapped for the next key (they lapse after 1.5 s). Shift gives capitals and the symbols on the number row; Sym gives `? / - _ = + [ ] { } : ; ' " ` ~ \ | & < > * @ # % ^ ! ?` on q … m , . |
| Enter | Select (send, in a room) |
| Del | Deletes while there's text to delete; otherwise Back. Hold it to repeat |
| Tab | The screen's menu (the room menu, the Feed palette) |
| Mic, while typing | The emoji tray |
| Sym, while typing | The symbol table: pick with the d-pad and Enter, or type a key for its Sym character. Sym again switches to the emoji tray |
| Alt (or Fn) + W / A / S / D | Up, Left, Down, Right (hold to repeat) |
| Alt + Del, Alt + Enter | Back, the screen's menu |
| Alt + H / C / M / F | Home, cIRC, C-Mail, Feed |
| Touch | Tap and swipe as on the other touch boards |

The power button is not used by the firmware: holding it cuts the power.

**Notification light:** the LEDs blink while something is unread. The front
LED is for the last room you opened (the channel) and a mention in another
room; with the keyboard module fitted, the left half's LED is for C-Mail and
the right half's for the Feed (without a half, its source blinks on the front
LED). Each pending one gets a double blink in its own colour, one after
another, then a pause, repeating each second at most; each stops when read, or
the light timeout after its last message. Settings has **Channel light** (Blue
by default), **Mention light** (Yellow), **Right light (Feed)** (Green) and
**Left light (C-Mail)** (Magenta), each a colour or Off, and **Light timeout**
(15 s by default, up to Until read); picking a colour blinks it once on its
LED. Web config has them under Lights and sound.

There is no RTC, speaker or SD slot: the clock comes from Wi-Fi or the GPS,
and backups go through web config. The setup AP is
**`Monster-Cyberspace-MeshDeck`**. The serial console is the USB-C port
(a CH340). Right after flashing, if the screen stays dark, switch the
Mesh Deck off and on.

## Cyber Deck Plus

The Attaky Cyber Deck Plus is the Mesh Deck's Core (the same d-pad, Select,
L1, R2, touch screen and keyboard module, all as in the Mesh Deck table
above) with a gamepad underneath and Media I/O's speaker and microSD slot. It
has no GPS or LoRa module. The gamepad and the keyboard module can each be
plugged in while it runs.

| Gamepad | Action |
|---|---|
| D-pad | Up, Down, Left, Right (hold to repeat), like the Core's d-pad |
| A | Select; hold it to turn the screen off, and on again |
| B or L1 | Back; hold it for Home |
| X, Y, L2, R1, R2, FN keys | Not used yet |

The Core's **R2** (or BOOT) turns the screen off and on, as on the Mesh Deck.
The notification light works as on the Mesh Deck, except that every source,
C-Mail and the Feed too, blinks on all its LEDs together.

The speaker beeps for mentions and C-Mail when **Alert sound** is on (Settings or web config);
between beeps it is idle. Backups go to the microSD slot. There is no RTC or
GPS: the clock comes from Wi-Fi. The setup AP is
**`Monster-Cyberspace-CyberDeckPlus`**. The serial console is the USB-C port
(a CH340).

## T-Display P4

The LilyGO T-Display P4 has a 4.1" AMOLED touch screen, a side button and a
clip-on keyboard expansion. The screen is drawn at half its resolution, so
every pixel is a 2×2 block and text is the size it is on the other boards.
The glass has rounded corners, so the picture sits a little in from every
edge, inside a thin black border.
There are three ways to hold it:

- **Portrait**, touch only, with the docked on-screen keyboard. This is how it
  starts the first time.
- **Landscape**, touch only, with the docked on-screen keyboard. Pick
  Portrait or Landscape (or either turned 180°) under **Settings** →
  **Orientation**, or Screen in web config, as on the Wio Tracker L2.
- **Landscape with the keyboard expansion.** The keyboard is looked for only
  when the board starts, so fit or remove it with the power off. With it on,
  the screen turns to landscape, upright above the keys, and stays there (there is no
  Orientation item), a cursor is drawn, and the on-screen keyboard stays
  hidden; the touch screen still works. Take it off and restart, and the
  orientation you picked before comes back.

| Key | Action |
|---|---|
| Keys | Type. Shift, Sym and Alt are tapped for the next key (they lapse after 1.5 s); Sym gives the symbols printed on the keys. Caps Lock locks capitals and lights the keyboard's LEDs |
| Arrows | Up, Down, Left, Right (hold to repeat) |
| Enter | Select (send, in a room) |
| Backspace | Deletes while there's text to delete; otherwise Back. Hold it to repeat |
| Esc, or Alt + Backspace | Back |
| Tab | The screen's menu (the room menu, the Feed palette) |
| Emoji key, while typing | The emoji tray |
| F1 … F7 | From anywhere: Home, Messages (your last room; again for the room list), C-Mail, Feed, Guilds, your Profile, Settings |
| F10 | Navigational help, a table of the function keys; any key or tap closes it |
| F11 | Steps the keyboard light: Low, Medium, High, Off (also **Keyboard light** in Settings) |

**Side button:** turns the screen off, and on again. With the keyboard on,
any key or touch wakes it too (that press does nothing else); without it,
only the side button does.

**Vibration:** a short buzz when a tap lands on something (**Tap
vibration**), and a longer one for each mention, C-Mail or Feed reply alert
(**Alert vibration**), whether or not the buzzer is on. Both are on by default; switch them in
Settings, or with **Vibration** under Lights and sound in
web config.

Wi-Fi goes through the board's ESP32-C6, which needs the matching ESP-Hosted
image (see docs/BUILD.md; a firmware update doesn't change it). The speaker
beeps for alerts when the buzzer is on. The GPS and the RTC keep the clock,
Settings shows the battery, and backups go to the microSD slot. The setup AP
is **`Monster-Cyberspace-TDisplayP4`** (no `-Setup`: Wi-Fi names stop at 32
characters). The serial console is the USB-C port (the ESP32-P4's own USB).

## Tanmatsu

The Tanmatsu has a 3.97" screen above a full keyboard. It is used in
landscape only, drawn at half the screen's resolution so text is the size it
is on the other boards; there is no touch and no Orientation item. This
firmware replaces the Tanmatsu launcher (see docs/BUILD.md to go back). It
is in the releases and the flasher.

| Key | Action |
|---|---|
| Keys | Type. Shift (either) gives the shifted character, held as on a computer. AltGr (right Alt) gives accented letters and signs (é, ñ, €, £ …), Shift+AltGr their capitals. Holding Ctrl, left Alt or the logo key types nothing |
| Arrows | Up, Down, Left, Right (hold to repeat) |
| Return | Select (send, in a room) |
| Backspace | Deletes while there's text to delete; otherwise Back. Hold it to repeat |
| Esc | Back |
| Tab | The screen's commands: Post / Discard in New entry and New thread, the palette elsewhere. Hints call it **tab** where other boards say ctrl |
| Logo key (tapped alone) | Home |
| Ctrl (tapped alone) | While typing: the emoji tray. Elsewhere: the palette |
| F1 … F6 | From anywhere: Home, Messages (your last room; again for the room list), C-Mail, Feed, Guilds, your Profile |
| Fn + F1 | Settings |
| Fn + F4 | Navigational help, a table of the function keys, Ctrl and Tab; any key closes it |
| Fn + F5 | Steps the keyboard light: Low, Medium, High, Off (also **Keyboard light** in Settings) |
| Fn + Space | The emoji tray |
| Volume up | Up |

**Bottom side button** (volume down, the bottom button on the right side): a
press turns the screen off, and on again. Only it wakes the screen or leaves
the screensaver: the keyboard does nothing while the screen is dark. The
power button above it does nothing in the firmware; holding it 2 s cuts the
power.

**Notification light:** the LED marked for messages blinks twice every second
for the last room and mentions, each in its colour, as on the Mesh Deck. On
the right, the **A** LED blinks the same way for C-Mail and the **B** LED for
the Feed (**Channel light**, **Mention light**, **A light (C-Mail)**, **B
light (Feed)** and **Light timeout** in Settings and web config). The power LED is green
(**Power light** in Settings and web config picks its colour, or Off). The
radio LED shows Wi-Fi: green when joined, blue while the setup AP is up with
no network joined, yellow while it looks for one (**Wi-Fi joined**, **Wi-Fi
setup AP** and **Wi-Fi looking** pick each colour, or Off). **LED brightness**
(Off, Dim, Low, Medium, High; Medium by default) dims all three LEDs together.

Wi-Fi goes through the Tanmatsu's ESP32-C6 (its own image, left as it is).
The speaker beeps for alerts, the coprocessor's RTC keeps the clock, Settings
shows the battery, and backups go to the microSD slot. There is no GPS. The
setup AP is **`Monster-Cyberspace-Tanmatsu`**. The serial console is the
USB-C port (the ESP32-P4's own USB).

## Tab5

The M5Stack Tab5 has a 5" 720x1280 touch screen, drawn at half its resolution
so text is the size it is on the other boards. Without the keyboard it is a
touch board like the CrowPanels: the on-screen keyboard docks below text
fields, a double tap wakes the screen, and **Orientation** in Settings turns
it to any of four ways (landscape by default). With the **Tab5 Keyboard**
fitted (attach it with the power off; it is found at boot) it stays in
landscape above the keys. The status bar is two rows tall, with or without
the keyboard, so `‹` and `⋯` are easy to hit.

| Key | Action |
|---|---|
| Letters, digits, punctuation | Type |
| Aa | Tapped: the next letter is a capital (its LED glows dim). Tapped twice: Caps Lock (LED bright). Held: capitals while held |
| Sym | Held: the second character of the keys that have one (`~ ? / < > { } \| : " =` and the rest). Tapped alone: for the next key only. Aa gives them too |
| Arrows | Up, Down, Left, Right (hold to repeat) |
| Enter | Select (send, in a room) |
| Backspace, del | Delete while there's text; otherwise Back. Hold to repeat |
| Esc | Back |
| Tab | The screen's commands: Post / Discard in New entry and New thread, the palette elsewhere. Hints call it **tab** |
| Ctrl (tapped alone) | While typing: the emoji tray. Elsewhere: the palette |
| Alt + 1 … 7 | From anywhere: Home, Messages (your last room; again for the room list), C-Mail, Feed, Guilds, your Profile, Settings |
| Alt + 0 | Navigational help, a table of these keys; any key closes it |

Holding Ctrl or Alt with another key types nothing. A key or a double tap
wakes the screen. The keyboard's second LED is the **notification light**: it
blinks for the last room and mentions, each in its colour, as on the Mesh
Deck (**Channel light**, **Mention light** and **Light timeout** in Settings
and web config).

Wi-Fi goes through the Tab5's ESP32-C6 (M5Stack's image, left as it is). The
speaker beeps for alerts with an adjustable volume, the RTC keeps the clock,
Settings shows the battery (with the battery pack fitted), and backups go to
the microSD slot. There is no GPS. The setup AP is
**`Monster-Cyberspace-Tab5`**. The serial console is the USB-C port.

## Cardputer ADV

The M5Stack Cardputer ADV has a small keyboard, a 240×135 screen and no
touch. It has no PSRAM, so it leaves some things out: **no Guilds**, no
spell check, no emoji tray (a wide emoji in a
message shows as `?`), no over-the-air updates and no custom mascot. Home
lists what it has.

| Key | Action |
|---|---|
| Keys | Type. Shift applies while held |
| Fn + `;` `.` `,` `/` | Up, Down, Left, Right (the arrows printed on those keys) |
| `;` `.` `,` `/` | The same arrows, without Fn, whenever you aren't typing |
| Enter | Select (send, in a room) |
| `` ` `` (Esc) | In a text field: leaves it for the screen (in a room, the newest message), so the plain arrows work; any other key types again. Elsewhere: Back |
| Backspace | Deletes while there's text to delete; otherwise Back. Hold it to repeat |
| Fn + Backspace | Home |
| Ctrl | The screen's commands: Post in the Composer, a list's or room's menu |

Opt, Alt and Tab do nothing. **Screen off:** after the screen timeout;
any key wakes it, and that key does nothing else.

Text is always Compact (6×12, a 40×11 grid), so Settings and web config have
no Text size item. The screen stays landscape. There is no RTC or GPS (time
comes from NTP), a microSD slot for backups and a speaker for beeps. Updates
are a USB install from the flasher page. The setup AP is
**`Monster-Cyberspace-Cardputer`** (the name is too long for `-Setup`). The
serial console is the USB-C port.

## CardputerZero

The M5Stack CardputerZero runs Linux, so Monster is an app for its launcher
rather than firmware, and it has every feature but over-the-air updates.

**Install:** download `monster-cyberspace-cardputer-zero-vX.Y.Z_arm64.deb`
from the [latest release](https://github.com/oumike/monster-cyberspace/releases/latest),
copy it to the device (over SSH, for example `scp`), and on the device run
`sudo apt install ./monster-cyberspace-cardputer-zero-vX.Y.Z_arm64.deb`.
**Monster for Cyberspace** appears in the launcher within a few seconds.
Updating is the same with a newer `.deb`; `sudo apt remove monster-cyberspace`
uninstalls it and keeps your settings and backups.

**First start:** the device's own Wi-Fi (set up in the launcher) is used, so
there is no setup access point and no Wi-Fi screen; Settings' wi-fi line shows
the network and address Linux reports. Setup goes straight to **Log in on
this device**, or **Restore backup**.

| Key | Action |
|---|---|
| Keys | Type. `shift`, `sym` and `fn` work as everywhere on the device: hold, tap once for the next key, tap twice to lock |
| `fn` + F X Z C | Up, Down, Left, Right (the arrows printed on those keys) |
| `fn` + L / M | Up / Down (Page Up and Page Down) |
| `fn` + K | Home |
| `fn` + 1 … 7 | F1 Home, F2 messages, F3 C-Mail, F4 Feed, F5 Guilds, F6 Profile, F7 Settings |
| `fn` + 0 or `fn` + H | Key help (F10) |
| Enter | Select (send, in a room) |
| Ctrl (tapped alone) | As the M9's Ctrl: while typing, the actions, then the emoji tray; elsewhere, the menu |
| Tab | Menus; Post in the composer |
| Backspace | Deletes while there's text to delete; otherwise Back. Hold it to repeat |
| Esc | Back. **Hold it for three seconds** to quit to the launcher (a bar fills, with the seconds left) |
| `fn` + U / I | Screen darker / brighter |
| `fn` + S / D | Beep volume down / up |

The screen is 320×170 and stays landscape, the app drawn a few pixels in from
the edges the case covers; Compact and Comfortable text sizes
are offered. Quitting from the launcher (its long Esc) closes the app cleanly
too. **Restart app** in Settings restarts it.

**Web config** is off until you turn it on: Settings → **Web config page**
(or **Web config page** on the setup screen, to sign in from a browser), set a page password (8 to 63 characters), then switch it on. The screen shows
`http://<address>:8765` and a QR code; sign in as `admin` with that password.
It runs only while the switch is on and has no Wi-Fi section. Signed in from
the page, Back from it goes to Home.

**Files:** settings live in `~/.config/monster-cyberspace/` and backups in
`~/monster-cyberspace/backups/` (Settings → **Back up to ~/monster-cyberspace**
and **Restore from ~/monster-cyberspace…**). Backups hold your passwords and
refresh token, so they are readable by your user only; copy them off over SSH
or download one from web config. Factory reset clears the settings, not the
backups. Time comes from Linux (NTP and the RTC); set the time zone in
Settings as on the other boards.

### On a monitor (the desktop)

With a monitor on its HDMI port, the CardputerZero shows a Raspberry Pi
desktop. Start Monster from that desktop's menu (**Internet** → **Monster for
Cyberspace**) and it opens as a desktop app: a normal GTK window with the
same account, settings and features as on the LCD, drawn in your theme and
the Terminus font. Started from the launcher it stays on the LCD. The menu
item appears once Monster has run (start it from the launcher once after
installing). Only one copy runs at a time: starting a second does nothing.

- **Layout:** a status bar on top (title, unread C-Mail, your name, the
  connection and the time), the sections down the left (Rooms, C-Mail, Feed,
  Following, Guilds, Unread, Notes, Programs, Search, Profile, Settings, with
  unread counts) and the open page on the right. A room shows who is there
  on its right.
- **Window:** resize, maximise or close it as any window; closing quits.
  **F11** goes full screen and back.
- **Narrow window:** it can be made as narrow as about 320 pixels. Under
  about 720 the sections fold away: **≡** at the top left slides them out
  over the page, and picking one slides them back. Under about 600 a room's
  user list folds the same way: the **‹ N here** tab at its top right slides
  it out. **Esc** or a click beside a slid-out panel closes it. Button rows
  wrap onto more lines.
- **Mouse:** click a section, a room, an entry or a person to open it;
  right click a message, entry or row for its menu (as `⋯`); the wheel
  scrolls.
- **Keyboard:** **Alt+1** to **Alt+9** open the first nine sections;
  **Esc**, **Alt+Left** or **‹ Back** go back; **Enter** sends; **Tab**
  completes a slash command; **Page Up/Down** scroll a room or entry;
  the **Menu** key or **Shift+F10** opens a row's menu. Leaving a page with
  unsent text asks first.
- **Settings:** the same as on the LCD, without the ones a desktop window
  doesn't use (brightness, screen timeout, orientation, Zoom). The Mascot
  and Phrases are set from web config. Its About, under the version, has the
  website's QR code and a link; the login page links to sign up on
  cyberspace.online.

## CrowPanel

The CrowPanel Advance 3.5" and 5.0" work by touch alone, as described under
Touch above, but with no buttons:

- **Screen off:** there's no button to turn the screen off; the screen
  timeout (see Screen timeout) locks it. A double tap wakes it (those taps
  do nothing else), so brushing the panel doesn't.
- **Orientation:** pick it in Settings or web config, as on the Wio Tracker L2.
- **No cursor:** as on the Wio Tracker L2, lists and Home tiles draw no
  selection outline; a tap opens what's under the finger. A long press that
  opens a menu outlines the message or entry it's for, until the menu closes.
- **Rooms:** on the Wio Tracker L2 and the CrowPanels the room list is a
  grid of small buttons, three across on a screen at least 800 px wide (the
  5.0" in landscape) and two across otherwise, each with the room's name and
  how many are online (the name in the accent colour when unread). Tap one to
  open it; drag up or down to scroll.
- **Settings:** the actions are buttons in the same grid, each showing its
  current value dim under it (Setup AP shows on or off; tap to switch), under
  the same status lines as other boards (account, Wi-Fi, battery, time),
  which scroll away with the buttons. Its pickers (theme, time
  zone, orientation, timeouts, lights, sleep and wake) and its confirms (log
  out, factory reset, update), and Restore from SD card, open as full-screen
  buttons on every touch board; Back cancels.
- **New entry:** on touch boards the Title line has a blank row above and
  below it, so it's easier to tap.
- **3.5":** the microSD slot takes settings backups; a GPS module on the UART1
  connector, if fitted, sets the clock.
- **5.0":** no SD slot (its pins belong to the wireless-module slot) and no GPS.

Neither has a battery gauge or an RTC; the clock is unset until NTP or GPS.
The setup AP is **`Monster-Cyberspace-CrowPanel35`** or
**`Monster-Cyberspace-CrowPanel50`** (no `-Setup`: Wi-Fi names stop at 32
characters).

## Room list

Rooms with new messages are marked. While any is, the top row is **✓ Mark
all read**: it asks first, then marks each unread room read on your account,
as opening it would (its mentions too), one request per room since the API
has no bulk call. Nothing is retried; if one fails the rest stay unread and
the banner says how many. The row hides while a filter is typed.

On boards with a keyboard (M9, T-Deck Plus, Pager), typing on the room list
filters it to rooms whose names contain what you typed, ignoring case. The
filter shows on the bottom line; Backspace erases a letter, Back clears it,
and it clears whenever you return to the list.

On touch boards the rooms are buttons. With keys too (T-Deck Plus), the
trackball or arrows move the selection through them and Centre opens one.

Elsewhere, a screen wide enough (48 or more text columns, such as the
Tanmatsu's) lists the rooms in two columns, each name with its online count
beside it. Up and Down move a row, Left and Right a column; Left from the
left column goes Home and Right from the right column opens the room.

## In a room

The keyboard always types into the input line at the bottom.

- **Send:** Centre or Enter with text in the line. The text shows dimmed as
  *sending…* until the server echoes it back. If the send fails, the text
  returns to the line and a banner explains why.
- **Room menu:** Centre on an empty line. It has Who's here, Write more
  lines…, Mute…, Unmute…, Mark read and Leave room, plus Hide user list (or Show user list) where
  the list docks.
- **Scroll:** Up/Down highlight messages. Up at the top loads older history.
  Down past the newest message returns you to typing.
- **Message menu:** Centre on a highlighted message (with the input line
  empty; with text typed, Centre sends it), or tap the message. It has Reply (`@name `),
  Reveal (spoilers),
  Show full (long or art messages), Show link (as text and a QR code), Delete
  (your own, with confirmation) and Report (with confirmation and an optional
  reason).
- **Write more lines…** (the room menu, or the commands button with text
  typed) opens an editor on what you have typed. Centre or Enter starts a new
  line; the commands button (Sym, Ctrl, Tab, `⋯`) opens Send and Discard…. A
  message takes at most 10 lines and 2,048 bytes; one over the limit isn't
  sent and stays in the editor, and so does one that fails to send. Back
  asks before discarding several lines, and puts a single line back on the
  input line. Picking `/art` opens the same editor: draw below the command,
  at most 25 lines of 80 columns.
- **Cursor:** Left/Right move the text cursor.
- **Who's here drawer:** Right with the cursor at the end of the line opens
  it. Up/Down pick a person, Centre opens their menu (mention, mute or
  unmute), and Left or Back closes it. Typing, or a tap on the input line,
  also closes it, so Enter sends what you typed. The drawer stays open or closed as you
  move between rooms. On wide landscape screens (the CrowPanels, the Pager,
  the T-Display P4 and the Tanmatsu) the list is docked on the right by
  default; on a touch screen, tap a name for their menu. To close it, tap the
  ✕ at its top right, or press Right to move into it and Right again (Left or
  Back returns to the chat and leaves it open); the room menu's Hide user
  list does the same. Right at the
  end of the line, an edge swipe or Show user list brings it back. The choice
  is kept across rooms and restarts.
- **Commands:** typing `/` at the start of an empty line lists the slash
  commands, each with a one-line hint; keep typing to narrow the list
  (`/mu` leaves `/mute` and `/muted`). Up/Down pick, Centre (or a
  tap) fills in the command and you add the rest, then Centre sends. Back
  closes the list and keeps your text. `/localtime` fills in the clock's
  time. On boards without a `/` key, the symbol tray's **commands…** types
  it. A command that posts nothing (`/help`) shows the server's answer in a
  banner. The commands button (Sym, Tab, a hold) opens the room menu.

Sending is disabled while offline; nothing is queued or retried for you.

## C-Mail

C-Mail is private, one-to-one messaging. Open it with Fn under Home, or
**C-Mail** on the Home screen.

- **The list** shows **New conversation…** first, then your conversations,
  unread first. Unread ones are bold with a count, followed by a preview of
  the last message. On touch-only boards each is a full-width button: the
  name (and unread count) on the first line, and the last message, cut to
  one line, under it.
- **New conversation…:** Centre, type a username (no `@`), then Centre. You
  land in that conversation, or a banner explains why not (for example, no
  such user). Back cancels.
- **A conversation** works like a room, titled `@name`: type and press Centre
  to send. Scrolling, the reader and links work the same way. There is no
  drawer. Its menu (Centre on an empty line) has Write more lines…, Mark
  read and Close conversation. `/` lists the commands that work in C-Mail (no
  `/localtime` or muting). The message menu has Reveal,
  Show full, Show link and, on your own, Delete (with confirmation; 5 a
  minute, 30 a day); C-Mail has no reply or report.
- **Typing:** while you type, the other person sees "…is typing". The device
  tells the server only as you press keys, and clears it when you empty the
  line or leave. When they type, "name is typing…" shows above your input
  line.

## Feed

The Feed is the Cyberspace timeline of entries and their replies. Open it
with Fn under Back, or **Feed** on the Home screen. Home shows the unread
Feed alerts; with one waiting, **Feed** opens its entry instead of the list.

**The list:**

- The first row is **+ New entry**: Centre (or a tap) on it opens New
  entry, below. It is selected when the Feed opens.
- Each entry takes two lines: `nick · 3h · ↩5` (replies), plus `★` if you
  bookmarked it, one font size larger, then the title or the first line of
  the body, dimmed. While the command palette is open both lines are the
  same size. An
  entry with a content warning or the NSFW flag shows `CW: …` instead.
- Up/Down select. Down on the last entry loads the next page; once every page
  is loaded it wraps to the top, and Up on the first wraps to the last.
- Centre or Right opens the entry. Left or Back goes Home.
- **Sym** (on the M9) opens the palette: **New entry**, **Refresh**, **Watched
  threads**, **Bookmarks**, **Friends**, **Interests**, **Discussions**,
  **Topics**, **Jukebox** and **Text size**.
- **Auto-refresh:** while the list is on screen and the screen is on, it
  re-fetches the first page every 2 minutes (the title reads `Feed ↻ 2m`).
  New entries appear at the top and your selection stays put. Refresh in the
  palette does it at once.

**An entry:**

- A header (author, time, topics, `public`/`NSFW`), the body, a
  `── N replies ──` divider, then the replies. A reply to a reply has a dim
  `↳ @parent` line above it.
- Up/Down select the body or a reply. Down past the last reply loads more.
  Back with something selected returns to typing; Back again goes to the list.
- A content warning hides the body until you press Centre on it.
- **Reply:** type, then Centre or Enter. With a reply selected, you answer it
  and `↳ @name` shows above the input line; otherwise you answer the entry.
  Nothing is retried: a failed reply stays in the line.
- An entry its author published with replies turned off shows
  "replies are off": the input line takes nothing and no menu offers Reply.
- **Entry menu** (Centre on an empty line, or Tab, which opens it with text
  in the line too): Reply, Bookmark/Unbookmark,
  Watch/Unwatch, Show link (text and a QR code), Edit (see below), Delete… on
  your own entry or Report… on others' (both confirm; a report takes an
  optional reason), and Text size.
- **Reply menu** (Centre on a selected reply): Reply, Bookmark/Unbookmark,
  Show link, Edit (see below), and Delete… (yours) or Report… (others').
- **Edit** shows on your own entry or reply for 5 minutes after you publish
  it (cyberspace.online allows editing to supporters only, within those
  5 minutes; anyone else gets "Can't edit: supporters only, within 5
  minutes"). Editing an entry opens it in the New entry fields; its menu has
  **Save…** ("Save changes? (5 per minute, 30 per day)") and **Discard…**,
  and a saved entry reopens. Editing a reply puts its text in the input
  line ("editing reply"): Centre or Enter saves it, Back cancels and brings
  back what you were typing. Edits notify nobody, and nothing is retried.
  Replies with line breaks and cut-short items can't be edited on the device.

**New entry** (the + New entry row, or palette → New entry):

- Fields: Title, Body, Topics (comma-separated, up to 3), Public [ ],
  NSFW [ ], No replies [ ] and CW. **No replies** publishes an entry nobody
  can reply to, you included; it can't be changed afterwards, so Edit leaves
  it out.
- Up/Down move between fields. In Body they move by line first, and Centre
  adds a new line; the counter shows `n/4096`. On a checkbox, Centre toggles
  it.
- **Sym** (on the M9) opens **Post…** and **Discard…**. Post checks the draft, then asks
  "Post entry? (2 per minute, 24 per day)". A posted entry opens at once; a
  failed one keeps the draft. On a phone (iPhone, iPad) a **Post** button
  under the fields does the same.
- On touch boards a tap on a field's name, or anywhere in the Body under its
  text, puts the cursor at the end of that field.
- Back (or Fn under Back) with any text asks "Discard draft?". The draft
  stays in memory until you post or discard it.

**Events** (cyberspace.online API 0.9.6): an entry or guild thread can carry
an event.

- An entry with an event shows it above the body: `◆ title`, the time with
  the author's offset (`Thu 24 Dec 19:00–22:00 UTC+1`), `your time: …` when
  your time zone differs, `at <location>`, the link, and who's going
  (`12 going · you're going`, or `· closed` once attendance has closed).
- The entry menu then has **Attend** (or **Stop attending**) and
  **Attendees (N)**, a list of names; Centre opens a profile, **More…**
  loads the next page. Attending is limited to 10 a minute, 100 a day.
- Unread shows event notices: someone going to your event, an event
  starting, moved or cancelled. Each opens its entry.
- **Add one** in New entry: open its menu (Sym, Ctrl or `⋯`, or a long press
  on the Body) and pick **Add event…**. The event form has Title (required),
  Location, Link (`https://` only), **Starts** and **Length**. Starts and
  Length are steppers, not typed: Left/Right pick the day, hour or minute
  (hours or minutes for Length), Up/Down change it, and on touch boards the
  `-` and `+` beside each part step it. Minutes go by 5 (Length by 15);
  Length 0 means no end. A new event starts tomorrow at 19:00 your time,
  2 hours long, and keeps your time zone. Centre moves on and saves on the
  last row; Sym or Ctrl saves; Back returns to the draft (asking first when
  something changed). The start must be in the future.
- The draft's menu then has **Edit event…** and **Remove event**, and
  `◆ title` shows beside the Body label. Post sends the event with the entry.
- On your own entry, while it can still be edited (see Edit above), the entry
  menu has **Add event…** or **Edit event…** and **Remove event…**: each
  opens the entry in the Composer, and **Save…** sends the change. An
  edited event may keep its start even once it has passed.

**Watched threads and Bookmarks** are lists in the same style, from the
palette. Centre opens the entry; a bookmarked reply opens its entry with that
reply selected. Left or Back returns to the Feed list.

**Topics** (palette → Topics) lists every topic, busiest first: `#music`
one font size larger, then `42 entries`, dimmed. The list holds the first
200 (60 on low-memory boards such as the Cardputer ADV). It is fetched
once per sign-in; the palette's **Refresh** fetches it again. Centre or Right
opens a topic's entries, newest first, in the same style as the Feed (Down on
the last loads more). Back goes from an entry to its topic, then to Topics,
then to the Feed. Topics only read: there is no following or muting a topic
on the device.

**Jukebox** (palette → Jukebox) lists the entries with a song: `artist –
title`, then the genre, author and age, dimmed. Centre opens the entry, whose
menu has **Show song link** (as text and a QR code); the device plays nothing.
With a song selected, the palette's **More <genre>** lists only that genre, and
**All genres** (or Back) returns to the whole list. **Genres** lists every
genre with at least two tracks, most tracks first (`Hip Hop`, then `7
tracks`); Centre opens that genre's songs, and Back returns to Genres, then
the Jukebox. It is fetched once per sign-in; its palette's **Refresh** reads
it again. An empty list says `No genres`.

**Friends**, **Interests** and **Discussions** (palette) are the website's
Feed tabs: entries by people you follow who follow you back, entries in
topics you're interested in, and entries with recent replies. Each reads like
the Feed (Down on the last loads more) and Back returns to the Feed.

**Pin to profile** (the menu of your own Feed entry) puts the entry on your
profile, replacing the one pinned before; **Unpin from profile** takes it off.
2 a minute, 15 a day, counted with profile edits.

## Guilds

Guilds are Cyberspace member groups, each with its own forum of threads. A
guild thread is an ordinary Feed entry. Open the list with the Map button
(far right on the M9) from anywhere, or **Guilds** on the Home screen. You
must be signed in.

**The list:**

- Each guild takes two lines: `🦉 Night Owls · 42+7` (members, then
  apprentices when there are any), plus your role (`founder`, `member` or
  `apprentice`) if you belong to it, then the bio, dimmed.
- Your own guilds come first under `── my guilds ──`; the rest follow under
  `── all guilds ──`, most populated first.
- Up/Down select. Down on the last guild loads the next page; once every page
  is loaded it wraps to the top. Centre or Right opens the guild. Left or Back
  goes Home.
- **Ctrl** (on the M9) opens the palette: **Refresh** and **Text size**.

**A guild:**

- The first row is **+ New thread**: Centre (or a tap) on it opens New
  thread, as the Feed's + New entry row does. The threads follow, listed like
  the Feed, most recently active first. Centre or Right opens a thread. Back
  from the thread returns to the guild.
- **Ctrl** opens the palette: **New thread**, **Info**, **Members**, **Join**
  (if you are not in it), **Make my guild** (apprentices only), **Leave**
  (members and apprentices; founders have none), **Refresh** and **Text size**.
- Join, Leave and Make my guild ask first, with the limit: "Join Night Owls?
  (3 per minute, 15 per day)". Leaving your own guild adds "Your badge will be
  cleared." Nothing is retried.
- Left, Back or Map returns to the guild list.
- If the guild is gone (also when a join, leave or Make my guild finds it
  gone), you get "Guild not found" and the list. If you hit a
  limit, you get "Slow down: try in Ns" and nothing is sent. Leave and Make my
  guild say "Manage this on the web" when the server refuses them.

**Info:** a read-only page with the founder, member counts, founding date,
your role, the bio and the link. Centre on it shows the link in full with its
QR code. Back closes it.

**Members:** `@name · role · 3mo` per row, paged like the list. Back returns
to the guild.

**New thread:** like New entry in the Feed, with Title, Body and Topics only.
Post asks "Post thread? (2 per minute, 24 per day)", then opens the new
thread. Back with text asks "Discard draft?" and returns to the guild; the
Feed key asks the same and goes to the Feed, Map to the guild list.

**Alerts:** a new thread in a guild you belong to shows a banner
(`@name in Night Owls: …`) and sounds the buzzer if it's on.

## People

A profile shows someone's name, guild, Cyberspace number, join date, when
they were last active, follower and entry counts, location, website and bio.
You must be signed in. Open one from:

- Home: **Profile** (the profile tile on touch boards) opens your own.
  **Entries**, under your bio, lists the entries you've posted, newest
  first, so you can go back to them; Centre opens one, Back returns to the
  list, then to your profile
- a room: the person menu (in Who's here) or a message's menu → **Profile**
- a conversation: the room menu → **Profile**
- an entry or a reply: its menu → **Author's profile**
- a guild's **Members**: Centre or Right on a member (tap on touch boards)

**On a profile:** Up/Down scroll. Under the bio are **Entries**, **Pinned**
(their pinned entry, when they have one),
**Replies**, **Bookmarks** (on your own profile: the Feed's Bookmarks list,
and Back returns to the profile), **Edit profile** (your own profile),
**Guilds**, **Guild** (when they have one), **Website** (when they have one)
and **Refresh**:
buttons in a row on touch boards (tap one), a list on the others. With keys,
Down at the end of the profile moves into them (the d-pad picks, Centre
opens) and Up from the first goes back to scrolling. Centre, Right or
**Ctrl** (⋯ on touch) opens the actions, on someone else's profile:

- **Follow** / **Unfollow** ask first, with the limit: "Follow @rain? (3 per
  minute, 15 per day)". The profile then says `you follow them`.
- **Message** opens a C-Mail conversation with them.
- **Poke** asks first: "Poke @rain? (1 an hour, 8 a day)". A refused poke
  ("Can't poke @rain") doesn't count against the limit.
- **Mute** / **Unmute** ask first: "Mute @rain? You stop seeing their entries
  and notifications. (10 a minute)".
- **Block** / **Unblock** ask first: "Block @rain? They can't C-Mail or poke
  you, and follows both ways end. (10 a minute)". After a block the profile
  says `you blocked them` and offers Follow again only after an unblock;
  follows don't come back by themselves. Block, unblock, mute and unmute
  share one limit: 10 a minute, 100 a day.

Under the bio:

- **Entries** lists their public entries (on your own profile, yours; it says
  "no entries yet" until you post), paged like the Feed; Back returns to the
  profile.
- **Replies** lists the replies they've written, newest first, each with its
  first line and age; Centre opens the entry scrolled to that reply. The end
  of the list loads more.
- **Guilds** lists the guilds they belong to (at most six: their own guild
  first, then apprenticeships) with their role; Centre opens one.
- **Edit profile** (your own profile only) has one line each for Name, Bio,
  Website, Site name and Location, filled with what's set now. Up/Down (or
  Centre) move between them; Centre on the last line, or **Ctrl** (⋯ on
  touch), saves. Only the lines you changed are sent; an emptied line clears
  it. Name, Site name and Location take 64 characters, Bio 640, and the
  website must start with `http://` or `https://`; anything else is refused
  with a banner before it's sent. A refused save keeps your edits. Back with
  changes asks "Discard changes?". The server allows 2 saves a minute, 15 a
  day.
- **Guild** opens their guild, **Website** shows the link with its QR code,
  **Refresh** reloads the profile (also when it couldn't load).

Your own profile has no actions, so there is no ⋯ and Centre goes straight
to the links. One you blocked has only Mute or Unmute, and Unblock.

Back returns to where you opened the profile. Nothing is retried; over a
limit you get "Slow down: try in Ns" and nothing is sent.

**Mute and block:** `/mute name` in a room, or the person menu, hides someone
in cIRC only. A profile's **Mute** and **Block** act on your whole account,
as on the website. A profile you blocked says `you blocked them`, and has no
Follow, Message or Poke. **Settings → Account → Blocked & muted…** lists
everyone you blocked or muted (`@troll  blocked, muted`); Centre opens their
profile, where Unblock and Unmute are. With nobody there it says `Nobody
blocked or muted`. Whether you follow someone is only known once your follow
list has loaded (up to 500 follows).


Every board draws all of Terminus's characters (Latin with accents, Greek,
Cyrillic, arrows, maths, box drawing, card suits and the like) and every
emoji in Noto Emoji, one colour and two cells wide. Skin tones are dropped,
showing the plain emoji; a flag shows as its two letters; a combined emoji
(family, profession) shows its parts side by side. Anything else, such as
Chinese or Japanese, shows as `�`.

The emoji tray draws its 40 emoji large (four cells by two) wherever the
screen has room, and two cells wide where it doesn't.

## Spell check

In a room, a C-Mail, a Feed reply, and a new entry's title and body, ending a
word with a space or punctuation checks it against a 25,000-word English list.
If it isn't there but something close is, a strip opens above the input: the
word as you typed it (dim), then up to three suggestions, likeliest first.

- **Left / Right** (or Up / Down: the Pager's wheel, the T-Deck Pro's side
  buttons) swap the word in your text for the next or previous option as you
  go.
- **Centre / Enter** keeps the one shown. On the word as typed, it does what
  it always does (sends).
- **Tap** an option to take it.
- Typing anything else closes the strip and leaves the word alone.

Words in capitals (acronyms), with a capital inside (LongFast), digits or
non-English letters, and the tail of a link, @name or #room are never checked.
Turn it off in Settings → Spell check or web config. Nothing is ever changed
without a key press.

## Text sizes

(The Cardputer ADV always uses Compact and has no Text size item.) Pick one
in **Settings** → **Text size** (a box listing the sizes with a marker on the
current one: pick one, or Back to leave it), on the web
page's Text size slider, or switch in the Feed palette or an entry's menu,
where each switch steps Compact → Comfortable → Large. The choice is saved. Settings follows it
too; on a touch screen its buttons drop to fewer columns when two would cut their text.

- **Comfortable:** larger 8×16 text.
- **Compact:** 6×12 text.
- **Large:** like Comfortable, one size up: 10×18 text and 12×24 titles. Not on the
  Wio Tracker L2, whose screen is too small for it; a saved or restored Large becomes Comfortable there.

Room messages read `14:02 nick: message`, with a divider when the day
changes, at every size. A long message wraps under the nick at every size.

## Chat style

Pick one in **Settings** → **Chat style** (each press switches) or in web
config under Screen. The choice is saved, and applies to rooms, C-Mail
conversations and the replies under a Feed entry or guild thread.

- **IRC:** the default. Each message is a line: `14:02 nick: message`.
- **Bubbles:** each message sits in a filled, rounded bubble, as in a
  messenger: yours on the right, everyone else's on the left. A dim line above
  each bubble gives the nick and time (yours, just the time); a reply's says
  `nick ↳ @parent 14:02`. The entry itself keeps its usual look. On e-paper
  the bubbles are outlined instead of filled. A selected message's outline
  hugs its bubble.

## Themes

Pick a theme on the device (**Home** → **Settings** → **Theme** opens a box
with every theme) or in web config under Screen. The choice is saved.

- **Default:** the terminal look, with coloured nicks.
- **Black & white:** white text on black, in greys only.
- **White & black:** black text on white, in greys only.
- **cyberspace.online's themes:** Dark, Light, LCD, C64, VT320, Matrix,
  Poetry, Brutalist, GRiD, Crypt, Bubblegum and Top8, in the site's colours.
  The status bar takes the site's border colour and the input line and
  member list its code-block colour.
- **Bubblegum Dark, Top8 Dark:** our dark takes on those two, pink on plum
  and pale blue on navy.
- **Sepia Dark:** ours, old-photograph sepia: parchment on dark walnut.
- **C64 Dark:** ours, C64's blues, much darker: pale blue on deep navy.

Every theme but Black & white and White & black colours nicks like Default:
darker shades on light backgrounds, lighter ones on dark. Yours is in the
dim colour (gold in Default). Black & white and White & black draw nicks in
grey, and yours in the text colour. QR codes stay
black on white in every theme. The T-Deck Pro's e-paper has one theme of its
own, black on white with outlined selections, and no Theme item.

## Following

**Following** on Home (after Feed; builds with the Feed and People) lists the
Feed entries by people you follow on cyberspace.online (follow from a profile,
here or on the website), newest first: the website's Following tab. Down on
the last entry loads more. Open an entry like a Feed entry; Back returns to
the list without reading it again. Ctrl or ⋯ offers Refresh and text size;
Back from the list goes Home.

## Notes

Your private notes from cyberspace.online, from Home → **Notes** (a tile on
touch boards). Not on the Cardputer ADV. You must be signed in.

- **The list:** **+ New note** first, then your notes, newest first, each
  with its first line (or "(empty)") and when it was last changed. The end of
  the list loads more. Centre opens one; Back goes Home.
- **A note** scrolls with Up/Down. The status bar shows its revision and age.
  Centre, Right or **Ctrl** (⋯ on touch) opens **Edit**, **History** and
  **Delete…**. Delete asks "Delete this note and all its revisions?" and
  returns to the list. Back returns to the list.
- **Writing** (+ New note, or Edit): one text box, up to 32,768 characters,
  with the count above it. Centre starts a new line, the d-pad moves the
  cursor. **Ctrl** (⋯ on touch) opens **Save** and **Discard…**. An empty
  note is refused. Saving an edit adds a revision; a saved note opens. Back
  with changes asks "Discard changes?"; leaving another way (Home) keeps the
  text for the next time you open the same note. The server allows 3 new
  notes a minute and 30 a day; a refused save keeps the text, and nothing is
  retried.
- **History** lists the note's revisions, newest first ("rev N" and age).
  Centre opens one, read-only, with "rev N of M" in the status bar; Back
  returns to History, then to the note.

Topics on a note are kept but not shown; an edit sends only the text. Old
revisions can't be restored from the device.

## Programs

Programs published on cyberspace.online, from Home → **Programs** (a tile on
touch boards), read only: nothing runs, installs or is published from the
device. Not on the Cardputer ADV. You must be signed in.

- **The list:** newest first, each row the program's name and `@owner`, with
  its runtime (`term` or `web`) on the right. **Older…** last loads the next
  page. Centre opens one; **Ctrl** (⋯ on touch) offers Refresh and text size;
  Back goes Home.
- **A program** shows its name, `@owner`, runtime, release, age and
  description, a rule, then its source as it is, unwrapped: Up/Down scroll,
  Left/Right scroll sideways 8 columns at a time, and Left at the left edge
  (or Back) returns to the list. A wasm program shows only its size, and
  source past 32 KB is cut off with a note. Centre or **Ctrl** (⋯ on touch)
  opens **Releases…** (when there is more than one: pick one to read it),
  **Author's profile**, **Wrap long lines** (for touch boards, which can't
  scroll sideways) and **Refresh**.

## Unread

**Unread** lists everything waiting for you in one place, newest first:
unread C-Mail conversations, cIRC mentions of you, Feed and guild alerts, and
new followers, pokes, bookmarks of your posts and new entries by people you
follow.
Open it from Home on every board: it is the second item in the Home list,
after Messages (`Unread  N`, marked while N is above 0), and the first of
the Home buttons on touch boards. The status bar shows the
total; with nothing waiting it says "nothing unread". A C-Mail conversation
counts once however many messages wait in it, here and on Home's C-Mail
item, as on the website's C-Mail badge.

- Each row starts with what it is: `mail` (`@name: last message`, with the
  conversation's unread count on the right), `irc` (`@name in #room: …`) or
  `feed` (`@name replied: …`, a new guild thread, `@name bookmarked your
  entry`, `@name posted: <title>`) or `people` (`@name followed you`,
  `@name poked you`).
- Up/Down pick, Centre or Right opens (tap on touch boards); Left or Back
  goes Home.
- On touch boards the rows are buttons: what it is on top (C-Mail, Mention,
  Feed or People), the text dim under it, and a C-Mail's count on the right.
  Tap one to open it and drag to scroll. With keys too (T-Deck Plus, the T-Display
  P4's keyboard), the arrows move the selection through them and Centre
  opens one.
- Opening a row opens the conversation, the room (which becomes your last
  room), the entry, or the follower's or poker's profile, and marks it read the way opening it anywhere else
  does. Back from there returns to Unread, so you can work down the list.
- **✓ Mark all read** is the top row while anything is unread. It asks
  first, then marks every notification read on your account (mentions, Feed
  and guild alerts, and any the device doesn't list) and each unread C-Mail
  conversation, as the website would. Nothing is retried; if some C-Mail
  stays unread you get "Some C-Mail stayed unread".
- Notices about your own account (`you`: a posting limit, a restriction, a
  gift, supporter or moderator status, edit, API or image access) open a
  screen with their whole text, and are read once opened. They show with
  either filter below.
- **Settings → Unread shows** (and web config) picks **All** (the default) or
  **Replies & mentions**, which leaves out followers, pokes, bookmarks and new
  entries: they then don't count on Home, light the notification light or
  beep. Switching to it drops those already listed; they stay unread on the
  website.
- Nothing is fetched for this screen: it shows what the device already knows
  from the checks described under [Alerts](#alerts).

## Search

Search cyberspace.online for people, entries and replies, from Home →
**Search** (a tile on touch boards), just above Settings. Not on the Cardputer
ADV. You must be signed in and online.

- **The query line** (`search>`) is open for typing when you arrive, with your
  last search still there. Centre/Enter searches; nothing is sent until you
  press it, and nothing is retried.
- **Results** come in up to three groups, **People**, **Entries** and
  **Replies**, each under a dim heading the cursor skips; empty groups are left
  out. A group with 8 hits ends in **More…**, which opens that kind's own list:
  Down on its last row loads the next page, and Back returns to your results.
- Centre (or a tap) opens a hit: a person's profile, an entry, or a reply's
  entry. Back from there returns to the results. Up from the first hit goes
  back to the query line; Back leaves for Home.
- The site allows 30 searches a minute, 60 an hour and 200 a day; past that
  you get "Too many searches; try again later".

## Alerts

While you're signed in, the device checks every minute, even with the screen
off. Rooms with new messages are marked in the room list. A new mention of
you shows a banner and sounds the buzzer, if **Alert sound** is on in
Settings or web config. Mentions are marked read when you open that room and scroll to the
bottom.

A new C-Mail does the same: a banner (`C-Mail from @name: …`) and the buzzer,
unless that conversation is open. Home shows the total unread C-Mail.

Feed alerts come from the same check: a reply to your entry or reply, or a
mention in one, shows a banner (`@name replied: …`) and sounds the buzzer if
it's on. If that entry is open, its replies just refresh instead. Home counts
them as Feed unread. An entry held for review shows a banner only.

## Web config

At `http://monster-cyberspace.local`, or the device IP, on your LAN:

- Status
- Wi-Fi: scan, add, and remove saved networks (up to 5)
- Cyberspace account: sign in (with an authenticator code when two-factor
  sign-in is on), sign out, resend verification, and a link to sign up on
  cyberspace.online
- Screen: theme, text size, orientation (touch boards), brightness (not
  e-paper), screen timeout and spell check
- Lights and sound: alert sound, vibrate on tap and on alerts (the T-Display
  P4), notify light, LED brightness, power light and Wi-Fi light colours (the
  Tanmatsu), keyboard light (boards with a lit keyboard); only what the board has
- Mascot (see Mascot below)
- Time: zone and NTP server (see Time and time zone below)
- Security: page password, setup-AP password, and whether the page is served
  on the joined Wi-Fi
- Backup, firmware updates, restart and factory reset
- About: who makes Monster, and a link and QR code to its website

The page wears the device's theme, and picking another theme recolours it
straight away. The section list on the left (wide screens) jumps to a section.

**Saving.** Changing any setting marks its row and section and lists it on the
bar at the bottom: **Save changes** (or Ctrl/⌘+S) sends them all in one
request, and **Discard** puts back what the device has. The device checks
every change before it writes any, so one bad field (an NTP server with a
space, say) saves nothing and the bar says which field and why. The password
boxes are empty: type a new password to change one, or tick **Turn the page
password off** / **Make the setup AP open**. Leaving the page with unsaved
changes asks first. The buttons that act at once stay where they are: Wi-Fi
scan and add, sign in and out, check for and install updates, backup and
restore, restart and factory reset.

### Security notes

The page is plain HTTP on your LAN, so set a page password on shared networks
(user `admin`). The setup AP is open unless a setup-AP password is set, so
anyone in radio range can join it while it runs. It runs with no saved
Wi-Fi (first boot or after a factory reset), when you turn it on in Settings,
or after the saved networks fail for 5 minutes, and anything entered on it
(Wi-Fi password, Cyberspace password) crosses that link unencrypted. Setting a
setup-AP password closes that gap for later setups. A backup download (see
Backup and restore) contains the refresh token and every password, so anyone
who can open the page can take them: set a page password.

## Time and time zone

The clock sets itself from the best source it has:

- **NTP** over Wi-Fi, best. It syncs each time Wi-Fi connects, from the NTP
  server set in web config (default `pool.ntp.org`), then `time.google.com`.
- **GPS**, when there's no Wi-Fi. A GPS time is used only when the clock is
  unset or hasn't synced in the last hour, so it never overrides a fresh NTP
  time.
- **RTC** (M9 only; its PCF8563 chip keeps time while the device is off). The
  device writes it after an NTP or GPS sync, at most once an hour, and reads
  it at boot, so the clock is right before Wi-Fi or GPS. The Wio Tracker L2
  and the T-Deck Plus have no RTC, so their clocks are unset until NTP or GPS.

The GPS powers itself on only while it's needed: when the clock is unset or
its last sync is over 6 hours old. It turns off once the clock is set. A
search with no fix gives up after 15 minutes and tries again an hour later.
On the T-Deck Plus "off" only stops listening: the receiver shares the main
power rail and stays powered (about 20 mA).
For a first fix, take the device outdoors with a view of the sky.

You set the time zone yourself; it never changes on its own. Pick it in
any of three places:

- the setup page's **Wi-Fi** section, during first setup;
- web config under **Time**: pick a **Zone**, or **Custom** to type a POSIX
  TZ string (1–63 characters);
- **Home** → **Settings** → **Time zone: …**, which opens the list of zones.

The zone applies at once. **NTP server** takes a host name (1–63
characters). **Save time** saves the zone and the server.

**Home** → **Settings** and the web Status page show three lines:

- **gps:** `none` (no GPS on this board), `off`, `searching m:ss`, or
  `fix, N of M satellites`.
- **time:** the source and age of the last sync, such as `NTP, just now` or
  `GPS, 12 min ago`; `RTC, at boot`; or `not set`.
- **zone:** the zone name, or the POSIX string with `(custom)`.

Privacy: your position is never sent anywhere, never stored and never logged.
The serial log says only whether there's a fix and satellite counts.

## Screen timeout

After the screen timeout (Settings or web config, 30 s by default) with no
key press or touch, the backlight dims for the last 10 seconds and then the
screen locks: either the **screensaver**, Fluffy (the monster from the boot
splash) bouncing slowly round a dim screen, or **screen off**, as set by **At timeout**. Any input during the
dim wakes it back to full. Incoming messages neither wake the screen nor
restart the timeout.

For 3 s after the screen locks every input is ignored. After that the screen
wakes just as it does from screen off on that board (hold centre on the M9,
Wake hold on the Wio Tracker L2, any input on the T-Deck Plus and the Pager,
a double tap on the CrowPanels), and the waking input does nothing else. A peek (a centre or
Wake tap) shows the last few messages for 10 s and then returns to the
screensaver. **Never** keeps the screen on.

## Mascot

Fluffy, the monster on the boot splash and the screensaver, can be swapped
for your own art, and his speech-bubble phrases for your own. Art is up to 6
lines of 13 plain ASCII characters; phrases are up to 10, of 1 to 80
characters each. Either can be left as Fluffy's.

- **On the browser flasher:** **Make your Fluffy** opens an editor with a
  live preview and presets (Fluffy, cat, dog, rhino, platypus); **Phrases**
  opens ten rows, prefilled with Fluffy's six. The page remembers your
  choices, and the line under Install says what will be flashed. Install
  then writes your mascot along with the firmware.
- **In web config:** the **Mascot** section has a preset picker, the art,
  the phrases one per line, and **Put Fluffy back** (art and phrases both),
  saved with **Save changes**. It shows on the next splash or screensaver, with no
  restart.

The mascot lives in its own part of the flash, so firmware updates and a
factory reset keep it. It is not in backup files. Installing from the
flasher with Fluffy's defaults does not clear an earlier mascot (unless you
choose erase): use **Put Fluffy back** in web config instead.

## Settings

**Home** → **Settings** shows the account, the Wi-Fi network and IP, the web
config address, the battery, the setup AP state and the gps, time and zone
lines (see Time and time zone), with ten actions, plus Orientation on a
touch board and two more on a board with an SD card slot. On the Tab5, the
Tanmatsu and the Wio Tracker L2, and on the T-Display P4 and the CrowPanels
in landscape, those status lines are on Home instead (between or below the
buttons, or beside the menu) and Settings shows only its actions. When they
sit below the buttons, Fluffy fills the space between the two columns if it
fits. Under the status lines a line divides them from what Unread lists; tap
a row to open it. There Home has no Unread button: Messages spans the whole top
row, with C-Mail and Rooms under it, and the page scrolls by dragging when it is taller than the
screen:

On a touch board the actions are a grid of buttons, each with its current
value dim under it. On the T-Deck Plus and the Mesh Deck the arrows move a
highlighted outline between them and Select opens one; Left from the first
column, or Back, returns Home. Dragging or tapping hides the outline (on the
Home tiles too); the next arrow or Select brings it back on the first button
shown without moving or opening anything.

- **Theme: …** Opens a box with every theme (see Themes); picking one
  applies and saves it.
- **Text size: …** Opens a box with the three sizes (Compact, Comfortable,
  Large); picking one applies and saves it.
- **Time zone: …** Opens the zone list; Centre picks one and saves it, Back
  closes the list unchanged.
- **Orientation: …** (touch boards) Opens a box with the four orientations; picking one
  turns the screen at once and saves it.
- **Brightness: …** (not e-paper) Opens a bar from 10% to 100% in steps of
  10; the screen follows each step, Set saves it and Back puts the old level
  back. 100% by default. Dimming and the screensaver never go brighter.
- **Screen timeout: …** Opens a box with 15 s, 30 s, 1, 2, 5, 10, 30 and
  60 min, and Never; picking one saves it. 30 s by default. See Screen timeout.
- **At timeout: screensaver / screen off.** Centre switches what the screen
  timeout does and saves it.
- **Keyboard light: …** (M9, T-Deck Plus, T-Deck Pro, Pager, T-Display P4 with
  its keyboard, Tanmatsu) Opens a box with
  Low, Medium, High and Off; picking one saves it (also under Lights and sound in web
  config). The keys are lit only while
  the screen is on. Off by default, except on the T-Display P4 (Medium, and F11
  steps it), the Tanmatsu (Medium, and Fn + F5 steps it) and the M9, where it is High and its
  keyboard lights the keys itself after a press; Off there switches that light
  off until the M9 is power cycled.
- **LED brightness: …** (Tanmatsu) Opens a bar with Off, Dim, Low, Medium and
  High for the power, Wi-Fi and notification LEDs together; the LEDs follow
  each stop, Set saves it and Back puts the old level back. Medium by default.
- **Power light: …**, **Wi-Fi joined: …**, **Wi-Fi setup AP: …** and **Wi-Fi
  looking: …** (Tanmatsu) Open a box with the colours (or Off); picking one
  saves it. Green, green, blue and yellow by default.
- **Channel light**, **Mention light**, **Feed light**, **C-Mail light** and
  **Light timeout: …** (Mesh Deck, Cyber Deck Plus, Tanmatsu, and the Tab5
  with its keyboard) Open a box with
  the colours (or Off) and the timeouts; see Mesh Deck.
- **Alert sound: on / off** (boards with a buzzer or speaker: not the Mesh
  Deck, T-Deck Pro or CrowPanels) Centre switches the beep for mentions,
  C-Mail and Feed alerts and saves it, with one beep when it goes on. Also
  **Alert sound** under Lights and sound in web config. On by default. On boards
  with a speaker (Wio L2, T-Deck Plus, Pager, Cyber Deck Plus, Cardputer ADV,
  T-Display P4, Tanmatsu, Tab5, CardputerZero) it reads **Alert sound: 60%** and opens a volume slider
  instead: Left/Right (or Up/Down, or a tap on the bar, "-" or "+") move it
  in 10% steps from Off to 100%, beeping at each level; Centre or **Set**
  keeps it, Back or **Cancel** puts the old level back. Web config shows an
  **Alert sound** slider too (far left is Off). 60% is the default. The M9's
  buzzer is on or off only.
- **Tap vibration: on / off** and **Alert vibration: on / off** (T-Display
  P4) Centre switches the buzz on taps or on alerts and saves it; see
  T-Display P4. Both on by default.
- **Spell check: on / off.** Centre switches suggestions while typing (see
  Spell check). On by default.
- **Wi-Fi: …** Shows the joined network and opens Wi-Fi on the device (see
  above).
- **Turn setup AP on / off.** Brings up the setup AP (its name, password state
  and `http://192.168.4.1` are shown) while staying on your Wi-Fi, so you can
  reach web config when your network is unreachable. It stays on until you
  turn it off or restart.
- **Firmware: …** Shows the running version. Select it to check for an update;
  when one is found it reads `vX.Y.Z available`, and selecting it again asks
  **Install vX.Y.Z? The device restarts.** See Firmware updates.
- **Auto-update: on / off.** When on, an update found by the daily check
  installs and restarts by itself. Off by default.
- **Back up to SD card** and **Restore from SD card…** (boards with a card
  slot). See Backup and restore.
- **Account…** The switches of your cyberspace.online account: guild threads
  in the Feed, watching threads you reply to, filtering NSFW, and which
  notifications you get. They load when you open it; Centre changes one, and
  nothing is sent until **Save changes** at the end (or the commands button).
  Back with changes asks. 2 saves a minute, 15 a day.
- **Log out** (confirm with **Log out**). Signs out of Cyberspace and goes to
  the Setup screen. Wi-Fi and preferences are kept.
- **Factory reset…** (confirm with **Erase everything**). See below.
- **About.** Who makes Monster for Cyberspace and its version, with a QR code
  of its website (`https://monster.sumat.org`) to scan with a phone. Back
  returns to Settings.

If the saved networks fail for 5 minutes, the setup AP comes up by itself.
It goes away again once Wi-Fi is back and nobody is joined to it.

## Installing through Launcher

On the boards [bmorcelli's Launcher](https://github.com/bmorcelli/Launcher)
supports (ThinkNode M9, Wio Tracker L2, T-Deck Plus, CrowPanel Advance 5.0",
T-LoRa Pager, T-Deck Pro, Cardputer ADV, T-Display P4 and Tab5), Monster for
Cyberspace can live beside other firmware under Launcher. Install it from
Launcher's online list once it is listed there, or copy the release's
`monster-cyberspace-<board>-vX.Y.Z-ota.bin` (`-app.bin` on the Cardputer ADV)
to the SD card and install it from Launcher's SD menu. Don't give Launcher the
factory `.bin`: it would reserve far more flash than the app needs.

Installed that way:

- Updates come through Launcher: install the new release the same way.
  **Settings → Firmware** says so, and there is no Auto update.
- The mascot is always Fluffy, and web config has no Mascot section:
  Launcher's flash layout has no room kept for a custom one.
- To get back to Launcher, restart the device (power off and on, or reset)
  and press a key or tap during Launcher's boot screen.

Your settings are kept in flash Launcher shares, and stay through Launcher
reinstalls. A USB install from the flasher page replaces Launcher, and this
firmware then starts with fresh settings (restore a backup to bring them
back).

## Firmware updates

(Not on the Cardputer ADV, which has no over-the-air updates: install new
releases from the flasher page over USB. Not under Launcher either: see
"Installing through Launcher".)

The device looks for a new release 20 seconds after joining Wi-Fi and then
once a day, straight from this project's GitHub releases over HTTPS. It only
asks GitHub which release is newest; nothing else is sent. When one is
found, **Settings → Firmware** says so. Installing downloads the image,
checks its signature, and restarts into it (`installing N%` shows progress).
Your settings are kept. If the new firmware fails to start, the device goes
back to the previous one by itself.

Web config's **Firmware** section does the same: **Check for updates**,
**Install**, and **Install updates automatically**.

A board installed with an image from before over-the-air updates arrived
needs one USB install of a release first (see the README); until then
Firmware says updates need it.

## Backup and restore

A backup is one YAML file holding every saved setting: Wi-Fi networks and
their passwords, the time zone and NTP server, the page and setup-AP
passwords, theme, text size and other preferences, and your Cyberspace email
and sign-in token. Restoring it on a reset or new device brings it back
signed in.

**The file holds your passwords and a sign-in token.** Anyone who has it can
use your Cyberspace account, so keep it private.

- **On the device** (boards with an SD card slot): **Home** → **Settings** →
  **Back up to SD card** writes `rc-backup-YYYYMMDD-HHMMSS.yaml` (or
  `rc-backup-N.yaml` before the clock is set) to `/monster-cyberspace/backups/`
  on the card. **Restore from SD card…** lists the backups newest first;
  pick one and confirm **Restore**. Backups made under the earlier names sit in
  `/platy-cyberspace/backups/` or `/rhino-cyberspace/backups/`; move them
  across to restore them.
- **During setup**, when the card holds backups, the Setup screen offers
  **Restore from SD card** below **Log in on this device**.
- **In web config**, the **Backup** section has **Download backup**,
  **Restore from file…** (an uploaded `.yaml`, at most 16 KB), and, on boards
  with a slot, **Save backup to SD card** plus a list of the card's backups,
  each with restore, download and delete.

You can edit a backup in a text editor. Keys missing from a file keep the
device's current values, and a file with any error is refused as a whole
with the line number. A restore saves the settings and restarts the device.
A backup's sign-in token may no longer be accepted by the time you restore
it (it was renewed or signed out since). The device then
signs out, keeps your email, and says **Signed out: please log in again** on
the setup screen and the login form; sign in there or in web config.

The card can be pulled out at any time between operations; with no card,
each action says **No SD card**.

## Back to setup mode

A **factory reset** erases saved Wi-Fi, the account token, preferences and
both passwords, then restarts into setup mode. You can do it from either
place:

- **Home** → **Settings** → **Factory reset…** → select **Erase everything**.
- Web config → **Factory reset…** (you confirm twice).
