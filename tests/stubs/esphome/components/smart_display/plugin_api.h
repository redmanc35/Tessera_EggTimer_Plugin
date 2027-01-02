#pragma once
// Just enough of Tessera's plugin API to run egg_timer.cpp on a computer.
#include <ArduinoJson.h>
#include <functional>
#include <string>
namespace esphome::tessera {
struct Tile {};
struct Card {};
struct Popup {};
class Plugin {
 public:
  virtual ~Plugin() = default;
  virtual void on_interval(uint32_t) {}
  virtual void on_standby(bool) {}
  virtual void before_update() {}
  void add_tile(const char *, std::function<Tile *()>) {}
  void add_card(const char *, std::function<Card *()>, bool) {}
};
inline uint32_t fake_epoch = 0;
inline std::string fake_action;
inline uint32_t epoch() { return fake_epoch; }
inline void refresh() {}
inline int fake_popups = 0;
inline bool show_popup(const Plugin *, std::function<Popup *()>) { ++fake_popups; return true; }
inline bool action(const char *name, const std::string &, JsonVariantConst = {}) { fake_action = name; return true; }
}  // namespace esphome::tessera
