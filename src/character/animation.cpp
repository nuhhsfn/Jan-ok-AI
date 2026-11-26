#include "animation.h"

static bool blinkEnabled = true;
static bool blinking = false;

static unsigned long lastBlinkTime = 0;
static unsigned long blinkDuration = 150;
static unsigned long nextBlinkInterval = 3000;

void animationInit() {
    randomSeed(micros());

    blinkEnabled = true;
    blinking = false;

    lastBlinkTime = millis();
    nextBlinkInterval = random(2000, 5000);
}

bool animationUpdate() {
    if (!blinkEnabled) {
        if (blinking) {
            blinking = false;
            return true;
        }
        return false;
    }

    unsigned long now = millis();

    if (!blinking) {
        if (now - lastBlinkTime >= nextBlinkInterval) {
            blinking = true;
            lastBlinkTime = now;
            return true;
        }
    }
    else {
        if (now - lastBlinkTime >= blinkDuration) {
            blinking = false;
            lastBlinkTime = now;
            nextBlinkInterval = random(2000, 5000);
            return true;
        }
    }

    return false;
}

bool animationBlinking() {
    return blinking;
}

bool animationIsEnable() {
    return blinkEnabled;
}

void animationToggle() {
    blinkEnabled = !blinkEnabled;

    if (!blinkEnabled) {
        blinking = false;
    }
}

void animationSetEnable(bool enabled) {
    blinkEnabled = enabled;

    if (!enabled) {
        blinking = false;
    }
}
