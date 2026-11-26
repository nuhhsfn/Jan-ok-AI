#pragma once

#include <Arduino.h>

struct Button {
    uint8_t pin;
    bool lastState;
    bool stableState;
    unsigned long lastChange;
};

void inputInit();
bool buttonPressed(Button &button);
extern Button buttons[4];