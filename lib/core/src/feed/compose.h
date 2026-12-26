#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "feed/entry.h"

namespace rc {

struct EntryDraft {
  std::string title, body, topics, cw;  // topics: comma-separated as typed
  bool isPublic = false, nsfw = false;
  bool noReplies = false;  // a new Feed entry only: fixed once published
  // The entry's event (API 0.9.6). hadEvent: the edited entry had one, so
  // its removal is sent.
  bool hasEvent = false, hadEvent = false;
  EntryEvent event;
};

constexpr size_t kBodyMaxChars = 4096;

// Trims; strips a leading '#'; lower-cases ASCII; drops empties.
std::vector<std::string> splitTopics(std::string_view s);
// "" when valid, else the message to show. Lengths count code points; the
// title and cw are counted trimmed.
std::string validateDraft(const EntryDraft& d);
// Trims the title and cw. Leaves out an empty (or whitespace-only) title,
// empty topics and an empty cw; leaves out
// isPublic, isNSFW and repliesDisabled when false. The event when the draft has one.
std::string entryJson(const EntryDraft& d);
// For guild threads; the caller validates with validateDraft (cw/isPublic/nsfw
// ignored). Leaves out an empty title and empty topics; never writes isPublic,
// isNSFW or contentWarning. The event when the draft has one.
std::string guildThreadJson(const EntryDraft& d);
// "" when the reply can be sent, else the message to show (whitespace-only is empty).
std::string validateReply(std::string_view body);
// parentReplyId only when non-empty.
std::string replyJson(const std::string& postId, const std::string& body,
                      const std::string& parentReplyId);
// {} when reason is empty.
std::string flagJson(const std::string& reason);
// {postId, type:"post"} when postId is set, else {replyId, type:"reply"}.
std::string bookmarkJson(const std::string& postId, const std::string& replyId);

// Editing (PATCH /v1/posts/:id, /v1/replies/:id): only your own, and only
// within kEditWindowMs of publishing (the API answers 403 after).
constexpr int64_t kEditWindowMs = 5 * 60 * 1000;
// True within the window, and whenever it can't be told: no publish time,
// a clock not yet set, or a clock behind the server's.
bool editWindowOpen(int64_t createdMs, int64_t nowMs);
// An entry's fields as the composer edits them (topics joined with ", ";
// the server's "events" topic left out) and its event.
EntryDraft draftFromEntry(const Entry& e);
// Every field explicitly, so a cleared one is removed: title "" and
// contentWarning "", topics [] and both flags. A guild thread (guild=true)
// sends only content, title and topics. The event when the draft has one,
// null when it had one (removed), else nothing.
std::string entryPatchJson(const EntryDraft& d, bool guild);
std::string replyPatchJson(const std::string& body);  // {"content":…}

}  // namespace rc
