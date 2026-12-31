#include <algorithm>

#include "app/app_state.h"
#include "app/messages.h"
#include "cs/totp.h"
#include "chat/chat_source.h"
#include "hal/board.h"
#include "lvui/cell_font.h"
#include "lvui/styles.h"
#include "screens/lv_draw.h"
#include "screens/screens.h"
#include "signup.h"
#include "ui/qr_image.h"
#include "ui/wrap.h"
#include "util/utf8.h"
#include "web/web_server.h"

namespace rc {

namespace {

constexpr char kNeverStored[] = "The password is sent once and never stored.";
constexpr char kSignup[] = "No account? Sign up";
constexpr char kCodeLabel[] = "Authenticator code";

// board::bigLoginForm: the form's width in cells, at most and at least (but
// the smallest font always takes what there is).
constexpr int kBigFormCols = 30;
constexpr int kBigFormMinCols = 22;

// The big form's fonts, biggest first (24x48, 16x32, 12x24, 8x16), whatever
// the text size.
const lv_font_t* bigFormFont(int i) {
  switch (i) {
    case 0: return lvui::rungFont(8, true);
    case 1: return lvui::rungFont(8);
    case 2: return lvui::rungFont(6);
    case 3: return lvui::rungFont(4, true);
    case 4: return lvui::rungFont(4);
    default: return lvui::rungFont(2);
  }
}
constexpr int kBigFormFonts = 6;

// The web config page while a browser on this network can reach it, else "".
std::string webConfigUrl() {
#if RC_WEB_OPT_IN
  if (wifiUp() && web::running()) return "http://" + wifiIp() + ":" + std::to_string(web::kPort);
#elif RC_FEAT_WEB_CONFIG
  if (wifiUp()) return "http://" + wifiIp();
#endif
  return {};
}

// The QR code's module size: at least 2 px (smaller doesn't scan off a
// small panel), at most 4.
constexpr int kQrMinPx = 2;
constexpr int kQrMaxPx = 4;

}  // namespace

// "keep": back from Sign up, with the e-mail as it was typed.
void LoginFormScreen::enter(const std::string& arg) {
  if (arg != "keep") flow_.email.setText(utf8ToU32(app().cfg.email));
  flow_.reset();
  focus_ = flow_.email.text().empty() ? 0 : 1;
  busy_ = false;
  note_ = app().auth == 0 ? app().authNote : std::string();  // "Signed out: please log in again"
}

void LoginFormScreen::leave() { flow_.reset(); }

void LoginFormScreen::onKey(const KeyEvent& k) {
  if (busy_) return;
  InputLine& in = field();
  const bool typing = !onSignup();
  switch (k.action) {
    case Action::Char:
      if (!typing) break;
      in.insert(k.ch);
      break;
    case Action::Backspace:
      if (typing) in.backspace();
      break;
    case Action::ClearLine:
      if (typing) in.clear();
      break;
    case Action::Left:
      if (focus_ != 1 && typing) in.left();
      break;
    case Action::Right:
      if (focus_ != 1 && typing) in.right();
      break;
    case Action::Up:
      focus_ = std::max(0, focus_ - 1);
      break;
    case Action::Down:
      focus_ = std::min(kSignupFocus, focus_ + 1);
      break;
    case Action::Focus:
      focus_ = k.target <= kSignupFocus ? k.target : 0;
      if (!onSignup()) field().setCursor(k.index);
      break;
    case Action::Back:
      if (flow_.needCode()) {  // back to email and password
        flow_.back();
        focus_ = 1;
        note_.clear();
        break;
      }
      router::go(router::Id::Setup);
      break;
    case Action::Select:
      if (onSignup()) {
        if (board::canOpenUrl()) board::openUrl(RC_SIGNUP_URL);
        else router::go(router::Id::Signup);
      } else if (focus_ == 0) {
        focus_ = 1;
      } else if (focus_ == 1 && flow_.needCode()) {
        focus_ = kSignupFocus;
      } else if (const char* why = flow_.check()) {
        note_ = why;
      } else {
        // The password stays until the reply: a request for a code sends it again.
        LoginFlow::Sent s = flow_.send();
        Command c{CmdType::Login, std::move(s.email), std::move(s.password)};
        if (!s.code.empty()) c.n = packTotp(s.code);
        busy_ = true;
        note_ = "Signing in\u2026";
        chatSource().command(c);
        std::fill(c.b.begin(), c.b.end(), '\0');
      }
      break;
    default:
      break;
  }
}

void LoginFormScreen::onEvent(const Event& e) {
  if (e.type != EvtType::AuthState) return;
  busy_ = false;
  flow_.reply(e.ok, e.code == kAuthNeedCode);
  if (flow_.needCode()) focus_ = kSignupFocus;
  if (!e.ok) note_ = e.text;
  else if (e.code == 2) note_ = "Verify your email, then come back";
}

void LoginFormScreen::build(lv_obj_t* root) {
  v_.make(root);
  v_->text_.create(root);
  v_->qr_.create(root);
  v_->emailView_.create(root);
  v_->passwordView_.create(root);
  v_->codeView_.create(root);
  v_->signup_.label = lvui::lineLabel(root);
  lvui::addTap(v_->signup_.label, &v_->signup_);
  v_->hint_.create(root);
  v_->status_.create(root);
  sync();
}

void LoginFormScreen::SignupRow::tapped(lv_obj_t*, bool) {
  KeyEvent e;
  e.action = Action::Focus;
  e.target = kSignupFocus;
  lvui::emit(e);
  e.action = Action::Select;
  lvui::emit(e);
}

// The Sign up row at (x, y), w by h, in font: filled in selectBg while it has
// focus (outlined on outlined themes), else plain fg.
void LoginFormScreen::syncSignup(int x, int y, int w, int h, const lv_font_t* font) {
  const Theme& t = lvui::currentTheme();
  lv_obj_t* l = v_->signup_.label;
  if (lv_obj_get_style_text_font(l, LV_PART_MAIN) != font) lv_obj_set_style_text_font(l, font, LV_PART_MAIN);
  lvui::place(l, x, y, w, h);
  lvui::setText(l, std::string(" ") + kSignup);
  const bool on = focus_ == kSignupFocus && !busy_;
  const bool fill = on && !t.outlined;
  lvui::setBgColor(l, fill ? t.selectBg : t.bg);
  lvui::setTextColor(l, fill ? t.selectFg : t.fg);
  const int32_t border = on && t.outlined ? 1 : 0;
  if (lv_obj_get_style_border_width(l, LV_PART_MAIN) != border) {
    lv_obj_set_style_border_width(l, border, LV_PART_MAIN);
    lv_obj_set_style_border_color(l, lvui::color(t.fg), LV_PART_MAIN);
  }
}

void LoginFormScreen::update(int64_t nowMs) {
  if (v_->gate_.due(v_->text_.obj(), nowMs)) sync();
}

void LoginFormScreen::sync() {
  syncStatus(v_->status_, U"log in", -1);
  flow_.email.setDisabled(focus_ != 0 || busy_);
  mask_.setText(std::u32string(flow_.password.text().size(), U'\u2022'));
  mask_.setFieldId(1);
  mask_.setCursor(flow_.password.cursor());
  mask_.setDisabled(focus_ != 1 || busy_);
  flow_.code.setFieldId(kSignupFocus);
  flow_.code.setDisabled(focus_ != kSignupFocus || busy_);
  lvui::setHidden(v_->codeView_.obj(), !flow_.needCode());
  lvui::setHidden(v_->signup_.label, flow_.needCode());
  syncQrCode();
  if (board::bigLoginForm()) {
    syncBig();
  } else {
    syncGrid();
  }
  syncHint(v_->hint_, U"\u2191\u2193 field  \u25CF next/sign in  back: cancel",
           U"tap field  enter: next/sign in");
}

void LoginFormScreen::syncQrCode() {
  const std::string url = webConfigUrl();
  if (url != qrUrl_) {
    qrUrl_ = url;
    if (!qrToBits(url, qrBits_, qrSize_)) qrBits_.clear();
  }
  if (qrBits_.empty()) lvui::setHidden(v_->qr_.obj(), true);
}

void LoginFormScreen::syncGrid() {
  const Theme& t = lvui::currentTheme();
  const lvui::Cell c = v_->text_.cell();
  const int cols = v_->text_.cols(), rows = v_->text_.rows();
  // Short grids (the Cardputer ADV's 11 rows) have no room for a blank row.
  const int gap = rows > 12 ? 1 : 0;
  const int notesAt = (flow_.needCode() ? 10 : 9) + gap;
  // The rows the form takes, from its first: the fields, the notes, and the
  // last row (the hint) left alone.
  const int width = std::max(1, cols - 1);
  const int noteRows = note_.empty() ? 0 : int(wrapText(utf8ToU32(note_), width, width).size()) + 1;
  const int formRows = notesAt - 2 + noteRows + int(wrapText(utf8ToU32(kNeverStored), width, width).size());
  // The QR code above the fields, in the rows the form leaves.
  int o = 0;
  if (!qrBits_.empty() && c.h > 0) {
    const int px = std::min(kQrMaxPx, qrModulePx(qrSize_, cols * c.w, (rows - 3 - formRows) * c.h));
    const bool fits = px >= kQrMinPx;
    lvui::setHidden(v_->qr_.obj(), !fits);
    if (fits) {
      v_->qr_.set(qrBits_.data(), qrSize_, px);
      const int side = v_->qr_.side();
      lvui::place(v_->qr_.obj(), (cols * c.w - side) / 2, 2 * c.h, side, side);
      o = (side + c.h - 1) / c.h;
    }
  }
  v_->text_.begin();
  v_->text_.line(1, o + 2, "Cyberspace email", t.dim);
  placeCells(v_->emailView_.obj(), 0, o + 3, cols, o + 4);
  v_->emailView_.sync(flow_.email);
  v_->text_.line(1, o + 5, "Password", t.dim);
  placeCells(v_->passwordView_.obj(), 0, o + 6, cols, o + 7);
  v_->passwordView_.sync(mask_);
  if (flow_.needCode()) {
    v_->text_.line(1, o + 8, kCodeLabel, t.dim);
    placeCells(v_->codeView_.obj(), 0, o + 9, cols, o + 10);
    v_->codeView_.sync(flow_.code);
  } else {
    syncSignup(0, (o + 8) * c.h, cols * c.w, c.h, lv_obj_get_style_text_font(v_->text_.obj(), LV_PART_MAIN));
  }
  int r = o + notesAt;
  if (!note_.empty()) r = v_->text_.wrapped(1, r, note_, busy_ ? t.fg : t.error) + 1;
  v_->text_.wrapped(1, r, kNeverStored, t.dim);
  v_->text_.end();
}

// board::bigLoginForm: the labels, fields and notes as one block, in the
// biggest font it fits in, centred between the top bar and the hint.
void LoginFormScreen::syncBig() {
  const Theme& t = lvui::currentTheme();
  lv_obj_t* root = lv_obj_get_parent(v_->text_.obj());
  lv_obj_update_layout(root);
  const int w = lv_obj_get_content_width(root), h = lv_obj_get_content_height(root);
  const lvui::Cell small = lvui::cellOf(root);
  const int top = lv_obj_get_y2(v_->status_.obj()) + 1;
  const int bottom = small.h > 0 ? (h / small.h - 1) * small.h : h;

  // Rows above the notes: the fields, and Sign up or the code.
  auto top0 = [this] { return flow_.needCode() ? 9 : 8; };
  const lv_font_t* font = nullptr;
  int cw = 0, ch = 0, cols = 0;
  std::vector<std::u32string> note, stored;
  // The biggest font whose form fits with `reserve` px above it; false when
  // only the smallest font's form is left, fitting or not.
  auto pick = [&](int reserve) {
    for (int i = 0; i < kBigFormFonts; ++i) {
      font = bigFormFont(i);
      cw = lv_font_get_glyph_width(font, ' ', 0);
      ch = lv_font_get_line_height(font);
      if (cw <= 0 || ch <= 0) continue;
      cols = std::min(w / cw - 2, kBigFormCols);
      const bool last = i == kBigFormFonts - 1;
      if (cols < kBigFormMinCols && !last) continue;
      cols = std::max(cols, 1);
      note = note_.empty() ? std::vector<std::u32string>{} : wrapText(utf8ToU32(note_), cols, cols);
      stored = wrapText(utf8ToU32(kNeverStored), cols, cols);
      const int rows = top0() + (note.empty() ? 0 : int(note.size()) + 1) + int(stored.size());
      if (rows * ch + reserve <= bottom - top) return true;
      if (last) return false;
    }
    return false;
  };
  // The QR code at its smallest and a gap of half a row, if the form still fits under it.
  const int qrMin = qrBits_.empty() ? 0 : (qrSize_ + 2 * kQrQuiet) * kQrMinPx;
  bool withQr = qrMin > 0 && pick(qrMin + small.h / 2);
  if (!withQr) pick(0);

  for (lv_obj_t* o : {v_->text_.obj(), v_->emailView_.obj(), v_->passwordView_.obj(), v_->codeView_.obj()})
    if (lv_obj_get_style_text_font(o, LV_PART_MAIN) != font) lv_obj_set_style_text_font(o, font, LV_PART_MAIN);
  const int rows = top0() + (note.empty() ? 0 : int(note.size()) + 1) + int(stored.size());
  int qrH = 0;
  if (withQr) {
    const int gap = ch / 2;
    const int px = std::min(kQrMaxPx, qrModulePx(qrSize_, w, bottom - top - rows * ch - gap));
    v_->qr_.set(qrBits_.data(), qrSize_, std::max(px, kQrMinPx));
    qrH = v_->qr_.side() + gap;
  }
  lvui::setHidden(v_->qr_.obj(), !withQr);
  const int x = std::max(0, (w - cols * cw) / 2);
  const int y0 = top + std::max(0, (bottom - top - qrH - rows * ch) / 2);
  if (withQr) {
    const int side = v_->qr_.side();
    lvui::place(v_->qr_.obj(), (w - side) / 2, y0, side, side);
  }
  const int y = y0 + qrH;
  lvui::place(v_->text_.obj(), x, y, cols * cw, rows * ch);
  lvui::place(v_->emailView_.obj(), x, y + ch, cols * cw, ch);
  lvui::place(v_->passwordView_.obj(), x, y + 4 * ch, cols * cw, ch);
  if (flow_.needCode()) lvui::place(v_->codeView_.obj(), x, y + 7 * ch, cols * cw, ch);
  else syncSignup(x, y + 6 * ch, cols * cw, ch, font);

  v_->text_.begin();
  v_->text_.line(0, 0, "Cyberspace email", t.dim);
  v_->emailView_.sync(flow_.email);
  v_->text_.line(0, 3, "Password", t.dim);
  v_->passwordView_.sync(mask_);
  if (flow_.needCode()) {
    v_->text_.line(0, 6, kCodeLabel, t.dim);
    v_->codeView_.sync(flow_.code);
  }
  int r = top0();
  for (const std::u32string& l : note) v_->text_.line(0, r++, l, busy_ ? t.fg : t.error);
  if (!note.empty()) ++r;
  for (const std::u32string& l : stored) v_->text_.line(0, r++, l, t.dim);
  v_->text_.end();
}

}  // namespace rc
