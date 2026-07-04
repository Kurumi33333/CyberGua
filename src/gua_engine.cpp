#include "gua_engine.h"
#include <esp_system.h>

namespace CyberGua {

GuaResult generate(uint32_t seed) {
    GuaResult result{};
    result.seed = seed ^ esp_random();

    randomSeed(result.seed);

    for (int i = 0; i < 6; i++) {
        result.lines[i] = random(0, 2) == 0 ? LineType::Yin : LineType::Yang;
    }

    result.lowerGua =
        (static_cast<uint8_t>(result.lines[2]) << 2) |
        (static_cast<uint8_t>(result.lines[1]) << 1) |
        (static_cast<uint8_t>(result.lines[0]));

    result.upperGua =
        (static_cast<uint8_t>(result.lines[5]) << 2) |
        (static_cast<uint8_t>(result.lines[4]) << 1) |
        (static_cast<uint8_t>(result.lines[3]));

    return result;
}

const char* guaName(uint8_t gua) {
    switch (gua & 0x07) {
        case 0: return "Kun";
        case 1: return "Zhen";
        case 2: return "Kan";
        case 3: return "Dui";
        case 4: return "Gen";
        case 5: return "Li";
        case 6: return "Xun";
        case 7: return "Qian";
        default: return "?";
    }
}

}
