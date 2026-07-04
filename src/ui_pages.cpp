#include "ui_pages.h"

#include <U8g2_for_TFT_eSPI.h>
#include <cstdio>

#include "config.h"
#include "gua_engine.h"
#include "ui_theme.h"

namespace CyberGua {

namespace {

U8g2_for_TFT_eSPI zh;
bool zhReady = false;

const char* zhMode(CastMode mode) {
    switch (mode) {
        case CastMode::MeiHuaTime: return "梅花时间";
        case CastMode::CoinLiuYao: return "铜钱六爻";
        case CastMode::YarrowSim: return "蓍草模拟";
        default: return "未知";
    }
}

const char* zhTrigram(uint8_t meiHuaNumber) {
    switch (meiHuaNumber) {
        case 1: return "乾";
        case 2: return "兑";
        case 3: return "离";
        case 4: return "震";
        case 5: return "巽";
        case 6: return "坎";
        case 7: return "艮";
        case 8: return "坤";
        default: return "?";
    }
}

void beginZh(TFT_eSPI& tft, uint16_t color) {
    if (!zhReady) {
        zh.begin(tft);
        zhReady = true;
    }
    zh.setFont(u8g2_font_wqy12_t_gb2312);
    zh.setFontMode(1);
    zh.setFontDirection(0);
    zh.setForegroundColor(color);
    zh.setBackgroundColor(Theme::BG_BLACK);
}

void drawZh(TFT_eSPI& tft, const char* text, int x, int y, uint16_t color) {
    beginZh(tft, color);
    zh.setCursor(x, y + 12);
    zh.print(text);
}

void drawZhCenter(TFT_eSPI& tft, const char* text, int centerX, int y, uint16_t color) {
    beginZh(tft, color);
    const int w = zh.getUTF8Width(text);
    zh.setCursor(centerX - w / 2, y + 12);
    zh.print(text);
}

void drawMatrixText(TFT_eSPI& tft, bool clearCenter) {
    static const char* tokens[] = {
        "甲", "乙", "丙", "丁", "戊", "己", "庚", "辛", "壬", "癸",
        "子", "丑", "寅", "卯", "辰", "巳", "午", "未", "申", "酉", "戌", "亥",
        "乾", "坤", "震", "巽", "坎", "离", "艮", "兑"
    };

    int index = 0;
    for (int y = 4; y < Config::SCREEN_HEIGHT; y += 14) {
        for (int x = 4; x < Config::SCREEN_WIDTH; x += 20) {
            if (clearCenter && x > 66 && x < 250 && y > 38 && y < 124) {
                ++index;
                continue;
            }
            drawZh(tft, tokens[index % (sizeof(tokens) / sizeof(tokens[0]))], x + ((y / 14) % 2) * 5, y, Theme::RED_ORANGE);
            ++index;
        }
    }
}

void drawTitleBoxDirect(TFT_eSPI& tft, const char* title, const char* subtitle) {
    tft.fillRoundRect(60, 50, 200, 70, 10, Theme::BG_BLACK);
    tft.drawRoundRect(60, 50, 200, 70, 10, Theme::RED_ORANGE);
    tft.drawRoundRect(64, 54, 192, 62, 8, Theme::PANEL);
    drawZhCenter(tft, title, 160, 66, Theme::GOLD);
    drawZhCenter(tft, subtitle, 160, 96, Theme::DARK_GREY);
}

void drawTopStatusDirect(TFT_eSPI& tft, const char* title) {
    drawZh(tft, title, 10, 8, Theme::GOLD);
    tft.drawFastHLine(8, 28, Config::SCREEN_WIDTH - 16, Theme::PANEL);
}

}  // namespace

void UiPages::drawBoot(DisplayDriver& display) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);
    display.push();

    TFT_eSPI& tft = display.tft();
    drawMatrixText(tft, true);
    tft.fillCircle(160, 84, 18, Theme::RED_ORANGE);
    tft.fillCircle(160, 84, 10, Theme::GOLD);
    drawTitleBoxDirect(tft, "赛博起卦器", "赛博道教法器终端");
}

void UiPages::drawTitle(DisplayDriver& display, PageId page) {
    display.clear(Theme::BG_BLACK);
    display.push();

    TFT_eSPI& tft = display.tft();
    drawMatrixText(tft, true);

    const char* subtitle = "确认起卦  侧键切换";
    if (page == PageId::HuangliTitle) {
        drawTitleBoxDirect(tft, "黄历", subtitle);
    } else if (page == PageId::BaguaNatureTitle) {
        drawTitleBoxDirect(tft, "八卦自然", subtitle);
    } else {
        drawTitleBoxDirect(tft, "六爻", subtitle);
    }
}

void UiPages::drawCasting(DisplayDriver& display) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);
    s.drawCircle(160, 84, 54, Theme::RED_ORANGE);
    s.drawCircle(160, 84, 70, Theme::RED_ORANGE);
    display.push();

    TFT_eSPI& tft = display.tft();
    drawMatrixText(tft, false);
    drawZhCenter(tft, "起卦中", 160, 60, Theme::GOLD);
    drawZhCenter(tft, "锁定随机源", 160, 94, Theme::CYAN);
}

void UiPages::drawSummary(DisplayDriver& display, const GuaResult* result) {
    display.clear(Theme::BG_BLACK);
    display.push();

    TFT_eSPI& tft = display.tft();
    drawTopStatusDirect(tft, "摘要");

    if (result == nullptr) {
        drawZhCenter(tft, "无起卦结果", 160, 78, Theme::DARK_GREY);
        return;
    }

    char line[80];
    std::snprintf(line, sizeof(line), "%s  种子%08lX", zhMode(result->mode), static_cast<unsigned long>(result->seed));
    drawZhCenter(tft, line, 160, 38, Theme::GOLD);

    std::snprintf(line, sizeof(line), "主卦 %s%s  M%02u", zhTrigram(result->upperTrigram), zhTrigram(result->lowerTrigram), result->mainHexagramIndex);
    drawZhCenter(tft, line, 160, 68, Theme::RED_ORANGE);

    std::snprintf(line, sizeof(line), "动爻 %u   %s", result->movingYao, result->hasChangingYao ? "有变爻" : "无变爻");
    drawZhCenter(tft, line, 160, 102, Theme::CYAN);

    drawZhCenter(tft, "确认查看三卦  侧键切换", 160, 144, Theme::DARK_GREY);
}

void UiPages::drawTripleGua(DisplayDriver& display, const GuaResult* result) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);

    if (result != nullptr) {
        const int colW = 106;
        const YaoType* yaos[3] = {result->originalYaos, result->huYaos, result->changedYaos};
        for (int col = 0; col < 3; ++col) {
            const int x0 = col * colW;
            drawHexagram(s, x0 + 22, 52, 62, 12, yaos[col]);
            if (col > 0) {
                s.drawFastVLine(x0, 30, 126, Theme::PANEL);
            }
        }
    }

    display.push();

    TFT_eSPI& tft = display.tft();
    drawTopStatusDirect(tft, "三卦");

    if (result == nullptr) {
        drawZhCenter(tft, "无起卦结果", 160, 78, Theme::DARK_GREY);
        return;
    }

    const int colW = 106;
    const char* titles[3] = {"主卦", "互卦", "变卦"};
    const uint8_t labels[3] = {result->mainHexagramIndex, result->huHexagramIndex, result->changedHexagramIndex};

    for (int col = 0; col < 3; ++col) {
        const int x0 = col * colW;
        const int cx = x0 + colW / 2;
        drawZhCenter(tft, titles[col], cx, 32, Theme::GOLD);

        char buf[16];
        std::snprintf(buf, sizeof(buf), "M%02u", labels[col]);
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(col == 2 ? Theme::CYAN : Theme::RED_ORANGE, Theme::BG_BLACK);
        tft.drawString(buf, cx, 146, 2);
    }
}

void UiPages::drawDetail(DisplayDriver& display, const GuaResult* result, uint8_t detailPage) {
    display.clear(Theme::BG_BLACK);
    display.push();

    TFT_eSPI& tft = display.tft();
    drawTopStatusDirect(tft, "详情");

    char title[32];
    std::snprintf(title, sizeof(title), "第%u页", static_cast<unsigned>(detailPage + 1));
    drawZh(tft, title, 18, 34, Theme::GOLD);

    if (result == nullptr) {
        drawZh(tft, "无起卦结果", 18, 62, Theme::WHITE);
    } else if (detailPage == 0) {
        drawZh(tft, "主卦卦辞预留", 18, 62, Theme::WHITE);
        drawZh(tft, "后续加入周易正文", 18, 86, Theme::DARK_GREY);
    } else if (detailPage == 1) {
        char buf[48];
        std::snprintf(buf, sizeof(buf), "动爻 %u", result->movingYao);
        drawZh(tft, buf, 18, 62, Theme::WHITE);
        drawZh(tft, "爻辞预留", 18, 86, Theme::DARK_GREY);
    } else if (detailPage == 2) {
        static const char* yaoNames[6] = {"初爻", "二爻", "三爻", "四爻", "五爻", "上爻"};
        for (int i = 0; i < 6; ++i) {
            char buf[40];
            std::snprintf(buf, sizeof(buf), "%s %s%s", yaoNames[i], isYang(result->originalYaos[i]) ? "阳" : "阴", isChanging(result->originalYaos[i]) ? " 变" : "");
            drawZh(tft, buf, 18, 48 + i * 16, Theme::WHITE);
        }
    } else {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "模式 %s", zhMode(result->mode));
        drawZh(tft, buf, 18, 62, Theme::WHITE);
        std::snprintf(buf, sizeof(buf), "种子 %08lX", static_cast<unsigned long>(result->seed));
        drawZh(tft, buf, 18, 86, Theme::WHITE);
        drawZh(tft, "时间未校准", 18, 110, Theme::CYAN);
    }

    drawZhCenter(tft, "确认下页  侧键切换", 160, 146, Theme::DARK_GREY);
}

void UiPages::drawHistory(DisplayDriver& display) {
    display.clear(Theme::BG_BLACK);
    display.push();

    TFT_eSPI& tft = display.tft();
    drawTopStatusDirect(tft, "历史");
    drawZhCenter(tft, "历史记录预留", 160, 78, Theme::DARK_GREY);
    drawZhCenter(tft, "确认起卦  侧键切换", 160, 144, Theme::DARK_GREY);
}

void UiPages::drawSettings(DisplayDriver& display) {
    display.clear(Theme::BG_BLACK);
    display.push();

    TFT_eSPI& tft = display.tft();
    drawTopStatusDirect(tft, "设置");
    drawZh(tft, "模式 梅花时间", 30, 54, Theme::WHITE);
    drawZh(tft, "时间 未校准", 30, 78, Theme::WHITE);
    drawZh(tft, "亮度 固定", 30, 102, Theme::WHITE);
    drawZh(tft, "蜂鸣器 预留", 30, 126, Theme::WHITE);
}

void UiPages::drawMatrixBackground(TFT_eSprite& s, bool clearCenter) {
    (void)clearCenter;
    for (int y = 4; y < Config::SCREEN_HEIGHT; y += 14) {
        for (int x = 4; x < Config::SCREEN_WIDTH; x += 20) {
            s.drawPixel(x, y, Theme::RED_ORANGE);
        }
    }
}

void UiPages::drawTitleBox(TFT_eSprite& s, const char* title, const char* subtitle) {
    (void)title;
    (void)subtitle;
    s.fillRoundRect(60, 50, 200, 70, 10, Theme::BG_BLACK);
    s.drawRoundRect(60, 50, 200, 70, 10, Theme::RED_ORANGE);
    s.drawRoundRect(64, 54, 192, 62, 8, Theme::PANEL);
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
    (void)title;
    s.drawFastHLine(8, 28, Config::SCREEN_WIDTH - 16, Theme::PANEL);
}

}  // namespace CyberGua
