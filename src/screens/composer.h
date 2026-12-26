#pragma once

#include <string>
#include <vector>

#include "lvui/tree_views.h"
#include "lvui/views/button_rows.h"
#include "lvui/views/cell_text.h"
#include "lvui/views/input_field.h"
#include "lvui/views/menu_overlay.h"
#include "lvui/views/text_box.h"
#include "lvui/views/top_bar.h"
#include "screens/lv_draw.h"
#include "feed/compose.h"
#include "screens/router.h"
#include "ui/widgets/input_line.h"
#include "ui/widgets/list_view.h"
#include "ui/widgets/overlay.h"
#include "ui/widgets/spell_strip.h"
#include "ui/widgets/text_area.h"

namespace rc {

// The entry Composer (spec §5): Title, Body, Topics, Public, NSFW and CW.
// Ctrl opens Post / Discard; board::postButton adds a Post button under the
// fields. The draft lives in RAM across visits until it is posted or
// discarded.
class ComposerScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void onKey(const KeyEvent&) override;
  void onEvent(const Event&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return menu_ != Menu::None; }
  void closeOverlays() override { menu_ = Menu::None; box_.close(); }
  bool acceptsText() const override;
  InputLine* editLine() override { return acceptsText() ? line() : nullptr; }
  TextArea* editArea() override { return acceptsText() && focus_ == kBody ? &body_ : nullptr; }
  std::u32string paletteLabel() const override;
  bool consumesBackspace() const override;

 private:
  enum Field { kTitle, kBody, kTopics, kPublic, kNsfw, kNoReplies, kCw, kFieldCount };
  enum class Menu { None, Actions, ConfirmPost, ConfirmDiscard };

  void fieldKey(const KeyEvent&);
  void menuKey(const KeyEvent&);
  void openActions();  // Post/Save, the event's items, Discard
  void openMenu(Menu m, std::u32string title, std::vector<ListItem> items);
  void pick();
  void post();
  void askLeave(bool toMap, bool toFeed);  // Back, the Feed key (toFeed), or the Map key (toMap)
  void goBack();        // the Feed, the guild, or the guild list
  void discard();       // clears the draft and goes back
  void load();          // the widgets from the draft
  void save();          // the focused field into the draft
  InputLine* line();    // the focused one-line field, or null

  // Where sync puts the fields, from the screen's rows.
  struct Rows {
    int cw, check, check2, topics, title, label, bodyTop, bodyBottom;
    int pad;  // touch boards pad the title with a row above and below
  };
  // button: rows under the fields kept for the Post button. wrapChecks: No
  // replies on a row of its own (check2), where the screen is narrow.
  static Rows layout(int rows, bool small, bool guild, int button, bool wrapChecks);
  void step(int d);  // the focus to the field above or below
  std::u32string statusTitle(bool guild) const;  // takes the feed lock for a guild
  void hints(bool guild, const char32_t*& hint, const char32_t*& touch) const;
  void sync();

  InputLine title_, topics_, cw_;
  TextArea body_{4096};
  SpellStrip spell_;    // for the title and the body
  int focus_ = kTitle;
  int cols_ = 40;       // the body width, for moving by line
  Menu menu_ = Menu::None;
  std::vector<std::string> actionKeys_;  // the actions menu's rows
  bool toMap_ = false;  // the pending leave goes to the guild list
  bool toFeed_ = false;  // ... or to the feed list, even from a guild thread
  std::string lastEditId_;  // the entry a discarded edit goes back to
  Overlay box_;

  // A touch target on the title's padding and the
  // checkboxes: a tap (or long press) emits {Focus, index, field}.
  struct FieldTap final : lvui::Tappable {
    void tapped(lv_obj_t* obj, bool hold) override;
    uint8_t field = 0;
    int16_t index = 0;
  };

  FieldTap titleTap_, publicField_, nsfwField_, noRepliesField_;
  // The Post button: a tap emits {Activate}.
  struct PostTap final : lvui::Tappable {
    void tapped(lv_obj_t* obj, bool hold) override;
  };
  PostTap postTap_;
  // The views, on the heap only while their tree is up (lvui/tree_views.h).
  // The objects held here go with them: a tree thrown away gives back the
  // old tree's.
  struct Views {
    lv_obj_t* root_ = nullptr;
    lv_obj_t* padAbove_ = nullptr;  // the title's padding rows, on inputBg
    lv_obj_t* padBelow_ = nullptr;
    lv_obj_t* promptTap_ = nullptr;  // over "Title ", which the padding's target covers
    lv_obj_t* checkFocus_ = nullptr;  // an outlined theme's focused checkbox
    lv_obj_t* publicTap_ = nullptr;
    lv_obj_t* nsfwTap_ = nullptr;
    lv_obj_t* noRepliesTap_ = nullptr;
    lv_obj_t* postButton_ = nullptr;  // board::postButton
    lv_obj_t* postLabel_ = nullptr;
    SyncGate<3> gate_;  // the update check, fresh with each tree
    lvui::TopBar status_;
    lvui::CellText text_;          // the Body label, its count and the checkboxes
    lvui::TextBox bodyView_;
    lvui::InputField titleView_, topicsView_, cwView_;
    lvui::SpellBar spellView_;
    lvui::HintBar hint_;
    lvui::MenuOverlay menuView_;
  };
  lvui::TreeViews<Views> v_;
};

// Settles a post that finished while another screen was showing: a success
// clears the draft, a failure shows its banner and keeps it.
void composerBackgroundEvent(const Event&);
// Opens the Composer on a copy of an entry of yours (guildSlug set for a
// guild thread); Save sends EditEntry, Discard and Back return to it.
void composerEditEntry(const std::string& postId, const std::string& guildSlug,
                       const EntryDraft& draft);
// As composerEditEntry, opening the event form first (or, remove = true, the
// Composer with the event taken off, for Save to send).
void composerEditEntryEvent(const std::string& postId, const std::string& guildSlug,
                            const EntryDraft& draft, bool remove = false);

// The event form's link to the Composer's draft: its event (true when it
// has one) and the start an edit may keep; Save sets it and goes back.
bool composerDraftEvent(EntryEvent& out, int64_t& keptStartMs);
void composerSetEvent(const EntryEvent& e);
void composerReturn();

// The draft's event (Composer → Add event…): title, location and link as
// one-line fields, the start and length with steppers. Back returns to the
// Composer, asking first when something changed.
class EventEditScreen : public Screen {
 public:
  void enter(const std::string&) override;
  void onKey(const KeyEvent&) override;
  void build(lv_obj_t* root) override;
  void update(int64_t nowMs) override;
  bool hasOverlay() const override { return box_.isOpen(); }
  void closeOverlays() override { box_.close(); }
  bool acceptsText() const override { return !box_.isOpen() && focus_ < kStarts; }
  InputLine* editLine() override { return acceptsText() ? &lines_[focus_] : nullptr; }
  bool consumesBackspace() const override { return acceptsText(); }

 private:
  enum Field { kTitle, kWhere, kLink, kStarts, kLength, kFields };
  EntryEvent current() const;
  int parts() const { return focus_ == kStarts ? 3 : 2; }
  void step(int field, int part, int delta);
  void save();
  void cancel();
  void sync();

  InputLine lines_[3];
  int64_t startMs_ = 0;
  int lenMin_ = 0;
  int offsetMin_ = 0;
  int64_t keptStartMs_ = -1;
  EntryEvent before_;
  int focus_ = kTitle, part_ = 0;
  Overlay box_;  // "Discard changes?"

  // The steppers' − and + on touch boards: a tap emits {Focus, part*2+plus, field}.
  struct StepTap final : lvui::Tappable {
    void tapped(lv_obj_t* obj, bool hold) override;
    uint8_t field = 0;
    int16_t index = 0;
  };
  StepTap taps_[10];  // Starts: 3 parts, Length: 2; − and + each
  struct Views {
    SyncGate<> gate_;
    lvui::TopBar status_;
    lvui::CellText text_;
    lvui::InputField fieldViews_[3];
    lv_obj_t* taps_[10] = {};
    lv_obj_t* focus_ = nullptr;  // an outlined theme's focused part
    lvui::MenuOverlay menuView_;
    lvui::HintBar hint_;
  };
  lvui::TreeViews<Views> v_;
};

}  // namespace rc
