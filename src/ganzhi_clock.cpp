#include "ganzhi_clock.h"

#include <cstdio>

namespace CyberGua {

namespace {

static constexpr uint16_t JIA_ZI_YEAR = 1984;
static constexpr uint16_t JIA_ZI_DAY_YEAR = 1949;
static constexpr uint8_t JIA_ZI_DAY_MONTH = 10;
static constexpr uint8_t JIA_ZI_DAY_DAY = 1;
static constexpr uint8_t MONTHS_PER_YEAR = 12;
static constexpr uint8_t STEM_COUNT = 10;
static constexpr uint8_t BRANCH_COUNT = 12;
static constexpr uint8_t SEXAGENARY_COUNT = 60;
static constexpr uint8_t HOURS_PER_DAY = 24;
static constexpr uint8_t MINUTES_PER_HOUR = 60;

int32_t positiveMod(int32_t value, int32_t mod) {
    int32_t result = value % mod;
    if (result < 0) {
        result += mod;
    }
    return result;
}

int32_t julianDayNumber(const DateTime& time) {
    const int32_t a = (14 - time.month) / 12;
    const int32_t y = static_cast<int32_t>(time.year) + 4800 - a;
    const int32_t m = static_cast<int32_t>(time.month) + 12 * a - 3;
    return static_cast<int32_t>(time.day) +
        (153 * m + 2) / 5 +
        365 * y +
        y / 4 -
        y / 100 +
        y / 400 -
        32045;
}

uint8_t yearStemIndex(uint16_t year) {
    return static_cast<uint8_t>(positiveMod(static_cast<int32_t>(year) - JIA_ZI_YEAR, STEM_COUNT));
}

uint8_t yearBranchIndex(uint16_t year) {
    return static_cast<uint8_t>(positiveMod(static_cast<int32_t>(year) - JIA_ZI_YEAR, BRANCH_COUNT));
}

GanzhiPair pairFromCycleIndex(uint8_t cycleIndex) {
    GanzhiPair pair{};
    pair.stemIndex = static_cast<uint8_t>(cycleIndex % STEM_COUNT);
    pair.branchIndex = static_cast<uint8_t>(cycleIndex % BRANCH_COUNT);
    return pair;
}

uint8_t monthBranchIndex(uint8_t month) {
    return static_cast<uint8_t>(month % MONTHS_PER_YEAR == 0 ? 1 : (month + 1) % BRANCH_COUNT);
}

uint8_t firstTigerMonthStem(uint8_t yearStem) {
    return static_cast<uint8_t>(((yearStem % 5) * 2 + 2) % STEM_COUNT);
}

uint8_t hourBranchIndex(uint8_t hour) {
    if (hour == 23) {
        return 0;
    }
    return static_cast<uint8_t>(((hour + 1) / 2) % BRANCH_COUNT);
}

uint8_t firstZiHourStem(uint8_t dayStem) {
    return static_cast<uint8_t>((dayStem % 5) * 2);
}

DateTime addMinutes(DateTime value, int32_t minutes) {
    int32_t totalMinutes = static_cast<int32_t>(value.hour) * MINUTES_PER_HOUR + value.minute + minutes;
    while (totalMinutes < 0) {
        totalMinutes += HOURS_PER_DAY * MINUTES_PER_HOUR;
        if (value.day > 1) {
            --value.day;
        }
    }
    while (totalMinutes >= HOURS_PER_DAY * MINUTES_PER_HOUR) {
        totalMinutes -= HOURS_PER_DAY * MINUTES_PER_HOUR;
        ++value.day;
    }
    value.hour = static_cast<uint8_t>(totalMinutes / MINUTES_PER_HOUR);
    value.minute = static_cast<uint8_t>(totalMinutes % MINUTES_PER_HOUR);
    return value;
}

}  // namespace

GanzhiDateTime GanzhiClock::calculate(const DateTime& time) const {
    GanzhiDateTime result{};

    result.year.stemIndex = yearStemIndex(time.year);
    result.year.branchIndex = yearBranchIndex(time.year);

    const uint8_t monthBranch = monthBranchIndex(time.month);
    const uint8_t monthOffsetFromTiger = static_cast<uint8_t>(positiveMod(monthBranch - 2, BRANCH_COUNT));
    result.month.stemIndex = static_cast<uint8_t>((firstTigerMonthStem(result.year.stemIndex) + monthOffsetFromTiger) % STEM_COUNT);
    result.month.branchIndex = monthBranch;

    DateTime anchor{};
    anchor.year = JIA_ZI_DAY_YEAR;
    anchor.month = JIA_ZI_DAY_MONTH;
    anchor.day = JIA_ZI_DAY_DAY;
    const int32_t dayDelta = julianDayNumber(time) - julianDayNumber(anchor);
    result.day = pairFromCycleIndex(static_cast<uint8_t>(positiveMod(dayDelta, SEXAGENARY_COUNT)));

    const uint8_t hourBranch = hourBranchIndex(time.hour);
    result.hour.stemIndex = static_cast<uint8_t>((firstZiHourStem(result.day.stemIndex) + hourBranch) % STEM_COUNT);
    result.hour.branchIndex = hourBranch;

    result.monthUsesSolarTerm = false;
    result.trueSolarTimeApplied = false;
    return result;
}

DateTime GanzhiClock::applyTrueSolarTime(const DateTime& localTime, const LocationConfig& location) const {
    const float standardLongitude = location.timezoneOffsetMinutes / 4.0F;
    const int32_t minuteOffset = static_cast<int32_t>((location.longitude - standardLongitude) * 4.0F);
    return addMinutes(localTime, minuteOffset);
}

uint8_t GanzhiClock::calculateMonthBySolarTerm(const DateTime& time) const {
    return time.month;
}

const char* heavenlyStemName(uint8_t stemIndex) {
    static const char* stems[] = {"甲", "乙", "丙", "丁", "戊", "己", "庚", "辛", "壬", "癸"};
    return stemIndex < STEM_COUNT ? stems[stemIndex] : "?";
}

const char* earthlyBranchName(uint8_t branchIndex) {
    static const char* branches[] = {"子", "丑", "寅", "卯", "辰", "巳", "午", "未", "申", "酉", "戌", "亥"};
    return branchIndex < BRANCH_COUNT ? branches[branchIndex] : "?";
}

void formatGanzhiPair(const GanzhiPair& pair, char* buffer, size_t bufferSize) {
    std::snprintf(buffer, bufferSize, "%s%s", heavenlyStemName(pair.stemIndex), earthlyBranchName(pair.branchIndex));
}

void formatGanzhiDateTime(const GanzhiDateTime& ganzhi, char* buffer, size_t bufferSize) {
    char year[8];
    char month[8];
    char day[8];
    char hour[8];
    formatGanzhiPair(ganzhi.year, year, sizeof(year));
    formatGanzhiPair(ganzhi.month, month, sizeof(month));
    formatGanzhiPair(ganzhi.day, day, sizeof(day));
    formatGanzhiPair(ganzhi.hour, hour, sizeof(hour));
    std::snprintf(buffer, bufferSize, "%s年 %s月 %s日 %s时", year, month, day, hour);
}

}  // namespace CyberGua
