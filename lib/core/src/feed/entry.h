#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace rc {

// An entry's event (API "Events"). Times are epoch ms; utcOffsetMin is the
// author's fixed offset, east positive.
struct EntryEvent {
  std::string title, location, link;
  int64_t startMs = -1, endMs = -1;  // endMs -1: no end
  int utcOffsetMin = 0;
};

// An entry's song (its first audio attachment with a link).
struct Song {
  std::string artist, title, genre, src;  // src "": no song
};

struct Entry {
  std::string id, author, authorId, title, slug, contentWarning, body, guildSlug;
  std::vector<std::string> topics, attachments;  // attachments as display text
  int64_t createdMs = -1;
  int replies = 0;
  bool isPublic = false, nsfw = false, deleted = false, edited = false, truncated = false;
  bool repliesDisabled = false;  // nobody can reply, the author included
  bool hasEvent = false;         // event holds a title and a start
  EntryEvent event;
  Song song;
};

// GET /v1/posts/:id/attend. known is false until it has loaded.
struct Attendance {
  bool known = false, attending = false, open = false;
  int count = 0;
};

struct Reply {
  std::string id, postId, parentId, parentAuthor, author, body;
  std::vector<std::string> attachments;
  int64_t createdMs = -1;
  bool deleted = false, edited = false, truncated = false;
};

struct Bookmark {
  std::string id, postId, replyId;  // id = bookmarkId
};

// A topic from GET /v1/topics. Its name is also the slug for its entries.
struct Topic {
  std::string name;
  int posts = 0;  // postsCount
};

// A Jukebox genre from GET /v1/genres; its slug filters the Jukebox.
struct Genre {
  std::string slug, name;
  int tracks = 0;  // tracksCount
};

}  // namespace rc
