#include "app.h"

#include <cstdio>

#include "config.h"

namespace CyberGua {

CyberGuaApp::CyberGuaApp()
    : display_(), input_(), random_(), guaEngine_(random_), ui_() {}

void CyberGuaApp::begin() {
    Serial.begin(Config::SERIAL_BAUD);
    delay(300);

    Serial.println();
    Serial.println("[APP] CyberGua booting");

    display_.begin();
    input_.begin();
    random_.begin();
    guaEngine_.begin();

    switchPage(PageId::Boot);
    Serial.println("[APP] boot sequence started");
}

void CyberGuaApp::update() {
    const uint32_t now = millis();

    if (page_ == PageId::Boot && (now - pageEnteredAtMs_) >= Config::BOOT_SCREEN_MS) {
        switchPage(PageId::HuangliTitle);
        return;
    }

    if (page_ == PageId::Casting && (now - pageEnteredAtMs_) >= Config::CASTING_SCREEN_MS) {
        finishCasting();
        return;
    }

    const InputEvent event = input_.poll();
    if (event != InputEvent::None) {
        random_.mix(now ^ micros());
        handleInput(event);
    }

    delay(Config::LOOP_DELAY_MS);
}

void CyberGuaApp::handleInput(InputEvent event) {
    if (page_ == PageId::Casting) {
        Serial.println("[INPUT] ignored during casting");
        return;
    }

    switch (event) {
        case InputEvent::ButtonNextShort:
            Serial.println("[INPUT] next short");
            switchPage(nextPageAfter(page_));
            break;

        case InputEvent::ButtonNextLong:
            Serial.println("[INPUT] next long");
            switchPage(page_ == PageId::Settings ? PageId::HuangliTitle : PageId::Settings);
            break;

        case InputEvent::ButtonConfirmShort:
            Serial.println("[INPUT] confirm short");
            if (page_ == PageId::Summary) {
                switchPage(PageId::TripleGua);
            } else if (page_ == PageId::TripleGua) {
                detailPage_ = 0;
                switchPage(PageId::Detail);
            } else if (page_ == PageId::Detail) {
                detailPage_ = static_cast<uint8_t>((detailPage_ + 1) % 4);
                drawCurrentPage();
            } else {
                startCasting();
            }
            break;

        case InputEvent::ButtonConfirmLong:
            Serial.println("[INPUT] confirm long");
            startCasting();
            break;

        case InputEvent::None:
        default:
            break;
    }
}

void CyberGuaApp::switchPage(PageId next) {
    page_ = next;
    pageEnteredAtMs_ = millis();

    Serial.print("[APP] page -> ");
    Serial.println(pageTitle(page_));

    drawCurrentPage();
}

void CyberGuaApp::drawCurrentPage() {
    const GuaResult* result = hasResult_ ? &currentResult_ : nullptr;

    switch (page_) {
        case PageId::Boot:
            ui_.drawBoot(display_);
            break;
        case PageId::HuangliTitle:
        case PageId::BaguaNatureTitle:
        case PageId::LiuYaoTitle:
            ui_.drawTitle(display_, page_);
            break;
        case PageId::Casting:
            ui_.drawCasting(display_);
            break;
        case PageId::Summary:
            ui_.drawSummary(display_, result);
            break;
        case PageId::TripleGua:
            ui_.drawTripleGua(display_, result);
            break;
        case PageId::Detail:
            ui_.drawDetail(display_, result, detailPage_);
            break;
        case PageId::History:
            ui_.drawHistory(display_);
            break;
        case PageId::Settings:
            ui_.drawSettings(display_);
            break;
    }
}

void CyberGuaApp::startCasting() {
    random_.mix(micros());
    detailPage_ = 0;
    switchPage(PageId::Casting);
}

void CyberGuaApp::finishCasting() {
    currentResult_ = guaEngine_.castByMode(CastMode::MeiHuaTime);
    hasResult_ = true;
    logGuaResult(currentResult_);
    switchPage(PageId::Summary);
}

void CyberGuaApp::logGuaResult(const GuaResult& result) {
    Serial.println("[GUA] ===== CyberGua Result =====");
    Serial.print("[GUA] mode=");
    Serial.println(castModeName(result.mode));
    Serial.print("[GUA] timestamp_ms=");
    Serial.println(result.timestamp);
    Serial.print("[GUA] seed=");
    Serial.println(result.seed, HEX);

    Serial.print("[GUA] main upper/lower=");
    Serial.print(trigramName(result.upperTrigram));
    Serial.print("/");
    Serial.println(trigramName(result.lowerTrigram));

    Serial.print("[GUA] hu upper/lower=");
    Serial.print(trigramName(result.huUpperTrigram));
    Serial.print("/");
    Serial.println(trigramName(result.huLowerTrigram));

    Serial.print("[GUA] changed upper/lower=");
    Serial.print(trigramName(result.changedUpperTrigram));
    Serial.print("/");
    Serial.println(trigramName(result.changedLowerTrigram));

    Serial.print("[GUA] movingYao=");
    Serial.print(result.movingYao);
    Serial.print(" hasChangingYao=");
    Serial.println(result.hasChangingYao ? "true" : "false");

    Serial.print("[GUA] original bottom->top=");
    for (int i = 0; i < 6; ++i) {
        Serial.print(isYang(result.originalYaos[i]) ? "1" : "0");
        if (isChanging(result.originalYaos[i])) {
            Serial.print("*");
        }
    }
    Serial.println();
}

PageId CyberGuaApp::nextPageAfter(PageId page) const {
    switch (page) {
        case PageId::Boot: return PageId::HuangliTitle;
        case PageId::HuangliTitle: return PageId::BaguaNatureTitle;
        case PageId::BaguaNatureTitle: return PageId::LiuYaoTitle;
        case PageId::LiuYaoTitle: return hasResult_ ? PageId::Summary : PageId::HuangliTitle;
        case PageId::Summary: return PageId::TripleGua;
        case PageId::TripleGua: return PageId::Detail;
        case PageId::Detail: return PageId::History;
        case PageId::History: return PageId::Settings;
        case PageId::Settings: return PageId::HuangliTitle;
        case PageId::Casting: return PageId::Casting;
        default: return PageId::HuangliTitle;
    }
}

}  // namespace CyberGua
