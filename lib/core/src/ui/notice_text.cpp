// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/notice_text.h"

#include "feed/markdown_text.h"
#include "ui/guild_layout.h"
#include "ui/timefmt.h"

namespace rc {

namespace {

#define RC_MENTION_TYPES "chat_mention,reply,thread_reply,post_mention,reply_mention,post_cooldown,guild_new_thread," \
  "event_starting,event_rescheduled,event_cancelled," \
  "rate_limit_warning,system_ban,system_ban_lifted,gift_received,supporter_granted,supporter_removed," \
  "moderator_granted,moderator_removed,edit_access_granted,edit_access_removed,api_access_granted," \
  "api_access_removed,image_permission_granted,image_permission_removed"
#define RC_SOCIAL_TYPES "new_follower,poke,bookmark,new_post_following,new_post_friend,event_attending"

constexpr size_t kReasonCodePoints = 500;

struct AccountText {
  std::string_view type;
  const char* text;
};
constexpr AccountText kAccount[] = {
    {"rate_limit_warning", "You're close to a posting limit"},
    {"system_ban", "Your account was restricted"},
    {"system_ban_lifted", "Your account's restriction was lifted"},
    {"gift_received", "You got a gift"},
    {"supporter_granted", "You're a supporter now"},
    {"supporter_removed", "You're no longer a supporter"},
    {"moderator_granted", "You're a moderator now"},
    {"moderator_removed", "You're no longer a moderator"},
    {"edit_access_granted", "You can edit your entries and replies now"},
    {"edit_access_removed", "You can no longer edit your entries and replies"},
    {"api_access_granted", "You have API access now"},
    {"api_access_removed", "You no longer have API access"},
    {"image_permission_granted", "You can post images now"},
    {"image_permission_removed", "You can no longer post images"},
};

const char* accountText(std::string_view type) {
  for (const auto& a : kAccount)
    if (a.type == type) return a.text;
  return nullptr;
}

bool endsWith(std::string_view s, std::string_view tail) {
  return s.size() >= tail.size() && s.substr(s.size() - tail.size()) == tail;
}

std::string cut(std::string s, size_t n) {
  truncateCodePoints(s, n);
  return s;
}

}  // namespace

bool isSocialNotice(std::string_view t) {
  return t == "new_follower" || t == "poke" || t == "bookmark" || t == "new_post_following" ||
         t == "new_post_friend" || t == "event_attending";
}

bool isEventNotice(std::string_view t) {
  return t == "event_attending" || t == "event_starting" || t == "event_rescheduled" || t == "event_cancelled";
}

bool isAccountNotice(std::string_view t) { return accountText(t) != nullptr; }

NoticeView describeNotice(const Mention& m, size_t n) {
  NoticeView v;
  const std::string at = "@" + m.actorUsername;
  if (m.type == "new_follower" || m.type == "poke") {
    if (m.actorUsername.empty() || m.actorUsername == "system") return v;
    v.open = NoticeOpen::Profile;
    v.user = m.actorUsername;
    v.text = at + (m.type == "poke" ? " poked you" : " followed you");
    return v;
  }
  if (const char* text = accountText(m.type)) {
    v.open = NoticeOpen::Text;
    v.text = text;
    if (m.type == "gift_received" && !m.actorUsername.empty() && m.actorUsername != "system")
      v.text = at + " sent you a gift";
    if (!m.preview.empty()) v.text += ": " + cut(m.preview, kReasonCodePoints);
    for (char& c : v.text)
      if (c == '\n' || c == '\r') c = ' ';
    return v;
  }
  if (m.targetId.empty()) return v;
  if (isEventNotice(m.type)) {
    const std::string title = m.eventTitle.empty() ? std::string("an event") : cut(m.eventTitle, n);
    if (m.type == "event_attending") v.text = at + " is going to " + title;
    else if (m.type == "event_starting") v.text = "Starting now: " + title;
    else if (m.type == "event_cancelled") v.text = "Cancelled: " + title;
    else {
      v.text = "Moved: " + title;
      if (m.eventStartMs > 0) v.text += " to " + formatDay(m.eventStartMs) + " " + formatHHMM(m.eventStartMs);
    }
  } else if (m.type == "bookmark") {
    v.text = at + " bookmarked your " + (m.targetType == "reply" ? "reply" : "entry");
  } else if (m.type == "new_post_following" || m.type == "new_post_friend") {
    const std::string& what = m.postTitle.empty() ? m.preview : m.postTitle;
    v.text = what.empty() ? at + " posted an entry" : at + " posted: " + cut(what, n);
  } else if (m.type == "guild_new_thread") {
    v.text = guildNoticeText(m.actorUsername, m.guildName, cut(m.preview, n));
  } else if (m.type == "reply" || m.type == "thread_reply" || endsWith(m.type, "_mention")) {
    if (m.type == "chat_mention") return v;
    v.text = at + (endsWith(m.type, "_mention") ? " mentioned you: " : " replied: ") + cut(m.preview, n);
  } else {
    return v;
  }
  v.open = NoticeOpen::Entry;
  return v;
}

const char* noticeTypes(UnreadFilter f) {
  return f == UnreadFilter::Mentions ? RC_MENTION_TYPES : RC_MENTION_TYPES "," RC_SOCIAL_TYPES;
}

UnreadFilter nextUnreadFilter(UnreadFilter f) {
  return f == UnreadFilter::All ? UnreadFilter::Mentions : UnreadFilter::All;
}

UnreadFilter unreadFilterFromIndex(int i) {
  return i == static_cast<int>(UnreadFilter::Mentions) ? UnreadFilter::Mentions : UnreadFilter::All;
}

const char* unreadFilterKey(UnreadFilter f) { return f == UnreadFilter::Mentions ? "mentions" : "all"; }

bool parseUnreadFilter(std::string_view key, UnreadFilter& out) {
  for (UnreadFilter f : {UnreadFilter::All, UnreadFilter::Mentions}) {
    if (key == unreadFilterKey(f)) {
      out = f;
      return true;
    }
  }
  return false;
}

std::u32string unreadFilterLabel(UnreadFilter f) {
  return f == UnreadFilter::Mentions ? U"Replies & mentions" : U"All";
}

}  // namespace rc
