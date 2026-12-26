// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace rc {

// The switches of GET /v1/settings the device offers. What the server leaves
// out is on.
struct AccountSettings {
  bool guildPosts = true;            // showGuildPostsInFeed
  bool autoWatch = true;             // autoWatchOnReply
  bool filterNsfw = true;            // filterNSFW
  std::map<std::string, bool> notices;  // notifications, types not listed here too
};

struct AccountRow {
  const char* key;    // the setting's, or a notification type
  const char* label;
};

// The rows in order: three settings, then the notification types.
const std::vector<AccountRow>& accountRows();
bool accountGet(const AccountSettings& s, int row);  // false out of range
void accountToggle(AccountSettings& s, int row);

bool parseAccountSettings(std::string_view body, AccountSettings& out);
// The PATCH /v1/settings body with only what differs, "" when nothing does.
// `notifications` goes whole: the docs don't say a partial map is merged.
std::string accountPatchJson(const AccountSettings& before, const AccountSettings& after);

}  // namespace rc
