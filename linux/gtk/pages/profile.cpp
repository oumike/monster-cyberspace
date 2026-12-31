// SPDX-License-Identifier: GPL-3.0-or-later
// A user's profile (src/screens/profile.cpp): its text from lib/core's
// profileLines, follow, unfollow, poke, block, mute, C-Mail, and links to their lists.
#include <algorithm>
#include <cctype>

#include "app/app_state.h"
#include "chat/chat_source.h"
#include "feed/feed_source.h"
#include "gapp.h"
#include "people/people_parse.h"
#include "store/locked_people.h"
#include "ui/nick_color.h"
#include "ui/profile_layout.h"
#include "ui/theme.h"

using namespace rc;

namespace gapp {
namespace {

constexpr int64_t kAgeRefreshMs = 60000;  // re-lay so "active 3m ago" keeps up

enum class Act { Follow, Unfollow, Message, Poke, Entries, Replies, Bookmarks, Edit, Guilds, Guild,
                 Website, Refresh, Pinned, Block, Unblock, Mute, Unmute };

std::string lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

bool isSelf(const std::string& username) {
  return !app().user.empty() && lower(username) == lower(app().user);
}

// The open profile, when it's the one asked for.
struct View {
  Profile p;
  bool loaded = false, loading = false, blocked = false, muted = false;
  std::string followId;
};

View snapshot(const std::string& user) {
  View v;
  lockedPeople().with([&](PeopleState& s) {
    v.loading = s.loading;
    if (!s.loaded || lower(s.profile.username) != lower(user)) return;
    v.loaded = true;
    v.p = s.profile;
    v.blocked = hasUsername(s.blocked, s.profile.username);
    v.muted = hasUsername(s.muted, s.profile.username);
    v.followId = s.follows.followIdFor(s.profile.userId);
  });
  return v;
}

struct Button {
  Act act;
  std::string label;
};

// What you can do to someone else; C-Mail and pokes are refused (403) when
// either side blocked the other.
std::vector<Button> actionsFor(const View& v) {
  std::vector<Button> out;
  if (!v.loaded || isSelf(v.p.username)) return out;
  if (!v.followId.empty()) out.push_back({Act::Unfollow, "Unfollow"});
  else if (!v.blocked && !v.p.userId.empty()) out.push_back({Act::Follow, "Follow"});
  if (!v.blocked) out.push_back({Act::Message, "Message"});
  if (!v.blocked) out.push_back({Act::Poke, "Poke"});
  out.push_back(v.muted ? Button{Act::Unmute, "Unmute"} : Button{Act::Mute, "Mute"});
  out.push_back(v.blocked ? Button{Act::Unblock, "Unblock"} : Button{Act::Block, "Block"});
  return out;
}

std::vector<Button> linksFor(const View& v) {
  std::vector<Button> out;
  if (v.loaded) {
    out.push_back({Act::Entries, "Entries"});
    if (!v.p.pinnedPostId.empty()) out.push_back({Act::Pinned, "Pinned"});
    out.push_back({Act::Replies, "Replies"});
    if (isSelf(v.p.username)) {
      out.push_back({Act::Bookmarks, "Bookmarks"});
      out.push_back({Act::Edit, "Edit profile"});
    }
    out.push_back({Act::Guilds, "Guilds"});
    if (!v.p.guildSlug.empty()) out.push_back({Act::Guild, "Guild"});
    if (!v.p.websiteUrl.empty()) out.push_back({Act::Website, "Website"});
  }
  out.push_back({Act::Refresh, "Refresh"});
  return out;
}

class ProfilePage : public Page {
 public:
  ProfilePage(const std::string& arg, const std::string&) : arg_(arg) {
    root_ = vbox(4);
    text_ = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(text_), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(text_), GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(text_), 8);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(text_), 8);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(text_), 6);
    addClass(text_, "mc-log");
    scroll_ = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll_), GTK_POLICY_EXTERNAL, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll_), text_);
    empty_ = label("", "dim", true);
    gtk_widget_set_halign(empty_, GTK_ALIGN_START);
    gtk_widget_set_margin_start(empty_, 8);
    gtk_widget_set_margin_top(empty_, 8);
    gtk_widget_set_no_show_all(empty_, TRUE);
    gtk_box_pack_start(GTK_BOX(root_), empty_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), scroll_, TRUE, TRUE, 0);
    actions_ = gtk_flow_box_new();
    links_ = gtk_flow_box_new();
    for (GtkWidget* fb : {actions_, links_}) {
      gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(fb), GTK_SELECTION_NONE);
      gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(fb), FALSE);
      gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(fb), 12);
      gtk_container_set_border_width(GTK_CONTAINER(fb), 2);
      gtk_box_pack_start(GTK_BOX(root_), fb, FALSE, FALSE, 0);
    }
    status_ = label("", "dim", true);
    gtk_widget_set_halign(status_, GTK_ALIGN_START);
    gtk_widget_set_margin_start(status_, 8);
    gtk_box_pack_start(GTK_BOX(root_), status_, FALSE, FALSE, 2);
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override {
    return user_.empty() ? std::string("Profile") : "@" + user_;
  }
  GtkWidget* focusWidget() override { return text_; }

  void show() override {
    const std::string want = arg_.empty() ? app().user : arg_;
    busy_ = starting_ = false;
    // Back from Entries, a Guild or Edit profile shows the same profile: keep
    // it, and don't fetch it again unless the store now holds someone else.
    const bool same = !user_.empty() && lower(user_) == lower(want) && snapshot(user_).loaded;
    if (user_ != want) {
      user_ = want;
      retitle();
    }
    if (!same && !user_.empty()) fetch();
    dirty_ = true;
    refresh(nowEpochMs());
  }

  void onEvent(const Event& e) override {
    switch (e.type) {
      case EvtType::ProfileUpdated:
        dirty_ = true;
        if (e.ok) {
          failed_ = missing_ = false;
        } else if (!snapshot(user_).loaded) {
          failed_ = true;
          missing_ = e.code == 404;
        }
        break;
      case EvtType::PeopleWriteDone:
        if (!busy_) break;
        busy_ = false;
        banner(e.text, !e.ok);
        dirty_ = true;
        break;
      case EvtType::ConversationStarted:
        if (!starting_) break;
        starting_ = false;
        dirty_ = true;
        if (e.ok) go(PageId::Conversation, e.text);
        else banner(e.text.empty() ? std::string("Couldn't start a conversation") : e.text, true);
        break;
      default:
        return;
    }
    refresh(nowEpochMs());
  }

  void tick(int64_t now) override {
    if (dirty_ || now - builtAt_ >= kAgeRefreshMs || now - polledAt_ >= 1000) refresh(now);
  }

  void restyle() override {
    dirty_ = true;
    refresh(nowEpochMs());
  }

 private:
  void fetch() {
    failed_ = missing_ = false;
    shownText_.clear();
    feedSource().command(Command{CmdType::OpenProfile, user_});
  }

  const char* emptyText(bool loading) const {
    return missing_                       ? "No such user"
           : failed_ && app().conn == 0   ? "Offline"
           : failed_                      ? "Couldn't load: try Refresh"
           : loading || app().conn != 0   ? "Loading\u2026"
                                          : "Offline";
  }

  void refresh(int64_t now) {
    polledAt_ = now;
    const View v = snapshot(user_);
    if (v.loaded && (dirty_ || now - builtAt_ >= kAgeRefreshMs)) {
      buildText(v);
      builtAt_ = now;
    }
    dirty_ = false;
    gtk_widget_set_visible(scroll_, v.loaded);
    gtk_widget_set_visible(empty_, !v.loaded);
    if (!v.loaded) gtk_label_set_text(GTK_LABEL(empty_), emptyText(v.loading));
    syncButtons(actions_, actionsFor(v), actionSig_);
    syncButtons(links_, linksFor(v), linkSig_);
    gtk_widget_set_sensitive(actions_, !busy_ && !starting_);
    gtk_label_set_text(GTK_LABEL(status_), busy_ || starting_ ? "Sending\u2026" : "");
  }

  void buildText(const View& v) {
    const Theme& t = currentTheme();
    const bool self = sameUsername(v.p.username, app().user);
    const uint16_t nick = nickColor(t, v.p.username, self);
    std::vector<ProfileLine> lines =
        profileLines(v.p, v.blocked, nowEpochMs(), !v.followId.empty());
    // The text and its colours, to skip rebuilding (and losing the scroll)
    // when nothing changed.
    std::string sig = std::to_string(nick) + "/" + std::to_string(t.fg);
    for (const auto& l : lines) sig += displayUtf8(l.text) + "\x1f" + std::to_string(int(l.role)) + "\n";
    if (sig == shownText_) return;
    shownText_ = sig;
    GtkTextBuffer* buf = gtk_text_buffer_new(nullptr);
    auto tag = [&](uint16_t fg, bool bold) {
      GtkTextTag* tg = gtk_text_buffer_create_tag(buf, nullptr, "foreground", hex565(fg).c_str(),
                                                  "weight", bold ? PANGO_WEIGHT_BOLD : PANGO_WEIGHT_NORMAL,
                                                  nullptr);
      return tg;
    };
    GtkTextIter end;
    bool first = true;
    for (const auto& l : lines) {
      uint16_t fg = t.fg;
      bool bold = false;
      switch (l.role) {
        case ProfileRole::Name: fg = nick; bold = true; break;
        case ProfileRole::Handle: fg = nick; break;
        case ProfileRole::Guild: fg = t.sys; bold = true; break;
        case ProfileRole::Meta: fg = t.dim; break;
        case ProfileRole::Active: fg = t.time; break;
        case ProfileRole::Counts: fg = t.fg; break;
        case ProfileRole::Website: fg = t.sys; break;
        case ProfileRole::Supporter: fg = t.selfNick; bold = true; break;
        case ProfileRole::Following: fg = t.sys; break;
        case ProfileRole::Blocked: fg = t.error; bold = true; break;
        case ProfileRole::Bio: fg = t.fg; break;
      }
      gtk_text_buffer_get_end_iter(buf, &end);
      if (!first) gtk_text_buffer_insert(buf, &end, "\n", 1);
      first = false;
      const std::string s = displayUtf8(l.text);
      gtk_text_buffer_insert_with_tags(buf, &end, s.data(), int(s.size()), tag(fg, bold), nullptr);
    }
    gtk_text_view_set_buffer(GTK_TEXT_VIEW(text_), buf);
    g_object_unref(buf);
  }

  void syncButtons(GtkWidget* box, const std::vector<Button>& btns, std::string& sig) {
    std::string s;
    for (const auto& b : btns) s += b.label + "\n";
    if (s == sig) return;
    sig = s;
    GList* kids = gtk_container_get_children(GTK_CONTAINER(box));
    for (GList* k = kids; k; k = k->next) gtk_widget_destroy(GTK_WIDGET(k->data));
    g_list_free(kids);
    for (const auto& b : btns) {
      GtkWidget* w = button(b.label, [this, a = b.act] { doAct(a); });
      gtk_container_add(GTK_CONTAINER(box), w);
    }
    gtk_widget_set_visible(box, !btns.empty());
    gtk_widget_show_all(box);
  }

  void ask(Act act) {
    std::string text, yes;
    if (act == Act::Follow) {
      text = "Follow @" + user_ + "? (3 per minute, 15 per day)";
      yes = "Follow";
    } else if (act == Act::Unfollow) {
      text = "Unfollow @" + user_ + "? (3 per minute, 15 per day)";
      yes = "Unfollow";
    } else if (act == Act::Block) {
      text = "Block @" + user_ +
             "? They can't C-Mail or poke you, and follows both ways end. (10 a minute)";
      yes = "Block";
    } else if (act == Act::Unblock) {
      text = "Unblock @" + user_ + "? Follows don't come back. (10 a minute)";
      yes = "Unblock";
    } else if (act == Act::Mute) {
      text = "Mute @" + user_ + "? You stop seeing their entries and notifications. (10 a minute)";
      yes = "Mute";
    } else if (act == Act::Unmute) {
      text = "Unmute @" + user_ + "? (10 a minute)";
      yes = "Unmute";
    } else {
      text = "Poke @" + user_ + "? (1 an hour, 8 a day)";
      yes = "Poke";
    }
    if (confirm(text, yes)) send(act);
  }

  void send(Act act) {
    if (busy_) {
      banner("Busy", true);
      return;
    }
    if (app().conn == 0) {
      banner("Offline: not sent", true);
      return;
    }
    const View v = snapshot(user_);
    if (!v.loaded) return;
    busy_ = true;
    if (act == Act::Poke) {
      feedSource().command(Command{CmdType::Poke, v.p.username});
    } else if (act == Act::Block || act == Act::Unblock || act == Act::Mute ||
               act == Act::Unmute) {
      feedSource().command(Command{act == Act::Block     ? CmdType::Block
                                   : act == Act::Unblock ? CmdType::Unblock
                                   : act == Act::Mute    ? CmdType::Mute
                                                         : CmdType::Unmute,
                                   v.p.username});
    } else {
      feedSource().command(Command{act == Act::Follow ? CmdType::Follow : CmdType::Unfollow,
                                   v.p.userId, v.p.username});
    }
    refresh(nowEpochMs());
  }

  void doAct(Act act) {
    const View v = snapshot(user_);
    switch (act) {
      case Act::Follow:
      case Act::Unfollow:
      case Act::Poke:
      case Act::Block:
      case Act::Unblock:
      case Act::Mute:
      case Act::Unmute:
        ask(act);
        break;
      case Act::Message:
        if (starting_) break;
        if (app().conn == 0) {
          banner("Offline: not sent", true);
          break;
        }
        starting_ = true;
        chatSource().command(Command{CmdType::StartConversation, user_});
        refresh(nowEpochMs());
        break;
      case Act::Entries:
        go(PageId::UserPosts, user_);
        break;
      case Act::Replies:
        go(PageId::UserReplies, user_);
        break;
      case Act::Bookmarks:
        go(PageId::Bookmarks);
        break;
      case Act::Pinned:
        if (!v.p.pinnedPostId.empty()) go(PageId::Entry, v.p.pinnedPostId);
        break;
      case Act::Edit:
        go(PageId::ProfileEdit);
        break;
      case Act::Guilds:
        go(PageId::UserGuilds, user_);
        break;
      case Act::Guild:
        if (!v.p.guildSlug.empty()) go(PageId::Guild, v.p.guildSlug);
        break;
      case Act::Website:
        if (!v.p.websiteUrl.empty()) openLinkAsk(v.p.websiteUrl);
        break;
      case Act::Refresh:
        if (user_.empty()) break;
        fetch();
        dirty_ = true;
        refresh(nowEpochMs());
        break;
    }
  }

  std::string arg_;
  std::string user_;
  GtkWidget* root_;
  GtkWidget* scroll_;
  GtkWidget* text_;
  GtkWidget* empty_;
  GtkWidget* actions_;
  GtkWidget* links_;
  GtkWidget* status_;
  std::string shownText_, actionSig_, linkSig_;
  bool busy_ = false, starting_ = false, failed_ = false, missing_ = false, dirty_ = true;
  int64_t builtAt_ = 0, polledAt_ = 0;
};

}  // namespace

GAPP_PAGE(PageId::Profile, ProfilePage);

}  // namespace gapp
