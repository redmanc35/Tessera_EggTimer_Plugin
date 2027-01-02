#pragma once
#include <string>
namespace esphome::text_sensor { struct TextSensor { std::string state; bool has_state() const { return !state.empty(); } }; }
