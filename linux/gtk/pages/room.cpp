// SPDX-License-Identifier: GPL-3.0-or-later
// A cIRC room or a C-Mail conversation (src/screens/room.cpp): the log laid
// out by lib/core's layoutRoomEach, who's here, the input line with slash
// commands, and the room, message and person menus.
#include <algorithm>
#include <cctype>
#include <ctime>
#include <memory>
#include <set>

#include "app/app_state.h"
#include "chat/chat_source.h"
#include "chat/message_draft.h"
#include "chat/presence.h"
#include "chat/typing.h"
#include "gapp.h"
#include "store/locked_chat.h"
#include "ui/widgets/palette.h"
#include "ui/wrap.h"
#include "util/base64.h"
#include "util/utf8.h"
#include "views.h"

using namespace rc;

namespace gapp {
namespace {

constexpr int64_t kMarkReadMs = 10000;

std::string lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

bool hasStyle(const CircMessage& m, const char* s) {
  return std::find(m.styles.begin(), m.styles.end(), s) != m.styles.end();
}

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

// Shared with the Feed's pages: asks before opening a link in the browser.
void openLinkAsk(const std::string& url) {
  if (url.empty()) return;
  if (!confirm("Open this link in your browser?\n\n" + url, "Open")) return;
  GError* err = nullptr;
  if (!gtk_show_uri_on_window(window(), url.c_str(), GDK_CURRENT_TIME, &err)) {
    banner(err ? err->message : "Couldn't open the link", true);
    if (err) g_error_free(err);
  }
}

namespace {

class RoomPage : public Page {
 public:
  RoomPage(const std::string& arg, const std::string&, bool dm) : dm_(dm) {
    slug_ = arg.empty() && !dm_ ? std::string("cyberspace") : arg;
    root_ = vbox(0);
    GtkWidget* mid = log_.widget();
    if (!dm_) {
      GtkWidget* side = vbox(0);
      addClass(side, "mc-side");
      addClass(side, "mc-users");
      whoLbl_ = label("", "dim", false);
      gtk_widget_set_margin_start(whoLbl_, 8);
      gtk_box_pack_start(GTK_BOX(side), whoLbl_, FALSE, FALSE, 2);
      gtk_box_pack_start(GTK_BOX(side), people_.widget(), TRUE, TRUE, 0);
      gtk_widget_set_size_request(side, 200, -1);
      people_.setEmptyText("Nobody here");
      people_.onActivate = [this](const Row& r) { personMenu(r.key, nullptr); };
      people_.onMenu = [this](const Row& r, const GdkEvent* ev) { personMenu(r.key, ev); };
      // Docked beside the log while there's room for both; narrower, a
      // handle at the right edge slides it out over the log.
      users_ = std::make_unique<SlidePanel>(log_.widget(), side, SlidePanel::Edge::Right, 600,
                                            "\u2039 users");
      mid = users_->widget();
    }
    gtk_box_pack_start(GTK_BOX(root_), mid, TRUE, TRUE, 0);

    hint_ = label("", "dim", true);
    gtk_widget_set_margin_start(hint_, 8);
    gtk_box_pack_start(GTK_BOX(root_), hint_, FALSE, FALSE, 0);

    GtkWidget* in = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(in), 4);
    entry_ = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(entry_), 8);
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_), dm_ ? "Write a C-Mail\u2026" : "Say something\u2026 (/ for commands)");
    gtk_box_pack_start(GTK_BOX(in), entry_, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(in), button("Send", [this] { send(); }), FALSE, FALSE, 0);
    menuBtn_ = button("\u22ef", [this] { roomMenu(nullptr); });
    gtk_widget_set_tooltip_text(menuBtn_, dm_ ? "Conversation menu" : "Room menu");
    gtk_box_pack_start(GTK_BOX(in), menuBtn_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), in, FALSE, FALSE, 0);

    onActivate(entry_, [this] { send(); });
    g_signal_connect(entry_, "changed", G_CALLBACK(+[](GtkEditable*, gpointer p) {
                       static_cast<RoomPage*>(p)->changed();
                     }),
                     this);
    g_signal_connect(entry_, "key-press-event", G_CALLBACK(+[](GtkWidget*, GdkEventKey* k, gpointer p) -> gboolean {
                       return static_cast<RoomPage*>(p)->entryKey(k);
                     }),
                     this);
    log_.onCols = [this] { relayout_ = true; };
    log_.onTop = [this] {
      if (olderAsked_) return;
      const bool more = lockedChat().with([](ChatState& s) { return !s.noOlder; });
      if (!more) return;
      olderAsked_ = true;
      chatSource().command(Command{CmdType::LoadOlder});
    };
    log_.onClick = [this](const std::string& id, const GdkEvent* ev) { messageMenu(id, ev); };
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override {
    if (dm_) return "C-Mail @" + partner_;
    return "#" + slug_ + (online_ >= 0 ? "  \u00b7 " + std::to_string(online_) + " online" : "");
  }
  GtkWidget* focusWidget() override { return entry_; }

  void show() override {
    version_ = UINT32_MAX;
    relayout_ = true;
    olderAsked_ = false;
    lastMarkRead_ = 0;
    if (dm_) {
      partner_ = lockedChat().with([&](ChatState& s) {
        for (const auto& c : s.conversations)
          if (c.id == slug_) return c.partner;
        return std::string("?");
      });
      chatSource().command(Command{CmdType::OpenConversation, slug_});
    } else {
      setOpenRoom(slug_);
      chatSource().command(Command{CmdType::OpenRoom, slug_});
      if (!app().cfg.usersHidden) chatSource().command(Command{CmdType::OpenPresence});
      users_->setEnabled(!app().cfg.usersHidden);
    }
    retitle();
  }

  void hide() override {
    pending_.clear();
    stopTyping();
    if (!dm_) setOpenRoom("");
    chatSource().command(Command{CmdType::CloseRoom});
  }

  void restyle() override {
    relayout_ = true;
    log_.restyle();
  }

  void onEvent(const Event& e) override {
    switch (e.type) {
      case EvtType::SendDone:
        if (!e.ok) {
          if (!pending_.empty()) {
            const std::string rest = entryText(entry_);
            gtk_entry_set_text(GTK_ENTRY(entry_), (pending_ + rest).c_str());
            gtk_editable_set_position(GTK_EDITABLE(entry_), -1);
          }
          banner(e.text.empty() ? std::string("Not sent") : e.text, true);
        }
        pending_.clear();
        relayout_ = true;
        break;
      case EvtType::OlderLoaded:
        olderAsked_ = false;
        relayout_ = true;
        break;
      case EvtType::RoomChanged:
      case EvtType::TypingChanged:
        relayout_ = true;
        break;
      case EvtType::ConversationsUpdated:
        if (dm_ && partner_ == "?") show();
        break;
      default:
        break;
    }
  }

  void tick(int64_t now) override {
    bool markRead = false;
    std::vector<PresenceEntry> people;
    std::vector<std::string> typers;
    std::vector<DisplayLine> lines;
    bool laid = false;
    const Theme& th = currentTheme();
    lockedChat().with([&](ChatState& s) {
      people = visiblePresence(s.presence, now, s.cadence.staleAfterMs);
      idleAfter_ = s.cadence.idleAfterMs;
      self_ = s.self;
      if (dm_) typers = typingNames(s.typing, s.self, now, s.typingCadence.staleAfterMs);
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
      if (log_.atBottom() && !s.store.messages().empty()) {
        const int64_t newest = s.store.newestTimestamp();
        auto it = s.readAt.find(slug_);
        const bool behind = it == s.readAt.end() || newest > it->second;
        if (behind && now - lastMarkRead_ >= kMarkReadMs) {
          lastMarkRead_ = now;
          s.readAt[slug_] = newest;
          markRead = true;
        }
      }
      if (!relayout_ && s.store.version() == version_ && log_.cols() == cols_ &&
          app().cfg.chatStyle == style_)
        return;
      relayout_ = false;
      laid = true;
      version_ = s.store.version();
      cols_ = log_.cols();
      style_ = app().cfg.chatStyle;
      LayoutOptions o;
      o.size = TextSize::Compact;
      o.indentToNick = true;
      o.cols = cols_;
      o.selfUsername = s.self;
      o.muted = &muted_;
      o.revealed = &s.revealed;
      o.theme = &th;
      o.style = style_;
      layoutRoomEach(s.store.messages(), o, 0, s.store.size(),
                     [&](DisplayLine&& l) { lines.push_back(std::move(l)); });
    });
    if (markRead) chatSource().command(Command{CmdType::MarkRead, slug_});
    if (laid) {
      if (!pending_.empty())
        for (const auto& w : wrapText(U"sending\u2026 " + utf8ToU32(pending_), cols_, cols_)) {
          DisplayLine l;
          l.spans.push_back({w, th.dim});
          lines.push_back(std::move(l));
        }
      log_.setLines(std::move(lines));
    }
    if (!dm_) {
      const int online = int(people.size());
      if (online != online_) {
        online_ = online;
        retitle();
      }
      std::vector<Row> rows;
      for (const auto& p : people) {
        Row r;
        r.key = p.username;
        r.text = p.username;
        r.dim = isIdle(p, now, idleAfter_);
        r.badge = p.isChatAdmin ? "admin" : "";
        if (muted_.count(lower(p.username))) r.badge = "muted";
        rows.push_back(std::move(r));
      }
      people_.setRows(std::move(rows));
      gtk_label_set_text(GTK_LABEL(whoLbl_), (std::to_string(online) + " here").c_str());
      users_->setHandleText("\u2039 " + std::to_string(online) + " here");
    }
    updateHint(typers);
  }

 private:
  void updateHint(const std::vector<std::string>& typers) {
    std::string h;
    const std::string text = entryText(entry_);
    if (!text.empty() && text[0] == '/' && text.find(' ') == std::string::npos) {
      const auto matches = paletteMatches(dm_ ? PaletteKind::Cmail : PaletteKind::Circ, utf8ToU32(text));
      for (size_t i = 0; i < matches.size() && i < 6; ++i) {
        if (!h.empty()) h += "   ";
        h += u32ToUtf8(matches[i]->label) + " " + u32ToUtf8(matches[i]->hint);
      }
      if (!matches.empty()) h += "   (Tab completes)";
    } else if (!typers.empty()) {
      for (size_t i = 0; i < typers.size(); ++i) h += (i ? ", @" : "@") + typers[i];
      h += typers.size() == 1 ? " is typing\u2026" : " are typing\u2026";
    } else if (app().conn == 0) {
      h = "Offline";
    }
    if (h != hint_text_) {
      hint_text_ = h;
      gtk_label_set_text(GTK_LABEL(hint_), h.c_str());
      gtk_widget_set_visible(hint_, !h.empty());
    }
  }

  gboolean entryKey(GdkEventKey* k) {
    noteInput();
    if (k->keyval == GDK_KEY_Tab) {
      const std::string text = entryText(entry_);
      if (!text.empty() && text[0] == '/' && text.find(' ') == std::string::npos) {
        const auto matches = paletteMatches(dm_ ? PaletteKind::Cmail : PaletteKind::Circ, utf8ToU32(text));
        if (!matches.empty() && matches.front()->label == U"/art") {
          writeLines("/art\n");
          return TRUE;
        }
        if (!matches.empty()) {
          const std::time_t t = std::time(nullptr);
          std::tm tm{};
          localtime_r(&t, &tm);
          const std::string ins = u32ToUtf8(paletteInsert(*matches.front(), t > 1700000000 ? &tm : nullptr));
          gtk_entry_set_text(GTK_ENTRY(entry_), ins.c_str());
          gtk_editable_set_position(GTK_EDITABLE(entry_), -1);
        }
        return TRUE;
      }
    }
    if (k->keyval == GDK_KEY_Page_Up || k->keyval == GDK_KEY_Page_Down) {
      GtkAdjustment* a = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(log_.widget()));
      const double step = gtk_adjustment_get_page_size(a) * 0.9;
      gtk_adjustment_set_value(a, gtk_adjustment_get_value(a) + (k->keyval == GDK_KEY_Page_Up ? -step : step));
      return TRUE;
    }
    if (k->keyval == GDK_KEY_Menu) {
      roomMenu(nullptr);
      return TRUE;
    }
    return FALSE;
  }

  void changed() {
    if (!dm_) return;
    if (entryText(entry_).empty()) {
      stopTyping();
      return;
    }
    if (app().conn == 0) return;
    const int64_t now = nowEpochMs();
    const int64_t beat = lockedChat().with([](ChatState& s) { return s.typingCadence.heartbeatMs; });
    if (typingOn_ && now - lastTypingPost_ < beat) return;
    typingOn_ = true;
    lastTypingPost_ = now;
    chatSource().command(Command{CmdType::Typing, slug_, "", 1});
  }

  void stopTyping() {
    if (!dm_ || !typingOn_) return;
    typingOn_ = false;
    lastTypingPost_ = 0;
    if (app().conn != 0) chatSource().command(Command{CmdType::Typing, slug_, "", 0});
  }

  void send() {
    const std::string text = entryText(entry_);
    if (text.find_first_not_of(" \t") == std::string::npos) return;
    sendText(text);
  }

  // The entry keeps its text when this refuses.
  void sendText(const std::string& text) {
    if (app().conn == 0) {
      banner("Offline: not sent", true);
      return;
    }
    if (!pending_.empty()) {
      banner("Still sending\u2026", true);
      return;
    }
    stopTyping();
    pending_ = text;
    gtk_entry_set_text(GTK_ENTRY(entry_), "");
    log_.scrollToBottom();
    relayout_ = true;
    chatSource().command(Command{CmdType::Send, slug_, text});
  }

  // A message of several lines. Cancel, or a send refused here, puts the
  // text in the entry (which shows its line breaks), so none of it is lost.
  void writeLines(std::string text) {
    const bool ok = askText(dm_ ? "Write to @" + partner_ : "Write to #" + slug_,
                            "At most 10 lines (art: 25 under /art, 80 columns)", text, false, true);
    const char* err = ok ? messageError(text) : nullptr;
    if (err) banner(err, true);
    gtk_entry_set_text(GTK_ENTRY(entry_), text.c_str());
    gtk_editable_set_position(GTK_EDITABLE(entry_), -1);
    if (ok && !err) sendText(messageToSend(text));
  }

  void insertText(const std::string& s) {
    gint pos = gtk_editable_get_position(GTK_EDITABLE(entry_));
    gtk_editable_insert_text(GTK_EDITABLE(entry_), s.c_str(), int(s.size()), &pos);
    gtk_editable_set_position(GTK_EDITABLE(entry_), pos);
    gtk_widget_grab_focus(entry_);
    gtk_editable_select_region(GTK_EDITABLE(entry_), pos, pos);
  }

  void sendCommand(const std::string& text) {
    if (app().conn == 0) {
      banner("Offline: not sent", true);
      return;
    }
    chatSource().command(Command{CmdType::Send, slug_, text});
  }

  void roomMenu(const GdkEvent* ev) {
    std::vector<MenuItem> items;
    items.push_back({"Write more lines\u2026", [this] { writeLines(entryText(entry_)); }});
    if (dm_) {
      const std::string partner = partner_;
      items.push_back({"Profile", [partner] {
                         if (!partner.empty() && partner != "?") go(PageId::Profile, partner);
                       }});
      items.push_back({"Mark read", [this] {
                         chatSource().command(Command{CmdType::MarkRead, slug_});
                         lastMarkRead_ = nowEpochMs();
                       }});
      items.push_back({"Close conversation", [] { back(); }});
    } else {
      const bool hidden = app().cfg.usersHidden;
      items.push_back({hidden ? "Show user list" : "Hide user list", [this, hidden] { setUsersHidden(!hidden); }});
      items.push_back({"Mute\u2026", [this] { mutePick(true); }});
      items.push_back({"Unmute\u2026", [this] { mutePick(false); }});
      items.push_back({"Mark read", [this] {
                         chatSource().command(Command{CmdType::MarkRead, slug_});
                         lastMarkRead_ = nowEpochMs();
                       }});
      items.push_back({"Leave room", [] { back(); }});
    }
    popupMenu(items, menuBtn_, ev);
  }

  void setUsersHidden(bool hide) {
    app().cfg.usersHidden = hide;
    settings::saveUiPrefs(app().cfg);
    users_->setEnabled(!hide);
    chatSource().command(Command{hide ? CmdType::ClosePresence : CmdType::OpenPresence});
  }

  void mutePick(bool mute) {
    std::vector<std::string> names;
    if (mute) {
      const int64_t now = nowEpochMs();
      lockedChat().with([&](ChatState& s) {
        for (const auto& p : visiblePresence(s.presence, now, s.cadence.staleAfterMs)) {
          if (lower(p.username) == lower(self_) || muted_.count(lower(p.username))) continue;
          names.push_back(p.username);
        }
      });
      if (names.empty()) return banner("Nobody here to mute", false);
    } else {
      names.assign(muted_.begin(), muted_.end());
      if (names.empty()) return banner("Nobody muted in this room", false);
    }
    const int i = choose(mute ? "Mute who?" : "Unmute who?", names);
    if (i < 0) return;
    sendCommand((mute ? "/mute " : "/unmute ") + names[i]);
  }

  void personMenu(const std::string& name, const GdkEvent* ev) {
    const bool muted = muted_.count(lower(name)) > 0;
    popupMenu({{"Mention", [this, name] { insertText("@" + name + " "); }},
               {muted ? "Unmute" : "Mute", [this, name, muted] {
                  sendCommand((muted ? "/unmute " : "/mute ") + name);
                }},
               {"Profile", [name] { go(PageId::Profile, name); }}},
              ev ? nullptr : people_.widget(), ev);
  }

  void messageMenu(const std::string& id, const GdkEvent* ev) {
    CircMessage m;
    bool found = false, revealed = false;
    lockedChat().with([&](ChatState& s) {
      if (CircMessage* p = s.store.find(id)) {
        m = *p;
        found = true;
        revealed = s.revealed.count(id) > 0;
      }
    });
    if (!found || m.deleted) return;
    std::vector<MenuItem> items;
    const bool own = lower(m.username) == lower(self_);
    if (!own && !dm_) items.push_back({"Reply", [this, n = m.username] { insertText("@" + n + " "); }});
    if (hasStyle(m, "spoiler") && !revealed) {
      items.push_back({"Reveal", [this, id] {
                         lockedChat().with([&](ChatState& s) { s.revealed.insert(id); });
                         relayout_ = true;
                       }});
    } else if (hasStyle(m, "art") || m.content.size() > 200) {
      items.push_back({"Show full", [m] { showFull(m); }});
    }
    if (!firstUrl(m).empty()) items.push_back({"Show link", [u = firstUrl(m)] { openLinkAsk(u); }});
    items.push_back({"Copy text", [c = m.content] {
                       gtk_clipboard_set_text(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD), c.c_str(), -1);
                     }});
    if (!m.username.empty() && !dm_) items.push_back({"Profile", [n = m.username] { go(PageId::Profile, n); }});
    if (own) {
      items.push_back({"Delete", [id] {
                         if (!confirm("Delete this message?", "Delete")) return;
                         chatSource().command(Command{CmdType::Delete, id});
                       }});
    } else if (!dm_) {
      items.push_back({"Report\u2026", [id] {
                         if (!confirm("Report this message?", "Report\u2026")) return;
                         std::string reason;
                         if (!askText("Report", "Reason (optional)", reason)) return;
                         chatSource().command(Command{CmdType::Flag, id, reason});
                       }});
    }
    popupMenu(items, nullptr, ev);
  }

  static void showFull(const CircMessage& m) {
    std::string art;
    if (hasStyle(m, "art") && base64Decode(m.content, art)) info(m.username, art);
    else info(m.username, m.content);
  }

  bool dm_;
  std::string slug_, partner_, self_, pending_, hint_text_ = "\x01";
  GtkWidget* root_;
  GtkWidget* whoLbl_ = nullptr;
  GtkWidget* hint_;
  GtkWidget* entry_;
  GtkWidget* menuBtn_;
  LogView log_;
  RowList people_;
  std::unique_ptr<SlidePanel> users_;
  std::set<std::string> muted_;
  uint32_t version_ = UINT32_MAX;
  int cols_ = 0;
  int online_ = -1;
  int64_t idleAfter_ = 0;
  ChatStyle style_ = ChatStyle::Irc;
  bool relayout_ = true, olderAsked_ = false, typingOn_ = false;
  int64_t lastMarkRead_ = 0, lastTypingPost_ = 0;
};

class ChatRoomPage : public RoomPage {
 public:
  ChatRoomPage(const std::string& a, const std::string& b) : RoomPage(a, b, false) {}
};
class ConversationPage : public RoomPage {
 public:
  ConversationPage(const std::string& a, const std::string& b) : RoomPage(a, b, true) {}
};

}  // namespace

GAPP_PAGE(PageId::Room, ChatRoomPage);
GAPP_PAGE(PageId::Conversation, ConversationPage);

}  // namespace gapp
