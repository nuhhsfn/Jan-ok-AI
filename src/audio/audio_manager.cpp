#include "audio_manager.h"

#include "microphone.h"
#include "speaker.h"

static bool audioReady = false;
static bool recording = false;

static int16_t micBuffer[256];

bool audioInit() {

    Serial.println();
    Serial.println("=== NEXUS AUDIO INIT ===");

    if (!micInit()) {
        Serial.println("Microphone initialization failed!");
        return false;
    }

    if (!speakerInit()) {
        Serial.println("Speaker initialization failed!");
        micStop();
        return false;
    }

    audioReady = true;

    Serial.println("NEXUS AUDIO READY");

    return true;
}

void audioSetRecording(bool enabled) {

    if (!audioReady) {
        return;
    }

    recording = enabled;

    if (recording) {
        Serial.println("NEXUS: LISTENING...");
    } else {
        Serial.println("NEXUS: STOP LISTENING");
    }
}

bool audioIsRecording() {
    return recording;
}

void audioRecord() {

    if (!audioReady || !recording) {
        return;
    }

    size_t samplesRead = 0;

    if (micRead(
        micBuffer,
        256,
        samplesRead
    )) {

        if (samplesRead > 0) {

            int32_t peak = 0;

            for (size_t i = 0; i < samplesRead; i++) {

                int32_t value = abs((int32_t)micBuffer[i]);

                if (value > peak) {
                    peak = value;
                }
            }

            static unsigned long lastPrint = 0;

            if (millis() - lastPrint >= 500) {

                Serial.print("MIC LEVEL: ");
                Serial.println(peak);

                lastPrint = millis();
            }
        }
    }
}

void audioPlay(const int16_t *buffer, size_t samples) {

    if (!audioReady) {
        return;
    }

    if (buffer == nullptr || samples == 0) {
        return;
    }

    speakerPlay(buffer, samples);
}