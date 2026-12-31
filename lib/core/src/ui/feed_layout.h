#pragma once

#include <cstdint>
#include <deque>
#include <string>
#include <vector>

#include "feed/entry.h"
#include "ui/grid.h"
#include "ui/room_layout.h"
#include "ui/theme.h"

namespace rc {

// "now", "5m", "3h", "2d", or the local date "25 Oct" once ≥ 7 days.
std::string relativeAge(int64_t createdMs, int64_t nowMs);

struct FeedRow {
  std::u32string line1, line2;
  uint16_t fg1, fg2;
};

// line1: "nick · 3h · ↩5" (+ " ★" when bookmarked); line2 dim: the title, else the
// first non-empty line of markdownToText(body); with a cw: "CW: <cw>"; nsfw only:
// "CW: NSFW"; deleted: "[deleted]". line2 is cut to cols, line1 to headCols
// (cols when negative), since it may be drawn in a larger font.
FeedRow layoutFeedRow(const Entry& e, bool bookmarked, int64_t nowMs, int cols, const Theme& t,
                      int headCols = -1);

// A Jukebox row. line1: "artist – title", or the content warning or
// "[deleted]"; line2 dim: "genre · nick · 3h · ↩5". An entry without a song
// gets its Feed row.
FeedRow layoutSongRow(const Entry& e, int64_t nowMs, int cols, const Theme& t, int headCols = -1);

// line1: "#name", cut to headCols (cols when negative); line2 dim: "42 entries".
FeedRow layoutTopicRow(const Topic& topic, int cols, const Theme& t, int headCols = -1);
// A Jukebox genre: its name, then "N tracks".
FeedRow layoutGenreRow(const Genre& genre, int cols, const Theme& t, int headCols = -1);

struct EntryLayoutOptions {
  int cols = 53;
  TextSize size = TextSize::Compact;
  int64_t nowMs = 0;
  std::string self;
  bool revealed = false;  // the CW/NSFW body is shown
  const Theme* theme = nullptr;
  ChatStyle style = ChatStyle::Irc;  // Bubbles: replies only; the entry keeps its look
  const Attendance* attendance = nullptr;  // the event's attendance line, when known
  // The reader's offset (minutes east) for "your time"; kLocalOffset: the
  // process time zone's at the event's start.
  int localOffsetMin = kLocalOffset;
  static constexpr int kLocalOffset = -100000;
};

// Header lines (messageId = entry id): "author · 3h", then "#t1 #t2 · public · NSFW".
// An event's lines (eventLines) follow, shown with the body.
// Body lines (messageId = entry id): the wrapped markdownToText(body), or "CW: …" until
// revealed; then the attachment lines; then "… read the rest on the web" if truncated.
// A divider line "── N replies ──" (divider = true). Each reply: an optional dim
// "↳ @parentAuthor" line, then the reply in the room log style for o.size
// (messageId = reply id). Deleted bodies render as a dim "[deleted]".
std::vector<DisplayLine> layoutEntry(const Entry& e, const std::deque<Reply>& replies,
                                     const EntryLayoutOptions& o);

}  // namespace rc
