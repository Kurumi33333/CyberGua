#include "gua_engine.h"

#include <cstdio>

namespace CyberGua {

namespace {

uint8_t bitsFromYaos(const YaoType* yaos, int offset) {
    uint8_t bits = 0;
    for (int i = 0; i < 3; ++i) {
        if (isYang(yaos[offset + i])) {
            bits |= static_cast<uint8_t>(1U << i);
        }
    }
    return bits;
}

uint8_t modToRange(uint16_t value, uint8_t range) {
    const uint8_t result = static_cast<uint8_t>(value % range);
    return result == 0 ? range : result;
}

YaoType stableYaoFromBit(bool yang) {
    return yang ? YaoType::ShaoYang : YaoType::ShaoYin;
}

YaoType asChanging(YaoType yao) {
    return isYang(yao) ? YaoType::LaoYang : YaoType::LaoYin;
}

YaoType invertYinYang(YaoType yao) {
    switch (yao) {
        case YaoType::LaoYin:
        case YaoType::ShaoYin:
            return YaoType::ShaoYang;
        case YaoType::LaoYang:
        case YaoType::ShaoYang:
        default:
            return YaoType::ShaoYin;
    }
}

void fillYaosFromTrigrams(GuaResult& result) {
    const uint8_t lowerBits = bitsFromTrigram(result.lowerTrigram);
    const uint8_t upperBits = bitsFromTrigram(result.upperTrigram);

    for (int i = 0; i < 3; ++i) {
        result.originalYaos[i] = stableYaoFromBit((lowerBits & (1U << i)) != 0);
        result.originalYaos[i + 3] = stableYaoFromBit((upperBits & (1U << i)) != 0);
    }
}

YaoType coinYaoFromSum(uint8_t sum) {
    switch (sum) {
        case 6: return YaoType::LaoYin;
        case 7: return YaoType::ShaoYang;
        case 8: return YaoType::ShaoYin;
        case 9: return YaoType::LaoYang;
        default: return YaoType::ShaoYin;
    }
}

YaoType yarrowYaoFromRoll(uint8_t roll) {
    if (roll == 0) {
        return YaoType::LaoYin;
    }
    if (roll <= 5) {
        return YaoType::ShaoYang;
    }
    if (roll <= 12) {
        return YaoType::ShaoYin;
    }
    return YaoType::LaoYang;
}

}  // namespace

GuaEngine::GuaEngine(RandomSource& random)
    : random_(random) {}

void GuaEngine::begin() {
    Serial.println("[GUA] engine initialized");
}

GuaResult GuaEngine::castByMode(CastMode mode) {
    DateTime fallback{};
    fallback.year = 1970;
    fallback.month = 1;
    fallback.day = 1;
    const GanzhiDateTime emptyGanzhi{};
    return castByMode(mode, fallback, TimeStatus::Invalid, emptyGanzhi);
}

GuaResult GuaEngine::castByMode(CastMode mode, const DateTime& dateTime, TimeStatus timeStatus, const GanzhiDateTime& ganzhi) {
    switch (mode) {
        case CastMode::MeiHuaTime:
            return castByMeiHuaTime(dateTime, timeStatus, ganzhi);
        case CastMode::CoinLiuYao:
            return castByCoinLiuYao(dateTime, timeStatus, ganzhi);
        case CastMode::YarrowSim:
            return castByYarrowSim(dateTime, timeStatus, ganzhi);
        default:
            return castByMeiHuaTime(dateTime, timeStatus, ganzhi);
    }
}

GuaResult GuaEngine::castFromYaos(
    CastMode mode,
    const DateTime& dateTime,
    TimeStatus timeStatus,
    const GanzhiDateTime& ganzhi,
    const YaoType* yaos,
    uint32_t seed
) {
    GuaResult result{};
    result.mode = mode;
    result.timestamp = millis();
    result.seed = seed;
    result.dateTime = dateTime;
    result.timeStatus = timeStatus;
    result.ganzhi = ganzhi;

    for (int i = 0; i < 6; ++i) {
        result.originalYaos[i] = yaos[i];
    }

    finalizeResult(result);
    return result;
}

GuaResult GuaEngine::castByMeiHuaTime(const DateTime& dateTime, TimeStatus timeStatus, const GanzhiDateTime& ganzhi) {
    GuaResult result{};
    result.mode = CastMode::MeiHuaTime;
    result.timestamp = millis();
    result.seed = random_.nextU32();
    result.dateTime = dateTime;
    result.timeStatus = timeStatus;
    result.ganzhi = ganzhi;
    result.meiHua.yearBranchNumber = static_cast<uint8_t>(ganzhi.year.branchIndex + 1);
    result.meiHua.monthNumber = result.dateTime.month;
    result.meiHua.dayNumber = result.dateTime.day;
    result.meiHua.hourBranchNumber = static_cast<uint8_t>(ganzhi.hour.branchIndex + 1);

    const uint16_t upperSum = static_cast<uint16_t>(
        result.meiHua.yearBranchNumber + result.meiHua.monthNumber + result.meiHua.dayNumber
    );
    const uint16_t lowerSum = static_cast<uint16_t>(upperSum + result.meiHua.hourBranchNumber);

    result.upperTrigram = modToRange(upperSum, 8);
    result.lowerTrigram = modToRange(lowerSum, 8);
    result.movingYao = modToRange(lowerSum, 6);
    result.changingYaoMask = static_cast<uint8_t>(1U << (result.movingYao - 1));
    result.hasChangingYao = true;

    fillYaosFromTrigrams(result);
    result.originalYaos[result.movingYao - 1] = asChanging(result.originalYaos[result.movingYao - 1]);
    finalizeResult(result);

    return result;
}

GuaResult GuaEngine::castByCoinLiuYao(const DateTime& dateTime, TimeStatus timeStatus, const GanzhiDateTime& ganzhi) {
    GuaResult result{};
    result.mode = CastMode::CoinLiuYao;
    result.timestamp = millis();
    result.seed = random_.nextU32();
    result.dateTime = dateTime;
    result.timeStatus = timeStatus;
    result.ganzhi = ganzhi;

    random_.mix(result.seed ^ result.timestamp);

    for (int i = 0; i < 6; ++i) {
        uint8_t sum = 0;
        for (int coin = 0; coin < 3; ++coin) {
            sum = static_cast<uint8_t>(sum + (random_.range(0, 2) == 0 ? 2 : 3));
        }
        result.originalYaos[i] = coinYaoFromSum(sum);
    }

    finalizeResult(result);

    return result;
}

GuaResult GuaEngine::castByYarrowSim(const DateTime& dateTime, TimeStatus timeStatus, const GanzhiDateTime& ganzhi) {
    GuaResult result{};
    result.mode = CastMode::YarrowSim;
    result.timestamp = millis();
    result.seed = random_.nextU32();
    result.dateTime = dateTime;
    result.timeStatus = timeStatus;
    result.ganzhi = ganzhi;

    random_.mix(result.seed ^ result.timestamp);

    for (int i = 0; i < 6; ++i) {
        result.originalYaos[i] = yarrowYaoFromRoll(static_cast<uint8_t>(random_.range(0, 16)));
    }

    finalizeResult(result);

    return result;
}

void GuaEngine::finalizeResult(GuaResult& result) {
    result.changingYaoMask = 0;
    result.movingYao = 0;
    for (int i = 0; i < 6; ++i) {
        if (isChanging(result.originalYaos[i])) {
            result.changingYaoMask |= static_cast<uint8_t>(1U << i);
            if (result.movingYao == 0) {
                result.movingYao = static_cast<uint8_t>(i + 1);
            }
        }
        result.changedYaos[i] = changedYao(result.originalYaos[i]);
        result.cuoYaos[i] = invertYinYang(result.originalYaos[i]);
        result.zongYaos[i] = result.originalYaos[5 - i];
    }
    result.hasChangingYao = result.changingYaoMask != 0;

    result.huYaos[0] = result.originalYaos[1];
    result.huYaos[1] = result.originalYaos[2];
    result.huYaos[2] = result.originalYaos[3];
    result.huYaos[3] = result.originalYaos[2];
    result.huYaos[4] = result.originalYaos[3];
    result.huYaos[5] = result.originalYaos[4];

    result.lowerTrigram = trigramFromBits(bitsFromYaos(result.originalYaos, 0));
    result.upperTrigram = trigramFromBits(bitsFromYaos(result.originalYaos, 3));
    result.huLowerTrigram = trigramFromBits(bitsFromYaos(result.huYaos, 0));
    result.huUpperTrigram = trigramFromBits(bitsFromYaos(result.huYaos, 3));
    result.changedLowerTrigram = trigramFromBits(bitsFromYaos(result.changedYaos, 0));
    result.changedUpperTrigram = trigramFromBits(bitsFromYaos(result.changedYaos, 3));
    result.cuoLowerTrigram = trigramFromBits(bitsFromYaos(result.cuoYaos, 0));
    result.cuoUpperTrigram = trigramFromBits(bitsFromYaos(result.cuoYaos, 3));
    result.zongLowerTrigram = trigramFromBits(bitsFromYaos(result.zongYaos, 0));
    result.zongUpperTrigram = trigramFromBits(bitsFromYaos(result.zongYaos, 3));

    result.mainHexagramIndex = kingWenIndexFromTrigrams(result.upperTrigram, result.lowerTrigram);
    result.huHexagramIndex = kingWenIndexFromTrigrams(result.huUpperTrigram, result.huLowerTrigram);
    result.changedHexagramIndex = kingWenIndexFromTrigrams(result.changedUpperTrigram, result.changedLowerTrigram);
    result.cuoHexagramIndex = kingWenIndexFromTrigrams(result.cuoUpperTrigram, result.cuoLowerTrigram);
    result.zongHexagramIndex = kingWenIndexFromTrigrams(result.zongUpperTrigram, result.zongLowerTrigram);
}

const char* trigramName(uint8_t meiHuaNumber) {
    const TrigramInfo* info = trigramInfo(meiHuaNumber);
    return info == nullptr ? "?" : info->name;
}

const char* trigramNature(uint8_t meiHuaNumber) {
    const TrigramInfo* info = trigramInfo(meiHuaNumber);
    return info == nullptr ? "?" : info->nature;
}

const char* hexagramMatrixLabel(uint8_t matrixIndexValue) {
    static char label[8];
    std::snprintf(label, sizeof(label), "%02u", static_cast<unsigned>(matrixIndexValue));
    return label;
}

const char* hexagramName(uint8_t kingWenIndex) {
    const HexagramInfo* info = hexagramByKingWen(kingWenIndex);
    return info == nullptr ? "?" : info->name;
}

const char* hexagramJudgment(uint8_t kingWenIndex) {
    const HexagramInfo* info = hexagramByKingWen(kingWenIndex);
    return info == nullptr ? "?" : info->judgment;
}

const char* hexagramLine(uint8_t kingWenIndex, uint8_t yaoIndex) {
    const HexagramInfo* info = hexagramByKingWen(kingWenIndex);
    if (info == nullptr || yaoIndex >= 6) {
        return "?";
    }
    return info->lines[yaoIndex];
}

GuaResult generate(uint32_t seed) {
    RandomSource random;
    random.begin();
    random.mix(seed);
    GuaEngine engine(random);
    engine.begin();
    DateTime fallback{};
    fallback.year = 1970;
    fallback.month = 1;
    fallback.day = 1;
    const GanzhiDateTime emptyGanzhi{};
    return engine.castByMode(CastMode::CoinLiuYao, fallback, TimeStatus::Invalid, emptyGanzhi);
}

const char* guaName(uint8_t gua) {
    return trigramName(trigramFromBits(gua));
}

}  // namespace CyberGua
