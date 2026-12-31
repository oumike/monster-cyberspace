// SPDX-License-Identifier: GPL-3.0-or-later
// Log in (src/screens/login_form.cpp and setup.cpp): e-mail and password,
// or a settings backup from ~/monster-cyberspace.
#include "app/app_state.h"
#include "app/messages.h"
#include "chat/chat_source.h"
#include "cs/totp.h"
#include "gapp.h"
#include "signup.h"
#include "store/backup_store.h"

using namespace rc;

namespace gapp {
namespace {

class LoginPage : public Page {
 public:
  LoginPage(const std::string&, const std::string&) {
    root_ = vbox(10);
    gtk_widget_set_halign(root_, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(root_, GTK_ALIGN_CENTER);
    gtk_widget_set_size_request(root_, 280, -1);
    GtkWidget* head = label("Monster for Cyberspace", "mc-heading", false);
    gtk_box_pack_start(GTK_BOX(root_), head, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), label("Log in with your cyberspace.online account.", "dim"), FALSE,
                       FALSE, 0);
    email_ = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(email_), "E-mail");
    gtk_entry_set_text(GTK_ENTRY(email_), app().cfg.email.c_str());
    pass_ = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(pass_), "Password");
    gtk_entry_set_visibility(GTK_ENTRY(pass_), FALSE);
    gtk_entry_set_input_purpose(GTK_ENTRY(pass_), GTK_INPUT_PURPOSE_PASSWORD);
    gtk_box_pack_start(GTK_BOX(root_), email_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_), pass_, FALSE, FALSE, 0);
    // Shown when the account has two-factor authentication (kAuthNeedCode).
    code_ = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(code_), "Authenticator code");
    gtk_entry_set_input_purpose(GTK_ENTRY(code_), GTK_INPUT_PURPOSE_PIN);
    gtk_entry_set_max_length(GTK_ENTRY(code_), 7);
    gtk_widget_set_no_show_all(code_, TRUE);
    gtk_box_pack_start(GTK_BOX(root_), code_, FALSE, FALSE, 0);
    onActivate(email_, [this] { gtk_widget_grab_focus(pass_); });
    onActivate(pass_, [this] { logIn(); });
    onActivate(code_, [this] { logIn(); });
    note_ = label("", "mc-error");
    gtk_box_pack_start(GTK_BOX(root_), note_, FALSE, FALSE, 0);
    GtkWidget* row = flowBar();
    flowAdd(row, button("Log in", [this] { logIn(); }));
    resend_ = button("Resend verification e-mail", [] {
      chatSource().command(Command{CmdType::ResendVerification, "", "", 0});
    });
    flowAdd(row, resend_);
    flowAdd(row, button("Restore backup\u2026", [] { restore(); }));
    gtk_box_pack_start(GTK_BOX(root_), row, FALSE, FALSE, 0);
    // The API can't make accounts: sign up on the website.
    GtkWidget* signup = gtk_link_button_new_with_label(RC_SIGNUP_URL, "No account? Sign up");
    gtk_widget_set_halign(signup, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root_), signup, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root_),
                       label("Backups are read from ~/monster-cyberspace. Your password is never saved.", "dim"),
                       FALSE, FALSE, 0);
    outer_ = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_container_add(GTK_CONTAINER(outer_), root_);
  }

  GtkWidget* widget() override { return outer_; }
  std::string title() const override { return "Log in"; }
  GtkWidget* focusWidget() override { return entryText(email_).empty() ? email_ : pass_; }

  void tick(int64_t) override {
    std::string note = app().authNote;
    if (note.empty() && waiting_) note = "Logging in\u2026";
    if (app().auth == 2) note = "Check your e-mail to verify your account, then log in.";
    if (note != shown_) {
      shown_ = note;
      gtk_label_set_text(GTK_LABEL(note_), note.c_str());
    }
    gtk_widget_set_visible(resend_, app().auth == 2);
  }

  void onEvent(const Event& e) override {
    if (e.type != EvtType::AuthState) return;
    waiting_ = false;
    needCode_ = !e.ok && e.code == kAuthNeedCode;
    gtk_widget_set_visible(code_, needCode_);
    if (needCode_) gtk_widget_grab_focus(code_);
    else gtk_entry_set_text(GTK_ENTRY(pass_), "");  // the login is done with it
  }

 private:
  void logIn() {
    const std::string email = entryText(email_);
    std::string pw = entryText(pass_);
    if (email.empty() || pw.empty()) {
      banner("Enter your e-mail and password", true);
      return;
    }
    Command c{CmdType::Login, email, pw, 0};
    std::fill(pw.begin(), pw.end(), '\0');
    if (needCode_) {
      c.n = packTotp(entryText(code_));
      if (c.n == 0) {
        std::fill(c.b.begin(), c.b.end(), '\0');
        banner("Enter the 6-digit code", true);
        return;
      }
      gtk_entry_set_text(GTK_ENTRY(code_), "");
    }
    app().authNote.clear();
    waiting_ = true;
    chatSource().command(c);
    std::fill(c.b.begin(), c.b.end(), '\0');
    // With 2FA the password waits in its field until the code is asked for.
  }

  static void restore() {
    std::vector<backupstore::FileInfo> files;
    const backupstore::Result r = backupstore::listSd(files);
    if (!r.ok) {
      banner(r.message, true);
      return;
    }
    if (files.empty()) {
      banner("No backups in ~/monster-cyberspace", true);
      return;
    }
    std::vector<std::string> names;
    for (const auto& f : files) names.push_back(f.name);
    const int i = choose("Restore a backup", names);
    if (i < 0) return;
    std::string yaml;
    const backupstore::Result rr = backupstore::readSd(names[i], yaml);
    if (!rr.ok) {
      banner(rr.message, true);
      return;
    }
    if (!confirm("Restore " + names[i] + "? Monster restarts with its settings.", "Restore")) return;
    const backupstore::Result ar = backupstore::applyAndRestart(yaml);
    banner(ar.message, !ar.ok);
  }

  GtkWidget* outer_;
  GtkWidget* root_;
  GtkWidget* email_;
  GtkWidget* pass_;
  GtkWidget* code_;
  bool needCode_ = false;
  GtkWidget* note_;
  GtkWidget* resend_;
  std::string shown_;
  bool waiting_ = false;
};

}  // namespace

GAPP_PAGE(PageId::Login, LoginPage);

}  // namespace gapp
