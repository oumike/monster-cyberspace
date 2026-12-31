// SPDX-License-Identifier: GPL-3.0-or-later
// Settings → Account settings (src/screens/account.cpp): the account's
// switches on cyberspace.online; Save sends only what changed.
#include "app/app_state.h"
#include "feed/feed_source.h"
#include "gapp.h"
#include "people/account_settings.h"
#include "store/locked_people.h"

using namespace rc;

namespace gapp {
namespace {

class AccountPage : public Page {
 public:
  AccountPage(const std::string&, const std::string&) {
    root_ = vbox(6);
    gtk_container_set_border_width(GTK_CONTAINER(root_), 8);
    box_ = vbox(4);
    for (const AccountRow& r : accountRows()) {
      GtkWidget* c = gtk_check_button_new_with_label(r.label);
      g_signal_connect(c, "toggled", G_CALLBACK(+[](GtkWidget*, gpointer p) {
                         static_cast<AccountPage*>(p)->changed();
                       }),
                       this);
      gtk_box_pack_start(GTK_BOX(box_), c, FALSE, FALSE, 0);
      checks_.push_back(c);
    }
    GtkWidget* sc = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(sc), box_);
    gtk_box_pack_start(GTK_BOX(root_), sc, TRUE, TRUE, 0);
    GtkWidget* bar = hbox(6);
    status_ = label("", "dim", false);
    gtk_box_pack_start(GTK_BOX(bar), status_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bar), button("Blocked & muted\u2026", [] { go(PageId::Blocks); }),
                       FALSE, FALSE, 0);
    save_ = button("Save", [this] { save(); });
    gtk_box_pack_end(GTK_BOX(bar), save_, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bar), button("Cancel", [this] {
                       if (canLeave()) back();
                     }),
                     FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bar), button("Reload", [this] {
                       if (!busy_ && canLeave()) load();
                     }),
                     FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), bar, FALSE, FALSE, 0);
    load();
  }

  GtkWidget* widget() override { return root_; }
  std::string title() const override { return "Account settings"; }
  GtkWidget* focusWidget() override { return checks_.front(); }

  bool canLeave() override {
    return busy_ || !loaded_ || accountPatchJson(before_, now_).empty() || confirm("Discard changes?", "Discard");
  }

  void onEvent(const Event& e) override {
    if (e.type == EvtType::AccountLoaded && !loaded_) {
      if (e.ok) {
        now_ = before_ = lockedPeople().with([](PeopleState& s) { return s.account; });
        loaded_ = true;
        syncing_ = true;
        for (size_t i = 0; i < checks_.size(); ++i)
          gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(checks_[i]), accountGet(now_, int(i)));
        syncing_ = false;
      }
      sync(e.ok ? "" : "Couldn't load");
    } else if (e.type == EvtType::AccountSaved && busy_) {
      busy_ = false;
      sync("");
      banner(e.ok ? std::string("Account settings saved") : e.text.empty() ? std::string("Couldn't save") : e.text,
             !e.ok);
      if (!e.ok) return;
      before_ = now_;
      back();
    }
  }

 private:
  void load() {
    loaded_ = false;
    sync("Loading\u2026");
    feedSource().command(Command{CmdType::OpenAccount});
  }

  void sync(const char* status) {
    gtk_widget_set_sensitive(box_, loaded_ && !busy_);
    gtk_widget_set_sensitive(save_, loaded_ && !busy_);
    gtk_label_set_text(GTK_LABEL(status_), status);
  }

  void changed() {
    if (syncing_ || !loaded_) return;
    for (size_t i = 0; i < checks_.size(); ++i)
      if (bool(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(checks_[i]))) != accountGet(now_, int(i)))
        accountToggle(now_, int(i));
  }

  void save() {
    const std::string json = accountPatchJson(before_, now_);
    if (json.empty()) {
      back();
      return;
    }
    if (app().conn == 0) {
      banner("Offline: not sent", true);
      return;
    }
    busy_ = true;
    sync("Saving\u2026");
    feedSource().command(Command{CmdType::SaveAccount, json});
  }

  GtkWidget* root_;
  GtkWidget* box_;
  GtkWidget* status_;
  GtkWidget* save_;
  std::vector<GtkWidget*> checks_;
  AccountSettings before_, now_;
  bool loaded_ = false, busy_ = false, syncing_ = false;
};

}  // namespace

GAPP_PAGE(PageId::Account, AccountPage);

}  // namespace gapp
