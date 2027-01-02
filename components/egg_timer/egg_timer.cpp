// What was chosen, what Home Assistant says of the timer helper, and the two actions.
#include "egg_timer.h"
#include <cstdio>
#include <cstring>
#include "esphome/core/log.h"

namespace esphome::egg_timer {

static constexpr uint32_t ANSWER_MS = 8000;  // how long a start may take before it is called failed
static const char *const TAG = "egg_timer";

#ifdef USE_SPEAKER
static constexpr uint32_t CHIME_EVERY_MS = 3000;
static constexpr int CHIMES = 20;  // a minute of them
#endif

std::string clock_of(int seconds) {
  char text[16];
  if (seconds >= 3600) snprintf(text, sizeof text, "%d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
  else snprintf(text, sizeof text, "%d:%02d", seconds / 60, seconds % 60);
  return text;
}

void EggTimer::setup() {
  add_tile("eggs", [this]() { return make_tile(this); });
  add_card("eggs", [this]() { return make_card(this); }, true);
  saved_ = global_preferences->make_preference<Kept>(fnv1_hash("egg_timer.kept.1"));
  load(saved_, kept_);
}

bool EggTimer::load(ESPPreferenceObject &from, Kept &to) {
  Kept kept;
  if (!from.load(&kept)) return false;
  const uint8_t most[ROWS] = {2, 2, 4, 4};
  for (int i = 0; i < ROWS; ++i)
    if (kept.choice.of[i] >= most[i]) return false;
  to = kept;
  return true;
}

const EggTimer::Timer *EggTimer::find(const std::string &entity) const {
  const auto at = timers_.find(entity);
  return at == timers_.end() ? nullptr : &at->second;
}
EggTimer::Timer &EggTimer::timer(const std::string &entity) {
  const auto [at, made] = timers_.try_emplace(entity);
  Timer &t = at->second;
  if (made) {
    t.saved = global_preferences->make_preference<Kept>(fnv1_hash("egg_timer.timer.1." + entity));
    load(t.saved, t.kept);
  }
  return t;
}

// The chosen timer, whatever page is on the glass. The tile reads its own timer as well, and both fill the same Timer.
void EggTimer::follow(uint32_t now) {
  if (!state_ || !transition_ || !duration_ || !finishes_ || !state_->has_state()) return;
  Timer &t = timer(followed_);
  const News news = watch_.feed({state_->state, transition_->state, duration_->state, finishes_->state}, t.kept.ours, now, tessera::epoch());
  if (news == News::NONE) return;
  if (news == News::RUNS) {
    t.known = true, t.gone = t.done = t.failed = false;
    t.run = Timer::ACTIVE, t.asked_at = 0;
    t.duration = seconds_in(duration_->state.c_str()), t.ends = watch_.ends();
  } else {
    if (t.asked_at) return;  // started again in the meantime
    t.run = Timer::IDLE;
    news == News::READY ? on_ready(t) : seen(t);
  }
  tessera::refresh();
}

// These eggs are ready: once for each boil this screen started. What calls people to the screen belongs here.
void EggTimer::on_ready(Timer &t) {
  ESP_LOGI(TAG, "The eggs are ready");
  t.done = true, t.failed = false;
  t.ends = tessera::epoch();
  if (popup_ && popup_->state) tessera::show_popup(this, [this]() { return make_popup(this, followed_); });
#ifdef USE_SPEAKER
  if (chime_on_ && chime_on_->state) chimes_ = CHIMES, chimed_at_ = millis() - CHIME_EVERY_MS;
#endif
}

// The chime, until Ready is tapped away on this screen or a minute is over. At the screen's own volume.
void EggTimer::ring(uint32_t now) {
#ifdef USE_SPEAKER
  if (!chimes_) return;
  if (!chime_on_->state || is(followed_) != Is::DONE) return hush();
  // Signed: chimed_at_ may be a millisecond ahead of now.
  if (int32_t(now - chimed_at_) < int32_t(CHIME_EVERY_MS)) return;
  sounds_.play(chime_);
  chimed_at_ = now, --chimes_;
#endif
}
void EggTimer::hush() {
#ifdef USE_SPEAKER
  chimes_ = 0;
  sounds_.stop();
#endif
}

void EggTimer::on_interval(uint32_t now) {
  follow(now);
  ring(now);
  // A row of taps is one write of the flash.
  const bool save = now - changed_at_ > 2000;
  for (auto &[entity, t] : timers_) {
    // Signed: asked_at may be a millisecond ahead of now.
    if (t.asked_at && int32_t(now - t.asked_at) > int32_t(ANSWER_MS)) {
      seen(t);  // what starts it later is something else
      t.asked_at = 0, t.failed = true;
    }
    if (t.done && tessera::epoch() > t.ends + READY_S) seen(t);
    if (t.dirty && save) t.saved.save(&t.kept), t.dirty = false;
  }
  if (dirty_ && save) saved_.save(&kept_), dirty_ = false;
}

void EggTimer::read(const std::string &entity, JsonObjectConst data) {
  const char *state = data["state"] | "";
  if (!*state) return;
  Timer &t = timer(entity);
  t.gone = !strcmp(state, "unavailable") || !strcmp(state, "unknown");
  const bool first = !t.known;
  if (t.gone) return;
  t.known = true;
  const JsonObjectConst a = data["attributes"];
  const auto before = t.run;
  const bool was_ours = t.ours();  // before the helper's length is read again: once idle it is the default one
  t.run = !strcmp(state, "active") ? Timer::ACTIVE : !strcmp(state, "paused") ? Timer::HELD : Timer::IDLE;
  t.duration = seconds_in(a["duration"] | "");
  t.remaining = seconds_in(a["remaining"] | "");
  if (t.run == Timer::ACTIVE) {
    t.ends = a["finishes_at"] | 0u;
    t.done = t.failed = false;
    t.asked_at = 0;
  } else if (t.run == Timer::IDLE && (first || before != Timer::IDLE)) {
    // Idle after its time was up is Ready; idle before that, or from paused, is a cancel. Idle at the first word of it: it
    // ended while the screen was off.
    const uint32_t now = tessera::epoch();
    t.done = before == Timer::ACTIVE && was_ours && t.ends && now + 3 >= t.ends && now < t.ends + READY_S;
    if (!t.done) seen(t);
  }
}

Is EggTimer::is(const std::string &entity) const {
  if (entity.empty()) return Is::NO_TIMER;
  const Timer *t = find(entity);
  if (!t || t->gone || !t->known) return Is::GONE;
  if (t->run == Timer::ACTIVE) return Is::RUNS;
  if (t->asked_at) return Is::STARTING;
  if (t->run == Timer::HELD) return Is::PAUSED;
  return t->done ? Is::DONE : t->failed ? Is::FAILED : Is::REST;
}

int EggTimer::seconds() const {
  return seconds_of(kept_.choice, adjust_ && adjust_->has_state() ? static_cast<int>(adjust_->state) : 0);
}
int EggTimer::left(const std::string &entity) const {
  const Timer *t = find(entity);
  if (!t) return 0;
  if (t->run == Timer::HELD) return t->remaining;
  const uint32_t now = tessera::epoch();
  return now && t->ends > now ? static_cast<int>(t->ends - now) : 0;
}
float EggTimer::share(const std::string &entity) const {
  const Timer *t = find(entity);
  return t && t->duration > 0 ? std::min(1.0f, float(left(entity)) / t->duration) : 0;
}
bool EggTimer::ours(const std::string &entity) const {
  const Timer *t = find(entity);
  return t && t->ours();
}
uint32_t EggTimer::ends(const std::string &entity) const {
  const Timer *t = find(entity);
  return t ? t->ends : 0;
}
int EggTimer::chosen(const std::string &entity, int row) const {
  const Timer *t = find(entity);
  return t && (t->run != Timer::IDLE || t->done) && t->ours() ? t->kept.choice.of[row] : chosen(row);
}

void EggTimer::choose(const std::string &entity, int row, int which) {
  timer(entity).failed = false;
  if (kept_.choice.of[row] == which) return;
  kept_.choice.of[row] = which;
  dirty_ = true, changed_at_ = millis();
}

void EggTimer::start(const std::string &entity) {
  Timer &t = timer(entity);
  if (t.asked_at || t.run != Timer::IDLE) return;  // a second tap starts nothing twice
  const int s = seconds();
  char text[16];
  snprintf(text, sizeof text, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
  JsonDocument fields;
  fields["duration"] = text;
  t.done = false;
  if (!tessera::action("timer.start", entity, fields.as<JsonVariantConst>())) return void(t.failed = true);
  t.failed = false;
  t.asked_at = millis() | 1;
  t.kept.choice = kept_.choice, t.kept.ours = s;
  t.dirty = true, changed_at_ = millis();
}

void EggTimer::cancel(const std::string &entity) { tessera::action("timer.cancel", entity); }

void EggTimer::seen(const std::string &entity) { seen(timer(entity)); }
// By its close key or a tap beside it: seen. By the screen going dark (on_standby comes first): nobody was there, so the tile
// still says Ready.
void EggTimer::dismissed(const std::string &entity) {
  if (!dark_) seen(entity);
}
void EggTimer::seen(Timer &t) {
  t.done = t.failed = false;
  if (t.kept.ours) t.kept.ours = 0, t.dirty = true, changed_at_ = millis();
}

}  // namespace esphome::egg_timer
