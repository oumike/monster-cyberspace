// SPDX-License-Identifier: GPL-3.0-or-later
// Edit profile, your own (src/screens/profile_edit.cpp): display name, bio,
// website and its name, and location; Save sends only what changed.
#include "app/app_state.h"
#include "feed/feed_source.h"
#include "gapp.h"
#include "people/profile_edit.h"
#include "store/locked_people.h"
#include "ui/nick_color.h"

using namespace rc;

namespace gapp {
namespace {

class ProfileEditPage : public Page {
 public:
  ProfileEditPage(const std::string&, const std::string&) {
    root_ = vbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(root_), 8);
    grid_ = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid_), 6);
    gtk_grid_set_column_spacing(GTK_GRID(grid_), 8);
    name_ = entryRow(0, "Name", 64);
    bio_ = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(bio_), GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_accepts_tab(GTK_TEXT_VIEW(bio_), FALSE);
    GtkWidget* bioScroll = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(bioScroll), GTK_POLICY_EXTERNAL, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(bioScroll), GTK_SHADOW_IN);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(bioScroll), 120);
    gtk_container_add(GTK_CONTAINER(bioScroll), bio_);
    gtk_widget_set_hexpand(bioScroll, TRUE);
    gtk_widget_set_vexpand(bioScroll, TRUE);
    GtkWidget* bioLbl = label("Bio", nullptr, false);
    gtk_widget_set_halign(bioLbl, GTK_ALIGN_END);
    gtk_widget_set_valign(bioLbl, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid_), bioLbl, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid_), bioScroll, 1, 1, 1, 1);
    site_ = entryRow(2, "Website", 2048);
    siteName_ = entryRow(3, "Site name", 64);
    location_ = entryRow(4, "Location", 64);
    gtk_entry_set_placeholder_text(GTK_ENTRY(site_), "https://\u2026");
    gtk_box_pack_start(GTK_BOX(root_), grid_, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(root_), label("Empty a field to clear it.", "dim", true), FALSE, FALSE, 0);
    GtkWidget* bar = hbox(6);
    status_ = label("", "dim", false);
    gtk_box_pack_start(GTK_BOX(bar), status_, FALSE, FALSE, 0);
    cancel_ = button("Cancel", [this] { cancel(); });
    save_ = button("Save", [this] { save(); });
    gtk_box_pack_end(GTK_BOX(bar), save_, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bar), cancel_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), bar, FALSE, FALSE, 0);
    for (GtkWidget* e : {name_, site_, siteName_}) onActivate(e, [this] { nextField(); });
    onActivate(location_, [this] { save(); });
    load();
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return "Edit profile"; }
  GtkWidget* focusWidget() override { return name_; }

  bool canLeave() override {
    return busy_ || profilePatchJson(before_, current()).empty() ||
           confirm("Discard changes?", "Discard");
  }

  void onEvent(const Event& e) override {
    if (e.type != EvtType::ProfileSaved || !busy_) return;
    setBusy(false);
    if (e.ok) {
      banner("Profile saved", false);
      back();
    } else {
      banner(e.text.empty() ? std::string("Couldn't save") : e.text, true);
    }
  }

 private:
  GtkWidget* entryRow(int row, const char* text, int maxChars) {
    GtkWidget* l = label(text, nullptr, false);
    gtk_widget_set_halign(l, GTK_ALIGN_END);
    GtkWidget* e = gtk_entry_new();
    gtk_entry_set_max_length(GTK_ENTRY(e), maxChars);
    gtk_widget_set_hexpand(e, TRUE);
    gtk_grid_attach(GTK_GRID(grid_), l, 0, row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid_), e, 1, row, 1, 1);
    return e;
  }

  void load() {
    Profile p;
    lockedPeople().with([&](PeopleState& s) {
      if (s.loaded && sameUsername(s.profile.username, app().user)) p = s.profile;
    });
    before_ = profileFields(p);
    gtk_entry_set_text(GTK_ENTRY(name_), before_.displayName.c_str());
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(bio_)), before_.bio.c_str(), -1);
    gtk_entry_set_text(GTK_ENTRY(site_), before_.websiteUrl.c_str());
    gtk_entry_set_text(GTK_ENTRY(siteName_), before_.websiteName.c_str());
    gtk_entry_set_text(GTK_ENTRY(location_), before_.locationName.c_str());
  }

  std::string bioText() const {
    GtkTextBuffer* b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(bio_));
    GtkTextIter s, e;
    gtk_text_buffer_get_bounds(b, &s, &e);
    gchar* t = gtk_text_buffer_get_text(b, &s, &e, FALSE);
    std::string out = t ? t : "";
    g_free(t);
    return out;
  }

  ProfileFields current() const {
    return ProfileFields{entryText(name_), bioText(), entryText(site_), entryText(siteName_),
                         entryText(location_)};
  }

  void nextField() {
    GtkWidget* order[] = {name_, bio_, site_, siteName_, location_};
    for (int i = 0; i < 4; ++i)
      if (gtk_widget_has_focus(order[i])) {
        gtk_widget_grab_focus(order[i + 1]);
        return;
      }
  }

  void setBusy(bool on) {
    busy_ = on;
    gtk_widget_set_sensitive(grid_, !on);
    gtk_widget_set_sensitive(save_, !on);
    gtk_label_set_text(GTK_LABEL(status_), on ? "Saving\u2026" : "");
  }

  void save() {
    if (busy_) return;
    const ProfileFields after = current();
    if (const char* err = profileFieldError(after)) {
      banner(err, true);
      return;
    }
    std::string json = profilePatchJson(before_, after);
    if (json.empty()) {
      back();
      return;
    }
    if (app().conn == 0) {
      banner("Offline: not sent", true);
      return;
    }
    setBusy(true);
    Command c{CmdType::SaveProfile};
    c.a = std::move(json);
    c.b = app().user;
    feedSource().command(c);
  }

  void cancel() {
    if (canLeave()) back();
  }

  GtkWidget* root_;
  GtkWidget* grid_;
  GtkWidget* name_;
  GtkWidget* bio_;
  GtkWidget* site_;
  GtkWidget* siteName_;
  GtkWidget* location_;
  GtkWidget* status_;
  GtkWidget* cancel_;
  GtkWidget* save_;
  ProfileFields before_;
  bool busy_ = false;
};

}  // namespace

GAPP_PAGE(PageId::ProfileEdit, ProfileEditPage);

}  // namespace gapp
