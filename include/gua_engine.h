#pragma once

#include <Arduino.h>

#include "gua_tables.h"
#include "random_source.h"
#include "types.h"

namespace CyberGua {

class GuaEngine {
public:
    explicit GuaEngine(RandomSource& random);

    void begin();
    GuaResult castByMode(CastMode mode);
    GuaResult castByMode(CastMode mode, const DateTime& dateTime, TimeStatus timeStatus, const GanzhiDateTime& ganzhi);
    GuaResult castFromYaos(
        CastMode mode,
        const DateTime& dateTime,
        TimeStatus timeStatus,
        const GanzhiDateTime& ganzhi,
        const YaoType* yaos,
        uint32_t seed
    );

private:
    GuaResult castByMeiHuaTime(const DateTime& dateTime, TimeStatus timeStatus, const GanzhiDateTime& ganzhi);
    GuaResult castByCoinLiuYao(const DateTime& dateTime, TimeStatus timeStatus, const GanzhiDateTime& ganzhi);
    GuaResult castByYarrowSim(const DateTime& dateTime, TimeStatus timeStatus, const GanzhiDateTime& ganzhi);

    void finalizeResult(GuaResult& result);

    RandomSource& random_;
};

const char* trigramName(uint8_t meiHuaNumber);
const char* trigramNature(uint8_t meiHuaNumber);
const char* hexagramMatrixLabel(uint8_t matrixIndex);
const char* hexagramName(uint8_t kingWenIndex);
const char* hexagramJudgment(uint8_t kingWenIndex);
const char* hexagramLine(uint8_t kingWenIndex, uint8_t yaoIndex);

// Compatibility wrappers for the earliest demo code path.
GuaResult generate(uint32_t seed);
const char* guaName(uint8_t gua);

}  // namespace CyberGua
