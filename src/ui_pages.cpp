#include "ui_pages.h"

#include <U8g2_for_TFT_eSPI.h>
#include <cstdio>

#include "animation_tokens.h"
#include "config.h"
#include "ganzhi_clock.h"
#include "gua_engine.h"
#include "time_service.h"
#include "ui_layout_tokens.h"
#include "ui_theme.h"

namespace CyberGua {

namespace {

U8g2_for_TFT_eSPI zh;
bool zhReady = false;

uint16_t progress255(uint32_t elapsedMs, uint32_t totalMs) {
    if (totalMs == 0 || elapsedMs >= totalMs) {
        return Animation::ProgressMax;
    }
    return static_cast<uint16_t>((elapsedMs * Animation::ProgressMax) / totalMs);
}

uint16_t motorEase(uint16_t progress) {
    const float x = static_cast<float>(progress) / static_cast<float>(Animation::ProgressMax);
    const float shifted = x - 1.0f;
    const float eased = 1.0f + shifted * shifted * shifted * 1.35f + shifted * shifted * 0.35f;
    if (eased <= 0.0f) {
        return 0;
    }
    if (eased >= 1.0f) {
        return Animation::ProgressMax;
    }
    return static_cast<uint16_t>(eased * Animation::ProgressMax);
}

const char* zhPageTitle(PageId page) {
    switch (page) {
        case PageId::HuangliTitle: return "黄历";
        case PageId::BaguaNatureTitle: return "八卦自然";
        case PageId::LiuYaoTitle: return "六爻";
        case PageId::Summary: return "摘要";
        case PageId::TripleGua: return "三卦";
        case PageId::Detail: return "详情";
        case PageId::History: return "历史";
        case PageId::Settings: return "设置";
        case PageId::Casting: return "起卦";
        default: return "CyberGua";
    }
}

const char* zhMode(CastMode mode) {
    switch (mode) {
        case CastMode::MeiHuaTime: return "梅花时间";
        case CastMode::CoinLiuYao: return "铜钱六爻";
        case CastMode::DigitalRitual: return "数字六爻";
        case CastMode::YarrowSim: return "蓍草模拟";
        default: return "未知";
    }
}

const char* zhTimeStatus(TimeStatus status) {
    switch (status) {
        case TimeStatus::ValidManual: return "手动校准";
        case TimeStatus::ValidNvsBase: return "基准时间";
        case TimeStatus::ValidNtp: return "网络校准";
        case TimeStatus::FallbackCompileTime: return "时间未校准";
        case TimeStatus::Invalid: return "时间未校准";
        default: return "时间未知";
    }
}

const char* zhNetworkStatus(NetworkStatus status) {
    switch (status) {
        case NetworkStatus::NoCredentials: return "未配置";
        case NetworkStatus::Ready: return "已配置";
        case NetworkStatus::WifiConnecting: return "连接中";
        case NetworkStatus::WifiConnected: return "已联网";
        case NetworkStatus::WifiFailed: return "联网失败";
        case NetworkStatus::NtpSynced: return "校时成功";
        case NetworkStatus::NtpFailed: return "校时失败";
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

void beginZhWithFont(TFT_eSPI& tft, uint16_t color, const uint8_t* font) {
    if (!zhReady) {
        zh.begin(tft);
        zhReady = true;
    }
    zh.setFont(font);
    zh.setFontMode(1);
    zh.setFontDirection(0);
    zh.setForegroundColor(color);
    zh.setBackgroundColor(Theme::BG_BLACK);
}

void beginZh(TFT_eSPI& tft, uint16_t color) {
    beginZhWithFont(tft, color, u8g2_font_wqy12_t_gb2312);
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

int zhTitleWidth(TFT_eSPI& tft, const char* text) {
    beginZhWithFont(tft, Theme::GOLD, u8g2_font_wqy16_t_gb2312);
    return zh.getUTF8Width(text);
}

void drawZhTitleCenter(TFT_eSPI& tft, const char* text, int centerX, int y, uint16_t color) {
    beginZhWithFont(tft, color, u8g2_font_wqy16_t_gb2312);
    const int w = zh.getUTF8Width(text);
    zh.setCursor(centerX - w / 2, y + 16);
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

uint16_t titleMatrixColor(int index) {
    return index % 5 == 0 ? Theme::GOLD : Theme::RED_ORANGE;
}

void drawTitleMatrixText(TFT_eSPI& tft) {
    static const char* tokens[] = {
        "甲", "乙", "丙", "丁", "戊", "己", "庚", "辛", "壬", "癸",
        "子", "丑", "寅", "卯", "辰", "巳", "午", "未", "申", "酉", "戌", "亥",
        "乾", "坤", "震", "巽", "坎", "离", "艮", "兑"
    };

    int index = 0;
    for (int y = Layout::TITLE_MATRIX_Y_START; y < Config::SCREEN_HEIGHT; y += Layout::TITLE_MATRIX_CELL_H) {
        const int rowShift = ((y / Layout::TITLE_MATRIX_CELL_H) % 2) * Layout::TITLE_MATRIX_ROW_OFFSET;
        for (int x = Layout::TITLE_MATRIX_X_START; x < Config::SCREEN_WIDTH; x += Layout::TITLE_MATRIX_CELL_W) {
            drawZh(
                tft,
                tokens[index % (sizeof(tokens) / sizeof(tokens[0]))],
                x + rowShift,
                y,
                titleMatrixColor(index)
            );
            ++index;
        }
    }
}

void drawTitleFrame(TFT_eSPI& tft) {
    tft.drawRect(
        Layout::TITLE_FRAME_INSET,
        Layout::TITLE_FRAME_INSET,
        Config::SCREEN_WIDTH - Layout::TITLE_FRAME_INSET * 2,
        Config::SCREEN_HEIGHT - Layout::TITLE_FRAME_INSET * 2,
        Theme::RED_ORANGE
    );
    tft.drawRect(
        Layout::TITLE_FRAME_INNER_INSET,
        Layout::TITLE_FRAME_INNER_INSET,
        Config::SCREEN_WIDTH - Layout::TITLE_FRAME_INNER_INSET * 2,
        Config::SCREEN_HEIGHT - Layout::TITLE_FRAME_INNER_INSET * 2,
        Theme::PANEL
    );
}

void drawReferenceTitleDirect(TFT_eSPI& tft, const char* title) {
    drawTitleMatrixText(tft);
    drawTitleFrame(tft);

    const int titleW = zhTitleWidth(tft, title);
    const int boxW = titleW + Layout::TITLE_BOX_PAD_X * 2 < Layout::TITLE_BOX_MIN_W ?
        Layout::TITLE_BOX_MIN_W :
        titleW + Layout::TITLE_BOX_PAD_X * 2;
    const int boxX = (Config::SCREEN_WIDTH - boxW) / 2;

    tft.fillRect(boxX, Layout::TITLE_BOX_Y, boxW, Layout::TITLE_BOX_H, Theme::BG_BLACK);
    tft.drawRect(boxX, Layout::TITLE_BOX_Y, boxW, Layout::TITLE_BOX_H, Theme::RED_ORANGE);
    tft.drawRect(
        boxX + Layout::TITLE_BOX_INNER_INSET,
        Layout::TITLE_BOX_Y + Layout::TITLE_BOX_INNER_INSET,
        boxW - Layout::TITLE_BOX_INNER_INSET * 2,
        Layout::TITLE_BOX_H - Layout::TITLE_BOX_INNER_INSET * 2,
        Theme::PANEL
    );

    drawZhTitleCenter(
        tft,
        title,
        Config::SCREEN_WIDTH / 2 + Layout::TITLE_TEXT_SHADOW_OFFSET,
        Layout::TITLE_TEXT_Y + Layout::TITLE_TEXT_SHADOW_OFFSET,
        Theme::RED_ORANGE
    );
    drawZhTitleCenter(tft, title, Config::SCREEN_WIDTH / 2, Layout::TITLE_TEXT_Y, Theme::GOLD);
}

void drawTitleBoxDirect(TFT_eSPI& tft, const char* title, const char* subtitle) {
    tft.fillRoundRect(60, 50, 200, 70, 10, Theme::BG_BLACK);
    tft.drawRoundRect(60, 50, 200, 70, 10, Theme::RED_ORANGE);
    tft.drawRoundRect(64, 54, 192, 62, 8, Theme::PANEL);
    drawZhCenter(tft, title, 160, 66, Theme::GOLD);
    if (subtitle != nullptr && subtitle[0] != '\0') {
        drawZhCenter(tft, subtitle, 160, 96, Theme::DARK_GREY);
    }
}

void drawTransitionTitleDirect(TFT_eSPI& tft, const char* title) {
    tft.fillRoundRect(
        Layout::TRANSITION_BOX_X,
        Layout::TRANSITION_BOX_Y,
        Layout::TRANSITION_BOX_W,
        Layout::TRANSITION_BOX_H,
        Layout::TRANSITION_BOX_RADIUS,
        Theme::BG_BLACK
    );
    tft.drawRoundRect(
        Layout::TRANSITION_BOX_X,
        Layout::TRANSITION_BOX_Y,
        Layout::TRANSITION_BOX_W,
        Layout::TRANSITION_BOX_H,
        Layout::TRANSITION_BOX_RADIUS,
        Theme::RED_ORANGE
    );
    drawZhCenter(tft, title, Config::SCREEN_WIDTH / 2, Layout::TRANSITION_TITLE_Y, Theme::GOLD);
}

void drawTopStatusDirect(TFT_eSPI& tft, const char* title) {
    drawZh(tft, title, 10, 8, Theme::GOLD);
    tft.drawFastHLine(8, 28, Config::SCREEN_WIDTH - 16, Theme::PANEL);
}

uint8_t utf8CharBytes(unsigned char first) {
    if ((first & 0x80) == 0) {
        return 1;
    }
    if ((first & 0xE0) == 0xC0) {
        return 2;
    }
    if ((first & 0xF0) == 0xE0) {
        return 3;
    }
    if ((first & 0xF8) == 0xF0) {
        return 4;
    }
    return 1;
}

uint8_t utf8GlyphCount(const char* text) {
    uint8_t count = 0;
    for (uint8_t i = 0; text[i] != '\0';) {
        i = static_cast<uint8_t>(i + utf8CharBytes(static_cast<unsigned char>(text[i])));
        ++count;
    }
    return count;
}

void drawZhPrefix(TFT_eSPI& tft, const char* text, uint8_t glyphCount, int x, int y, uint16_t color) {
    char buffer[Animation::Utf8PrefixBufferSize];
    uint8_t src = 0;
    uint8_t dst = 0;
    uint8_t glyph = 0;
    while (text[src] != '\0' && glyph < glyphCount && dst < sizeof(buffer) - 1) {
        const uint8_t bytes = utf8CharBytes(static_cast<unsigned char>(text[src]));
        for (uint8_t i = 0; i < bytes && text[src] != '\0' && dst < sizeof(buffer) - 1; ++i) {
            buffer[dst++] = text[src++];
        }
        ++glyph;
    }
    buffer[dst] = '\0';
    drawZh(tft, buffer, x, y, color);
}

void drawZhPrefixWithFont(
    TFT_eSPI& tft,
    const char* text,
    uint8_t glyphCount,
    int x,
    int y,
    uint16_t color,
    const uint8_t* font,
    int baselineOffset
) {
    char buffer[Animation::Utf8PrefixBufferSize];
    uint8_t src = 0;
    uint8_t dst = 0;
    uint8_t glyph = 0;
    while (text[src] != '\0' && glyph < glyphCount && dst < sizeof(buffer) - 1) {
        const uint8_t bytes = utf8CharBytes(static_cast<unsigned char>(text[src]));
        for (uint8_t i = 0; i < bytes && text[src] != '\0' && dst < sizeof(buffer) - 1; ++i) {
            buffer[dst++] = text[src++];
        }
        ++glyph;
    }
    buffer[dst] = '\0';

    beginZhWithFont(tft, color, font);
    zh.setCursor(x, y + baselineOffset);
    zh.print(buffer);
}

void drawRightButtonHints(TFT_eSPI& tft, const char* topText, const char* bottomText) {
    tft.fillRoundRect(Layout::RIGHT_HINT_X, Layout::RIGHT_HINT_TOP_Y, Layout::RIGHT_HINT_W, Layout::RIGHT_HINT_H, Layout::RIGHT_HINT_RADIUS, Theme::BG_BLACK);
    tft.drawRoundRect(Layout::RIGHT_HINT_X, Layout::RIGHT_HINT_TOP_Y, Layout::RIGHT_HINT_W, Layout::RIGHT_HINT_H, Layout::RIGHT_HINT_RADIUS, Theme::PANEL);
    drawZhCenter(tft, topText, Layout::RIGHT_HINT_X + Layout::RIGHT_HINT_W / 2, Layout::RIGHT_HINT_TOP_Y + 5, Theme::DARK_GREY);

    tft.fillRoundRect(Layout::RIGHT_HINT_X, Layout::RIGHT_HINT_BOTTOM_Y, Layout::RIGHT_HINT_W, Layout::RIGHT_HINT_H, Layout::RIGHT_HINT_RADIUS, Theme::BG_BLACK);
    tft.drawRoundRect(Layout::RIGHT_HINT_X, Layout::RIGHT_HINT_BOTTOM_Y, Layout::RIGHT_HINT_W, Layout::RIGHT_HINT_H, Layout::RIGHT_HINT_RADIUS, Theme::PANEL);
    drawZhCenter(tft, bottomText, Layout::RIGHT_HINT_X + Layout::RIGHT_HINT_W / 2, Layout::RIGHT_HINT_BOTTOM_Y + 5, Theme::DARK_GREY);
}

void drawMatrixSpread(TFT_eSprite& s, uint16_t progress, bool clearCenter) {
    static constexpr int CENTER_X = Config::SCREEN_WIDTH / 2;
    static constexpr int CENTER_Y = Config::SCREEN_HEIGHT / 2;

    const int radius = (Animation::MatrixMaxRadius * progress) / Animation::ProgressMax;
    int index = 0;
    for (int y = 4; y < Config::SCREEN_HEIGHT; y += Animation::MatrixCellH) {
        for (int x = 4; x < Config::SCREEN_WIDTH; x += Animation::MatrixCellW) {
            if (clearCenter &&
                x > Layout::MATRIX_CLEAR_LEFT &&
                x < Layout::MATRIX_CLEAR_RIGHT &&
                y > Layout::MATRIX_CLEAR_TOP &&
                y < Layout::MATRIX_CLEAR_BOTTOM) {
                ++index;
                continue;
            }
            const int dx = x - CENTER_X;
            const int dy = y - CENTER_Y;
            if (dx * dx + dy * dy <= radius * radius) {
                const int shift = ((y / Animation::MatrixCellH) % 2) * Layout::MATRIX_ROW_OFFSET;
                const int px = x + shift;
                s.drawPixel(px, y, Theme::RED_ORANGE);
                s.drawFastHLine(
                    px,
                    y + Layout::MATRIX_STROKE_Y_OFFSET,
                    Layout::MATRIX_STROKE_MIN_W + (index % Layout::MATRIX_STROKE_W_VARIANTS) * Layout::MATRIX_STROKE_W_STEP,
                    Theme::RED_ORANGE
                );
            }
            ++index;
        }
    }
}

void drawRitualRings(TFT_eSprite& s, uint16_t progress) {
    static constexpr int CENTER_X = Config::SCREEN_WIDTH / 2;
    static constexpr int CENTER_Y = Config::SCREEN_HEIGHT / 2;

    const int core = Animation::RitualCoreBaseRadius + (Animation::RitualCoreMaxRadius * progress) / Animation::ProgressMax;
    s.fillCircle(CENTER_X, CENTER_Y, core, Theme::RED_ORANGE);
    s.fillCircle(CENTER_X, CENTER_Y, core / 2, Theme::GOLD);

    for (uint8_t i = 0; i < Animation::RippleRingCount; ++i) {
        const uint16_t ringProgress = progress > i * Animation::RippleProgressStagger ? progress - i * Animation::RippleProgressStagger : 0;
        if (ringProgress == 0) {
            continue;
        }
        const int radius = Animation::RippleRadiusBase + (ringProgress * Animation::RippleRadiusStep) / Animation::ProgressMax;
        s.drawCircle(CENTER_X, CENTER_Y, radius, i == 0 ? Theme::GOLD : Theme::RED_ORANGE);
    }
}

void drawCastingTypewriter(TFT_eSPI& tft, const GuaResult* result, uint8_t visibleGlyphs) {
    if (result == nullptr) {
        drawZhTitleCenter(tft, "正在起卦", Config::SCREEN_WIDTH / 2, Layout::CASTING_TEXT_FIRST_Y, Theme::GOLD);
        return;
    }

    char lines[Animation::CastingTypewriterLineCount][Animation::CastingTypewriterLineBufferSize];
    char year[8];
    char month[8];
    char day[8];
    char hour[8];
    formatGanzhiPair(result->ganzhi.year, year, sizeof(year));
    formatGanzhiPair(result->ganzhi.month, month, sizeof(month));
    formatGanzhiPair(result->ganzhi.day, day, sizeof(day));
    formatGanzhiPair(result->ganzhi.hour, hour, sizeof(hour));
    std::snprintf(lines[0], sizeof(lines[0]), "%s年%s月%s日%s时", year, month, day, hour);
    std::snprintf(
        lines[1],
        sizeof(lines[1]),
        "%s%s%s %s%s",
        trigramNature(result->upperTrigram),
        trigramNature(result->lowerTrigram),
        hexagramName(result->mainHexagramIndex),
        trigramName(result->upperTrigram),
        trigramName(result->lowerTrigram)
    );
    std::snprintf(lines[2], sizeof(lines[2]), "%s", result->hasChangingYao ? "有变爻" : "无变爻");

    uint8_t remaining = visibleGlyphs;
    for (uint8_t i = 0; i < Animation::CastingTypewriterLineCount; ++i) {
        const uint8_t lineGlyphs = utf8GlyphCount(lines[i]);
        const uint8_t shown = remaining > lineGlyphs ? lineGlyphs : remaining;
        if (shown > 0) {
            const uint16_t color = i == 0 ? Theme::GOLD : i == 1 ? Theme::RED_ORANGE : Theme::CYAN;
            if (i != 2) {
                drawZhPrefixWithFont(
                    tft,
                    lines[i],
                    shown,
                    Layout::CASTING_TEXT_X + Layout::CASTING_TEXT_SHADOW_OFFSET,
                    Layout::CASTING_TEXT_FIRST_Y + i * Layout::CASTING_TEXT_LINE_GAP + Layout::CASTING_TEXT_SHADOW_OFFSET,
                    Theme::RED_ORANGE,
                    u8g2_font_wqy16_t_gb2312,
                    16
                );
            }
            drawZhPrefixWithFont(
                tft,
                lines[i],
                shown,
                Layout::CASTING_TEXT_X,
                Layout::CASTING_TEXT_FIRST_Y + i * Layout::CASTING_TEXT_LINE_GAP,
                color,
                u8g2_font_wqy16_t_gb2312,
                16
            );
            if (shown == lineGlyphs &&
                (result->timeStatus == TimeStatus::FallbackCompileTime || result->timeStatus == TimeStatus::Invalid) &&
                i == 2) {
                drawZh(
                    tft,
                    "时间未校准",
                    Layout::CASTING_TEXT_X,
                    Layout::CASTING_TEXT_FIRST_Y + (i + 1) * Layout::CASTING_TEXT_LINE_GAP,
                    Theme::DARK_GREY
                );
            }
        }
        if (remaining > lineGlyphs) {
            remaining = static_cast<uint8_t>(remaining - lineGlyphs);
        } else {
            remaining = 0;
        }
    }
}

}  // namespace

void UiPages::drawBootFrame(DisplayDriver& display, uint32_t elapsedMs) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);

    const uint16_t p = motorEase(progress255(elapsedMs, Animation::RitualIntroMs));
    drawMatrixSpread(s, p, true);
    drawRitualRings(s, p);
    if (p > Animation::RitualTitleBoxAppearProgress) {
        drawTitleBox(s, "", "");
    }
    display.push();

    if (p > Animation::RitualTitleTextAppearProgress) {
        TFT_eSPI& tft = display.tft();
        drawZhCenter(tft, "赛博起卦器", 160, 66, Theme::GOLD);
        drawZhCenter(tft, "赛博道教法器终端", 160, 96, Theme::DARK_GREY);
    }
}

void UiPages::drawPageTransitionFrame(DisplayDriver& display, PageId targetPage, uint32_t elapsedMs) {
    (void)elapsedMs;
    display.clear(Theme::BG_BLACK);
    display.push();

    TFT_eSPI& tft = display.tft();
    drawReferenceTitleDirect(tft, zhPageTitle(targetPage));
}

void UiPages::drawCastingFrame(DisplayDriver& display, const GuaResult* result, uint32_t elapsedMs) {
    display.clear(Theme::BG_BLACK);
    display.push();

    drawCastingTypewriter(display.tft(), result, static_cast<uint8_t>(elapsedMs / Animation::TypewriterStepMs));
}

void UiPages::drawTripleGuaFrame(DisplayDriver& display, const GuaResult* result, uint32_t elapsedMs) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);
    drawTopStatus(s, "三卦");

    if (result != nullptr) {
        const YaoType* yaos[3] = {result->originalYaos, result->huYaos, result->changedYaos};
        for (int col = 0; col < 3; ++col) {
            if (elapsedMs < static_cast<uint32_t>(col) * Animation::TripleGuaStaggerMs) {
                continue;
            }
            const int x0 = col * Layout::TRIPLE_COLUMN_W;
            if (col > 0) {
                s.drawFastVLine(x0, Layout::TRIPLE_DIVIDER_Y, Layout::TRIPLE_DIVIDER_H, Theme::PANEL);
            }
            drawHexagram(
                s,
                x0 + Layout::TRIPLE_HEXAGRAM_X_OFFSET,
                Layout::TRIPLE_HEXAGRAM_Y,
                Layout::TRIPLE_HEXAGRAM_W,
                Layout::TRIPLE_HEXAGRAM_GAP,
                yaos[col]
            );
        }
    }
    display.push();

    TFT_eSPI& tft = display.tft();
    drawTopStatusDirect(tft, "三卦");
    if (result == nullptr) {
        drawZhCenter(tft, "无起卦结果", 160, 78, Theme::DARK_GREY);
        return;
    }

    const char* titles[3] = {"主卦", "互卦", "变卦"};
    const uint8_t labels[3] = {result->mainHexagramIndex, result->huHexagramIndex, result->changedHexagramIndex};
    for (int col = 0; col < 3; ++col) {
        if (elapsedMs < static_cast<uint32_t>(col) * Animation::TripleGuaStaggerMs) {
            continue;
        }
        const int cx = col * Layout::TRIPLE_COLUMN_W + Layout::TRIPLE_COLUMN_W / 2;
        drawZhCenter(tft, titles[col], cx, 32, Theme::GOLD);
        char buf[24];
        std::snprintf(buf, sizeof(buf), "%02u %s", labels[col], hexagramName(labels[col]));
        drawZhCenter(tft, buf, cx, 142, col == 2 ? Theme::CYAN : Theme::RED_ORANGE);
    }
    drawRightButtonHints(tft, "返回", "详情");
}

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
    drawReferenceTitleDirect(tft, zhPageTitle(page));
    drawRightButtonHints(tft, "切换", "起卦");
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
    drawZhCenter(tft, "按键锁定", 160, 94, Theme::CYAN);
}

void UiPages::drawDigitalCasting(
    DisplayDriver& display,
    uint8_t rollCount,
    uint8_t yaoCount,
    const uint8_t* rolls,
    uint8_t rollCapacity
) {
    display.clear(Theme::BG_BLACK);
    display.push();

    TFT_eSPI& tft = display.tft();
    drawTopStatusDirect(tft, "六爻起卦");

    char line[64];
    std::snprintf(
        line,
        sizeof(line),
        "第%u/%u掷",
        static_cast<unsigned>(rollCount),
        static_cast<unsigned>(Config::Gua::DIGITAL_TOTAL_ROLLS)
    );
    drawZh(tft, line, Layout::DIGITAL_CASTING_TEXT_X, Layout::DIGITAL_CASTING_FIRST_Y, Theme::GOLD);

    const uint8_t displayYao = yaoCount >= Config::Gua::YAOS_PER_HEXAGRAM ?
        Config::Gua::YAOS_PER_HEXAGRAM :
        static_cast<uint8_t>(yaoCount + 1);
    std::snprintf(
        line,
        sizeof(line),
        "第%u/%u爻",
        static_cast<unsigned>(displayYao),
        static_cast<unsigned>(Config::Gua::YAOS_PER_HEXAGRAM)
    );
    drawZh(tft, line, Layout::DIGITAL_CASTING_TEXT_X, Layout::DIGITAL_CASTING_FIRST_Y + Layout::DIGITAL_CASTING_LINE_GAP, Theme::RED_ORANGE);

    const uint8_t start = rollCount > Config::Gua::DIGITAL_ROLLS_PER_YAO ?
        static_cast<uint8_t>(rollCount - Config::Gua::DIGITAL_ROLLS_PER_YAO) :
        0;
    char recent[16] = "";
    uint8_t offset = 0;
    for (uint8_t i = start; i < rollCount && i < rollCapacity && offset < sizeof(recent) - 2; ++i) {
        offset = static_cast<uint8_t>(offset + std::snprintf(recent + offset, sizeof(recent) - offset, "%u", static_cast<unsigned>(rolls[i])));
        if (i + 1 < rollCount && offset < sizeof(recent) - 2) {
            recent[offset++] = ' ';
            recent[offset] = '\0';
        }
    }
    std::snprintf(line, sizeof(line), "最近三数 %s", recent[0] == '\0' ? "-" : recent);
    drawZh(tft, line, Layout::DIGITAL_CASTING_TEXT_X, Layout::DIGITAL_CASTING_FIRST_Y + Layout::DIGITAL_CASTING_LINE_GAP * 2, Theme::CYAN);

    drawRightButtonHints(tft, "返回", "取数");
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
    formatGanzhiDateTime(result->ganzhi, line, sizeof(line));
    drawZhCenter(tft, line, 160, 38, Theme::GOLD);

    std::snprintf(
        line,
        sizeof(line),
        "主卦 %s  %s%s %02u",
        hexagramName(result->mainHexagramIndex),
        zhTrigram(result->upperTrigram),
        zhTrigram(result->lowerTrigram),
        result->mainHexagramIndex
    );
    drawZhCenter(tft, line, 160, 68, Theme::RED_ORANGE);

    std::snprintf(line, sizeof(line), "%s  动爻%u  %s", zhMode(result->mode), result->movingYao, result->hasChangingYao ? "有变爻" : "无变爻");
    drawZhCenter(tft, line, 160, 102, Theme::CYAN);

    std::snprintf(line, sizeof(line), "%s  进入三卦", zhTimeStatus(result->timeStatus));
    drawZhCenter(tft, line, 142, 144, Theme::DARK_GREY);
    drawRightButtonHints(tft, "返回", "进入");
}

void UiPages::drawTripleGua(DisplayDriver& display, const GuaResult* result) {
    TFT_eSprite& s = display.canvas();
    display.clear(Theme::BG_BLACK);

    if (result != nullptr) {
        const YaoType* yaos[3] = {result->originalYaos, result->huYaos, result->changedYaos};
        for (int col = 0; col < 3; ++col) {
            const int x0 = col * Layout::TRIPLE_COLUMN_W;
            drawHexagram(
                s,
                x0 + Layout::TRIPLE_HEXAGRAM_X_OFFSET,
                Layout::TRIPLE_HEXAGRAM_Y,
                Layout::TRIPLE_HEXAGRAM_W,
                Layout::TRIPLE_HEXAGRAM_GAP,
                yaos[col]
            );
            if (col > 0) {
                s.drawFastVLine(x0, Layout::TRIPLE_DIVIDER_Y, Layout::TRIPLE_DIVIDER_H, Theme::PANEL);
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

    const char* titles[3] = {"主卦", "互卦", "变卦"};
    const uint8_t labels[3] = {result->mainHexagramIndex, result->huHexagramIndex, result->changedHexagramIndex};

    for (int col = 0; col < 3; ++col) {
        const int x0 = col * Layout::TRIPLE_COLUMN_W;
        const int cx = x0 + Layout::TRIPLE_COLUMN_W / 2;
        drawZhCenter(tft, titles[col], cx, 32, Theme::GOLD);

        char buf[24];
        std::snprintf(buf, sizeof(buf), "%02u %s", labels[col], hexagramName(labels[col]));
        drawZhCenter(tft, buf, cx, 142, col == 2 ? Theme::CYAN : Theme::RED_ORANGE);
    }
    drawRightButtonHints(tft, "返回", "详情");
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
        char buf[48];
        std::snprintf(buf, sizeof(buf), "%02u %s", result->mainHexagramIndex, hexagramName(result->mainHexagramIndex));
        drawZh(tft, buf, 18, 62, Theme::WHITE);
        drawZh(tft, hexagramJudgment(result->mainHexagramIndex), 18, 86, Theme::DARK_GREY);
    } else if (detailPage == 1) {
        char buf[48];
        std::snprintf(buf, sizeof(buf), "动爻 %u", result->movingYao);
        drawZh(tft, buf, 18, 62, Theme::WHITE);
        drawZh(tft, result->movingYao == 0 ? "无动爻" : hexagramLine(result->mainHexagramIndex, result->movingYao - 1), 18, 86, Theme::DARK_GREY);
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
        std::snprintf(buf, sizeof(buf), "时间 %04u-%02u-%02u %02u:%02u",
            result->dateTime.year,
            result->dateTime.month,
            result->dateTime.day,
            result->dateTime.hour,
            result->dateTime.minute
        );
        drawZh(tft, buf, 18, 86, Theme::WHITE);
        drawZh(tft, zhTimeStatus(result->timeStatus), 18, 110, Theme::CYAN);
    }

    drawRightButtonHints(tft, "返回", detailPage >= 3 ? "历史" : "下一页");
}

void UiPages::drawHistory(DisplayDriver& display, const GuaHistoryItem* items, uint8_t count) {
    display.clear(Theme::BG_BLACK);
    display.push();

    TFT_eSPI& tft = display.tft();
    drawTopStatusDirect(tft, "历史");

    if (items == nullptr || count == 0) {
        drawZhCenter(tft, "暂无历史", 150, 78, Theme::DARK_GREY);
    } else {
        const uint8_t visibleCount = count < 6 ? count : 6;
        for (uint8_t i = 0; i < visibleCount; ++i) {
            char line[64];
            std::snprintf(
                line,
                sizeof(line),
                "%u %02u-%02u %s %s%u",
                static_cast<unsigned>(i + 1),
                items[i].dateTime.month,
                items[i].dateTime.day,
                hexagramName(items[i].mainHexagramIndex),
                items[i].hasChangingYao ? "动" : "静",
                items[i].movingYao
            );
            drawZh(tft, line, Layout::PAGE_TEXT_X, Layout::HISTORY_FIRST_Y + i * Layout::HISTORY_LINE_GAP, i == 0 ? Theme::GOLD : Theme::WHITE);
        }
    }

    drawRightButtonHints(tft, "返回", "暂无");
}

void UiPages::drawSettings(DisplayDriver& display, const SettingsSnapshot& snapshot) {
    display.clear(Theme::BG_BLACK);
    display.push();

    TFT_eSPI& tft = display.tft();
    drawTopStatusDirect(tft, "设置");

    char line[80];
    std::snprintf(
        line,
        sizeof(line),
        "时间 %04u-%02u-%02u %02u:%02u",
        snapshot.now.year,
        snapshot.now.month,
        snapshot.now.day,
        snapshot.now.hour,
        snapshot.now.minute
    );
    drawZh(tft, line, Layout::PAGE_TEXT_X, Layout::SETTINGS_FIRST_Y, Theme::WHITE);

    std::snprintf(line, sizeof(line), "时间源 %s", zhTimeStatus(snapshot.timeStatus));
    drawZh(tft, line, Layout::PAGE_TEXT_X, Layout::SETTINGS_FIRST_Y + Layout::SETTINGS_LINE_GAP, Theme::CYAN);

    std::snprintf(line, sizeof(line), "网络 %s %s",
        snapshot.wifiConfigured ? "已存" : "未存",
        zhNetworkStatus(snapshot.networkStatus)
    );
    drawZh(tft, line, Layout::PAGE_TEXT_X, Layout::SETTINGS_FIRST_Y + Layout::SETTINGS_LINE_GAP * 2, Theme::WHITE);

    std::snprintf(line, sizeof(line), "时区 UTC%+d", snapshot.timezoneOffsetHours);
    drawZh(tft, line, Layout::PAGE_TEXT_X, Layout::SETTINGS_FIRST_Y + Layout::SETTINGS_LINE_GAP * 3, Theme::GOLD);

    std::snprintf(line, sizeof(line), "历史 %u/%u 上次%s",
        snapshot.historyCount,
        snapshot.historyCapacity,
        snapshot.hasResult ? zhMode(snapshot.lastCastMode) : "暂无"
    );
    drawZh(tft, line, Layout::PAGE_TEXT_X, Layout::SETTINGS_FIRST_Y + Layout::SETTINGS_LINE_GAP * 4, Theme::DARK_GREY);

    drawZh(tft, "串口 WIFI/TZ/TIME", Layout::PAGE_TEXT_X, Layout::SETTINGS_FIRST_Y + Layout::SETTINGS_LINE_GAP * 5, Theme::DARK_GREY);
    drawRightButtonHints(tft, "返回", "校时");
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
