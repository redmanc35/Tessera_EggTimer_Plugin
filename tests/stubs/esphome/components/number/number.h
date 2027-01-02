#pragma once
namespace esphome::number { struct Number { float state = 0; bool has_state() const { return true; } }; }
