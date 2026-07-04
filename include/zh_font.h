#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

namespace CyberGua::ZhFont {

static constexpr uint8_t GLYPH_WIDTH = 12;
static constexpr uint8_t GLYPH_HEIGHT = 12;
static constexpr uint8_t GLYPH_BYTES = 24;

void drawText(TFT_eSprite& sprite, const char* text, int x, int y, uint16_t color, uint8_t scale = 1);
void drawCenteredText(TFT_eSprite& sprite, const char* text, int centerX, int y, uint16_t color, uint8_t scale = 1);
int textWidth(const char* text, uint8_t scale = 1);

}  // namespace CyberGua::ZhFont
