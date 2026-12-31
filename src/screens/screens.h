#pragma once

#include <utility>
#include <vector>

#include "feature_flags.h"
#include "feed/feed_tab.h"
#include "input/type_filter.h"
#include "ui/widgets/login_flow.h"
#include "lvui/tree_views.h"
#include "lvui/views/cell_text.h"
#include "lvui/views/entry_list_box.h"
#include "lvui/views/input_field.h"
#include "lvui/views/list_box.h"
#include "lvui/views/menu_overlay.h"
#include "lvui/views/qr_box.h"
#include "lvui/views/qr_image.h"
#include "lvui/views/slider_box.h"
#include "lvui/views/text_box.h"
#include "lvui/views/tile_grid.h"
#include "lvui/views/wrap_list_box.h"
#include "lvui/views/top_bar.h"
#include "net/wifi_list.h"
#include "programs/programs.h"
#include "screens/backup_picker.h"
#include "screens/button_pad.h"
#if RC_FEAT_ENTRIES
#include "screens/guild_info.h"
#endif
#include "screens/link_view.h"
#include "screens/lv_draw.h"
#include "screens/router.h"
#include "ui/home_tiles.h"
#if RC_FEAT_UNREAD
#include "ui/unread_inbox.h"
#endif
#include "ui/widgets/entry_list.h"
#include "ui/widgets/input_line.h"
#include "ui/widgets/list_view.h"
#include "ui/widgets/overlay.h"
#include "ui/widgets/slider.h"
#include "ui/widgets/text_view.h"
#if RC_FEAT_PEOPLE
#include "people/account_settings.h"
#include "people/profile_edit.h"
#endif
#if RC_FEAT_NOTES
#include "notes/notes.h"
#include "ui/widgets/text_area.h"
#endif

namespace rc {

class SplashScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void onKey(const KeyEvent&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;

 private:
  void sync(int64_t nowMs);
  int64_t since_ = -1;
  std::string say_;
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  struct Views {
    SyncGate<1> gate_;  // the update check, fresh with each tree
    lvui::CellText text_;
  };
  lvui::TreeViews<Views> v_;
};

class SetupScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void onKey(const KeyEvent&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return picker_.isOpen(); }
  void closeOverlays() override { picker_.close(); }

 private:
  enum class Option : uint8_t { JoinWifi, LogIn, WebConfig, Restore };
  void activate(int item);
  void sync();
  ListView menu_;
  BackupPicker picker_;
  std::vector<Option> options_;  // the menu's rows, in order
  bool hasRestore_ = false;  // the SD list held backups on enter
  bool buttons_ = false;     // touch-only boards: the options as buttons
  ButtonPad pad_;
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  struct Views {
    SyncGate<6> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::ListBox menuView_;
    lvui::TileGrid padView_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};

class LoginFormScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void leave() override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool acceptsText() const override { return !busy_ && !onSignup(); }
  TextKind textKind() const override {
    return !acceptsText() ? TextKind::None : flow_.kind(focus_);
  }
  bool consumesBackspace() const override { return acceptsText() && !field().text().empty(); }

 private:
  void sync();
  void syncGrid();
  void syncBig();  // board::bigLoginForm
  void syncSignup(int x, int y, int w, int h, const lv_font_t* font);
  // Focus 2 is the Sign up row, or the code field while the login asks for
  // one (the row is hidden then).
  static constexpr int kSignupFocus = 2;
  bool onSignup() const { return focus_ == kSignupFocus && !flow_.needCode(); }
  const InputLine& field() const {
    return focus_ == 0 ? flow_.email : focus_ == 1 ? flow_.password : flow_.code;
  }
  InputLine& field() { return focus_ == 0 ? flow_.email : focus_ == 1 ? flow_.password : flow_.code; }
  // The "No account? Sign up" row: a tap focuses it and selects.
  struct SignupRow : lvui::Tappable {
    lv_obj_t* label = nullptr;
    void tapped(lv_obj_t*, bool hold) override;
  };
  // The fields and the 2FA step: the password is kept (in RAM only) while a
  // code is asked for, and wiped once the login is done with.
  LoginFlow flow_;
  InputLine mask_;  // the password as dots, for the LVGL field
  int focus_ = 0;  // 0 email, 1 password, 2 the Sign up row or the code
  bool busy_ = false;
  std::string note_;
  // The web config page's address as a QR code above the fields, while it
  // can be reached (encoded again only when the address changes).
  void syncQrCode();
  std::string qrUrl_;
  std::vector<uint8_t> qrBits_;
  int qrSize_ = 0;
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  struct Views {
    SyncGate<> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::QrImage qr_;
    lvui::InputField emailView_, passwordView_, codeView_;
    SignupRow signup_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};

class HomeScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void onKey(const KeyEvent&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;

 private:
  void openItem(int item);
  void sync();
  // Home's status lines with the unread rows under them (status_lines.h),
  // from row `row` of the page (rows counted as on the screen with the page
  // at its top) up to `end`, drawn `shift` rows up. Returns the row after.
  int syncAside(int col, int row, int width, int end, int shift);
  ListView menu_;
  ListView unread_;  // the unread rows under the status lines (ListId::Aside)
  std::vector<UnreadItem> unreadItems_;  // as drawn in unread_
  int tileSel_ = 0;      // selected tile (touch boards)
  bool tileMode_ = false;  // set each sync: tiles shown this frame
  bool tileHidden_ = false;  // touch hides the tile cursor until an arrow or Select
  // The single column (homeColumn): the top tile shown, how many fit, rows
  // from one tile to the next, and touch Up/Down steps (a row each) not yet
  // a whole tile.
  bool column_ = false;
  int colTop_ = 0, colVisible_ = 1, colStride_ = 3, colCarry_ = 0;
  // Buttons with the status and unread rows under them can be taller than
  // the screen: the page then scrolls, pageTop_ rows up (at most pageMax_).
  int pageTop_ = 0, pageMax_ = 0;
  std::vector<rc::PxRect> btnRects_;  // the buttons with a centred one, as last laid out (arrow keys)
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  // The objects held here go with them: a tree thrown away gives back the
  // old tree's.
  struct Views {
    lv_obj_t* root_ = nullptr;
    SyncGate<8> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::ListBox menuView_;
    lv_obj_t* page_ = nullptr;  // clips the buttons and unread rows below the status bar
    lvui::TileGrid tilesView_;
    lvui::ListBox unreadView_;
    lvui::WrapListBox unreadWrap_;  // unreadView_ where board::homeUnreadLines() > 1
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};

// On-device settings: the setup AP, log out, factory reset.
class SettingsScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void onKey(const KeyEvent&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override {
    return confirm_ != Confirm::None || picking_ || picker_.isOpen() || volume_.isOpen() ||
           brightness_.isOpen() || ledLevel_.isOpen();
  }
  void closeOverlays() override {
    confirm_ = Confirm::None;
    picking_ = false;
    confirmBox_.close();
    picker_.close();
    closeVolume();
    closeBrightness();
    closeLedLevel();
  }

 private:
  enum class Confirm {
    None, Logout, Reset, Rotation, Timeout, KbLight, PowerLight, WifiJoined, WifiSetup,
    WifiLooking, NotifyLight, NotifyMention, NotifyFeed, NotifyCmail, NotifyTimeout, Theme,
    Update, TextSize
  };
  void activate(int item);
  void openZones();
  void zoneKey(const KeyEvent&);
  void confirmKey(const KeyEvent&);
  void applyChoice(Confirm c, int i);
  void applyZone(int i);
  void openChoice(Confirm c, std::u32string title, std::vector<ListItem> rows, int sel);
  void openConfirm(Confirm c, std::u32string title, std::u32string action);
  void showChoices(std::u32string title, std::vector<ListItem> rows, int sel);
  void closeChoice();
  void choiceKey(const KeyEvent&);
  void volumeKey(const KeyEvent&);
  void closeVolume();
  void brightnessKey(const KeyEvent&);
  void closeBrightness();
  void ledLevelKey(const KeyEvent&);
  void closeLedLevel();
  void openColour(Confirm c, const char32_t* title, LedColor cur);
  // The open confirm is a picker (a centred box), not a two-row confirm.
  bool confirmPicks() const;
  // The open slider, if any, in the order sync shows them.
  const Slider* openSlider() const;
  void sync();

  ListView menu_, zoneList_;
  Overlay confirmBox_;
  BackupPicker picker_;
  Slider volume_;  // the alert sound, on boards with board::hasVolume
  Slider brightness_;  // the screen's backlight, not on e-paper
  Slider ledLevel_;    // the status LEDs' level, a stop per LedLevel
  Confirm confirm_ = Confirm::None;
  bool picking_ = false;  // the time zone list is open
  ButtonPad pad_;         // touch boards: the menu as buttons
  bool buttons_ = false;
  // Touch boards: the open choice menu, zone list or confirm, as buttons.
  ButtonPad choicePad_;
  std::u32string choiceTitle_;
  std::vector<ListItem> choices_;
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  // The objects held here go with them: a tree thrown away gives back the
  // old tree's.
  struct Views {
    // The screen root, which everything is under.
    lv_obj_t* frame_ = nullptr;
    // The time zone list: a title bar over a panel.
    lv_obj_t *zonePanel_ = nullptr, *zoneTitle_ = nullptr;
    // Touch: the choice title bar and choicePad_.
    lv_obj_t *choiceRow_ = nullptr, *choiceLabel_ = nullptr;
    // The open slider over rows [1, bottom), its backdrop over the whole screen.
    lv_obj_t* sliderHost_ = nullptr;
    SyncGate<5> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::ListBox listView_;  // menu_
    lvui::TileGrid padView_;  // pad_
    lvui::ListBox zoneView_;
    lvui::TileGrid choiceView_;
    lvui::MenuOverlay confirmView_;  // confirmBox_
    lvui::HintBar hint_;
    lvui::SliderBox sliderView_;
  };
  lvui::TreeViews<Views> v_;
};

#if RC_WEB_OPT_IN
// Web config where it is an opt-in (Linux): on or off, the page password
// (required before it turns on), and the address with a QR code while on.
class WebConfigScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void leave() override;
  void onKey(const KeyEvent&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool acceptsText() const override { return true; }
  bool consumesBackspace() const override { return !password_.text().empty(); }

 private:
  void select();
  void turn(bool on);
  void sync();
  InputLine password_;
  InputLine mask_;  // the password as dots, for the LVGL field
  bool hasPassword_ = false;
  std::string note_;
  bool noteIsError_ = false;
  struct Views {
    SyncGate<2> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::InputField passwordView_;
    lvui::QrBox qr_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

// Wi-Fi on the device: scan, join (with a password, or a name typed for a
// hidden network), and Connect / New password / Forget on saved ones. Its
// arg "setup" comes from the setup screen, which Back and a join return to.
class WifiScreen : public Screen {
 public:
  void enter(const std::string& arg) override;
  void leave() override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return menu_.isOpen() || typing(); }
  void closeOverlays() override;
  bool acceptsText() const override { return typing(); }
  bool consumesBackspace() const override { return typing() && !input_.text().empty(); }
  bool compactText() const override { return ButtonPad::active(); }

 private:
  enum class Mode { List, Name, Password, Joining };
  bool typing() const { return mode_ == Mode::Name || mode_ == Mode::Password; }
  void scan();
  void pick(int index);
  void menuKey(const KeyEvent&);
  void entryKey(const KeyEvent&);
  void startEntry(Mode m, const std::string& ssid);
  // password null: join with the saved one.
  void join(const std::string& ssid, const std::string* password);
  void setNote(const std::string& text, bool error);
  // The rows and their items, as sync lists them.
  std::vector<ListItem> listItems();
  void sync();

  Mode mode_ = Mode::List;
  ListView list_;
  ButtonPad pad_;
  bool buttons_ = false;
  Overlay menu_;
  InputLine input_;
  std::string ssid_;  // the network being joined or edited
  std::vector<WifiScanEntry> scan_;
  std::vector<WifiRow> rows_;
  bool scanning_ = false, fromSetup_ = false;
  bool added_ = false;  // the join saved a network that wasn't saved before
  std::string note_;
  bool noteError_ = false;
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  struct Views {
    SyncGate<2> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::ListBox listView_;
    lvui::TileGrid padView_;
    lvui::InputField inputView_;
    lvui::MenuOverlay menuView_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};

class RoomListScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void leave() override { closeOverlays(); }
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool consumesBackspace() const override { return filter_.active(); }
  bool hasOverlay() const override { return confirm_; }
  void closeOverlays() override {
    confirm_ = false;
    box_.close();
  }

 private:
  // Row 0 is "Mark all read" while a room is unread and no filter is typed;
  // the rooms follow it (slugs_ holds "" for that row).
  void open(int index);
  void askMarkAll();
  // The rows sync shows, filling slugs_ and unread_; shown: the
  // room rows, without Mark all read.
  std::vector<ListItem> rows(int& shown);
  void sync();
  ListView list_;
  std::vector<std::string> slugs_;
  int unread_ = 0;       // unread rooms, as drawn
  bool marking_ = false;  // MarkRoomsRead sent, no RoomsRead yet
  bool confirm_ = false;
  Overlay box_;
  TypeFilter filter_;  // keyboards: typing narrows the rooms
  ButtonPad pad_;  // touch boards: rooms as buttons (a cursor with keys)
  bool buttons_ = false;
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  struct Views {
    SyncGate<> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::ListBox listView_;
    lvui::TileGrid padView_;
    lvui::HintBar hint_;
    lvui::MenuOverlay menuView_;
  };
  lvui::TreeViews<Views> v_;
};

#if RC_FEAT_CMAIL
// C-Mail: "New conversation…" and the conversations, unread first.
class CmailListScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return editing_; }
  void closeOverlays() override { editing_ = busy_ = false; }
  bool acceptsText() const override { return editing_ && !busy_; }
  InputLine* editLine() override { return acceptsText() ? &input_ : nullptr; }
  bool consumesBackspace() const override {
    return editing_ && !busy_ && !input_.text().empty();
  }

 private:
  void editKey(const KeyEvent&);
  void open(int index);
  // The rows sync shows, filling ids_.
  std::vector<ListItem> rows();
  void sync();

  ListView list_;
  ButtonPad pad_;
  bool buttons_ = false;  // touch only: conversations are buttons
  std::vector<std::string> ids_;
  InputLine input_;  // the username for a new conversation
  bool editing_ = false, busy_ = false;
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  struct Views {
    SyncGate<1> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::ListBox listView_;
    lvui::TileGrid padView_;
    SideNavHost navView_;
    lvui::InputField inputView_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

#if RC_FEAT_ENTRIES
// The Feed, Watched threads and Bookmarks lists: one class, three router
// instances (spec §5); also a guild's threads, a user's and a topic's entries,
// and the entries of people I follow (Home's Following).
class FeedListScreen : public Screen {
 public:
  enum class Kind { Feed, Watched, Bookmarks, Guild, User, Topic, Following, Jukebox, Friends,
                    Interests, Discussions };
  explicit FeedListScreen(Kind kind) : kind_(kind) {}
  void enter(const std::string&) override;
  void leave() override;
  void resume() override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return palette_ || info_.isOpen(); }
  void closeOverlays() override {
    palette_ = confirm_ = false;
    box_.close();
    info_.close();
  }

 private:
  void paletteKey(const KeyEvent&);
  void openPalette();
  std::u32string guildTitle() const;
  void askConfirm(CmdType type, const Guild& g);
  // A Feed tab (Following, Friends, Interests or Discussions).
  bool isTab() const {
    return kind_ == Kind::Following || kind_ == Kind::Friends || kind_ == Kind::Interests ||
           kind_ == Kind::Discussions;
  }
  FeedTab tab() const;  // which, for isTab()
  void open();         // the first page
  void requestMore();  // the next page
  void rebuild(int cols, const Theme& t);
  // rebuild when sync needs it: on a store event (dirty_), a new
  // width or theme (sameTheme false), or for the ages.
  void refresh(int listCols, const Theme& t, int64_t nowMs, bool sameTheme);
  void remember();     // selId_ from the selection
  std::u32string title() const;
  // What an empty list says (before withMenuKey); loading: the store's flag.
  const char* emptyText(bool loading) const;
  void hints(const char32_t*& keys, const char32_t*& touch) const;
  void sync(int64_t nowMs);

  const Kind kind_;
  EntryList list_;
  Overlay box_;
  bool palette_ = false;
  bool confirm_ = false;       // box_ holds a membership confirm
  CmdType pending_ = CmdType::OpenGuilds;  // the command that confirm sends
  std::vector<int> acts_;      // the palette's items, as PaletteItem values
  std::string slug_;           // Guild: the open guild; User: the username; Topic: its name; Jukebox: the genre or ""
  GuildInfoView info_;
  std::vector<std::string> ids_;
  std::vector<std::string> replyIds_;  // Bookmarks: the bookmarked reply per row, or ""
  std::vector<std::string> genres_;    // Jukebox: the song's genre per row, or ""
  std::string selId_;      // the selected entry, kept across updates
  bool empty_ = true;      // the feed holds no entries (its New entry row aside)
  bool composeRow_ = false;  // the first row composes (Feed: New entry; Guild: New thread)
  bool dirty_ = true;      // rows need a rebuild
  bool loaded_ = false;    // a list arrived since enter
  bool failed_ = false;    // a side list failed before it ever loaded
  bool more_ = false;      // more pages remain
  bool asked_ = false;     // a page request is outstanding
  int cols_ = 0;
  int64_t builtAt_ = 0;    // for the ages ("3h")
  const Theme* theme_ = nullptr;  // the rows bake its colours
  unsigned themeSerial_ = ~0u;    // lvui::themeSerial() the rows bake
  int64_t nowMs_ = 0;             // the last update's, for build
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  struct Views {
    SyncGate<1> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::EntryListBox listView_;
    SideNavHost navView_;
    lvui::CellText text_;
    lvui::TextBox infoText_;
    lvui::QrBox infoQr_;
    lvui::HintBar hint_;
    lvui::MenuOverlay menuView_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

#if RC_FEAT_FEED
// Every topic, most entries first (GET /v1/topics, read-only); one opens its
// entries. Reached from the Feed's commands. Kind::Genres lists the Jukebox's
// genres (GET /v1/genres) the same way, from the Jukebox's commands.
class TopicsScreen : public Screen {
 public:
  enum class Kind { Topics, Genres };
  explicit TopicsScreen(Kind kind = Kind::Topics) : kind_(kind) {}
  void enter(const std::string&) override;
  void leave() override { palette_ = false; }
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return palette_; }
  void closeOverlays() override { palette_ = false; }

 private:
  void paletteKey(const KeyEvent&);
  void open();
  void rebuild(int cols, const Theme& t);
  // rebuild when sync needs it (sameTheme false: a new theme).
  void refresh(int listCols, const Theme& t, bool sameTheme);
  void remember();
  const char* emptyText() const;  // before withMenuKey
  void sync();

  const Kind kind_;
  EntryList list_;
  Overlay box_;
  bool palette_ = false;
  std::vector<std::string> names_;  // per row: the topic name or genre slug
  std::string selName_;
  bool dirty_ = true, failed_ = false, waiting_ = false;
  int cols_ = 0;
  const Theme* theme_ = nullptr;
  unsigned themeSerial_ = ~0u;  // lvui::themeSerial() the rows bake
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  struct Views {
    SyncGate<1> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::EntryListBox listView_;
    SideNavHost navView_;
    lvui::CellText text_;
    lvui::HintBar hint_;
    lvui::MenuOverlay menuView_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

#if RC_FEAT_GUILDS
// A guild's members, read-only and paged (spec §5).
class MembersScreen : public Screen {
 public:
  void enter(const std::string& slug) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;

 private:
  void requestMore();
  // The rows sync shows, filling names_ and more_; name: the
  // guild's, for the status bar.
  std::vector<ListItem> rows(int64_t nowMs, std::u32string& name);
  // What an empty list says; loading: the store's flag.
  const char* emptyText(bool loading) const;
  void hints(const char32_t*& keys, const char32_t*& touch) const;
  void sync(int64_t nowMs);
  ListView list_;
  std::string slug_;
  std::vector<std::string> names_;  // usernames by row, for Select
  bool more_ = false, asked_ = false, failed_ = false;
  int64_t nowMs_ = 0;  // the last update's, for build
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  struct Views {
    SyncGate<1> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::ListBox listView_;
    SideNavHost navView_;
    lvui::CellText text_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

#if RC_FEAT_PEOPLE
// A user's profile (People spec): scrolling text; Centre or the menu opens
// its actions. Back returns where it was opened from (people::back).
class ProfileScreen : public Screen {
 public:
  void enter(const std::string& username) override;
  void leave() override { closeOverlays(); }
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return menu_ || linkOpen_; }
  void closeOverlays() override {
    menu_ = confirm_ = linkOpen_ = false;
    box_.close();
  }

 private:
  void openMenu();
  void menuKey(const KeyEvent&);
  void ask(int act);  // the confirm before a follow, unfollow or poke
  void send(int act);
  void doAct(int act);  // a picked action or link
  void buildLinks();    // links_ for the profile shown
  // The first row of the links under the text, in a grid of that size.
  int linksTop(int gridRows, int gridCols) const;
  // Lays text_ out again when sync needs it: on an event (dirty_),
  // for the ages, or a new theme (sameTheme false).
  void refreshText(const Theme& t, int64_t nowMs, bool sameTheme);
  // What the screen says before the profile loads; loading: the store's flag.
  const char* emptyText(bool loading) const;
  void hints(bool actions, const char32_t*& keys, const char32_t*& touch) const;
  void sync(int64_t nowMs);

  std::string user_;
  TextView text_;
  std::u32string shown_;   // what text_ holds
  const Theme* styledFor_ = nullptr;  // the theme text_'s colours came from
  Overlay box_;
  LinkView link_;
  std::vector<int> acts_;  // the menu's rows, as ProfileAct values
  // Under the text: Entries, Guild, Website, Refresh, as buttons on touch
  // boards and a list elsewhere. With keys, Down at the text's end moves the
  // focus into them and Up from their first row moves it back.
  std::vector<int> linkActs_;
  std::vector<ListItem> links_;
  ButtonPad pad_;
  bool linksFocus_ = false;
  int linkSel_ = 0;  // the list's selection (boards without touch)
  int pending_ = 0;        // the act the confirm sends
  bool menu_ = false, confirm_ = false, linkOpen_ = false;
  bool loaded_ = false, failed_ = false, missing_ = false;
  bool busy_ = false;       // a follow, unfollow or poke is in flight
  bool starting_ = false;   // a StartConversation is in flight
  bool dirty_ = true;
  int64_t builtAt_ = 0;
  unsigned themeSerial_ = ~0u;  // lvui::themeSerial() text_'s colours came from
  int64_t nowMs_ = 0;           // the last update's, for build
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  // The objects held here go with them: a tree thrown away gives back the
  // old tree's.
  struct Views {
    lv_obj_t* linkFocus_ = nullptr;  // the focused link's outline (keys)
    SyncGate<1> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::TextBox textView_;
    lvui::TileGrid padView_;
    lvui::CellText cells_;
    lvui::QrBox qrView_;
    lvui::HintBar hint_;
    lvui::MenuOverlay menuView_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

#if RC_FEAT_GUILDS
// Every guild: mine first (pinned), then the browse list (spec §5).
class GuildListScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void leave() override { palette_ = false; }
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return palette_; }
  void closeOverlays() override { palette_ = false; }

 private:
  void paletteKey(const KeyEvent&);
  void open();
  void requestMore();
  void step(bool down);  // moves the selection, skipping the dividers
  void rebuild(int cols, const Theme& t);
  // rebuild when sync needs it: on a store event (dirty_), or a
  // new width or theme (sameTheme false).
  void refresh(int listCols, const Theme& t, bool sameTheme);
  void remember();
  // What an empty list says (before withMenuKey); loading: the store's flag.
  const char* emptyText(bool loading) const;
  void hints(const char32_t*& keys, const char32_t*& touch) const;
  void sync();

  EntryList list_;
  Overlay box_;
  bool palette_ = false;
  std::vector<std::string> slugs_;  // per row; "" for a divider
  std::string selSlug_;
  bool dirty_ = true, failed_ = false, more_ = false, asked_ = false;
  int cols_ = 0;
  const Theme* theme_ = nullptr;
  unsigned themeSerial_ = ~0u;  // lvui::themeSerial() the rows bake
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  struct Views {
    SyncGate<1> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::EntryListBox listView_;
    SideNavHost navView_;
    lvui::CellText text_;
    lvui::HintBar hint_;
    lvui::MenuOverlay menuView_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

#if RC_FEAT_UNREAD
// Everything the Unread screen lists, newest first.
std::vector<UnreadItem> gatherUnread();
// unreadTotal(gatherUnread()) without copying anything: Home shows it every
// frame, and the Unread screen rebuilds its rows only when it changes.
int countUnread();
// Opens what an Unread row names (a conversation, room, entry or profile);
// Back from it returns to `from`. Unread's rows and Home's list share it.
void openUnread(const UnreadItem& it, router::Id from);
// An Unread row's line: its kind's tag, then its text.
std::u32string unreadLine(const UnreadItem& it);

// Unread: unread C-Mail conversations, cIRC mentions and Feed/guild notices
// together, newest first (ui/unread_inbox.h). Back from what it opens comes
// back here.
class NotificationsScreen : public Screen {
 public:
  void enter(const std::string&) override {
    closeOverlays();
    marking_ = false;
    shownCount_ = -1;  // rebuild on the first frame
    pad_.reset();
  }
  void leave() override { closeOverlays(); }
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return confirm_; }
  void closeOverlays() override {
    confirm_ = false;
    box_.close();
  }

 private:
  // Row 0 is "Mark all read" when anything is unread; items follow it.
  void open(int row);
  void askMarkAll();
  // Rebuilds items_ and rows_ as sync needs: when the count or marking_
  // changed, or a second has passed.
  void refreshRows(int64_t nowMs);
  void sync(int64_t nowMs);
  ListView list_;
  ButtonPad pad_;  // touch boards: rows as buttons (a cursor with keys)
  bool buttons_ = false;
  std::vector<ListItem> rows_;  // the button labels, rebuilt with items_
  Overlay box_;
  std::vector<UnreadItem> items_;  // as drawn
  // The rows are rebuilt when the count or marking_ changes, and once a
  // second for edited text, not every frame: on boards without PSRAM the
  // copies would churn the heap 30 times a second.
  int shownCount_ = -1;
  bool shownMarking_ = false;
  int64_t builtAt_ = 0;
  bool confirm_ = false;  // box_ asks to mark all read
  bool marking_ = false;  // a MarkAllRead is in flight
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  struct Views {
    SyncGate<1> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::ListBox listView_;
    lvui::TileGrid padView_;
    SideNavHost navView_;
    lvui::HintBar hint_;
    lvui::MenuOverlay menuView_;
  };
  lvui::TreeViews<Views> v_;
};

// Unread → a notice about your account: its whole text.
class NoticeScreen : public Screen {
 public:
  void enter(const std::string& text) override { text_ = text; }
  void onKey(const KeyEvent&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;

 private:
  void sync();
  std::string text_;
  struct Views {
    SyncGate<> gate_;
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

// Settings → About: who made Monster, and the website with its QR code
// (generated ahead of time, about_qr.h), beside the text where that gives
// the bigger code, else under it; left out where it can't fit.
class AboutScreen : public Screen {
 public:
  void onKey(const KeyEvent&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;

 private:
  void sync();
  struct Views {
    SyncGate<> gate_;
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::QrImage qr_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};

// Log in → No account? Sign up: the website's signup link as text and a QR
// code (the API can't make accounts).
class SignupScreen : public Screen {
 public:
  void onKey(const KeyEvent&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;

 private:
  void sync();
  struct Views {
    SyncGate<> gate_;
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::QrImage qr_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};

class ComingSoonScreen : public Screen {
 public:
  void enter(const std::string& name) override { name_ = name; }
  void onKey(const KeyEvent&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;

 private:
  void sync();
  std::string name_;
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  struct Views {
    SyncGate<> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};

#if RC_FEAT_PEOPLE
// A user's replies (Profile → Replies), newest first; Select opens the entry
// at the reply. Or (guilds = true) the guilds they are in, at most six.
class UserListScreen : public Screen {
 public:
  enum class Kind { Replies, Guilds, Blocks };  // Blocks: Settings → Account → Blocked & muted
  explicit UserListScreen(Kind kind) : kind_(kind), guilds_(kind == Kind::Guilds) {}
  void enter(const std::string& username) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;

 private:
  void request(bool append);
  std::vector<ListItem> rows(int64_t nowMs);
  const char* emptyText() const;
  void sync(int64_t nowMs);
  const Kind kind_;
  const bool guilds_;
  ListView list_;
  std::string user_;
  std::vector<std::string> keys_;  // by row: the Entry arg, the guild slug or the username
  bool more_ = false, asked_ = false, failed_ = false, loading_ = false;
  int64_t nowMs_ = 0;
  struct Views {
    SyncGate<1> gate_;
    lvui::TopBar status_;
    lvui::ListBox listView_;
    SideNavHost navView_;
    lvui::CellText text_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};

// Edit profile (your own): display name, bio, website and its name, and
// location, each a one-line field; Select on the last saves.
class ProfileEditScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  void closeOverlays() override { box_.close(); }
  bool acceptsText() const override { return !busy_ && !box_.isOpen(); }
  InputLine* editLine() override { return acceptsText() ? &fields_[focus_] : nullptr; }
  bool consumesBackspace() const override { return acceptsText(); }

 private:
  static constexpr int kFields = 5;
  void save();
  void cancel();  // not leave(): that is the router's hook
  ProfileFields current() const;
  void sync();
  InputLine fields_[kFields];
  ProfileFields before_;
  Overlay box_;  // "Discard changes?"
  int focus_ = 0;
  bool busy_ = false;
  struct Views {
    SyncGate<> gate_;
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::InputField fieldViews_[kFields];
    lvui::MenuOverlay menuView_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

#if RC_FEAT_PEOPLE
// Settings → Account: the account's switches on cyberspace.online. Loaded on
// opening; changes stay here until Save sends them.
class AccountScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  void closeOverlays() override { box_.close(); }

 private:
  void load();
  void rebuild();
  void save();
  void cancel();  // not leave(): that is the router's hook
  bool changed() const { return !accountPatchJson(before_, now_).empty(); }
  void sync();
  AccountSettings before_, now_;
  ListView list_;
  Overlay box_;  // "Discard changes?"
  bool loaded_ = false, failed_ = false, busy_ = false;
  struct Views {
    SyncGate<1> gate_;
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::ListBox listView_;
    SideNavHost navView_;
    lvui::MenuOverlay menuView_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

#if RC_FEAT_NOTES
// My notes (Home → Notes): a pinned "+ New note" row, then the notes, newest
// first. Or (history = true) one note's revisions, newest first.
class NoteListScreen : public Screen {
 public:
  explicit NoteListScreen(bool history) : history_(history) {}
  void enter(const std::string& id) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;

 private:
  void request(bool append);
  std::vector<ListItem> rows();
  void sync();
  const bool history_;
  ListView list_;
  std::string id_;                 // history: the note's id
  std::vector<std::string> keys_;  // by row: the Note arg ("" for + New note)
  bool more_ = false, asked_ = false, failed_ = false, loading_ = false;
  struct Views {
    SyncGate<2> gate_;
    lvui::TopBar status_;
    lvui::ListBox listView_;
    SideNavHost navView_;
    lvui::CellText text_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};

// One note, read-only and scrolling. On the latest revision the menu has
// Edit, History and Delete; an old revision has none.
class NoteScreen : public Screen {
 public:
  void enter(const std::string& arg) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return box_.isOpen(); }
  void closeOverlays() override {
    box_.close();
    confirm_ = false;
  }

 private:
  void menuKey(const KeyEvent&);
  void sync();
  std::string id_;
  int revision_ = 0;  // 0: the latest
  TextView text_;
  Overlay box_;
  bool confirm_ = false, loaded_ = false, failed_ = false, busy_ = false;
  struct Views {
    SyncGate<2> gate_;
    lvui::TopBar status_;
    lvui::TextBox textView_;
    lvui::CellText cells_;
    lvui::HintBar hint_;
    lvui::MenuOverlay menuView_;
  };
  lvui::TreeViews<Views> v_;
};

// Clears the note draft when its save settles with the editor closed.
void noteBackgroundEvent(const Event& e);

// A note's text, new ("" arg) or an edit (arg = id): one multi-line body.
// The menu saves or discards; the text is kept across visits until then.
class NoteEditScreen : public Screen {
 public:
  void enter(const std::string& id) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return menu_ != Menu::None; }
  void closeOverlays() override {
    menu_ = Menu::None;
    box_.close();
  }
  bool acceptsText() const override { return menu_ == Menu::None && !saving_; }
  TextArea* editArea() override { return acceptsText() ? &body_ : nullptr; }
  bool consumesBackspace() const override { return acceptsText() && body_.length() > 0; }
  std::u32string paletteLabel() const override { return U"save or discard\u2026"; }

 private:
  enum class Menu { None, Actions, ConfirmDiscard };
  void menuKey(const KeyEvent&);
  void save();
  void cancel();  // not leave(): that is the router's hook
  void discard();
  void sync();
  TextArea body_{kNoteMaxChars};
  std::string id_;
  Menu menu_ = Menu::None;
  Overlay box_;
  bool saving_ = false;
  int cols_ = 40;
  struct Views {
    SyncGate<2> gate_;
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::TextBox bodyView_;
    lvui::HintBar hint_;
    lvui::MenuOverlay menuView_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

#if RC_FEAT_PROGRAMS
// Programs (Home → Programs): published programs, newest first, read only.
// Rows "name  @owner" with the runtime on the right, then Older… while the
// API has more.
class ProgramListScreen : public Screen {
 public:
  void enter(const std::string& arg) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return box_.isOpen(); }
  void closeOverlays() override { box_.close(); }

 private:
  void request(bool more);
  void menuKey(const KeyEvent&);
  void sync();
  ListView list_;
  Overlay box_;
  std::vector<std::string> ids_;  // by row; "" for Older…
  bool more_ = false, loading_ = false, failed_ = false;
  struct Views {
    SyncGate<2> gate_;
    lvui::TopBar status_;
    lvui::ListBox listView_;
    SideNavHost navView_;
    lvui::CellText text_;
    lvui::HintBar hint_;
    lvui::MenuOverlay menuView_;
  };
  lvui::TreeViews<Views> v_;
};

// One program's source (arg "id" or "id@N" for release N): a header, a
// rule, then the code unwrapped, scrolled with the arrows. The menu lists
// its releases, opens the author's profile and refreshes.
class ProgramScreen : public Screen {
 public:
  void enter(const std::string& arg) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return box_.isOpen(); }
  void closeOverlays() override {
    box_.close();
    releases_ = false;
  }

 private:
  enum class Act : uint8_t { Releases, Profile, Wrap, Refresh };
  void request();
  void menuKey(const KeyEvent&);
  void fill(int width);
  void sync();
  std::string id_;
  int release_ = 0;  // asked for; 0 the current one
  ProgramSource src_;
  int latest_ = 0;   // the newest release seen
  int width_ = -1;   // the header was wrapped for
  uint32_t colours_ = 0;  // and the theme's fg and dim it was filled with
  TextView text_;
  Overlay box_;
  std::vector<Act> acts_;  // the menu's rows
  bool wrap_ = false;      // fold long lines (touch boards can't scroll sideways)
  bool releases_ = false, loaded_ = false, failed_ = false, loading_ = false;
  struct Views {
    SyncGate<2> gate_;
    lvui::TopBar status_;
    lvui::TextBox textView_;
    lvui::CellText cells_;
    lvui::HintBar hint_;
    lvui::MenuOverlay menuView_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

#if RC_FEAT_SEARCH
// Search (Home → Search): a query line on top, then people, entries and
// replies under dim headings, up to 8 each; a full group ends with More…,
// which opens SearchListScreen. One request a key press (Enter), never
// retried or timed.
class SearchScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool acceptsText() const override { return editing_; }
  InputLine* editLine() override { return acceptsText() ? &input_ : nullptr; }
  bool consumesBackspace() const override { return editing_ && !input_.text().empty(); }
  // Opening a hit or More…: the next enter() is a return, keeping the list
  // (false from Home: a fresh query line).
  static void markReturn(bool on = true) { returning_ = on; }

 private:
  void editKey(const KeyEvent&);
  void run();
  // The next selectable row up or down; false at the top going up.
  bool step(bool down);
  // Selects the first hit; false when there is none.
  bool selectFirst();
  std::vector<ListItem> rows(int64_t nowMs);
  void sync(int64_t nowMs);
  static bool returning_;
  ListView list_;
  InputLine input_;
  std::string query_;              // kept between visits
  std::vector<std::string> keys_;  // by row: "" a heading, else searchOpen's key
  bool editing_ = true, busy_ = false, failed_ = false;
  int64_t nowMs_ = 0;
  struct Views {
    SyncGate<1> gate_;
    lvui::TopBar status_;
    lvui::InputField inputView_;
    lvui::ListBox listView_;
    SideNavHost navView_;
    lvui::CellText text_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};

// One group of the last search, paged (arg = "users", "posts" or "replies"):
// Down on the last row loads the next page while there is one.
class SearchListScreen : public Screen {
 public:
  void enter(const std::string& type) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;

 private:
  void request(bool next);
  std::vector<ListItem> rows(int64_t nowMs);
  void sync(int64_t nowMs);
  ListView list_;
  std::string type_;
  std::vector<std::string> keys_;
  bool more_ = false, asked_ = false, failed_ = false, loading_ = false;
  int64_t nowMs_ = 0;
  struct Views {
    SyncGate<1> gate_;
    lvui::TopBar status_;
    lvui::ListBox listView_;
    SideNavHost navView_;
    lvui::CellText text_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};
#endif

}  // namespace rc
