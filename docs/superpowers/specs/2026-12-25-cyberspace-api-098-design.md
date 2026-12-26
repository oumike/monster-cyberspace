# Catching up with API 0.9.8

2026-12-25. API reference: `https://api.cyberspace.online/docs.md` (v0.9.8).
Approved by the owner on 2026-12-25.

## Why

The device should do what the website does, without new clutter on Home. A
review of the 0.9.8 docs against 4.2.0 found eight things missing.

## Goals

Every item is on every board and in the GTK app, with host tests.

1. **Delete in C-Mail.** Your own message's menu has Delete, with the rooms'
   confirmation. `DELETE /v1/cmail/:id/messages/:messageId`, 5 a minute and 30
   a day. The live stream brings the tombstone back, as in rooms.
2. **Multi-line messages.** Write more lines… in the room and conversation
   menus opens an editor on what is typed. Enter starts a new line; its menu
   has Send and Discard. At most 10 lines and 2,048 bytes; a send over the
   limit is refused with a banner and the text stays. Back with text asks
   before discarding. A failed send keeps the text.
3. **`/art`.** Offered in C-Mail too. Picking it opens the editor on `/art`
   and a new line. At most 25 lines of 80 columns after the command.
4. **No replies.** A checkbox in the Composer for new Feed entries
   (`repliesDisabled: true`). Hidden in edits (the API answers 400) and guild
   threads (not in that endpoint's fields).
5. **Account settings.** Settings → Account: guild threads in the Feed
   (`showGuildPostsInFeed`, default on), watch threads I reply to
   (`autoWatchOnReply`, on), filter NSFW (`filterNSFW`, on) and the
   notification types (missing means on). Loaded on opening; changes are kept
   on the device until Save, which sends one PATCH with only what changed. 2 a
   minute, 15 a day. Leaving with changes asks.
   `notifications` is sent whole (as loaded, with the changes), because the
   docs do not say whether a partial map is merged.
6. **Jukebox.** Feed menu → Jukebox: `GET /v1/posts?audio=1`, or `genre=`.
   Rows show artist – title and the genre. An entry with a song has Show song
   link (text and QR code). More in this genre filters the list; All genres
   goes back. The device plays nothing.
7. **Pin.** Pin to profile / Unpin on your own Feed entries
   (`PATCH /v1/users/me` `pinnedPostId`, null to unpin; the profile limiter).
   A profile with a pinned entry has a Pinned row that opens it.
8. **Account notices.** `rate_limit_warning`, `system_ban`,
   `system_ban_lifted`, `gift_received` and granted/removed for supporter,
   moderator, edit access, API access and image permission. Opening one shows
   its text and marks it read. They show with either Unread filter. The API
   takes at most 30 types in one filter and this makes 30.

## Non-goals

Playing music, publishing programs, posting images, following or muting
topics, a list of genres, and the hacker, attachment-permission and
moderator-permission notices (over the 30-type limit).

## Rules

Every write comes from a key press and is never retried. No test or agent
calls the live API.

## Approaches

- **An editor for several lines (picked).** The same on every board, with no
  key map to change.
- Shift+Enter in the input line. Quicker, but every key map needs it, touch
  boards have no such key, and ten lines do not fit a one-row field.
