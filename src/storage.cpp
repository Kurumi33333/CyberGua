#include "storage.h"

#include <cstdio>

namespace CyberGua {

namespace {

static constexpr const char* STORE_NAMESPACE = "cybergua_store";
static constexpr const char* KEY_VERSION = "version";
static constexpr const char* KEY_COUNT = "hist_count";
static constexpr const char* KEY_NEXT_SLOT = "hist_next";

void slotKey(uint8_t slot, char* buffer, size_t bufferSize) {
    std::snprintf(buffer, bufferSize, "hist_%u", static_cast<unsigned>(slot));
}

}  // namespace

void StorageService::begin() {
    preferences_.begin(STORE_NAMESPACE, false);

    const uint8_t version = preferences_.getUChar(KEY_VERSION, 0);
    if (version != STORAGE_VERSION) {
        preferences_.putUChar(KEY_VERSION, STORAGE_VERSION);
        preferences_.putUChar(KEY_COUNT, 0);
        preferences_.putUChar(KEY_NEXT_SLOT, 0);
    }

    count_ = preferences_.getUChar(KEY_COUNT, 0);
    nextSlot_ = preferences_.getUChar(KEY_NEXT_SLOT, 0);
    if (count_ > Config::HISTORY_CAPACITY) {
        count_ = Config::HISTORY_CAPACITY;
    }
    if (nextSlot_ >= Config::HISTORY_CAPACITY) {
        nextSlot_ = 0;
    }

    Serial.print("[STORE] history count=");
    Serial.println(count_);
}

void StorageService::saveHistory(const GuaResult& result) {
    const GuaHistoryItem item = makeHistoryItem(result);
    writeSlot(nextSlot_, item);

    nextSlot_ = static_cast<uint8_t>((nextSlot_ + 1) % Config::HISTORY_CAPACITY);
    if (count_ < Config::HISTORY_CAPACITY) {
        ++count_;
    }

    preferences_.putUChar(KEY_COUNT, count_);
    preferences_.putUChar(KEY_NEXT_SLOT, nextSlot_);

    Serial.print("[STORE] saved history count=");
    Serial.println(count_);
}

uint8_t StorageService::loadHistory(GuaHistoryItem* outItems, uint8_t maxItems) {
    if (outItems == nullptr || maxItems == 0) {
        return 0;
    }

    const uint8_t limit = count_ < maxItems ? count_ : maxItems;
    for (uint8_t i = 0; i < limit; ++i) {
        const uint8_t offset = static_cast<uint8_t>(i + 1);
        const uint8_t slot = static_cast<uint8_t>((nextSlot_ + Config::HISTORY_CAPACITY - offset) % Config::HISTORY_CAPACITY);
        GuaHistoryItem item{};
        if (readSlot(slot, item)) {
            outItems[i] = item;
        }
    }
    return limit;
}

uint8_t StorageService::historyCount() const {
    return count_;
}

GuaHistoryItem StorageService::makeHistoryItem(const GuaResult& result) const {
    GuaHistoryItem item{};
    item.dateTime = result.dateTime;
    item.mode = result.mode;
    item.ganzhi = result.ganzhi;
    item.mainHexagramIndex = result.mainHexagramIndex;
    item.huHexagramIndex = result.huHexagramIndex;
    item.changedHexagramIndex = result.changedHexagramIndex;
    item.movingYao = result.movingYao;
    item.hasChangingYao = result.hasChangingYao;
    item.timeStatus = result.timeStatus;
    return item;
}

void StorageService::writeSlot(uint8_t slot, const GuaHistoryItem& item) {
    char key[16];
    slotKey(slot, key, sizeof(key));
    preferences_.putBytes(key, &item, sizeof(item));
}

bool StorageService::readSlot(uint8_t slot, GuaHistoryItem& item) {
    char key[16];
    slotKey(slot, key, sizeof(key));
    return preferences_.getBytes(key, &item, sizeof(item)) == sizeof(item);
}

}  // namespace CyberGua
