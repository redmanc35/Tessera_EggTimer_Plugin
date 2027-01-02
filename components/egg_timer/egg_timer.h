#pragma once
#include <map>
#include <string>
#include "esphome/components/number/number.h"
#include "esphome/components/smart_display/plugin_api.h"
#include "esphome/components/smart_display/plugin_sound.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"
#include "times.h"
#include "watch.h"

namespace esphome::egg_timer {

enum class Is : uint8_t { NO_TIMER, GONE, REST, STARTING, FAILED, RUNS, PAUSED, DONE };

// The egg timers of the screen, one for each timer helper that a tile has. Home Assistant runs them; this keeps what was chosen
// and what was heard of each.
class EggTimer : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void on_interval(uint32_t now) override;
  void before_update() override { hush(); }
#ifdef USE_SPEAKER
  void loop() override { sounds_.loop(); }
  // Only with the part "Chime" (parts/chime.yaml), which a screen with a speaker can have.
  void set_speaker(speaker::Speaker *s) { sounds_.set_speaker(s); }
  void set_chime_on(switch_::Switch *s) { chime_on_ = s; }
  void set_chime(tessera::Sound s) { chime_ = s; }
#endif
  void on_standby(bool dark) override { dark_ = dark; }
  void set_adjust(number::Number *n) { adjust_ = n; }
  void set_popup(switch_::Switch *s) { popup_ = s; }
  void set_followed(const char *entity) { followed_ = entity; }
  void set_state(text_sensor::TextSensor *s) { state_ = s; }
  void set_transition(text_sensor::TextSensor *s) { transition_ = s; }
  void set_duration(text_sensor::TextSensor *s) { duration_ = s; }
  void set_finishes(text_sensor::TextSensor *s) { finishes_ = s; }

  void read(const std::string &entity, JsonObjectConst data);
  Is is(const std::string &entity) const;
  int seconds() const;                           // for what is chosen now
  int left(const std::string &entity) const;     // while it runs or is paused
  float share(const std::string &entity) const;  // of the time still to go, 0 to 1
  bool ours(const std::string &entity) const;    // not a timer something else started
  uint32_t ends(const std::string &entity) const;
  int chosen(int row) const { return kept_.choice.of[row]; }
  int chosen(const std::string &entity, int row) const;  // for the eggs in the pan, else what is chosen now

  void choose(const std::string &entity, int row, int which);
  void start(const std::string &entity);
  void cancel(const std::string &entity);
  void seen(const std::string &entity);  // Ready, or a failed start, was read
  void dismissed(const std::string &entity);  // the popup went by itself

 private:
  struct Kept {
    Choice choice;
    uint16_t ours = 0;  // the length this plugin started the timer with, 0 when it did not
  };
  struct Timer {
    Kept kept;  // what it was started with
    ESPPreferenceObject saved;
    bool dirty = false, known = false, gone = false, done = false, failed = false;
    enum : uint8_t { IDLE, ACTIVE, HELD } run = IDLE;
    int duration = 0, remaining = 0;
    uint32_t ends = 0, asked_at = 0;
    // A helper that is done has its own default length again, hence done.
    bool ours() const { return done || (kept.ours && duration == kept.ours); }
  };
  const Timer *find(const std::string &entity) const;
  Timer &timer(const std::string &entity);  // made when it is not there yet
  void seen(Timer &t);
  void follow(uint32_t now);
  void on_ready(Timer &t);
  void ring(uint32_t now);
  void hush();
  static bool load(ESPPreferenceObject &from, Kept &to);

  Kept kept_;  // what is chosen now; its `ours` is not used, and stays so that choices saved by 0.2.0 still load
  ESPPreferenceObject saved_;
  std::map<std::string, Timer> timers_;
  number::Number *adjust_{};
  switch_::Switch *popup_{};
  bool dark_ = false;
#ifdef USE_SPEAKER
  tessera::SoundPlayer sounds_;
  tessera::Sound chime_;
  switch_::Switch *chime_on_{};
  int chimes_ = 0;  // still to come
  uint32_t chimed_at_ = 0;
#endif
  const char *followed_ = "";  // the timer that is heard whatever page is showing
  text_sensor::TextSensor *state_{}, *transition_{}, *duration_{}, *finishes_{};
  Watch watch_;
  bool dirty_ = false;
  uint32_t changed_at_ = 0;
};

std::string clock_of(int seconds);  // "6:30"
tessera::Tile *make_tile(EggTimer *plugin);
tessera::Card *make_card(EggTimer *plugin);
tessera::Popup *make_popup(EggTimer *plugin, const std::string &entity);

}  // namespace esphome::egg_timer
