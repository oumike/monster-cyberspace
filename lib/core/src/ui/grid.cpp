#include "ui/grid.h"

#include <algorithm>

#include "ui/text_width.h"

namespace rc {

Grid::Grid(int cols, int rows) { resize(cols, rows); }

void Grid::resize(int cols, int rows) {
  cols_ = std::max(cols, 0);
  rows_ = std::max(rows, 0);
  cells_.assign(static_cast<size_t>(cols_) * rows_, Cell{});
  drawn_.assign(rows_, 0);
  forced_.assign(rows_, true);
  kinds_.assign(rows_, RowKind::Normal);
  pads_.assign(rows_, -1);
  shifts_.assign(rows_, 0);
  scales_.assign(rows_, 1);
  edgeCols_.assign(rows_, -1);
}

void Grid::fill(uint16_t bg) {
  for (int r = 0; r < rows_; ++r) fillRow(r, bg);
  std::fill(kinds_.begin(), kinds_.end(), RowKind::Normal);
  std::fill(pads_.begin(), pads_.end(), int16_t(-1));
  std::fill(shifts_.begin(), shifts_.end(), int16_t(0));
  std::fill(scales_.begin(), scales_.end(), uint8_t(1));
  std::fill(edgeCols_.begin(), edgeCols_.end(), int16_t(-1));
}

void Grid::setRowKind(int row, RowKind k) {
  if (row >= 0 && row < rows_) kinds_[row] = k;
}

RowKind Grid::rowKind(int row) const {
  return row >= 0 && row < rows_ ? kinds_[row] : RowKind::Normal;
}

void Grid::setRowPad(int row, int px) {
  if (row >= 0 && row < rows_) pads_[row] = static_cast<int16_t>(px < 0 ? -1 : px);
}

int Grid::rowPad(int row) const { return row >= 0 && row < rows_ ? pads_[row] : -1; }

void Grid::setRowShift(int row, int px) {
  if (row >= 0 && row < rows_) shifts_[row] = static_cast<int16_t>(std::max(px, 0));
}

int Grid::rowShift(int row) const { return row >= 0 && row < rows_ ? shifts_[row] : 0; }

void Grid::setRowScale(int row, int scale) {
  if (row >= 0 && row < rows_) scales_[row] = static_cast<uint8_t>(std::clamp(scale, 1, 8));
}

int Grid::rowScale(int row) const { return row >= 0 && row < rows_ ? scales_[row] : 1; }

void Grid::setRightEdgeCol(int row, int col) {
  if (row >= 0 && row < rows_) edgeCols_[row] = static_cast<int16_t>(col < 0 ? -1 : col);
}

int Grid::rightEdgeCol(int row) const { return row >= 0 && row < rows_ ? edgeCols_[row] : -1; }

void Grid::addEdges(int col, int row, uint8_t edges, uint16_t color) {
  if (col < 0 || row < 0 || col >= cols_ || row >= rows_) return;
  Cell& cell = cells_[static_cast<size_t>(row) * cols_ + col];
  cell.edges |= edges;
  cell.setEdgeColor(color);
}

void Grid::fillRow(int row, uint16_t bg) {
  for (int c = 0; c < cols_; ++c) put(c, row, U' ', 0, bg);
}

void Grid::put(int col, int row, char32_t cp, uint16_t fg, uint16_t bg) {
  if (col < 0 || row < 0 || col >= cols_ || row >= rows_) return;
  cells_[static_cast<size_t>(row) * cols_ + col] = Cell{cp, fg, bg};
}

void Grid::embolden(int c0, int c1, int row) {
  if (row < 0 || row >= rows_) return;
  for (int c = std::max(c0, 0); c <= std::min(c1, cols_ - 1); ++c)
    cells_[static_cast<size_t>(row) * cols_ + c].bold = true;
}

void Grid::nudge(int c0, int c1, int row) {
  if (row < 0 || row >= rows_) return;
  for (int c = std::max(c0, 0); c <= std::min(c1, cols_ - 1); ++c)
    cells_[static_cast<size_t>(row) * cols_ + c].nudge = true;
}

void Grid::outline(int c0, int r0, int c1, int r1, uint16_t color) {
  c0 = std::max(c0, 0);
  r0 = std::max(r0, 0);
  c1 = std::min(c1, cols_ - 1);
  r1 = std::min(r1, rows_ - 1);
  for (int r = r0; r <= r1; ++r) {
    for (int c = c0; c <= c1; ++c) {
      uint8_t e = (r == r0 ? kEdgeTop : 0) | (r == r1 ? kEdgeBottom : 0) |
                  (c == c0 ? kEdgeLeft : 0) | (c == c1 ? kEdgeRight : 0);
      if (!e) continue;
      Cell& cell = cells_[static_cast<size_t>(r) * cols_ + c];
      cell.edges |= e;
      cell.setEdgeColor(color);
    }
  }
}

int Grid::putText(int col, int row, std::u32string_view s, uint16_t fg, uint16_t bg,
                  int maxCols) {
  int n = 0;
  for (char32_t cp : s) {
    const int w = cellWidth(cp);
    if (w == 0) continue;
    if (n + w > maxCols || col + n + w > cols_) break;
    put(col + n, row, cp, fg, bg);
    if (w == 2) put(col + n + 1, row, wideTail(cp), fg, bg);
    n += w;
  }
  return n;
}

const Cell& Grid::at(int col, int row) const {
  static const Cell blank{};
  if (col < 0 || row < 0 || col >= cols_ || row >= rows_) return blank;
  return cells_[static_cast<size_t>(row) * cols_ + col];
}

// FNV-1a over what Cell::operator== compares; edgeColor counts only with edges.
uint64_t Grid::rowHash(int row) const {
  uint64_t h = 1469598103934665603ull;
  auto mix = [&h](uint32_t v) {
    for (int i = 0; i < 4; ++i, v >>= 8) h = (h ^ (v & 0xFF)) * 1099511628211ull;
  };
  const Cell* c = cells_.data() + static_cast<size_t>(row) * cols_;
  for (int i = 0; i < cols_; ++i, ++c) {
    mix(uint32_t(c->cp));
    mix(uint32_t(c->fg) | uint32_t(c->bg) << 16);
    mix(uint32_t(c->edges) | uint32_t(c->bold) << 4 | uint32_t(c->nudge) << 5 |
        uint32_t(c->edges ? c->edgeColor : 0) << 8);
  }
  mix(uint32_t(edgeCols_[row]));
  return h;
}

void Grid::copyCell(int fromCol, int fromRow, int toCol, int toRow) {
  if (fromCol < 0 || fromRow < 0 || fromCol >= cols_ || fromRow >= rows_) return;
  if (toCol < 0 || toRow < 0 || toCol >= cols_ || toRow >= rows_) return;
  cells_[static_cast<size_t>(toRow) * cols_ + toCol] =
      cells_[static_cast<size_t>(fromRow) * cols_ + fromCol];
}

bool Grid::rowDirty(int row) const {
  if (row < 0 || row >= rows_) return false;
  return forced_[row] || rowHash(row) != drawn_[row];
}

void Grid::clearDirty() {
  for (int r = 0; r < rows_; ++r) drawn_[r] = rowHash(r);
  std::fill(forced_.begin(), forced_.end(), false);
}

TextSize nextTextSize(TextSize s) {
  switch (s) {
    case TextSize::Compact: return TextSize::Comfortable;
    case TextSize::Comfortable: return TextSize::Large;
    default: return TextSize::Compact;
  }
}

const char* textSizeKey(TextSize s) {
  switch (s) {
    case TextSize::Compact: return "compact";
    case TextSize::Large: return "large";
    default: return "comfortable";
  }
}

bool parseTextSize(std::string_view key, TextSize& out) {
  for (TextSize s : {TextSize::Compact, TextSize::Comfortable, TextSize::Large}) {
    if (key == textSizeKey(s)) {
      out = s;
      return true;
    }
  }
  return false;
}

std::u32string textSizeLabel(TextSize s) {
  switch (s) {
    case TextSize::Compact: return U"Compact";
    case TextSize::Large: return U"Large";
    default: return U"Comfortable";
  }
}

TextSize textSizeFromIndex(int i) {
  return i >= 0 && i <= static_cast<int>(TextSize::Large) ? static_cast<TextSize>(i) : TextSize::Compact;
}

ChatStyle nextChatStyle(ChatStyle s) {
  return s == ChatStyle::Irc ? ChatStyle::Bubbles : ChatStyle::Irc;
}

ChatStyle chatStyleFromIndex(int i) {
  return i == static_cast<int>(ChatStyle::Bubbles) ? ChatStyle::Bubbles : ChatStyle::Irc;
}

const char* chatStyleKey(ChatStyle s) { return s == ChatStyle::Bubbles ? "bubbles" : "irc"; }

bool parseChatStyle(std::string_view key, ChatStyle& out) {
  for (ChatStyle s : {ChatStyle::Irc, ChatStyle::Bubbles}) {
    if (key == chatStyleKey(s)) {
      out = s;
      return true;
    }
  }
  return false;
}

std::u32string chatStyleLabel(ChatStyle s) { return s == ChatStyle::Bubbles ? U"Bubbles" : U"IRC"; }

namespace {
bool gLargerText = false;
}  // namespace

CellSize rungCell(int rung) {
  static constexpr CellSize kCells[kTextRungs] = {{6, 12},  {8, 14},  {8, 16},  {10, 18}, {12, 24},
                                                  {16, 28}, {16, 32}, {20, 36}, {24, 48}};
  return kCells[std::clamp(rung, 0, kTextRungs - 1)];
}

int textRung(TextSize s, bool big) {
  int r;
  switch (s) {
    case TextSize::Compact: r = gLargerText ? 3 : 0; break;
    case TextSize::Large: r = gLargerText ? 5 : 3; break;
    default: r = gLargerText ? 4 : 2; break;
  }
  return r + (big ? 1 : 0);
}

void setLargerText(bool on) { gLargerText = on; }

CellSize cellSize(TextSize s) { return rungCell(textRung(s)); }

void gridDims(int panelW, int panelH, TextSize s, int& cols, int& rows, int headerPx) {
  CellSize c = cellSize(s);
  cols = panelW / c.w;
  rows = headerPx > 0 ? std::max(0, panelH - headerPx) / c.h + 1 : panelH / c.h;
}

CellSize bigCellSize(TextSize s) { return rungCell(textRung(s, true)); }

int bigCols(int panelW, TextSize s) { return panelW / bigCellSize(s).w; }

HeaderSize touchHeader(int panelW, TextSize s) {
  HeaderSize h;
  h.px = (cellSize(s).h * 3 + 1) / 2;
  h.cellW = bigCellSize(s).w;
  h.cols = bigCols(panelW, s);
  return h;
}

std::vector<RowSpan> rowSpans(const Grid& g, int rowH, int bigH) {
  const int n = g.rows();
  std::vector<RowSpan> out(n, RowSpan{0, 0});
  if (n == 0) return out;
  if (g.stacked()) {
    int y = 0;
    for (int r = 0; r < n; ++r) {
      RowKind k = g.rowKind(r);
      int h = (k == RowKind::Skip ? 0 : k == RowKind::Big ? bigH : rowH) * g.rowScale(r);
      if (g.rowPad(r) >= 0) h = g.rowPad(r);
      if (r == n - 1) h += g.bottomPad();
      out[r] = RowSpan{y, h, g.rowShift(r)};
      y += h;
    }
    return out;
  }
  const int headPx = g.header().px;
  const int lastY = (n - 1) * rowH + (headPx > 0 && n > 1 ? std::max(0, headPx - rowH) : 0);
  int y = 0;
  for (int r = 0; r < n - 1; ++r) {
    RowKind k = g.rowKind(r);
    int h = (k == RowKind::Skip ? 0 : k == RowKind::Big ? bigH : rowH) * g.rowScale(r);
    if (g.rowPad(r) >= 0) h = g.rowPad(r);
    if (r == 0 && headPx > 0) h = headPx;
    h = std::max(0, std::min(h, lastY - y));
    out[r] = RowSpan{y, h, g.rowShift(r)};
    y += h;
  }
  out[n - 1] = RowSpan{lastY, rowH + g.bottomPad(), g.rowShift(n - 1)};
  return out;
}

}  // namespace rc
