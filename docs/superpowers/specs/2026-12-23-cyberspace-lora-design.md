# Cyberspace over LoRa: gateway firmware and Monster LoRa source

Status: approved approach (push plus catch-up request), 2026-12-23. Personal experiment.

## 1. Intent

A personal radio link for cyberspace.online's cIRC rooms. A **gateway**
(Heltec WiFi LoRa 32 V4 on the TFT expansion kit) signs in with the owner's
own Cyberspace account, follows the rooms the owner picks, and broadcasts
each new message, encrypted, over LoRa. **Monster for Cyberspace on the
LilyGO T-Deck Plus** gets a setting, *Chat source: Internet or LoRa*. In
LoRa mode it takes its rooms only from that gateway, so it can follow cIRC
with no internet of its own.

Why: the owner wants to read cIRC where the T-Deck has no Wi-Fi, from a
gateway that does. It is an experiment and may stay one.

The long-term goal is full Cyberspace API coverage over LoRa. This first
version covers **cIRC channel messages only, read-only**: live messages are
pushed, and opening a room asks the gateway for the last few it holds.

## 2. Goals, non-goals, anti-goals

Goals
- Gateway: Wi-Fi, Cyberspace sign-in, follow chosen rooms in real time,
  broadcast new messages, rooms list and status over LoRa.
- A catch-up on opening a room: the T-Deck asks for the last N messages
  (configurable), the gateway answers from what it already holds.
- Gateway web config in camillia-chat-server's style.
- Monster T-Deck Plus: a runtime setting picking exactly one source,
  Internet or LoRa; in LoRa mode, rooms and messages come only from the
  gateway, through the existing rooms and chat screens.
- A versioned wire format that later message types (requests, sends,
  C-Mail, Feed) can extend without breaking v1 receivers.

Non-goals (v1)
- Sending from the T-Deck, scrollback beyond the catch-up, presence, mark
  read, deletes or flags over LoRa. C-Mail, Feed, Guilds, People, Notes,
  Programs and Search over LoRa.
- Other Monster boards. The T-Deck Plus only.
- Gateway OTA updates, a gateway mesh, repeaters, multiple gateways.
- A git repository for the gateway (the owner hasn't decided it is more
  than an experiment). Do not `git init` it.

Anti-goals (failure even if it works)
- **Anything a stranger can read.** Every packet is encrypted with a key
  only the owner's devices hold. A clear-text broadcast of cIRC would be
  redistribution under the API terms.
- **Anything automated that writes to Cyberspace.** The gateway makes no
  writes at all in v1: no posts, presence, read marks or retries.
- **Radio requests turning into API calls.** A catch-up is answered from the
  gateway's own buffer, never by calling the API on a radio request's
  behalf.
- Calling the live API from tests, scripts or an AI agent session (the API
  terms ban LLM-driven agents). Tests use fixtures; a human runs live checks.
- Traffic on Meshtastic's US LongFast (906.875 MHz) or MeshCore's
  US/Canada preset (910.525 MHz).
- Breaking Monster's Internet mode, or any other board's build.

## 3. Constraints

- API terms (`https://api.cyberspace.online/docs.md`, "Terms"): a personal
  client a real user drives is fine; bots, scraping and redistribution are
  not. Reading the docs is allowed; calling the API from an agent is not.
- cIRC reading: `GET /v1/circ` lists rooms; new messages come from the RTDB
  SSE stream `chat_messages/<room>.json?auth=<idToken>&orderBy="timestamp"&limitToLast=N`
  (N ≤ 1000), one stream per room, reopened after `POST /v1/auth/refresh`
  when the idToken expires (~1 h). Deletes arrive as a `patch` with
  `{content:"[DELETED]", deleted:true}`. Message `content` may be empty
  (an attachment is the whole message), up to 10 lines and 2048 chars.
- Monster's hard rules (monster-cyberspace `AGENTS.md`) apply to the
  Monster branch, including: board-agnostic logic in `lib/core`, hardware
  only through `src/hal/board.h`, no captive portal, never log passwords or
  tokens, SPDX headers, `git commit -s`, exact dependency versions.
- ESP32 builds run on the external SSD (both projects already live there).
- Never flash a device unless the owner says to in that request.
- LoRa payload ≤ 255 bytes per packet.

## 4. Approaches considered

1. **Push broadcast (chosen).** The gateway transmits each new message as it
   arrives, plus a periodic beacon with the rooms list and status. The
   T-Deck only listens. Least airtime and code; read-only.
2. **Request and response.** The T-Deck asks (rooms, last N, send) and the
   gateway answers. The road to full API coverage, but much more code on
   both sides and every screen waits on a slow radio round trip.
3. **Push plus one catch-up request** on opening a room. Fills gaps after the
   T-Deck was off, but needs two-way radio code in both firmwares now.

The owner picked 3, with a configurable catch-up amount: it fills the gap
after the T-Deck was off without the cost of a full request protocol. The
version byte and type field leave room for 2 later.

## 5. Radio

Licence-free 902–928 MHz ISM band (encryption allowed).

| Setting | Default | Notes |
|---|---|---|
| Frequency | 925.000 MHz | Clear of 906.875 (Meshtastic LongFast) and 910.525 (MeshCore US/CA) |
| Bandwidth | 125 kHz | |
| Spreading factor | 9 | ~0.4 s for a full 255-byte packet |
| Coding rate | 4/5 | |
| Sync word | 0x1A | Neither Meshtastic's 0x2B nor MeshCore's 0x12; not configurable |
| Preamble | 16 symbols | |
| TX power | gateway 10 dBm, T-Deck 20 dBm | The SX1262's own output, web config 2–22 dBm. The V4's front-end amplifier adds gain on top, so its default is lower; its page says so (builder's call, reviewed) |

Frequency, bandwidth, SF and CR are editable in both web configs and must
match. The web pages warn if the frequency is within 500 kHz of 906.875 or
910.525 MHz.

## 6. Wire format v1

All integers little-endian.

```
offset size  field
0      1     magic 0xC5
1      1     version (1)
2      1     type
3      4     sender id (random, made on first boot, kept in NVS; the
             gateway's and each T-Deck's)
7      4     counter (per sender, +1 per packet, persisted every 64 and
             jumped by 64 at boot so it never repeats)
11     n     ciphertext
11+n   8     tag
```

Encryption: AES-256-GCM, 32-byte shared key, 12-byte nonce = sender id ‖
counter ‖ 4 zero bytes, AAD = the 11 header bytes, tag truncated to 8
bytes. Receivers drop a packet whose magic or version is unknown, whose tag
fails, whose sender id is their own, or whose (sender id, counter) they have
already accepted (the last 64 counters per sender id are remembered;
anything older than the newest minus 64 is dropped).

Types (plaintext layouts; `str8` = 1-byte length + UTF-8 bytes):

**0x01 MSG**, a chunk of one cIRC message.
```
str8   room slug
str8   message id
str8   username
u64    timestamp (ms epoch)
u8     flags   bit0 isChatAdmin, bit1 deleted, bit2 has attachment,
               bit3 catch-up (an answer to a request: no alert, no beep)
u8     chunk index (0-based) << 4 | chunk count (1-15)
rest   content bytes for this chunk
```
Content is split on UTF-8 boundaries so each packet fits 255 bytes. A
message with an attachment and empty content is sent as one chunk with no
content and bit2 set; the T-Deck shows it as `[attachment]`. Content past 15
chunks is cut and ends in `…`.

**0x02 DELETE**: `str8 room slug, str8 message id`. Sent when the stream
patches a message to deleted.

**0x03 BEACON**, every 5 min, and at once when the rooms or the
Cyberspace connection change.
```
u8     cyberspace state  0 offline, 1 reconnecting, 2 live
u64    gateway clock (ms epoch, 0 if unset)
str8   signed-in username ("" when signed out)
u8     room count, then per room: str8 slug, str8 name, u64 lastMessageAt
```
Rooms that don't fit in one packet are dropped from the beacon, last
first, and the gateway web config says so.

**0x80 CATCHUP**, T-Deck → gateway, sent when a room is opened.
```
str8   room slug
u8     count (1-50)
u64    after (ms epoch: only messages newer than this; 0 for any)
```
The gateway answers with up to `min(count, its own cap)` of that room's
newest messages newer than `after`, oldest first, as MSG packets with bit3
set, after any live packets already queued. It answers one CATCHUP per room
per 30 s and ignores the rest; a room it doesn't follow gets no answer.

Types 0x04–0x7F are reserved for future pushes, 0x81–0xFF for further
requests and responses (approach 2). Receivers ignore types they don't
know.

The codec (frame, encrypt and decrypt, chunk, reassemble, dedup, beacon) is
portable C++ with host tests, kept identical in both projects:
`lib/core/src/lora/cslora.{h,cpp}` in Monster and the same files in the
gateway's `lib/core/src/lora/`. Shared test vectors (a known key, header,
plaintext and expected bytes) are in both test suites.

## 7. Gateway firmware (`monster-cyberspace-lora`)

Location: `/Volumes/T7Shield/Projects/monster/monster-cyberspace-lora`. PlatformIO,
one env `heltec-v4-expansion`, the same pioarduino platform and Arduino core
as Monster (Arduino 3.3 / IDF 5.5), so Monster's net code builds unchanged.

Reused code, copied (not linked) from monster-cyberspace with a header
comment naming the source commit: `lib/core/src/cs/*` (api_parse,
message_json, rtdb, token), `lib/core/src/net/sse_parser`,
`lib/core/src/util/*`, `src/net/*` (https_client, sse_client, tls_alloc,
wifi_mgr) and the sign-in parts of `src/cs/cs_api`. Board pins and init
(VEXT on GPIO36 driven LOW first thing, FEM pins, TFT, touch) come from
camillia-chat-server's `src/board_v4_exp.h` and `src/board_init_v4_exp.cpp`.
Radio: RadioLib SX1262 driven directly (no Meshtastic stack).

Behaviour
- Boot: VEXT low, display, radio, Wi-Fi. With no Wi-Fi saved, or the saved
  network down for 30 s, the open AP `monster-lora-<last 4 hex of gateway
  id>` comes up at 192.168.4.1. No captive portal, no DNS hijack. Once the
  home network is joined, the AP goes off and the page is on the home IP
  (camillia-chat-server's behaviour).
- Sign-in: web config takes email and password once, signs in, stores only
  the refresh token (NVS), and zeroes the password. Refresh on expiry.
  Sign out clears the token.
- Rooms: after sign-in, web config lists `GET /v1/circ` with checkboxes.
  None are followed until the owner picks some. At most 8 rooms.
- Catch-up buffer: the newest *catch-up cap* messages per followed room, in
  PSRAM, kept current from the stream (adds, deletes). Cap: web config,
  default 20, range 0–50; 0 turns catch-up answers off.
- Streams: one RTDB stream per followed room with `limitToLast` = the
  catch-up cap (at least 1). On the first `put` of a stream, nothing is
  broadcast; it fills the catch-up buffer and the newest timestamp per room
  is remembered (RAM). Afterwards every message newer than that is
  broadcast once, in order; a reconnect resumes with
  `startAfter=<newest sent timestamp>` so nothing is resent or skipped
  while the token is still good. Deletes are sent as DELETE.
- Memory: mbedTLS allocates from PSRAM (Monster's `tls_alloc`), so up to 8
  streams fit the V4's 2 MB PSRAM; streams open one at a time, each after
  the previous one's first `put` (builder's call, reviewed). Board memory
  type `qio_qspi`.
- Transmit queue: FIFO in PSRAM, up to 64 packets, live packets ahead of
  catch-up answers; when full the oldest whole catch-up message (then the
  oldest live one) is dropped and counted. One packet at a time, a 250 ms
  gap between packets. Between sends the radio listens for CATCHUP.
- No presence, no read marks, no writes to Cyberspace of any kind.
- Screen (320×240, LovyanGFX, no LVGL): header with Wi-Fi state, IP and
  Cyberspace state; followed rooms; the last 8 broadcast lines
  `#room user: text`; packets sent, dropped and airtime over the last hour.
  A tap toggles the backlight.
- Serial log: state changes and one line per sent packet (type, room, size).
  Never passwords or tokens.

Web config (camillia-chat-server's look: its CSS variables, sticky header
with logo and IP, tabs, cards with icon titles, the bottom save bar, light
and dark from `prefers-color-scheme`). Title "Monster LoRa Gateway".
- **Settings tab:** Wi-Fi (scan, add, forget), Cyberspace (sign in or out;
  shows the username), Rooms (checkboxes, from the account's room list),
  Radio (frequency, BW, SF, CR, TX power; the shared key in base64 with
  Show, Copy and Generate New), Catch-up (the cap, 0–50), Security (page
  password, AP password).
- **Status tab:** Cyberspace state, each room's stream state and last
  message time, packets sent and dropped, catch-ups asked and answered
  (with the asking sender id and room), airtime last hour, the last 50
  broadcast lines, uptime, heap and PSRAM.
- **Backup tab:** export and import every setting as YAML (includes the key,
  Wi-Fi passwords and refresh token; the page says so). Import replaces
  everything and restarts.
- Changing radio settings or the key restarts the radio; the page says the
  T-Deck must match.

Tests: host tests (`pio test -e native`) for the codec, chunking on UTF-8
boundaries, dedup, the beacon size limit, the stream-to-broadcast rule
(first put sends nothing; later messages in order; startAfter resume), the
catch-up buffer and answer (cap, `after`, oldest first, 30 s per room
limit, queue order), driven from JSON fixtures. Build `pio run -e heltec-v4-expansion`.

Files to add beside the code: `AGENTS.md` (these hard rules, commands,
layout), `README.md` (what it is, setup, the T-Deck side).

## 8. Monster T-Deck Plus (branch `lora-source`)

Setting: `chatSource` in `rc::Settings`, `internet` (default) or `lora`,
saved in NVS with its own saver, included in the backup YAML. Changed from
device Settings or web config; changing it asks to restart and restarts.
Radio settings (frequency, BW, SF, CR, TX power), the 32-byte key and the
**catch-up amount** (messages asked for on opening a room, default 10,
range 0–50, 0 = don't ask) live beside it, in web config only (a **LoRa**
card; key pasted as base64, shown masked). The setting can ask for more
than the gateway's cap; the gateway sends what it has up to its cap.

Build: the T-Deck env gets RadioLib (exact version) and
`-DRC_HAS_LORA=1`; other envs are unchanged and build without it.
`board.h` gains `bool hasLora()` and a small radio API (begin with
parameters, receive callback or poll, standby), implemented in
`src/hal/tdeck/lora_tdeck.cpp` with camillia-mt's T-Deck pins (CS 9,
DIO1 45, RST 17, BUSY 13, TCXO 1.6 V) on the shared SPI bus; other boards
return false. Settings shows *Chat source* only when `hasLora()`.

Runtime: `chatSource()` picks the implementation at start from the setting.
- **Internet:** today's `NetChatSource`, unchanged.
- **LoRa:** a new `LoraChatSource` in `src/chat/lora_chat_source.cpp`
  (codec in `lib/core/src/lora`). The net worker still owns Wi-Fi (web
  config, OTA, SNTP, Wi-Fi commands are forwarded to it) but does not sign
  in to Cyberspace or open any Cyberspace connection.
  - Received MSG chunks are reassembled (incomplete messages dropped after
    60 s) and added to a per-room buffer (RAM, 200 per room); the open
    room's messages go into `lockedChat()` and post `RoomChanged`, as the
    fake source does. DELETE marks the message deleted.
  - Opening a room (a key press) sends one CATCHUP for it with the
    catch-up amount and `after` = the newest message held for that room
    (0 if none), except the first ask per room since boot, which uses 0 so
    messages missed while the device was off fill in. At most one a room
    every 30 s. No automatic retry; reopening the room asks again.
    Catch-up messages merge by id (no duplicates), sort by timestamp, and
    never alert or beep.
  - BEACON fills the rooms list (`RoomsUpdated`), sets `self` to the
    gateway's username (so @mentions alert as usual), sets the clock if
    SNTP hasn't, and sets the connection marker: live when a beacon with
    Cyberspace live was heard in the last 12 min, reconnecting when the
    gateway reports not live, offline when nothing was heard for 12 min.
  - Commands: OpenRoom, CloseRoom, MarkRead (local unread marks only) and
    RefreshRooms work locally. Send, Delete, Flag, LoadOlder and presence
    are refused with the banner "Read-only over LoRa". Every other
    Cyberspace command (C-Mail, Feed, Guilds, People, Notes, Programs,
    Search, Login) is refused with "Not available over LoRa".
  - Home shows only Rooms and Settings in LoRa mode; the chat input shows
    "Read-only over LoRa" instead of accepting text.
  - Nothing received is stored in flash.
- Signing in stays possible only in Internet mode; the saved refresh token
  is kept while in LoRa mode so switching back needs no new sign-in.

Tests: `pio test -e native` for the codec (same vectors as the gateway),
reassembly timeout, dedup, beacon → rooms and connection state, the
CATCHUP request built on OpenRoom (amount, `after`, none when 0), catch-up
merge without alerts, and the command refusal table. `pio run -e tdeck` builds; `scripts/build-upload-monitor.sh -B`
still builds every env. Docs: add the spec and plan links to `AGENTS.md`,
the setting to `docs/USE.md`, and LoRa live checks to `docs/TESTING.md`.

Monster's `AGENTS.md` hard rule "Long-term idea, not to be built yet: a
LoRa gateway…" and spec §12 are rewritten on this branch to describe this
work: an owner-approved personal experiment, encrypted to the owner's
devices, read-only, no automated writes (the owner: "This is a personal
project/experiment").

Commits on `lora-source`, signed off. Never pushed until the owner says so.

## 9. Left to the builder

- Module split, task priorities and stack sizes, queue types.
- Exact screen layout of the gateway status display, within §7.
- How the Settings and Home screens hide items in LoRa mode, within the
  existing LVGL UI patterns.
- Whether the gateway's copied net code needs small adaptations (keep them
  minimal and note them at the top of each copied file).
