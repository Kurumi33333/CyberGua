#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "config.h"
#include "types.h"

namespace CyberGua {

class NetworkTimeService {
public:
    void begin();
    bool hasCredentials() const;
    void setCredentials(const char* ssid, const char* password);
    void setTimezoneOffsetHours(int8_t hours);
    int8_t timezoneOffsetHours() const;
    NetworkStatus status() const;
    bool sync(DateTime& outTime);

private:
    bool connectWifi();
    DateTime dateTimeFromTm(const tm& value) const;
    void loadConfig();

    Preferences preferences_;
    char ssid_[Config::Network::WIFI_SSID_MAX_LENGTH + 1]{};
    char password_[Config::Network::WIFI_PASSWORD_MAX_LENGTH + 1]{};
    int8_t timezoneOffsetHours_ = Config::Network::TIMEZONE_OFFSET_HOURS_DEFAULT;
    NetworkStatus status_ = NetworkStatus::NoCredentials;
};

const char* networkStatusName(NetworkStatus status);

}  // namespace CyberGua
