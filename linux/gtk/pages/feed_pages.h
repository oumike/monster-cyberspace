// SPDX-License-Identifier: GPL-3.0-or-later
// What the Feed's GTK pages share: the Composer's draft hand-off and its
// settling of a post that finishes while the Composer isn't showing.
#pragma once

#include <string>

#include "app/messages.h"
#include "feed/compose.h"

namespace gapp {

// Opens the Composer on a copy of an entry of yours (guildSlug set for a
// guild thread); Save sends EditEntry.
void composerEditEntry(const std::string& postId, const std::string& guildSlug,
                       const rc::EntryDraft& draft);
// As composerEditEntry, opening the event dialog first (or, remove = true,
// with the event taken off, for Save to send).
void composerEditEntryEvent(const std::string& postId, const std::string& guildSlug,
                            const rc::EntryDraft& draft, bool remove = false);
// Settles a post or edit that finished while another page was on top: a
// success clears the draft, a failure shows its banner and keeps it.
void composerBackgroundEvent(const rc::Event& e);

}  // namespace gapp
