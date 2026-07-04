#pragma once

#include <Arduino.h>

#include "random_source.h"
#include "types.h"

namespace CyberGua {

class GuaEngine {
public:
    explicit GuaEngine(RandomSource& random);

    void begin();
    GuaResult castByMode(CastMode mode);

private:
    GuaResult castPlaceholder(CastMode mode);
    RandomSource& random_;
};

const char* trigramName(uint8_t meiHuaNumber);
const char* trigramNature(uint8_t meiHuaNumber);
const char* hexagramMatrixLabel(uint8_t matrixIndex);

// Compatibility wrappers for the earliest demo code path.
GuaResult generate(uint32_t seed);
const char* guaName(uint8_t gua);

}  // namespace CyberGua
