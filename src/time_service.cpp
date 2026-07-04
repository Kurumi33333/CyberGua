#include "time_service.h"

#include <cstdlib>
#include <cstring>

#include "config.h"

namespace CyberGua {

namespace {

static constexpr const char* TIME_NAMESPACE = "cybergua_time";
static constexpr const char* KEY_YEAR = "year";
static constexpr const char* KEY_MONTH = "month";
static constexpr const char* KEY_DAY = "day";
static constexpr const char* KEY_HOUR = "hour";
static constexpr const char* KEY_MINUTE = "minute";
static constexpr const char* KEY_SECOND = "second";

uint8_t parseCompileMonth(const char* mon) {
    static const char* months[] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    for (uint8_t i = 0; i < Config::Time::MONTHS_PER_YEAR; ++i) {
        if (std::strncmp(mon, months[i], 3) == 0) {
            return static_cast<uint8_t>(i + 1);
        }
    }
    return 1;
}

}  // namespace

void TimeService::begin() {
    preferences_.begin(TIME_NAMESPACE, false);

    DateTime stored{};
    stored.year = preferences_.getUShort(KEY_YEAR, 0);
    stored.month = preferences_.getUChar(KEY_MONTH, 0);
    stored.day = preferences_.getUChar(KEY_DAY, 0);
    stored.hour = preferences_.getUChar(KEY_HOUR, 0);
    stored.minute = preferences_.getUChar(KEY_MINUTE, 0);
    stored.second = preferences_.getUChar(KEY_SECOND, 0);

    if (isValid(stored)) {
        baseTime_ = stored;
        status_ = TimeStatus::ValidNvsBase;
    } else {
        baseTime_ = compileDateTime();
        status_ = TimeStatus::Invalid;
    }
    baseMillis_ = millis();

    Serial.print("[TIME] source=");
    Serial.println(timeStatusName(status_));
}

DateTime TimeService::now() const {
    return addSeconds(baseTime_, (millis() - baseMillis_) / 1000);
}

TimeStatus TimeService::status() const {
    return status_;
}

void TimeService::setManualTime(const DateTime& time) {
    if (!isValid(time)) {
        Serial.println("[TIME] rejected invalid manual time");
        return;
    }

    baseTime_ = time;
    baseMillis_ = millis();
    status_ = TimeStatus::ValidManual;

    saveBaseTime(time);

    Serial.println("[TIME] manual time saved");
}

void TimeService::setManualEpoch(uint32_t epoch) {
    setManualTime(dateTimeFromEpoch(epoch));
}

void TimeService::setNtpTime(const DateTime& time) {
    if (!isValid(time)) {
        Serial.println("[TIME] rejected invalid NTP time");
        return;
    }

    baseTime_ = time;
    baseMillis_ = millis();
    status_ = TimeStatus::ValidNtp;

    saveBaseTime(time);

    Serial.println("[TIME] NTP time saved");
}

void TimeService::saveBaseTime(const DateTime& time) {
    preferences_.putUShort(KEY_YEAR, time.year);
    preferences_.putUChar(KEY_MONTH, time.month);
    preferences_.putUChar(KEY_DAY, time.day);
    preferences_.putUChar(KEY_HOUR, time.hour);
    preferences_.putUChar(KEY_MINUTE, time.minute);
    preferences_.putUChar(KEY_SECOND, time.second);
}

DateTime TimeService::compileDateTime() const {
    const char* date = __DATE__;
    const char* time = __TIME__;

    DateTime value{};
    value.month = parseCompileMonth(date);
    value.day = static_cast<uint8_t>(std::atoi(date + 4));
    value.year = static_cast<uint16_t>(std::atoi(date + 7));
    value.hour = static_cast<uint8_t>(std::atoi(time));
    value.minute = static_cast<uint8_t>(std::atoi(time + 3));
    value.second = static_cast<uint8_t>(std::atoi(time + 6));
    return value;
}

DateTime TimeService::dateTimeFromEpoch(uint32_t epoch) const {
    uint32_t days = epoch / Config::Time::SECONDS_PER_DAY;
    uint32_t secondsOfDay = epoch % Config::Time::SECONDS_PER_DAY;

    DateTime value{};
    value.year = Config::Time::EPOCH_YEAR;
    while (true) {
        const uint16_t daysInYear = isLeapYear(value.year) ? 366 : 365;
        if (days < daysInYear) {
            break;
        }
        days -= daysInYear;
        ++value.year;
    }

    value.month = 1;
    while (true) {
        const uint8_t monthDays = daysInMonth(value.year, value.month);
        if (days < monthDays) {
            break;
        }
        days -= monthDays;
        ++value.month;
    }

    value.day = static_cast<uint8_t>(days + 1);
    value.hour = static_cast<uint8_t>(secondsOfDay / Config::Time::SECONDS_PER_HOUR);
    secondsOfDay %= Config::Time::SECONDS_PER_HOUR;
    value.minute = static_cast<uint8_t>(secondsOfDay / Config::Time::SECONDS_PER_MINUTE);
    value.second = static_cast<uint8_t>(secondsOfDay % Config::Time::SECONDS_PER_MINUTE);
    return value;
}

DateTime TimeService::addSeconds(DateTime value, uint32_t seconds) const {
    value.second = static_cast<uint8_t>(value.second + seconds % Config::Time::SECONDS_PER_MINUTE);
    seconds /= Config::Time::SECONDS_PER_MINUTE;
    if (value.second >= Config::Time::SECONDS_PER_MINUTE) {
        value.second -= Config::Time::SECONDS_PER_MINUTE;
        ++seconds;
    }

    value.minute = static_cast<uint8_t>(value.minute + seconds % Config::Time::MINUTES_PER_HOUR);
    seconds /= Config::Time::MINUTES_PER_HOUR;
    if (value.minute >= Config::Time::MINUTES_PER_HOUR) {
        value.minute -= Config::Time::MINUTES_PER_HOUR;
        ++seconds;
    }

    value.hour = static_cast<uint8_t>(value.hour + seconds % Config::Time::HOURS_PER_DAY);
    seconds /= Config::Time::HOURS_PER_DAY;
    if (value.hour >= Config::Time::HOURS_PER_DAY) {
        value.hour -= Config::Time::HOURS_PER_DAY;
        ++seconds;
    }

    while (seconds > 0) {
        const uint8_t monthDays = daysInMonth(value.year, value.month);
        if (value.day < monthDays) {
            ++value.day;
        } else {
            value.day = 1;
            if (value.month < Config::Time::MONTHS_PER_YEAR) {
                ++value.month;
            } else {
                value.month = 1;
                ++value.year;
            }
        }
        --seconds;
    }

    return value;
}

bool TimeService::isLeapYear(uint16_t year) const {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

uint8_t TimeService::daysInMonth(uint16_t year, uint8_t month) const {
    static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    if (month < 1 || month > Config::Time::MONTHS_PER_YEAR) {
        return 31;
    }
    return days[month - 1];
}

bool TimeService::isValid(const DateTime& time) const {
    if (time.year < Config::Time::MIN_YEAR ||
        time.year > Config::Time::MAX_YEAR ||
        time.month < 1 ||
        time.month > Config::Time::MONTHS_PER_YEAR) {
        return false;
    }
    if (time.day < 1 || time.day > daysInMonth(time.year, time.month)) {
        return false;
    }
    return time.hour < Config::Time::HOURS_PER_DAY &&
        time.minute < Config::Time::MINUTES_PER_HOUR &&
        time.second < Config::Time::SECONDS_PER_MINUTE;
}

const char* timeStatusName(TimeStatus status) {
    switch (status) {
        case TimeStatus::ValidManual: return "ValidManual";
        case TimeStatus::ValidNvsBase: return "ValidNvsBase";
        case TimeStatus::ValidNtp: return "ValidNtp";
        case TimeStatus::FallbackCompileTime: return "FallbackCompileTime";
        case TimeStatus::Invalid: return "Invalid";
        default: return "Unknown";
    }
}

}  // namespace CyberGua
