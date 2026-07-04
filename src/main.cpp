#include <Arduino.h>
#include <TFT_eSPI.h>
#include <esp_system.h>

#include "gua_engine.h"
#include "ui.h"

static constexpr int PIN_POWER_ON = 15;

static constexpr int PIN_BUTTON_BOOT = 0;
static constexpr int PIN_BUTTON_SIDE = 14;

TFT_eSPI tft = TFT_eSPI();

CyberGua::GuaResult currentGua{};
bool lastBootButton = true;
bool lastSideButton = true;

static bool buttonPressed(int pin, bool& lastState) {
    bool now = digitalRead(pin);
    bool pressed = lastState == HIGH && now == LOW;
    lastState = now;
    return pressed;
}

static void regenerateGua() {
    uint32_t seed = micros() ^ millis() ^ esp_random();
    currentGua = CyberGua::generate(seed);

    CyberGua::UI::drawGua(tft, currentGua);

    Serial.println("=== CyberGua Result ===");
    Serial.print("Seed: ");
    Serial.println(currentGua.seed);

    Serial.print("Upper: ");
    Serial.println(CyberGua::guaName(currentGua.upperGua));

    Serial.print("Lower: ");
    Serial.println(CyberGua::guaName(currentGua.lowerGua));

    Serial.print("Lines bottom->top: ");
    for (int i = 0; i < 6; i++) {
        Serial.print(currentGua.lines[i] == CyberGua::LineType::Yang ? "1" : "0");
    }
    Serial.println();
}

void setup() {
    Serial.begin(115200);
    delay(300);

    pinMode(PIN_POWER_ON, OUTPUT);
    digitalWrite(PIN_POWER_ON, HIGH);

    pinMode(PIN_BUTTON_BOOT, INPUT_PULLUP);
    pinMode(PIN_BUTTON_SIDE, INPUT_PULLUP);

    CyberGua::UI::begin(tft);
    CyberGua::UI::drawBoot(tft);

    Serial.println();
    Serial.println("CyberGua booting...");

    delay(600);
    regenerateGua();

    Serial.println("CyberGua ready.");
}

void loop() {
    if (buttonPressed(PIN_BUTTON_BOOT, lastBootButton) || buttonPressed(PIN_BUTTON_SIDE, lastSideButton)) {
        regenerateGua();
        delay(180);
    }

    delay(10);
}
