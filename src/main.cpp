#include <Arduino.h>

#include "core/display.h"
#include "core/input.h"
#include "ui/ui.h"

#include "audio/voice_manager.h"
#include "network/wifi_manager.h"
#include "character/jancok.h"

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("================================");
    Serial.println("        JANCOK AI SYSTEM");
    Serial.println("================================");

    displayInit();
    Serial.println("[OK] Display initialized");

    jancokInit();
    Serial.println("[OK] Character initialized");

    inputInit();
    Serial.println("[OK] Buttons initialized");

    if (voiceInit()) {
        Serial.println("[OK] Voice system ready");
    } else {
        Serial.println("[ERROR] Voice system failed");
        jancokSetMessage("Voice init failed");
        jancokSetState(STATE_ERROR);
    }

    if (wifiInit()) {
        Serial.println("[OK] WiFi connected");
    } else {
        Serial.println("[WARNING] WiFi unavailable");
        jancokSetMessage("WiFi unavailable");
    }

    uiInit();
    Serial.println("[OK] UI Engine initialized");
    Serial.println("JANCOK AI READY");
}

void loop() {
    jancokUpdate();

    bool upPressed = buttonPressed(buttons[0]);
    bool downPressed = buttonPressed(buttons[1]);
    bool okPressed = buttonPressed(buttons[2]);
    bool backPressed = buttonPressed(buttons[3]);

    if (upPressed) {
        uiHandleInput(UI_ACTION_UP);
    } else if (downPressed) {
        uiHandleInput(UI_ACTION_DOWN);
    } else if (okPressed) {
        uiHandleInput(UI_ACTION_OK);
    } else if (backPressed) {
        uiHandleInput(UI_ACTION_BACK);
    }

    if (uiTakeTalkRequest()) {
        Serial.println();
        Serial.println("================================");
        Serial.println("       START AI VOICE");
        Serial.println("================================");

        voiceRecordAndSend();

        Serial.println("VOICE PROCESS FINISHED");
    }

    uiUpdate();
    wifiUpdate();
    delay(5);
}
