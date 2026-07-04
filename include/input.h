#pragma once

#include <Arduino.h>

#include "types.h"

namespace CyberGua {

class InputDriver {
public:
    void begin();
    InputEvent poll();

private:
    struct ButtonState {
        int pin = -1;
        bool stableLevel = HIGH;
        bool lastReadLevel = HIGH;
        uint32_t lastChangeMs = 0;
        uint32_t pressedAtMs = 0;
        bool longReported = false;
    };

    InputEvent updateButton(ButtonState& button, InputEvent shortEvent, InputEvent longEvent, uint32_t nowMs);

    ButtonState nextButton_{};
    ButtonState confirmButton_{};
};

}  // namespace CyberGua
