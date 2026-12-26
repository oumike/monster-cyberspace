#include "feature_flags.h"
#if RC_FEAT_COMPOSER

#include "screens/composer.h"

#include <algorithm>

#include "app/app_state.h"
#include "app/ui_task.h"
#include "feed/compose.h"
#include "feed/event_form.h"
#include "feed/event_text.h"
#include "feed/feed_source.h"
#include "hal/board.h"
#include "lvui/input.h"
#include "lvui/styles.h"
#include "lvui/views/view_util.h"
#include "screens/lv_draw.h"
#include "store/locked_feed.h"

namespace rc {

namespace {

// The draft outlives the screen; only Post and Discard clear it.
EntryDraft gDraft;
bool gPosting = false;  // a PostEntry, PostGuildThread or EditEntry waits for its result
bool gPostingEdit = false;  // the one in flight is an EditEntry
std::string gGuildSlug;  // set: a new thread in that guild (Title, Body, Topics only)
// Editing an entry (composerEditEntry): its id, and a draft of its own, so
// the new-entry draft above stays as it was.
std::string gEditId, gEditGuild;
EntryDraft gEditDraft, gEditOrig;
bool gEditing = false;  // the screen shows gEditDraft

std::string gComposerKey;  // the Composer's last key, for the event form's way back

EntryDraft& D() { return gEditing ? gEditDraft : gDraft; }

bool sameEvent(const EntryEvent& a, const EntryEvent& b) {
  return a.title == b.title && a.location == b.location && a.link == b.link &&
         a.startMs == b.startMs && a.endMs == b.endMs && a.utcOffsetMin == b.utcOffsetMin;
}

bool sameDraft(const EntryDraft& a, const EntryDraft& b) {
  return a.title == b.title && a.body == b.body && a.topics == b.topics && a.cw == b.cw &&
         a.isPublic == b.isPublic && a.nsfw == b.nsfw && a.noReplies == b.noReplies && a.hasEvent == b.hasEvent &&
         (!a.hasEvent || sameEvent(a.event, b.event));
}

bool hasText() {
  if (gEditing) return !sameDraft(gEditDraft, gEditOrig);  // anything changed
  return !gDraft.title.empty() || !gDraft.body.empty() || !gDraft.topics.empty() ||
         !gDraft.cw.empty() || gDraft.hasEvent;
}

// An edited entry may keep its own start, even once it has passed.
int64_t keptStart() {
  return gEditing && gEditOrig.hadEvent ? gEditOrig.event.startMs : -1;
}

// True when the event settles the post (or edit) in flight.
bool settle(const Event& e) {
  if (!gPosting) return false;
  const bool edit = gPostingEdit;
  if (e.type != (edit ? EvtType::EntryEdited : EvtType::EntryPosted)) return false;
  gPosting = false;
  if (!edit) {
    if (e.ok) gDraft = EntryDraft{};
    else  // the draft stays, to post again by hand
      ui::banner(e.text.empty() ? std::string("Not posted") : e.text, true);
    return true;
  }
  if (e.ok) {
    gEditDraft = gEditOrig = EntryDraft{};
    gEditId.clear();
    ui::banner("Entry saved", false);
  } else {  // the changes stay, to save again by hand
    ui::banner(e.text.empty() ? std::string("Not saved") : e.text, true);
  }
  return true;
}

}  // namespace

void composerEditEntry(const std::string& postId, const std::string& guildSlug,
                       const EntryDraft& draft) {
  if (gPosting) {
    ui::banner("Still posting\u2026", true);
    return;
  }
  gEditId = postId;
  gEditGuild = guildSlug;
  gEditDraft = gEditOrig = draft;
  router::go(router::Id::Composer, "edit:" + postId);
}

void composerBackgroundEvent(const Event& e) { settle(e); }

void composerEditEntryEvent(const std::string& postId, const std::string& guildSlug,
                            const EntryDraft& draft, bool remove) {
  if (gPosting) {
    ui::banner("Still posting\u2026", true);
    return;
  }
  gEditId = postId;
  gEditGuild = guildSlug;
  gEditDraft = gEditOrig = draft;
  gEditing = true;
  gComposerKey = "edit:" + postId;
  if (remove) {
    gEditDraft.hasEvent = false;
    router::go(router::Id::Composer, gComposerKey);
    ui::banner("Event removed: Save to keep it so", false);
    return;
  }
  router::go(router::Id::EventEdit);
}

bool composerDraftEvent(EntryEvent& out, int64_t& keptStartMs) {
  out = D().event;
  keptStartMs = keptStart();
  return D().hasEvent;
}

void composerSetEvent(const EntryEvent& e) {
  D().event = e;
  D().hasEvent = true;
  router::go(router::Id::Composer, gComposerKey);
}

void composerReturn() { router::go(router::Id::Composer, gComposerKey); }

void ComposerScreen::enter(const std::string& key) {
  menu_ = Menu::None;
  toMap_ = toFeed_ = false;
  gComposerKey = key;
  gEditing = key.rfind("edit:", 0) == 0 && key.substr(5) == gEditId && !gEditId.empty();
  if (gEditing) gGuildSlug = gEditGuild;
  else gGuildSlug = key.rfind("guild:", 0) == 0 ? key.substr(6) : std::string();
  spell_.hide();
  title_.setFieldId(kTitle);
  body_.setFieldId(kBody);
  topics_.setFieldId(kTopics);
  cw_.setFieldId(kCw);
  load();
  if (!gGuildSlug.empty() && focus_ > kTopics) focus_ = kTitle;
}

std::u32string ComposerScreen::paletteLabel() const {
  return gEditing ? U"save or discard\u2026" : U"post or discard\u2026";
}

bool ComposerScreen::acceptsText() const {
  if (menu_ != Menu::None || gPosting) return false;
  return focus_ == kTitle || focus_ == kBody || focus_ == kTopics || focus_ == kCw;
}

bool ComposerScreen::consumesBackspace() const {
  if (!acceptsText()) return false;
  if (focus_ == kBody) return body_.length() > 0;
  const InputLine* in = focus_ == kTitle ? &title_ : focus_ == kTopics ? &topics_ : &cw_;
  return !in->text().empty();
}

void ComposerScreen::load() {
  title_.setText(utf8ToU32(D().title));
  topics_.setText(utf8ToU32(D().topics));
  cw_.setText(utf8ToU32(D().cw));
  body_.clear();
  for (char32_t c : utf8ToU32(D().body)) body_.insert(c);
  if (!hasText()) focus_ = kTitle;
}

void ComposerScreen::save() {
  switch (focus_) {
    case kTitle: D().title = title_.utf8(); break;
    case kBody: D().body = body_.utf8(); break;
    case kTopics: D().topics = topics_.utf8(); break;
    case kCw: D().cw = cw_.utf8(); break;
    default: break;
  }
}

InputLine* ComposerScreen::line() {
  switch (focus_) {
    case kTitle: return &title_;
    case kTopics: return &topics_;
    case kCw: return &cw_;
    default: return nullptr;
  }
}

// ---- keys ----

void ComposerScreen::onKey(const KeyEvent& k) {
  if (menu_ != Menu::None) return menuKey(k);
  fieldKey(k);
}

void ComposerScreen::fieldKey(const KeyEvent& k) {
  if (focus_ == kTitle ? spell_.key(k, title_) : focus_ == kBody && spell_.key(k, body_)) {
    save();
    return;
  }
  if (k.action == Action::Back) return askLeave(false, false);
  if (k.action == Action::OpenFeed) return askLeave(false, true);
  if (k.action == Action::OpenMap) return askLeave(true, false);
  if (gPosting) return;  // no edits while the post is in flight
  InputLine* in = line();
  switch (k.action) {
    case Action::Char:
      if (in) in->insert(k.ch);
      else if (focus_ == kBody) body_.insert(k.ch);
      // Titles and bodies are prose; topics and the CW are tags and labels.
#if RC_FEAT_SPELL
      if (focus_ == kTitle) spell_.typed(title_, spell::english(), app().cfg.spellCheck);
      else if (focus_ == kBody) spell_.typed(body_, spell::english(), app().cfg.spellCheck);
      else spell_.hide();
#endif
      save();
      break;
    case Action::Backspace:
      if (in) in->backspace();
      else if (focus_ == kBody) body_.backspace();
      save();
      break;
    case Action::ClearLine:
      if (in) in->clear();
      save();
      break;
    case Action::Left:
      if (in) in->left();
      else if (focus_ == kBody) body_.left();
      break;
    case Action::Right:
      if (in) in->right();
      else if (focus_ == kBody) body_.right();
      break;
    case Action::Up:
      // In Body, Up moves by line first; form fields don't wrap.
      if (focus_ == kBody && body_.up(cols_)) break;
      step(-1);
      break;
    case Action::Down:
      if (focus_ == kBody && body_.down(cols_)) break;
      step(1);
      break;
    case Action::Select:
      if (focus_ == kBody) {
        body_.insert(U'\n');
        save();
      } else if (focus_ == kPublic) {
        D().isPublic = !D().isPublic;
      } else if (focus_ == kNsfw) {
        D().nsfw = !D().nsfw;
      } else if (focus_ == kNoReplies) {
        D().noReplies = !D().noReplies;
      } else {
        step(1);
      }
      break;
    case Action::Palette:
    case Action::Options:
      openActions();
      break;
    case Action::Activate:  // the Post button
      if (board::postButton()) post();
      break;
    case Action::Focus:
      if (!gGuildSlug.empty() && k.target > kTopics) break;
      if (k.target == kPublic) {
        focus_ = kPublic;
        D().isPublic = !D().isPublic;
      } else if (k.target == kNsfw) {
        focus_ = kNsfw;
        D().nsfw = !D().nsfw;
      } else if (k.target == kNoReplies) {
        if (gEditing) break;
        focus_ = kNoReplies;
        D().noReplies = !D().noReplies;
      } else if (k.target < kFieldCount) {
        focus_ = k.target;
        if (InputLine* f = line()) f->setCursor(k.index);
        else if (focus_ == kBody) body_.setCursor(k.index);
      }
      break;
    default:
      break;
  }
}

void ComposerScreen::step(int d) {
  int f = focus_ + d;
  if (f == kNoReplies && gEditing) f += d;  // fixed once published
  if (f >= kTitle && f <= (gGuildSlug.empty() ? kCw : kTopics)) focus_ = f;
}

void ComposerScreen::goBack() {
  if (gEditing && !toMap_ && !toFeed_) {
    const std::string id = gEditId.empty() ? lastEditId_ : gEditId;
    if (!id.empty()) return router::go(router::Id::Entry, id);
  }
  if (toMap_) router::go(router::Id::GuildList);
  else if (!gGuildSlug.empty() && !toFeed_) router::go(router::Id::Guild, gGuildSlug);
  else router::go(router::Id::FeedList);
}

void ComposerScreen::askLeave(bool toMap, bool toFeed) {
  toMap_ = toMap;
  toFeed_ = toFeed;
  // A post in flight keeps the draft until it settles.
  if (gPosting) return goBack();
  if (!hasText()) return discard();
  openMenu(Menu::ConfirmDiscard, gEditing ? U"Discard changes?" : U"Discard draft?",
           {ListItem{U"Cancel", U""}, ListItem{U"Discard", U"", ItemTone::Error}});
}

void ComposerScreen::discard() {
  if (gEditing) {
    lastEditId_ = gEditId;
    gEditId.clear();
    gEditDraft = gEditOrig = EntryDraft{};
    return goBack();
  }
  D() = EntryDraft{};
  load();
  focus_ = kTitle;
  goBack();
}

// ---- menus ----

void ComposerScreen::openActions() {
  std::vector<ListItem> items;
  actionKeys_.clear();
  auto add = [&](const char32_t* label, const char* key, ItemTone tone = ItemTone::Normal) {
    items.push_back(ListItem{label, U"", tone});
    actionKeys_.push_back(key);
  };
  add(gEditing ? U"Save\u2026" : U"Post\u2026", "post");
  add(D().hasEvent ? U"Edit event\u2026" : U"Add event\u2026", "event");
  if (D().hasEvent) add(U"Remove event", "unevent");
  add(U"Discard\u2026", "discard", ItemTone::Error);
  openMenu(Menu::Actions, gGuildSlug.empty() ? U"entry" : U"thread", std::move(items));
}

void ComposerScreen::openMenu(Menu m, std::u32string title, std::vector<ListItem> items) {
  menu_ = m;
  box_.open(std::move(title), std::move(items));  // Post in the actions menu; Cancel in a confirm
}

void ComposerScreen::menuKey(const KeyEvent& k) {
  if (k.action == Action::Palette) {
    menu_ = Menu::None;
    toMap_ = toFeed_ = false;
    box_.close();
    return;
  }
  switch (box_.key(k)) {
    case Overlay::Result::Picked:
      pick();
      break;
    case Overlay::Result::Closed:
      menu_ = Menu::None;
      toMap_ = toFeed_ = false;
      break;
    case Overlay::Result::None:
      break;
  }
}

void ComposerScreen::pick() {
  const int i = box_.selected();
  const Menu m = menu_;
  menu_ = Menu::None;
  switch (m) {
    case Menu::Actions: {
      const std::string key = i >= 0 && i < int(actionKeys_.size()) ? actionKeys_[i] : "";
      if (key == "post") {
        post();
      } else if (key == "event") {
        if (gPosting) ui::banner("Still posting\u2026", true);
        else router::go(router::Id::EventEdit);
      } else if (key == "unevent") {
        if (!gPosting) D().hasEvent = false;
      } else if (key == "discard") {
        if (!hasText()) discard();
        else askLeave(false, false);
      }
      break;
    }
    case Menu::ConfirmPost:
      if (i != 1) break;
      if (gPosting) break;
      if (app().conn == 0) {
        ui::banner("Offline: not posted", true);
        break;
      }
      gPosting = true;
      gPostingEdit = gEditing;
      if (gEditing)
        feedSource().command(
            Command{CmdType::EditEntry, gEditId, entryPatchJson(D(), !gGuildSlug.empty())});
      else if (gGuildSlug.empty())
        feedSource().command(Command{CmdType::PostEntry, entryJson(D())});
      else
        feedSource().command(Command{CmdType::PostGuildThread, gGuildSlug, guildThreadJson(D())});
      break;
    case Menu::ConfirmDiscard:
      if (i == 1) discard();
      else toMap_ = toFeed_ = false;
      break;
    case Menu::None:
      break;
  }
}

void ComposerScreen::post() {
  if (gPosting) {
    ui::banner("Still posting\u2026", true);
    return;
  }
  std::string err = validateDraft(D());
  if (err.empty() && D().hasEvent) err = validateEvent(D().event, nowEpochMs(), keptStart());
  if (!err.empty()) {
    ui::banner(err, true);
    return;
  }
  if (app().conn == 0) {
    ui::banner("Offline: not posted", true);
    return;
  }
  if (gEditing) {
    openMenu(Menu::ConfirmPost, U"Save changes? (5 per minute, 30 per day)",
             {ListItem{U"Cancel", U""}, ListItem{U"Save", U""}});
    return;
  }
  openMenu(Menu::ConfirmPost,
           gGuildSlug.empty() ? U"Post entry? (2 per minute, 24 per day)"
                              : U"Post thread? (2 per minute, 24 per day)",
           {ListItem{U"Cancel", U""}, ListItem{U"Post", U""}});
}

// ---- events ----

void ComposerScreen::onEvent(const Event& e) {
  if (!settle(e) || !e.ok) return;
  if (gEditing) {
    focus_ = kTitle;
    router::go(router::Id::Entry, e.text);  // opened again, edited
    return;
  }
  load();  // the cleared draft
  focus_ = kTitle;
  router::go(router::Id::Entry, e.text);
}

// ---- drawing ----

ComposerScreen::Rows ComposerScreen::layout(int rows, bool small, bool guild, int button, bool wrapChecks) {
  // Rows: title, the body label, the body, topics, the checkboxes, CW, the
  // Post button, hint (a guild thread has only title, body and topics).
  Rows r;
  const int hintRows = (small ? 1 : 0) + button;
  r.cw = guild ? rows : rows - 1 - hintRows;
  r.check2 = guild ? rows : r.cw - 1;
  r.check = guild ? rows : r.check2 - (wrapChecks ? 1 : 0);
  r.topics = guild ? rows - 1 - hintRows : r.check - 1;
  // Touch boards pad the title with a row above and below, so it's easier
  // to hit; a tap on the padding puts the cursor at the end.
  r.pad = board::hasTouch() ? 1 : 0;
  r.title = 1 + r.pad;
  r.label = r.title + 1 + r.pad;
  r.bodyTop = r.label + 1;
  r.bodyBottom = std::max(r.bodyTop + 1, r.topics);
  return r;
}

std::u32string ComposerScreen::statusTitle(bool guild) const {
  if (gEditing) return guild ? U"edit thread" : U"edit entry";
  if (!guild) return U"new entry";
  std::string name = lockedFeed().with([](FeedState& s) {
    const Guild* gd = s.guilds.guild();
    return gd ? (gd->name.empty() ? gd->slug : gd->name) : std::string();
  });
  if (name.empty()) name = gGuildSlug;
  return U"new thread \u00b7 " + utf8ToU32(name);
}

void ComposerScreen::hints(bool guild, const char32_t*& hint, const char32_t*& touch) const {
  if (menu_ != Menu::None) {
    hint = U"\u2191\u2193 pick  \u25CF choose  back: close";
    touch = U"tap: choose  outside: close";
  } else if (gPosting) {
    hint = touch = gEditing ? U"saving\u2026" : U"posting\u2026";
  } else if (spell_.visible() && (focus_ == kTitle || focus_ == kBody)) {
    hint = U"\u2190\u2192 spelling  \u25CF keep";
    touch = U"tap a spelling, or keep typing";
  } else if (gEditing) {
    if (focus_ == kBody) {
      hint = U"\u25CF new line  \u2191\u2193 lines  ctrl save  back: entry";
      touch = U"\u25CF new line  \u2191\u2193 lines  \u22ef save  \u2039 entry";
    } else if (focus_ == kPublic || focus_ == kNsfw || focus_ == kNoReplies) {
      hint = U"\u25CF toggle  \u2191\u2193 fields  ctrl save  back: entry";
      touch = U"tap to toggle  \u22ef save  \u2039 entry";
    } else {
      hint = U"\u2191\u2193 fields  ctrl save  back: entry";
      touch = U"tap a field  \u22ef save  \u2039 entry";
    }
  } else if (focus_ == kBody) {
    hint = guild ? U"\u25CF new line  \u2191\u2193 lines  ctrl post  back: guild"
                 : U"\u25CF new line  \u2191\u2193 lines  ctrl post  back: feed";
    touch = guild ? U"\u25CF new line  \u2191\u2193 lines  \u22ef post  \u2039 guild"
                  : U"\u25CF new line  \u2191\u2193 lines  \u22ef post  \u2039 feed";
  } else if (focus_ == kPublic || focus_ == kNsfw || focus_ == kNoReplies) {
    hint = U"\u25CF toggle  \u2191\u2193 fields  ctrl post  back: feed";
    touch = U"tap to toggle  \u22ef post  \u2039 feed";
  } else {
    hint = guild ? U"\u2191\u2193 fields  ctrl post  back: guild"
                 : U"\u2191\u2193 fields  ctrl post  back: feed";
    touch = guild ? U"tap a field  \u22ef post  \u2039 guild" : U"tap a field  \u22ef post  \u2039 feed";
  }
}

// ---- LVGL ----

void ComposerScreen::PostTap::tapped(lv_obj_t*, bool) {
  KeyEvent e;
  e.action = Action::Activate;
  lvui::emit(e);
}

void ComposerScreen::FieldTap::tapped(lv_obj_t*, bool) {
  KeyEvent e;
  e.action = Action::Focus;
  e.index = index;
  e.target = field;
  lvui::emit(e);
}

namespace {

// A bare touch target with nothing drawn.
lv_obj_t* tapBox(lv_obj_t* parent, lvui::Tappable* v) {
  lv_obj_t* o = lvui::plainBox(parent);
  lvui::addTap(o, v);
  return o;
}

}  // namespace

void ComposerScreen::build(lv_obj_t* root) {
  v_.make(root);
  v_->root_ = root;
  titleTap_.field = kTitle;
  publicField_.field = kPublic;
  nsfwField_.field = kNsfw;
  noRepliesField_.field = kNoReplies;
  v_->text_.create(root);
  v_->padAbove_ = tapBox(root, &titleTap_);
  lvui::addStyle(v_->padAbove_, lvui::Role::Input);
  v_->padBelow_ = tapBox(root, &titleTap_);
  lvui::addStyle(v_->padBelow_, lvui::Role::Input);
  v_->bodyView_.create(root);
  v_->titleView_.create(root);
  v_->topicsView_.create(root);
  v_->cwView_.create(root);
  v_->promptTap_ = tapBox(root, &titleTap_);
  v_->checkFocus_ = lvui::plainBox(root);
  lvui::addStyle(v_->checkFocus_, lvui::Role::Focused);
  v_->publicTap_ = tapBox(root, &publicField_);
  v_->nsfwTap_ = tapBox(root, &nsfwField_);
  v_->noRepliesTap_ = tapBox(root, &noRepliesField_);
  if (board::postButton()) {
    v_->postButton_ = tapBox(root, &postTap_);
    lvui::addStyle(v_->postButton_, lvui::Role::Selected);
    v_->postLabel_ = lvui::lineLabel(v_->postButton_);
    lv_obj_set_width(v_->postLabel_, LV_SIZE_CONTENT);
    lv_obj_center(v_->postLabel_);
  }
  v_->spellView_.create(root);
  v_->hint_.create(root);
  v_->status_.create(root);
  v_->menuView_.create(root);
  sync();
}

void ComposerScreen::update(int64_t nowMs) {
  // The draft changes only with keys, and the post's result with EntryPosted,
  // both counted by ui::inputSeq().
  if (v_->gate_.due(v_->root_, nowMs, {int64_t(focus_), int64_t(menu_), int64_t(gPosting)})) sync();
}

void ComposerScreen::sync() {
  const Theme& t = lvui::currentTheme();
  const bool small = app().cfg.textSize == TextSize::Compact;
  const int rows = v_->text_.rows(), cols = v_->text_.cols();
  cols_ = cols - TextArea::kBarCols;
  const bool guild = !gGuildSlug.empty();
  syncStatus(v_->status_, statusTitle(guild), -1, true);
  // The Post button: two rows, a margin above.
  const int button = v_->postButton_ ? 3 : 0;
  // "[ ] Public  [ ] NSFW  [ ] No replies"
  const bool wrapChecks = !guild && !gEditing && cols < 36;
  const Rows r = layout(rows, small, guild, button, wrapChecks);
  if (button) {
    const int top = rows - (small ? 1 : 0) - button + 1;
    placeCells(v_->postButton_, 0, top, cols, top + 2);
    lvui::setText(v_->postLabel_, gPosting  ? (gEditing ? U"Saving\u2026" : U"Posting\u2026")
                                  : gEditing ? U"Save"
                                             : U"Post");
    lv_obj_center(v_->postLabel_);
  }

  // The title, padded on touch boards; the padding's target puts the cursor
  // at the end, as does a tap on the prompt.
  title_.setDisabled(focus_ != kTitle || gPosting);
  titleTap_.index = static_cast<int16_t>(title_.text().size());
  lvui::setHidden(v_->padAbove_, !r.pad);
  lvui::setHidden(v_->padBelow_, !r.pad);
  lvui::setHidden(v_->promptTap_, !r.pad);
  if (r.pad) {
    placeCells(v_->padAbove_, 0, r.title - 1, cols, r.title);
    placeCells(v_->padBelow_, 0, r.title + 1, cols, r.title + 2);
    placeCells(v_->promptTap_, 0, r.title, int(std::u32string_view(U"Title ").size()), r.title + 1);
  }
  placeCells(v_->titleView_.obj(), 0, r.title, cols, r.title + 1);
  v_->titleView_.sync(title_, U"Title ");

  v_->text_.begin();
  v_->text_.line(0, r.label, "Body", focus_ == kBody ? t.fg : t.dim);
  std::string count = std::to_string(body_.length()) + "/4096";
  const int countCol = std::max(0, cols - int(count.size()));
  v_->text_.line(countCol, r.label, count, t.dim);
  // The draft's event beside the label; a long press on the body edits it.
  if (D().hasEvent && countCol > 7)
    v_->text_.line(5, r.label, "\u25C6 " + D().event.title, t.sys, countCol - 6);
  placeCells(v_->bodyView_.obj(), 0, r.bodyTop, cols, r.bodyBottom);
  v_->bodyView_.sync(body_, focus_ == kBody && !gPosting);

  topics_.setDisabled(focus_ != kTopics || gPosting);
  placeCells(v_->topicsView_.obj(), 0, r.topics, cols, r.topics + 1);
  v_->topicsView_.sync(topics_, U"Topics ");

  // The checkboxes: a focused one in selection colours, or outlined.
  bool outline = false;
  lvui::setHidden(v_->publicTap_, guild);
  lvui::setHidden(v_->nsfwTap_, guild);
  lvui::setHidden(v_->noRepliesTap_, guild || gEditing);
  if (!guild) {
    auto box = [&](int col, int row, bool on, const char32_t* label, bool focused) {
      std::u32string s = std::u32string(on ? U"[x] " : U"[ ] ") + label;
      const int w = focused && !t.outlined ? v_->text_.filled(col, row, s, t.selectFg, t.selectBg)
                                           : v_->text_.line(col, row, s, t.fg, cols - col);
      if (focused && t.outlined && w > 0) {
        placeCells(v_->checkFocus_, col, row, w, row + 1);
        outline = true;
      }
      return col + w;
    };
    const int col = box(0, r.check, D().isPublic, U"Public", focus_ == kPublic);
    const int nsfwStart = col + 2;
    const int nsfwEnd = box(nsfwStart, r.check, D().nsfw, U"NSFW", focus_ == kNsfw);
    placeCells(v_->publicTap_, 0, r.check, std::max(1, col), r.check + 1);
    placeCells(v_->nsfwTap_, nsfwStart, r.check, std::max(1, nsfwEnd - nsfwStart), r.check + 1);
    if (!gEditing) {
      const int start = wrapChecks ? 0 : nsfwEnd + 2;
      const int end = box(start, r.check2, D().noReplies, U"No replies", focus_ == kNoReplies);
      placeCells(v_->noRepliesTap_, start, r.check2, std::max(1, end - start), r.check2 + 1);
    }
  }
  v_->text_.end();
  lvui::setHidden(v_->checkFocus_, !outline);

  lvui::setHidden(v_->cwView_.obj(), guild);
  if (!guild) {
    cw_.setDisabled(focus_ != kCw || gPosting);
    placeCells(v_->cwView_.obj(), 0, r.cw, cols, r.cw + 1);
    v_->cwView_.sync(cw_, U"CW ");
  }

#if RC_FEAT_SPELL
  // Suggestions sit between the title and the body, over the label.
  if (spell_.visible() && (focus_ == kTitle || focus_ == kBody) && menu_ == Menu::None) {
    placeCells(v_->spellView_.obj(), 0, r.label, cols, r.label + 1);
    v_->spellView_.sync(spell_);
  } else {
    lvui::setHidden(v_->spellView_.obj(), true);
  }
#else
  lvui::setHidden(v_->spellView_.obj(), true);
#endif

  v_->menuView_.setPlace(OverlayPlace::Centre, rows * v_->text_.cell().h, 0, 0);
  v_->menuView_.sync(box_);

  lvui::setHidden(v_->hint_.obj(), !small);
  if (small) {
    const char32_t* hint;
    const char32_t* touch;
    hints(guild, hint, touch);
    syncHint(v_->hint_, hint, touch);
  }
}

}  // namespace rc

#endif  // RC_FEAT_COMPOSER
