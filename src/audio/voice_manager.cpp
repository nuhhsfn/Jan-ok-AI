#include "voice_manager.h"

#include "microphone.h"
#include "speaker.h"
#include "../ai/ai_client.h"
#include "../character/jancok.h"

static bool voiceReady = false;

bool voiceInit() {
    Serial.println();
    Serial.println("===== VOICE INIT =====");

    if (!micInit()) {
        Serial.println("[ERROR] Microphone initialization failed");
        jancokSetMessage("Mic init failed");
        jancokSetState(STATE_ERROR);
        return false;
    }

    Serial.println("[OK] Microphone ready");

    if (!speakerInit()) {
        Serial.println("[ERROR] Speaker initialization failed");
        micStop();
        jancokSetMessage("Speaker init failed");
        jancokSetState(STATE_ERROR);
        return false;
    }

    Serial.println("[OK] Speaker ready");
    voiceReady = true;

    Serial.println("===== VOICE READY =====");
    return true;
}

bool voiceRecordAndSend() {
    if (!voiceReady) {
        Serial.println("[VOICE] System not ready");
        jancokSetMessage("Voice unavailable");
        jancokSetState(STATE_ERROR);
        return false;
    }

    Serial.println();
    Serial.println("[VOICE] Starting conversation");

    jancokSetMessage("Listening...");
    jancokSetState(STATE_LISTENING);

    bool result = aiVoice();

    if (result) {
        Serial.println("[VOICE] AI success");
        jancokSetMessage("Done!");
        jancokSetState(STATE_HAPPY);
    } else {
        Serial.println("[VOICE] AI failed");
        jancokSetMessage("Conversation failed");
        jancokSetState(STATE_ERROR);
    }

    return result;
}
