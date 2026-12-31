// What was chosen, what Home Assistant says of the timer helper, and the two actions.
#include "egg_timer.h"
#include <cstdio>
#include <cstring>

namespace esphome::egg_timer {

static constexpr uint32_t ANSWER_MS = 8000;  // how long a start may take before it is called failed
static constexpr uint32_t READY_S = 600;     // how long Ready stays when nobody taps it away

std::string clock_of(int seconds) {
  char text[16];
  if (seconds >= 3600) snprintf(text, sizeof text, "%d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
  else snprintf(text, sizeof text, "%d:%02d", seconds / 60, seconds % 60);
  return text;
}
static int seconds_in(const char *text) {  // "0:06:00"
  int h = 0, m = 0, s = 0;
  return sscanf(text, "%d:%d:%d", &h, &m, &s) == 3 ? h * 3600 + m * 60 + s : 0;
}

void EggTimer::setup() {
  add_tile("eggs", [this]() { return make_tile(this); });
  add_card("eggs", [this]() { return make_card(this); }, true);
  saved_ = global_preferences->make_preference<Kept>(fnv1_hash("egg_timer.kept.1"));
  Kept kept;
  if (!saved_.load(&kept)) return;
  const uint8_t most[ROWS] = {2, 2, 4, 4};
  for (int i = 0; i < ROWS; ++i)
    if (kept.choice.of[i] >= most[i]) return;
  kept_ = kept;
}

void EggTimer::on_interval(uint32_t now) {
  if (asked_at_ && now - asked_at_ > ANSWER_MS) asked_at_ = 0, failed_ = true;
  if (done_ && tessera::epoch() > ends_ + READY_S) seen();
  // A row of taps is one write of the flash.
  if (dirty_ && now - changed_at_ > 2000) saved_.save(&kept_), dirty_ = false;
}

void EggTimer::read(JsonObjectConst data) {
  const char *state = data["state"] | "";
  if (!*state) return;
  known_ = true;
  gone_ = !strcmp(state, "unavailable") || !strcmp(state, "unknown");
  if (gone_) return;
  const JsonObjectConst a = data["attributes"];
  const auto before = run_;
  const bool was_ours = ours();  // before the helper's length is read again: once idle it is the default one
  run_ = !strcmp(state, "active") ? ACTIVE : !strcmp(state, "paused") ? HELD : IDLE;
  duration_ = seconds_in(a["duration"] | "");
  remaining_ = seconds_in(a["remaining"] | "");
  if (run_ == ACTIVE) {
    ends_ = a["finishes_at"] | 0u;
    done_ = failed_ = false;
    asked_at_ = 0;
  } else if (run_ == IDLE && before == ACTIVE) {
    // Idle after its time was up is Ready; idle before that is a cancel.
    const uint32_t now = tessera::epoch();
    done_ = was_ours && ends_ && now + 3 >= ends_ && now < ends_ + READY_S;
    if (!done_) seen();
  }
}

Is EggTimer::is(const std::string &entity) const {
  if (entity.empty()) return Is::NO_TIMER;
  if (gone_ || !known_) return Is::GONE;
  if (run_ == ACTIVE) return Is::RUNS;
  if (asked_at_) return Is::STARTING;
  if (run_ == HELD) return Is::PAUSED;
  return done_ ? Is::DONE : failed_ ? Is::FAILED : Is::REST;
}

int EggTimer::seconds() const {
  return seconds_of(kept_.choice, adjust_ && adjust_->has_state() ? static_cast<int>(adjust_->state) : 0);
}
int EggTimer::left() const {
  if (run_ == HELD) return remaining_;
  const uint32_t now = tessera::epoch();
  return now && ends_ > now ? static_cast<int>(ends_ - now) : 0;
}
float EggTimer::share() const { return duration_ > 0 ? std::min(1.0f, float(left()) / duration_) : 0; }

void EggTimer::choose(int row, int which) {
  failed_ = false;
  if (kept_.choice.of[row] == which) return;
  kept_.choice.of[row] = which;
  dirty_ = true, changed_at_ = millis();
}

void EggTimer::start(const std::string &entity) {
  if (asked_at_ || run_ != IDLE) return;  // a second tap starts nothing twice
  const int s = seconds();
  char text[16];
  snprintf(text, sizeof text, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
  JsonDocument fields;
  fields["duration"] = text;
  done_ = false;
  if (!tessera::action("timer.start", entity, fields.as<JsonVariantConst>())) return void(failed_ = true);
  failed_ = false;
  asked_at_ = millis() | 1;
  kept_.ours = s;
  dirty_ = true, changed_at_ = millis();
}

void EggTimer::cancel(const std::string &entity) { tessera::action("timer.cancel", entity); }

void EggTimer::seen() {
  done_ = failed_ = false;
  if (kept_.ours) kept_.ours = 0, dirty_ = true, changed_at_ = millis();
}

}  // namespace esphome::egg_timer
