#include <unity.h>

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <set>
#include <string>

#include "feed/entry.h"
#include "feed/event_text.h"
#include "mascot/mascot.h"
#include "ui/button_grid.h"
#include "ui/feed_layout.h"
#include "ui/grid.h"
#include "ui/guild_layout.h"
#include "ui/nick_color.h"
#include "ui/room_layout.h"
#include "ui/splash_layout.h"
#include "ui/text_width.h"
#include "ui/theme.h"
#include "ui/timefmt.h"
#include "util/utf8.h"

using namespace rc;

static const int64_t kTs = 1761400920000LL;  // Sat 25 Oct 2025 14:02 UTC

void setUp() {
  setenv("TZ", "UTC0", 1);
  tzset();
}
void tearDown() {}

static CircMessage msg(const std::string& id, const std::string& user,
                       const std::string& content, int64_t ts = kTs) {
  CircMessage m;
  m.id = id;
  m.userId = "u-" + user;
  m.username = user;
  m.content = content;
  m.timestamp = ts;
  return m;
}

static std::string flat(const DisplayLine& l) {
  std::u32string s;
  for (const auto& sp : l.spans) s += sp.text;
  return u32ToUtf8(s);
}

static size_t width(const DisplayLine& l) {
  size_t n = 0;
  for (const auto& sp : l.spans) n += sp.text.size();
  return n;
}

static LayoutOptions opts(TextSize s, int cols) {
  LayoutOptions o;
  o.size = s;
  o.cols = cols;
  o.selfUsername = "oumike";
  return o;
}

// Lines of the messages only (no dividers).
static std::vector<DisplayLine> body(const std::vector<DisplayLine>& in) {
  std::vector<DisplayLine> out;
  for (const auto& l : in)
    if (!l.divider) out.push_back(l);
  return out;
}

void test_grid_dims() {
  int c, r;
  gridDims(320, 240, TextSize::Comfortable, c, r);
  TEST_ASSERT_EQUAL(40, c);
  TEST_ASSERT_EQUAL(15, r);
  gridDims(320, 240, TextSize::Compact, c, r);
  TEST_ASSERT_EQUAL(53, c);
  TEST_ASSERT_EQUAL(20, r);
  TEST_ASSERT_EQUAL(8, cellSize(TextSize::Comfortable).w);
  TEST_ASSERT_EQUAL(12, cellSize(TextSize::Compact).h);
}

void test_big_cells() {
  TEST_ASSERT_EQUAL(8, bigCellSize(TextSize::Compact).w);
  TEST_ASSERT_EQUAL(14, bigCellSize(TextSize::Compact).h);
  TEST_ASSERT_EQUAL(10, bigCellSize(TextSize::Comfortable).w);
  TEST_ASSERT_EQUAL(18, bigCellSize(TextSize::Comfortable).h);
  TEST_ASSERT_EQUAL(40, bigCols(320, TextSize::Compact));
  TEST_ASSERT_EQUAL(32, bigCols(320, TextSize::Comfortable));
}

void test_larger_text() {
  // A phone (board::largerText): Compact is the usual Large, each size a rung up.
  setLargerText(true);
  const CellSize compact = cellSize(TextSize::Compact), comfy = cellSize(TextSize::Comfortable);
  const CellSize large = cellSize(TextSize::Large), largeBig = bigCellSize(TextSize::Large);
  setLargerText(false);
  TEST_ASSERT_EQUAL(10, compact.w);
  TEST_ASSERT_EQUAL(18, compact.h);
  TEST_ASSERT_EQUAL(12, comfy.w);
  TEST_ASSERT_EQUAL(24, comfy.h);
  TEST_ASSERT_EQUAL(16, large.w);
  TEST_ASSERT_EQUAL(28, large.h);
  TEST_ASSERT_EQUAL(32, largeBig.h);
  TEST_ASSERT_EQUAL(12, cellSize(TextSize::Compact).h);
}

void test_large_text_size() {
  // Large steps everything up: the body takes Comfortable's big font.
  TEST_ASSERT_EQUAL(10, cellSize(TextSize::Large).w);
  TEST_ASSERT_EQUAL(18, cellSize(TextSize::Large).h);
  TEST_ASSERT_EQUAL(12, bigCellSize(TextSize::Large).w);
  TEST_ASSERT_EQUAL(24, bigCellSize(TextSize::Large).h);
  int c, r;
  gridDims(320, 240, TextSize::Large, c, r);
  TEST_ASSERT_EQUAL(32, c);
  TEST_ASSERT_EQUAL(13, r);
  TEST_ASSERT_EQUAL(27, touchHeader(320, TextSize::Large).px);
}

void test_text_size_cycle_and_names() {
  TEST_ASSERT_TRUE(nextTextSize(TextSize::Compact) == TextSize::Comfortable);
  TEST_ASSERT_TRUE(nextTextSize(TextSize::Comfortable) == TextSize::Large);
  TEST_ASSERT_TRUE(nextTextSize(TextSize::Large) == TextSize::Compact);
  TEST_ASSERT_EQUAL_STRING("large", textSizeKey(TextSize::Large));
  TEST_ASSERT_EQUAL_STRING("compact", textSizeKey(TextSize::Compact));
  TEST_ASSERT_TRUE(textSizeLabel(TextSize::Large) == U"Large");
  TextSize s = TextSize::Compact;
  TEST_ASSERT_TRUE(parseTextSize("comfortable", s));
  TEST_ASSERT_TRUE(s == TextSize::Comfortable);
  TEST_ASSERT_TRUE(parseTextSize("large", s));
  TEST_ASSERT_TRUE(s == TextSize::Large);
  TEST_ASSERT_FALSE(parseTextSize("huge", s));
  TEST_ASSERT_TRUE(s == TextSize::Large);
  // The index saved on the device and sent by the web page.
  TEST_ASSERT_TRUE(textSizeFromIndex(0) == TextSize::Comfortable);
  TEST_ASSERT_TRUE(textSizeFromIndex(1) == TextSize::Compact);
  TEST_ASSERT_TRUE(textSizeFromIndex(2) == TextSize::Large);
  TEST_ASSERT_TRUE(textSizeFromIndex(9) == TextSize::Compact);
}

void test_chat_style_helpers() {
  TEST_ASSERT_TRUE(nextChatStyle(ChatStyle::Irc) == ChatStyle::Bubbles);
  TEST_ASSERT_TRUE(nextChatStyle(ChatStyle::Bubbles) == ChatStyle::Irc);
  TEST_ASSERT_TRUE(chatStyleFromIndex(1) == ChatStyle::Bubbles);
  TEST_ASSERT_TRUE(chatStyleFromIndex(0) == ChatStyle::Irc);
  TEST_ASSERT_TRUE(chatStyleFromIndex(7) == ChatStyle::Irc);
  TEST_ASSERT_EQUAL_STRING("irc", chatStyleKey(ChatStyle::Irc));
  TEST_ASSERT_EQUAL_STRING("bubbles", chatStyleKey(ChatStyle::Bubbles));
  ChatStyle c = ChatStyle::Irc;
  TEST_ASSERT_TRUE(parseChatStyle("bubbles", c));
  TEST_ASSERT_TRUE(c == ChatStyle::Bubbles);
  TEST_ASSERT_FALSE(parseChatStyle("x", c));
  TEST_ASSERT_TRUE(c == ChatStyle::Bubbles);
  TEST_ASSERT_TRUE(chatStyleLabel(ChatStyle::Irc) == U"IRC");
  TEST_ASSERT_TRUE(chatStyleLabel(ChatStyle::Bubbles) == U"Bubbles");
}

void test_header_rows() {
  // 1.5x a row in the big font; row 0 takes 24 px of 240, so 14 rows fit.
  HeaderSize h = touchHeader(320, TextSize::Comfortable);
  TEST_ASSERT_EQUAL(24, h.px);
  TEST_ASSERT_EQUAL(10, h.cellW);
  TEST_ASSERT_EQUAL(32, h.cols);
  TEST_ASSERT_EQUAL(18, touchHeader(320, TextSize::Compact).px);
  int c, r;
  gridDims(320, 240, TextSize::Comfortable, c, r, h.px);
  TEST_ASSERT_EQUAL(40, c);
  TEST_ASSERT_EQUAL(14, r);
  Grid g(c, r);
  g.setHeader(h);
  g.setBottomPad(8);
  g.fill(0);  // keeps both
  std::vector<RowSpan> s = rowSpans(g, 16, 18);
  TEST_ASSERT_EQUAL(24, s[0].h);
  TEST_ASSERT_EQUAL(24, s[1].y);
  TEST_ASSERT_EQUAL(16, s[12].h);  // nothing cut before the last row
  TEST_ASSERT_EQUAL(216, s[13].y);
  TEST_ASSERT_EQUAL(24, s[13].h);  // to the panel's bottom edge
}

void test_grid_row_kinds() {
  Grid g(10, 4);
  TEST_ASSERT_TRUE(g.rowKind(1) == RowKind::Normal);
  g.setRowKind(1, RowKind::Big);
  g.setRowKind(2, RowKind::Skip);
  g.setRowKind(9, RowKind::Big);  // out of range: ignored
  TEST_ASSERT_TRUE(g.rowKind(1) == RowKind::Big);
  TEST_ASSERT_TRUE(g.rowKind(9) == RowKind::Normal);
  // Rows stack by height; the last row stays at the bottom.
  std::vector<RowSpan> s = rowSpans(g, 12, 14);
  TEST_ASSERT_EQUAL(4, int(s.size()));
  TEST_ASSERT_EQUAL(0, s[0].y);
  TEST_ASSERT_EQUAL(12, s[0].h);
  TEST_ASSERT_EQUAL(12, s[1].y);
  TEST_ASSERT_EQUAL(14, s[1].h);
  TEST_ASSERT_EQUAL(0, s[2].h);
  TEST_ASSERT_EQUAL(36, s[3].y);
  TEST_ASSERT_EQUAL(12, s[3].h);
  g.fill(0);
  TEST_ASSERT_TRUE(g.rowKind(1) == RowKind::Normal);
  TEST_ASSERT_TRUE(g.rowKind(2) == RowKind::Normal);
}

void test_row_spans_cut_before_last_row() {
  Grid g(5, 3);
  g.setRowKind(0, RowKind::Big);
  g.setRowKind(1, RowKind::Big);
  std::vector<RowSpan> s = rowSpans(g, 12, 14);
  TEST_ASSERT_EQUAL(14, s[0].h);
  TEST_ASSERT_EQUAL(14, s[1].y);
  TEST_ASSERT_EQUAL(10, s[1].h);  // cut where the last row starts
  TEST_ASSERT_EQUAL(24, s[2].y);
}

void test_row_spans_pad_rows() {
  Grid g(5, 4);
  g.setRowPad(1, 7);
  std::vector<RowSpan> s = rowSpans(g, 12, 14);
  TEST_ASSERT_EQUAL(7, s[1].h);
  TEST_ASSERT_EQUAL(19, s[2].y);
  TEST_ASSERT_EQUAL(-1, g.rowPad(0));
  g.fill(0);  // clears pads with the row kinds
  TEST_ASSERT_EQUAL(-1, g.rowPad(1));
  TEST_ASSERT_EQUAL(24, rowSpans(g, 12, 14)[2].y);
}

void test_row_spans_shift() {
  Grid g(5, 3);
  g.setRowShift(1, 15);
  std::vector<RowSpan> s = rowSpans(g, 12, 14);
  TEST_ASSERT_EQUAL(0, s[0].x);
  TEST_ASSERT_EQUAL(15, s[1].x);
  g.fill(0);
  TEST_ASSERT_EQUAL(0, rowSpans(g, 12, 14)[1].x);
}

void test_right_edge_col() {
  Grid g(5, 3);
  TEST_ASSERT_EQUAL(-1, g.rightEdgeCol(1));
  g.clearDirty();
  g.setRightEdgeCol(1, 3);
  TEST_ASSERT_EQUAL(3, g.rightEdgeCol(1));
  TEST_ASSERT_TRUE(g.rowDirty(1));
  TEST_ASSERT_FALSE(g.rowDirty(0));
  g.fill(0);
  TEST_ASSERT_EQUAL(-1, g.rightEdgeCol(1));
}

void test_row_spans_scale() {
  Grid g(5, 6);
  g.setRowScale(1, 3);
  std::vector<RowSpan> s = rowSpans(g, 12, 14);
  TEST_ASSERT_EQUAL(36, s[1].h);
  TEST_ASSERT_EQUAL(48, s[2].y);
  TEST_ASSERT_EQUAL(3, g.rowScale(1));
  g.fill(0);
  TEST_ASSERT_EQUAL(1, g.rowScale(1));
  TEST_ASSERT_EQUAL(12, rowSpans(g, 12, 14)[1].h);
}

void test_grid_add_edges() {
  Grid g(4, 2);
  g.put(1, 0, U'a', 1, 2);
  g.addEdges(1, 0, kEdgeTop | kEdgeRight, 7);
  g.addEdges(1, 0, kEdgeLeft, 7);
  g.addEdges(9, 9, kEdgeTop, 7);  // out of range: ignored
  TEST_ASSERT_EQUAL(kEdgeTop | kEdgeRight | kEdgeLeft, g.at(1, 0).edges);
  TEST_ASSERT_EQUAL_HEX16(7, g.at(1, 0).edgeColor);
}

void test_grid_dirty() {
  Grid g(10, 3);
  g.clearDirty();
  g.put(1, 1, U'a', 1, 0);
  TEST_ASSERT_TRUE(g.rowDirty(1));
  TEST_ASSERT_FALSE(g.rowDirty(0));
  g.clearDirty();
  g.put(1, 1, U'a', 1, 0);
  TEST_ASSERT_FALSE(g.rowDirty(1));
  g.put(1, 1, U'a', 2, 0);
  TEST_ASSERT_TRUE(g.rowDirty(1));
  g.clearDirty();
  g.put(-1, 0, U'x', 1, 0);
  g.put(10, 0, U'x', 1, 0);
  g.put(0, 3, U'x', 1, 0);
  TEST_ASSERT_FALSE(g.rowDirty(0));
  TEST_ASSERT_EQUAL(3, g.putText(6, 2, U"hello", 1, 0, 3));
  TEST_ASSERT_EQUAL_HEX32(U'h', g.at(6, 2).cp);
  TEST_ASSERT_EQUAL_HEX32(U'e', g.at(7, 2).cp);
  TEST_ASSERT_EQUAL(2, g.putText(8, 1, U"hello", 1, 0, 9));
}

// Screens redraw from scratch each frame: fill, then put the same text back.
// Only rows that differ from what was last drawn are dirty.
void test_grid_redraw_same_frame_not_dirty() {
  Grid g(10, 3);
  g.putText(0, 1, U"hi", 1, 0, 10);
  g.clearDirty();
  g.fill(0);
  g.putText(0, 1, U"hi", 1, 0, 10);
  TEST_ASSERT_FALSE(g.rowDirty(1));
  g.fill(0);
  g.putText(0, 1, U"ho", 1, 0, 10);
  TEST_ASSERT_TRUE(g.rowDirty(1));
  TEST_ASSERT_FALSE(g.rowDirty(0));
  g.resize(10, 3);
  TEST_ASSERT_TRUE(g.rowDirty(0));
}

void test_time() {
  TEST_ASSERT_EQUAL_STRING("14:02", formatHHMM(kTs).c_str());
  TEST_ASSERT_EQUAL_STRING("Sat 25 Oct", formatDay(kTs).c_str());
  TEST_ASSERT_EQUAL_STRING("Sun 5 Oct", formatDay(1759622400000LL).c_str());
}

void test_compact_basic() {
  std::deque<CircMessage> d{msg("m1", "tardibyte",
                                "anyone else on the 4.0 beta yet? the grid build tools are finally in")};
  auto lines = body(layoutRoom(d, opts(TextSize::Compact, 53)));
  TEST_ASSERT_EQUAL(2, lines.size());
  TEST_ASSERT_EQUAL_STRING("14:02 tardibyte: anyone else on the 4.0 beta yet? the",
                           flat(lines[0]).c_str());
  TEST_ASSERT_EQUAL_STRING("                 grid build tools are finally in",
                           flat(lines[1]).c_str());
  TEST_ASSERT_EQUAL_STRING("m1", lines[1].messageId.c_str());
  const Theme& t = defaultTheme();
  TEST_ASSERT_EQUAL_HEX16(t.time, lines[0].spans[0].fg);
  TEST_ASSERT_EQUAL_HEX16(nickColor(defaultTheme(), "tardibyte", false), lines[0].spans[1].fg);
}

void test_compact_long_nick_indent() {
  std::deque<CircMessage> d{msg("m1", "averyveryverylongnick", std::string(80, 'w'))};
  auto lines = body(layoutRoom(d, opts(TextSize::Compact, 53)));
  TEST_ASSERT_TRUE(lines.size() >= 2);
  TEST_ASSERT_EQUAL_STRING("      w", flat(lines[1]).substr(0, 7).c_str());
}

void test_indent_to_nick_wraps_under_the_nick() {
  std::deque<CircMessage> d{msg("m1", "tardibyte",
                                "anyone else on the 4.0 beta yet? the grid build tools are finally in"),
                            msg("m2", "tardibyte", "waves at everyone in the room today")};
  d[1].isAction = true;
  LayoutOptions o = opts(TextSize::Compact, 40);
  o.indentToNick = true;
  auto lines = body(layoutRoom(d, o));
  TEST_ASSERT_EQUAL_STRING("14:02 tardibyte: anyone else on the 4.0", flat(lines[0]).c_str());
  TEST_ASSERT_EQUAL_STRING("      beta yet? the grid build tools are", flat(lines[1]).c_str());
  TEST_ASSERT_EQUAL_STRING("      finally in", flat(lines[2]).c_str());
  // An action wraps under the nick after "* ".
  TEST_ASSERT_EQUAL_STRING("14:02 * tardibyte waves at everyone in", flat(lines[3]).c_str());
  TEST_ASSERT_EQUAL_STRING("        the room today", flat(lines[4]).c_str());
}

void test_paper_theme_bolds_nicks() {
  std::deque<CircMessage> d{msg("m1", "tardibyte", "hi")};
  LayoutOptions o = opts(TextSize::Compact, 40);
  TEST_ASSERT_FALSE(layoutRoom(d, o).back().spans[1].bold);
  o.theme = &paperTheme();
  auto l = layoutRoom(d, o).back();
  TEST_ASSERT_EQUAL_STRING("tardibyte", u32ToUtf8(l.spans[1].text).c_str());
  TEST_ASSERT_TRUE(l.spans[1].bold);
  TEST_ASSERT_FALSE(l.spans[0].bold);
  TEST_ASSERT_FALSE(l.spans[2].bold);
}

void test_compact_day_divider_first() {
  std::deque<CircMessage> d{msg("m1", "a", "one"), msg("m2", "b", "two", kTs + 60000),
                            msg("m3", "c", "three", kTs + 86400000LL)};
  auto lines = layoutRoom(d, opts(TextSize::Compact, 53));
  TEST_ASSERT_EQUAL(5, lines.size());
  TEST_ASSERT_TRUE(lines[0].divider);
  TEST_ASSERT_EQUAL_STRING("", lines[0].messageId.c_str());
  std::string div = flat(lines[0]);
  TEST_ASSERT_EQUAL(0, div.find("\xe2\x94\x80\xe2\x94\x80 Sat 25 Oct "));
  TEST_ASSERT_EQUAL(53, width(lines[0]));
  TEST_ASSERT_EQUAL_HEX16(defaultTheme().dim, lines[0].spans[0].fg);
  TEST_ASSERT_FALSE(lines[1].divider);
  TEST_ASSERT_FALSE(lines[2].divider);
  TEST_ASSERT_TRUE(lines[3].divider);
  TEST_ASSERT_TRUE(flat(lines[3]).find("Sun 26 Oct") != std::string::npos);
}

void test_comfortable_layout() {
  std::deque<CircMessage> d{msg("m1", "tardibyte", "hi"),
                            msg("m2", "genghis_khan_the_great", std::string(40, 'z'))};
  auto lines = body(layoutRoom(d, opts(TextSize::Comfortable, 40)));
  TEST_ASSERT_EQUAL_STRING("tardibyte  hi", flat(lines[0]).c_str());
  TEST_ASSERT_EQUAL_STRING("genghis_k\xe2\x80\xa6 zzzzzzzzzzzzzzzzzzzzzzzzzzzzz",
                           flat(lines[1]).c_str());
  TEST_ASSERT_EQUAL_STRING("           zzzzzzzzzzz", flat(lines[2]).c_str());
}

void test_comfortable_minute_divider() {
  std::deque<CircMessage> d{msg("m1", "a", "one"), msg("m2", "b", "two", kTs + 30000),
                            msg("m3", "c", "three", kTs + 60000)};
  auto lines = layoutRoom(d, opts(TextSize::Comfortable, 40));
  int dividers = 0;
  for (const auto& l : lines) dividers += l.divider;
  TEST_ASSERT_EQUAL(2, dividers);
  TEST_ASSERT_TRUE(lines[0].divider);
  TEST_ASSERT_EQUAL(0, flat(lines[0]).find("\xe2\x94\x80\xe2\x94\x80 14:02 "));
  TEST_ASSERT_EQUAL(40, width(lines[0]));
  TEST_ASSERT_TRUE(lines[3].divider);
  TEST_ASSERT_TRUE(flat(lines[3]).find("14:03") != std::string::npos);
}

void test_action_line() {
  CircMessage m = msg("m1", "rain", "slaps tardibyte around a bit with a large trout");
  m.isAction = true;
  std::deque<CircMessage> d{m};
  auto c = body(layoutRoom(d, opts(TextSize::Compact, 53)));
  TEST_ASSERT_EQUAL(0, flat(c[0]).find("14:02 * rain slaps tardibyte"));
  TEST_ASSERT_EQUAL_HEX16(defaultTheme().sys, c[0].spans.back().fg);
  auto f = body(layoutRoom(d, opts(TextSize::Comfortable, 40)));
  TEST_ASSERT_EQUAL(0, flat(f[0]).find("* rain slaps tardibyte"));
}

void test_deleted() {
  CircMessage m = msg("m1", "rain", "[DELETED]");
  m.deleted = true;
  std::deque<CircMessage> d{m};
  auto lines = body(layoutRoom(d, opts(TextSize::Compact, 53)));
  TEST_ASSERT_EQUAL(1, lines.size());
  TEST_ASSERT_EQUAL_STRING("14:02 rain: [deleted]", flat(lines[0]).c_str());
  TEST_ASSERT_EQUAL_HEX16(defaultTheme().dim, lines[0].spans.back().fg);
}

void test_spoiler_hidden_then_revealed() {
  CircMessage m = msg("m1", "rain", "snape kills");
  m.styles = {"spoiler"};
  std::deque<CircMessage> d{m};
  LayoutOptions o = opts(TextSize::Compact, 53);
  auto hidden = body(layoutRoom(d, o));
  TEST_ASSERT_TRUE(flat(hidden[0]).find("spoiler") != std::string::npos);
  TEST_ASSERT_TRUE(flat(hidden[0]).find("snape") == std::string::npos);
  std::set<std::string> revealed{"m1"};
  o.revealed = &revealed;
  auto shown = body(layoutRoom(d, o));
  TEST_ASSERT_EQUAL_STRING("14:02 rain: snape kills", flat(shown[0]).c_str());
}

void test_eightball_fortune() {
  CircMessage e = msg("m1", "rain", "will it work?");
  e.isEightball = true;
  e.eightballAnswer = "Ask again later";
  CircMessage f = msg("m2", "rain", "");
  f.isFortune = true;
  f.fortuneText = "You will ship.";
  std::deque<CircMessage> d{e, f};
  auto lines = body(layoutRoom(d, opts(TextSize::Compact, 53)));
  TEST_ASSERT_EQUAL_STRING(
      "14:02 rain: \xf0\x9f\x8e\xb1 will it work? \xe2\x86\x92 Ask again later",
      flat(lines[0]).c_str());
  TEST_ASSERT_EQUAL_STRING("14:02 rain: \xf0\x9f\xa5\xa0 You will ship.", flat(lines[1]).c_str());
}

void test_art_clipped() {
  // 70 x's then 10 y's, base64.
  CircMessage m = msg("m1", "rain",
                      "eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4"
                      "eHh4eHh4eHh4eHh4eHh4eAp5eXl5eXl5eXl5Cg==");
  m.styles = {"art"};
  std::deque<CircMessage> d{m};
  auto lines = body(layoutRoom(d, opts(TextSize::Compact, 53)));
  TEST_ASSERT_EQUAL(3, lines.size());
  TEST_ASSERT_EQUAL_STRING("14:02 rain:", flat(lines[0]).c_str());
  TEST_ASSERT_EQUAL_STRING(std::string(53, 'x').c_str(), flat(lines[1]).c_str());
  TEST_ASSERT_EQUAL_STRING("yyyyyyyyyy", flat(lines[2]).c_str());
  for (const auto& l : lines) TEST_ASSERT_TRUE(width(l) <= 53);
}

void test_image_only_no_double_url() {
  CircMessage m = msg("m1", "rain", "https://b.io/i.png");
  m.imageUrl = "https://b.io/i.png";
  CircMessage g = msg("m2", "rain", "look");
  g.gifUrl = "https://t.co/x.gif";
  CircMessage s = msg("m3", "rain", "");
  s.hasAudio = true;
  s.audio.artist = "Artist";
  s.audio.title = "Song";
  std::deque<CircMessage> d{m, g, s};
  auto lines = body(layoutRoom(d, opts(TextSize::Compact, 53)));
  TEST_ASSERT_EQUAL(4, lines.size());
  TEST_ASSERT_EQUAL_STRING("14:02 rain: [img] https://b.io/i.png", flat(lines[0]).c_str());
  TEST_ASSERT_EQUAL_STRING("14:02 rain: look", flat(lines[1]).c_str());
  TEST_ASSERT_EQUAL_STRING("            [gif] https://t.co/x.gif", flat(lines[2]).c_str());
  TEST_ASSERT_EQUAL_STRING("14:02 rain: [song] Artist \xe2\x80\x93 Song", flat(lines[3]).c_str());
}

void test_mention_tint() {
  std::deque<CircMessage> d{msg("m1", "rain", "hey @OuMike " + std::string(30, 'q')),
                            msg("m2", "rain", "hey all")};
  auto lines = body(layoutRoom(d, opts(TextSize::Compact, 53)));
  TEST_ASSERT_EQUAL(3, lines.size());
  TEST_ASSERT_TRUE(lines[0].mentionTint);
  TEST_ASSERT_TRUE(lines[1].mentionTint);
  TEST_ASSERT_FALSE(lines[2].mentionTint);
}

void test_self_gold() {
  std::deque<CircMessage> d{msg("m1", "oumike", "me")};
  auto lines = body(layoutRoom(d, opts(TextSize::Compact, 53)));
  TEST_ASSERT_EQUAL_HEX16(0xFE8C, lines[0].spans[1].fg);
}

void test_muted_skipped() {
  std::deque<CircMessage> d{msg("m1", "Troll", "spam"), msg("m2", "rain", "ok")};
  std::set<std::string> muted{"troll"};  // lower-cased
  LayoutOptions o = opts(TextSize::Compact, 53);
  o.muted = &muted;
  auto lines = body(layoutRoom(d, o));
  TEST_ASSERT_EQUAL(1, lines.size());
  TEST_ASSERT_EQUAL_STRING("m2", lines[0].messageId.c_str());
}

void test_long_no_space_message() {
  std::deque<CircMessage> d{msg("m1", "x", std::string(2048, 'a'))};
  auto lines = body(layoutRoom(d, opts(TextSize::Compact, 53)));
  // Body starts at 6 + 1 + 2 = 9, so 44 cells per line.
  const int w = 53 - 9;
  TEST_ASSERT_EQUAL((2048 + w - 1) / w, lines.size());
  for (const auto& l : lines) TEST_ASSERT_TRUE(width(l) <= 53);
}

void test_emoji_body() {
  std::deque<CircMessage> d{msg("m1", "rain", "\xf0\x9f\x8e\xb2\xf0\x9f\x8e\xb2")};
  auto lines = body(layoutRoom(d, opts(TextSize::Compact, 53)));
  TEST_ASSERT_EQUAL(1, lines.size());
  TEST_ASSERT_EQUAL(12 + 2, width(lines[0]));
}

// ---- Feed ----

static const int64_t kMin = 60 * 1000LL, kHour = 60 * kMin, kDay = 24 * kHour;

static Entry feedEntry() {
  Entry e;
  e.id = "e1";
  e.author = "tardibyte";
  e.title = "Hello world";
  e.body = "First line\n\nSecond paragraph about **spiders**.";
  e.createdMs = kTs - 3 * kHour;
  e.replies = 5;
  return e;
}

static EntryLayoutOptions entryOpts(bool revealed = false) {
  EntryLayoutOptions o;
  o.cols = 40;
  o.size = TextSize::Comfortable;
  o.nowMs = kTs;
  o.self = "oumike";
  o.revealed = revealed;
  return o;
}

static bool anyLineContains(const std::vector<DisplayLine>& ls, const std::string& s) {
  for (const auto& l : ls)
    if (flat(l).find(s) != std::string::npos) return true;
  return false;
}

void test_relative_age() {
  TEST_ASSERT_EQUAL_STRING("now", relativeAge(kTs - 30000, kTs).c_str());
  TEST_ASSERT_EQUAL_STRING("5m", relativeAge(kTs - 5 * kMin, kTs).c_str());
  TEST_ASSERT_EQUAL_STRING("3h", relativeAge(kTs - 3 * kHour, kTs).c_str());
  TEST_ASSERT_EQUAL_STRING("2d", relativeAge(kTs - 2 * kDay, kTs).c_str());
  TEST_ASSERT_EQUAL_STRING("25 Oct", relativeAge(kTs, kTs + 7 * kDay).c_str());
}

void test_feed_row() {
  Entry e = feedEntry();
  const Theme& t = defaultTheme();
  FeedRow r = layoutFeedRow(e, true, kTs, 40, t);
  TEST_ASSERT_TRUE(r.line1 == U"tardibyte \u00b7 3h \u00b7 \u21a95 \u2605");
  TEST_ASSERT_EQUAL_STRING("Hello world", u32ToUtf8(r.line2).c_str());
  TEST_ASSERT_EQUAL_HEX16(t.dim, r.fg2);
  TEST_ASSERT_EQUAL_HEX16(nickColor(defaultTheme(), "tardibyte", false), r.fg1);

  e.title.clear();
  r = layoutFeedRow(e, false, kTs, 40, t);
  TEST_ASSERT_TRUE(r.line1 == U"tardibyte \u00b7 3h \u00b7 \u21a95");
  TEST_ASSERT_EQUAL_STRING("First line", u32ToUtf8(r.line2).c_str());

  e.contentWarning = "spiders";
  r = layoutFeedRow(e, false, kTs, 40, t);
  TEST_ASSERT_TRUE(r.line2 == U"CW: spiders");

  e.contentWarning.clear();
  e.nsfw = true;
  r = layoutFeedRow(e, false, kTs, 40, t);
  TEST_ASSERT_TRUE(r.line2 == U"CW: NSFW");

  e = feedEntry();
  e.title = "A very long title that goes past twenty columns";
  r = layoutFeedRow(e, true, kTs, 20, t);
  TEST_ASSERT_TRUE(r.line1.size() <= 20);
  TEST_ASSERT_TRUE(r.line2.size() <= 20);

  // The header line can be cut narrower, for its larger font.
  e = feedEntry();
  r = layoutFeedRow(e, true, kTs, 40, t, 10);
  TEST_ASSERT_TRUE(r.line1.size() <= 10);
  TEST_ASSERT_EQUAL_STRING("Hello world", u32ToUtf8(r.line2).c_str());

  e.deleted = true;
  r = layoutFeedRow(e, false, kTs, 40, t);
  TEST_ASSERT_TRUE(r.line2 == U"[deleted]");
}

void test_song_row() {
  Entry e = feedEntry();
  e.song = Song{"Boards", "Roygbiv", "ambient", "https://youtu.be/x"};
  const Theme& t = defaultTheme();
  FeedRow r = layoutSongRow(e, kTs, 40, t);
  TEST_ASSERT_TRUE(r.line1 == U"Boards \u2013 Roygbiv");
  TEST_ASSERT_TRUE(r.line2 == U"ambient \u00b7 tardibyte \u00b7 3h \u00b7 \u21a95");
  TEST_ASSERT_TRUE(layoutSongRow(e, kTs, 40, t, 5).line1 == U"Board");
  e.contentWarning = "loud";
  r = layoutSongRow(e, kTs, 40, t);
  TEST_ASSERT_TRUE(r.line1 == U"CW: loud");
  TEST_ASSERT_TRUE(r.line2 == U"tardibyte \u00b7 3h \u00b7 \u21a95");
  e.deleted = true;
  TEST_ASSERT_TRUE(layoutSongRow(e, kTs, 40, t).line1 == U"[deleted]");
  e = feedEntry();  // no song: the Feed's row
  TEST_ASSERT_TRUE(layoutSongRow(e, kTs, 40, t).line2 == layoutFeedRow(e, false, kTs, 40, t).line2);
}

void test_self_gold_ignores_case() {
  std::deque<CircMessage> d{msg("m1", "OuMike", "me")};
  auto lines = body(layoutRoom(d, opts(TextSize::Compact, 53)));
  TEST_ASSERT_EQUAL_HEX16(0xFE8C, lines[0].spans[1].fg);
  Entry e = feedEntry();
  e.author = "OuMike";
  std::deque<Reply> none;
  auto ls = layoutEntry(e, none, entryOpts());
  TEST_ASSERT_EQUAL_HEX16(0xFE8C, ls[0].spans[0].fg);
}

void test_entry_layout_reveal() {
  Entry e = feedEntry();
  e.contentWarning = "spiders";
  e.topics = {"t1", "t2"};
  e.isPublic = true;
  std::deque<Reply> none;
  auto ls = layoutEntry(e, none, entryOpts(false));
  TEST_ASSERT_TRUE(flat(ls[0]) == "tardibyte \xc2\xb7 3h");
  TEST_ASSERT_EQUAL_STRING("#t1 #t2 \xc2\xb7 public", flat(ls[1]).c_str());
  TEST_ASSERT_FALSE(anyLineContains(ls, "Second paragraph"));
  TEST_ASSERT_TRUE(anyLineContains(ls, "CW: spiders"));
  for (const auto& l : ls)
    if (!l.divider) TEST_ASSERT_EQUAL_STRING("e1", l.messageId.c_str());
  ls = layoutEntry(e, none, entryOpts(true));
  TEST_ASSERT_TRUE(anyLineContains(ls, "Second paragraph"));
  TEST_ASSERT_FALSE(anyLineContains(ls, "CW: spiders"));
  for (const auto& l : ls) TEST_ASSERT_TRUE(width(l) <= 40);
}

static Entry eventEntry() {
  Entry e = feedEntry();
  e.hasEvent = true;
  e.event.title = "Winter meetup";
  e.event.location = "The Basement";
  e.event.link = "https://example.org/meetup";
  e.event.startMs = 1798135200000LL;  // Thu 24 Dec 2026 18:00 UTC
  e.event.endMs = e.event.startMs + 3 * kHour;
  e.event.utcOffsetMin = 60;
  return e;
}

void test_event_text() {
  TEST_ASSERT_EQUAL_STRING("UTC", utcOffsetLabel(0).c_str());
  TEST_ASSERT_EQUAL_STRING("UTC+1", utcOffsetLabel(60).c_str());
  TEST_ASSERT_EQUAL_STRING("UTC-3", utcOffsetLabel(-180).c_str());
  TEST_ASSERT_EQUAL_STRING("UTC+5:30", utcOffsetLabel(330).c_str());
  TEST_ASSERT_EQUAL_STRING("UTC-9:30", utcOffsetLabel(-570).c_str());

  const int64_t start = 1798135200000LL;
  TEST_ASSERT_EQUAL_STRING("Thu 24 Dec 19:00\xe2\x80\x93" "22:00", eventTimeAt(start, start + 3 * kHour, 60).c_str());
  TEST_ASSERT_EQUAL_STRING("Thu 24 Dec 23:00 \xe2\x80\x93 Fri 25 Dec 02:00",
                           eventTimeAt(start + 4 * kHour, start + 7 * kHour, 60).c_str());
  TEST_ASSERT_EQUAL_STRING("Thu 24 Dec 19:00", eventTimeAt(start, -1, 60).c_str());
  TEST_ASSERT_EQUAL_STRING("Thu 24 Dec 15:00", eventTimeAt(start, -1, -180).c_str());
  // Before 1970 the day still floors.
  TEST_ASSERT_EQUAL_STRING("Wed 31 Dec 23:00", eventTimeAt(-kHour, -1, 0).c_str());

  TEST_ASSERT_EQUAL(0, localOffsetMinutes(start));  // the test runs at TZ=UTC0

  TEST_ASSERT_EQUAL_STRING("12 going \xc2\xb7 you're going", attendanceText(Attendance{true, true, true, 12}).c_str());
  TEST_ASSERT_EQUAL_STRING("1 going", attendanceText(Attendance{true, false, true, 1}).c_str());
  TEST_ASSERT_EQUAL_STRING("nobody going yet \xc2\xb7 closed", attendanceText(Attendance{true, false, false, 0}).c_str());
}

void test_entry_layout_event() {
  Entry e = eventEntry();
  std::deque<Reply> none;
  Attendance a{true, true, true, 12};
  EntryLayoutOptions o = entryOpts();
  o.attendance = &a;
  o.localOffsetMin = 0;
  auto ls = layoutEntry(e, none, o);
  TEST_ASSERT_EQUAL_STRING("\xe2\x97\x86 Winter meetup", flat(ls[1]).c_str());
  TEST_ASSERT_EQUAL_HEX16(defaultTheme().sys, ls[1].spans[0].fg);
  TEST_ASSERT_EQUAL_STRING("Thu 24 Dec 19:00\xe2\x80\x93" "22:00 UTC+1", flat(ls[2]).c_str());
  TEST_ASSERT_EQUAL_STRING("your time: Thu 24 Dec 18:00\xe2\x80\x93" "21:00", flat(ls[3]).c_str());
  TEST_ASSERT_EQUAL_STRING("at The Basement", flat(ls[4]).c_str());
  TEST_ASSERT_EQUAL_STRING("https://example.org/meetup", flat(ls[5]).c_str());
  TEST_ASSERT_EQUAL_STRING("12 going \xc2\xb7 you're going", flat(ls[6]).c_str());
  TEST_ASSERT_TRUE(anyLineContains(ls, "First line"));
  for (const auto& l : ls) TEST_ASSERT_TRUE(width(l) <= 40);

  // Same offset as the author: no "your time"; unknown attendance: no line.
  o.localOffsetMin = 60;
  o.attendance = nullptr;
  ls = layoutEntry(e, none, o);
  TEST_ASSERT_FALSE(anyLineContains(ls, "your time"));
  TEST_ASSERT_FALSE(anyLineContains(ls, "going"));

  // Behind a content warning, the event stays hidden with the body.
  e.contentWarning = "spoilers";
  ls = layoutEntry(e, none, o);
  TEST_ASSERT_FALSE(anyLineContains(ls, "Winter meetup"));
  e.contentWarning.clear();
  e.deleted = true;
  ls = layoutEntry(e, none, o);
  TEST_ASSERT_FALSE(anyLineContains(ls, "Winter meetup"));
}

void test_entry_layout_threading() {
  Entry e = feedEntry();
  std::deque<Reply> replies;
  Reply a;
  a.id = "r1";
  a.author = "rain";
  a.body = "top-level reply";
  a.createdMs = kTs - kHour;
  Reply b;
  b.id = "r2";
  b.parentId = "r1";
  b.parentAuthor = "tardibyte";
  b.author = "oumike";
  b.body = "nested reply";
  b.createdMs = kTs - kMin;
  replies.push_back(a);
  replies.push_back(b);
  auto ls = layoutEntry(e, replies, entryOpts());
  TEST_ASSERT_TRUE(anyLineContains(ls, "\xe2\x94\x80\xe2\x94\x80 5 replies \xe2\x94\x80\xe2\x94\x80"));
  int marker = -1, nested = -1;
  for (int i = 0; i < static_cast<int>(ls.size()); ++i) {
    if (flat(ls[i]) == "\xe2\x86\xb3 @tardibyte") marker = i;
    if (flat(ls[i]).find("nested reply") != std::string::npos) nested = i;
  }
  TEST_ASSERT_TRUE(marker >= 0);
  TEST_ASSERT_EQUAL(marker + 1, nested);
  TEST_ASSERT_EQUAL_STRING("r2", ls[marker].messageId.c_str());
  TEST_ASSERT_EQUAL_HEX16(defaultTheme().dim, ls[marker].spans[0].fg);
  TEST_ASSERT_EQUAL_STRING("r2", ls[nested].messageId.c_str());
  for (const auto& l : ls)
    if (flat(l).find("top-level reply") != std::string::npos)
      TEST_ASSERT_EQUAL_STRING("r1", l.messageId.c_str());
}

void test_entry_layout_truncated() {
  Entry e = feedEntry();
  e.truncated = true;
  e.attachments = {"[img] https://x/y.png"};
  std::deque<Reply> none;
  auto ls = layoutEntry(e, none, entryOpts());
  int last = -1;
  for (int i = 0; i < static_cast<int>(ls.size()); ++i)
    if (ls[i].messageId == "e1") last = i;
  TEST_ASSERT_TRUE(last >= 1);
  TEST_ASSERT_TRUE(flat(ls[last]) == "\xe2\x80\xa6 read the rest on the web");
  TEST_ASSERT_TRUE(flat(ls[last - 1]) == "[img] https://x/y.png");
}

void test_entry_layout_deleted() {
  Entry e = feedEntry();
  e.deleted = true;
  std::deque<Reply> replies;
  Reply r;
  r.id = "r1";
  r.author = "rain";
  r.deleted = true;
  r.createdMs = kTs;
  replies.push_back(r);
  auto ls = layoutEntry(e, replies, entryOpts());
  int n = 0;
  for (const auto& l : ls) {
    if (flat(l) == "[deleted]") {
      ++n;
      TEST_ASSERT_EQUAL_STRING("e1", l.messageId.c_str());
      TEST_ASSERT_EQUAL_HEX16(defaultTheme().dim, l.spans.back().fg);
    }
  }
  TEST_ASSERT_EQUAL(1, n);
  TEST_ASSERT_FALSE(anyLineContains(ls, "Second paragraph"));
  bool replyDeleted = false;
  for (const auto& l : ls)
    if (l.messageId == "r1" && flat(l).find("[deleted]") != std::string::npos) replyDeleted = true;
  TEST_ASSERT_TRUE(replyDeleted);
}

static const SplashLine* findRole(const std::vector<SplashLine>& v, SplashRole r) {
  for (const auto& l : v)
    if (l.role == r) return &l;
  return nullptr;
}

static void checkSplashFits(int cols, int rows) {
  auto v = splashLayout(cols, rows, "v0.1.0 \u00b7 M9");
  TEST_ASSERT_FALSE(v.empty());
  int top = rows, bottom = -1;
  for (const auto& l : v) {
    int w = static_cast<int>(utf8Length(l.text));
    TEST_ASSERT_TRUE(l.col >= 0);
    TEST_ASSERT_TRUE(l.col + w <= cols);
    TEST_ASSERT_TRUE(l.row >= 0 && l.row < rows);
    top = std::min(top, l.row);
    bottom = std::max(bottom, l.row);
  }
  // Vertically centred: the gaps above and below differ by at most one row.
  TEST_ASSERT_TRUE(std::abs(top - (rows - 1 - bottom)) <= 1);
  const SplashLine* title = findRole(v, SplashRole::Title);
  TEST_ASSERT_NOT_NULL(title);
  TEST_ASSERT_EQUAL_STRING("Monster for Cyberspace", title->text.c_str());
  int w = static_cast<int>(utf8Length(title->text));
  TEST_ASSERT_TRUE(std::abs(title->col - (cols - w - title->col)) <= 1);
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Detail));
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Prompt));
}

void test_splash_fits_both_text_sizes() {
  checkSplashFits(40, 15);
  checkSplashFits(53, 20);
}

void test_splash_art_is_one_block() {
  auto v = splashLayout(40, 15, "v0.1.0 \u00b7 M9");
  int col = -1, n = 0;
  for (const auto& l : v) {
    if (l.role != SplashRole::Art) continue;
    if (col < 0) col = l.col;
    TEST_ASSERT_EQUAL(col, l.col);  // shared left edge keeps the drawing intact
    ++n;
  }
  TEST_ASSERT_TRUE(n >= 4);
}

static std::vector<const SplashLine*> bubble(const std::vector<SplashLine>& v) {
  std::vector<const SplashLine*> out;
  for (const auto& l : v)
    if (l.role == SplashRole::Bubble) out.push_back(&l);
  return out;
}

void test_splash_bubble_beside_the_monster() {
  auto v = splashLayout(40, 15, "v0.1.0 \u00b7 M9", "boo");
  auto b = bubble(v);
  TEST_ASSERT_EQUAL(3, int(b.size()));
  const SplashLine* art = findRole(v, SplashRole::Art);
  TEST_ASSERT_NOT_NULL(art);
  TEST_ASSERT_EQUAL_STRING(".-----.", b[0]->text.c_str());
  TEST_ASSERT_EQUAL_STRING("< boo |", b[1]->text.c_str());
  TEST_ASSERT_EQUAL_STRING("'-----'", b[2]->text.c_str());
  TEST_ASSERT_EQUAL(art->row, b[0]->row);
  TEST_ASSERT_TRUE(b[0]->col > art->col + 12);
  for (const auto& l : v) TEST_ASSERT_TRUE(l.col + int(utf8Length(l.text)) <= 40);
}

void test_splash_bubble_wraps_long_words() {
  const char* say = "We've been trying to reach you about your car's extended warranty.";
  for (int cols : {30, 40, 60}) {
    auto v = splashLayout(cols, 20, "v0.1.0", say);
    auto b = bubble(v);
    TEST_ASSERT_TRUE(b.size() >= 4);
    std::string joined;
    for (size_t i = 1; i + 1 < b.size(); ++i) {
      const std::string& t = b[i]->text;
      TEST_ASSERT_EQUAL(int(utf8Length(b[0]->text)), int(utf8Length(t)));
      TEST_ASSERT_EQUAL_CHAR(i == 1 ? '<' : '|', t[0]);
      joined += t.substr(2, t.size() - 4);
    }
    TEST_ASSERT_TRUE(joined.find("warranty.") != std::string::npos);
    for (const auto& l : v) {
      TEST_ASSERT_TRUE(l.col >= 0 && l.col + int(utf8Length(l.text)) <= cols);
      TEST_ASSERT_TRUE(l.row >= 0 && l.row < 20);
    }
  }
}

void test_splash_drops_bubble_without_room() {
  auto v = splashLayout(16, 15, "v0.1.0", "meow");
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Art));
  TEST_ASSERT_TRUE(bubble(v).empty());
}

void test_splash_scales_art_on_a_big_grid() {
  // The X4: 60 x 50 cells, up to 4x.
  auto v = splashLayout(60, 50, "v0.1.0 \u00b7 X4", "boo", 4);
  const SplashLine* art = findRole(v, SplashRole::Art);
  TEST_ASSERT_NOT_NULL(art);
  TEST_ASSERT_EQUAL(4, art->scale);
  int artEnd = 0, bubbleEnd = -1;
  for (const auto& l : v) {
    const int w = int(utf8Length(l.text)) * l.scale;
    // A scaled line's col counts scaled cells.
    TEST_ASSERT_TRUE(l.col * l.scale + w <= 60);
    if (l.role == SplashRole::Art) artEnd = std::max(artEnd, l.row + 1);
    if (l.role == SplashRole::Bubble) bubbleEnd = std::max(bubbleEnd, l.row + 1);
    else if (l.role != SplashRole::Art) TEST_ASSERT_EQUAL(1, l.scale);
  }
  // The bubble goes above the big monster, its tail pointing down.
  auto b = bubble(v);
  TEST_ASSERT_EQUAL(3, int(b.size()));
  TEST_ASSERT_TRUE(bubbleEnd <= art->row);
  TEST_ASSERT_EQUAL_STRING("| boo |", b[1]->text.c_str());
  TEST_ASSERT_TRUE(b[2]->text.find('v') != std::string::npos);
  // Drawn heights (art rows 4 tall) fit the grid.
  const SplashLine* prompt = findRole(v, SplashRole::Prompt);
  TEST_ASSERT_TRUE(prompt->row + (artEnd - art->row) * 3 < 50);
}

void test_splash_scale_needs_room() {
  // The M9's grid gets the art at 1x even when 4x is allowed.
  auto v = splashLayout(40, 15, "v0.1.0", "boo", 4);
  TEST_ASSERT_EQUAL(1, findRole(v, SplashRole::Art)->scale);
  TEST_ASSERT_EQUAL_STRING("< boo |", bubble(v)[1]->text.c_str());
}

void test_monster_words_shuffle() {
  MonsterWords w;
  const std::vector<std::string>& words = defaultMascotPhrases();
  std::string last;
  uint32_t r = 7;
  for (int round = 0; round < 20; ++round) {
    std::vector<std::string> seen;
    for (size_t i = 0; i < words.size(); ++i) {
      r = r * 1103515245u + 12345u;
      std::string s = w.next(r, words);
      TEST_ASSERT_TRUE(s != last);  // never the same twice running
      last = s;
      for (const auto& x : seen) TEST_ASSERT_FALSE(x == s);
      seen.push_back(s);
    }
  }
}

void test_words_empty_means_defaults() {
  MonsterWords w;
  const std::vector<std::string>& words = defaultMascotPhrases();
  for (uint32_t r = 1; r < 20; ++r) {
    std::string s = w.next(r * 2654435761u, {});
    TEST_ASSERT_TRUE(std::find(words.begin(), words.end(), s) != words.end());
  }
}

void test_words_custom() {
  MonsterWords w;
  w.next(3, defaultMascotPhrases());  // a changed list restarts the round
  const std::vector<std::string> ab = {"a", "b"};
  std::string last;
  uint32_t r = 11;
  for (int i = 0; i < 20; ++i) {
    r = r * 1103515245u + 12345u;
    std::string s = w.next(r, ab);
    TEST_ASSERT_TRUE(s == "a" || s == "b");
    TEST_ASSERT_TRUE(s != last);
    last = s;
  }
}

void test_words_single() {
  MonsterWords w;
  for (uint32_t r = 0; r < 10; ++r) TEST_ASSERT_EQUAL_STRING("x", w.next(r, {"x"}).c_str());
}

void test_splash_custom_art() {
  const std::vector<std::string> art = {"(o o)", "/|_|\\"};
  auto v = splashLayout(40, 15, "v0.1.0", {}, 1, &art);
  std::vector<const SplashLine*> a;
  for (const auto& l : v)
    if (l.role == SplashRole::Art) a.push_back(&l);
  TEST_ASSERT_EQUAL(2, int(a.size()));
  TEST_ASSERT_EQUAL_STRING("(o o)", a[0]->text.c_str());
  TEST_ASSERT_EQUAL_STRING("/|_|\\", a[1]->text.c_str());
  TEST_ASSERT_EQUAL((40 - 5) / 2, a[0]->col);  // widest line 5, centred
  TEST_ASSERT_EQUAL(a[0]->col, a[1]->col);
  TEST_ASSERT_EQUAL(a[0]->row + 1, a[1]->row);
}

void test_splash_blank_art_is_fluffy() {
  const std::vector<std::string> blank = {"  ", ""}, none;
  auto fluffy = splashLayout(40, 15, "v0.1.0");
  for (const auto* art : {&blank, &none}) {
    auto v = splashLayout(40, 15, "v0.1.0", {}, 1, art);
    TEST_ASSERT_EQUAL(int(fluffy.size()), int(v.size()));
    for (size_t i = 0; i < v.size(); ++i) TEST_ASSERT_EQUAL_STRING(fluffy[i].text.c_str(), v[i].text.c_str());
  }
}

void test_splash_drops_art_when_too_small() {
  auto v = splashLayout(24, 6, "v0.1.0 \u00b7 WioL2");
  TEST_ASSERT_NULL(findRole(v, SplashRole::Art));
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Title));
  for (const auto& l : v) TEST_ASSERT_TRUE(l.col + static_cast<int>(utf8Length(l.text)) <= 24);
}

// Every line inside the grid, and nothing drawn over the art.
static void checkInside(const std::vector<SplashLine>& v, int cols, int rows) {
  for (const auto& l : v) {
    TEST_ASSERT_TRUE(l.row >= 0 && l.row < rows);
    TEST_ASSERT_TRUE(l.col >= 0 && l.col + int(utf8Length(l.text)) <= cols);
  }
  for (const auto& a : v) {
    if (a.role != SplashRole::Art) continue;
    for (const auto& l : v) {
      if (l.role == SplashRole::Art || l.row != a.row) continue;
      const bool apart = l.col >= a.col + int(utf8Length(a.text)) ||
                         a.col >= l.col + int(utf8Length(l.text));
      TEST_ASSERT_TRUE(apart);
    }
  }
}

void test_splash_fits_40x11() {
  // The Cardputer ADV: 240 x 135 at 6 x 12 cells.
  auto v = splashLayout(40, 11, "v0.1.9 \u00b7 Cardputer ADV", "boo");
  checkInside(v, 40, 11);
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Art));
  TEST_ASSERT_EQUAL(3, int(bubble(v).size()));
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Title));
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Detail));
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Prompt));
}

void test_splash_drops_detail_then_bubble_when_short() {
  auto v = splashLayout(40, 9, "v0.1.9", "boo");
  checkInside(v, 40, 9);
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Art));
  TEST_ASSERT_NULL(findRole(v, SplashRole::Detail));
  TEST_ASSERT_FALSE(bubble(v).empty());
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Title));
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Prompt));
  // A three-row monster under a six-row bubble: at 7 rows the bubble goes too.
  const std::vector<std::string> art = {"(o o)", "/|_|\\", " ^ ^"};
  const char* say = "We've been trying to reach you about your car's extended warranty.";
  v = splashLayout(40, 11, "v0.1.9", say, 1, &art);
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Detail));
  TEST_ASSERT_TRUE(bubble(v).size() > art.size());
  v = splashLayout(40, 9, "v0.1.9", say, 1, &art);
  checkInside(v, 40, 9);
  TEST_ASSERT_NULL(findRole(v, SplashRole::Detail));
  TEST_ASSERT_FALSE(bubble(v).empty());
  v = splashLayout(40, 7, "v0.1.9", say, 1, &art);
  checkInside(v, 40, 7);
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Art));
  TEST_ASSERT_NULL(findRole(v, SplashRole::Detail));
  TEST_ASSERT_TRUE(bubble(v).empty());
  TEST_ASSERT_NOT_NULL(findRole(v, SplashRole::Prompt));
}

void test_splash_long_phrase_never_overruns() {
  // One 80-character word, and 80 characters of short words.
  std::string words;
  while (words.size() < 80) words += "mo ";
  const std::string detail = "v0.1.9 \u00b7 " + std::string(60, 'd');
  for (const std::string& say : {std::string(80, 'x'), words.substr(0, 80)})
    for (int rows : {7, 9, 11}) checkInside(splashLayout(40, rows, detail, say), 40, rows);
}

void test_button_grid_three_columns() {
  // 53 cols, rows 2..18: four rows of 3-row buttons with a blank row between.
  ButtonGrid b = buttonGrid(53, 2, 19, 14, 3, 0);
  TEST_ASSERT_EQUAL(12, int(b.rects.size()));
  TEST_ASSERT_EQUAL(1, b.maxScroll);
  TEST_ASSERT_EQUAL(1, b.rects[0].c0);
  TEST_ASSERT_EQUAL(16, b.rects[0].c1);
  TEST_ASSERT_EQUAL(18, b.rects[1].c0);  // a blank column between
  TEST_ASSERT_EQUAL(2, b.rects[0].r0);
  TEST_ASSERT_EQUAL(4, b.rects[0].r1);
  TEST_ASSERT_EQUAL(6, b.rects[3].r0);  // a blank row between
  TEST_ASSERT_EQUAL(14, b.rects[11].r0);
  // Scrolling past the end clamps; the last rows fill the screen.
  b = buttonGrid(53, 2, 19, 14, 3, 9);
  TEST_ASSERT_EQUAL(1, b.scrollRow);
  TEST_ASSERT_EQUAL(3, b.first);
  TEST_ASSERT_EQUAL(11, int(b.rects.size()));
  TEST_ASSERT_EQUAL(2, b.rects[0].r0);
  // Too narrow for buttons: none.
  TEST_ASSERT_EQUAL(0, int(buttonGrid(9, 2, 19, 5, 3, 0).rects.size()));
}

// The profile's links: side by side when every label fits inside its outline.
void test_button_columns_fit() {
  // 40 cols: four buttons of (39 / 4) - 1 = 8, inside 6; "Website" is 7.
  TEST_ASSERT_EQUAL(3, buttonColumnsFor(40, 4, 7));
  TEST_ASSERT_EQUAL(4, buttonColumnsFor(40, 4, 6));
  // 53 cols: four of 12, inside 10.
  TEST_ASSERT_EQUAL(4, buttonColumnsFor(53, 4, 7));
  // Every button laid out at the chosen count has the label's room.
  for (int cols : {20, 26, 30, 40, 53, 80}) {
    const int c = buttonColumnsFor(cols, 4, 7);
    ButtonGrid b = buttonGrid(cols, 2, 30, 4, c, 0);
    TEST_ASSERT_FALSE(b.rects.empty());
    if (c > 1) TEST_ASSERT_TRUE(b.rects[0].c1 - b.rects[0].c0 - 1 >= 7);
  }
  // Never more columns than buttons, never fewer than one.
  TEST_ASSERT_EQUAL(2, buttonColumnsFor(80, 2, 7));
  TEST_ASSERT_EQUAL(1, buttonColumnsFor(10, 4, 7));
  TEST_ASSERT_EQUAL(1, buttonColumnsFor(80, 0, 7));
}

void test_button_grid_taller_buttons() {
  // 4-row buttons: a pitch of 5, so rows 2..18 hold three button rows.
  ButtonGrid b = buttonGrid(53, 2, 19, 7, 1, 0, 4);
  TEST_ASSERT_EQUAL(3, int(b.rects.size()));
  TEST_ASSERT_EQUAL(2, b.rects[0].r0);
  TEST_ASSERT_EQUAL(5, b.rects[0].r1);
  TEST_ASSERT_EQUAL(7, b.rects[1].r0);
  TEST_ASSERT_EQUAL(4, b.maxScroll);
}

void test_button_grid_rows_below() {
  // A value row under each 3-row button, then the blank row: a pitch of 5.
  ButtonGrid b = buttonGrid(53, 2, 19, 7, 1, 0, kButtonRows, 1);
  TEST_ASSERT_EQUAL(3, int(b.rects.size()));
  TEST_ASSERT_EQUAL(2, b.rects[0].r0);
  TEST_ASSERT_EQUAL(4, b.rects[0].r1);  // the button only, not its value row
  TEST_ASSERT_EQUAL(7, b.rects[1].r0);
  TEST_ASSERT_EQUAL(4, b.maxScroll);
}

void test_one_line_blurb() {
  TEST_ASSERT_TRUE(oneLine(U"hi there", 10) == U"hi there");
  // Line breaks and runs of spaces fold to one space; ends trimmed.
  TEST_ASSERT_TRUE(oneLine(U"  hi\n\n  there ", 20) == U"hi there");
  // Too long: cut with an ellipsis, within the width.
  TEST_ASSERT_TRUE(oneLine(U"abcdefghij", 6) == U"abcde\u2026");
  TEST_ASSERT_TRUE(oneLine(U"abc", 0).empty());
}


static Guild sampleGuild() {
  Guild g;
  g.slug = "night-owls";
  g.name = "Night Owls";
  g.icon = "\xF0\x9F\xA6\x89";
  g.founder = "ann";
  g.bio = "\nWe stay **up** late.\nSecond line";
  g.members = 42;
  g.apprentices = 7;
  g.createdMs = 1773000000000LL;  // Mar 2026
  return g;
}

void test_topic_row() {
  const Theme& t = defaultTheme();
  FeedRow r = layoutTopicRow(Topic{"music", 42}, 40, t);
  TEST_ASSERT_EQUAL_STRING("#music", u32ToUtf8(r.line1).c_str());
  TEST_ASSERT_EQUAL_STRING("42 entries", u32ToUtf8(r.line2).c_str());
  TEST_ASSERT_EQUAL_HEX16(t.fg, r.fg1);
  TEST_ASSERT_EQUAL_HEX16(t.dim, r.fg2);
  r = layoutTopicRow(Topic{"linux", 1}, 40, t);
  TEST_ASSERT_EQUAL_STRING("1 entry", u32ToUtf8(r.line2).c_str());
  r = layoutTopicRow(Topic{"averylongtopicname", 3}, 6, t, 4);
  TEST_ASSERT_EQUAL(4, (int)r.line1.size());
  TEST_ASSERT_EQUAL(6, (int)r.line2.size());
}

void test_genre_row() {
  const Theme& t = defaultTheme();
  FeedRow r = layoutGenreRow(Genre{"hip-hop", "Hip Hop", 7}, 40, t);
  TEST_ASSERT_EQUAL_STRING("Hip Hop", u32ToUtf8(r.line1).c_str());
  TEST_ASSERT_EQUAL_STRING("7 tracks", u32ToUtf8(r.line2).c_str());
  r = layoutGenreRow(Genre{"jazz", "Jazz", 1}, 40, t);
  TEST_ASSERT_EQUAL_STRING("1 track", u32ToUtf8(r.line2).c_str());
}

void test_guild_row_counts_role() {
  Guild g = sampleGuild();
  g.role = "member";
  FeedRow r = layoutGuildRow(g, 60, defaultTheme());
  TEST_ASSERT_TRUE(r.line1 == utf8ToU32("\xF0\x9F\xA6\x89 Night Owls \xC2\xB7 42+7 \xC2\xB7 member"));
  TEST_ASSERT_TRUE(r.line2 == utf8ToU32("We stay up late."));
}

void test_guild_row_no_apprentices() {
  Guild g = sampleGuild();
  g.apprentices = 0;
  FeedRow r = layoutGuildRow(g, 60, defaultTheme());
  TEST_ASSERT_TRUE(r.line1 == utf8ToU32("\xF0\x9F\xA6\x89 Night Owls \xC2\xB7 42"));
}

void test_row_without_icon_or_name() {
  Guild g = sampleGuild();
  g.icon.clear();
  g.name.clear();
  FeedRow r = layoutGuildRow(g, 60, defaultTheme());
  TEST_ASSERT_TRUE(r.line1 == utf8ToU32("night-owls \xC2\xB7 42+7"));
}

void test_guild_row_no_bio() {
  Guild g = sampleGuild();
  g.bio.clear();
  TEST_ASSERT_TRUE(layoutGuildRow(g, 60, defaultTheme()).line2 == utf8ToU32("no bio"));
  g.bio = "Hello world";
  TEST_ASSERT_EQUAL(5, (int)layoutGuildRow(g, 5, defaultTheme()).line2.size());
}

void test_member_item() {
  Member m;
  m.username = "bob";
  m.role = "member";
  m.joinedMs = 1000;
  ListItem it = memberItem(m, 1000 + 90LL * 86400000LL);
  TEST_ASSERT_TRUE(it.label == U"@bob");
  TEST_ASSERT_TRUE(it.right == utf8ToU32("member \xC2\xB7 " + relativeAge(1000, 1000 + 90LL * 86400000LL)));
}

void test_member_item_empty_parts() {
  Member m;
  m.username = "bob";
  m.joinedMs = 1000;
  ListItem it = memberItem(m, 1000 + 90LL * 86400000LL);
  TEST_ASSERT_TRUE(it.right == utf8ToU32(relativeAge(1000, 1000 + 90LL * 86400000LL)));
  m.joinedMs = -1;
  TEST_ASSERT_TRUE(memberItem(m, 5).right.empty());
}

static bool hasLine(const std::u32string& t, const std::string& l) {
  std::u32string n = U"\n" + t + U"\n";
  return n.find(U"\n" + utf8ToU32(l) + U"\n") != std::u32string::npos;
}

void test_guild_info_text() {
  Guild g = sampleGuild();
  g.role = "member";
  g.link = "https://x.example";
  g.linkText = "Our site";
  std::u32string t = guildInfoText(g);
  TEST_ASSERT_TRUE(hasLine(t, "\xF0\x9F\xA6\x89 Night Owls"));
  TEST_ASSERT_TRUE(hasLine(t, "founded by @ann"));
  TEST_ASSERT_TRUE(hasLine(t, "42 members \xC2\xB7 7 apprentices"));
  TEST_ASSERT_TRUE(hasLine(t, "founded Mar 2026"));
  TEST_ASSERT_TRUE(hasLine(t, "you: member"));
  TEST_ASSERT_TRUE(hasLine(t, "We stay up late."));
  TEST_ASSERT_TRUE(hasLine(t, "Our site https://x.example"));
  g.role.clear();
  g.link.clear();
  g.createdMs = -1;
  t = guildInfoText(g);
  TEST_ASSERT_TRUE(t.find(U"you:") == std::u32string::npos);
  TEST_ASSERT_TRUE(t.find(U"https") == std::u32string::npos);
  TEST_ASSERT_TRUE(t.find(U"founded Mar") == std::u32string::npos);
  g.founder.clear();
  t = guildInfoText(g);
  TEST_ASSERT_TRUE(t.find(U"founded by") == std::u32string::npos);
}

void test_guild_notice_text() {
  TEST_ASSERT_EQUAL_STRING("@ann in Night Owls: hi", guildNoticeText("ann", "Night Owls", "hi").c_str());
  TEST_ASSERT_EQUAL_STRING("@ann in a guild: hi", guildNoticeText("ann", "", "hi").c_str());
}

static std::string dump(const std::vector<DisplayLine>& ls) {
  std::string out;
  for (const auto& l : ls) {
    out += l.divider ? "D|" : l.messageId + "|";
    for (const auto& sp : l.spans) out += u32ToUtf8(sp.text);
    out += "\n";
  }
  return out;
}

void test_layout_room_range_matches_whole() {
  std::deque<CircMessage> d;
  const int64_t day = 86400000LL;
  d.push_back(msg("a", "ann", "first day, a message long enough to wrap onto a second line"));
  d.push_back(msg("b", "bob", "still the first day", kTs + 60000));
  d.push_back(msg("m", "mute", "muted, so it draws nothing", kTs + day));
  d.push_back(msg("c", "cat", "the next day", kTs + day + 60000));
  d.push_back(msg("e", "eve", "and once more", kTs + day + 120000));
  std::set<std::string> muted{"mute"};
  LayoutOptions o = opts(TextSize::Compact, 30);
  o.muted = &muted;
  auto whole = layoutRoom(d, o);
  auto range = [&](size_t from, size_t to) {
    std::vector<DisplayLine> out;
    layoutRoomEach(d, o, from, to, [&](DisplayLine&& l) { out.push_back(std::move(l)); });
    return out;
  };
  auto slice = [&](const std::string& first, const std::string& last) {
    // The first message's lines, with the dividers right before them.
    size_t a = 0;
    while (whole[a].messageId != first) ++a;
    while (a > 0 && whole[a - 1].divider) --a;
    size_t b = whole.size();
    while (whole[b - 1].messageId != last) --b;
    return std::vector<DisplayLine>(whole.begin() + a, whole.begin() + b);
  };
  TEST_ASSERT_EQUAL_STRING(dump(whole).c_str(), dump(range(0, d.size())).c_str());
  // Same day as the message before: no divider.
  TEST_ASSERT_EQUAL_STRING(dump(slice("b", "b")).c_str(), dump(range(1, 2)).c_str());
  // A new day after a muted message: its divider comes along.
  TEST_ASSERT_EQUAL_STRING(dump(slice("c", "e")).c_str(), dump(range(2, 5)).c_str());
  TEST_ASSERT_EQUAL_STRING(dump(slice("c", "c")).c_str(), dump(range(3, 4)).c_str());
  TEST_ASSERT_EQUAL_STRING(dump(slice("e", "e")).c_str(), dump(range(4, 5)).c_str());
}

static LayoutOptions bubbles(int cols) {
  LayoutOptions o = opts(TextSize::Compact, cols);
  o.style = ChatStyle::Bubbles;
  return o;
}

static int lineCols(const DisplayLine& l) {
  int n = 0;
  for (const auto& sp : l.spans) n += textWidth(sp.text);
  return n;
}

void test_bubbles_other() {
  std::deque<CircMessage> d{msg("m1", "bob", "hello")};
  auto ls = layoutRoom(d, bubbles(40));
  TEST_ASSERT_EQUAL(3, ls.size());
  TEST_ASSERT_TRUE(ls[0].divider);
  TEST_ASSERT_TRUE(ls[1].bubble == DisplayLine::Bubble::None);
  TEST_ASSERT_EQUAL_STRING("bob 14:02", flat(ls[1]).c_str());
  const Theme& t = defaultTheme();
  TEST_ASSERT_EQUAL_HEX16(nickColor(t, "bob", false), ls[1].spans[0].fg);
  TEST_ASSERT_EQUAL_HEX16(t.time, ls[1].spans[1].fg);
  TEST_ASSERT_TRUE(ls[2].bubble == DisplayLine::Bubble::Other);
  TEST_ASSERT_EQUAL(1, ls[2].bubbleCol);  // indented a column under the nick
  TEST_ASSERT_EQUAL(7, ls[2].bubbleCols);
  TEST_ASSERT_TRUE(ls[2].bubbleTop && ls[2].bubbleBottom);
  TEST_ASSERT_EQUAL_STRING("  hello", flat(ls[2]).c_str());
  TEST_ASSERT_EQUAL_STRING("m1", ls[1].messageId.c_str());
  TEST_ASSERT_EQUAL_STRING("m1", ls[2].messageId.c_str());
}

void test_bubbles_self() {
  std::deque<CircMessage> d{msg("m1", "oumike", "hi")};
  auto ls = body(layoutRoom(d, bubbles(40)));
  TEST_ASSERT_EQUAL(2, ls.size());
  TEST_ASSERT_EQUAL(40, lineCols(ls[0]));
  TEST_ASSERT_EQUAL_STRING((std::string(35, ' ') + "14:02").c_str(), flat(ls[0]).c_str());
  TEST_ASSERT_TRUE(ls[1].bubble == DisplayLine::Bubble::Self);
  TEST_ASSERT_EQUAL(4, ls[1].bubbleCols);
  TEST_ASSERT_EQUAL(35, ls[1].bubbleCol);  // a column in from the right
  TEST_ASSERT_EQUAL_STRING((std::string(35, ' ') + " hi").c_str(), flat(ls[1]).c_str());
}

void test_bubbles_wrap() {
  std::string text;
  for (int i = 0; i < 12; ++i) text += "word ";
  std::deque<CircMessage> d{msg("m1", "bob", text)};
  auto ls = body(layoutRoom(d, bubbles(40)));
  TEST_ASSERT_TRUE(ls.size() >= 4);  // meta + at least 3 rows of 28
  int longest = 0;
  for (size_t i = 1; i < ls.size(); ++i) {
    TEST_ASSERT_TRUE(ls[i].bubble == DisplayLine::Bubble::Other);
    const int w = lineCols(ls[i]) - 2;  // less the indent and the padding space
    TEST_ASSERT_TRUE(w <= 28);
    longest = std::max(longest, w);
    TEST_ASSERT_EQUAL(i == 1, ls[i].bubbleTop);
    TEST_ASSERT_EQUAL(i == ls.size() - 1, ls[i].bubbleBottom);
  }
  for (size_t i = 1; i < ls.size(); ++i) TEST_ASSERT_EQUAL(longest + 2, ls[i].bubbleCols);
}

void test_bubbles_narrow() {
  std::deque<CircMessage> d{msg("m1", "oumike", "abcdefghijkl"),
                            msg("m2", "bob", "aaaaa\xf0\x9f\x98\x80")};
  auto ls = body(layoutRoom(d, bubbles(10)));
  int emoji = 0;
  for (const auto& l : ls) {
    TEST_ASSERT_TRUE(lineCols(l) <= 10);
    if (l.bubble == DisplayLine::Bubble::None) continue;
    TEST_ASSERT_TRUE(l.bubbleCol + l.bubbleCols <= 9);  // the indent stays clear
    if (flat(l).find("\xf0\x9f\x98\x80") != std::string::npos) ++emoji;
  }
  TEST_ASSERT_EQUAL(1, emoji);
}

void test_bubbles_deleted_and_muted() {
  std::deque<CircMessage> d{msg("m1", "bob", "x"), msg("m2", "eve", "spam")};
  d[0].deleted = true;
  std::set<std::string> muted{"eve"};
  LayoutOptions o = bubbles(40);
  o.muted = &muted;
  auto ls = body(layoutRoom(d, o));
  TEST_ASSERT_EQUAL(2, ls.size());
  TEST_ASSERT_EQUAL_STRING("  [deleted]", flat(ls[1]).c_str());
  TEST_ASSERT_EQUAL_HEX16(defaultTheme().dim, ls[1].spans.back().fg);
}

void test_bubbles_action() {
  std::deque<CircMessage> d{msg("m1", "bob", "waves")};
  d[0].isAction = true;
  auto ls = body(layoutRoom(d, bubbles(40)));
  TEST_ASSERT_EQUAL(2, ls.size());
  TEST_ASSERT_EQUAL_STRING("14:02", flat(ls[0]).c_str());
  TEST_ASSERT_EQUAL_STRING("  * bob waves", flat(ls[1]).c_str());
  TEST_ASSERT_EQUAL_HEX16(defaultTheme().sys, ls[1].spans.back().fg);
}

void test_bubbles_each_matches_layout() {
  std::deque<CircMessage> d{msg("m1", "bob", "one"), msg("m2", "oumike", "two"),
                            msg("m3", "bob", "three", kTs + 86400000LL),
                            msg("m4", "oumike", "four four four four four four four four"),
                            msg("m5", "ann", "five")};
  auto all = layoutRoom(d, bubbles(30));
  std::vector<DisplayLine> want;
  bool in = false;
  for (const auto& l : all) {
    if (l.messageId == "m3" || (l.divider && !in && &l != &all[0])) in = true;
    if (in) want.push_back(l);
  }
  std::vector<DisplayLine> got;
  layoutRoomEach(d, bubbles(30), 2, 5, [&](DisplayLine&& l) { got.push_back(std::move(l)); });
  TEST_ASSERT_EQUAL(want.size(), got.size());
  for (size_t i = 0; i < got.size(); ++i) {
    TEST_ASSERT_EQUAL_STRING(flat(want[i]).c_str(), flat(got[i]).c_str());
    TEST_ASSERT_TRUE(want[i].bubble == got[i].bubble);
    TEST_ASSERT_EQUAL(want[i].bubbleCol, got[i].bubbleCol);
    TEST_ASSERT_EQUAL(want[i].bubbleCols, got[i].bubbleCols);
    TEST_ASSERT_EQUAL(want[i].bubbleTop, got[i].bubbleTop);
    TEST_ASSERT_EQUAL(want[i].bubbleBottom, got[i].bubbleBottom);
  }
}

void test_entry_bubbles_replies_only() {
  Entry e = feedEntry();
  e.replies = 1;
  Reply r;
  r.id = "r1";
  r.author = "ann";
  r.parentAuthor = "bob";
  r.body = "agreed";
  r.createdMs = kTs;
  std::deque<Reply> rs{r};
  EntryLayoutOptions irc = entryOpts(true);
  EntryLayoutOptions bub = irc;
  bub.style = ChatStyle::Bubbles;
  auto a = layoutEntry(e, rs, irc);
  auto b = layoutEntry(e, rs, bub);
  size_t div = 0;
  while (!a[div].divider) ++div;
  TEST_ASSERT_TRUE(b[div].divider);
  for (size_t i = 0; i <= div; ++i) {
    TEST_ASSERT_EQUAL_STRING(flat(a[i]).c_str(), flat(b[i]).c_str());
    TEST_ASSERT_TRUE(b[i].bubble == DisplayLine::Bubble::None);
  }
  TEST_ASSERT_EQUAL(div + 3, b.size());
  TEST_ASSERT_EQUAL_STRING("ann \xe2\x86\xb3 @bob 14:02", flat(b[div + 1]).c_str());
  TEST_ASSERT_TRUE(b[div + 2].bubble == DisplayLine::Bubble::Other);
  TEST_ASSERT_EQUAL_STRING("  agreed", flat(b[div + 2]).c_str());
  TEST_ASSERT_EQUAL_STRING("r1", b[div + 1].messageId.c_str());
}

// A reply's meta line on a narrow log keeps its time: the nick, then the
// parent, give way first. The meta line is marked as one.
void test_bubbles_reply_meta_keeps_time() {
  std::deque<CircMessage> d{msg("m1", "longnickname", "hi"), msg("m2", "oumike", "yo")};
  for (int cols : {26, 20, 14}) {
    LayoutOptions o = bubbles(cols);
    o.metaExtra = "anotherlongone";
    auto ls = layoutRoom(d, o);
    int metas = 0;
    for (const auto& l : ls) {
      if (l.divider || l.bubble != DisplayLine::Bubble::None) {
        TEST_ASSERT_FALSE(l.bubbleMeta);
        continue;
      }
      ++metas;
      TEST_ASSERT_TRUE(l.bubbleMeta);
      const std::string f = flat(l);
      TEST_ASSERT_TRUE_MESSAGE(f.size() >= 5 && f.substr(f.size() - 5) == "14:02", f.c_str());
      TEST_ASSERT_LESS_OR_EQUAL(cols, lineCols(l));
    }
    TEST_ASSERT_EQUAL(2, metas);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_button_grid_taller_buttons);
  RUN_TEST(test_button_grid_rows_below);
  RUN_TEST(test_button_columns_fit);
  RUN_TEST(test_one_line_blurb);
  RUN_TEST(test_grid_dims);
  RUN_TEST(test_big_cells);
  RUN_TEST(test_larger_text);
  RUN_TEST(test_large_text_size);
  RUN_TEST(test_text_size_cycle_and_names);
  RUN_TEST(test_grid_row_kinds);
  RUN_TEST(test_row_spans_cut_before_last_row);
  RUN_TEST(test_row_spans_pad_rows);
  RUN_TEST(test_row_spans_shift);
  RUN_TEST(test_right_edge_col);
  RUN_TEST(test_row_spans_scale);
  RUN_TEST(test_chat_style_helpers);
  RUN_TEST(test_bubbles_other);
  RUN_TEST(test_bubbles_self);
  RUN_TEST(test_bubbles_wrap);
  RUN_TEST(test_bubbles_narrow);
  RUN_TEST(test_bubbles_deleted_and_muted);
  RUN_TEST(test_bubbles_action);
  RUN_TEST(test_bubbles_each_matches_layout);
  RUN_TEST(test_entry_bubbles_replies_only);
  RUN_TEST(test_bubbles_reply_meta_keeps_time);
  RUN_TEST(test_header_rows);
  RUN_TEST(test_grid_add_edges);
  RUN_TEST(test_grid_dirty);
  RUN_TEST(test_grid_redraw_same_frame_not_dirty);
  RUN_TEST(test_time);
  RUN_TEST(test_compact_basic);
  RUN_TEST(test_compact_long_nick_indent);
  RUN_TEST(test_indent_to_nick_wraps_under_the_nick);
  RUN_TEST(test_paper_theme_bolds_nicks);
  RUN_TEST(test_compact_day_divider_first);
  RUN_TEST(test_comfortable_layout);
  RUN_TEST(test_comfortable_minute_divider);
  RUN_TEST(test_action_line);
  RUN_TEST(test_deleted);
  RUN_TEST(test_spoiler_hidden_then_revealed);
  RUN_TEST(test_eightball_fortune);
  RUN_TEST(test_art_clipped);
  RUN_TEST(test_image_only_no_double_url);
  RUN_TEST(test_mention_tint);
  RUN_TEST(test_self_gold);
  RUN_TEST(test_song_row);
  RUN_TEST(test_self_gold_ignores_case);
  RUN_TEST(test_muted_skipped);
  RUN_TEST(test_long_no_space_message);
  RUN_TEST(test_emoji_body);
  RUN_TEST(test_relative_age);
  RUN_TEST(test_feed_row);
  RUN_TEST(test_entry_layout_reveal);
  RUN_TEST(test_entry_layout_threading);
  RUN_TEST(test_entry_layout_truncated);
  RUN_TEST(test_entry_layout_deleted);
  RUN_TEST(test_splash_fits_both_text_sizes);
  RUN_TEST(test_splash_art_is_one_block);
  RUN_TEST(test_splash_drops_art_when_too_small);
  RUN_TEST(test_splash_fits_40x11);
  RUN_TEST(test_splash_drops_detail_then_bubble_when_short);
  RUN_TEST(test_splash_long_phrase_never_overruns);
  RUN_TEST(test_splash_bubble_beside_the_monster);
  RUN_TEST(test_splash_bubble_wraps_long_words);
  RUN_TEST(test_splash_drops_bubble_without_room);
  RUN_TEST(test_splash_scales_art_on_a_big_grid);
  RUN_TEST(test_splash_scale_needs_room);
  RUN_TEST(test_monster_words_shuffle);
  RUN_TEST(test_words_empty_means_defaults);
  RUN_TEST(test_words_custom);
  RUN_TEST(test_words_single);
  RUN_TEST(test_splash_custom_art);
  RUN_TEST(test_splash_blank_art_is_fluffy);
  RUN_TEST(test_button_grid_three_columns);
  RUN_TEST(test_topic_row);
  RUN_TEST(test_genre_row);
  RUN_TEST(test_guild_row_counts_role);
  RUN_TEST(test_guild_row_no_apprentices);
  RUN_TEST(test_row_without_icon_or_name);
  RUN_TEST(test_guild_row_no_bio);
  RUN_TEST(test_member_item);
  RUN_TEST(test_member_item_empty_parts);
  RUN_TEST(test_guild_info_text);
  RUN_TEST(test_guild_notice_text);
  RUN_TEST(test_layout_room_range_matches_whole);
  RUN_TEST(test_event_text);
  RUN_TEST(test_entry_layout_event);
  return UNITY_END();
}
