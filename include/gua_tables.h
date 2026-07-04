#pragma once

#include <Arduino.h>

#include "types.h"

namespace CyberGua {

// Data source:
// - Trigram order follows Mei Hua / earlier-heaven number usage in docs:
//   乾一、兑二、离三、震四、巽五、坎六、艮七、坤八。
// - Hexagram names and King Wen order follow the received Zhouyi sequence.
// - The 8x8 lookup table maps lower trigram row + upper trigram column to
//   King Wen index.
// - Hexagram judgment and line text are adapted from ChenyuHeee/tao under MIT;
//   see docs/THIRD_PARTY_NOTICES.md.

struct TrigramInfo {
    uint8_t meiHuaNumber;
    const char* name;
    const char* nature;
    uint8_t lineBits;  // bit0 = bottom line, bit2 = top line
};

struct HexagramInfo {
    uint8_t kingWenIndex;
    uint8_t upperTrigram;
    uint8_t lowerTrigram;
    const char* name;
    const char* judgment;
    const char* lines[6];  // 0 = 初爻, 5 = 上爻
};

const TrigramInfo* trigramInfo(uint8_t meiHuaNumber);
const HexagramInfo* hexagramByKingWen(uint8_t kingWenIndex);
const HexagramInfo* hexagramByTrigrams(uint8_t upperTrigram, uint8_t lowerTrigram);

uint8_t trigramFromBits(uint8_t bits);
uint8_t bitsFromTrigram(uint8_t meiHuaNumber);
uint8_t kingWenIndexFromTrigrams(uint8_t upperTrigram, uint8_t lowerTrigram);

}  // namespace CyberGua
