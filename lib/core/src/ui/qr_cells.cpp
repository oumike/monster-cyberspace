#include "ui/qr_cells.h"
#include "ui/qr_image.h"

#include <qrcode.h>

#include <cstdint>
#include <string>
#include <vector>

namespace rc {

namespace {

// Byte-mode capacity at ECC_LOW for versions 1–10. The library doesn't
// check capacity itself, so pick the version here.
bool encode(std::string_view text, QRCode& qr, std::vector<uint8_t>& buf) {
  static const uint16_t kCap[] = {17, 32, 53, 78, 106, 134, 154, 192, 230, 271};
  uint8_t version = 0;
  for (uint8_t v = 1; v <= 10; ++v) {
    if (text.size() <= kCap[v - 1]) {
      version = v;
      break;
    }
  }
  if (version == 0) return false;
  std::string data(text);
  buf.assign(qrcode_getBufferSize(version), 0);
  return qrcode_initText(&qr, buf.data(), version, ECC_LOW, data.c_str()) == 0;
}

}  // namespace

bool qrToBits(std::string_view text, std::vector<uint8_t>& bits, int& size) {
  bits.clear();
  size = 0;
  QRCode qr;
  std::vector<uint8_t> buf;
  if (text.empty() || !encode(text, qr, buf)) return false;
  size = qr.size;
  const int stride = (size + 7) / 8;
  bits.assign(size_t(stride) * size, 0);
  for (int y = 0; y < size; ++y)
    for (int x = 0; x < size; ++x)
      if (qrcode_getModule(&qr, x, y)) bits[y * stride + x / 8] |= uint8_t(0x80 >> (x % 8));
  return true;
}

bool qrToCells(std::string_view text, std::vector<std::u32string>& rows) {
  QRCode qr;
  std::vector<uint8_t> buf;
  if (!encode(text, qr, buf)) return false;

  const int n = qr.size + 2;  // with quiet zone
  auto dark = [&](int x, int y) {
    x -= 1;
    y -= 1;
    if (x < 0 || y < 0 || x >= qr.size || y >= qr.size) return false;
    return qrcode_getModule(&qr, x, y);
  };
  rows.clear();
  for (int y = 0; y < n; y += 2) {
    std::u32string row;
    for (int x = 0; x < n; ++x) {
      bool top = dark(x, y), bottom = y + 1 < n && dark(x, y + 1);
      row += top && bottom ? U'\u2588' : top ? U'\u2580' : bottom ? U'\u2584' : U' ';
    }
    rows.push_back(row);
  }
  return true;
}

}  // namespace rc
