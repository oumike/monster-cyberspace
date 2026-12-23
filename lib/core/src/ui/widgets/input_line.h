#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "ui/grid.h"
#include "ui/theme.h"

namespace rc {

// One-row text editor. Scrolls horizontally to keep the cursor visible.
class InputLine {
 public:
  static constexpr size_t kMaxBytes = 2048;

  // The cap, kMaxBytes unless set (Edit profile's Bio takes more).
  void setMaxBytes(size_t n) { maxBytes_ = n; }
  // Refuses a character that would push the UTF-8 length past the cap.
  void insert(char32_t c);
  void backspace();
  bool left();
  // False when the cursor is already at the end.
  bool right();
  bool atEnd() const { return cursor_ == text_.size(); }
  void clear();
  // Replaces the text (truncated to kMaxBytes) and moves the cursor to the end.
  void setText(std::u32string_view s);
  const std::u32string& text() const { return text_; }
  std::string utf8() const;
  size_t cursor() const { return cursor_; }
  // Moves the cursor to `pos`, clamped to the text length.
  void setCursor(size_t pos);
  // Swaps text_[start, start + len) for `with`; a cursor past the range moves
  // with it. False (and no change) out of range or past kMaxBytes.
  bool replace(size_t start, size_t len, std::u32string_view with);
  // A selection runs from the anchor to the cursor, either way round; there
  // is none while they meet. Typing replaces it and Backspace deletes it;
  // Left and Right go to its start and end; any other edit or move drops it.
  // Only a board's system text editing sets one (board::systemTextEdit).
  void select(size_t anchor, size_t cursor);
  size_t anchor() const { return anchor_; }
  bool hasSelection() const { return anchor_ != cursor_; }
  size_t selStart() const { return std::min(anchor_, cursor_); }
  size_t selEnd() const { return std::max(anchor_, cursor_); }
  // The screen's field id, carried in the tap Field target.
  void setFieldId(uint8_t id) { fieldId_ = id; }
  uint8_t fieldId() const { return fieldId_; }
  // While disabled the text is kept but drawn dim, with no cursor.
  void setDisabled(bool d) { disabled_ = d; }
  bool disabled() const { return disabled_; }
  // On touch boards, an emoji button left of the prompt that sends
  // Action::Emoji (the emoji tray).
  void setEmojiButton(bool on) { emojiButton_ = on; }
  bool emojiButton() const { return emojiButton_; }
  void render(Grid& g, int row, const Theme& t, std::u32string_view prompt = U"> ") const;

 private:
  void deleteSelection();

  std::u32string text_;
  size_t cursor_ = 0, anchor_ = 0, bytes_ = 0, maxBytes_ = kMaxBytes;
  bool disabled_ = false;
  bool emojiButton_ = false;
  uint8_t fieldId_ = 0;
};

}  // namespace rc
