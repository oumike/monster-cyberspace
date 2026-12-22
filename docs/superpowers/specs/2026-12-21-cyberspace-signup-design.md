# Sign up from the login page: design

Date: 2026-12-21. Status: approved by the user ("do it").

## Intent

Someone who finds Monster before they have a Cyberspace account meets a
login form with nowhere to go. Give them a way to create one. The API has no
signup endpoint ("Accounts are created on the website; there is no signup
endpoint", api.cyberspace.online/docs.md), so the device shows a QR code of
the website's signup link for them to open on their phone.

## Design

- **Signup link:** `https://cyberspace.online/?signup=1` (the website's own
  "Sign up" link), shown as `cyberspace.online/?signup=1`.
- **Device login form:** a third row under the password field, **"No account?
  Sign up"**. Down from the password moves to it, Up moves back; Select or a
  tap opens a **Sign up** screen. While it has focus no text field does.
- **Sign up screen:** a title, "Accounts are made on the website. Scan the
  code to sign up on your phone, then come back and log in.", the link text
  and its QR code, laid out as About's (under the text, or beside it when
  that draws bigger). Back, Left or Select returns to the login form with the
  e-mail still typed.
- **QR:** generated ahead of time by `scripts/about_qr.py` (segno 1.6.6),
  drawn by `lvui::QrImage`, as About's. Not LVGL's QR widget. The room,
  entry and guild QR codes are unchanged.
- **Web config:** the account section gets a plain link, "No account? Sign up
  at cyberspace.online" (the browser is already on a phone or computer).
- **Desktop app (GTK):** the Log in page gets a "Sign up" link button.

## Approaches

1. Row on the login form opening a Sign up screen (picked): fits every board,
   including touch-only ones and the Cardputer ADV's 240x135.
2. QR drawn on the login form itself: no room beside the fields on small
   panels.
3. A Setup menu item: misses people who reach the login form from Settings.

## Non-goals

No account creation through the API, no automation, nothing sent anywhere:
the device only shows a link.
