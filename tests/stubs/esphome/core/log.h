#pragma once
namespace esphome { inline int fake_logged = 0; }
#define ESP_LOGI(tag, ...) ((void) (tag), ++esphome::fake_logged)
