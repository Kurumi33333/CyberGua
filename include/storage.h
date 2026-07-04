#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "config.h"
#include "types.h"

namespace CyberGua {

class StorageService {
public:
    void begin();
    void saveHistory(const GuaResult& result);
    uint8_t loadHistory(GuaHistoryItem* outItems, uint8_t maxItems);
    uint8_t historyCount() const;

private:
    static constexpr uint8_t STORAGE_VERSION = 1;

    GuaHistoryItem makeHistoryItem(const GuaResult& result) const;
    void writeSlot(uint8_t slot, const GuaHistoryItem& item);
    bool readSlot(uint8_t slot, GuaHistoryItem& item);

    Preferences preferences_;
    uint8_t count_ = 0;
    uint8_t nextSlot_ = 0;
};

}  // namespace CyberGua
