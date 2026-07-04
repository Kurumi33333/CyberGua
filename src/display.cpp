#include "display.h"

#include "config.h"
#include "pins.h"
#include "ui_theme.h"

namespace CyberGua {

DisplayDriver::DisplayDriver()
    : tft_(), sprite_(&tft_) {}

bool DisplayDriver::begin() {
    pinMode(Pins::POWER_ON, OUTPUT);
    digitalWrite(Pins::POWER_ON, HIGH);

#ifdef TFT_BL
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);
#endif

    tft_.init();
    tft_.setRotation(Config::SCREEN_ROTATION);
    tft_.fillScreen(Theme::BG_BLACK);

    sprite_.setColorDepth(16);
    spriteReady_ = sprite_.createSprite(Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT) != nullptr;
    sprite_.setTextDatum(MC_DATUM);
    sprite_.setTextFont(2);

    Serial.print("[UI] display initialized sprite=");
    Serial.println(spriteReady_ ? "ok" : "failed");

    return spriteReady_;
}

TFT_eSprite& DisplayDriver::canvas() {
    return sprite_;
}

TFT_eSPI& DisplayDriver::tft() {
    return tft_;
}

void DisplayDriver::clear(uint16_t color) {
    sprite_.fillSprite(color);
}

void DisplayDriver::push() {
    if (spriteReady_) {
        sprite_.pushSprite(0, 0);
    }
}

bool DisplayDriver::spriteReady() const {
    return spriteReady_;
}

}  // namespace CyberGua
