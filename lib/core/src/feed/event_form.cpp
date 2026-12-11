// SPDX-License-Identifier: GPL-3.0-or-later
#include "feed/event_form.h"

#include <algorithm>
#include <cstdio>
#include <string_view>

#include "time/civil.h"

namespace rc {

namespace {

constexpr int64_t kMinMs = 60000, kDayMs = 86400000;

int64_t floorDiv(int64_t a, int64_t b) { return a / b - ((a % b != 0) && ((a < 0) != (b < 0))); }
int wrap(int v, int n) { return ((v % n) + n) % n; }

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

std::string_view trim(std::string_view s) {
  while (!s.empty() && isSpace(s.front())) s.remove_prefix(1);
  while (!s.empty() && isSpace(s.back())) s.remove_suffix(1);
  return s;
}

size_t codePoints(std::string_view s) {
  size_t n = 0;
  for (char c : s)
    if ((static_cast<unsigned char>(c) & 0xC0) != 0x80) ++n;
  return n;
}

}  // namespace

int64_t defaultEventStart(int64_t nowMs, int offsetMin) {
  const int64_t off = int64_t(offsetMin) * kMinMs;
  const int64_t day = floorDiv(nowMs + off, kDayMs) + 1;
  return day * kDayMs + 19 * 60 * kMinMs - off;
}

int64_t stepEventStart(int64_t startMs, EventPart part, int delta, int offsetMin) {
  const int64_t off = int64_t(offsetMin) * kMinMs;
  const int64_t local = startMs + off;
  const int64_t day = floorDiv(local, kDayMs);
  int minute = int((local - day * kDayMs) / kMinMs);
  int h = minute / 60, m = minute % 60;
  int64_t d = day;
  switch (part) {
    case EventPart::Day: d += delta; break;
    case EventPart::Hour: h = wrap(h + delta, 24); break;
    case EventPart::Minute:
      m = wrap((m / kEventMinuteStep + delta) * kEventMinuteStep, 60);
      break;
    default: return startMs;
  }
  return d * kDayMs + int64_t(h * 60 + m) * kMinMs - off;
}

int stepEventLength(int lenMin, EventPart part, int delta) {
  int v = lenMin;
  if (part == EventPart::LenHours) v += delta * 60;
  else if (part == EventPart::LenMinutes)
    v = ((delta < 0 ? v + kEventLenMinuteStep - 1 : v) / kEventLenMinuteStep + delta) *
        kEventLenMinuteStep;
  else return lenMin;
  return std::clamp(v, 0, kEventMaxLenMin);
}

std::string eventLengthText(int lenMin) {
  if (lenMin <= 0) return "no end";
  const int h = lenMin / 60, m = lenMin % 60;
  if (h == 0) return std::to_string(m) + "m";
  if (m == 0) return std::to_string(h) + "h";
  return std::to_string(h) + "h " + std::to_string(m) + "m";
}

std::string validateEvent(const EntryEvent& e, int64_t nowMs, int64_t keptStartMs) {
  constexpr int64_t kClockSetMs = 1600000000000LL;
  const std::string_view title = trim(e.title), link = trim(e.link);
  if (title.empty()) return "Event needs a title";
  if (codePoints(title) > 100) return "Event title over 100 characters";
  if (codePoints(trim(e.location)) > 100) return "Location over 100 characters";
  if (!link.empty() && link.rfind("https://", 0) != 0) return "Event link must start https://";
  if (link.size() > 500) return "Event link over 500 characters";
  if (e.utcOffsetMin < -720 || e.utcOffsetMin > 840) return "Bad time zone";
  if (e.endMs >= 0 && e.endMs <= e.startMs) return "Event ends before it starts";
  if (nowMs >= kClockSetMs && e.startMs != keptStartMs && e.startMs <= nowMs)
    return "Event start is in the past";
  return "";
}

std::string isoFromMs(int64_t ms) {
  const int64_t day = floorDiv(ms, kDayMs);
  int y, mo, d;
  civilFromDays(day, y, mo, d);
  const int64_t in = ms - day * kDayMs;
  char buf[32];
  std::snprintf(buf, sizeof buf, "%04d-%02d-%02dT%02d:%02d:%02d.%03dZ", y, mo, d, int(in / 3600000),
                int(in / 60000 % 60), int(in / 1000 % 60), int(in % 1000));
  return buf;
}

}  // namespace rc
