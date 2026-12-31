# Catching up with API 1.0.0

2026-12-31. API reference: `https://api.cyberspace.online/docs.md` (v1.0.0).
Approved by the owner on 2026-12-31. First hardware check: the T-Deck Plus.

## Why

A review of the 1.0.0 docs against 4.3.0 found members with two-factor
authentication can't sign in at all, and three website features the device
lacks. These four come first; the wiki, tarot readings, the member directory
and coloured nicknames can follow.

## Goals

Every item is on every board and in the GTK app, with host tests.

1. **Two-factor sign-in.** When `POST /v1/auth/login` answers `403
   TOTP_REQUIRED`, the login form shows an **Authenticator code** field (six
   digits) under the password and Enter sends the login again with `code`.
   The password is held in RAM only until that send, then wiped; it is never
   saved. `TOTP_INVALID` shows "Wrong or expired code" and keeps the field.
   Web config's sign-in and the GTK login page do the same. Refresh never
   needs a code.
2. **Feed tabs.** `GET /v1/posts?feed=following|friends|interests|discussions`.
   Home's Following uses `feed=following` instead of scanning Feed pages for
   followed authors. The Feed menu adds Friends, Interests and Discussions,
   each a list like Following. Discussions are ordered by activity, so tab
   lists only page older; they merge no new entries.
3. **Block and mute.** A profile's menu has Block/Unblock and Mute/Unmute,
   each confirmed with its limit (10 a minute, 100 a day, shared), as Follow
   is. `POST`/`DELETE /v1/users/:username/block|mute`. Settings → Account
   has **Blocked & muted**: `GET /v1/users/me/blocks` and `/mutes`, one
   list; a row opens the profile, where it can be undone.
4. **Jukebox genres.** The Jukebox menu has Genres: `GET /v1/genres`, each row
   the name and track count; picking one opens the existing genre view.

## Non-goals

The wiki, tarot, the user directory, coloured nicknames, the unread-count
endpoint, following or muting topics (Interests uses whatever the website
set), and notice types past the 30-type filter.

## Rules

Every write comes from a key press and is never retried. No test or agent
calls the live API. The password and the code are never logged.

## Approaches

- **Code step in the existing forms** (picked): the form keeps its fields and
  grows a third when asked. One place to sign in, as the website does.
- A separate code screen: more navigation, and the password would have to be
  handed between screens.
- Asking for the password again with the code: simpler, but worse to type on
  a small keyboard.

Tabs reuse `FeedListScreen` kinds, as Following and Jukebox do, rather than a
tab bar the small panels have no room for.

## Left to the builder

Names of commands, events and parsers; where the block/mute state of a
profile comes from (`/v1/users/me` `blockedUsers` and the mutes list);
layout of the code field on each form; `AGENTS.md`'s note that blocking is
website-only is replaced.
