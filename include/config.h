#pragma once

#include <Arduino.h>

namespace CyberGua::Config {

static constexpr int SCREEN_WIDTH = 320;
static constexpr int SCREEN_HEIGHT = 170;
static constexpr int SCREEN_ROTATION = 1;

static constexpr uint32_t SERIAL_BAUD = 115200;
static constexpr uint8_t SERIAL_COMMAND_BUFFER_SIZE = 128;
static constexpr uint32_t LOOP_DELAY_MS = 4;

static constexpr uint32_t BUTTON_DEBOUNCE_MS = 35;
static constexpr uint32_t BUTTON_LONG_PRESS_MS = 650;

static constexpr uint8_t HISTORY_CAPACITY = 10;

namespace Time {

static constexpr uint16_t MIN_YEAR = 1970;
static constexpr uint16_t MAX_YEAR = 2099;
static constexpr uint8_t MONTHS_PER_YEAR = 12;
static constexpr uint8_t MAX_DAY = 31;
static constexpr uint8_t HOURS_PER_DAY = 24;
static constexpr uint8_t MINUTES_PER_HOUR = 60;
static constexpr uint8_t SECONDS_PER_MINUTE = 60;
static constexpr uint16_t EPOCH_YEAR = 1970;
static constexpr uint16_t SECONDS_PER_HOUR = MINUTES_PER_HOUR * SECONDS_PER_MINUTE;
static constexpr uint32_t SECONDS_PER_DAY = HOURS_PER_DAY * SECONDS_PER_HOUR;

}  // namespace Time

namespace Network {

static constexpr uint8_t WIFI_SSID_MAX_LENGTH = 32;
static constexpr uint8_t WIFI_PASSWORD_MAX_LENGTH = 64;
static constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 8000;
static constexpr uint32_t WIFI_CONNECT_POLL_MS = 250;
static constexpr uint32_t NTP_SYNC_TIMEOUT_MS = 5000;
static constexpr int8_t TIMEZONE_OFFSET_HOURS_DEFAULT = 8;
static constexpr int8_t TIMEZONE_OFFSET_HOURS_MIN = -12;
static constexpr int8_t TIMEZONE_OFFSET_HOURS_MAX = 14;
static constexpr int32_t SECONDS_PER_TIMEZONE_HOUR = 3600;
static constexpr bool AUTO_NTP_ON_BOOT = false;
static constexpr const char* NTP_SERVER_1 = "pool.ntp.org";
static constexpr const char* NTP_SERVER_2 = "time.nist.gov";
static constexpr const char* NTP_SERVER_3 = "ntp.aliyun.com";

}  // namespace Network

namespace Gua {

static constexpr uint8_t YAOS_PER_HEXAGRAM = 6;
static constexpr uint8_t DIGITAL_ROLLS_PER_YAO = 3;
static constexpr uint8_t DIGITAL_TOTAL_ROLLS = YAOS_PER_HEXAGRAM * DIGITAL_ROLLS_PER_YAO;
static constexpr uint8_t DIGITAL_ROLL_MIN = 2;
static constexpr uint8_t DIGITAL_ROLL_MAX_EXCLUSIVE = 4;

}  // namespace Gua

}  // namespace CyberGua::Config
