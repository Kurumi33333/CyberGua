#pragma once

#include <Arduino.h>

namespace CyberGua::Config {

static constexpr int SCREEN_WIDTH = 320;
static constexpr int SCREEN_HEIGHT = 170;
static constexpr int SCREEN_ROTATION = 1;

static constexpr uint32_t SERIAL_BAUD = 115200;
static constexpr uint32_t BOOT_SCREEN_MS = 900;
static constexpr uint32_t CASTING_SCREEN_MS = 760;
static constexpr uint32_t LOOP_DELAY_MS = 4;

static constexpr uint32_t BUTTON_DEBOUNCE_MS = 35;
static constexpr uint32_t BUTTON_LONG_PRESS_MS = 650;

static constexpr uint8_t HISTORY_CAPACITY = 10;

}  // namespace CyberGua::Config
