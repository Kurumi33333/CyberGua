#include "input.h"

#include "config.h"
#include "pins.h"

namespace CyberGua {

void InputDriver::begin() {
    nextButton_.pin = Pins::BUTTON_NEXT;
    confirmButton_.pin = Pins::BUTTON_CONFIRM;

    pinMode(nextButton_.pin, INPUT_PULLUP);
    pinMode(confirmButton_.pin, INPUT_PULLUP);

    nextButton_.stableLevel = digitalRead(nextButton_.pin);
    nextButton_.lastReadLevel = nextButton_.stableLevel;
    confirmButton_.stableLevel = digitalRead(confirmButton_.pin);
    confirmButton_.lastReadLevel = confirmButton_.stableLevel;

    Serial.println("[INPUT] buttons initialized");
}

InputEvent InputDriver::poll() {
    const uint32_t now = millis();

    InputEvent nextEvent = updateButton(
        nextButton_,
        InputEvent::ButtonNextShort,
        InputEvent::ButtonNextLong,
        now
    );
    if (nextEvent != InputEvent::None) {
        return nextEvent;
    }

    return updateButton(
        confirmButton_,
        InputEvent::ButtonConfirmShort,
        InputEvent::ButtonConfirmLong,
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
