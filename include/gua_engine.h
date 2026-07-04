#pragma once

#include <Arduino.h>

namespace CyberGua {

enum class LineType : uint8_t {
    Yin = 0,
    Yang = 1
};

struct GuaResult {
    LineType lines[6];
    uint8_t lowerGua;
    uint8_t upperGua;
    uint32_t seed;
};

GuaResult generate(uint32_t seed);

const char* guaName(uint8_t gua);

}
