// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "cs/api_parse.h"

namespace rc {

// The authenticator code as typed: its digits, "" unless there are exactly six
// and nothing but spaces and dashes besides.
std::string totpDigits(std::string_view typed);

// A six-digit code in a Command's n: 1000000 + its value, 0 for none.
int64_t packTotp(const std::string& six);
std::string unpackTotp(int64_t n);

// TOTP_REQUIRED or TOTP_INVALID: the login needs (another) code.
bool needsTotp(const ApiError& e);

// What the login form shows for a failed sign-in.
std::string loginErrorText(const ApiError& e);

}  // namespace rc
