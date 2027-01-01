// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/widgets/login_flow.h"

#include <algorithm>

#include "cs/totp.h"

namespace rc {

const char* LoginFlow::check() const {
  if (email.text().empty() || password.text().empty()) return "Enter your email and password";
  if (needCode_ && totpDigits(code.utf8()).empty()) return "Enter the 6-digit code";
  return nullptr;
}

LoginFlow::Sent LoginFlow::send() {
  Sent s{email.utf8(), password.utf8(), needCode_ ? totpDigits(code.utf8()) : std::string()};
  code.clear();
  return s;
}

void LoginFlow::reply(bool ok, bool codeRequested) {
  if (!ok && codeRequested) {
    needCode_ = true;
    return;
  }
  reset();
}

void LoginFlow::back() { reset(); }

void LoginFlow::reset() {
  needCode_ = false;
  wipe();
}

void LoginFlow::wipe() {
  password.clear();
  code.clear();
}

TextKind LoginFlow::kind(int focus) const {
  switch (focus) {
    case 0: return TextKind::Username;
    case 1: return TextKind::Password;
    case 2: return needCode_ ? TextKind::Code : TextKind::None;
    default: return TextKind::None;
  }
}

}  // namespace rc
