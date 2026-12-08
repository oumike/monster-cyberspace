### Monster for Cyberspace (next release)

### Changes

- CardputerZero: on the Raspberry Pi desktop, Monster for Cyberspace is now a full GTK 3 app instead of a window drawing the device's screen. It has a sections sidebar, resizable panes, real text fields, right-click menus, the app's themes and the Terminus font, and every feature the device has. It ships in the same `.deb`, and the LCD app in the launcher is unchanged.
- CardputerZero desktop: the window shrinks to about 320 px wide. In a narrow window the sections fold behind **≡** and a room's user list folds behind a **‹ N here** tab; both slide out when you need them, and button rows wrap.
- Building: `scripts/build-cardputer-zero.sh --install USER@HOST` builds the `.deb` and installs it on a CardputerZero over SSH; `scripts/build-upload-monitor.sh -Z` (with `-H USER@HOST`, or `-B` to only build) does the same.
