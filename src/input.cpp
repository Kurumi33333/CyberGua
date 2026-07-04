#include "input.h"

#include "config.h"
#include "pins.h"

namespace CyberGua {

void InputDriver::begin() {
    topButton_.pin = Pins::BUTTON_TOP;
    bottomButton_.pin = Pins::BUTTON_BOTTOM;

    pinMode(topButton_.pin, INPUT_PULLUP);
    pinMode(bottomButton_.pin, INPUT_PULLUP);

    topButton_.stableLevel = digitalRead(topButton_.pin);
    topButton_.lastReadLevel = topButton_.stableLevel;
    bottomButton_.stableLevel = digitalRead(bottomButton_.pin);
    bottomButton_.lastReadLevel = bottomButton_.stableLevel;

    Serial.println("[INPUT] buttons initialized");
}

InputEvent InputDriver::poll() {
    const uint32_t now = millis();

    InputEvent topEvent = updateButton(
        topButton_,
        InputEvent::ButtonTopShort,
        InputEvent::ButtonTopLong,
        now
    );
    if (topEvent != InputEvent::None) {
        return topEvent;
    }

    return updateButton(
        bottomButton_,
        InputEvent::ButtonBottomShort,
        InputEvent::ButtonBottomLong,
        now
    );
}

InputEvent InputDriver::updateButton(ButtonState& button, InputEvent shortEvent, InputEvent longEvent, uint32_t nowMs) {
    const bool readLevel = digitalRead(button.pin);

    if (readLevel != button.lastReadLevel) {
        button.lastReadLevel = readLevel;
        button.lastChangeMs = nowMs;
    }

    if ((nowMs - button.lastChangeMs) < Config::BUTTON_DEBOUNCE_MS) {
        return InputEvent::None;
    }

    if (readLevel != button.stableLevel) {
        button.stableLevel = readLevel;

        if (button.stableLevel == Pins::BUTTON_ACTIVE_LEVEL) {
            button.pressedAtMs = nowMs;
            button.longReported = false;
            return InputEvent::None;
        }

        if (!button.longReported) {
            return shortEvent;
        }
        return InputEvent::None;
    }

    if (button.stableLevel == Pins::BUTTON_ACTIVE_LEVEL && !button.longReported) {
        if ((nowMs - button.pressedAtMs) >= Config::BUTTON_LONG_PRESS_MS) {
            button.longReported = true;
            return longEvent;
        }
    }

    return InputEvent::None;
}

}  // namespace CyberGua
