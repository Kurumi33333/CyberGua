#include "network_time_service.h"

#include <WiFi.h>
#include <ctime>
#include <cstring>

#include "config.h"

namespace CyberGua {

namespace {

static constexpr const char* NET_NAMESPACE = "cybergua_net";
static constexpr const char* KEY_SSID = "ssid";
static constexpr const char* KEY_PASSWORD = "password";
static constexpr const char* KEY_TZ_HOURS = "tz_hours";

void copyBounded(char* dst, size_t dstSize, const char* src) {
    if (dst == nullptr || dstSize == 0) {
        return;
    }
    if (src == nullptr) {
        dst[0] = '\0';
        return;
    }
    std::strncpy(dst, src, dstSize - 1);
    dst[dstSize - 1] = '\0';
}

}  // namespace

void NetworkTimeService::begin() {
    preferences_.begin(NET_NAMESPACE, false);
    loadConfig();

    WiFi.mode(WIFI_STA);
    status_ = hasCredentials() ? NetworkStatus::Ready : NetworkStatus::NoCredentials;

    Serial.print("[NET] status=");
    Serial.println(networkStatusName(status_));
}

bool NetworkTimeService::hasCredentials() const {
    return ssid_[0] != '\0';
}

void NetworkTimeService::setCredentials(const char* ssid, const char* password) {
    copyBounded(ssid_, sizeof(ssid_), ssid);
    copyBounded(password_, sizeof(password_), password);

    preferences_.putString(KEY_SSID, ssid_);
    preferences_.putString(KEY_PASSWORD, password_);
    status_ = hasCredentials() ? NetworkStatus::Ready : NetworkStatus::NoCredentials;

    Serial.print("[NET] Wi-Fi credentials ");
    Serial.println(hasCredentials() ? "saved" : "cleared");
}

void NetworkTimeService::setTimezoneOffsetHours(int8_t hours) {
    if (hours < Config::Network::TIMEZONE_OFFSET_HOURS_MIN ||
        hours > Config::Network::TIMEZONE_OFFSET_HOURS_MAX) {
        Serial.println("[NET] rejected timezone offset");
        return;
    }

    timezoneOffsetHours_ = hours;
    preferences_.putChar(KEY_TZ_HOURS, timezoneOffsetHours_);

    Serial.print("[NET] timezone hours=");
    Serial.println(timezoneOffsetHours_);
}

int8_t NetworkTimeService::timezoneOffsetHours() const {
    return timezoneOffsetHours_;
}

NetworkStatus NetworkTimeService::status() const {
    return status_;
}

bool NetworkTimeService::sync(DateTime& outTime) {
    if (!hasCredentials()) {
        status_ = NetworkStatus::NoCredentials;
        Serial.println("[NET] no Wi-Fi credentials");
        return false;
    }

    if (!connectWifi()) {
        status_ = NetworkStatus::WifiFailed;
        Serial.println("[NET] Wi-Fi failed");
        return false;
    }

    const long gmtOffset = static_cast<long>(timezoneOffsetHours_) *
        Config::Network::SECONDS_PER_TIMEZONE_HOUR;
    configTime(
        gmtOffset,
        0,
        Config::Network::NTP_SERVER_1,
        Config::Network::NTP_SERVER_2,
        Config::Network::NTP_SERVER_3
    );

    tm timeInfo{};
    if (!getLocalTime(&timeInfo, Config::Network::NTP_SYNC_TIMEOUT_MS)) {
        status_ = NetworkStatus::NtpFailed;
        Serial.println("[NET] NTP failed");
        return false;
    }

    outTime = dateTimeFromTm(timeInfo);
    status_ = NetworkStatus::NtpSynced;
    Serial.println("[NET] NTP synced");
    return true;
}

bool NetworkTimeService::connectWifi() {
    if (WiFi.status() == WL_CONNECTED) {
        status_ = NetworkStatus::WifiConnected;
        return true;
    }

    status_ = NetworkStatus::WifiConnecting;
    Serial.print("[NET] Wi-Fi connecting ssid=");
    Serial.println(ssid_);

    WiFi.begin(ssid_, password_);
    const uint32_t startedAt = millis();
    while (WiFi.status() != WL_CONNECTED &&
           millis() - startedAt < Config::Network::WIFI_CONNECT_TIMEOUT_MS) {
        delay(Config::Network::WIFI_CONNECT_POLL_MS);
    }

    if (WiFi.status() != WL_CONNECTED) {
        return false;
    }

    status_ = NetworkStatus::WifiConnected;
    Serial.print("[NET] Wi-Fi connected ip=");
    Serial.println(WiFi.localIP());
    return true;
}

DateTime NetworkTimeService::dateTimeFromTm(const tm& value) const {
    DateTime result{};
    result.year = static_cast<uint16_t>(value.tm_year + 1900);
    result.month = static_cast<uint8_t>(value.tm_mon + 1);
    result.day = static_cast<uint8_t>(value.tm_mday);
    result.hour = static_cast<uint8_t>(value.tm_hour);
    result.minute = static_cast<uint8_t>(value.tm_min);
    result.second = static_cast<uint8_t>(value.tm_sec);
    return result;
}

void NetworkTimeService::loadConfig() {
    if (preferences_.isKey(KEY_SSID)) {
        const String ssid = preferences_.getString(KEY_SSID, "");
        copyBounded(ssid_, sizeof(ssid_), ssid.c_str());
    }
    if (preferences_.isKey(KEY_PASSWORD)) {
        const String password = preferences_.getString(KEY_PASSWORD, "");
        copyBounded(password_, sizeof(password_), password.c_str());
    }

    const int8_t storedTz = preferences_.getChar(
        KEY_TZ_HOURS,
        Config::Network::TIMEZONE_OFFSET_HOURS_DEFAULT
    );
    if (storedTz >= Config::Network::TIMEZONE_OFFSET_HOURS_MIN &&
        storedTz <= Config::Network::TIMEZONE_OFFSET_HOURS_MAX) {
        timezoneOffsetHours_ = storedTz;
    }
}

const char* networkStatusName(NetworkStatus status) {
    switch (status) {
        case NetworkStatus::NoCredentials: return "NoCredentials";
        case NetworkStatus::Ready: return "Ready";
        case NetworkStatus::WifiConnecting: return "WifiConnecting";
        case NetworkStatus::WifiConnected: return "WifiConnected";
        case NetworkStatus::WifiFailed: return "WifiFailed";
        case NetworkStatus::NtpSynced: return "NtpSynced";
        case NetworkStatus::NtpFailed: return "NtpFailed";
        default: return "Unknown";
    }
}

}  // namespace CyberGua
