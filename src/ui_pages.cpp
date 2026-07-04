#include "ui_pages.h"

#include <cstdio>

#include "config.h"
#include "gua_engine.h"
#include "ui_theme.h"

namespace CyberGua {

void UiPages::drawBoot(DisplayDriver& display) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);
    drawMatrixBackground(s, true);

    s.fillCircle(160, 84, 18, Theme::RED_ORANGE);
    s.fillCircle(160, 84, 10, Theme::GOLD);
    drawTitleBox(s, "CyberGua", "divination terminal");

    display.push();
}

void UiPages::drawTitle(DisplayDriver& display, PageId page) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);
    drawMatrixBackground(s, true);

    const char* subtitle = "BOOT=cast  SIDE=next";
    if (page == PageId::HuangliTitle) {
        drawTitleBox(s, "HUANGLI", subtitle);
    } else if (page == PageId::BaguaNatureTitle) {
        drawTitleBox(s, "BAGUA NATURE", subtitle);
    } else {
        drawTitleBox(s, "LIU YAO", subtitle);
    }

    display.push();
}

void UiPages::drawCasting(DisplayDriver& display) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);
    drawMatrixBackground(s, false);

    s.setTextDatum(MC_DATUM);
    s.setTextColor(Theme::GOLD, Theme::BG_BLACK);
    s.drawString("CASTING", 160, 64, 4);

    s.setTextColor(Theme::CYAN, Theme::BG_BLACK);
    s.drawString("locking entropy...", 160, 98, 2);

    s.drawCircle(160, 84, 54, Theme::RED_ORANGE);
    s.drawCircle(160, 84, 70, Theme::RED_ORANGE);

    display.push();
}

void UiPages::drawSummary(DisplayDriver& display, const GuaResult* result) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);
    drawTopStatus(s, "SUMMARY");

    if (result == nullptr) {
        s.setTextDatum(MC_DATUM);
        s.setTextColor(Theme::DARK_GREY, Theme::BG_BLACK);
        s.drawString("No result", 160, 84, 2);
        display.push();
        return;
    }

    char line[64];
    s.setTextDatum(MC_DATUM);
    s.setTextColor(Theme::GOLD, Theme::BG_BLACK);
    std::snprintf(line, sizeof(line), "%s / seed %08lX", castModeName(result->mode), static_cast<unsigned long>(result->seed));
    s.drawString(line, 160, 42, 2);

    s.setTextColor(Theme::RED_ORANGE, Theme::BG_BLACK);
    std::snprintf(line, sizeof(line), "MAIN %s-%s  M%02u", trigramName(result->upperTrigram), trigramName(result->lowerTrigram), result->mainHexagramIndex);
    s.drawString(line, 160, 72, 4);

    s.setTextColor(Theme::CYAN, Theme::BG_BLACK);
    std::snprintf(line, sizeof(line), "moving yao: %u / changed: %s", result->movingYao, result->hasChangingYao ? "yes" : "no");
    s.drawString(line, 160, 108, 2);

    s.setTextColor(Theme::DARK_GREY, Theme::BG_BLACK);
    s.drawString("BOOT=triple  SIDE=next", 160, 150, 2);

    display.push();
}

void UiPages::drawTripleGua(DisplayDriver& display, const GuaResult* result) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);
    drawTopStatus(s, "TRIPLE GUA");

    if (result == nullptr) {
        s.setTextDatum(MC_DATUM);
        s.setTextColor(Theme::DARK_GREY, Theme::BG_BLACK);
        s.drawString("No result", 160, 84, 2);
        display.push();
        return;
    }

    const int colW = 106;
    const char* titles[3] = {"MAIN", "HU", "CHG"};
    const YaoType* yaos[3] = {result->originalYaos, result->huYaos, result->changedYaos};
    const uint8_t labels[3] = {result->mainHexagramIndex, result->huHexagramIndex, result->changedHexagramIndex};

    for (int col = 0; col < 3; ++col) {
        const int x0 = col * colW;
        const int cx = x0 + colW / 2;

        s.setTextDatum(MC_DATUM);
        s.setTextColor(Theme::GOLD, Theme::BG_BLACK);
        s.drawString(titles[col], cx, 34, 2);

        drawHexagram(s, x0 + 22, 52, 62, 12, yaos[col]);

        char buf[20];
        std::snprintf(buf, sizeof(buf), "M%02u", labels[col]);
        s.setTextColor(col == 2 ? Theme::CYAN : Theme::RED_ORANGE, Theme::BG_BLACK);
        s.drawString(buf, cx, 146, 2);

        if (col > 0) {
            s.drawFastVLine(x0, 30, 126, Theme::PANEL);
        }
    }

    display.push();
}

void UiPages::drawDetail(DisplayDriver& display, const GuaResult* result, uint8_t detailPage) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);
    drawTopStatus(s, "DETAIL");

    s.setTextDatum(TL_DATUM);
    s.setTextColor(Theme::GOLD, Theme::BG_BLACK);
    char title[32];
    std::snprintf(title, sizeof(title), "Page %u/4", static_cast<unsigned>(detailPage + 1));
    s.drawString(title, 18, 34, 2);

    s.setTextColor(Theme::WHITE, Theme::BG_BLACK);
    if (result == nullptr) {
        s.drawString("No gua result.", 18, 62, 2);
    } else if (detailPage == 0) {
        s.drawString("Main gua judgment placeholder.", 18, 62, 2);
        s.drawString("Full Zhouyi text will be added in v0.6.", 18, 86, 2);
    } else if (detailPage == 1) {
        char buf[48];
        std::snprintf(buf, sizeof(buf), "Moving yao: %u", result->movingYao);
        s.drawString(buf, 18, 62, 2);
        s.drawString("Line text placeholder.", 18, 86, 2);
    } else if (detailPage == 2) {
        for (int i = 0; i < 6; ++i) {
            char buf[40];
            std::snprintf(buf, sizeof(buf), "Yao %d: %s%s", i + 1, isYang(result->originalYaos[i]) ? "Yang" : "Yin", isChanging(result->originalYaos[i]) ? " *" : "");
            s.drawString(buf, 18, 54 + i * 16, 2);
        }
    } else {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Mode: %s", castModeName(result->mode));
        s.drawString(buf, 18, 62, 2);
        std::snprintf(buf, sizeof(buf), "Seed: %08lX", static_cast<unsigned long>(result->seed));
        s.drawString(buf, 18, 86, 2);
        s.drawString("Time source: not calibrated", 18, 110, 2);
    }

    s.setTextDatum(MC_DATUM);
    s.setTextColor(Theme::DARK_GREY, Theme::BG_BLACK);
    s.drawString("BOOT=next detail  SIDE=next page", 160, 154, 2);

    display.push();
}

void UiPages::drawHistory(DisplayDriver& display) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);
    drawTopStatus(s, "HISTORY");

    s.setTextDatum(MC_DATUM);
    s.setTextColor(Theme::DARK_GREY, Theme::BG_BLACK);
    s.drawString("History storage reserved for v0.7", 160, 84, 2);
    s.drawString("BOOT=cast  SIDE=next", 160, 150, 2);

    display.push();
}

void UiPages::drawSettings(DisplayDriver& display) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);
    drawTopStatus(s, "SETTINGS");

    s.setTextDatum(TL_DATUM);
    s.setTextColor(Theme::WHITE, Theme::BG_BLACK);
    s.drawString("Mode: MeiHuaTime", 30, 54, 2);
    s.drawString("Time: not calibrated", 30, 78, 2);
    s.drawString("Brightness: fixed", 30, 102, 2);
    s.drawString("Buzzer: reserved", 30, 126, 2);

    display.push();
}

void UiPages::drawMatrixBackground(TFT_eSprite& s, bool clearCenter) {
    static const char* tokens[] = {
        "JIA", "YI", "BING", "DING", "WU", "JI", "GENG", "XIN", "REN", "GUI",
        "ZI", "CHOU", "YIN", "MAO", "CHEN", "SI", "WEI", "SHEN", "YOU", "XU", "HAI",
        "QIAN", "KUN", "ZHEN", "XUN", "KAN", "LI", "GEN", "DUI"
    };

    s.setTextDatum(TL_DATUM);
    s.setTextColor(Theme::RED_ORANGE, Theme::BG_BLACK);
    s.setTextFont(1);

    int index = 0;
    for (int y = 4; y < Config::SCREEN_HEIGHT; y += 12) {
        for (int x = 4; x < Config::SCREEN_WIDTH; x += 30) {
            if (clearCenter && x > 76 && x < 238 && y > 40 && y < 126) {
                ++index;
                continue;
            }
            s.drawString(tokens[index % (sizeof(tokens) / sizeof(tokens[0]))], x + ((y / 12) % 2) * 6, y, 1);
            ++index;
        }
    }
}

void UiPages::drawTitleBox(TFT_eSprite& s, const char* title, const char* subtitle) {
    s.fillRoundRect(70, 54, 180, 62, 10, Theme::BG_BLACK);
    s.drawRoundRect(70, 54, 180, 62, 10, Theme::RED_ORANGE);
    s.drawRoundRect(74, 58, 172, 54, 8, Theme::PANEL);

    s.setTextDatum(MC_DATUM);
    s.setTextColor(Theme::GOLD, Theme::BG_BLACK);
    s.drawString(title, 160, 76, 4);

    s.setTextColor(Theme::DARK_GREY, Theme::BG_BLACK);
    s.drawString(subtitle, 160, 102, 2);
}

void UiPages::drawGuaLine(TFT_eSprite& s, int x, int y, int width, YaoType yao, bool markChanging) {
    const int h = 6;
    const int r = 3;
    const uint16_t color = markChanging ? Theme::GOLD : Theme::WHITE;

    if (isYang(yao)) {
        s.fillRoundRect(x, y, width, h, r, color);
    } else {
        const int part = (width - 14) / 2;
        s.fillRoundRect(x, y, part, h, r, color);
        s.fillRoundRect(x + width - part, y, part, h, r, color);
    }

    if (markChanging) {
        s.fillCircle(x + width + 8, y + h / 2, 3, Theme::RED_ORANGE);
    }
}

void UiPages::drawHexagram(TFT_eSprite& s, int x, int y, int width, int gap, const YaoType* yaos) {
    for (int row = 0; row < 6; ++row) {
        const int yaoIndex = 5 - row;
        drawGuaLine(s, x, y + row * gap, width, yaos[yaoIndex], isChanging(yaos[yaoIndex]));
    }
}

void UiPages::drawTopStatus(TFT_eSprite& s, const char* title) {
    s.setTextDatum(TL_DATUM);
    s.setTextColor(Theme::GOLD, Theme::BG_BLACK);
    s.drawString(title, 10, 8, 2);
    s.drawFastHLine(8, 28, Config::SCREEN_WIDTH - 16, Theme::PANEL);
}

}  // namespace CyberGua
