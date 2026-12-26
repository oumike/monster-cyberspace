// SPDX-License-Identifier: GPL-3.0-or-later
#include "people/account_settings.h"

#include <ArduinoJson.h>

namespace rc {

namespace {

constexpr int kSwitches = 3;  // the rows before the notification types

bool noticeOn(const AccountSettings& s, const std::string& type) {
  auto it = s.notices.find(type);
  return it == s.notices.end() || it->second;
}

bool sameNotices(const AccountSettings& a, const AccountSettings& b) {
  for (const auto& kv : a.notices)
    if (noticeOn(b, kv.first) != kv.second) return false;
  for (const auto& kv : b.notices)
    if (noticeOn(a, kv.first) != kv.second) return false;
  return true;
}

}  // namespace

const std::vector<AccountRow>& accountRows() {
  static const std::vector<AccountRow> rows{
      {"showGuildPostsInFeed", "Guild threads in the Feed"},
      {"autoWatchOnReply", "Watch threads I reply to"},
      {"filterNSFW", "Filter NSFW"},
      {"reply", "Notify: replies"},
      {"thread_reply", "Notify: watched threads"},
      {"post_mention", "Notify: entry mentions"},
      {"reply_mention", "Notify: reply mentions"},
      {"chat_mention", "Notify: cIRC mentions"},
      {"dm_message", "Notify: C-Mail"},
      {"new_follower", "Notify: followers"},
      {"poke", "Notify: pokes"},
      {"bookmark", "Notify: bookmarks"},
      {"new_post_following", "Notify: followed's entries"},
      {"new_post_friend", "Notify: friends' entries"},
      {"guild_new_thread", "Notify: guild threads"},
      {"guild_chat_message", "Notify: guild chat"},
      {"event_starting", "Notify: events starting"},
      {"event_attending", "Notify: event attendees"},
      {"event_rescheduled", "Notify: events moved"},
      {"event_cancelled", "Notify: events cancelled"},
  };
  return rows;
}

bool accountGet(const AccountSettings& s, int row) {
  if (row < 0 || row >= int(accountRows().size())) return false;
  if (row == 0) return s.guildPosts;
  if (row == 1) return s.autoWatch;
  if (row == 2) return s.filterNsfw;
  return noticeOn(s, accountRows()[row].key);
}

void accountToggle(AccountSettings& s, int row) {
  if (row < 0 || row >= int(accountRows().size())) return;
  const bool on = !accountGet(s, row);
  if (row == 0) s.guildPosts = on;
  else if (row == 1) s.autoWatch = on;
  else if (row == 2) s.filterNsfw = on;
  else s.notices[accountRows()[row].key] = on;
}

bool parseAccountSettings(std::string_view body, AccountSettings& out) {
  JsonDocument doc;
  if (deserializeJson(doc, body.data(), body.size())) return false;
  JsonVariantConst d = doc["data"];
  if (!d.is<JsonObjectConst>()) return false;
  AccountSettings s;
  s.guildPosts = d["showGuildPostsInFeed"] | true;
  s.autoWatch = d["autoWatchOnReply"] | true;
  s.filterNsfw = d["filterNSFW"] | true;
  for (JsonPairConst kv : d["notifications"].as<JsonObjectConst>())
    if (kv.value().is<bool>()) s.notices[kv.key().c_str()] = kv.value().as<bool>();
  out = std::move(s);
  return true;
}

std::string accountPatchJson(const AccountSettings& a, const AccountSettings& b) {
  JsonDocument doc;
  for (int i = 0; i < kSwitches; ++i)
    if (accountGet(a, i) != accountGet(b, i)) doc[accountRows()[i].key] = accountGet(b, i);
  if (!sameNotices(a, b)) {
    JsonObject n = doc["notifications"].to<JsonObject>();
    for (const auto& kv : b.notices) n[kv.first] = kv.second;
  }
  if (doc.isNull()) return std::string();
  std::string out;
  serializeJson(doc, out);
  return out;
}

}  // namespace rc
