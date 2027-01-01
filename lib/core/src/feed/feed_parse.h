#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "feed/entry.h"

namespace rc {

// For a list, `cursor` is "" when null or absent.

// UTC "2026-03-27T10:12:01.516Z" → epoch ms; -1 if malformed.
int64_t parseIsoMs(std::string_view iso);
bool parseFeedPage(std::string_view body, std::vector<Entry>& out, std::string& cursor);
bool parseEntry(std::string_view body, Entry& out);
bool parseReplies(std::string_view body, std::vector<Reply>& out, std::string& cursor);
bool parseReply(std::string_view body, Reply& out);
// {"data":{postId|replyId|bookmarkId: ...}} → the first present of those keys.
bool parseCreatedId(std::string_view body, std::string& id);
bool parseBookmarks(std::string_view body, std::vector<Bookmark>& out, std::string& cursor);
bool parseWatches(std::string_view body, std::vector<std::string>& postIds, std::string& cursor);
bool parseWatching(std::string_view body, bool& watching);
// GET/POST/DELETE /v1/posts/:id/attend → known=true and the rest.
bool parseAttendance(std::string_view body, Attendance& out);
// GET /v1/posts/:id/attendees: usernames, earliest first; one without a name
// is dropped.
bool parseAttendees(std::string_view body, std::vector<std::string>& usernames, std::string& cursor);
// GET /v1/topics, in the order given, at most `cap`; a topic with no name is
// dropped. Any cursor is ignored (the docs show none).
bool parseTopics(std::string_view body, std::vector<Topic>& out, size_t cap);
// GET /v1/genres: every genre (one page); rows without a slug are skipped.
bool parseGenres(std::string_view body, std::vector<Genre>& out);

}  // namespace rc
