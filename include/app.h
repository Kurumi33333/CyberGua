#pragma once

#include <Arduino.h>

#include "display.h"
#include "gua_engine.h"
#include "input.h"
#include "random_source.h"
#include "types.h"
#include "ui_pages.h"

namespace CyberGua {

class CyberGuaApp {
public:
    CyberGuaApp();

    void begin();
    void update();

private:
    void handleInput(InputEvent event);
    void switchPage(PageId next);
    void drawCurrentPage();
    void startCasting();
    void finishCasting();
    void logGuaResult(const GuaResult& result);
    PageId nextPageAfter(PageId page) const;

    DisplayDriver display_;
    InputDriver input_;
    RandomSource random_;
    GuaEngine guaEngine_;
    UiPages ui_;

    PageId page_ = PageId::Boot;
    uint32_t pageEnteredAtMs_ = 0;
    bool hasResult_ = false;
    GuaResult currentResult_{};
    uint8_t detailPage_ = 0;
};

}  // namespace CyberGua
