#include "buzzer.h"

namespace CyberGua {

void NullBuzzerDriver::begin() {
    Serial.println("[BUZZER] null driver initialized");
}

void NullBuzzerDriver::beep(uint16_t durationMs) {
    (void)durationMs;
}

void NullBuzzerDriver::tone(uint16_t freqHz, uint16_t durationMs) {
    (void)freqHz;
    (void)durationMs;
}

void NullBuzzerDriver::ritualStart() {}

void NullBuzzerDriver::ritualDone() {}

}  // namespace CyberGua
