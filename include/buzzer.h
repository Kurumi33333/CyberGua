#pragma once

#include <Arduino.h>

namespace CyberGua {

class NullBuzzerDriver {
public:
    void begin();
    void beep(uint16_t durationMs);
    void tone(uint16_t freqHz, uint16_t durationMs);
    void ritualStart();
    void ritualDone();
};

}  // namespace CyberGua
