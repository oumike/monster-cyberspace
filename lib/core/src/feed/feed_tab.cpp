// SPDX-License-Identifier: GPL-3.0-or-later
#include "feed/feed_tab.h"

#include <cctype>

namespace rc {

const char* feedTabName(FeedTab tab) {
  switch (tab) {
    case FeedTab::Friends: return "friends";
    case FeedTab::Interests: return "interests";
    case FeedTab::Discussions: return "discussions";
    case FeedTab::Following: break;
  }
  return "following";
}

std::string feedTabPath(FeedTab tab, const std::string& cursor, int limit) {
  std::string q = "/v1/posts?limit=" + std::to_string(limit) + "&feed=" + feedTabName(tab);
  if (cursor.empty()) return q;
  static const char* hex = "0123456789ABCDEF";
  q += "&cursor=";
  for (unsigned char c : cursor) {
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      q += char(c);
    } else {
      q += '%';
      q += hex[c >> 4];
      q += hex[c & 15];
    }
  }
  return q;
}

}  // namespace rc
