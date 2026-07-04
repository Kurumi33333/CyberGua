#pragma once

#include <Arduino.h>

namespace CyberGua {

class RandomSource {
public:
    void begin();
    void mix(uint32_t entropy);
    uint32_t nextU32();
    int range(int minInclusive, int maxExclusive);

private:
    uint32_t state_ = 0x43A35A91UL;
};

}  // namespace CyberGua
