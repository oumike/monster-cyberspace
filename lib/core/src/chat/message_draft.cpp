// SPDX-License-Identifier: GPL-3.0-or-later
#include "chat/message_draft.h"

namespace rc {

namespace {

constexpr std::string_view kBlank = " \t\r\n";

size_t codePoints(std::string_view s) {
  size_t n = 0;
  for (char c : s) n += (static_cast<unsigned char>(c) & 0xC0) != 0x80;
  return n;
}

// Calls f(line) for each line; f returns false to stop.
template <class F>
void eachLine(std::string_view s, F f) {
  for (;;) {
    const size_t nl = s.find('\n');
    if (!f(s.substr(0, nl)) || nl == std::string_view::npos) return;
    s.remove_prefix(nl + 1);
  }
}

bool blank(std::string_view s) { return s.find_first_not_of(kBlank) == std::string_view::npos; }

const char* artError(std::string_view art) {
  if (blank(art)) return "Put the art under /art";
  size_t lines = 0;
  bool wide = false;
  eachLine(art, [&](std::string_view l) {
    ++lines;
    wide |= codePoints(l) > kArtMaxCols;
    return true;
  });
  if (lines > kArtMaxLines) return "Art: at most 25 lines";
  return wide ? "Art: at most 80 columns" : nullptr;
}

}  // namespace

bool isArtCommand(std::string_view t) {
  if (t.size() < 4 || t[0] != '/') return false;
  constexpr std::string_view kName = "art";
  for (size_t i = 0; i < kName.size(); ++i)
    if ((t[i + 1] | 0x20) != kName[i]) return false;
  return t.size() == 4 || kBlank.find(t[4]) != std::string_view::npos;
}

std::string messageToSend(std::string_view text) {
  const size_t end = text.find_last_not_of(kBlank);
  return end == std::string_view::npos ? std::string() : std::string(text.substr(0, end + 1));
}

const char* messageError(std::string_view text) {
  if (blank(text)) return "Nothing to send";
  const std::string sent = messageToSend(text);
  if (isArtCommand(sent)) {
    if (const char* e = artError(sent.size() > 5 ? std::string_view(sent).substr(5) : std::string_view()))
      return e;
  } else {
    size_t lines = 0;
    bool wasBlank = false;
    eachLine(sent, [&](std::string_view l) {
      const bool b = blank(l);
      if (!b || !wasBlank) ++lines;
      wasBlank = b;
      return true;
    });
    if (lines > kMessageMaxLines) return "At most 10 lines";
  }
  return sent.size() > kMessageMaxBytes ? "Too long: at most 2048 bytes" : nullptr;
}

}  // namespace rc
