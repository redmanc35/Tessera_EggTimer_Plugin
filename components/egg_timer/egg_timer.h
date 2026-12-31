#pragma once
#include <string>
#include "esphome/components/number/number.h"
#include "esphome/components/smart_display/plugin_api.h"
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"
#include "times.h"

namespace esphome::egg_timer {

enum class Is : uint8_t { NO_TIMER, GONE, REST, STARTING, FAILED, RUNS, PAUSED, DONE };

// The one egg timer of the screen. Home Assistant runs it (a timer helper); this keeps what was chosen and what was heard.
class EggTimer : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void on_interval(uint32_t now) override;
  void set_adjust(number::Number *n) { adjust_ = n; }

  void read(JsonObjectConst data);
  Is is(const std::string &entity) const;
  int seconds() const;     // for what is chosen now
  int left() const;        // while it runs or is paused
  float share() const;     // of the time still to go, 0 to 1
  // Not a timer something else started. A helper that is done has its own default length again, hence done_.
  bool ours() const { return done_ || (kept_.ours && duration_ == kept_.ours); }
  uint32_t ends() const { return ends_; }
  int chosen(int row) const { return kept_.choice.of[row]; }

  void choose(int row, int which);
  void start(const std::string &entity);
  void cancel(const std::string &entity);
  void seen();  // Ready, or a failed start, was read

 private:
  struct Kept {
    Choice choice;
    uint16_t ours = 0;  // the length this plugin started the timer with, 0 when it did not
  } kept_;
  ESPPreferenceObject saved_;
  number::Number *adjust_{};
  bool dirty_ = false, known_ = false, gone_ = false, done_ = false, failed_ = false;
  enum : uint8_t { IDLE, ACTIVE, HELD } run_ = IDLE;
  int duration_ = 0, remaining_ = 0;
  uint32_t ends_ = 0, asked_at_ = 0, changed_at_ = 0;
};

std::string clock_of(int seconds);  // "6:30"
tessera::Tile *make_tile(EggTimer *plugin);
tessera::Card *make_card(EggTimer *plugin);

}  // namespace esphome::egg_timer
