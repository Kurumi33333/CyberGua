#include "random_source.h"

#include <esp_system.h>

namespace CyberGua {

void RandomSource::begin() {
    mix(esp_random());
    mix(static_cast<uint32_t>(micros()));
    mix(static_cast<uint32_t>(millis()));
    Serial.print("[GUA] random source initialized state=");
    Serial.println(state_, HEX);
}

void RandomSource::mix(uint32_t entropy) {
    state_ ^= entropy + 0x9E3779B9UL + (state_ << 6) + (state_ >> 2);
    state_ ^= state_ << 13;
    state_ ^= state_ >> 17;
    state_ ^= state_ << 5;
    if (state_ == 0) {
        state_ = 0x43A35A91UL;
    }
}

uint32_t RandomSource::nextU32() {
    mix(esp_random());
    state_ ^= state_ << 13;
    state_ ^= state_ >> 17;
    state_ ^= state_ << 5;
    return state_;
}

int RandomSource::range(int minInclusive, int maxExclusive) {
    if (maxExclusive <= minInclusive) {
        return minInclusive;
    }
    const uint32_t span = static_cast<uint32_t>(maxExclusive - minInclusive);
    return minInclusive + static_cast<int>(nextU32() % span);
}

}  // namespace CyberGua
