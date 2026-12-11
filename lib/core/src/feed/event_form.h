// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>

#include "feed/entry.h"

namespace rc {

// The Composer's event form: its start and length are set with steppers,
// never typed.
enum class EventPart : uint8_t { Day, Hour, Minute, LenHours, LenMinutes };

constexpr int kEventMinuteStep = 5;       // Minute moves by 5
constexpr int kEventLenMinuteStep = 15;   // LenMinutes moves by 15
constexpr int kEventMaxLenMin = 7 * 24 * 60;

// Tomorrow 19:00 at the offset (minutes east).
int64_t defaultEventStart(int64_t nowMs, int offsetMin);

// Day moves a day; Hour wraps within the day and Minute within the hour,
// each at the offset (the time as shown). Minute lands on a multiple of 5.
int64_t stepEventStart(int64_t startMs, EventPart part, int delta, int offsetMin);

// A length in minutes, 0 for no end: LenHours by an hour, LenMinutes by 15
// (onto a multiple of 15), held within 0..kEventMaxLenMin.
int stepEventLength(int lenMin, EventPart part, int delta);

// "no end", "45m", "3h", "1h 30m".
std::string eventLengthText(int lenMin);

// "" when the event can be sent, else the message to show. Checks the API's
// rules: a title of 1–100 characters, a location of up to 100, an https://
// link of up to 500, an end after the start, an offset in −720..840, and a
// start in the future unless it is keptStartMs (an edited entry's own) or
// the clock isn't set.
std::string validateEvent(const EntryEvent& e, int64_t nowMs, int64_t keptStartMs = -1);

// "2026-12-24T18:00:00.000Z".
std::string isoFromMs(int64_t ms);

}  // namespace rc
