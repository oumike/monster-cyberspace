// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <lvgl.h>

#include <cstdint>

#include "lvui/views/view_util.h"

namespace lvui {

// A QR code generated ahead of time (a packed grid, rc::qrDark's layout)
// drawn at a whole number of pixels per module, inside a white quiet zone
// (rc::kQrQuiet), black on white whatever the theme so phones can scan it.
// Painted: one object and no pixel buffer, so it costs the same on boards
// without PSRAM. The caller places obj(), side() px square.
class QrImage : public Painter {
 public:
  QrImage() = default;
  QrImage(const QrImage&) = delete;
  QrImage& operator=(const QrImage&) = delete;

  void create(lv_obj_t* parent);
  // The grid (kept by pointer: it must outlive the view) and the module size.
  void set(const uint8_t* bits, int size, int px);

  lv_obj_t* obj() const { return box_; }
  int side() const;

  void paint(lv_obj_t* box, lv_layer_t* layer) override;

 private:
  lv_obj_t* box_ = nullptr;
  const uint8_t* bits_ = nullptr;
  int size_ = 0, px_ = 0;
};

}  // namespace lvui
