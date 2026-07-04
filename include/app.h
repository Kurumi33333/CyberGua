#pragma once

#include <Arduino.h>

#include "animation_tokens.h"
#include "config.h"
#include "display.h"
#include "gua_engine.h"
#include "ganzhi_clock.h"
#include "input.h"
#include "network_time_service.h"
#include "random_source.h"
#include "storage.h"
#include "time_service.h"
#include "types.h"
#include "ui_pages.h"

namespace CyberGua {

class CyberGuaApp {
public:
    CyberGuaApp();

    void begin();
    void update();

private:
    void handleSerialInput();
    void handleSerialCommand(const char* command);
    bool parseManualTimeCommand(const char* command, DateTime& outTime) const;
    bool parseEpochCommand(const char* command, uint32_t& outEpoch) const;
    bool parseWifiCommand(const char* command, char* outSsid, size_t ssidSize, char* outPassword, size_t passwordSize) const;
    bool parseTimezoneCommand(const char* command, int8_t& outHours) const;
    void syncNetworkTime();
    bool inputLocked() const;
    void handleInput(InputEvent event);
    void startDigitalRitual();
    void handleDigitalRitualInput(InputEvent event);
    void recordDigitalRitualRoll();
    void finishDigitalRitual();
    YaoType yaoFromDigitalSum(uint8_t sum) const;
    void switchPage(PageId next);
    void drawCurrentPage();
    void drawAnimatedPage(uint32_t now);
    void startCasting();
    void finishCasting();
    void prepareCastingResult();
    void logGuaResult(const GuaResult& result);
    SettingsSnapshot makeSettingsSnapshot() const;
    CastMode castModeForPage(PageId page) const;
    PageId nextPageAfter(PageId page) const;

    DisplayDriver display_;
    InputDriver input_;
    RandomSource random_;
    TimeService timeService_;
    NetworkTimeService networkTime_;
    GanzhiClock ganzhiClock_;
    StorageService storage_;
    GuaEngine guaEngine_;
    UiPages ui_;

    PageId page_ = PageId::Boot;
    PageId pageBeforeCasting_ = PageId::HuangliTitle;
    uint32_t pageEnteredAtMs_ = 0;
    bool hasResult_ = false;
    GuaResult currentResult_{};
    GuaHistoryItem historyItems_[Config::HISTORY_CAPACITY]{};
    uint8_t historyCount_ = 0;
    uint8_t detailPage_ = 0;
    bool pageTransitionActive_ = false;
    bool pageTransitionFrameDrawn_ = false;
    bool contentAnimationActive_ = false;
    bool digitalRitualActive_ = false;
    uint8_t digitalRolls_[Config::Gua::DIGITAL_TOTAL_ROLLS]{};
    uint8_t digitalRollCount_ = 0;
    YaoType digitalYaos_[Config::Gua::YAOS_PER_HEXAGRAM]{};
    uint8_t digitalYaoCount_ = 0;
    uint32_t digitalSeed_ = 0;
    uint32_t lastAnimationFrameMs_ = 0;
    char serialCommandBuffer_[Config::SERIAL_COMMAND_BUFFER_SIZE]{};
    uint8_t serialCommandLength_ = 0;
};

}  // namespace CyberGua
