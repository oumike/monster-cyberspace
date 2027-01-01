// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The Blocked & muted list: one row per person, from the blocks and mutes
// lists (GET /v1/users/me/blocks and /mutes).

#include <string>
#include <vector>

#include "people/profile.h"

namespace rc {

struct BlockRow {
  std::string username;
  bool blocked = false;
  bool muted = false;
};

// One row per username (matched case-insensitively, the blocks list's
// spelling kept), sorted case-insensitively.
std::vector<BlockRow> mergeBlockRows(const std::vector<UserRef>& blocked,
                                     const std::vector<UserRef>& muted);

// "@ann  blocked, muted"
std::string blockRowLabel(const BlockRow& r);

}  // namespace rc
