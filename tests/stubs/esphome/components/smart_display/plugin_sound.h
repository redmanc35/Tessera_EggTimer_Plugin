#pragma once
#ifdef USE_SPEAKER
#include <cstddef>
namespace esphome::speaker { struct Speaker {}; }
namespace esphome::tessera {
struct Sound { const unsigned char *data{}; size_t length{0}; };
inline int fake_plays = 0, fake_stops = 0;
struct SoundPlayer {
  void set_speaker(speaker::Speaker *) {}
  void play(const Sound &) { ++fake_plays; }
  void stop() { ++fake_stops; }
  void loop() {}
};
}  // namespace esphome::tessera
#endif
