# LoRa Chat Source (T-Deck Plus) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Monster on the T-Deck Plus takes cIRC rooms either from the Internet (today) or, by a setting, only from the owner's LoRa gateway, with a catch-up request when a room opens.

**Architecture:** A portable codec (`lib/core/src/lora/`) frames, encrypts (AES-256-GCM, vendored rweather/Crypto subset), chunks and checks packets; a portable `LoraFeed` turns decoded packets into rooms and messages. On the device a `LoraChatSource` (picked at start from `Settings::chatSource`) runs the radio through a new `board::lora*` API and feeds `lockedChat()` like the fake source does; the net worker keeps Wi-Fi but makes no Cyberspace connection.

**Tech Stack:** C++17, PlatformIO (pioarduino 55.03.312), Arduino 3.3, LVGL 9.5, RadioLib 7.8.1, Unity host tests.

**Spec:** `docs/superpowers/specs/2026-12-23-cyberspace-lora-design.md`

## Global Constraints

- Wire format v1 exactly as spec §6: magic `0xC5`, version `1`, header 11 bytes, tag 8 bytes, max packet 255 bytes, so max plaintext 236 bytes.
- AES-256-GCM, nonce = sender id (LE) ‖ counter (LE) ‖ 4 zero bytes, AAD = the 11 header bytes.
- Radio defaults: 925.000 MHz, 125 kHz, SF 9, CR 4/5, sync word `0x1A`, preamble 16, T-Deck TX 20 dBm.
- Warn when the frequency is within 0.5 MHz of 906.875 or 910.525 MHz.
- Catch-up amount: default 10, range 0–50, 0 = don't ask.
- LoRa mode is read-only: banners exactly `Read-only over LoRa` and `Not available over LoRa`.
- Only the T-Deck env gets RadioLib and `-DRC_HAS_LORA=1`; every other env builds as before.
- Monster AGENTS.md rules: SPDX header on new files, `git commit -s`, exact dependency versions, hardware only through `src/hal/board.h`, never log keys, passwords or tokens.
- Never flash; build only. Never push.

## Review Focus

1. A packet from a stranger's radio on 925 MHz (wrong key, garbage, short) is dropped silently and never crashes: Task 1 test `test_open_rejects_garbage`.
2. A message whose content is 2048 chars of multi-byte UTF-8 (emoji) is split without cutting a code point and reassembles byte-exact: Task 1 `test_chunk_utf8_boundaries`.
3. The same message heard twice (live, then in a catch-up) shows once: Task 3 `test_catchup_merges_without_duplicates`.
4. Switching to LoRa with no key set: the source stays offline with the banner `Set the LoRa key in web config`, no radio TX: Task 5 step.
5. The gateway goes silent: the connection marker drops to offline 12 min after the last beacon: Task 3 `test_conn_state_ages_out`.

---

### Task 1: Packet codec, crypto and shared test vectors

**Files:**
- Create: `lib/core/src/lora/cslora.h`, `lib/core/src/lora/cslora.cpp`
- Create: `lib/core/src/lora/crypto/` — rweather/Crypto 0.4.0 files `Crypto.{h,cpp} BlockCipher.{h,cpp} Cipher.{h,cpp} AuthenticatedCipher.{h,cpp} AES.h AESCommon.cpp AES256.cpp GCM.{h,cpp} GHASH.{h,cpp} GF128.{h,cpp} utility/{EndianUtil.h,RotateUtil.h,ProgMemUtil.h}` plus `LICENSE` (MIT, the copyright header text). Patch `AES.h` so `CRYPTO_AES_DEFAULT` is always set and `CRYPTO_AES_ESP32` never is (comment the patch).
- Create: `tools/gen_cslora_vectors.py` (uses Python `cryptography`'s `AESGCM`), writes `test/test_cslora/vectors.h`
- Test: `test/test_cslora/test_main.cpp`

**Interfaces — Produces** (namespace `rc::lora`):
```cpp
constexpr uint8_t kMagic = 0xC5, kVersion = 1;
constexpr size_t kHeaderLen = 11, kTagLen = 8, kMaxPacket = 255, kMaxPlain = 236;
enum class PktType : uint8_t { Msg = 0x01, Delete = 0x02, Beacon = 0x03, Catchup = 0x80 };
enum MsgFlag : uint8_t { kAdmin = 1, kDeleted = 2, kAttachment = 4, kCatchup = 8, kAction = 16 };
using Key = std::array<uint8_t, 32>;
struct Header { uint8_t type; uint32_t sender; uint32_t counter; };
bool seal(const Key&, const Header&, const uint8_t* plain, size_t n, std::vector<uint8_t>& out);
bool open(const Key&, const uint8_t* pkt, size_t n, Header& h, std::vector<uint8_t>& plain);
struct MsgChunk { std::string room, id, user, content; int64_t ts = 0; uint8_t flags = 0, index = 0, count = 1; };
// Plaintexts for one message, each <= kMaxPlain; >15 chunks: cut, last ends in "…" (E2 80 A6).
std::vector<std::vector<uint8_t>> encodeMsg(const std::string& room, const std::string& id,
    const std::string& user, int64_t ts, uint8_t flags, const std::string& content);
bool decodeMsg(const uint8_t*, size_t, MsgChunk&);
std::vector<uint8_t> encodeDelete(const std::string& room, const std::string& id);
bool decodeDelete(const uint8_t*, size_t, std::string& room, std::string& id);
struct BeaconRoom { std::string slug, name; int64_t lastMessageAt = 0; };
struct Beacon { uint8_t csState = 0; int64_t clockMs = 0; std::string user; std::vector<BeaconRoom> rooms; };
// Drops rooms from the end until it fits kMaxPlain; *dropped = how many.
std::vector<uint8_t> encodeBeacon(const Beacon&, size_t* dropped = nullptr);
bool decodeBeacon(const uint8_t*, size_t, Beacon&);
struct Catchup { std::string room; uint8_t count = 0; int64_t after = 0; };
std::vector<uint8_t> encodeCatchup(const Catchup&);
bool decodeCatchup(const uint8_t*, size_t, Catchup&);   // false if count is 0 or > 50
class ReplayGuard { public: bool accept(uint32_t sender, uint32_t counter); };  // 64-wide window per sender, 8 senders (least recent evicted)
class Reassembler { public:
  // true when chunk completes a message (out = whole message, content joined, index 0, count 1)
  bool add(const MsgChunk&, int64_t monoMs, MsgChunk& out);
  void expire(int64_t monoMs);  // drops partials older than 60 000 ms
};
```
`str8` strings longer than 255 bytes are cut on a UTF-8 boundary. All integers little-endian.

- [ ] **Step 1: Write the vector generator and the failing tests.** `gen_cslora_vectors.py` emits, for key = bytes 0..31, sender `0x11223344`, counter `7`: one MSG (room `general`, id `m1`, user `rain`, ts `1782900000000`, flags `0`, content `hello`), one BEACON (state 2, clock `1782900000000`, user `oumike`, rooms `general`/`General`), one CATCHUP (`general`, 10, `0`), each as the full expected packet bytes. Tests in `test/test_cslora/test_main.cpp`:
  - `test_seal_matches_vectors`: `seal` of each vector's plaintext equals the vector bytes.
  - `test_open_roundtrip`: `open` of each vector gives back header and plaintext.
  - `test_open_rejects_garbage`: wrong key, one flipped byte in the header, ciphertext or tag, length < 19, magic `0xC4`, version `2` → all false.
  - `test_chunk_utf8_boundaries`: content = 600 × "😀" (2400 bytes); every chunk ≤ 236, each chunk's content is valid UTF-8, reassembled == original cut at 15 chunks ending in "…" only if it overflowed (assert it did not for 2400 bytes).
  - `test_chunk_cap_15`: 5000 ASCII bytes → exactly 15 chunks, joined content ends with "…".
  - `test_beacon_drops_rooms_to_fit`: 40 rooms with 20-char slugs and names → encoded ≤ 236, `dropped` > 0, decode gives the first rooms in order.
  - `test_catchup_bounds`: decode of count 0 and 51 → false; 50 → true.
  - `test_replay_guard`: (s,5) true, (s,5) false, (s,4) true, (s,70) true, (s,5) false (outside window), other sender (t,5) true.
  - `test_reassembler_timeout`: chunk 0/2 at t=0, `expire(60001)`, chunk 1/2 → no completion.

- [ ] **Step 2: Run** `pio test -e native -f test_cslora` — expected: FAIL to compile (`lora/cslora.h` not found).

- [ ] **Step 3: Vendor the crypto files, implement `cslora.cpp`.** `seal`/`open` use `GCM<AES256>` with `setKey`, `setIV(nonce,12)`, `addAuthData(header,11)`, `encrypt`/`decrypt`, `computeTag(tag,8)`/`checkTag(tag,8)`.

- [ ] **Step 4: Run** `python3 tools/gen_cslora_vectors.py && pio test -e native -f test_cslora` — expected: all PASS. Then `pio test -e native` — no other suite broken.

- [ ] **Step 5: Commit** `git add lib/core/src/lora tools/gen_cslora_vectors.py test/test_cslora && git commit -s -m "Add the LoRa packet codec"`

### Task 2: Settings, validation and backup

**Files:**
- Modify: `lib/core/src/config/settings_model.h`, `lib/core/src/config/backup_yaml.cpp`, `src/store/settings.h`, `src/store/settings.cpp`
- Create: `lib/core/src/lora/lora_config.h`, `lib/core/src/lora/lora_config.cpp`
- Test: `test/test_backup_yaml/` (extend), `test/test_lora_config/test_main.cpp`

**Interfaces — Produces:**
```cpp
// settings_model.h
enum class ChatSourceKind : uint8_t { Internet = 0, Lora = 1 };
struct LoraSettings { float mhz = 925.0f, bwKhz = 125.0f; uint8_t sf = 9, cr = 5; int8_t txDbm = 20;
                      std::string keyB64; uint8_t catchup = 10; };
// in Settings: ChatSourceKind chatSource = ChatSourceKind::Internet; LoraSettings lora;
// lora_config.h (rc::lora)
bool keyFromB64(const std::string& b64, Key& out);   // exactly 32 bytes
bool nearBusyPreset(float mhz);                      // within 0.5 MHz of 906.875 or 910.525
bool validRadio(const LoraSettings&, std::string& err); // 902–928 MHz; bw ∈ {62.5,125,250,500}; sf 7–12; cr 5–8; tx 2–22; catchup 0–50
// settings.h
void saveChatSource(rc::ChatSourceKind);
void saveLora(const rc::LoraSettings&);
```
YAML keys: `chat_source: internet|lora`, `lora: {mhz, bw_khz, sf, cr, tx_dbm, key, catchup}`. NVS keys in `rcfg`: `chatsrc`, `lmhz`, `lbw`, `lsf`, `lcr`, `ltx`, `lkey`, `lcatch`.

- [ ] **Step 1: Failing tests.** `test_lora_config`: `keyFromB64` true for a 44-char base64 of 32 bytes, false for 31/33 bytes and bad characters; `nearBusyPreset(906.5)` and `(910.9)` true, `(925.0)` and `(906.3)` false; `validRadio` rejects 930 MHz, bw 100, sf 6, catchup 51. `test_backup_yaml`: round-trip with `chatSource = Lora` and every `lora` field non-default survives; YAML without `chat_source` keeps `Internet` and defaults.
- [ ] **Step 2: Run** `pio test -e native -f test_lora_config -f test_backup_yaml` — FAIL.
- [ ] **Step 3: Implement** the model fields, `lora_config.cpp`, the YAML read/write, the NVS savers and `load` (fields also written by `saveAll`).
- [ ] **Step 4: Run** the same command — PASS; then `pio test -e native` — PASS.
- [ ] **Step 5: Commit** `git commit -s -m "Add the chat source and LoRa settings"` (add the files by path).

### Task 3: LoraFeed (portable receive state)

**Files:**
- Create: `lib/core/src/lora/lora_feed.h`, `lib/core/src/lora/lora_feed.cpp`
- Modify: `lib/core/src/feature_flags.h` (add `Features loraFeatures();`)
- Test: `test/test_lora_feed/test_main.cpp`, `test/test_home_items/` (extend)

**Interfaces:**
- Consumes: Task 1 `MsgChunk`, `Beacon`, `Catchup`; `rc::ChatStore`, `rc::CircMessage`, `rc::RoomInfo` (`cs/api_parse.h`), `rc::mentionsUser` (`chat/mention.h`).
- Produces (`rc::lora`):
```cpp
struct FeedChange { bool rooms = false, conn = false, self = false; std::string room; // room whose messages changed, "" none
                    bool mention = false; std::string mentionText; int64_t mentionAt = 0; };
class LoraFeed { public:
  explicit LoraFeed(size_t perRoomCap = 200);
  FeedChange onMsg(const MsgChunk& whole, int64_t monoMs);   // kCatchup flag: never a mention
  FeedChange onDelete(const std::string& room, const std::string& id);
  FeedChange onBeacon(const Beacon&, int64_t monoMs);
  int connState(int64_t monoMs) const;   // 2 live: beacon with csState 2 within 720 000 ms; 1: newest beacon csState != 2 within it; 0 otherwise
  const ChatStore* room(const std::string& slug) const;
  const std::vector<RoomInfo>& rooms() const;   // from the newest beacon, in its order
  const std::string& self() const;
  Catchup catchupFor(const std::string& slug, uint8_t amount) const;  // after = newest ts held, 0 if none
  int64_t lastBeaconClockMs() const;
};
```
A message maps to `CircMessage{id, userId = "", username = user, content, timestamp = ts, isChatAdmin, isAction, deleted}`; `kAttachment` with empty content → content `[attachment]`. Mention text format matches the net worker's: `@user in #room: content`.

- [ ] **Step 1: Failing tests:** `test_msg_adds_to_room`; `test_catchup_merges_without_duplicates` (same id live then catch-up → size 1); `test_catchup_never_mentions` (self `oumike` from a beacon, content `hi @oumike` with `kCatchup` → `mention == false`, without the flag → true and `mentionText == "@rain in #general: hi @oumike"`); `test_delete_marks_deleted`; `test_beacon_sets_rooms_self`; `test_conn_state_ages_out` (beacon state 2 at t=0 → 2 at 719 999, 0 at 720 001; state 1 → 1); `test_catchup_for` (empty room → after 0; after a msg ts T → after T, count = amount); `test_room_cap` (201 messages → 200). In `test_home_items`: `homeItems(loraFeatures())` == `{Messages, Rooms, Settings}`.
- [ ] **Step 2: Run** `pio test -e native -f test_lora_feed -f test_home_items` — FAIL.
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run** — PASS; `pio test -e native` — PASS.
- [ ] **Step 5: Commit** `git commit -s -m "Add the LoRa feed state"`.

### Task 4: T-Deck radio HAL

**Files:**
- Modify: `src/hal/board.h`, `src/hal/board_defaults.cpp`, `src/hal/tdeck/pins_tdeck.h`, `platformio.ini` (`[env:tdeck]` only)
- Create: `src/hal/tdeck/lora_tdeck.cpp`

**Interfaces — Produces** (`board::`):
```cpp
struct LoraParams { float mhz, bwKhz; uint8_t sf, cr; int8_t txDbm; uint8_t syncWord = 0x1A; uint16_t preamble = 16; };
bool hasLora();                                   // weak default false
bool loraBegin(const LoraParams&);                // weak default false; leaves the radio receiving
bool loraSend(const uint8_t* data, size_t n);     // blocking TX, then back to receive
size_t loraReceive(uint8_t* buf, size_t cap, int16_t* rssi);  // 0 when nothing waiting; non-blocking
```
Pins (camillia-mt `src/hal/hw_tdeck.h`): `LORA_DIO1 = 45, LORA_RST = 17, LORA_BUSY = 13`, TCXO `1.6f`. RadioLib `SX1262` on `new Module(LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY, SPI)`; the shared `SPI` from `board_tdeck.cpp`'s `begin()`; DIO1 ISR sets a flag only. `platformio.ini` `[env:tdeck]`: add `jgromes/RadioLib@7.8.1` and `-DRC_HAS_LORA=1`. Whole file under `#if defined(BOARD_TDECK)`.

- [ ] **Step 1: Implement** the declarations, weak defaults and `lora_tdeck.cpp`; `loraBegin` logs `[lora] ok 925.000 MHz SF9 BW125` or `[lora] init failed <code>`.
- [ ] **Step 2: Build** `pio run -e tdeck` — SUCCESS; `pio run -e m9` — SUCCESS (no RadioLib).
- [ ] **Step 3: Commit** `git commit -s -m "Add the T-Deck LoRa radio"`.

### Task 5: LoraChatSource and runtime source selection

**Files:**
- Create: `src/chat/lora_chat_source.h`, `src/chat/lora_chat_source.cpp` (whole file under `#if RC_HAS_LORA && !RC_FAKE_API`)
- Modify: `src/chat/chat_source.h`, `src/chat/net_chat_source.cpp`, `src/app/net_worker.h`, `src/app/net_worker.cpp`, `src/screens/home.cpp`, `src/screens/room.cpp`

**Interfaces:**
- Consumes: Tasks 1–4.
- Produces: `bool loraMode();` in `chat_source.h` (true after `startChatSource` picked LoRa); `void networker::start(const Settings&, bool cyberspace = true);` — with `false` the worker runs Wi-Fi, SNTP, OTA and Wi-Fi commands only: no token use, no login, no streams, no polls, and never posts `AuthState` or `ConnState`.

Behaviour:
- `startChatSource(s)`: LoRa when `s.chatSource == Lora && board::hasLora()`; then `networker::start(s, false)` and the LoRa task (core 0, 8 KB stack, 20 ms poll). It posts `AuthState{code 1, text = "lora"}` at once and again with the beacon's user when `self` changes, so the router lets the user in.
- No valid key (`keyFromB64` false): no radio start, `ConnState 0`, banner `Set the LoRa key in web config`.
- Sender id: NVS namespace `rclora`, key `id` (random non-zero on first boot); counter key `ctr`, at boot `ctr += 64` saved, then saved again every 64 packets.
- RX loop: `loraReceive` → `open` → `ReplayGuard::accept` (drop own sender id) → by type: Msg → `Reassembler` → `LoraFeed::onMsg`; Delete; Beacon (set the clock from `clockMs` when SNTP has not set it); unknown types ignored. Then copy the open room's `ChatStore` into `lockedChat()` (`roomSlug`, `store`, `rooms`, `self`) and post `RoomChanged` / `RoomsUpdated` / `ConnState` / `MentionAlert` as `FeedChange` says. Reassembler `expire` and `connState` re-checked every second.
- `command()`: `OpenRoom` → set open room, fill the store, and if `catchup > 0` seal and send one `Catchup` from `catchupFor`; `CloseRoom`, `MarkRead`, `MarkRoomsRead`, `RefreshRooms` local; `WifiScan`, `WifiJoin`, `WifiForget`, `SetupAp`, `ScreenOff`, `ScreenOn`, `Activity` → `postCommand`; `Send`, `Delete`, `Flag`, `LoadOlder`, `OpenPresence`, `ClosePresence`, `Typing` → `Banner{"Read-only over LoRa", ok=false}` (Send also `SendDone{ok=false}`); everything else → `Banner{"Not available over LoRa", ok=false}`.
- `home.cpp`: use `loraMode() ? loraFeatures() : kBuiltFeatures`.
- `room.cpp`: in LoRa mode the input row shows `Read-only over LoRa` and takes no text.

- [ ] **Step 1: Implement** the above.
- [ ] **Step 2: Build** `pio run -e tdeck` and `pio run -e m9` — SUCCESS. `pio test -e native` — PASS.
- [ ] **Step 3: Demo-build check** `PLATFORMIO_BUILD_DIR=.pio/demo PLATFORMIO_BUILD_FLAGS=-DRC_FAKE_API=1 pio run -e tdeck` — SUCCESS (fake source untouched).
- [ ] **Step 4: Commit** `git commit -s -m "Add the LoRa chat source"`.

### Task 6: Settings row, web config card and docs

**Files:**
- Modify: `src/screens/settings.cpp`, `src/web/page.h`, `src/web/web_server.cpp`, `AGENTS.md`, `docs/superpowers/specs/2026-10-25-cyberspace-m9-circ-design.md` (§12), `docs/USE.md`, `docs/TESTING.md`
- Create: `docs/superpowers/specs/2026-12-23-cyberspace-lora-design.md` (copy of the gateway project's spec; this branch's copy is canonical)

Behaviour:
- Settings (only when `board::hasLora()`): row `Chat source` with choices `Internet` / `LoRa`; picking the other one asks `Restart to switch?`, saves with `saveChatSource`, restarts.
- Web config (only when `board::hasLora()`): card **LoRa** with Chat source select, frequency, bandwidth, SF, CR, TX power, key (masked, paste base64), catch-up amount; a warning line when `nearBusyPreset`; save validates with `validRadio` and `keyFromB64` (an empty key field keeps the saved key), saves with `saveLora`/`saveChatSource`, restarts when anything changed. The key is never sent back to the page; the field shows `•••• set` or `not set`.
- AGENTS.md: replace the "Long-term idea, not to be built yet" rule with: the LoRa source is an owner-approved personal experiment (branch `lora-source`), encrypted to the owner's devices, read-only, no automated writes; link the spec and this plan; add the gateway location `/Volumes/T7Shield/Projects/monster/monster-cyberspace-lora`. §12: same change.
- USE.md: a "LoRa source (T-Deck Plus)" section. TESTING.md: live checks — gateway beacon sets rooms; live message appears; opening a room fetches the catch-up; wrong key shows nothing; Internet mode unchanged.

- [ ] **Step 1: Implement.**
- [ ] **Step 2: Verify** `pio test -e native` — PASS; `pio run -e tdeck` — SUCCESS; `scripts/build-upload-monitor.sh -B` — every env builds.
- [ ] **Step 3: Commit** `git commit -s -m "Add LoRa source settings and docs"`.
