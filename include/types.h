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
    DigitalRitual,
    YarrowSim
};

enum class YaoType : uint8_t {
    LaoYin = 6,
    ShaoYang = 7,
    ShaoYin = 8,
    LaoYang = 9
};

enum class InputEvent : uint8_t {
    None,
    ButtonTopShort,
    ButtonTopLong,
    ButtonBottomShort,
    ButtonBottomLong
};

enum class TimeStatus : uint8_t {
    FallbackCompileTime = 0,
    ValidManual = 1,
    ValidNvsBase = 2,
    Invalid = 3,
    ValidNtp = 4
};

enum class NetworkStatus : uint8_t {
    NoCredentials,
    Ready,
    WifiConnecting,
    WifiConnected,
    WifiFailed,
    NtpSynced,
    NtpFailed
};

struct DateTime {
    uint16_t year = 1970;
    uint8_t month = 1;
    uint8_t day = 1;
    uint8_t hour = 0;
    uint8_t minute = 0;
    uint8_t second = 0;
};

struct MeiHuaNumbers {
    uint8_t yearBranchNumber = 1;  // 子=1, 丑=2, ..., 亥=12
    uint8_t monthNumber = 1;
    uint8_t dayNumber = 1;
    uint8_t hourBranchNumber = 1;
};

struct GanzhiPair {
    uint8_t stemIndex = 0;    // 0=甲, 9=癸
    uint8_t branchIndex = 0;  // 0=子, 11=亥
};

struct GanzhiDateTime {
    GanzhiPair year{};
    GanzhiPair month{};
    GanzhiPair day{};
    GanzhiPair hour{};
    bool monthUsesSolarTerm = false;
    bool trueSolarTimeApplied = false;
};

struct GuaResult {
    CastMode mode = CastMode::MeiHuaTime;
    uint32_t timestamp = 0;
    DateTime dateTime{};
    TimeStatus timeStatus = TimeStatus::FallbackCompileTime;
    GanzhiDateTime ganzhi{};
    MeiHuaNumbers meiHua{};

    YaoType originalYaos[6]{};  // 0 = 初爻, 5 = 上爻
    YaoType huYaos[6]{};
    YaoType changedYaos[6]{};
    YaoType cuoYaos[6]{};
    YaoType zongYaos[6]{};

    uint8_t upperTrigram = 1;       // 1~8, 梅花易数先天八卦数
    uint8_t lowerTrigram = 1;
    uint8_t huUpperTrigram = 1;
    uint8_t huLowerTrigram = 1;
    uint8_t changedUpperTrigram = 1;
    uint8_t changedLowerTrigram = 1;
    uint8_t cuoUpperTrigram = 1;
    uint8_t cuoLowerTrigram = 1;
    uint8_t zongUpperTrigram = 1;
    uint8_t zongLowerTrigram = 1;

    uint8_t mainHexagramIndex = 1;     // 周易通行序，1~64
    uint8_t huHexagramIndex = 1;
    uint8_t changedHexagramIndex = 1;
    uint8_t cuoHexagramIndex = 1;
    uint8_t zongHexagramIndex = 1;

    uint8_t movingYao = 0;          // 1~6，0 表示无
    uint8_t changingYaoMask = 0;    // bit0 = 初爻, bit5 = 上爻
    bool hasChangingYao = false;

    uint32_t seed = 0;
};

struct GuaHistoryItem {
    DateTime dateTime{};
    CastMode mode = CastMode::MeiHuaTime;
    GanzhiDateTime ganzhi{};
    uint8_t mainHexagramIndex = 1;
    uint8_t huHexagramIndex = 1;
    uint8_t changedHexagramIndex = 1;
    uint8_t movingYao = 0;
    bool hasChangingYao = false;
    TimeStatus timeStatus = TimeStatus::FallbackCompileTime;
};

struct SettingsSnapshot {
    DateTime now{};
    TimeStatus timeStatus = TimeStatus::FallbackCompileTime;
    NetworkStatus networkStatus = NetworkStatus::NoCredentials;
    uint8_t historyCount = 0;
    uint8_t historyCapacity = 0;
    bool hasResult = false;
    CastMode lastCastMode = CastMode::MeiHuaTime;
    bool wifiConfigured = false;
    int8_t timezoneOffsetHours = 8;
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
        case CastMode::DigitalRitual: return "DigitalRitual";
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
