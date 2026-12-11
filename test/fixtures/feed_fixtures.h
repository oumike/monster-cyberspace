#pragma once

// REST response bodies shaped after api.cyberspace.online/docs and
// /types.d.ts. Synthetic values; never captured from the live service.

namespace fx {

static const char* kFeedPage = R"({"data":[
  {"postId":"p1","authorId":"u1","authorUsername":"tardibyte","content":"first entry","repliesCount":2,"bookmarksCount":0,"isPublic":true,"deleted":false,"createdAt":"2026-03-27T10:12:01.516Z"},
  {"postId":"p2","authorId":"u2","authorUsername":"genghis_khan","content":"# heading\nbody","title":"On spiders","slug":"on-spiders","topics":["music","linux"],"repliesCount":0,"bookmarksCount":1,"isNSFW":true,"contentWarning":"spiders","deleted":false,"createdAt":"2026-03-27T09:00:00.000Z"},
  {"postId":"p3","authorId":"u3","authorUsername":"oumike","content":"guild post","repliesCount":5,"bookmarksCount":0,"deleted":false,"createdAt":"2026-03-26T23:59:59Z","isGuildThread":true,"guildSlug":"synths"}
],"cursor":"p3"})";

static const char* kFeedLast = R"({"data":[
  {"postId":"p0","authorId":"u1","authorUsername":"tardibyte","content":"oldest","repliesCount":0,"bookmarksCount":0,"deleted":false,"createdAt":"2026-01-01T00:00:00.000Z"}
],"cursor":null})";

static const char* kEntry = R"({"data":{
  "postId":"p5","authorId":"u2","authorUsername":"genghis_khan","content":"listen to this","title":"Tune","slug":"tune",
  "repliesCount":1,"bookmarksCount":0,"isPublic":true,"deleted":false,"repliesDisabled":true,
  "createdAt":"2026-03-27T10:12:01.516Z","editedAt":"2026-03-27T11:00:00.000Z",
  "attachments":[{"type":"audio","src":"https://bunker.cyberspace.online/a.mp3","artist":"Boards","title":"Roygbiv"},{"type":"image","src":"https://bunker.cyberspace.online/i.png"}]
}})";

static const char* kEntrySparse = R"({"data":{"postId":"p9","authorId":"u","authorUsername":"x","content":"","repliesCount":0,"bookmarksCount":0,"deleted":true,"createdAt":"2026-03-27T10:12:01.516Z","attachments":[{"type":"video","src":"s"}]}})";

static const char* kReplies = R"({"data":[
  {"replyId":"r1","postId":"p1","authorId":"u2","authorUsername":"genghis_khan","content":"nice","deleted":false,"createdAt":"2026-03-27T10:20:00.000Z"},
  {"replyId":"r2","postId":"p1","authorId":"u3","authorUsername":"oumike","content":"agreed","deleted":false,"createdAt":"2026-03-27T10:21:00.000Z","editedAt":"2026-03-27T10:22:00.000Z"},
  {"replyId":"r3","postId":"p1","parentReplyId":"r1","parentReplyAuthor":"tardibyte","authorId":"u1","authorUsername":"tardibyte","content":"thanks","deleted":false,"createdAt":"2026-03-27T10:23:00.000Z","attachments":[{"type":"audio","src":"s","title":"Only title"}]}
],"cursor":"r3"})";

static const char* kReply = R"({"data":{"replyId":"r7","postId":"p4","authorId":"u2","authorUsername":"genghis_khan","content":"a reply","deleted":false,"createdAt":"2026-03-27T10:30:00.000Z"}})";

static const char* kCreatedPost = R"({"data":{"postId":"p10","slug":"hello"}})";

static const char* kCreatedReply = R"({"data":{"replyId":"r11"}})";

static const char* kCreatedBookmark = R"({"data":{"bookmarkId":"b12"}})";

static const char* kBookmarks = R"({"data":[
  {"bookmarkId":"b1","postId":"p1","type":"post","createdAt":"2026-03-27T10:00:00.000Z"},
  {"bookmarkId":"b2","replyId":"r2","type":"reply","createdAt":"2026-03-27T10:05:00.000Z"}
],"cursor":null})";

static const char* kWatches = R"({"data":[
  {"id":"w1","postId":"p1","createdAt":"2026-03-27T10:00:00.000Z"},
  {"id":"w2","postId":"p5","createdAt":"2026-03-27T10:01:00.000Z"}
],"cursor":"w2"})";

static const char* kWatching = R"({"data":{"watching":true}})";

// An entry with an event (API 0.9.6): 19:00–22:00 at UTC+1 on Thu 24 Dec 2026.
static const char* kEventEntry = R"({"data":{
  "postId":"p20","authorId":"u2","authorUsername":"genghis_khan","content":"come along","topics":["events"],
  "repliesCount":0,"bookmarksCount":0,"isPublic":true,"deleted":false,"createdAt":"2026-12-01T10:00:00.000Z",
  "event":{"title":"Winter meetup","location":"The Basement","link":"https://example.org/meetup",
           "startAt":"2026-12-24T18:00:00.000Z","endAt":"2026-12-24T21:00:00.000Z","utcOffsetMinutes":60}
}})";

// An event without a title is not an event.
static const char* kEventNoTitle = R"({"data":{
  "postId":"p21","authorId":"u2","authorUsername":"x","content":"c","repliesCount":0,"bookmarksCount":0,
  "deleted":false,"createdAt":"2026-12-01T10:00:00.000Z",
  "event":{"title":"","startAt":"2026-12-24T18:00:00.000Z","utcOffsetMinutes":0}
}})";

static const char* kAttendance = R"({"data":{"postId":"p20","attending":true,"attendeesCount":12,"open":true}})";

// GET /v1/posts/:id/attendees: earliest first. One without a name is dropped.
static const char* kAttendees = R"({"data":[
  {"userId":"u1","username":"tardibyte","createdAt":"2026-12-02T10:00:00.000Z"},
  {"userId":"u3","username":"","createdAt":"2026-12-02T10:01:00.000Z"},
  {"userId":"u2","username":"genghis_khan","createdAt":"2026-12-02T10:02:00.000Z"}
],"cursor":"a3"})";
// GET /v1/topics: most entries first; the docs show no cursor. One without a
// name is dropped.
static const char* kTopics = R"({"data":[
  {"topicId":"t1","name":"music","postsCount":42,"createdAt":"2026-03-27T10:12:01.516Z"},
  {"topicId":"t2","name":"linux","postsCount":1},
  {"topicId":"t3","postsCount":9},
  {"topicId":"t4","name":"synths"}
]})";

}  // namespace fx
