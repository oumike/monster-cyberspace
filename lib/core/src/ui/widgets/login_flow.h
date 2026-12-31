// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>

#include "input/key_event.h"
#include "ui/widgets/input_line.h"

namespace rc {

// The login form's fields and steps, without the screen: email and password,
// then, once the server asks for one, the authenticator code. The password
// stays typed while the code is asked for, so it goes again with the code;
// any other reply wipes it.
class LoginFlow {
 public:
  InputLine email, password, code;

  bool needCode() const { return needCode_; }
  // Before sending: nullptr to send, else the note to show.
  const char* check() const;

  struct Sent {
    std::string email, password, code;  // code: six digits, or "" for none
  };
  // Takes what goes in the login. The code is cleared; the password waits
  // for the reply.
  Sent send();
  // A sent login's reply: codeRequested (TOTP_REQUIRED or TOTP_INVALID) keeps
  // the password and opens the code step; anything else wipes both.
  void reply(bool ok, bool codeRequested);
  // Back from the code step, to email and password: wipes both.
  void back();
  // Wipes the password and the code and closes the code step.
  void reset();

  // Focus 0 email, 1 password, 2 the code (while asked for) or Sign up.
  TextKind kind(int focus) const;

 private:
  void wipe();
  bool needCode_ = false;
};

}  // namespace rc
