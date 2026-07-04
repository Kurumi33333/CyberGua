#include "ui.h"

#include "gua_engine.h"
#include "ui_theme.h"

namespace CyberGua::UI {

static void drawLine(TFT_eSPI& tft, int x, int y, bool yang, bool changing) {
    constexpr int w = 132;
    constexpr int h = 8;
    constexpr int r = 4;
    const uint16_t color = changing ? Theme::GOLD : Theme::WHITE;

    if (yang) {
        tft.fillRoundRect(x, y, w, h, r, color);
    } else {
        tft.fillRoundRect(x, y, 52, h, r, color);
        tft.fillRoundRect(x + 80, y, 52, h, r, color);
    }

    if (changing) {
        tft.fillCircle(x + w + 10, y + h / 2, 4, Theme::RED_ORANGE);
    }
}

void begin(TFT_eSPI& tft) {
    tft.init();
    tft.setRotation(1);
    tft.fillScreen(Theme::BG_BLACK);
    tft.setTextDatum(MC_DATUM);
}

void drawBoot(TFT_eSPI& tft) {
    tft.fillScreen(Theme::BG_BLACK);
    tft.setTextColor(Theme::GOLD, Theme::BG_BLACK);
    tft.drawString("CyberGua", 160, 70, 4);
    tft.setTextColor(Theme::DARK_GREY, Theme::BG_BLACK);
    tft.drawString("booting...", 160, 104, 2);
}

void drawGua(TFT_eSPI& tft, const GuaResult& gua) {
    tft.fillScreen(Theme::BG_BLACK);

    tft.setTextColor(Theme::GOLD, Theme::BG_BLACK);
    tft.drawString("CyberGua", 160, 22, 4);

    constexpr int x = 94;
    constexpr int baseY = 70;
    constexpr int gap = 14;

    for (int i = 0; i < 6; ++i) {
        const int y = baseY + (5 - i) * gap;
        drawLine(tft, x, y, isYang(gua.originalYaos[i]), isChanging(gua.originalYaos[i]));
    }

    tft.setTextColor(Theme::DARK_GREY, Theme::BG_BLACK);
    String line = String("UPPER ") + trigramName(gua.upperTrigram) + " / LOWER " + trigramName(gua.lowerTrigram);
    tft.drawString(line, 160, 158, 2);
}

void drawFooter(TFT_eSPI& tft, const char* text) {
    tft.fillRect(0, 148, 320, 22, Theme::BG_BLACK);
    tft.setTextColor(Theme::DARK_GREY, Theme::BG_BLACK);
    tft.drawString(text, 160, 158, 2);
}

}  // namespace CyberGua::UI
