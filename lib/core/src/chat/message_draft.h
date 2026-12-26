// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>
#include <string_view>

namespace rc {

// What a cIRC or C-Mail message may hold (API "Send a Message", "Posting
// ASCII art"). The server would join lines past the tenth instead of refusing
// them, so the device refuses first and keeps the text.
constexpr size_t kMessageMaxBytes = 2048, kMessageMaxLines = 10;
constexpr size_t kArtMaxLines = 25, kArtMaxCols = 80;

// "/art", alone or before a space or a line break; not "/artful".
bool isArtCommand(std::string_view text);

// nullptr when `text` can be sent, else the message to show. A run of blank
// lines counts as one, as the server collapses it; lines of art all count.
const char* messageError(std::string_view text);

// `text` without the blank space at its end. Leading spaces stay: in art they
// are the picture.
std::string messageToSend(std::string_view text);

}  // namespace rc
