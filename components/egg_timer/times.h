#pragma once
// How long an egg takes, in seconds. These are the numbers to change for good; the setting "Egg time adjustment" moves them all.
// Nothing here needs ESPHome, so it can be tested on its own.
#include <algorithm>
#include <cstdint>

namespace esphome::egg_timer {

enum Row : uint8_t { WATER, KEPT, SIZE, YOLK, ROWS };
struct Choice {
  uint8_t of[ROWS] = {0, 0, 2, 1};  // boiling water, room temperature, large, jammy
};

// A large egg (UK/EU, 63 to 73 g): soft, jammy, firm, hard.
constexpr int TIMES[2][2][4] = {
    // from the moment the eggs go into boiling water
    {{300, 360, 450, 540},    // kept at room temperature
     {360, 420, 510, 600}},   // from the fridge
    // started in cold water: from the moment it boils
    {{180, 240, 300, 420},
     {210, 270, 330, 450}},
};
constexpr int SIZES[4] = {-60, -30, 0, 30};  // S under 53 g, M 53 to 63, L 63 to 73, XL (very large) 73 and up

inline int seconds_of(const Choice &c, int adjust) {
  const int s = TIMES[c.of[WATER]][c.of[KEPT]][c.of[YOLK]] + SIZES[c.of[SIZE]] + adjust;
  // In tens, as the timer announcement says a length only in tens of seconds.
  return std::max(60, (s + 5) / 10 * 10);
}

}  // namespace esphome::egg_timer
