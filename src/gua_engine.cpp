#include "gua_engine.h"

#include <cstdio>

namespace CyberGua {

namespace {

uint8_t trigramFromBits(uint8_t bits) {
    switch (bits & 0x07) {
        case 0b111: return 1;  // 乾
        case 0b011: return 2;  // 兑
        case 0b101: return 3;  // 离
        case 0b001: return 4;  // 震
        case 0b110: return 5;  // 巽
        case 0b010: return 6;  // 坎
        case 0b100: return 7;  // 艮
        case 0b000: return 8;  // 坤
        default: return 8;
    }
}

uint8_t bitsFromYaos(const YaoType* yaos, int offset) {
    uint8_t bits = 0;
    for (int i = 0; i < 3; ++i) {
        if (isYang(yaos[offset + i])) {
            bits |= static_cast<uint8_t>(1U << i);
        }
    }
    return bits;
}

uint8_t matrixIndex(uint8_t upper, uint8_t lower) {
    if (upper < 1 || upper > 8 || lower < 1 || lower > 8) {
        return 1;
    }
    return static_cast<uint8_t>((upper - 1) * 8 + lower);
}

YaoType baseRandomYao(RandomSource& random) {
    return random.range(0, 2) == 0 ? YaoType::ShaoYin : YaoType::ShaoYang;
}

YaoType asChanging(YaoType yao) {
    return isYang(yao) ? YaoType::LaoYang : YaoType::LaoYin;
}

}  // namespace

GuaEngine::GuaEngine(RandomSource& random)
    : random_(random) {}

void GuaEngine::begin() {
    Serial.println("[GUA] engine initialized");
}

GuaResult GuaEngine::castByMode(CastMode mode) {
    return castPlaceholder(mode);
}

GuaResult GuaEngine::castPlaceholder(CastMode mode) {
    GuaResult result{};
    result.mode = mode;
    result.timestamp = millis();
    result.seed = random_.nextU32();

    random_.mix(result.seed ^ result.timestamp);

    for (int i = 0; i < 6; ++i) {
        result.originalYaos[i] = baseRandomYao(random_);
    }

    result.movingYao = static_cast<uint8_t>(random_.range(1, 7));
    result.originalYaos[result.movingYao - 1] = asChanging(result.originalYaos[result.movingYao - 1]);
    result.hasChangingYao = true;

    for (int i = 0; i < 6; ++i) {
        result.changedYaos[i] = changedYao(result.originalYaos[i]);
    }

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

    result.mainHexagramIndex = matrixIndex(result.upperTrigram, result.lowerTrigram);
    result.huHexagramIndex = matrixIndex(result.huUpperTrigram, result.huLowerTrigram);
    result.changedHexagramIndex = matrixIndex(result.changedUpperTrigram, result.changedLowerTrigram);

    return result;
}

const char* trigramName(uint8_t meiHuaNumber) {
    switch (meiHuaNumber) {
        case 1: return "Qian";
        case 2: return "Dui";
        case 3: return "Li";
        case 4: return "Zhen";
        case 5: return "Xun";
        case 6: return "Kan";
        case 7: return "Gen";
        case 8: return "Kun";
        default: return "?";
    }
}

const char* trigramNature(uint8_t meiHuaNumber) {
    switch (meiHuaNumber) {
        case 1: return "Heaven";
        case 2: return "Lake";
        case 3: return "Fire";
        case 4: return "Thunder";
        case 5: return "Wind";
        case 6: return "Water";
        case 7: return "Mountain";
        case 8: return "Earth";
        default: return "?";
    }
}

const char* hexagramMatrixLabel(uint8_t matrixIndexValue) {
    static char label[8];
    std::snprintf(label, sizeof(label), "M%02u", static_cast<unsigned>(matrixIndexValue));
    return label;
}

GuaResult generate(uint32_t seed) {
    RandomSource random;
    random.begin();
    random.mix(seed);
    GuaEngine engine(random);
    engine.begin();
    return engine.castByMode(CastMode::CoinLiuYao);
}

const char* guaName(uint8_t gua) {
    switch (gua & 0x07) {
        case 0b111: return trigramName(1);
        case 0b011: return trigramName(2);
        case 0b101: return trigramName(3);
        case 0b001: return trigramName(4);
        case 0b110: return trigramName(5);
        case 0b010: return trigramName(6);
        case 0b100: return trigramName(7);
        case 0b000: return trigramName(8);
        default: return "?";
    }
}

}  // namespace CyberGua
