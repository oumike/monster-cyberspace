// SPDX-License-Identifier: GPL-3.0-or-later
#include "cs/totp.h"

#include <cstdio>

namespace rc {

std::string totpDigits(std::string_view typed) {
  std::string out;
  for (char c : typed) {
    if (c >= '0' && c <= '9') out += c;
    else if (c != ' ' && c != '-') return "";
  }
  return out.size() == 6 ? out : std::string();
}

int64_t packTotp(const std::string& six) {
  const std::string d = totpDigits(six);
  return d.empty() ? 0 : 1000000 + std::stoll(d);
}

std::string unpackTotp(int64_t n) {
  if (n < 1000000 || n > 1999999) return "";
  char buf[8];
  std::snprintf(buf, sizeof buf, "%06lld", static_cast<long long>(n - 1000000));
  return buf;
}

bool needsTotp(const ApiError& e) { return e.code == "TOTP_REQUIRED" || e.code == "TOTP_INVALID"; }

std::string loginErrorText(const ApiError& e) {
  if (e.code == "TOTP_REQUIRED") return "Enter the 6-digit code from your authenticator app";
  if (e.code == "TOTP_INVALID") return "Wrong or expired code";
  return e.message;
}

}  // namespace rc
