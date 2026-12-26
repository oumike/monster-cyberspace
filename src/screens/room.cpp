#include "screens/room.h"

#include <algorithm>
#include <cctype>
#include <ctime>

#include "app/app_state.h"
#include "app/ui_task.h"
#include "chat/chat_source.h"
#include "feature_flags.h"
#include "hal/board.h"
#include "screens/lv_draw.h"
#if RC_FEAT_PEOPLE
#include "screens/people_nav.h"
#endif
#include "store/locked_chat.h"
#include "store/settings.h"
#include "ui/widgets/palette.h"
#include "ui/widgets/scroll_bar.h"
#include "ui/wrap.h"
#include "util/base64.h"

namespace rc {

namespace {

constexpr int64_t kMarkReadMs = 10000;
constexpr int kLongMessageLines = 6;

std::string lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

bool hasStyle(const CircMessage& m, const char* s) {
  return std::find(m.styles.begin(), m.styles.end(), s) != m.styles.end();
}

// The first link a message carries: an attachment, else a URL in the text.
std::string firstUrl(const CircMessage& m) {
  if (!m.gifUrl.empty()) return m.gifUrl;
  if (!m.imageUrl.empty()) return m.imageUrl;
  if (m.hasAudio && !m.audio.src.empty()) return m.audio.src;
  size_t p = m.content.find("https://");
  if (p == std::string::npos) p = m.content.find("http://");
  if (p == std::string::npos) return "";
  size_t e = m.content.find_first_of(" \n\t", p);
  return m.content.substr(p, e == std::string::npos ? std::string::npos : e - p);
}

}  // namespace

void RoomScreen::enter(const std::string& slug) {
  spell_.hide();
  slug_ = slug.empty() && !dm_ ? std::string("cyberspace") : slug;
  log_.follow();
  input_.clear();
  view_ = View::None;
  reasonMode_ = false;
  pending_.clear();
  olderAsked_ = false;
  version_ = UINT32_MAX;
  relayout_ = true;
  lastMarkRead_ = 0;
  typingOn_ = false;
  lastTypingPost_ = 0;
  // A message still being written here comes back; another room's goes.
  if (writing_ && writeSlug_ == slug_) view_ = View::Write;
  else closeWriter();
  if (dm_) {
    partner_ = lockedChat().with([&](ChatState& s) {
      for (const auto& c : s.conversations)
        if (c.id == slug_) return c.partner;
      return std::string("?");
    });
    chatSource().command(Command{CmdType::OpenConversation, slug_});
    return;
  }
  {
    auto& ms = app().mentions;
    ms.erase(std::remove_if(ms.begin(), ms.end(), [&](const MentionNote& m) { return m.slug == slug_; }),
             ms.end());
  }
  chatSource().command(Command{CmdType::OpenRoom, slug_});
  if (app().cfg.drawerOpen || drawerDocked()) chatSource().command(Command{CmdType::OpenPresence});
}

// leave closed the room: open it again, keeping what was typed and the view.
void RoomScreen::resume() {
  version_ = UINT32_MAX;
  relayout_ = true;
  if (dm_) {
    chatSource().command(Command{CmdType::OpenConversation, slug_});
    return;
  }
  chatSource().command(Command{CmdType::OpenRoom, slug_});
  if (app().cfg.drawerOpen || drawerDocked()) chatSource().command(Command{CmdType::OpenPresence});
}

void RoomScreen::leave() {
  pending_.clear();
  slash_.close();
  // Leaving with text typed: clear the flag rather than let it age out.
  stopTyping();
  chatSource().command(Command{CmdType::CloseRoom});
}

bool RoomScreen::drawerOpen() const { return !dm_ && app().cfg.drawerOpen; }

bool RoomScreen::drawerDockable() const {
  return !dm_ && Drawer::docks(board::panelWidth(), board::panelHeight());
}

// Hidden from the room menu, a docked list acts as on small screens.
bool RoomScreen::drawerDocked() const { return drawerDockable() && !app().cfg.usersHidden; }

void RoomScreen::noteTyping() {
  if (!dm_) return;
  if (writing_ ? body_.length() == 0 : input_.text().empty()) {
    stopTyping();
    return;
  }
  if (app().conn == 0) return;
  int64_t now = nowEpochMs();
  int64_t beat = lockedChat().with([](ChatState& s) { return s.typingCadence.heartbeatMs; });
  if (typingOn_ && now - lastTypingPost_ < beat) return;
  typingOn_ = true;
  lastTypingPost_ = now;
  chatSource().command(Command{CmdType::Typing, slug_, "", 1});
}

void RoomScreen::stopTyping() {
  if (!dm_ || !typingOn_) return;
  typingOn_ = false;
  lastTypingPost_ = 0;
  if (app().conn != 0) chatSource().command(Command{CmdType::Typing, slug_, "", 0});
}

bool RoomScreen::hasOverlay() const {
  // The drawer is not an overlay: it persists across rooms.
  if (writing_) return view_ != View::Write;  // the text itself is no overlay
  return view_ != View::None || reasonMode_ || slash_.isOpen() || !log_.following();
}

void RoomScreen::closeOverlays() {
  view_ = under();
  box_.close();
  slash_.close();
  if (reasonMode_) {
    reasonMode_ = false;
    input_.setText(savedInput_);
  }
  log_.follow();
}

void RoomScreen::setDrawer(bool open) {
  if (app().cfg.drawerOpen == open) return;
  app().cfg.drawerOpen = open;
  settings::saveUiPrefs(app().cfg);
  // Docked, presence is already open and stays so.
  if (!drawerDocked()) chatSource().command(Command{open ? CmdType::OpenPresence : CmdType::ClosePresence});
}

// Opens the list with the keys in it, docking it again if it was hidden.
void RoomScreen::showUsers() {
  if (drawerDockable()) setUsersHidden(false);
  setDrawer(true);
}

void RoomScreen::setUsersHidden(bool hide) {
  auto& c = app().cfg;
  if (c.usersHidden == hide) return;
  c.usersHidden = hide;
  c.drawerOpen = false;
  settings::saveUiPrefs(c);
  chatSource().command(Command{hide ? CmdType::ClosePresence : CmdType::OpenPresence});
}

bool RoomScreen::isMuted(const std::string& name) { return muted_.count(lower(name)) > 0; }

void RoomScreen::insertText(const std::u32string& s) {
  for (char32_t c : s) input_.insert(c);
}

// ---- keys ----

void RoomScreen::onKey(const KeyEvent& k) {
  if (view_ == View::Menu) return menuKey(k);
  if (view_ == View::Write) return writeKey(k);
  if (view_ != View::None) return viewerKey(k);
  if (reasonMode_) return reasonKey(k);
  typingKey(k);
}

void RoomScreen::typingKey(const KeyEvent& k) {
  if (slash_.isOpen() && slashKey(k)) return;
#if RC_FEAT_SPELL
  if (spell_.key(k, input_)) return;
#endif
  // Typing (a character, or a tap on the input line) takes the keys back
  // from the user list: Enter then sends what was typed instead of opening
  // the selected name's actions (issue #21).
  if (drawerOpen() && (k.action == Action::Char || k.action == Action::Focus)) setDrawer(false);
  const bool drawer = drawerOpen();
  switch (k.action) {
    case Action::Char:
      input_.insert(k.ch);
#if RC_FEAT_SPELL
      spell_.typed(input_, spell::english(), app().cfg.spellCheck);
#endif
      noteTyping();
      refreshSlash();
      break;
    case Action::Backspace:
      input_.backspace();
      noteTyping();
      refreshSlash();
      break;
    case Action::ClearLine:
      input_.clear();
      noteTyping();
      refreshSlash();
      break;
    case Action::Palette:
      // "/" opens the commands, so the commands button opens the room's menu.
      openRoomMenu();
      break;
    case Action::Options:
      // An edge swipe from the right: the user list first, then the menu.
      if (!dm_ && !drawer && !drawerDocked()) {
        log_.follow();
        showUsers();
      } else {
        openRoomMenu();
      }
      break;
    case Action::Up:
      if (drawer) {
        drawer_.up();
      } else {
        if (log_.atTop() && !olderAsked_) {
          bool more = lockedChat().with([](ChatState& s) { return !s.noOlder; });
          if (more) chatSource().command(Command{CmdType::LoadOlder});
          olderAsked_ = true;
        }
        log_.up();
      }
      break;
    case Action::Down:
      if (drawer) drawer_.down();
      else log_.down();
      break;
    case Action::Left:
      if (drawer) setDrawer(false);
      else input_.left();
      break;
    case Action::Right:
      // Docked, Right again hides the list; Left and Back only leave it.
      if (drawer && drawerDocked()) setUsersHidden(true);
      else if (!input_.right() && !drawer && !dm_) showUsers();
      break;
    case Action::Activate:
      if (k.target == uint8_t(ListId::Log)) {
        if (drawer) setDrawer(false);
        if (!log_.selectMessage(k.index)) break;
        // A tap on a message opens its menu even with text typed.
        if (k.then == Action::Select) openMessageMenu();
        else onKey(KeyEvent{k.then});
      } else if (k.target == uint8_t(ListId::Drawer)) {
        if (k.index == Drawer::kCloseIndex) {
          setUsersHidden(true);
          break;
        }
        if (!drawer_.select(k.index)) break;
        // A tap on the docked list acts on the name even without the keys.
        if (!drawer && k.then == Action::Select) openPersonMenu(drawer_.selectedUsername());
        else onKey(KeyEvent{k.then});
      }
      break;
    case Action::Focus:
      input_.setCursor(k.index);
      break;
    case Action::Select:
      if (drawer) {
        std::string who = drawer_.selectedUsername();
        if (!who.empty()) openPersonMenu(who);
      } else if (!input_.text().empty()) {
        // Typed text goes out even if the log was scrolled (a wheel or Up).
        log_.follow();
        send();
      } else if (!log_.following()) {
        openMessageMenu();
      } else {
        openRoomMenu();
      }
      break;
    case Action::Back:
      if (drawer) setDrawer(false);
      else if (!log_.following()) log_.follow();
#if RC_FEAT_CMAIL
      else if (!router::backToOrigin()) router::go(dm_ ? router::Id::CmailList : router::Id::RoomList);
#else
      else if (!router::backToOrigin()) router::go(router::Id::RoomList);
#endif
      break;
    default:
      break;
  }
}

void RoomScreen::refreshSlash() {
  const std::u32string& text = input_.text();
  const bool wasOpen = slash_.isOpen();
  if (reasonMode_ || (!wasOpen && text != U"/")) return;
  slashHits_ = paletteMatches(dm_ ? PaletteKind::Cmail : PaletteKind::Circ, text);
  if (slashHits_.empty()) {
    slash_.close();
    return;
  }
  std::vector<ListItem> items;
  items.reserve(slashHits_.size());
  for (const PaletteEntry* e : slashHits_) items.push_back(ListItem{e->label, e->hint});
  slash_.open(U"commands", std::move(items));
}

// The picker's keys; false lets the key reach the input line.
bool RoomScreen::slashKey(const KeyEvent& k) {
  switch (k.action) {
    case Action::Up:
    case Action::Down:
      slash_.key(k);
      return true;
    case Action::Select:
    case Action::Palette:
      pickSlash(slash_.selected());
      return true;
    case Action::Activate:
      if (k.target != uint8_t(ListId::Menu)) return false;
      pickSlash(k.index);
      return true;
    case Action::Back:
      slash_.close();
      return true;
    default:
      return false;
  }
}

void RoomScreen::pickSlash(int i) {
  slash_.close();
  if (i < 0 || i >= int(slashHits_.size())) return;
  std::tm tm{};
  const std::tm* clock = nullptr;
  // The art goes on the lines after the command.
  if (slashHits_[i]->label == U"/art") {
    openWriter(U"/art\n");
    return;
  }
  const int64_t ms = nowEpochMs();
  if (ms >= 1700000000000LL) {
    time_t t = time_t(ms / 1000);
    if (localtime_r(&t, &tm)) clock = &tm;
  }
  input_.setText(paletteInsert(*slashHits_[i], clock));
  noteTyping();
}

void RoomScreen::send() {
  if (app().conn == 0) {
    ui::banner("Offline: not sent", true);
    return;
  }
  if (!pending_.empty()) {
    ui::banner("Still sending\u2026", true);
    return;
  }
  pending_ = input_.text();
  input_.clear();
  typingOn_ = false;  // the server clears the flag on send
  relayout_ = true;
  chatSource().command(Command{CmdType::Send, slug_, u32ToUtf8(pending_)});
}

// ---- the editor for several lines ----

void RoomScreen::openWriter(const std::u32string& text) {
  spell_.hide();
  slash_.close();
  box_.close();  // a failed send can bring the text back under an open menu
  input_.clear();
  body_.clear();
  for (char32_t c : text) body_.insert(c);
  writeSlug_ = slug_;
  writing_ = true;
  view_ = View::Write;
  ui::showKeyboard();
}

void RoomScreen::closeWriter(const std::u32string& toInput) {
  writing_ = false;
  view_ = View::None;
  body_.clear();
  if (!toInput.empty()) input_.setText(toInput);
}

void RoomScreen::openWriteMenu() {
  menuKeys_ = {"send", "discard"};
  openMenu(Menu::Write, U"message", {ListItem{U"Send", U""}, ListItem{U"Discard\u2026", U"", ItemTone::Error}});
}

void RoomScreen::askDiscard() {
  if (body_.length() == 0) {
    closeWriter();
    stopTyping();
    return;
  }
  menuKeys_ = {"cancel", "discard"};
  openMenu(Menu::ConfirmDiscard, U"discard this message?",
           {ListItem{U"Cancel", U""}, ListItem{U"Discard", U"", ItemTone::Error}});
}

void RoomScreen::sendWritten() {
  const std::string text = body_.utf8();
  if (const char* err = messageError(text)) {
    ui::banner(err, true);
    return;
  }
  if (app().conn == 0) {
    ui::banner("Offline: not sent", true);
    return;
  }
  if (!pending_.empty()) {
    ui::banner("Still sending\u2026", true);
    return;
  }
  const std::string out = messageToSend(text);
  pending_ = utf8ToU32(out);
  closeWriter();
  typingOn_ = false;  // the server clears the flag on send
  log_.follow();
  relayout_ = true;
  chatSource().command(Command{CmdType::Send, slug_, out});
}

void RoomScreen::writeKey(const KeyEvent& k) {
  switch (k.action) {
    case Action::Char:
      body_.insert(k.ch);
      noteTyping();
      break;
    case Action::Select:
      body_.insert(U'\n');
      noteTyping();
      break;
    case Action::Backspace:
      body_.backspace();
      noteTyping();
      break;
    case Action::Left:
      body_.left();
      break;
    case Action::Right:
      body_.right();
      break;
    case Action::Up:
      body_.up(writeCols_);
      break;
    case Action::Down:
      body_.down(writeCols_);
      break;
    case Action::Focus:
      body_.setCursor(k.index);
      break;
    case Action::Palette:
    case Action::Options:
      openWriteMenu();
      break;
    case Action::Back: {
      // One line goes back to the input line; more would be lost, so ask.
      const std::u32string text = body_.text();
      if (text.find(U'\n') == std::u32string::npos) closeWriter(text);
      else askDiscard();
      break;
    }
    default:
      break;
  }
}

void RoomScreen::reasonKey(const KeyEvent& k) {
  switch (k.action) {
    case Action::Char:
      input_.insert(k.ch);
      break;
    case Action::Backspace:
      input_.backspace();
      break;
    case Action::ClearLine:
      input_.clear();
      break;
    case Action::Left:
      input_.left();
      break;
    case Action::Right:
      input_.right();
      break;
    case Action::Focus:
      input_.setCursor(k.index);
      break;
    case Action::Select:
      chatSource().command(Command{CmdType::Flag, target_, input_.utf8()});
      reasonMode_ = false;
      input_.setText(savedInput_);
      log_.follow();
      break;
    case Action::Back:
      reasonMode_ = false;
      input_.setText(savedInput_);
      break;
    default:
      break;
  }
}

void RoomScreen::viewerKey(const KeyEvent& k) {
  switch (k.action) {
    case Action::Up:
      viewTop_ = std::max(0, viewTop_ - 1);
      break;
    case Action::Down:
      ++viewTop_;  // clamped in sync
      break;
    case Action::Left:
      if (view_ == View::Reader && viewLeft_ > 0) viewLeft_ = std::max(0, viewLeft_ - 8);
      else view_ = View::None;
      break;
    case Action::Right:
      viewLeft_ += 8;  // clamped in sync
      break;
    case Action::Back:
    case Action::Select:
      view_ = View::None;
      break;
    default:
      break;
  }
}

// ---- menus ----

void RoomScreen::openMenu(Menu m, std::u32string title, std::vector<ListItem> items) {
  slash_.close();
  menu_ = m;
  // A message's actions and their confirms are buttons on touch-only boards.
  if (m == Menu::Message || m == Menu::ConfirmDelete || m == Menu::ConfirmReport)
    box_.openButtons(std::move(title), std::move(items));
  else
    box_.open(std::move(title), std::move(items));
  view_ = View::Menu;
}

void RoomScreen::openRoomMenu() {
#if RC_FEAT_CMAIL
  if (dm_) {
#if RC_FEAT_PEOPLE
    menuKeys_ = {"write", "profile", "read", "close"};
    openMenu(Menu::Room, utf8ToU32("@" + partner_),
             {ListItem{U"Write more lines\u2026", U""}, ListItem{U"Profile", U""}, ListItem{U"Mark read", U""},
              ListItem{U"Close conversation", U""}});
#else
    menuKeys_ = {"write", "read", "close"};
    openMenu(Menu::Room, utf8ToU32("@" + partner_),
             {ListItem{U"Write more lines\u2026", U""}, ListItem{U"Mark read", U""},
              ListItem{U"Close conversation", U""}});
#endif
    return;
  }
#endif
  menuKeys_ = {"who", "mute", "unmute", "read", "leave"};
  std::vector<ListItem> items{ListItem{U"Who's here", U""}, ListItem{U"Mute\u2026", U""},
                              ListItem{U"Unmute\u2026", U""}, ListItem{U"Mark read", U""},
                              ListItem{U"Leave room", U""}};
  if (drawerDockable()) {
    const bool hidden = app().cfg.usersHidden;
    menuKeys_.insert(menuKeys_.begin() + 1, hidden ? "showusers" : "hideusers");
    items.insert(items.begin() + 1, ListItem{hidden ? U"Show user list" : U"Hide user list", U""});
  }
  menuKeys_.insert(menuKeys_.begin() + 1, "write");
  items.insert(items.begin() + 1, ListItem{U"Write more lines\u2026", U""});
  openMenu(Menu::Room, utf8ToU32("#" + slug_), std::move(items));
}

void RoomScreen::openPersonMenu(const std::string& name) {
  target_ = name;
  bool muted = isMuted(name);
#if RC_FEAT_PEOPLE
  menuKeys_ = {"mention", muted ? "unmute1" : "mute1", "profile"};
  openMenu(Menu::Person, utf8ToU32(name),
           {ListItem{U"Mention", U""}, ListItem{muted ? U"Unmute" : U"Mute", U""},
            ListItem{U"Profile", U""}});
#else
  menuKeys_ = {"mention", muted ? "unmute1" : "mute1"};
  openMenu(Menu::Person, utf8ToU32(name),
           {ListItem{U"Mention", U""}, ListItem{muted ? U"Unmute" : U"Mute", U""}});
#endif
}

void RoomScreen::openMessageMenu() {
  std::string id = log_.selectedId();
  CircMessage m;
  bool found = false, revealed = false;
  lockedChat().with([&](ChatState& s) {
    if (CircMessage* p = s.store.find(id)) {
      m = *p;
      found = true;
      revealed = s.revealed.count(id) > 0;
    }
  });
  if (!found) return;
  target_ = id;
  std::vector<ListItem> items;
  menuKeys_.clear();
  auto add = [&](const char32_t* label, const char* key, ItemTone tone = ItemTone::Normal) {
    items.push_back(ListItem{label, U"", tone});
    menuKeys_.push_back(key);
  };
  bool own = lower(m.username) == lower(self_);
  if (!m.deleted) {
    if (!own && !dm_) add(U"Reply", "reply");
    if (hasStyle(m, "spoiler") && !revealed) add(U"Reveal", "reveal");
    else if (hasStyle(m, "art") || m.content.size() > 200) add(U"Show full", "full");
    if (!firstUrl(m).empty()) add(U"Show link", "link");
#if RC_FEAT_PEOPLE
    if (!m.username.empty() && !dm_) add(U"Profile", "profile");
#endif
    // C-Mail has no report.
    if (own) {
      add(U"Delete", "delete", ItemTone::Error);
    } else if (!dm_) {
      add(U"Report", "report", ItemTone::Error);
    }
  }
  if (items.empty()) return;
  openMenu(Menu::Message, utf8ToU32(m.username.empty() ? std::string("message") : m.username),
           std::move(items));
}

void RoomScreen::menuKey(const KeyEvent& k) {
  switch (box_.key(k)) {
    case Overlay::Result::Picked:
      pickMenu();
      break;
    case Overlay::Result::Closed:
      view_ = under();
      break;
    case Overlay::Result::None:
      break;
  }
}

void RoomScreen::pickMenu() {
  int i = box_.selected();
  if (i < 0 || i >= int(menuKeys_.size())) return;
  const std::string key = menuKeys_[i];
  view_ = under();
  switch (menu_) {
    case Menu::Room:
      if (key == "write") {
        openWriter(input_.text());
      } else if (key == "who") {
        log_.follow();
        showUsers();
      } else if (key == "mute") {
        std::vector<ListItem> items;
        menuKeys_.clear();
        lockedChat().with([&](ChatState& s) {
          for (const auto& p : visiblePresence(s.presence, nowEpochMs(), s.cadence.staleAfterMs)) {
            if (lower(p.username) == lower(self_) || isMuted(p.username)) continue;
            items.push_back(ListItem{utf8ToU32(p.username), U""});
            menuKeys_.push_back(p.username);
          }
        });
        if (items.empty()) ui::banner("Nobody here to mute", false);
        else openMenu(Menu::MutePick, U"mute who?", std::move(items));
      } else if (key == "unmute") {
        std::vector<ListItem> items;
        menuKeys_.clear();
        for (const auto& n : muted_) {
          items.push_back(ListItem{utf8ToU32(n), U""});
          menuKeys_.push_back(n);
        }
        if (items.empty()) ui::banner("Nobody muted in this room", false);
        else openMenu(Menu::UnmutePick, U"unmute who?", std::move(items));
      } else if (key == "read") {
        chatSource().command(Command{CmdType::MarkRead, slug_});
        lastMarkRead_ = nowEpochMs();
      } else if (key == "hideusers" || key == "showusers") {
        setUsersHidden(key == "hideusers");
      } else if (key == "leave") {
        router::go(router::Id::RoomList);
#if RC_FEAT_CMAIL
      } else if (key == "close") {
        router::go(router::Id::CmailList);
#endif
#if RC_FEAT_PEOPLE
      } else if (key == "profile") {
        if (!partner_.empty()) people::openProfile(partner_);
#endif
      }
      break;
    case Menu::MutePick:
    case Menu::UnmutePick:
      if (app().conn == 0) {
        ui::banner("Offline: not sent", true);
        break;
      }
      chatSource().command(
          Command{CmdType::Send, slug_, (menu_ == Menu::MutePick ? "/mute " : "/unmute ") + key});
      break;
    case Menu::Person:
      if (key == "mention") {
        insertText(utf8ToU32("@" + target_ + " "));
        setDrawer(false);
        ui::showKeyboard();
#if RC_FEAT_PEOPLE
      } else if (key == "profile") {
        people::openProfile(target_);
#endif
      } else if (app().conn == 0) {
        ui::banner("Offline: not sent", true);
      } else {
        chatSource().command(Command{CmdType::Send, slug_,
                                     (key == "mute1" ? "/mute " : "/unmute ") + target_});
      }
      break;
    case Menu::Message: {
      CircMessage m;
      bool found = lockedChat().with([&](ChatState& s) {
        CircMessage* p = s.store.find(target_);
        if (p) m = *p;
        return p != nullptr;
      });
      if (!found) break;
      if (key == "reply") {
        insertText(utf8ToU32("@" + m.username + " "));
        log_.follow();
        ui::showKeyboard();
      } else if (key == "reveal") {
        lockedChat().with([&](ChatState& s) { s.revealed.insert(target_); });
        relayout_ = true;
      } else if (key == "full") {
        openReader(m);
      } else if (key == "link") {
        openLink(firstUrl(m));
#if RC_FEAT_PEOPLE
      } else if (key == "profile") {
        people::openProfile(m.username);
#endif
      } else if (key == "delete") {
        menuKeys_ = {"cancel", "delete"};
        openMenu(Menu::ConfirmDelete, U"delete this message?",
                 {ListItem{U"Cancel", U""}, ListItem{U"Delete", U"", ItemTone::Error}});
      } else if (key == "report") {
        menuKeys_ = {"cancel", "report"};
        openMenu(Menu::ConfirmReport, U"report this message?",
                 {ListItem{U"Cancel", U""}, ListItem{U"Report\u2026", U"", ItemTone::Error}});
      }
      break;
    }
    case Menu::ConfirmDelete:
      if (key == "delete") {
        chatSource().command(Command{CmdType::Delete, target_});
        log_.follow();
      }
      break;
    case Menu::Write:
      if (key == "send") sendWritten();
      else askDiscard();
      break;
    case Menu::ConfirmDiscard:
      if (key == "discard") {
        closeWriter();
        stopTyping();
      }
      break;
    case Menu::ConfirmReport:
      if (key == "report") {
        savedInput_ = input_.text();
        input_.clear();
        reasonMode_ = true;
      }
      break;
  }
}

// ---- viewers ----

void RoomScreen::openReader(const CircMessage& m) {
  viewLines_.clear();
  std::string art;
  if (hasStyle(m, "art") && base64Decode(m.content, art)) {
    std::u32string a = utf8ToU32(art);
    size_t start = 0;
    while (start <= a.size()) {
      size_t nl = a.find(U'\n', start);
      if (nl == std::u32string::npos) nl = a.size();
      std::u32string line = a.substr(start, nl - start);
      if (!line.empty() && line.back() == U'\r') line.pop_back();
      viewLines_.push_back(line);
      start = nl + 1;
    }
  } else {
    viewLines_.push_back(utf8ToU32(m.content));
  }
  wrapView_ = art.empty();
  viewTop_ = viewLeft_ = 0;
  view_ = View::Reader;
}

void RoomScreen::openLink(const std::string& url) {
  link_.open(url);
  view_ = View::Link;
}

// ---- events ----

void RoomScreen::onEvent(const Event& e) {
  switch (e.type) {
    case EvtType::SendDone:
      if (!e.ok) {
        // Put the text back so nothing typed is lost.
        if (writing_ && !pending_.empty()) {
          // Another message is being written: the unsent one goes above it.
          openWriter(pending_ + U"\n" + body_.text());
        } else if (pending_.find(U'\n') != std::u32string::npos) {
          closeOverlays();
          const std::u32string rest = input_.text();
          openWriter(pending_);
          input_.setText(rest);
        } else if (!pending_.empty()) {
          std::u32string rest = input_.text();
          input_.setText(pending_ + rest);
        }
        ui::banner(e.text.empty() ? std::string("Not sent") : e.text, true);
      }
      pending_.clear();
      relayout_ = true;
      break;
    case EvtType::OlderLoaded:
      olderAsked_ = false;
      relayout_ = true;
      break;
    case EvtType::RoomChanged:
      relayout_ = true;
      break;
    default:
      break;
  }
}

// ---- drawing ----

LayoutOptions RoomScreen::logOptions(const std::string& self, const std::set<std::string>& revealed) const {
  LayoutOptions o;
  // Every text size lays messages out as Compact does: a time on each
  // message and a divider per day.
  o.size = TextSize::Compact;
  // Wrapped lines start under the nick at every size.
  o.indentToNick = true;
  o.cols = cols_;
  o.selfUsername = self;
  o.muted = &muted_;
  o.revealed = &revealed;
  o.theme = theme_;
  o.style = style_;
  return o;
}

// "sending…" and the text, under the log until SendDone.
std::vector<DisplayLine> RoomScreen::pendingLines() const {
  std::vector<DisplayLine> lines;
  if (pending_.empty()) return lines;
  for (const auto& w : wrapText(U"sending\u2026 " + pending_, cols_, cols_)) {
    DisplayLine l;
    l.spans.push_back({w, theme_->dim});
    lines.push_back(std::move(l));
  }
  return lines;
}

void RoomScreen::fillLog(const std::string& first, const std::string& last, const LogView::Out& out) {
  if (!first.empty()) {
    lockedChat().with([&](ChatState& s) {
      const auto& msgs = s.store.messages();
      size_t a = msgs.size(), b = msgs.size();
      for (size_t i = 0; i < msgs.size(); ++i) {
        if (msgs[i].id == first) a = i;
        if (!last.empty() && msgs[i].id == last) b = i + 1;
      }
      if (a < b) layoutRoomEach(msgs, logOptions(s.self, s.revealed), a, b, out);
    });
  }
  if (last.empty())
    for (auto& l : pendingLines()) out(std::move(l));
}


RoomScreen::Frame RoomScreen::refresh(const Theme& t, int logCols, bool shown, bool sameTheme) {
  const int64_t now = nowEpochMs();
  Frame f;
  bool markRead = false;
  // Never send a command while holding the chat lock: a source may take it.
  lockedChat().with([&](ChatState& s) {
    auto people = visiblePresence(s.presence, now, s.cadence.staleAfterMs);
    f.online = int(people.size());
    if (shown) drawer_.setPeople(std::move(people), now, s.cadence.idleAfterMs);
    self_ = s.self;
    drawer_.setSelf(s.self);
    // A flag going stale produces no event, so this is re-checked each frame.
    if (dm_) f.typers = typingNames(s.typing, s.self, now, s.typingCadence.staleAfterMs);
    std::string roomId;
    for (const auto& r : s.rooms)
      if (r.slug == slug_) roomId = r.id;
    std::set<std::string> muted;
    for (const std::string& key : {slug_, roomId}) {
      auto it = s.muted.find(key);
      if (!key.empty() && it != s.muted.end()) muted.insert(it->second.begin(), it->second.end());
    }
    if (muted != muted_) {
      muted_ = std::move(muted);
      relayout_ = true;
    }
    // Mark read while the newest messages are on screen.
    if (log_.following() && view_ == View::None && !s.store.messages().empty()) {
      int64_t newest = s.store.newestTimestamp();
      auto it = s.readAt.find(slug_);
      bool behind = it == s.readAt.end() || newest > it->second;
      if (behind && now - lastMarkRead_ >= kMarkReadMs) {
        lastMarkRead_ = now;
        s.readAt[slug_] = newest;
        markRead = true;
      }
    }
    if (!relayout_ && s.store.version() == version_ && logCols == cols_ && sameTheme &&
        app().cfg.chatStyle == style_)
      return;
    relayout_ = false;
    style_ = app().cfg.chatStyle;
    theme_ = &t;
    version_ = s.store.version();
    cols_ = logCols;
    // Only which message each line belongs to is kept: the log lays out
    // just what is on screen when it draws.
    const LayoutOptions o = logOptions(s.self, s.revealed);
    log_.beginLines(
        [this](const std::string& first, const std::string& last, const LogView::Out& out) {
          fillLog(first, last, out);
        },
        !RC_LOW_MEM);
    layoutRoomEach(s.store.messages(), o, 0, s.store.size(), [&](DisplayLine&& l) { log_.addLine(l); });
    for (auto& l : pendingLines()) log_.addLine(l);
    log_.endLines();

  });

  if (markRead) chatSource().command(Command{CmdType::MarkRead, slug_});
  return f;
}

void RoomScreen::hints(bool drawer, bool docked, bool offline, const char32_t*& hint,
                       const char32_t*& touch) const {
  if (spell_.visible()) {
    hint = U"\u2190\u2192 spelling  \u25CF keep";
    touch = U"tap a spelling, or keep typing";
  } else if (reasonMode_) {
    hint = U"type a reason (optional)  \u25CF report  back: cancel";
    touch = U"type a reason (optional)  enter: report";
  } else if (slash_.isOpen()) {
    hint = U"\u2191\u2193 pick  \u25CF fill in  back: close";
    touch = U"tap a command, or keep typing";
  } else if (view_ == View::Menu) {
    hint = U"\u2191\u2193 pick  \u25CF choose  back: close";
    touch = U"tap: choose  outside: close";
  } else if (writing_) {
    hint = U"\u25CF new line  \u2191\u2193 lines  ctrl send  back: close";
    touch = U"\u25CF new line  \u22ef send  \u2039 close";
  } else if (drawer) {
    hint = docked ? U"\u2191\u2193 pick  \u25CF menu  \u2192 hide  \u2190 chat"
                  : U"\u2191\u2193 pick  \u25CF menu  \u2190 close";
    touch = U"tap a name for actions";
  } else if (!log_.following()) {
    hint = U"\u25CF actions  \u2193 back to typing";
    touch = U"tap the line to type  tap a message for actions";
  } else if (offline) {
    hint = U"offline: reading only";
    touch = U"offline: reading only";
  } else if (dm_) {
    hint = U"\u25CF send  \u2191\u2193 scroll  / cmds";
    touch = U"tap the line to type  tap a message for actions";
  } else {
    hint = U"\u25CF send  \u2191\u2193 scroll  \u2192 who's here  / cmds";
    touch = U"tap the line to type  tap a message for actions";
  }
}

// ---- LVGL ----

void RoomScreen::build(lv_obj_t* root) {
  v_.make(root);
  v_->root_ = root;
  v_->text_.create(root);
  v_->body_ = lvui::plainBox(root);
  v_->logView_.create(v_->body_);
  v_->drawerView_.create(v_->body_);
  v_->navView_.create(v_->body_);
  v_->readerBox_ = nullptr;  // made when the reader first opens, at this place
  v_->readerIndex_ = static_cast<int32_t>(lv_obj_get_child_count(root));
  v_->qrView_.create(root);
  v_->spellView_.create(root);
  v_->inputView_.create(root);
  v_->hint_.create(root);
  v_->status_.create(root);
  v_->menuView_.create(root);
  themeSerial_ = ~0u;
  sync();
}

void RoomScreen::update(int64_t nowMs) {
  // Keys and events (a new message, presence, typing: each posts one) reach
  // the gate through ui::inputSeq(); what ages (typing and presence going
  // stale, the mark read) is caught by its once-a-second refresh.
  const auto& c = app().cfg;
  if (v_->gate_.due(v_->root_, nowMs,
                {int64_t(app().conn), int64_t(view_), int64_t(reasonMode_), int64_t(c.drawerOpen),
                 int64_t(c.usersHidden), int64_t(log_.following())}))
    sync();
}

void RoomScreen::syncReader(const Theme& t) {
  const int cols = v_->text_.cols(), bottom = v_->text_.rows() - 1;
  std::vector<std::u32string> rows = wrapView_ ? wrapText(viewLines_[0], cols - 2, cols - 2) : viewLines_;
  const int avail = bottom - 1;
  const int maxTop = std::max(0, int(rows.size()) - avail);
  viewTop_ = std::min(viewTop_, maxTop);
  int widest = 0;
  for (const auto& l : rows) widest = std::max(widest, int(l.size()));
  const int textCols = cols - 1;  // the last column holds the scroll bar
  viewLeft_ = std::min(viewLeft_, std::max(0, widest - textCols));
  for (int i = 0; i < avail && viewTop_ + i < int(rows.size()); ++i) {
    const auto& line = rows[viewTop_ + i];
    if (int(line.size()) > viewLeft_)
      v_->text_.line(0, 1 + i, std::u32string_view(line).substr(viewLeft_), t.fg, textCols);
  }
  if (!v_->readerBox_) {
    v_->readerBox_ = lvui::plainBox(v_->root_);
    lv_obj_move_to_index(v_->readerBox_, v_->readerIndex_);
    v_->readerBar_.create(v_->readerBox_);
  }
  placeCells(v_->readerBox_, 0, 1, cols, bottom);
  v_->readerBar_.sync(cols * v_->text_.cell().w, v_->text_.cell(), avail, int(rows.size()), avail, viewTop_);
  syncHint(v_->hint_, U"\u2191\u2193\u2190\u2192 scroll  back: close", U"swipe to scroll  \u2039 close");
}

void RoomScreen::syncWriter(const Theme& t) {
  const int cols = v_->text_.cols(), rows = v_->text_.rows();
  writeCols_ = cols - TextArea::kBarCols;
  if (!v_->writeView_.obj()) {
    v_->writeView_.create(v_->root_);
    lv_obj_move_to_index(v_->writeView_.obj(), v_->readerIndex_);
  }
  lvui::setHidden(v_->writeView_.obj(), false);
  const std::string count = std::to_string(body_.utf8().size()) + "/" + std::to_string(kMessageMaxBytes);
  v_->text_.line(std::max(0, cols - int(count.size())), 1, count, t.dim);
  placeCells(v_->writeView_.obj(), 0, 2, cols, std::max(3, rows - 1));
  v_->writeView_.sync(body_, view_ == View::Write);
  const lvui::Cell c = v_->text_.cell();
  v_->menuView_.setPlace(OverlayPlace::Centre, rows * c.h, 0, 0);
  const char32_t* hint;
  const char32_t* touch;
  hints(false, false, false, hint, touch);
  syncHint(v_->hint_, hint, touch);
}

void RoomScreen::sync() {
  const Theme& t = lvui::currentTheme();
  const int cols = v_->text_.cols();
  const int inputRows = std::max(board::roomInputRows(), 1);
  const int inputRow = v_->text_.rows() - 1 - inputRows;
  int logBottom = inputRow;
  const bool drawer = drawerOpen();
  const bool docked = drawerDocked();
  const bool shown = drawer || docked;
  const int nav = shown ? 0 : sideNavWidth(v_->text_);
  const int reserve = shown ? Drawer::width(cols, docked) : nav;
  const int logCols = std::max(1, cols - reserve - LogView::kBarCols);
  // The lines bake the theme's colours: lvui's theme is one object, so its
  // serial tells a change.
  const bool sameTheme = &t == theme_ && lvui::themeSerial() == themeSerial_;
  themeSerial_ = lvui::themeSerial();
  const Frame f = refresh(t, logCols, shown, sameTheme);

  syncStatus(v_->status_, utf8ToU32(dm_ ? "@" + partner_ : "#" + slug_), dm_ ? -1 : f.online, true);
  const bool typing = view_ != View::Link && view_ != View::Reader && !writing_;
  lvui::setHidden(v_->body_, !typing);
  lvui::setHidden(v_->inputView_.obj(), !typing);
  lvui::setHidden(v_->readerBox_, view_ != View::Reader);
  if (view_ != View::Link) lvui::setHidden(v_->qrView_.obj(), true);
  v_->text_.begin();

  if (view_ == View::Link) {
    lvui::setHidden(v_->spellView_.obj(), true);
    link_.sync(v_->text_, v_->qrView_, v_->hint_);
    v_->text_.end();
    v_->menuView_.sync(box_);
    return;
  }
  if (!writing_ && v_->writeView_.obj()) lvui::setHidden(v_->writeView_.obj(), true);
  if (writing_) {
    lvui::setHidden(v_->spellView_.obj(), true);
    syncWriter(t);
    v_->text_.end();
    v_->menuView_.sync(box_);
    return;
  }
  if (view_ == View::Reader) {
    lvui::setHidden(v_->spellView_.obj(), true);
    syncReader(t);
    v_->text_.end();
    v_->menuView_.sync(box_);
    return;
  }

  if (!f.typers.empty()) {
    // One row above the input for "name is typing…".
    --logBottom;
    std::string who = f.typers[0];
    for (size_t i = 1; i < f.typers.size(); ++i) who += ", " + f.typers[i];
    v_->text_.line(1, logBottom, who + " is typing\u2026", t.dim);
  }
  v_->text_.end();
#if RC_FEAT_SPELL
  if (spell_.visible() && view_ == View::None && !reasonMode_) {
    --logBottom;
    placeCells(v_->spellView_.obj(), 0, logBottom, cols, logBottom + 1);
    v_->spellView_.sync(spell_);
  } else {
    lvui::setHidden(v_->spellView_.obj(), true);
  }
#else
  lvui::setHidden(v_->spellView_.obj(), true);
#endif
  placeCells(v_->body_, 0, 1, cols, logBottom);
  placeCells(v_->logView_.obj(), 0, 0, cols - reserve, logBottom - 1);
  v_->logView_.sync(log_);
  lvui::setHidden(v_->drawerView_.obj(), !shown);
  if (shown) {
    v_->drawerView_.setDocked(docked);
    v_->drawerView_.sync(drawer_);
  }
  v_->navView_.sync(nav, 0, logBottom - 1, cols);

  const lvui::Cell c = v_->text_.cell();
  v_->menuView_.setPlace(OverlayPlace::BottomRight, logBottom * c.h, reserve * c.w, 1 * c.h);
  v_->menuView_.sync(slash_.isOpen() ? slash_ : box_);

  const bool offline = app().conn == 0;
  input_.setDisabled(offline || view_ != View::None);
  input_.setEmojiButton(RC_FEAT_EMOJI != 0);
  placeCells(v_->inputView_.obj(), 0, inputRow, cols, inputRow + inputRows);
  v_->inputView_.setRows(inputRows);
  v_->inputView_.sync(input_, reasonMode_ ? U"reason> " : U"> ");

  const char32_t* hint;
  const char32_t* touch;
  hints(drawer, docked, offline, hint, touch);
  syncHint(v_->hint_, hint, touch);
}

}  // namespace rc
