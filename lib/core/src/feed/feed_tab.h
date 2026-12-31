// SPDX-License-Identifier: GPL-3.0-or-later
// The Feed's tabs (API 1.0.0 `GET /v1/posts?feed=…`).
#pragma once

#include <string>

namespace rc {

enum class FeedTab { Following, Friends, Interests, Discussions };

// "following", "friends", "interests" or "discussions".
const char* feedTabName(FeedTab tab);

// "/v1/posts?limit=N&feed=x[&cursor=c]", the cursor percent-encoded.
std::string feedTabPath(FeedTab tab, const std::string& cursor, int limit);

}  // namespace rc
