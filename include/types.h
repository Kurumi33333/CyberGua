#pragma once

#include <Arduino.h>

namespace CyberGua {

enum class PageId : uint8_t {
    Boot,
    HuangliTitle,
    BaguaNatureTitle,
    LiuYaoTitle,
    Casting,
    Summary,
    TripleGua,
    Detail,
    History,
    Settings
};

enum class CastMode : uint8_t {
    MeiHuaTime,
    CoinLiuYao,
    YarrowSim
};

enum class YaoType : uint8_t {
    ShaoYin,
    ShaoYang,
    LaoYin,
    LaoYang
};

enum class InputEvent : uint8_t {
    None,
    ButtonNextShort,
    ButtonNextLong,
    ButtonConfirmShort,
    ButtonConfirmLong
};

enum class TimeStatus : uint8_t {
    FallbackCompileTime,
    ValidManual,
    ValidNvsBase,
    Invalid
};

struct GuaResult {
    CastMode mode = CastMode::MeiHuaTime;
    uint32_t timestamp = 0;

    YaoType originalYaos[6]{};  // 0 = 初爻, 5 = 上爻
    YaoType huYaos[6]{};
    YaoType changedYaos[6]{};

    uint8_t upperTrigram = 1;       // 1~8, 梅花易数先天八卦数
    uint8_t lowerTrigram = 1;
    uint8_t huUpperTrigram = 1;
    uint8_t huLowerTrigram = 1;
    uint8_t changedUpperTrigram = 1;
    uint8_t changedLowerTrigram = 1;

    uint8_t mainHexagramIndex = 1;     // 当前为 8x8 矩阵索引占位，非周易通行序
    uint8_t huHexagramIndex = 1;
    uint8_t changedHexagramIndex = 1;

    uint8_t movingYao = 0;          // 1~6，0 表示无
    bool hasChangingYao = false;

    uint32_t seed = 0;
};

inline bool isYang(YaoType yao) {
    return yao == YaoType::ShaoYang || yao == YaoType::LaoYang;
}

inline bool isChanging(YaoType yao) {
    return yao == YaoType::LaoYin || yao == YaoType::LaoYang;
}

inline YaoType changedYao(YaoType yao) {
    switch (yao) {
        case YaoType::LaoYin: return YaoType::ShaoYang;
        case YaoType::LaoYang: return YaoType::ShaoYin;
        default: return yao;
    }
}

inline const char* castModeName(CastMode mode) {
    switch (mode) {
        case CastMode::MeiHuaTime: return "MeiHuaTime";
        case CastMode::CoinLiuYao: return "CoinLiuYao";
        case CastMode::YarrowSim: return "YarrowSim";
        default: return "Unknown";
    }
}

inline const char* pageTitle(PageId page) {
    switch (page) {
        case PageId::Boot: return "CyberGua";
        case PageId::HuangliTitle: return "HUANGLI";
        case PageId::BaguaNatureTitle: return "BAGUA";
        case PageId::LiuYaoTitle: return "LIUYAO";
        case PageId::Casting: return "CASTING";
        case PageId::Summary: return "SUMMARY";
        case PageId::TripleGua: return "TRIPLE";
        case PageId::Detail: return "DETAIL";
        case PageId::History: return "HISTORY";
        case PageId::Settings: return "SETTINGS";
        default: return "UNKNOWN";
    }
}

}  // namespace CyberGua
