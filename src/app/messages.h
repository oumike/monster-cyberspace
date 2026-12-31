#pragma once

#include <cstdint>
#include <string>

namespace rc {

// UI → network. Every write command comes from a key press.
enum class CmdType {
  OpenRoom,        // a = slug
  CloseRoom,
  Send,            // a = slug, b = text
  LoadOlder,
  Delete,          // a = message id
  Flag,            // a = message id, b = reason (may be empty)
  MarkRead,        // a = slug
  OpenPresence,
  ClosePresence,
  RefreshRooms,
  Login,           // a = email, b = password (zeroed after use)
  Logout,
  SetupAp,         // n = 1 on, 0 off
  WifiScan,        // answered by WifiScanned
  WifiJoin,        // a = SSID; n = 1: b = password to save (zeroed after use), 0: the saved one
  WifiForget,      // a = SSID
  ResendVerification,
  ScreenOff,
  ScreenOn,
  Activity,        // n = epoch ms of the latest key press
  // C-Mail. A conversation is open like a room; CloseRoom closes it.
  OpenConversation,      // a = conversation id
  StartConversation,     // a = username
  RefreshConversations,
  Typing,                // a = conversation id, n = 1 typing, 0 stopped
  // Feed.
  OpenFeed,
  CloseFeed,
  FeedMore,
  FeedRefresh,
  OpenEntry,             // a = postId, b = notification id or ""
  MoreReplies,
  PostEntry,             // a = JSON
  PostReply,             // a = JSON
  DeleteEntry,           // a = id
  DeleteReply,           // a = id
  EditEntry,             // a = postId, b = PATCH JSON (entryPatchJson)
  EditReply,             // a = replyId, b = the new body
  FlagEntry,             // a = id, b = reason
  FlagReply,             // a = id, b = reason
  Bookmark,              // a = postId, b = replyId ("" for the entry)
  Unbookmark,            // a = target id (post or reply)
  Watch,                 // a = postId
  Unwatch,               // a = postId
  OpenWatched,           // n = 1 to append the next page
  Attend,                // a = postId (its event)
  Unattend,              // a = postId
  OpenAttendees,         // a = postId; n = 1 to append the next page
  OpenBookmarks,         // n = 1 to append the next page
  OpenTopics,            // every topic, most entries first
  OpenGenres,            // every Jukebox genre, most tracks first
  OpenTopic,             // a = topic name; n = 1 to append the next page
  OpenJukebox,           // entries with a song; a = genre, "" for all; n = 1 to append the next page
  // Guilds.
  OpenGuilds,            // n = 1 to append the next page
  OpenGuild,             // a = slug; loads the guild and its first threads
  GuildThreadsMore,      // a = slug
  CloseGuild,
  OpenMembers,           // a = slug; n = 1 to append the next page
  PostGuildThread,       // a = slug, b = JSON
  JoinGuild,             // a = slug
  LeaveGuild,            // a = slug
  PromoteGuild,          // a = slug
  // People.
  OpenProfile,           // a = username
  Follow,                // a = userId, b = username
  Unfollow,              // a = userId, b = username
  Poke,                  // a = username
  Block,                 // a = username (also Unblock, Mute, Unmute)
  Unblock,
  Mute,
  Unmute,
  OpenUserPosts,         // a = username; n = 1 to append the next page
  OpenFeedTab,           // a Feed tab: n = FeedTab; a = "more" to append the next page
  OpenUserReplies,       // a = username; n = 1 to append the next page
  OpenUserGuilds,        // a = username
  OpenBlocks,            // who I blocked or muted (Settings → Account)
  SaveProfile,           // a = PATCH JSON (profilePatchJson), b = my username
  OpenAccount,           // the account's switches (GET /v1/settings)
  SaveAccount,           // a = PATCH JSON (accountPatchJson)
  PinEntry,              // a = the entry to pin to my profile, "" to unpin; b = my username
  // Notes (RC_FEAT_NOTES).
  OpenNotes,             // n = 1 to append the next page
  OpenNote,              // a = id; n = revision, 0 the latest
  OpenNoteHistory,       // a = id; n = 1 to append the next page
  SaveNote,              // a = id, "" for a new note; b = JSON (noteBodyJson)
  DeleteNote,            // a = id
  CloseNotes,            // Notes left for Home: its state cleared
  // Programs (RC_FEAT_PROGRAMS): the read-only gallery.
  OpenPrograms,          // the first page
  MorePrograms,          // the next page
  OpenProgram,           // a = id; n = release, 0 the current one
  ClosePrograms,         // Programs left for Home: its state cleared
  // Search (RC_FEAT_SEARCH): one request a key press, never retried.
  Search,                // a = the trimmed query: people, entries and replies, 8 of each
  SearchMore,            // a = type ("users", "posts", "replies"); n = 0 its first page, 1 the next
  CloseSearch,           // Search left for Home: its state cleared
  MarkAllRead,           // Unread: every notification and unread C-Mail
  MarkNoticeRead,        // Unread: a = a Feed notice's id (a follower or poke, opened as a profile)
  MarkRoomsRead,         // the rooms list: every unread cIRC room
};

// AuthState (ok=false): send the login again with the 2FA code.
constexpr int kAuthNeedCode = 3;

struct Command {
  CmdType type;
  std::string a, b;
  int64_t n = 0;
};

// Network → UI.
enum class EvtType {
  RoomChanged,      // the store or presence of the open room changed
  RoomsUpdated,
  PresenceUpdated,
  ConnState,        // code: 0 offline, 1 reconnecting, 2 live
  Banner,           // text; ok=false for an error
  MentionAlert,     // text = "@actor in #room: content"
  AuthState,        // code: 0 signed out, 1 signed in, 2 email unverified; text = username or error;
                    // ok=false with kAuthNeedCode: the login needs an authenticator code
  SendDone,         // ok; text = error message when !ok
  OlderLoaded,      // code = messages added
  PrefsChanged,     // from the web page: code = TextSize index; ok = buzzer; text = theme key
  RotationChanged,  // from the web page: code = rotation 0-3 (ui/rotation.h)
  AutoRotateChanged,  // from the web page: flag = follow the accelerometer
  ZoomChanged,      // from the web page: code = zoom 1-3 (ui/window_fit.h)
  ConversationsUpdated,
  ConversationStarted,  // ok: text = conversation id; else text = error
  TypingChanged,
  CmailAlert,           // text = "C-Mail from @name: preview"
  // Feed.
  FeedUpdated,
  EntryUpdated,         // ok=false when the entry is gone or failed to load
  RepliesLoaded,
  SideListUpdated,
  FeedWriteDone,        // a reply's result: ok; text = error message when !ok
  EntryPosted,          // text = postId; !ok: text = error (the entry wasn't posted)
  EntryEdited,          // text = postId; !ok: text = error (nothing changed)
  FeedAlert,            // text = banner; code = 1 to beep
  TopicsUpdated,        // ok=false on a failed load
  GenresUpdated,        // ok=false on a failed load
  AttendeesUpdated,     // the open entry's attendees; ok=false on a failed load
  // Guilds.
  GuildsUpdated,        // ok=false on a failed load
  GuildUpdated,         // ok=false; code = 404 when the guild is gone
  MembersUpdated,       // ok=false on a failed load
  GuildWriteDone,       // join/leave/promote: ok; text = error or the success banner
  // People.
  ProfileUpdated,       // ok=false on a failed load; code = 404 when there's no such user
  PeopleWriteDone,      // follow/unfollow/poke/block/mute: ok; text = error or the success banner
  UserRepliesUpdated,   // ok=false on a failed load
  UserGuildsUpdated,    // ok=false on a failed load
  BlocksUpdated,        // ok=false on a failed load
  ProfileSaved,         // ok; text = error when !ok
  AccountLoaded,        // ok=false on a failed load
  AccountSaved,         // ok; text = error when !ok
  // Notes.
  NotesUpdated,         // ok=false on a failed load
  NoteUpdated,          // ok=false on a failed load
  NoteHistoryUpdated,   // ok=false on a failed load
  NoteSaved,            // ok: text = the note's id; !ok: text = error
  NoteDeleted,          // ok; text = error when !ok
  // Programs.
  ProgramsLoaded,       // ok=false on a failed load
  ProgramLoaded,        // text = "id\nrelease" as asked; ok=false on a failed load
  // Search.
  SearchUpdated,        // text = the type loaded ("all" or a list's); ok=false on a failed load
  // The device's Wi-Fi screen.
  WifiScanned,          // text = rc::encodeWifiScan
  // code 0 joining (text = SSID), 1 joined (text = SSID), 2 forgotten
  // (text = SSID); -1 failed, -2 refused: ok=false, text = the message.
  WifiState,
  NotifyPreview,        // from the web page: code = rc::LedColor index | rc::NotifySource << 8, one double blink
  AllRead,              // MarkAllRead: ok when the notifications were marked; text = banner
  RoomsRead,            // MarkRoomsRead: ok when every room was marked; text = banner
  MascotChanged,        // from the web page: the mascot partition was rewritten
};

struct Event {
  EvtType type;
  std::string text;
  int code = 0;
  bool ok = true;
  std::string arg;  // MentionAlert: the room slug
  int64_t at = 0;   // Mention, C-Mail and Feed alerts: when it was made, epoch ms; 0 unknown
};

}  // namespace rc
