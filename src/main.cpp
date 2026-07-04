#include <Arduino.h>

#include "app.h"

CyberGua::CyberGuaApp app;

void setup() {
    app.begin();
}

void loop() {
    app.update();
}
