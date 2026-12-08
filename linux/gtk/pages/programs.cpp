// SPDX-License-Identifier: GPL-3.0-or-later
// Programs (src/screens/programs.cpp): the read-only gallery and one
// program's source, unwrapped in monospace, with its releases.
#include "feature_flags.h"
#if RC_FEAT_PROGRAMS

#include <algorithm>
#include <cstdlib>

#include "app/app_state.h"
#include "feed/feed_source.h"
#include "gapp.h"
#include "store/locked_programs.h"
#include "ui/feed_layout.h"
#include "util/utf8.h"
#include "views.h"

using namespace rc;

namespace gapp {
namespace {

std::string age(int64_t ms) { return ms > 0 ? relativeAge(ms, nowEpochMs()) : std::string(); }

std::string kb(size_t bytes) { return std::to_string((bytes + 1023) / 1024) + " KB"; }

const char* kOlderKey = "\x01older";

class ProgramsPage : public Page {
 public:
  ProgramsPage(const std::string&, const std::string&) {
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    gtk_box_pack_start(GTK_BOX(top), button("Refresh", [this] { request(false); }), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);
    list_.onActivate = [this](const Row& r) {
      if (r.key == kOlderKey) request(true);
      else go(PageId::Program, r.key);
    };
    list_.onEnd = [this] {
      if (more_) request(true);
    };
    gtk_box_pack_start(GTK_BOX(root_), list_.widget(), TRUE, TRUE, 0);
  }

  ~ProgramsPage() override { feedSource().command(Command{CmdType::ClosePrograms}); }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return "Programs"; }
  GtkWidget* focusWidget() override { return list_.list(); }

  void show() override {
    failed_ = false;
    const bool loaded = lockedPrograms().with([](ProgramsState& s) { return s.loaded; });
    if (!loaded) request(false);
    refresh();
  }

  void onEvent(const Event& e) override {
    if (e.type != EvtType::ProgramsLoaded) return;
    loading_ = false;
    failed_ = !e.ok;
    refresh();
  }

  void tick(int64_t now) override {
    if (now - lastRefresh_ >= 1000) refresh();
  }

 private:
  void request(bool more) {
    if (loading_) return;
    loading_ = true;
    failed_ = false;
    feedSource().command(Command{more ? CmdType::MorePrograms : CmdType::OpenPrograms});
    refresh();
  }

  void refresh() {
    lastRefresh_ = nowEpochMs();
    std::vector<Row> rows;
    lockedPrograms().with([&](ProgramsState& s) {
      for (const auto& p : s.list) {
        Row r;
        r.key = p.id;
        r.text = (p.name.empty() ? p.id : p.name) + "  @" + p.owner;
        r.detail = p.description;
        r.badge = p.runtime;
        rows.push_back(std::move(r));
      }
      more_ = !s.cursor.empty();
    });
    if (more_ && !rows.empty()) {
      Row r;
      r.key = kOlderKey;
      r.text = loading_ ? "loading\u2026" : "Older\u2026";
      r.dim = true;
      rows.push_back(std::move(r));
    }
    list_.setEmptyText(app().conn == 0 && (loading_ || failed_) ? "Offline"
                       : failed_                                ? "Couldn't load"
                       : loading_                               ? "Loading\u2026"
                                                                : "No programs");
    list_.setRows(std::move(rows));
  }

  GtkWidget* root_;
  RowList list_;
  bool more_ = false, loading_ = false, failed_ = false;
  int64_t lastRefresh_ = 0;
};

class ProgramPage : public Page {
 public:
  ProgramPage(const std::string& id, const std::string& release)
      : id_(id), release_(release.empty() ? 0 : std::max(0, std::atoi(release.c_str()))) {
    lockedPrograms().with([&](ProgramsState& s) {
      for (const auto& p : s.list)
        if (p.id == id_) latest_ = p.release;
    });
    root_ = vbox(4);
    GtkWidget* top = hbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(top), 4);
    releases_ = button("Releases\u2026", [this] { pickRelease(); });
    profile_ = button("Author's profile", [this] {
      if (!src_.info.owner.empty()) go(PageId::Profile, src_.info.owner);
    });
    wrap_ = gtk_check_button_new_with_label("Wrap long lines");
    gtk_box_pack_start(GTK_BOX(top), releases_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top), profile_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top), wrap_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top), button("Refresh", [this] { request(); }), FALSE, FALSE, 0);
    status_ = label("", "dim", false);
    gtk_box_pack_end(GTK_BOX(top), status_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), top, FALSE, FALSE, 0);

    head_ = vbox(2);
    gtk_container_set_border_width(GTK_CONTAINER(head_), 6);
    name_ = label("", "mc-heading");
    meta_ = label("", "dim");
    desc_ = label("");
    for (GtkWidget* l : {name_, meta_, desc_}) {
      gtk_widget_set_halign(l, GTK_ALIGN_START);
      gtk_label_set_xalign(GTK_LABEL(l), 0);
      gtk_label_set_selectable(GTK_LABEL(l), TRUE);
      gtk_box_pack_start(GTK_BOX(head_), l, FALSE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(head_), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(root_), head_, FALSE, FALSE, 0);

    text_ = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(text_), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(text_), GTK_WRAP_NONE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(text_), TRUE);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(text_), 6);
    addClass(text_, "mc-log");
    g_signal_connect(wrap_, "toggled", G_CALLBACK(+[](GtkToggleButton* b, gpointer tv) {
                       gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(tv), gtk_toggle_button_get_active(b)
                                                                          ? GTK_WRAP_CHAR
                                                                          : GTK_WRAP_NONE);
                     }),
                     text_);
    GtkWidget* sc = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(sc), text_);
    gtk_box_pack_start(GTK_BOX(root_), sc, TRUE, TRUE, 0);
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return title_; }
  GtkWidget* focusWidget() override { return text_; }

  void show() override {
    if (!loaded_) request();
    sync();
  }

  void onEvent(const Event& e) override {
    if (e.type != EvtType::ProgramLoaded) return;
    if (e.text != id_ + "\n" + std::to_string(release_)) return;
    loading_ = false;
    if (!e.ok) {
      failed_ = !loaded_;
      sync();
      return;
    }
    ProgramSource src;
    const bool mine = lockedPrograms().with([&](ProgramsState& s) {
      if (s.open.info.id != id_ || s.openRelease != release_) return false;
      src = s.open;
      return true;
    });
    if (!mine) return;
    src_ = std::move(src);
    latest_ = std::max(latest_, src_.info.release);
    loaded_ = true;
    failed_ = false;
    fill();
    sync();
  }

 private:
  void request() {
    if (loading_) return;
    loading_ = true;
    failed_ = false;
    Command c{CmdType::OpenProgram, id_};
    c.n = release_;
    feedSource().command(c);
    sync();
  }

  void pickRelease() {
    if (latest_ <= 1) return;
    std::vector<std::string> names;
    const int shown = src_.info.release > 0 ? src_.info.release : latest_;
    for (int n = latest_; n >= 1; --n)
      names.push_back("release " + std::to_string(n) + (n == shown ? "  (shown)" : ""));
    const int i = choose("Releases", names);
    if (i < 0) return;
    const int n = latest_ - i;
    if (n >= 1 && n != shown) go(PageId::Program, id_, std::to_string(n));
  }

  void fill() {
    const ProgramInfo& p = src_.info;
    gtk_label_set_text(GTK_LABEL(name_), (p.name.empty() ? p.id : p.name).c_str());
    std::string meta = "@" + p.owner + " \u00b7 " + p.runtime;
    if (p.release > 0) meta += " \u00b7 release " + std::to_string(p.release);
    const std::string when = age(p.publishedMs);
    if (!when.empty()) meta += " \u00b7 " + when;
    gtk_label_set_text(GTK_LABEL(meta_), meta.c_str());
    gtk_label_set_text(GTK_LABEL(desc_), p.description.c_str());
    gtk_widget_set_visible(desc_, !p.description.empty());
    std::string text;
    if (src_.binary) {
      text = "wasm binary, " + std::to_string(src_.bytes) + " bytes: can't be shown here";
    } else {
      text = displayUtf8(cleanSource(utf8ToU32(src_.text)));
      if (src_.cut) text += "\n\u2026 cut off at " + kb(kSourceShowMax);
    }
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_)), text.c_str(), -1);
  }

  void sync() {
    std::string t = "Program";
    if (loaded_) {
      const ProgramInfo& p = src_.info;
      t += ": " + (p.name.empty() ? p.id : p.name);
      if (p.release > 0) t += " \u00b7 release " + std::to_string(p.release);
    }
    if (t != title_) {
      title_ = t;
      retitle();
    }
    gtk_widget_set_visible(head_, loaded_);
    if (loaded_) gtk_widget_set_visible(desc_, !src_.info.description.empty());
    gtk_widget_set_visible(releases_, latest_ > 1);
    gtk_widget_set_visible(profile_, !src_.info.owner.empty());
    const char* s = loading_ && loaded_ ? "refreshing\u2026"
                    : loaded_           ? ""
                    : failed_           ? (app().conn == 0 ? "offline" : "couldn't load")
                                        : "loading\u2026";
    gtk_label_set_text(GTK_LABEL(status_), s);
  }

  std::string id_;
  int release_;
  int latest_ = 0;
  std::string title_ = "Program";
  ProgramSource src_;
  GtkWidget *root_, *releases_, *profile_, *wrap_, *status_, *head_, *name_, *meta_, *desc_, *text_;
  bool loaded_ = false, failed_ = false, loading_ = false;
};

}  // namespace

GAPP_PAGE(PageId::Programs, ProgramsPage);
GAPP_PAGE(PageId::Program, ProgramPage);

}  // namespace gapp

#endif  // RC_FEAT_PROGRAMS
