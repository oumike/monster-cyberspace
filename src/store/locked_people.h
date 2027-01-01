#pragma once

#include <mutex>
#include <string>
#include <vector>

#include "people/account_settings.h"
#include "people/block_rows.h"
#include "people/follow_index.h"
#include "people/profile.h"

namespace rc {

// Everything the Profile screen reads and the network side writes.
struct PeopleState {
  Profile profile;              // the open profile
  std::string wanted;           // the username asked for (set before the load)
  bool loaded = false;          // profile holds `wanted`
  bool loading = false;
  FollowIndex follows;          // who I follow
  std::vector<std::string> blocked;  // usernames I blocked
  std::vector<std::string> muted;    // usernames I muted
  std::vector<BlockRow> blockRows;   // Settings → Account → Blocked & muted
  std::string pinned;                // my pinned entry, "" for none or not known yet
  AccountSettings account;           // as last loaded
  std::string listUser;              // whose replies or guilds these are
  std::vector<UserReply> replies;
  std::string repliesCursor;
  std::vector<UserGuild> guilds;
};

class LockedPeople {
 public:
  // Runs f(PeopleState&) under the lock. Keep f short: no I/O, and never
  // feedSource().command() inside it.
  template <class F>
  auto with(F f) {
    std::lock_guard<std::mutex> g(mu_);
    return f(state_);
  }

 private:
  std::mutex mu_;
  PeopleState state_;
};

LockedPeople& lockedPeople();

}  // namespace rc
