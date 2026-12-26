# API 0.9.8 catch-up Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [x]`) syntax for tracking.

**Goal:** Add the eight API 0.9.8 features the firmware lacks, on every board and in the GTK app.

**Architecture:** Parsing, JSON bodies, limits and row text go in `lib/core` with host tests. The network calls go in `CsApi` and the existing workers. Screens and GTK pages only wire them up.

**Tech Stack:** C++17, ArduinoJson, LVGL 9.5, Unity tests under PlatformIO, GTK 3.

**Spec:** `docs/superpowers/specs/2026-12-25-cyberspace-api-098-design.md`

## Global Constraints

- Never call the live API. Tests use synthetic fixtures.
- Every write comes from a key press; no automatic retries.
- `src/hal/<board>/` is never included outside itself.
- New source files start with `// SPDX-License-Identifier: GPL-3.0-or-later`.
- Commits are signed off (`git commit -s`).
- Each task: tests first (seen failing), code, `pio test -e native` green, commit.

## Review Focus

- A message with runs of blank lines: the server collapses them, so they count as one line (Task 2).
- `/artful` or `/art` with nothing under it: the first is plain text, the second is refused before sending (Task 2).
- A settings reply holding notification types we don't list: Save sends them back unchanged (Task 5).
- A song on an entry behind a content warning: the Jukebox row shows the warning, not the song (Task 6).
- An account notice with no `reason` or an actor of `system`: a full sentence still shows, and no profile opens (Task 7).

### Task 1: Delete in C-Mail

**Files:** `src/cs/cs_api.{h,cpp}`, `src/app/net_worker.cpp`, `src/screens/room.{h,cpp}`, `src/chat/fake_chat_source.cpp`, `linux/gtk/pages/room.cpp`

**Produces:** `ApiError CsApi::cmailDelete(const std::string& id, const std::string& messageId)` with its own `makeDeleteLimiter()`.

- [x] `CmdType::Delete` with a conversation open calls `cmailDelete`; an error shows its banner.
- [x] The message menu offers Delete on your own message in C-Mail (still no Report); GTK the same.
- [x] Commit `Delete your own C-Mail messages`.

### Task 2: Multi-line messages and /art

**Files:** create `lib/core/src/chat/message_draft.{h,cpp}`, `test/test_message_draft/test_main.cpp`; modify `palette.cpp`, `test/test_widgets`, `src/screens/room.{h,cpp}`, `linux/gtk/pages/room.cpp`

**Produces:** `bool isArtCommand(std::string_view)`, `const char* messageError(std::string_view)` (nullptr when it can be sent), `std::string messageToSend(std::string_view)` (trailing blank space cut; art keeps its leading spaces).

- [x] Tests: 10 lines pass, 11 give `At most 10 lines`; blank runs count once; over 2,048 bytes gives `Too long: at most 2048 bytes`; empty gives `Nothing to send`; art of 25 lines passes, 26 gives `Art: at most 25 lines`, 81 columns gives `Art: at most 80 columns`; `/art` alone gives `Put the art under /art`; `/artful` is not art. `/art` is in the C-Mail palette.
- [x] `RoomScreen::View::Write`: a `TextArea` and a lazily made `TextBox`; Select adds a line; Palette/Options opens Send / Discard…; Back asks when there is text. Room menu: Write more lines…. Picking `/art` opens it on `/art\n`. A failed send with a line break reopens it.
- [x] GTK: the same from the room menu and `/art`, in a dialog.
- [x] Commit `Write messages of several lines, and /art in C-Mail`.

### Task 3: No replies in the Composer

**Files:** `lib/core/src/feed/compose.{h,cpp}`, `test/test_feed_compose`, `src/screens/composer.{h,cpp}`, `src/feed/fake_feed_source.cpp`, `linux/gtk/pages/composer.cpp`

**Produces:** `bool EntryDraft::noReplies`.

- [x] Tests: `entryJson` holds `"repliesDisabled":true` only when set; `guildThreadJson` and `entryPatchJson` never hold it.
- [x] A No replies checkbox beside NSFW, for new Feed entries only.
- [x] Commit `Composer: publish an entry nobody can reply to`.

### Task 4: Pin an entry

**Files:** `lib/core/src/people/{profile.h,people_parse.cpp,profile_edit.{h,cpp}}`, `test/test_people`, `src/app/{messages.h,people_worker.{h,cpp}}`, `src/screens/{entry,profile}.cpp`, fakes, GTK entry and profile

**Produces:** `std::string Profile::pinnedPostId`, `std::string pinJson(const std::string& postId)` (`{"pinnedPostId":null}` for ""), `CmdType::PinEntry` (a = postId or "", b = my username), `PeopleState::pinned` and `pinnedKnown`.

- [x] Tests: parse with, without and null; both JSON bodies.
- [x] Entry menu: Pin to profile / Unpin on your own, undeleted, non-guild entries. Profile link: Pinned.
- [x] Commit `Pin an entry to your profile`.

### Task 5: Account settings

**Files:** create `lib/core/src/people/account_settings.{h,cpp}`, `test/test_account_settings`, `src/screens/account.cpp`, `linux/gtk/pages/account.cpp`; modify `rate_limiter`, `cs_api`, `messages.h`, `people_worker`, `locked_people.h`, `router`, `screens.h`, `settings.cpp`, GTK `gapp.h` and `settings.cpp`

**Produces:** `struct AccountSettings { bool guildPosts, autoWatch, filterNsfw; std::map<std::string,bool> notices; }`, `bool parseAccountSettings(body, out)`, `std::string accountPatchJson(before, after)` ("" when unchanged), `accountRows()` (key and label, in order), `bool accountGet(s, i)`, `void accountToggle(s, i)`; `CmdType::OpenAccount`, `SaveAccount` (a = JSON); `EvtType::AccountLoaded`, `AccountSaved`; `makeSettingsLimiter()` 2/min, 15/day.

- [x] Tests: defaults on; false read; unlisted types survive a patch; only changed fields sent; unchanged is "".
- [x] Screen: rows with on/off, then Save. Back with changes asks.
- [x] Commit `Settings: your account's switches`.

### Task 6: Jukebox

**Files:** `lib/core/src/feed/{entry.h,feed_parse.cpp}`, `lib/core/src/ui/feed_layout.{h,cpp}`, `test/test_feed_parse`, `test/test_layout`, `cs_api`, `messages.h`, `feed_worker`, `net_worker`/`queues` wiring, `feed_list.cpp`, `entry.cpp`, `router`, fakes, GTK feed and entry

**Produces:** `struct Song { std::string artist, title, genre, src; }` as `Entry::song`; `FeedRow layoutSongRow(const Entry&, int64_t nowMs, int cols, const Theme&, int headCols)`; `ApiError CsApi::jukebox(genre, cursor, limit, out, next)`; `CmdType::OpenJukebox` (a = genre or "", n = 1 for the next page); `FeedListScreen::Kind::Jukebox`.

- [x] Tests: the song parsed; a row's two lines; a content warning hides it.
- [x] Feed menu Jukebox; its menu has More in this genre / All genres; Entry menu Show song link.
- [x] Commit `Jukebox: entries with a song`.

### Task 7: Account notices

**Files:** `lib/core/src/ui/{notice_text,unread_inbox}`, `test/test_notice_text`, `test/test_unread_inbox`, `feed_worker.cpp`, `locked_feed.h`, `notifications.cpp`, new `src/screens/notice.cpp`, `router`, GTK unread

**Produces:** `NoticeOpen::Text`, `bool isAccountNotice(std::string_view)`, `UnreadKind::Account` (target = text + '\n' + id, split at the last line break).

- [x] Tests: `noticeTypes(All)` lists exactly 30 distinct types; each account type gives a sentence with and without a reason.
- [x] Opening one shows its text on a Notice screen and sends `MarkNoticeRead`.
- [x] Commit `Unread: notices about your account`.

### Task 8: Docs and builds

- [x] `docs/USE.md`, `docs/TESTING.md` (hardware check), `AGENTS.md`.
- [ ] `pio test -e native`, `-e native_lv` (and lean), the Linux CTest suite, every firmware env, `tools/flash_headroom.py`, `tools/pr_guidelines.py main HEAD`, the GTK build.
- [ ] A review of the whole branch, then commit.
