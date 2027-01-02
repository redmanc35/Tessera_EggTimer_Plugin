#pragma once
// Whether the eggs are ready, from what Home Assistant says of the timer helper, whatever page is on the glass.
// Nothing here needs ESPHome, so it can be tested on its own (tests/test_watch.cpp).
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace esphome::egg_timer {

constexpr uint32_t READY_S = 600;  // how long Ready stays when nobody taps it away

inline int seconds_in(const char *text) {  // "0:06:00"
  int h = 0, m = 0, s = 0;
  return sscanf(text, "%d:%d:%d", &h, &m, &s) == 3 ? h * 3600 + m * 60 + s : 0;
}

// "2027-01-02T08:05:00+00:00" as seconds since 1970, 0 for anything else.
inline uint32_t moment_of(const char *text) {
  int y, mo, d, h, mi, s, oh = 0, om = 0;
  if (sscanf(text, "%4d-%2d-%2d%*1c%2d:%2d:%2d", &y, &mo, &d, &h, &mi, &s) != 6) return 0;
  const char *zone = strlen(text) > 19 ? strpbrk(text + 19, "+-") : nullptr;
  if (zone) sscanf(zone + 1, "%2d:%2d", &oh, &om);
  // Days since 1970 of a civil date (Howard Hinnant's days_from_civil).
  y -= mo <= 2;
  const int era = y / 400, yoe = y - era * 400, doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int64_t days = int64_t(era) * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
  const int64_t at = days * 86400 + h * 3600 + mi * 60 + s - (zone && *zone == '-' ? -1 : 1) * (oh * 3600 + om * 60);
  return at > 0 ? static_cast<uint32_t>(at) : 0;
}

struct Heard {
  std::string state, transition, duration, finishes;  // the state, last_transition, duration and finishes_at
  bool operator==(const Heard &o) const {
    return state == o.state && transition == o.transition && duration == o.duration && finishes == o.finishes;
  }
};

enum class News : uint8_t { NONE, RUNS, READY, STOPPED };

class Watch {
 public:
  // Often, with what was heard last; `ours` is the length this screen started the timer with, 0 when it did not.
  News feed(const Heard &h, int ours, uint32_t now_ms, uint32_t epoch) {
    // The state and its attributes come one by one, in any order, so a word counts once all have been still for a moment.
    if (!(h == last_)) {
      last_ = h, since_ = now_ms, told_ = false;
      return News::NONE;
    }
    if (told_ || now_ms - since_ < STILL_MS) return News::NONE;
    told_ = true;
    if (h.state == "active") {
      ran_ = true;
      ours_ = ours && seconds_in(h.duration.c_str()) == ours;
      ends_ = moment_of(h.finishes.c_str());
      return News::RUNS;
    }
    // Idle the first time it is heard is old news. Idle without the word why: that word is still to come.
    const bool finished = h.transition == "finished";
    if (h.state != "idle" || !ran_ || (!finished && h.transition != "cancelled")) return News::NONE;
    ran_ = false;
    const bool late = epoch && ends_ && epoch >= ends_ + READY_S;
    return finished && ours_ && ours && !late ? News::READY : News::STOPPED;
  }
  uint32_t ends() const { return ends_; }

 private:
  static constexpr uint32_t STILL_MS = 1000;
  Heard last_;
  uint32_t since_ = 0, ends_ = 0;
  bool told_ = false, ran_ = false, ours_ = false;
};

}  // namespace esphome::egg_timer
