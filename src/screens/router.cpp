#include "screens/router.h"

#include "app/app_state.h"
#include "lvui/host.h"
#include "feature_flags.h"
#include "screens/composer.h"
#include "screens/entry.h"
#include "screens/people_nav.h"
#include "screens/room.h"
#include "screens/screens.h"

namespace rc::router {

namespace {

SplashScreen splash;
SetupScreen setup;
HomeScreen home;
RoomListScreen roomList;
RoomScreen room;
SettingsScreen settingsScreen;
ComingSoonScreen comingSoon;
AboutScreen about;
SignupScreen signup;
LoginFormScreen loginForm;
#if RC_FEAT_WIFI_MGMT
WifiScreen wifiScreen;
#endif
#if RC_WEB_OPT_IN
WebConfigScreen webConfig;
#endif
// Each feature's screens exist only when it is built (feature_flags.h).
#if RC_FEAT_CMAIL
CmailListScreen cmailList;
RoomScreen conversation{true};
#endif
#if RC_FEAT_FEED
FeedListScreen feedList{FeedListScreen::Kind::Feed};
FeedListScreen watched{FeedListScreen::Kind::Watched};
FeedListScreen bookmarks{FeedListScreen::Kind::Bookmarks};
TopicsScreen topics;
TopicsScreen genres{TopicsScreen::Kind::Genres};
FeedListScreen topic{FeedListScreen::Kind::Topic};
FeedListScreen jukebox{FeedListScreen::Kind::Jukebox};
FeedListScreen friendsTab{FeedListScreen::Kind::Friends};
FeedListScreen interestsTab{FeedListScreen::Kind::Interests};
FeedListScreen discussionsTab{FeedListScreen::Kind::Discussions};
#endif
#if RC_FEAT_ENTRIES
EntryScreen entry;
#endif
#if RC_FEAT_COMPOSER
ComposerScreen composer;
EventEditScreen eventEdit;
#endif
#if RC_FEAT_GUILDS
GuildListScreen guildList;
FeedListScreen guild{FeedListScreen::Kind::Guild};
MembersScreen members;
#endif
#if RC_FEAT_PEOPLE
ProfileScreen profile;
FeedListScreen userPosts{FeedListScreen::Kind::User};
UserListScreen userReplies{UserListScreen::Kind::Replies};
UserListScreen userGuilds{UserListScreen::Kind::Guilds};
UserListScreen blocks{UserListScreen::Kind::Blocks};
ProfileEditScreen profileEdit;
AccountScreen account;
#endif
#if RC_FEAT_NOTES
NoteListScreen notes{false};
NoteListScreen noteHistory{true};
NoteScreen note;
NoteEditScreen noteEdit;
#endif
#if RC_FEAT_PROGRAMS
ProgramListScreen programs;
ProgramScreen program;
#endif
#if RC_FEAT_SEARCH
SearchScreen search;
SearchListScreen searchList;
#endif
#if RC_FEAT_PEOPLE && RC_FEAT_FEED
FeedListScreen followingPosts{FeedListScreen::Kind::Following};
#endif
#if RC_FEAT_UNREAD
NotificationsScreen notifications;
NoticeScreen notice;
#endif

lvui::ScreenHost host;
void (*beforeBuild)() = nullptr;
Id cur = Id::Splash;
Screen* active = &splash;
Place curPlace{Id::Splash, ""};
Place base{Id::Splash, ""};
// Set by goFrom: Back from `to` returns to `from`.
struct Origin {
  bool set = false;
  Id from = Id::Home, to = Id::Home;
  std::string fromArg;  // from's argument, when goFrom left it
} origin;

Screen* lookup(Id id) {
  switch (id) {
    case Id::Splash: return &splash;
    case Id::Setup: return &setup;
    case Id::Home: return &home;
    case Id::RoomList: return &roomList;
    case Id::Room: return &room;
    case Id::ComingSoon: return &comingSoon;
    case Id::About: return &about;
    case Id::Signup: return &signup;
    case Id::LoginForm: return &loginForm;
    case Id::Settings: return &settingsScreen;
#if RC_FEAT_WIFI_MGMT
    case Id::Wifi: return &wifiScreen;
#endif
#if RC_WEB_OPT_IN
    case Id::WebConfig: return &webConfig;
#endif
#if RC_FEAT_CMAIL
    case Id::CmailList: return &cmailList;
    case Id::Conversation: return &conversation;
#endif
#if RC_FEAT_FEED
    case Id::FeedList: return &feedList;
    case Id::Watched: return &watched;
    case Id::Bookmarks: return &bookmarks;
    case Id::Topics: return &topics;
    case Id::Genres: return &genres;
    case Id::Topic: return &topic;
    case Id::Jukebox: return &jukebox;
    case Id::Friends: return &friendsTab;
    case Id::Interests: return &interestsTab;
    case Id::Discussions: return &discussionsTab;
#endif
#if RC_FEAT_ENTRIES
    case Id::Entry: return &entry;
#endif
#if RC_FEAT_COMPOSER
    case Id::Composer: return &composer;
    case Id::EventEdit: return &eventEdit;
#endif
#if RC_FEAT_GUILDS
    case Id::GuildList: return &guildList;
    case Id::Guild: return &guild;
    case Id::Members: return &members;
#endif
#if RC_FEAT_PEOPLE
    case Id::Profile: return &profile;
    case Id::UserPosts: return &userPosts;
    case Id::UserReplies: return &userReplies;
    case Id::UserGuilds: return &userGuilds;
    case Id::Blocks: return &blocks;
    case Id::ProfileEdit: return &profileEdit;
    case Id::Account: return &account;
#endif
#if RC_FEAT_NOTES
    case Id::Notes: return &notes;
    case Id::NoteHistory: return &noteHistory;
    case Id::Note: return &note;
    case Id::NoteEdit: return &noteEdit;
#endif
#if RC_FEAT_PROGRAMS
    case Id::Programs: return &programs;
    case Id::Program: return &program;
#endif
#if RC_FEAT_SEARCH
    case Id::Search: return &search;
    case Id::SearchList: return &searchList;
#endif
#if RC_FEAT_PEOPLE && RC_FEAT_FEED
    case Id::Following: return &followingPosts;
#endif
#if RC_FEAT_UNREAD
    case Id::Notifications: return &notifications;
    case Id::Notice: return &notice;
#endif
    default: break;  // a screen not built: nothing goes there
  }
  return &home;
}

bool signedIn() {
#if RC_FAKE_API
  return true;
#else
  return app().auth == 1;
#endif
}

// The build is kept for host.rebuild, so it holds the screen, not a local.
bool show() {
  if (beforeBuild) beforeBuild();
  Screen* s = active;
  return host.show([s](lv_obj_t* root) { s->build(root); });
}

// go, false when the new screen didn't fit in memory (and nothing moved).
bool goTo(Id id, const std::string& arg) {
  // Setup is for signing in: once signed in (say from web config, opened
  // from setup), going back there lands on Home.
  if (id == Id::Setup && (app().auth == 1 || app().auth == 2)) id = Id::Home;
  const Id oldCur = cur;
  Screen* const oldActive = active;
  const Place oldPlace = curPlace, oldBase = base;
  const Origin oldOrigin = origin;
  const bool draft = id == Id::Composer || id == Id::EventEdit;
  if (id != origin.to && id != Id::Entry && !draft) origin.set = false;
  active->leave();
  curPlace = Place{id, arg};
  if (id != Id::Entry && !draft) base = curPlace;
  cur = id;
  active = lookup(id);
  active->enter(arg);
  if (show()) return true;
  // Out of memory: the old tree is still up, so the old screen stays (with
  // replace first, boards without PSRAM, it went: build it again below).
  // The new screen leaves, undoing what its enter opened. The old one
  // already left (it had to, first: a room and a conversation share one
  // channel, so its close must go before the new open), so it resumes,
  // reopening that and keeping its state. Only the same screen object (a
  // room to another room) lost its state to the new enter: it enters its
  // old place again.
  const bool same = active == oldActive;
  active->leave();
  cur = oldCur;
  active = oldActive;
  curPlace = oldPlace;
  base = oldBase;
  origin = oldOrigin;
  if (same)
    active->enter(curPlace.arg);
  else
    active->resume();
  // The same screen object built into the tree that was thrown away, so its
  // views no longer point at the old one: build it again.
  if (same || !host.root()) show();
  return false;
}

}  // namespace

void go(Id id, const std::string& arg) { goTo(id, arg); }

// The same screen again: beside its old tree, which stays if this doesn't
// fit, or (without PSRAM) after it, as go does.
void rebuild() {
  if (!host.root()) {
    show();
    return;
  }
  if (beforeBuild) beforeBuild();
  host.rebuild();
}

bool hasTree() { return host.root() != nullptr; }

void update(int64_t nowMs) {
  if (!host.root() && host.retryDue()) rebuild();
  if (host.root()) active->update(nowMs);
}

void setBeforeBuild(void (*hook)()) { beforeBuild = hook; }

void goFrom(Id from, Id id, const std::string& arg) {
  std::string fromArg = curPlace.id == from ? curPlace.arg : std::string();
  if (goTo(id, arg)) origin = Origin{true, from, id, fromArg};
}

bool backToOrigin() {
  if (!origin.set || cur != origin.to) return false;
  go(origin.from, origin.fromArg);
  return true;
}

Id current() { return cur; }
Place here() { return curPlace; }
Place lastBase() { return base; }
void setBase(const Place& p) { base = p; }
Screen& screen() { return *active; }

bool handleGlobal(const KeyEvent& k) {
  switch (k.action) {
    case Action::OpenCirc:
    case Action::OpenHome:
    case Action::OpenRooms:
    case Action::OpenSettings:
#if RC_FEAT_PEOPLE
    case Action::OpenProfile:
#endif
#if RC_FEAT_CMAIL
    case Action::OpenCmail:
#endif
#if RC_FEAT_FEED
    case Action::OpenFeed:
#endif
#if RC_FEAT_GUILDS
    case Action::OpenMap:
#endif
      break;
    default:
      return false;
  }
  if (!signedIn() || cur == Id::Splash) return true;
  bool hadOverlay = active->hasOverlay();
  active->closeOverlays();
  switch (k.action) {
#if RC_FEAT_CIRC
    case Action::OpenCirc:
      if (cur == Id::Room && !hadOverlay) go(Id::RoomList);
      else if (cur != Id::Room) go(Id::Room, app().cfg.lastRoom);
      break;
    case Action::OpenHome:
      go(Id::Home);
      break;
    case Action::OpenRooms:
      if (cur != Id::RoomList) go(Id::RoomList);
      break;
#endif
    case Action::OpenSettings:
      if (cur != Id::Settings) go(Id::Settings);
      break;
#if RC_FEAT_PEOPLE
    case Action::OpenProfile:
      if (cur != Id::Profile || curPlace.arg != app().user) people::openProfile(app().user);
      break;
#endif
#if RC_FEAT_CMAIL
    case Action::OpenCmail:
      // From a conversation, a second press (overlays closed) goes to the list.
      if (cur != Id::Conversation || !hadOverlay) go(Id::CmailList);
      break;
#endif
#if RC_FEAT_FEED
    case Action::OpenFeed:
      // The Composer asks "Discard draft?" first, so it gets the key.
      if (cur == Id::Composer) active->onKey(k);
      // In the list, a press with a palette open only closes it.
      else if (cur != Id::FeedList || !hadOverlay) go(Id::FeedList);
      break;
#endif
#if RC_FEAT_GUILDS
    case Action::OpenMap:
      if (cur == Id::Composer) active->onKey(k);
      else if (cur != Id::GuildList || !hadOverlay) go(Id::GuildList);
      break;
#endif
    default:
      break;
  }
  return true;
}

Id bootTarget() {
#if RC_FAKE_API
  return Id::Home;
#else
  const Settings& c = app().cfg;
  if (RC_FEAT_WIFI_MGMT && c.wifi.empty()) return Id::Setup;
  if (c.refreshToken.empty()) return signedOutTarget();
  return Id::Home;
#endif
}

Id signedOutTarget() { return RC_FEAT_WIFI_MGMT || RC_WEB_OPT_IN ? Id::Setup : Id::LoginForm; }

}  // namespace rc::router
