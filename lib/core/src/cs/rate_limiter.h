#pragma once

#include <cstdint>
#include <deque>
#include <vector>

namespace rc {

// Sliding-log limiter over one or more windows. An acquire at time t counts
// against a window while now - t < periodMs.
class RateLimiter {
 public:
  struct Window {
    uint32_t limit;
    int64_t periodMs;
  };

  explicit RateLimiter(std::vector<Window> w);

  // Records the acquire only when every window allows it.
  bool tryAcquire(int64_t nowMs);
  // 0 when an acquire would succeed now.
  int64_t retryAfterMs(int64_t nowMs) const;

 private:
  std::vector<Window> windows_;
  std::deque<int64_t> log_;
  size_t maxKeep_ = 0;
};

RateLimiter makeCircSendLimiter();
RateLimiter makePresenceLimiter();
RateLimiter makeDeleteLimiter();
RateLimiter makeFlagLimiter();
RateLimiter makeMarkReadLimiter();
RateLimiter makeCmailSendLimiter();
RateLimiter makeStartConversationLimiter();
RateLimiter makeTypingLimiter();
RateLimiter makeEntryLimiter();
RateLimiter makeReplyLimiter();
RateLimiter makeBookmarkLimiter();
RateLimiter makeWatchLimiter();
// Attend and stop attending share it.
RateLimiter makeAttendLimiter();
// Join, promote and leave share it.
RateLimiter makeMembershipLimiter();
// Follows and unfollows each have their own.
RateLimiter makeFollowLimiter();
// Block, unblock, mute and unmute share it: 10 a minute, 100 a day.
RateLimiter makeBlockLimiter();
// Profile saves: 2 a minute, 15 a day.
RateLimiter makeProfileLimiter();
RateLimiter makeSettingsLimiter();  // account settings: 2 a minute, 15 a day
// Note creates: 3 a minute, 30 a day.
RateLimiter makeNoteLimiter();
RateLimiter makeEditLimiter();  // entry and reply edits: 5 a minute, 30 a day
// One poke an hour, eight a day, across everyone.
RateLimiter makePokeLimiter();

}  // namespace rc
