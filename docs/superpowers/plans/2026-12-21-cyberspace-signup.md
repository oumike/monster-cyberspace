# Sign up from the login page: implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The login form links to cyberspace.online's signup page via a pre-generated QR code on a Sign up screen; web config and the desktop app link to it.

**Architecture:** `scripts/about_qr.py` also writes `lib/core/src/signup_qr.h` from `RC_SIGNUP_URL` in `lib/core/src/signup.h`. About's text-and-QR layout moves to `src/screens/qr_page.{h,cpp}` (`syncQrPage`), used by `AboutScreen` and a new `SignupScreen` (`router::Id::Signup`). `LoginFormScreen` gets a third focus, the "No account? Sign up" row.

**Tech Stack:** C++17, LVGL 9.5 through `lib/lvui`, segno 1.6.6 (generator only), GTK 3.

**Spec:** `docs/superpowers/specs/2026-12-21-cyberspace-signup-design.md`

## Global Constraints

- Signup URL `https://cyberspace.online/?signup=1`, label `cyberspace.online/?signup=1`.
- No LVGL QR widget; the existing room/entry/guild QR codes (`qrToCells`, `QrBox`) unchanged.
- Never call the live Cyberspace API; nothing is sent, the device only shows a link.
- SPDX header on new files; `git commit -s` with the Copilot trailer; board-agnostic code.

## Review Focus

- Focus on the Sign up row: no text field takes keys; Backspace on backspace-is-Back boards still leaves the form.
- Returning from Sign up keeps the typed e-mail.
- Cardputer ADV (240x135, lean): the login form's rows and the Sign up QR still fit.
- A busy (signing in) form ignores the Sign up row.

---

### Task 1: Signup QR and the shared QR page

**Files:** Create `lib/core/src/signup.h`, `lib/core/src/signup_qr.h` (generated), `src/screens/qr_page.{h,cpp}`; modify `scripts/about_qr.py`, `src/screens/about.cpp`; test `test/test_qr_image/test_main.cpp`.

**Interfaces:** Produces `rc::signup::kQrSize`, `rc::signup::kQrBits`; `enum class QrTone { Title, Normal, Dim }`, `struct QrPageLine { const char* text; QrTone tone; bool gapBefore; }`, `void syncQrPage(lvui::CellText&, lvui::QrImage&, const QrPageLine*, int count, const uint8_t* bits, int size)`.

- [x] Write `test_signup_qr_has_finder_patterns`: the three 7x7 finder corners of `rc::signup::kQrBits` are dark on their border and centre; it fails to compile before the header exists.
- [x] Generate the header, run `pio test -e native -f test_qr_image`: PASS.
- [x] Move About's layout into `syncQrPage`; About looks the same.
- [x] Build `pio run -e m9`; commit "Add the signup QR code and a shared QR page".

### Task 2: Sign up row and screen

**Files:** Modify `src/screens/login_form.cpp`, `screens.h`, `router.{h,cpp}`; create `src/screens/signup.cpp`.

- [x] `LoginFormScreen`: focus 2 is the row; Down 0→1→2, Up 2→1→0; Select or a tap (`{Focus, target 2}` then `{Select}`) on it goes to `Id::Signup`; `acceptsText()` false there; the row is drawn selected (selectBg/selectFg) while focused. `enter("keep")` keeps the typed e-mail.
- [x] `SignupScreen`: lines per the spec, `syncQrPage` with the signup bits; Back/Left/Select → `router::go(Id::LoginForm, "keep")`; hint "back: log in" / "‹ log in".
- [x] Build `m9`, `cardputer_adv`, `tab5`; commit "Add Sign up to the login form".

### Task 3: Web config and desktop app

- [x] Web config account section: `<p>No account? <a href="https://cyberspace.online/?signup=1" target="_blank" rel="noopener">Sign up at cyberspace.online</a></p>`.
- [x] GTK Log in page: a `gtk_link_button_new_with_label(RC_SIGNUP_URL, "No account? Sign up")`.
- [x] Build `m9` and the GTK target in the cp0 container; commit "Link to signup from web config and the desktop app".

### Task 4: Docs

- [x] docs/USE.md (login form, web config account), docs/TESTING.md open hardware check, AGENTS.md line. Commit "Document Sign up".
