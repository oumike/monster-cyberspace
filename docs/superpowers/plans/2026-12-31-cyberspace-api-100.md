# API 1.0.0 Catch-up Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Two-factor sign-in, Feed tabs, block and mute, and Jukebox genres, on every board and in the GTK app.

**Architecture:** Parsers, request bodies and limiters go in `lib/core` with host tests; `src/cs/cs_api` gets one method per endpoint; commands run on `NetWorker` (login), `FeedWorker` (tabs, genres) and `PeopleWorker` (block, mute); screens reuse `FeedListScreen`, `TopicsScreen` and `ProfileScreen`, and the GTK pages mirror them.

**Tech Stack:** C++17, ArduinoJson, LVGL 9.5 (`lib/lvui`), GTK 3, PlatformIO native tests (Unity).

**Spec:** `docs/superpowers/specs/2026-12-31-cyberspace-api-100-design.md`

## Global Constraints

- Every write comes from a key press and is never retried. No test or agent calls the live API.
- The password and the 2FA code are never logged or saved; the password is wiped after the send that uses it.
- Block, unblock, mute and unmute share one limiter: 10 a minute, 100 a day.
- Feed tabs: `following`, `friends`, `interests`, `discussions`; never combined with `audio` or `genre`.
- Commits signed off (`git commit -s`), SPDX header on new source files.
- CI builds the firmware envs; locally run `pio test -e native`, `pio test -e native_lv` and `pio run -e tdeck` only.

## Review Focus

- A code typed with spaces or a dash ("123 456") — strip to digits; refuse anything but six digits with "Enter the 6-digit code" (Task 1 test).
- Back from the code step — returns to email/password with the password cleared, not a half-signed-in state (Task 2).
- A tab list that ends on its first page (`cursor` null) — no "Load older" row, no endless paging (Task 4 test on `feedTabPath`/existing side-list cursor).
- Blocking someone you follow — the API drops the follow; the profile must show Follow afterwards, so the follow index is reloaded (Task 5).
- An empty blocks and mutes list, or genres list — shows "Nobody blocked or muted" / "No genres" instead of a blank screen (Tasks 6, 7).

---

### Task 1: Login with a code (core + API + worker)

**Files:**
- Create: `lib/core/src/cs/totp.h`, `lib/core/src/cs/totp.cpp`
- Modify: `src/cs/cs_api.h`, `src/cs/cs_api.cpp` (`login`), `src/app/net_worker.h` (`LoginResult`), `src/app/net_worker.cpp` (`login`)
- Test: `test/test_api_parse/test_main.cpp`

**Interfaces:**
- Produces: `std::string rc::totpDigits(std::string_view typed)` — digits only, "" unless exactly 6; `int64_t rc::packTotp(const std::string& six)` (`1000000 + value`, 0 for none) and `std::string rc::unpackTotp(int64_t n)` ("" for 0); `std::string rc::loginErrorText(const ApiError&)`.
- Produces: `CsApi::login(email, password, code, Tokens&)` (code "" = none); `LoginResult::needCode` (true on `TOTP_REQUIRED` or `TOTP_INVALID`); `Command{CmdType::Login, email, password}` with `n = packTotp(code)`; the `AuthState` event's `code` is 3 when a code is needed (failure, `ok=false`).

- [x] **Step 1: Write the failing tests**

```cpp
void test_totp_digits() {
  TEST_ASSERT_EQUAL_STRING("123456", rc::totpDigits("123 456").c_str());
  TEST_ASSERT_EQUAL_STRING("012345", rc::totpDigits("012-345").c_str());
  TEST_ASSERT_EQUAL_STRING("", rc::totpDigits("12345").c_str());
  TEST_ASSERT_EQUAL_STRING("", rc::totpDigits("1234567").c_str());
}
void test_totp_pack() {
  TEST_ASSERT_EQUAL_STRING("012345", rc::unpackTotp(rc::packTotp("012345")).c_str());
  TEST_ASSERT_EQUAL_INT64(0, rc::packTotp(""));
  TEST_ASSERT_EQUAL_STRING("", rc::unpackTotp(0).c_str());
}
void test_login_error_text() {
  TEST_ASSERT_EQUAL_STRING("Enter the 6-digit code from your authenticator app",
      rc::loginErrorText(rc::ApiError{403, "TOTP_REQUIRED", "x"}).c_str());
  TEST_ASSERT_EQUAL_STRING("Wrong or expired code",
      rc::loginErrorText(rc::ApiError{403, "TOTP_INVALID", "x"}).c_str());
  TEST_ASSERT_EQUAL_STRING("Bad password", rc::loginErrorText(rc::ApiError{401, "X", "Bad password"}).c_str());
}
```

- [x] **Step 2:** `pio test -e native -f test_api_parse` — FAIL (no `cs/totp.h`).
- [x] **Step 3:** Implement `totp.{h,cpp}`. `CsApi::login` adds `d["code"]` only when non-empty and wipes it with the body. `NetWorker::login` unpacks `c.n`, sets `r.needCode`, posts `AuthState` with code 3 and `loginErrorText(e)`, and wipes `c.b`.
- [x] **Step 4:** `pio test -e native -f test_api_parse` — PASS.
- [x] **Step 5:** Commit `Login: send the authenticator code when the account has 2FA`.

### Task 2: The device login form's code step

**Files:** Modify `src/screens/screens.h` (`LoginFormScreen`), `src/screens/login_form.cpp`.

**Interfaces:** Consumes Task 1's `AuthState` code 3, `totpDigits`, `packTotp`.

- [x] **Step 1:** Add `InputLine code_; bool needCode_ = false; std::string heldPassword_;`. On `AuthState` code 3: `needCode_ = true`, focus the code field (index 2; Sign up moves to 3 while it shows), keep the password typed (`heldPassword_` from the field before it was cleared; wiped with `std::fill` on leave, on Back, and after the send). Select on the code field: `totpDigits` empty → note "Enter the 6-digit code"; else send `Command{Login, email, heldPassword_}` with `n = packTotp(code)`, then wipe both.
- [x] **Step 2:** Lay out "Authenticator code" label and field under the password in `syncGrid` (rows 8–9, Sign up and notes move down 3) and `syncBig` (rows 6–7); `textKind()` for focus 2 is `TextKind::Username` (plain text, digits).
- [x] **Step 3:** Back while `needCode_`: drop the code step, clear the password and code, focus the password.
- [x] **Step 4:** `pio test -e native_lv` — PASS; `pio run -e tdeck` — SUCCESS.
- [x] **Step 5:** Commit `Login form: ask for the authenticator code`.

### Task 3: Web config and GTK sign-in

**Files:** Modify `src/web/web_server.cpp` (`postLogin`), `src/web/page.h` (login form JS), `linux/gtk/pages/login.cpp`.

- [x] **Step 1:** `postLogin` reads `code` (`totpDigits`), passes `packTotp` in `c.n`, and answers `{"ok":false,"needCode":true,"error":...}` when `r.needCode`.
- [x] **Step 2:** The page shows a hidden "Authenticator code" input when `needCode` comes back and sends email, password and code together; the browser keeps the password field as typed.
- [x] **Step 3:** GTK login page: an "Authenticator code" entry, hidden until an `AuthState` code 3; Sign in sends all three.
- [x] **Step 4:** `pio test -e native -f test_web_util` — PASS; `cd linux && cmake --build --preset sim` — builds.
- [x] **Step 5:** Commit `Web config and GTK: sign in with an authenticator code`.

### Task 4: Feed tabs

**Files:**
- Modify: `lib/core/src/feed/feed_parse.h/.cpp` (or a new `feed/feed_tab.h`), `src/cs/cs_api.{h,cpp}`, `src/app/messages.h`, `src/app/queues.cpp`, `src/app/feed_worker.{h,cpp}`, `src/app/people_worker.{h,cpp}` (drop the scan), `src/screens/screens.h`, `src/screens/feed_list.cpp`, `src/screens/router.{h,cpp}`, `src/feed/fake_feed_source.cpp`, `linux/gtk/pages/feed.cpp`, `linux/gtk/` page ids
- Test: `test/test_feed_parse/test_main.cpp`

**Interfaces:**
- Produces: `enum class FeedTab { Following, Friends, Interests, Discussions }`; `const char* feedTabName(FeedTab)` ("following" …); `std::string feedTabPath(FeedTab, const std::string& cursor, int limit)` → `/v1/posts?limit=20&feed=friends[&cursor=…]`.
- Produces: `CsApi::feedTab(FeedTab, cursor, limit, std::vector<Entry>&, std::string& next)`; `CmdType::OpenFeedTab` (`n` = tab, `a` = "more" to append) handled by `FeedWorker::openFeedTab(FeedTab, bool append)` through `openPaged`; `CmdType::OpenFollowingPosts` and `kFollowingSideTag` and the PeopleWorker scan removed; `FeedListScreen::Kind::Friends/Interests/Discussions`, `router::Id::Friends/Interests/Discussions`.

- [x] **Step 1: Write the failing test**

```cpp
void test_feed_tab_path() {
  TEST_ASSERT_EQUAL_STRING("/v1/posts?limit=20&feed=friends",
      rc::feedTabPath(rc::FeedTab::Friends, "", 20).c_str());
  TEST_ASSERT_EQUAL_STRING("/v1/posts?limit=10&feed=discussions&cursor=abc",
      rc::feedTabPath(rc::FeedTab::Discussions, "abc", 10).c_str());
}
```

- [x] **Step 2:** `pio test -e native -f test_feed_parse` — FAIL.
- [x] **Step 3:** Implement; Following becomes a tab like the other three (titles "Following", "Friends", "Interests", "Discussions"; empty text "Nothing here yet"). The Feed's commands menu adds Friends, Interests and Discussions after Bookmarks. The fake source answers `OpenFeedTab` with its old Following list for every tab.
- [x] **Step 4:** `pio test -e native` and `pio test -e native_lv` — PASS; `pio run -e tdeck` — SUCCESS; `cd linux && cmake --build --preset sim` — builds.
- [x] **Step 5:** Commit `Feed tabs: Following, Friends, Interests and Discussions from the API`.

### Task 5: Block and mute from a profile

**Files:**
- Modify: `lib/core/src/people/people_parse.{h,cpp}`, `lib/core/src/cs/rate_limiter.*` (or wherever `makeFollowLimiter` lives), `src/cs/cs_api.{h,cpp}`, `src/app/messages.h`, `src/app/queues.cpp`, `src/app/people_worker.{h,cpp}`, `src/store/locked_people.h` (`PeopleState::muted`), `src/screens/profile.cpp`, `linux/gtk/pages/profile.cpp`
- Test: `test/test_people/test_main.cpp`

**Interfaces:**
- Produces: `bool parseUserRefs(std::string_view body, std::vector<UserRef>& out)` for `GET /v1/users/me/blocks|mutes` (`struct UserRef { std::string userId, username; }` in `people/profile.h`); `RateLimiter makeBlockLimiter()` (10/min, 100/day).
- Produces: `CsApi::setBlocked(username, bool on)`, `CsApi::setMuted(username, bool on)` (POST/DELETE, one shared `blockL_`), `CsApi::blocks(std::vector<UserRef>&)`, `CsApi::mutes(std::vector<UserRef>&)`; `CmdType::Block/Unblock/Mute/Unmute` (`a` = username); `PeopleState::muted` (usernames).

- [x] **Step 1: Write the failing tests**

```cpp
void test_parse_user_refs() {
  std::vector<rc::UserRef> v;
  TEST_ASSERT_TRUE(rc::parseUserRefs(R"({"data":[{"userId":"u1","username":"ann"}],"cursor":null})", v));
  TEST_ASSERT_EQUAL(1, v.size());
  TEST_ASSERT_EQUAL_STRING("ann", v[0].username.c_str());
  TEST_ASSERT_TRUE(rc::parseUserRefs(R"({"data":[],"cursor":null})", v));
  TEST_ASSERT_EQUAL(0, v.size());
}
void test_block_limiter() {
  rc::RateLimiter l = rc::makeBlockLimiter();
  for (int i = 0; i < 10; ++i) TEST_ASSERT_TRUE(l.tryTake(0, 0));
  TEST_ASSERT_FALSE(l.tryTake(0, 0));
}
```
(Match the existing limiter test's call names in `test_limits_token` if `tryTake` differs.)

- [x] **Step 2:** `pio test -e native -f test_people` — FAIL.
- [x] **Step 3:** Implement. `openProfile` also reads `mutes()` into `PeopleState::muted`. `actionsFor` adds Block/Unblock and Mute/Unmute (from `blocked`/`muted`); the confirm reads "Block @x? They can't C-Mail or poke you, and follows both ways end. (10 a minute)" and "Mute @x? You stop seeing their entries and notifications. (10 a minute)". After a block, reload the follow index and the profile. Replace the "no block endpoint" comment in `cs_api.h`.
- [x] **Step 4:** `pio test -e native` — PASS; `pio run -e tdeck` — SUCCESS; sim builds.
- [x] **Step 5:** Commit `Profiles: block, unblock, mute and unmute`.

### Task 6: Blocked & muted list

**Files:** Modify `src/app/messages.h` (`CmdType::OpenBlocks`, `EvtType::BlocksUpdated`), `src/app/people_worker.cpp`, `src/store/locked_people.h` (`blockRows`), `src/screens/user_lists.cpp` (a `Kind::Blocks`), `src/screens/router.{h,cpp}` (`Id::Blocks`), `src/screens/account.cpp` (a row), `linux/gtk/pages/user_lists.cpp` and `account.cpp`.

**Interfaces:** Consumes Task 5's `blocks()`, `mutes()`, `UserRef`. Produces `std::vector<BlockRow> mergeBlockRows(const std::vector<UserRef>& blocked, const std::vector<UserRef>& muted)` in `lib/core/src/people/` — one row per username, sorted case-insensitively, `blocked`/`muted` flags; row label `@ann  blocked, muted`.

- [x] **Step 1:** Test `mergeBlockRows` in `test_people`: `{ann}` blocked and `{Ann, bob}` muted → 2 rows, `ann` both flags, `bob` muted only.
- [x] **Step 2:** Run — FAIL. **Step 3:** Implement; empty list text "Nobody blocked or muted"; a row opens the profile. **Step 4:** native + tdeck + sim — PASS.
- [x] **Step 5:** Commit `Settings → Account: Blocked & muted`.

### Task 7: Jukebox genres

**Files:** Modify `lib/core/src/feed/entry.h` (`struct Genre { std::string slug, name; int tracks = 0; }`), `lib/core/src/feed/feed_parse.{h,cpp}`, `src/cs/cs_api.{h,cpp}`, `src/app/messages.h` (`CmdType::OpenGenres`, `EvtType::GenresUpdated`), `src/app/feed_worker.{h,cpp}`, the feed state (genres beside topics), `src/screens/screens.h` + `topics.cpp` (`TopicsScreen` gets a `Kind { Topics, Genres }`), `src/screens/router.{h,cpp}` (`Id::Genres`), `src/screens/feed_list.cpp` (Jukebox menu: Genres), `src/feed/fake_feed_source.cpp`, `linux/gtk/pages/feed.cpp`.

**Interfaces:** Produces `bool parseGenres(std::string_view body, std::vector<Genre>& out)`; `CsApi::genres(std::vector<Genre>&)`; a genre row reads `name  N tracks` and opens `router::go(Id::Jukebox, slug)`.

- [x] **Step 1:** Test in `test_feed_parse`: `{"data":[{"slug":"hip-hop","name":"Hip Hop","tracksCount":7}],"cursor":null}` → one genre, slug `hip-hop`, tracks 7; `{"data":[]}` → empty, true.
- [x] **Step 2:** Run — FAIL. **Step 3:** Implement; empty text "No genres". **Step 4:** native + native_lv + tdeck + sim — PASS.
- [x] **Step 5:** Commit `Jukebox: list genres`.

### Task 8: Docs, PR

**Files:** `AGENTS.md` (replace "Blocking is website-only (no API call)"; add the catch-up's spec/plan pointers and a progress line), `docs/USE.md` (login code, tabs, block/mute, genres; replace the "Blocking is done on the website only" passage), `docs/TESTING.md` (an open "API 1.0.0" hardware check, T-Deck Plus first).

- [x] **Step 1:** Edit the docs; tick this plan's boxes.
- [x] **Step 2:** `pio test -e native`, `pio test -e native_lv`, `python3 tools/pr_guidelines.py origin/main HEAD` — PASS.
- [x] **Step 3:** Commit `docs: API 1.0.0 catch-up`; push `api-100` and open the PR (the owner asked for one); CI builds every env.
