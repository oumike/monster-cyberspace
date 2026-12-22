// SPDX-License-Identifier: GPL-3.0-or-later
#include "lvui/views/qr_image.h"

#include "ui/qr_image.h"

namespace lvui {

void QrImage::create(lv_obj_t* parent) {
  box_ = paintedBox(parent, this);
  bits_ = nullptr;
  size_ = px_ = 0;
}

void QrImage::set(const uint8_t* bits, int size, int px) {
  if (bits == bits_ && size == size_ && px == px_) return;
  bits_ = bits;
  size_ = size;
  px_ = px;
  lv_obj_invalidate(box_);
}

int QrImage::side() const { return (size_ + 2 * rc::kQrQuiet) * px_; }

void QrImage::paint(lv_obj_t* box, lv_layer_t* layer) {
  if (!bits_ || px_ <= 0) return;
  lv_area_t a;
  lv_obj_get_coords(box, &a);
  paintRect(layer, a, lv_color_white(), LV_OPA_COVER, lv_color_black(), 0);
  const int32_t x0 = a.x1 + rc::kQrQuiet * px_, y0 = a.y1 + rc::kQrQuiet * px_;
  // One rectangle per run of dark modules in a row.
  for (int y = 0; y < size_; ++y) {
    const int32_t top = y0 + y * px_;
    if (top > layer->_clip_area.y2 || top + px_ - 1 < layer->_clip_area.y1) continue;
    for (int x = 0; x < size_;) {
      if (!rc::qrDark(bits_, size_, x, y)) {
        ++x;
        continue;
      }
      int end = x;
      while (end < size_ && rc::qrDark(bits_, size_, end, y)) ++end;
      const lv_area_t r{x0 + x * px_, top, x0 + end * px_ - 1, top + px_ - 1};
      paintRect(layer, r, lv_color_black(), LV_OPA_COVER, lv_color_black(), 0);
      x = end;
    }
  }
}

}  // namespace lvui
