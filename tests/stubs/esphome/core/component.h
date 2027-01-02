#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
namespace esphome {
namespace setup_priority { constexpr float DATA = 600; }
class Component {
 public:
  virtual ~Component() = default;
  virtual void setup() {}
  virtual void loop() {}
  virtual float get_setup_priority() const { return 0; }
};
inline uint32_t fake_ms = 1000;
inline uint32_t millis() { return fake_ms; }
}  // namespace esphome
