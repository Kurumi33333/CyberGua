#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "types.h"

namespace CyberGua {

class TimeService {
public:
    void begin();
    DateTime now() const;
    TimeStatus status() const;
    void setManualTime(const DateTime& time);
    void setManualEpoch(uint32_t epoch);
    void setNtpTime(const DateTime& time);

private:
    void saveBaseTime(const DateTime& time);
    DateTime compileDateTime() const;
    DateTime dateTimeFromEpoch(uint32_t epoch) const;
    DateTime addSeconds(DateTime value, uint32_t seconds) const;
    bool isLeapYear(uint16_t year) const;
    uint8_t daysInMonth(uint16_t year, uint8_t month) const;
    bool isValid(const DateTime& time) const;

    Preferences preferences_;
    DateTime baseTime_{};
    uint32_t baseMillis_ = 0;
    TimeStatus status_ = TimeStatus::FallbackCompileTime;
};

const char* timeStatusName(TimeStatus status);

}  // namespace CyberGua
