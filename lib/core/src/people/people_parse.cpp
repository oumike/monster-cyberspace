#include "people/people_parse.h"

#include <ArduinoJson.h>

#include <cctype>

#include "feed/feed_parse.h"
#include "feed/markdown_text.h"

namespace rc {

namespace {

std::string str(JsonVariantConst v) {
  const char* s = v.as<const char*>();
  return s ? std::string(s) : std::string();
}

bool load(std::string_view body, JsonDocument& doc) {
  return !deserializeJson(doc, body.data(), body.size());
}

std::string cursorOf(JsonVariantConst c) {
  if (c.is<const char*>()) return str(c);
  if (c.is<int64_t>()) return std::to_string(c.as<int64_t>());
  return std::string();
}

int count(JsonVariantConst v) { return v.is<int>() ? v.as<int>() : -1; }

}  // namespace

bool parseProfile(std::string_view body, Profile& out) {
  JsonDocument doc;
  if (!load(body, doc)) return false;
  JsonVariantConst d = doc["data"];
  if (!d.is<JsonObjectConst>()) return false;
  Profile p;
  p.username = str(d["username"]);
  if (p.username.empty()) return false;
  p.userId = str(d["userId"]);
  p.displayName = str(d["displayName"]);
  p.bio = str(d["bio"]);
  truncateUtf8(p.bio, kProfileBioBytes);
  p.guildSlug = str(d["guildSlug"]);
  p.guildIcon = str(d["guildIcon"]);
  p.guildName = str(d["guildName"]);
  p.locationName = str(d["locationName"]);
  p.websiteUrl = str(d["websiteUrl"]);
  p.websiteName = str(d["websiteName"]);
  p.pinnedPostId = str(d["pinnedPostId"]);
  p.serial = count(d["serialNumber"]);
  p.followers = count(d["followersCount"]);
  p.following = count(d["followingCount"]);
  p.publicPosts = count(d["publicPostsCount"]);
  std::string created = str(d["createdAt"]);
  std::string active = str(d["lastActiveAt"]);
  p.createdMs = created.empty() ? -1 : parseIsoMs(created);
  p.lastActiveMs = active.empty() ? -1 : parseIsoMs(active);
  p.supporter = d["isSupporter"].as<bool>();
  out = std::move(p);
  return true;
}

bool parseBlockedUsers(std::string_view body, std::vector<std::string>& out) {
  JsonDocument doc;
  if (!load(body, doc) || !doc["data"].is<JsonObjectConst>()) return false;
  out.clear();
  for (JsonVariantConst u : doc["data"]["blockedUsers"].as<JsonArrayConst>()) {
    std::string s = str(u);
    if (!s.empty()) out.push_back(std::move(s));
  }
  return true;
}

bool parseFollowPage(std::string_view body, std::vector<Follow>& out, std::string& cursor) {
  JsonDocument doc;
  if (!load(body, doc) || !doc["data"].is<JsonArrayConst>()) return false;
  out.clear();
  for (JsonVariantConst d : doc["data"].as<JsonArrayConst>()) {
    Follow f{str(d["followId"]), str(d["followerId"]), str(d["followedId"])};
    if (!f.followId.empty() && !f.followedId.empty()) out.push_back(std::move(f));
  }
  cursor = cursorOf(doc["cursor"]);
  return true;
}

bool hasUsername(const std::vector<std::string>& names, const std::string& username) {
  auto low = [](unsigned char c) { return std::tolower(c); };
  for (const std::string& n : names) {
    if (n.size() != username.size()) continue;
    bool same = true;
    for (size_t i = 0; i < n.size() && same; ++i) same = low(n[i]) == low(username[i]);
    if (same) return true;
  }
  return false;
}

bool parseFollowId(std::string_view body, std::string& followId) {
  JsonDocument doc;
  if (!load(body, doc)) return false;
  std::string id = str(doc["data"]["followId"]);
  if (id.empty()) return false;
  followId = std::move(id);
  return true;
}

bool parseUserReplies(std::string_view body, std::vector<UserReply>& out, std::string& cursor) {
  JsonDocument doc;
  if (!load(body, doc) || !doc["data"].is<JsonArrayConst>()) return false;
  out.clear();
  for (JsonVariantConst d : doc["data"].as<JsonArrayConst>()) {
    if (d["deleted"].as<bool>()) continue;
    UserReply r;
    r.replyId = str(d["replyId"]);
    if (r.replyId.empty()) continue;
    r.postId = str(d["postId"]);
    r.content = str(d["content"]);
    truncateUtf8(r.content, kUserReplyBytes);
    std::string created = str(d["createdAt"]);
    r.createdMs = created.empty() ? -1 : parseIsoMs(created);
    out.push_back(std::move(r));
  }
  cursor = cursorOf(doc["cursor"]);
  return true;
}

bool parseUserGuilds(std::string_view body, std::vector<UserGuild>& out) {
  JsonDocument doc;
  if (!load(body, doc) || !doc["data"].is<JsonArrayConst>()) return false;
  out.clear();
  for (JsonVariantConst d : doc["data"].as<JsonArrayConst>()) {
    UserGuild g{str(d["slug"]), str(d["name"]), str(d["icon"]), str(d["role"])};
    if (!g.slug.empty()) out.push_back(std::move(g));
  }
  return true;
}

bool parseUserRefs(std::string_view body, std::vector<UserRef>& out) {
  JsonDocument doc;
  if (!load(body, doc) || !doc["data"].is<JsonArrayConst>()) return false;
  out.clear();
  for (JsonVariantConst d : doc["data"].as<JsonArrayConst>()) {
    UserRef u{str(d["userId"]), str(d["username"])};
    if (!u.username.empty()) out.push_back(std::move(u));
  }
  return true;
}

}  // namespace rc
