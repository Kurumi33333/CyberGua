#pragma once

#include <Arduino.h>

#include "types.h"

namespace CyberGua {

struct LocationConfig {
    float longitude = 120.0F;
    float latitude = 30.0F;
    int timezoneOffsetMinutes = 480;
};

class GanzhiClock {
public:
    GanzhiDateTime calculate(const DateTime& time) const;
    DateTime applyTrueSolarTime(const DateTime& localTime, const LocationConfig& location) const;
    uint8_t calculateMonthBySolarTerm(const DateTime& time) const;
};

const char* heavenlyStemName(uint8_t stemIndex);
const char* earthlyBranchName(uint8_t branchIndex);
void formatGanzhiPair(const GanzhiPair& pair, char* buffer, size_t bufferSize);
void formatGanzhiDateTime(const GanzhiDateTime& ganzhi, char* buffer, size_t bufferSize);

}  // namespace CyberGua
