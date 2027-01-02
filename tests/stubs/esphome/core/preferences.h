#pragma once
// The flash of a screen, as a map that outlives the plugin: a second EggTimer is the screen after a restart.
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
namespace esphome {
inline std::map<uint32_t, std::string> fake_flash;
inline uint32_t fnv1_hash(const std::string &s) {
  uint32_t h = 2166136261u;
  for (char c : s) h = (h * 16777619u) ^ uint8_t(c);
  return h;
}
struct ESPPreferenceObject {
  uint32_t key = 0;
  template<class T> bool save(const T *v) { fake_flash[key] = std::string(reinterpret_cast<const char *>(v), sizeof(T)); return true; }
  template<class T> bool load(T *v) {
    const auto at = fake_flash.find(key);
    if (at == fake_flash.end()) return false;
    memcpy(v, at->second.data(), sizeof(T));
    return true;
  }
};
struct Preferences { template<class T> ESPPreferenceObject make_preference(uint32_t key) { return {key}; } };
inline Preferences fake_preferences;
inline Preferences *global_preferences = &fake_preferences;
}  // namespace esphome
