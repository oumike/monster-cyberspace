// SPDX-License-Identifier: GPL-3.0-or-later
#include "people/block_rows.h"

#include <algorithm>
#include <cctype>

namespace rc {

namespace {

std::string lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

BlockRow& rowFor(std::vector<BlockRow>& rows, const std::string& username) {
  const std::string key = lower(username);
  for (BlockRow& r : rows)
    if (lower(r.username) == key) return r;
  rows.push_back(BlockRow{username});
  return rows.back();
}

}  // namespace

std::vector<BlockRow> mergeBlockRows(const std::vector<UserRef>& blocked,
                                     const std::vector<UserRef>& muted) {
  std::vector<BlockRow> rows;
  for (const UserRef& u : blocked)
    if (!u.username.empty()) rowFor(rows, u.username).blocked = true;
  for (const UserRef& u : muted)
    if (!u.username.empty()) rowFor(rows, u.username).muted = true;
  std::stable_sort(rows.begin(), rows.end(), [](const BlockRow& a, const BlockRow& b) {
    return lower(a.username) < lower(b.username);
  });
  return rows;
}

std::string blockRowLabel(const BlockRow& r) {
  std::string s = "@" + r.username + "  ";
  if (r.blocked) s += "blocked";
  if (r.blocked && r.muted) s += ", ";
  if (r.muted) s += "muted";
  return s;
}

}  // namespace rc
