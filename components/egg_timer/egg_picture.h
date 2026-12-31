#pragma once
// A boiled egg cut in half: as large as the size chosen, its yolk as the yolk chosen. Painted again only when that changes.
#include "pen.h"

namespace esphome::egg_timer {

class EggPicture : public Drawing {
 public:
  static int width_for(int height) { return height * 78 / 100; }
  void lay(int x, int y, int h) { h_ = h, w_ = width_for(h), place(x, y, w_, h_); }
  void set(int size, int yolk) {
    if (size == size_ && yolk == yolk_) return;
    if (size != size_) {
      static constexpr int SCALE[4] = {80, 87, 94, 100};
      const int h = h_ * SCALE[size] / 100, w = width_for(h), rim = std::max(2, h / 40);
      egg_w_ = w, egg_h_ = h, rim_ = rim;
      // Both away first, so the old size does not take the room of the new one.
      shell_.drop(), white_.drop();
      shape(shell_, w, h);
      shape(white_, w - 2 * rim, h - 2 * rim);
      // Without PSRAM there may be no room for both: then the plain form, in one colour each.
      const bool plain = !shell_.made() || !white_.made();
      if (plain) shell_.drop(), white_.drop();
      shape(plain_shell_, plain ? w : 0, plain ? h : 0);
      shape(plain_white_, plain ? w - 2 * rim : 0, plain ? h - 2 * rim : 0);
    }
    size_ = size, yolk_ = yolk;
    again();
  }

 protected:
  void paint(const Pen &pen) override {
    if (!egg_h_) return;
    // On the foot of its room, so a small egg stands where a large one does.
    const int w = egg_w_, h = egg_h_, x = (w_ - w) / 2, y = h_ - h;
    const lv_color_t orange = ui::pigment(Hue::ORANGE), yellow = ui::pigment(Hue::YELLOW), light = lv_color_white();
    const lv_color_t shell = lv_color_mix(lv_color_darken(orange, 60), light, 150);
    if (shell_.made()) {
      shell_.draw(pen, x, y, shell, lv_color_darken(shell, 40));
      white_.draw(pen, x + rim_, y + rim_, light, lv_color_mix(yellow, light, 22));
    } else {
      plain_shell_.draw(pen, x, y, shell);
      plain_white_.draw(pen, x + rim_, y + rim_, light);
    }
    // Soft: deep orange and shining. Hard: pale, with no wet middle.
    const lv_color_t edge = yolk_ == 0 ? orange : yolk_ == 1 ? lv_color_mix(orange, yellow, 150) : yolk_ == 2 ? lv_color_mix(orange, yellow, 50) : lv_color_mix(yellow, light, 190);
    const lv_color_t middle = yolk_ == 0 ? lv_color_mix(yellow, orange, 90) : yolk_ == 1 ? lv_color_mix(yellow, orange, 170) : lv_color_mix(yellow, light, yolk_ == 2 ? 200 : 135);
    static constexpr int WET[4] = {88, 66, 78, 86};
    const int yolk = w * 58 / 100;
    const float cx = x + w / 2.0f, cy = y + h * 0.61f;
    pen.disc(cx, cy, yolk, edge);
    pen.disc(cx, cy, yolk * WET[yolk_] / 100, middle);
    if (yolk_ < 2) pen.disc(cx - yolk * 0.2f, cy - yolk * 0.22f, std::max(3, yolk * (yolk_ ? 12 : 17) / 100), light, LV_OPA_80);
  }

 private:
  template <class Picture> static void shape(Picture &m, int w, int h) {
    const float a = w / 2.0f, b = h / 2.0f;
    m.fill(w, h, [=](float px, float py) {
      const float x = (px - a) / a, y = (py - b) / b;
      return (1 - std::sqrt(x * x * (1 - 0.3f * y) / 0.985f + y * y)) * a + 0.5f;  // narrower to the top
    });
  }
  Mask shell_, white_;
  Strips plain_shell_, plain_white_;
  int w_ = 0, h_ = 0, egg_w_ = 0, egg_h_ = 0, rim_ = 0, size_ = -1, yolk_ = -1;
};

}  // namespace esphome::egg_timer
