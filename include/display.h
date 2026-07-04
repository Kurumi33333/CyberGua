#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

namespace CyberGua {

class DisplayDriver {
public:
    DisplayDriver();

    bool begin();
    TFT_eSprite& canvas();
    TFT_eSPI& tft();
    void clear(uint16_t color);
    void push();
    bool spriteReady() const;

private:
    TFT_eSPI tft_;
    TFT_eSprite sprite_;
    bool spriteReady_ = false;
};

}  // namespace CyberGua
