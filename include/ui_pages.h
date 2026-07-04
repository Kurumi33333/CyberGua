#pragma once

#include <Arduino.h>

#include "display.h"
#include "types.h"

namespace CyberGua {

class UiPages {
public:
    void drawBoot(DisplayDriver& display);
    void drawTitle(DisplayDriver& display, PageId page);
    void drawCasting(DisplayDriver& display);
    void drawSummary(DisplayDriver& display, const GuaResult* result);
    void drawTripleGua(DisplayDriver& display, const GuaResult* result);
    void drawDetail(DisplayDriver& display, const GuaResult* result, uint8_t detailPage);
    void drawHistory(DisplayDriver& display);
    void drawSettings(DisplayDriver& display);

private:
    void drawMatrixBackground(TFT_eSprite& s, bool clearCenter);
    void drawTitleBox(TFT_eSprite& s, const char* title, const char* subtitle);
    void drawGuaLine(TFT_eSprite& s, int x, int y, int width, YaoType yao, bool markChanging);
    void drawHexagram(TFT_eSprite& s, int x, int y, int width, int gap, const YaoType* yaos);
    void drawTopStatus(TFT_eSprite& s, const char* title);
};

}  // namespace CyberGua
