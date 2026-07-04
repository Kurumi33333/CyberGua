#include "ui.h"

namespace CyberGua::UI {

static constexpr uint16_t COLOR_BG = TFT_BLACK;
static constexpr uint16_t COLOR_MAIN = TFT_WHITE;
static constexpr uint16_t COLOR_MUTED = TFT_DARKGREY;
static constexpr uint16_t COLOR_ACCENT = TFT_CYAN;

static void drawLine(TFT_eSPI& tft, int x, int y, bool yang) {
    constexpr int w = 132;
    constexpr int h = 8;
    constexpr int r = 4;

    if (yang) {
        tft.fillRoundRect(x, y, w, h, r, COLOR_MAIN);
    } else {
        tft.fillRoundRect(x, y, 52, h, r, COLOR_MAIN);
        tft.fillRoundRect(x + 80, y, 52, h, r, COLOR_MAIN);
    }
}

void begin(TFT_eSPI& tft) {
    tft.init();
    tft.setRotation(1);
    tft.fillScreen(COLOR_BG);
    tft.setTextDatum(MC_DATUM);
}

void drawBoot(TFT_eSPI& tft) {
    tft.fillScreen(COLOR_BG);

    tft.setTextColor(COLOR_ACCENT, COLOR_BG);
    tft.drawString("CyberGua", 160, 70, 4);

    tft.setTextColor(COLOR_MUTED, COLOR_BG);
    tft.drawString("booting divination core...", 160, 104, 2);
}

void drawGua(TFT_eSPI& tft, const GuaResult& gua) {
    tft.fillScreen(COLOR_BG);

    tft.setTextColor(COLOR_ACCENT, COLOR_BG);
    tft.drawString("CyberGua", 160, 22, 4);

    tft.setTextColor(COLOR_MUTED, COLOR_BG);
    tft.drawString("ESP32-S3 Divination Terminal", 160, 48, 2);

    constexpr int x = 94;
    constexpr int baseY = 70;
    constexpr int gap = 14;

    for (int i = 0; i < 6; i++) {
        int y = baseY + (5 - i) * gap;
        bool yang = gua.lines[i] == LineType::Yang;
        drawLine(tft, x, y, yang);
    }

    tft.setTextColor(COLOR_MUTED, COLOR_BG);

    String upper = String("UPPER ") + guaName(gua.upperGua);
    String lower = String("LOWER ") + guaName(gua.lowerGua);

    tft.drawString(upper + " / " + lower, 160, 158, 2);
}

void drawFooter(TFT_eSPI& tft, const char* text) {
    tft.fillRect(0, 148, 320, 22, COLOR_BG);
    tft.setTextColor(COLOR_MUTED, COLOR_BG);
    tft.drawString(text, 160, 158, 2);
}

}
