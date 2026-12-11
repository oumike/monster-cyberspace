// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "feed/entry.h"

namespace rc {

// "UTC", "UTC+1", "UTC-3", "UTC+5:30".
std::string utcOffsetLabel(int offsetMin);

// The event's time at a fixed offset (minutes east): "Thu 24 Dec 19:00–22:00",
// "Thu 24 Dec 23:00 – Fri 25 Dec 01:00" across days, "Thu 24 Dec 19:00" with
// no end (endMs < 0).
std::string eventTimeAt(int64_t startMs, int64_t endMs, int offsetMin);

// The process time zone's offset at that instant, in minutes east.
int localOffsetMinutes(int64_t epochMs);

// "12 going · you're going", "1 going", "nobody going yet"; " · closed" is
// added when attendance has closed.
std::string attendanceText(const Attendance& a);

// The event block of an open entry: "◆ title", the author's time with their
// offset, the reader's time when their offset differs ("your time: …"),
// "at <location>", the link, and the attendance when known.
// localOffsetMin is the reader's offset at the start.
std::vector<std::string> eventLines(const EntryEvent& e, const Attendance* a, int localOffsetMin);

}  // namespace rc
