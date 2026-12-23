#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include "input/function_keys.h"
#include "input/key_event.h"

// Forward-declared so this header stays free of FS.h.
namespace fs {
class FS;
}

namespace rc {
enum class TextSize;  // ui/grid.h
}

// The hardware abstraction each board implements. One implementation is
// compiled per firmware env (src/hal/<board>/).
namespace board {

void begin();
const char* name();  // "M9", "WioL2"; also used in the setup AP name
// The release asset slug (scripts/release.sh env_out_name): "m9", "wio-l2", ...
const char* otaSlug();
int panelWidth();
int panelHeight();
// Sends rows [y0, y1) of a full panelWidth() x panelHeight() RGB565 frame.
void pushRows(const uint16_t* frame, int y0, int y1);
// A board that keeps no frame (the X4, without PSRAM) takes redraw and
// returns true: the UI then calls pushRows(nullptr, y0, y1) to say which rows
// changed, and redraw, called from pollKey, draws every line from the top
// through pushRows. Default: false (redraw unused).
bool setRedraw(void (*redraw)());
void backlight(bool on);
// Dims the backlight: 255 is the board's normal on level, 0 off. Boards with
// an on/off backlight treat any level above 0 as on.
void backlightLevel(uint8_t level);
void displaySleep(bool sleep);
// The keyboard backlight. hasKbLight: the board has one to set;
// kbLightDefault: its rc::KbLight index before any is saved. kbLight sets it,
// duty 0..255, lit only while screenOn (the M9's controller lights the keys
// itself on a key press, so there it is that light's brightness, and 0
// switches it off until a power cycle).
bool hasKbLight();
uint8_t kbLightDefault();
void kbLight(uint8_t duty, bool screenOn);
// An RGB notification light (the Mesh Deck's LEDs). notifyLight sets it:
// bit 0 red, bit 1 green, bit 2 blue, 0 off. A no-op without one.
bool hasNotifyLight();
void notifyLight(uint8_t rgb);
// Lights of their own for C-Mail and the Feed (the Tanmatsu's A and B, the
// Mesh Deck's keyboard halves), in notifyLight's rgb bits. With one, that
// source blinks there instead of on the notification light; Settings and web
// config name it cmailLightName / feedLightName (UTF-8). Default: none.
bool hasCmailLight();
void cmailLight(uint8_t rgb);
const char* cmailLightName();
bool hasFeedLight();
void feedLight(uint8_t rgb);
const char* feedLightName();
// A power light and a Wi-Fi light (the Tanmatsu's LEDs), each set in
// notifyLight's rgb bits. hasLedLevel: the status LEDs (these and the
// notification light) dim together, ledLevel giving each lit channel's value
// (rc::ledLevelValue), 0 off. Default: none of them.
bool hasPowerLight();
void powerLight(uint8_t rgb);
bool hasWifiLight();
void wifiLight(uint8_t rgb);
bool hasLedLevel();
void ledLevel(uint8_t value);
// The function-key table the help (Action::KeysHelp) shows: count rows.
// rc::kFunctionKeys unless a board's keyboard reaches them differently.
const rc::FunctionKey* functionKeys(size_t& count);
// The last line of the screensaver, telling the user how to wake the screen.
const char* wakeHint();
// The next pending key press, already mapped to a portable key.
bool pollKey(rc::KeyEvent& key);
int batteryPercent();  // -1 when unknown
bool externalPower();
// Returns at once; the tone plays in the background. hasSound: the board has
// a buzzer or speaker (default true); without one beep does nothing.
bool hasSound();
void beep(int freqHz, int ms);
// hasVolume: beeps can be made louder or softer (default false). setVolume
// takes a percent from ui/volume.h and applies to the next beep.
bool hasVolume();
void setVolume(uint8_t pct);
// A vibration motor. hasHaptic: the board has one; haptic buzzes it for ms
// and returns at once. Default: none, and haptic does nothing.
bool hasHaptic();
void haptic(int ms);
// The rc::Rotation index before any is saved. Default: 0.
uint8_t defaultRotation();
// Raw touch, for boards with a touch panel. readTouch is true while a finger
// is down, with x, y in the panelWidth() x panelHeight() frame.
bool hasTouch();
bool readTouch(int16_t& x, int16_t& y);
// Boards that can turn the panel: canRotate is a compile-time property.
// setRotation turns the panel scan and the touch transform together, and
// panelWidth/panelHeight follow (rotation r as in ui/rotation.h). A no-op on
// boards that can't rotate.
bool canRotate();
// An accelerometer that turns the panel when Orientation is Auto. hasTilt:
// the board found one (default false). readTilt gives gravity in the native
// panel's axes (x right, y down, z out of the screen; ui/tilt_rotate), any
// unit; false when there is no reading.
bool hasTilt();
bool readTilt(float& gx, float& gy, float& gz);
// A physical keyboard (the on-screen one is shown only without it).
bool hasKeyboard();
// Any keys or buttons that move a selection (keyboard, d-pad, trackball,
// buttons). Without them no cursor is drawn: touch picks by position.
bool hasKeys();
// Backspace means Back when nothing on screen consumes it.
bool backspaceIsBack();
// Any key, roll or touch wakes a dark screen, not only the board's wake key.
bool anyInputWakes();
// A centre tap (Select) on a dark screen or the screensaver shows the 10 s
// peek at recent messages. False: keys do nothing there, only the wake key
// (ScreenOff) acts. Default true.
bool keysPeek();
// What hints call the key that opens a screen's commands (Post in the
// composer): "ctrl" by default (ui/menu_key.h).
const char32_t* menuKeyName();
// With anyInputWakes on a touch board: only a double tap wakes the screen,
// so a brush against the panel doesn't.
bool doubleTapWakes();
// True when the only arrows are Up/Down (a wheel): pickers then step one cell
// at a time instead of moving in two dimensions.
bool upDownOnly();
// Lists get an Up / Select / Down button strip at their right edge
// (ui/widgets/side_nav.h), for touch panels where picking a row is a chore.
// The selection outline is drawn, as on keyed boards.
bool sideNav();
// The UI says each frame whether a text field takes typing, for keys only
// read then (the T-Deck Plus's mic key, polled from the raw key matrix).
void textEntry(bool active);
// The system's own keyboard types (iPhone, iPad, Mac): the UI docks no
// on-screen keyboard. It asks for the system's with showSystemKeyboard
// where it would have docked its own, and says each frame what the focused
// field holds (textField), so a password manager can fill it. Default false.
bool systemKeyboard();
void showSystemKeyboard(bool on);
void textField(rc::TextKind kind);
// The system edits the focused field as a whole (iPhone, iPad, Mac): the UI
// says each frame what the field holds (textState: its text, cursor and
// selection anchor in code points, whether it takes new lines; null text
// when no field takes typing) and the system moves the cursor and selection
// with Action::SetSelection, so its cursor drag, selection, cut, copy and
// paste work. A long press on a field counts in `holds`: the system selects
// the word there and offers its edit menu, and the screen's menu doesn't
// open. Default false.
bool systemTextEdit();
void textState(const std::u32string* text, size_t cursor, size_t anchor, bool multiline, uint32_t holds);
// The system's own notifications (iPhone, iPad, Mac). alert: a mention, C-Mail
// or Feed notice was raised; kind is "mention", "cmail" or "feed", text the
// banner's ("C-Mail from @name: preview"), at when it happened (epoch ms, 0
// unknown), so the board can post each one once while the app is out of
// sight. accountChanged: the account signed in (true) or out (false).
// checkNow: true asks the network side to look for mentions and mail at once
// (a background refresh); it is asked on every pass once signed in, so the
// next call after a true one also says that check is done. Defaults: nothing,
// and false.
void alert(const char* kind, const std::string& text, int64_t at);
void accountChanged(bool signedIn);
bool checkNow();
// The system owns the screen (iPhone, iPad, Mac): its brightness, timeout
// and lock. The UI never dims, locks or shows the screensaver, ignores
// screen-off keys, and Settings leaves out Brightness, Screen timeout and
// At timeout. Default false.
bool systemScreen();
// The login form in the biggest text that fits (up to twice the grid's
// large text), centred on the screen: for phones, where the grid's text is
// small to type an email and password into. Default false.
bool bigLoginForm();
// The channel page's input line, in rows (the phone's is taller to type
// into). Default 1.
int roomInputRows();
// Opens url in the system's browser (iPhone, iPad, Mac). Where canOpenUrl,
// the login form's Sign up opens the signup page instead of its QR screen.
// Defaults: false, and nothing.
bool canOpenUrl();
void openUrl(const char* url);
// An e-paper panel: slow refreshes, and the image stays with the power off.
// The UI then keeps still (no animation), uses rc::paperTheme only, and the
// panel's pushRows only marks what changed; the board refreshes it from pollKey.
bool eink();
void setRotation(uint8_t r);
// The emoji key (Ctrl) while typing opens the screen's actions first; the
// same key again while they're open swaps them for the emoji tray (the M9).
// Default false: it opens the tray straight away.
bool emojiKeyOpensActions();
// A board whose panel takes one text size only (the Cardputer ADV's 240x135:
// Compact) sets out and returns true; the UI then uses it on every screen and
// hides the text-size choice. Default false.
bool fixedTextSize(rc::TextSize& out);
// False on a panel too small for Large text (the Wio Tracker L2): Large is
// not offered and becomes Comfortable. Default true.
bool hasLargeText();
// A small, dense touch panel (the Tab5's 5" 720x1280 at 2x): the touch status
// bar is 2 rows tall instead of 1.5, and stays with a keyboard fitted.
// Default false.
bool tallTouchBar();
// Home shows the device's status lines (account, Wi-Fi, config, battery,
// setup AP, GPS, time, zone) in its middle in the current orientation, and
// Settings leaves them out; else they stay in Settings. Default false.
bool homeStatus();
// The system shows its own status bar and keeps the clock (iPhone, iPad,
// Mac): the top bar leaves out Wi-Fi, battery and the clock, the status lines
// leave out the account (the top bar has it), Wi-Fi, battery, setup AP, GPS,
// time and zone, and Settings leaves out Wi-Fi and Time zone (the system's
// apply). Default false.
bool systemStatus();
// Text sizes one rung bigger (rc::textRung), for a phone held at arm's
// length: Compact is the usual Large. Default false.
bool largerText();
// Home's unread rows (where it shows the status lines) wrap each item over up
// to this many lines, with a rule between items; 1 keeps one-line rows.
// Default 1.
int homeUnreadLines();
// The Composer shows a Post (or Save) button under its fields, for a phone
// whose only other way to it is the ⋯ corner. Default false.
bool postButton();
// Boards drawn into a resizable desktop window (the CardputerZero's window
// mode, ui/window_fit.h). canZoom shows the Zoom setting; setZoom (1-3)
// scales the panel up, and panelWidth/panelHeight follow. panelSizeChanged is
// true once after the window or the zoom changed the panel's size; the UI
// thread then resizes and relays out. pointerIsMouse: the touch pointer is a
// mouse, so no edge swipes. Defaults: false, a no-op, false, false.
bool canZoom();
void setZoom(uint8_t zoom);
bool panelSizeChanged();
bool pointerIsMouse();
// A key held to quit the app (the CardputerZero's Esc): true while it is
// held, with how long so far and how long it takes. Default false.
bool quitHold(uint32_t& heldMs, uint32_t& totalMs);
// Battery volts, 0 when unknown. Default 0.
float batteryVolts();
// GPS receiver. On: power, a 10 ms reset pulse, then the UART up. Off: the
// UART down, then power off.
bool hasGps();
void gpsPower(bool on);
// Raw NMEA bytes. Never blocks; 0 while off.
size_t gpsRead(uint8_t* buf, size_t n);
// Battery-backed RTC, in UTC seconds. rtcRead is false with no RTC, an I2C
// error, or a time the RTC flags as unreliable (lost power).
bool rtcRead(int64_t& epochUtc);
bool rtcWrite(int64_t epochUtc);

// Removable SD card, mounted one operation at a time. hasSdSlot is a compile
// -time property of the board. sdMount mounts the card and returns its
// filesystem, or nullptr with no slot or no card (the card may have been
// pulled since the last mount). Pair every non-null sdMount with sdUnmount.
// Not thread-safe: only the backup store calls these.
bool hasSdSlot();
fs::FS* sdMount();
void sdUnmount();
// Where backups go, as Settings names it: "SD card" (the default), or a
// folder on boards whose sdMount is a directory (the CardputerZero).
const char* backupPlaceName();
inline bool backupOnCard() { return std::strcmp(backupPlaceName(), "SD card") == 0; }

}  // namespace board
