#include "app.h"

#include <cstdio>
#include <cstring>

#include "config.h"

namespace CyberGua {

CyberGuaApp::CyberGuaApp()
    : display_(),
      input_(),
      random_(),
      timeService_(),
      networkTime_(),
      ganzhiClock_(),
      storage_(),
      guaEngine_(random_),
      ui_() {}

void CyberGuaApp::begin() {
    Serial.begin(Config::SERIAL_BAUD);
    delay(300);

    Serial.println();
    Serial.println("[APP] CyberGua booting");
    Serial.println("[APP] commands: T=<unix_epoch>, TIME yyyy-mm-dd hh:mm:ss, WIFI=<ssid>,<password>, TZ=<hour>, NTP");

    display_.begin();
    input_.begin();
    random_.begin();
    timeService_.begin();
    networkTime_.begin();
    if (Config::Network::AUTO_NTP_ON_BOOT && networkTime_.hasCredentials()) {
        syncNetworkTime();
    }
    storage_.begin();
    guaEngine_.begin();

    switchPage(PageId::Boot);
    Serial.println("[APP] boot sequence started");
}

void CyberGuaApp::update() {
    const uint32_t now = millis();

    handleSerialInput();

    if (digitalRitualActive_ && page_ == PageId::Casting) {
        const InputEvent event = input_.poll();
        if (event != InputEvent::None) {
            random_.mix(now ^ micros());
            handleInput(event);
        }
        delay(Config::LOOP_DELAY_MS);
        return;
    }

    if (page_ == PageId::Boot ||
        page_ == PageId::Casting ||
        pageTransitionActive_ ||
        contentAnimationActive_) {
        drawAnimatedPage(now);
        return;
    }

    const InputEvent event = input_.poll();
    if (event != InputEvent::None) {
        random_.mix(now ^ micros());
        handleInput(event);
    }

    delay(Config::LOOP_DELAY_MS);
}

void CyberGuaApp::handleSerialInput() {
    while (Serial.available() > 0) {
        const char ch = static_cast<char>(Serial.read());
        if (ch == '\r') {
            continue;
        }
        if (ch == '\n') {
            serialCommandBuffer_[serialCommandLength_] = '\0';
            if (serialCommandLength_ > 0) {
                handleSerialCommand(serialCommandBuffer_);
            }
            serialCommandLength_ = 0;
            return;
        }
        if (serialCommandLength_ < Config::SERIAL_COMMAND_BUFFER_SIZE - 1) {
            serialCommandBuffer_[serialCommandLength_] = ch;
            ++serialCommandLength_;
        } else {
            serialCommandLength_ = 0;
            Serial.println("[SERIAL] command too long");
        }
    }
}

void CyberGuaApp::handleSerialCommand(const char* command) {
    if (std::strcmp(command, "NTP") == 0) {
        syncNetworkTime();
        if (page_ == PageId::Settings) {
            drawCurrentPage();
        }
        return;
    }

    DateTime manualTime{};
    if (parseManualTimeCommand(command, manualTime)) {
        timeService_.setManualTime(manualTime);
        if (page_ == PageId::Settings) {
            drawCurrentPage();
        }
        return;
    }

    uint32_t epoch = 0;
    if (parseEpochCommand(command, epoch)) {
        timeService_.setManualEpoch(epoch);
        if (page_ == PageId::Settings) {
            drawCurrentPage();
        }
        return;
    }

    char ssid[Config::Network::WIFI_SSID_MAX_LENGTH + 1]{};
    char password[Config::Network::WIFI_PASSWORD_MAX_LENGTH + 1]{};
    if (parseWifiCommand(command, ssid, sizeof(ssid), password, sizeof(password))) {
        networkTime_.setCredentials(ssid, password);
        if (page_ == PageId::Settings) {
            drawCurrentPage();
        }
        return;
    }

    int8_t timezoneHours = 0;
    if (parseTimezoneCommand(command, timezoneHours)) {
        networkTime_.setTimezoneOffsetHours(timezoneHours);
        if (page_ == PageId::Settings) {
            drawCurrentPage();
        }
        return;
    }

    Serial.println("[SERIAL] unknown command");
    Serial.println("[SERIAL] use: T=<unix_epoch>, TIME yyyy-mm-dd hh:mm:ss, WIFI=<ssid>,<password>, TZ=<hour>, NTP");
}

bool CyberGuaApp::parseManualTimeCommand(const char* command, DateTime& outTime) const {
    unsigned year = 0;
    unsigned month = 0;
    unsigned day = 0;
    unsigned hour = 0;
    unsigned minute = 0;
    unsigned second = 0;
    char tail = '\0';

    const int matched = std::sscanf(
        command,
        "TIME %u-%u-%u %u:%u:%u%c",
        &year,
        &month,
        &day,
        &hour,
        &minute,
        &second,
        &tail
    );
    if (matched != 6) {
        return false;
    }
    if (year < Config::Time::MIN_YEAR ||
        year > Config::Time::MAX_YEAR ||
        month < 1 ||
        month > Config::Time::MONTHS_PER_YEAR ||
        day < 1 ||
        day > Config::Time::MAX_DAY ||
        hour >= Config::Time::HOURS_PER_DAY ||
        minute >= Config::Time::MINUTES_PER_HOUR ||
        second >= Config::Time::SECONDS_PER_MINUTE) {
        return false;
    }

    outTime.year = static_cast<uint16_t>(year);
    outTime.month = static_cast<uint8_t>(month);
    outTime.day = static_cast<uint8_t>(day);
    outTime.hour = static_cast<uint8_t>(hour);
    outTime.minute = static_cast<uint8_t>(minute);
    outTime.second = static_cast<uint8_t>(second);
    return true;
}

bool CyberGuaApp::parseEpochCommand(const char* command, uint32_t& outEpoch) const {
    unsigned long epoch = 0;
    char tail = '\0';
    const int matched = std::sscanf(command, "T=%lu%c", &epoch, &tail);
    if (matched != 1 || epoch == 0 || epoch > UINT32_MAX) {
        return false;
    }
    outEpoch = static_cast<uint32_t>(epoch);
    return true;
}

bool CyberGuaApp::parseWifiCommand(
    const char* command,
    char* outSsid,
    size_t ssidSize,
    char* outPassword,
    size_t passwordSize
) const {
    static constexpr char PREFIX[] = "WIFI=";
    static constexpr size_t PREFIX_LENGTH = sizeof(PREFIX) - 1;

    if (std::strncmp(command, PREFIX, PREFIX_LENGTH) != 0 ||
        outSsid == nullptr ||
        outPassword == nullptr ||
        ssidSize == 0 ||
        passwordSize == 0) {
        return false;
    }

    const char* payload = command + PREFIX_LENGTH;
    const char* comma = std::strchr(payload, ',');
    if (comma == nullptr || comma == payload) {
        return false;
    }

    const size_t ssidLength = static_cast<size_t>(comma - payload);
    const size_t passwordLength = std::strlen(comma + 1);
    if (ssidLength >= ssidSize || passwordLength >= passwordSize) {
        Serial.println("[SERIAL] Wi-Fi command too long");
        return false;
    }

    std::memcpy(outSsid, payload, ssidLength);
    outSsid[ssidLength] = '\0';
    std::memcpy(outPassword, comma + 1, passwordLength);
    outPassword[passwordLength] = '\0';
    return true;
}

bool CyberGuaApp::parseTimezoneCommand(const char* command, int8_t& outHours) const {
    int hours = 0;
    char tail = '\0';
    const int matched = std::sscanf(command, "TZ=%d%c", &hours, &tail);
    if (matched != 1 ||
        hours < Config::Network::TIMEZONE_OFFSET_HOURS_MIN ||
        hours > Config::Network::TIMEZONE_OFFSET_HOURS_MAX) {
        return false;
    }
    outHours = static_cast<int8_t>(hours);
    return true;
}

void CyberGuaApp::syncNetworkTime() {
    DateTime ntpTime{};
    if (networkTime_.sync(ntpTime)) {
        timeService_.setNtpTime(ntpTime);
    }
}

void CyberGuaApp::handleInput(InputEvent event) {
    if (digitalRitualActive_) {
        handleDigitalRitualInput(event);
        return;
    }

    if (inputLocked()) {
        Serial.println("[INPUT] ignored during animation");
        return;
    }

    switch (event) {
        case InputEvent::ButtonTopShort:
            Serial.println("[INPUT] top short");
            if (page_ == PageId::HuangliTitle ||
                page_ == PageId::BaguaNatureTitle ||
                page_ == PageId::LiuYaoTitle) {
                switchPage(nextPageAfter(page_));
            } else if (page_ == PageId::Summary) {
                switchPage(PageId::HuangliTitle);
            } else if (page_ == PageId::TripleGua) {
                switchPage(PageId::HuangliTitle);
            } else if (page_ == PageId::Detail) {
                switchPage(PageId::TripleGua);
            } else if (page_ == PageId::History) {
                switchPage(hasResult_ ? PageId::TripleGua : PageId::HuangliTitle);
            } else if (page_ == PageId::Settings) {
                switchPage(PageId::HuangliTitle);
            }
            break;

        case InputEvent::ButtonTopLong:
            Serial.println("[INPUT] top long");
            switchPage(page_ == PageId::Settings ? PageId::HuangliTitle : PageId::Settings);
            break;

        case InputEvent::ButtonBottomShort:
            Serial.println("[INPUT] bottom short");
            if (page_ == PageId::Boot) {
                switchPage(PageId::HuangliTitle);
            } else if (page_ == PageId::Summary) {
                switchPage(PageId::TripleGua);
            } else if (page_ == PageId::TripleGua) {
                detailPage_ = 0;
                switchPage(PageId::Detail);
            } else if (page_ == PageId::Detail) {
                if (detailPage_ >= 3) {
                    switchPage(PageId::History);
                } else {
                    ++detailPage_;
                    drawCurrentPage();
                }
            } else if (page_ == PageId::Settings) {
                syncNetworkTime();
                drawCurrentPage();
            } else if (page_ == PageId::HuangliTitle ||
                       page_ == PageId::BaguaNatureTitle ||
                       page_ == PageId::LiuYaoTitle) {
                startCasting();
            }
            break;

        case InputEvent::ButtonBottomLong:
            Serial.println("[INPUT] bottom long");
            if (page_ != PageId::Settings) {
                startCasting();
            }
            break;

        case InputEvent::None:
        default:
            break;
    }
}

bool CyberGuaApp::inputLocked() const {
    return page_ == PageId::Boot ||
        (page_ == PageId::Casting && !digitalRitualActive_) ||
        pageTransitionActive_ ||
        contentAnimationActive_;
}

void CyberGuaApp::startDigitalRitual() {
    digitalRitualActive_ = true;
    digitalRollCount_ = 0;
    digitalYaoCount_ = 0;
    digitalSeed_ = random_.nextU32() ^ micros();
    hasResult_ = false;
    detailPage_ = 0;
    pageBeforeCasting_ = PageId::LiuYaoTitle;
    for (uint8_t i = 0; i < Config::Gua::DIGITAL_TOTAL_ROLLS; ++i) {
        digitalRolls_[i] = 0;
    }
    for (uint8_t i = 0; i < Config::Gua::YAOS_PER_HEXAGRAM; ++i) {
        digitalYaos_[i] = YaoType::ShaoYin;
    }
    switchPage(PageId::Casting);
    ui_.drawDigitalCasting(display_, digitalRollCount_, digitalYaoCount_, digitalRolls_, Config::Gua::DIGITAL_TOTAL_ROLLS);
}

void CyberGuaApp::handleDigitalRitualInput(InputEvent event) {
    switch (event) {
        case InputEvent::ButtonBottomShort:
            recordDigitalRitualRoll();
            break;
        case InputEvent::ButtonBottomLong:
            startDigitalRitual();
            break;
        case InputEvent::ButtonTopShort:
        case InputEvent::ButtonTopLong:
            digitalRitualActive_ = false;
            switchPage(PageId::LiuYaoTitle);
            break;
        case InputEvent::None:
        default:
            break;
    }
}

void CyberGuaApp::recordDigitalRitualRoll() {
    if (digitalRollCount_ >= Config::Gua::DIGITAL_TOTAL_ROLLS) {
        return;
    }

    const uint32_t entropy = micros() ^ (millis() << 8) ^ digitalRollCount_;
    random_.mix(entropy);
    const uint8_t value = static_cast<uint8_t>(random_.range(Config::Gua::DIGITAL_ROLL_MIN, Config::Gua::DIGITAL_ROLL_MAX_EXCLUSIVE));
    digitalRolls_[digitalRollCount_] = value;
    digitalSeed_ ^= static_cast<uint32_t>(value) << ((digitalRollCount_ % 4) * 8);
    ++digitalRollCount_;

    if (digitalRollCount_ % Config::Gua::DIGITAL_ROLLS_PER_YAO == 0 &&
        digitalYaoCount_ < Config::Gua::YAOS_PER_HEXAGRAM) {
        const uint8_t base = static_cast<uint8_t>(digitalRollCount_ - Config::Gua::DIGITAL_ROLLS_PER_YAO);
        const uint8_t sum = static_cast<uint8_t>(
            digitalRolls_[base] + digitalRolls_[base + 1] + digitalRolls_[base + 2]
        );
        digitalYaos_[digitalYaoCount_] = yaoFromDigitalSum(sum);
        ++digitalYaoCount_;
    }

    Serial.print("[GUA] digital roll ");
    Serial.print(digitalRollCount_);
    Serial.print("/");
    Serial.print(Config::Gua::DIGITAL_TOTAL_ROLLS);
    Serial.print(" value=");
    Serial.println(value);

    if (digitalYaoCount_ >= Config::Gua::YAOS_PER_HEXAGRAM) {
        finishDigitalRitual();
        return;
    }

    ui_.drawDigitalCasting(display_, digitalRollCount_, digitalYaoCount_, digitalRolls_, Config::Gua::DIGITAL_TOTAL_ROLLS);
}

void CyberGuaApp::finishDigitalRitual() {
    const DateTime now = timeService_.now();
    const GanzhiDateTime ganzhi = ganzhiClock_.calculate(now);
    currentResult_ = guaEngine_.castFromYaos(
        CastMode::DigitalRitual,
        now,
        timeService_.status(),
        ganzhi,
        digitalYaos_,
        digitalSeed_ ^ random_.nextU32()
    );
    hasResult_ = true;
    digitalRitualActive_ = false;
    storage_.saveHistory(currentResult_);
    logGuaResult(currentResult_);
    switchPage(PageId::Summary);
}

YaoType CyberGuaApp::yaoFromDigitalSum(uint8_t sum) const {
    switch (sum) {
        case 6: return YaoType::LaoYin;
        case 7: return YaoType::ShaoYang;
        case 8: return YaoType::ShaoYin;
        case 9: return YaoType::LaoYang;
        default: return YaoType::ShaoYin;
    }
}

void CyberGuaApp::switchPage(PageId next) {
    page_ = next;
    pageEnteredAtMs_ = millis();
    lastAnimationFrameMs_ = 0;
    pageTransitionFrameDrawn_ = false;
    pageTransitionActive_ = next != PageId::Boot &&
        next != PageId::Casting &&
        next != PageId::TripleGua;
    contentAnimationActive_ = next == PageId::TripleGua;

    Serial.print("[APP] page -> ");
    Serial.println(pageTitle(page_));

    if (!pageTransitionActive_ && !contentAnimationActive_ && page_ != PageId::Casting && page_ != PageId::Boot) {
        drawCurrentPage();
    }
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
            historyCount_ = storage_.loadHistory(historyItems_, Config::HISTORY_CAPACITY);
            ui_.drawHistory(display_, historyItems_, historyCount_);
            break;
        case PageId::Settings:
            ui_.drawSettings(display_, makeSettingsSnapshot());
            break;
    }
}

void CyberGuaApp::drawAnimatedPage(uint32_t now) {
    if (lastAnimationFrameMs_ != 0 &&
        now - lastAnimationFrameMs_ < Animation::AnimationFrameIntervalMs) {
        delay(Config::LOOP_DELAY_MS);
        return;
    }
    lastAnimationFrameMs_ = now;

    const uint32_t elapsed = now - pageEnteredAtMs_;
    const GuaResult* result = hasResult_ ? &currentResult_ : nullptr;

    if (page_ == PageId::Boot) {
        if (elapsed >= Animation::RitualIntroMs) {
            switchPage(PageId::HuangliTitle);
        } else {
            ui_.drawBootFrame(display_, elapsed);
        }
    } else if (page_ == PageId::Casting) {
        if (elapsed >= Animation::CastingTotalMs) {
            finishCasting();
        } else {
            ui_.drawCastingFrame(display_, result, elapsed);
        }
    } else if (pageTransitionActive_) {
        if (elapsed >= Animation::PageTransitMs) {
            pageTransitionActive_ = false;
            drawCurrentPage();
        } else if (!pageTransitionFrameDrawn_) {
            ui_.drawPageTransitionFrame(display_, page_, elapsed);
            pageTransitionFrameDrawn_ = true;
        }
    } else if (contentAnimationActive_ && page_ == PageId::TripleGua) {
        if (elapsed >= Animation::TripleGuaTotalMs) {
            contentAnimationActive_ = false;
            drawCurrentPage();
        } else {
            ui_.drawTripleGuaFrame(display_, result, elapsed);
        }
    }

    delay(Config::LOOP_DELAY_MS);
}

void CyberGuaApp::startCasting() {
    random_.mix(micros());
    detailPage_ = 0;
    if (page_ == PageId::HuangliTitle ||
        page_ == PageId::BaguaNatureTitle ||
        page_ == PageId::LiuYaoTitle) {
        pageBeforeCasting_ = page_;
    } else if (hasResult_) {
        switch (currentResult_.mode) {
            case CastMode::DigitalRitual:
                pageBeforeCasting_ = PageId::LiuYaoTitle;
                break;
            case CastMode::YarrowSim:
                pageBeforeCasting_ = PageId::BaguaNatureTitle;
                break;
            case CastMode::MeiHuaTime:
            case CastMode::CoinLiuYao:
            default:
                pageBeforeCasting_ = PageId::HuangliTitle;
                break;
        }
    } else {
        pageBeforeCasting_ = PageId::HuangliTitle;
    }
    if (pageBeforeCasting_ == PageId::LiuYaoTitle) {
        startDigitalRitual();
        return;
    }
    prepareCastingResult();
    switchPage(PageId::Casting);
}

void CyberGuaApp::prepareCastingResult() {
    const DateTime now = timeService_.now();
    const GanzhiDateTime ganzhi = ganzhiClock_.calculate(now);
    currentResult_ = guaEngine_.castByMode(castModeForPage(pageBeforeCasting_), now, timeService_.status(), ganzhi);
    hasResult_ = true;
    storage_.saveHistory(currentResult_);
    logGuaResult(currentResult_);
}

void CyberGuaApp::finishCasting() {
    switchPage(PageId::TripleGua);
}

void CyberGuaApp::logGuaResult(const GuaResult& result) {
    Serial.println("[GUA] ===== CyberGua Result =====");
    Serial.print("[GUA] mode=");
    Serial.println(castModeName(result.mode));
    Serial.print("[GUA] timestamp_ms=");
    Serial.println(result.timestamp);
    Serial.print("[GUA] datetime=");
    Serial.print(result.dateTime.year);
    Serial.print("-");
    Serial.print(result.dateTime.month);
    Serial.print("-");
    Serial.print(result.dateTime.day);
    Serial.print(" ");
    Serial.print(result.dateTime.hour);
    Serial.print(":");
    Serial.print(result.dateTime.minute);
    Serial.print(":");
    Serial.println(result.dateTime.second);
    Serial.print("[GUA] time_source=");
    Serial.println(timeStatusName(result.timeStatus));
    char ganzhiText[64];
    formatGanzhiDateTime(result.ganzhi, ganzhiText, sizeof(ganzhiText));
    Serial.print("[GUA] ganzhi=");
    Serial.println(ganzhiText);
    Serial.print("[GUA] meihua year/month/day/hour=");
    Serial.print(result.meiHua.yearBranchNumber);
    Serial.print("/");
    Serial.print(result.meiHua.monthNumber);
    Serial.print("/");
    Serial.print(result.meiHua.dayNumber);
    Serial.print("/");
    Serial.println(result.meiHua.hourBranchNumber);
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

    Serial.print("[GUA] cuo upper/lower=");
    Serial.print(trigramName(result.cuoUpperTrigram));
    Serial.print("/");
    Serial.println(trigramName(result.cuoLowerTrigram));

    Serial.print("[GUA] zong upper/lower=");
    Serial.print(trigramName(result.zongUpperTrigram));
    Serial.print("/");
    Serial.println(trigramName(result.zongLowerTrigram));

    Serial.print("[GUA] movingYao=");
    Serial.print(result.movingYao);
    Serial.print(" changingMask=0x");
    Serial.print(result.changingYaoMask, HEX);
    Serial.print(" hasChangingYao=");
    Serial.println(result.hasChangingYao ? "true" : "false");

    Serial.print("[GUA] hexagrams main/hu/changed/cuo/zong=");
    Serial.print(result.mainHexagramIndex);
    Serial.print(hexagramName(result.mainHexagramIndex));
    Serial.print("/");
    Serial.print(result.huHexagramIndex);
    Serial.print(hexagramName(result.huHexagramIndex));
    Serial.print("/");
    Serial.print(result.changedHexagramIndex);
    Serial.print(hexagramName(result.changedHexagramIndex));
    Serial.print("/");
    Serial.print(result.cuoHexagramIndex);
    Serial.print(hexagramName(result.cuoHexagramIndex));
    Serial.print("/");
    Serial.print(result.zongHexagramIndex);
    Serial.println(hexagramName(result.zongHexagramIndex));

    Serial.print("[GUA] original bottom->top=");
    for (int i = 0; i < 6; ++i) {
        Serial.print(isYang(result.originalYaos[i]) ? "1" : "0");
        if (isChanging(result.originalYaos[i])) {
            Serial.print("*");
        }
    }
    Serial.println();
}

SettingsSnapshot CyberGuaApp::makeSettingsSnapshot() const {
    SettingsSnapshot snapshot{};
    snapshot.now = timeService_.now();
    snapshot.timeStatus = timeService_.status();
    snapshot.networkStatus = networkTime_.status();
    snapshot.historyCount = storage_.historyCount();
    snapshot.historyCapacity = Config::HISTORY_CAPACITY;
    snapshot.hasResult = hasResult_;
    snapshot.lastCastMode = hasResult_ ? currentResult_.mode : CastMode::MeiHuaTime;
    snapshot.wifiConfigured = networkTime_.hasCredentials();
    snapshot.timezoneOffsetHours = networkTime_.timezoneOffsetHours();
    return snapshot;
}

CastMode CyberGuaApp::castModeForPage(PageId page) const {
    switch (page) {
        case PageId::LiuYaoTitle:
            return CastMode::DigitalRitual;
        case PageId::BaguaNatureTitle:
            return CastMode::YarrowSim;
        case PageId::HuangliTitle:
        default:
            return CastMode::MeiHuaTime;
    }
}

PageId CyberGuaApp::nextPageAfter(PageId page) const {
    switch (page) {
        case PageId::Boot: return PageId::HuangliTitle;
        case PageId::HuangliTitle: return PageId::BaguaNatureTitle;
        case PageId::BaguaNatureTitle: return PageId::LiuYaoTitle;
        case PageId::LiuYaoTitle: return PageId::HuangliTitle;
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
