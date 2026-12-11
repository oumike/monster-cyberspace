// SPDX-License-Identifier: GPL-3.0-or-later
#include "feed/event_text.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <vector>

#include "time/civil.h"

namespace rc {

namespace {

constexpr int64_t kDayMs = 86400000;

struct Civil {
  int y, mo, d, wday, h, mi;
  int64_t days;
};

int64_t floorDiv(int64_t a, int64_t b) { return a / b - ((a % b != 0) && ((a < 0) != (b < 0))); }

Civil civilAt(int64_t ms, int offsetMin) {
  const int64_t local = ms + int64_t(offsetMin) * 60000;
  Civil c{};
  c.days = floorDiv(local, kDayMs);
  civilFromDays(c.days, c.y, c.mo, c.d);
  const int64_t inDay = (local - c.days * kDayMs) / 60000;
  c.h = int(inDay / 60);
  c.mi = int(inDay % 60);
  c.wday = int(((c.days % 7) + 11) % 7);  // 1970-01-01 was a Thursday
  return c;
}

std::string dayText(const Civil& c) {
  static const char* const kDays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  static const char* const kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  char buf[24];
  std::snprintf(buf, sizeof buf, "%s %d %s", kDays[c.wday], c.d, kMonths[(c.mo + 11) % 12]);
  return buf;
}

std::string hhmm(const Civil& c) {
  char buf[8];
  std::snprintf(buf, sizeof buf, "%02d:%02d", c.h, c.mi);
  return buf;
}

}  // namespace

std::string utcOffsetLabel(int offsetMin) {
  if (offsetMin == 0) return "UTC";
  const int a = std::abs(offsetMin);
  std::string s = std::string("UTC") + (offsetMin < 0 ? "-" : "+") + std::to_string(a / 60);
  if (a % 60) {
    char buf[4];
    std::snprintf(buf, sizeof buf, ":%02d", a % 60);
    s += buf;
  }
  return s;
}

std::string eventTimeAt(int64_t startMs, int64_t endMs, int offsetMin) {
  const Civil s = civilAt(startMs, offsetMin);
  std::string out = dayText(s) + " " + hhmm(s);
  if (endMs < 0) return out;
  const Civil e = civilAt(endMs, offsetMin);
  if (e.days == s.days) return out + "\xE2\x80\x93" + hhmm(e);
  return out + " \xE2\x80\x93 " + dayText(e) + " " + hhmm(e);
}

int localOffsetMinutes(int64_t epochMs) {
  std::time_t t = static_cast<std::time_t>(epochMs / 1000);
  std::tm tm{};
  localtime_r(&t, &tm);
  const int64_t asUtc = daysFromCivil(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday) * 86400 +
                        tm.tm_hour * 3600 + tm.tm_min * 60 + tm.tm_sec;
  return int((asUtc - int64_t(t)) / 60);
}

std::string attendanceText(const Attendance& a) {
  std::string s = a.count <= 0 ? std::string("nobody going yet") : std::to_string(a.count) + " going";
  if (a.attending) s += " \xC2\xB7 you're going";
  if (!a.open) s += " \xC2\xB7 closed";
  return s;
}

std::vector<std::string> eventLines(const EntryEvent& e, const Attendance* a, int localOffsetMin) {
  std::vector<std::string> out;
  out.push_back("\xE2\x97\x86 " + e.title);
  out.push_back(eventTimeAt(e.startMs, e.endMs, e.utcOffsetMin) + " " + utcOffsetLabel(e.utcOffsetMin));
  if (localOffsetMin != e.utcOffsetMin)
    out.push_back("your time: " + eventTimeAt(e.startMs, e.endMs, localOffsetMin));
  if (!e.location.empty()) out.push_back("at " + e.location);
  if (!e.link.empty()) out.push_back(e.link);
  if (a && a->known) out.push_back(attendanceText(*a));
  return out;
}

}  // namespace rc
