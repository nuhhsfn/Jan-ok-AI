
#include "ai_client.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>
#include <esp_heap_caps.h>
#include <mbedtls/base64.h>

#include "../audio/microphone.h"
#include "../audio/speaker.h"

#include "../ui/chat/chat_ui.h"
#include "../character/jancok.h"
#include "../character/character_state.h"

// =====================================================
// SERVER CONFIGURATION
// =====================================================

#define SERVER_IP       "192.168.1.9"
#define SERVER_PORT     8001

#define CHAT_PATH       "/chat"
#define VOICE_PATH      "/voice/stream"

#define SESSION_ID      "jancok-device"

// =====================================================
// AUDIO CONFIGURATION
// =====================================================

#define SAMPLE_RATE       16000
#define RECORD_SECONDS    4
#define TOTAL_SAMPLES     (SAMPLE_RATE * RECORD_SECONDS)

#define AUDIO_BYTES       (TOTAL_SAMPLES * sizeof(int16_t))
#define WAV_HEADER_SIZE   44

#define RESPONSE_TIMEOUT  180000
#define CONNECT_TIMEOUT   15000

static const char *BOUNDARY = "JANCOK_AUDIO_BOUNDARY";


// =====================================================
// NETWORK HELPERS
// =====================================================

static bool writeAll(
    WiFiClient &client,
    const uint8_t *data,
    size_t length
) {
    size_t sent = 0;
    unsigned long started = millis();

    while (sent < length) {

        if (!client.connected()) {
            return false;
        }

        size_t written = client.write(
            data + sent,
            length - sent
        );

        if (written > 0) {

            sent += written;

            started = millis();

        } else {

            if (millis() - started > CONNECT_TIMEOUT) {
                return false;
            }

            jancokUpdate();
            delay(1);
        }
    }

    return true;
}

static bool writeText(
    WiFiClient &client,
    const String &text
) {
    return writeAll(
        client,
        (const uint8_t *)text.c_str(),
        text.length()
    );
}

static bool readRawByte(
    WiFiClient &client,
    uint8_t &value,
    uint32_t timeout
) {
    unsigned long started = millis();

    while (millis() - started < timeout) {

        if (client.available()) {

            int result = client.read();

            if (result >= 0) {

                value = (uint8_t)result;

                return true;
            }
        }

        if (!client.connected() && !client.available()) {
            return false;
        }

        jancokUpdate();
        delay(1);
    }

    return false;
}

static bool readRawLine(
    WiFiClient &client,
    String &line,
    uint32_t timeout
) {
    line = "";

    unsigned long started = millis();

    while (millis() - started < timeout) {

        uint8_t c;

        if (!readRawByte(client, c, 1000)) {

            if (!client.connected()) {
                return false;
            }

            continue;
        }

        if (c == '\n') {

            line.trim();

            return true;
        }

        if (c != '\r') {
            line += (char)c;
        }

        if (line.length() > 2048) {
            return false;
        }
    }

    return false;
}


// =====================================================
// HTTP RESPONSE
// =====================================================

struct HttpResponseInfo {

    int statusCode;

    int contentLength;

    bool chunked;
};


static bool readHttpHeaders(
    WiFiClient &client,
    HttpResponseInfo &info
) {
    info.statusCode = 0;
    info.contentLength = -1;
    info.chunked = false;

    String line;

    if (!readRawLine(client, line, CONNECT_TIMEOUT)) {
        Serial.println("[HTTP] Status line error");
        return false;
    }

    Serial.println("[HTTP] " + line);

    int firstSpace = line.indexOf(' ');

    if (firstSpace >= 0) {
        info.statusCode = line.substring(
            firstSpace + 1,
            firstSpace + 4
        ).toInt();
    }

    while (true) {
        if (!readRawLine(client, line, CONNECT_TIMEOUT)) {
            Serial.println("[HTTP] Header read error");
            return false;
        }

        if (line.length() == 0) {
            break;
        }

        String lower = line;
        lower.toLowerCase();

        if (lower.startsWith("content-length:")) {
            info.contentLength = lower.substring(15).toInt();
        }

        if (
            lower.startsWith("transfer-encoding:") &&
            lower.indexOf("chunked") >= 0
        ) {
            info.chunked = true;
        }
    }

    if (info.statusCode < 200 || info.statusCode >= 300) {
        Serial.printf(
            "[HTTP] Server returned %d\n",
            info.statusCode
        );

        // Baca response body error dari FastAPI.
        Serial.println("[HTTP] Error response body:");

        String errorBody;
        unsigned long started = millis();

        while (millis() - started < 5000) {
            if (client.available()) {
                int c = client.read();

                if (c >= 0) {
                    errorBody += (char)c;
                    started = millis();
                }
            } else if (!client.connected()) {
                break;
            } else {
                delay(1);
            }

            if (errorBody.length() >= 2048) {
                break;
            }
        }

        Serial.println(errorBody);
        return false;
    }

    return true;
}


// =====================================================
// HTTP BODY READER
// =====================================================

class HttpBodyReader {

public:

    WiFiClient *client;

    bool chunked;

    bool finished;

    bool needCRLF;

    int contentLength;

    int remaining;


    HttpBodyReader(
        WiFiClient &c,
        const HttpResponseInfo &info
    ) {

        client = &c;

        chunked = info.chunked;

        contentLength = info.contentLength;

        remaining = 0;

        finished = false;

        needCRLF = false;
    }


    int readByte() {

        if (finished) {
            return -1;
        }

        // NORMAL BODY

        if (!chunked) {

            if (contentLength == 0) {

                finished = true;

                return -1;
            }

            uint8_t value;

            if (!readRawByte(
                *client,
                value,
                RESPONSE_TIMEOUT
            )) {

                finished = true;

                return -1;
            }

            if (contentLength > 0) {
                contentLength--;
            }

            return value;
        }


        // CHUNK END

        if (needCRLF) {

            uint8_t ignored;

            if (
                !readRawByte(*client, ignored, 5000) ||
                !readRawByte(*client, ignored, 5000)
            ) {

                finished = true;

                return -1;
            }

            needCRLF = false;
        }


        // NEXT CHUNK SIZE

        if (remaining == 0) {

            String sizeLine;

            if (!readRawLine(
                *client,
                sizeLine,
                RESPONSE_TIMEOUT
            )) {

                finished = true;

                return -1;
            }

            int semicolon = sizeLine.indexOf(';');

            if (semicolon >= 0) {
                sizeLine = sizeLine.substring(0, semicolon);
            }

            sizeLine.trim();

            remaining = (int)strtol(
                sizeLine.c_str(),
                nullptr,
                16
            );

            if (remaining <= 0) {

                String trailer;

                while (readRawLine(
                    *client,
                    trailer,
                    5000
                )) {

                    if (trailer.length() == 0) {
                        break;
                    }
                }

                finished = true;

                return -1;
            }
        }


        // READ DATA

        uint8_t value;

        if (!readRawByte(
            *client,
            value,
            RESPONSE_TIMEOUT
        )) {

            finished = true;

            return -1;
        }

        remaining--;

        if (remaining == 0) {
            needCRLF = true;
        }

        return value;
    }


    bool readLine(String &line) {

        line = "";

        while (true) {

            int value = readByte();

            if (value < 0) {
                return line.length() > 0;
            }

            if (value == '\n') {

                line.trim();

                return true;
            }

            if (value != '\r') {
                line += (char)value;
            }

            if (line.length() > 8192) {

                Serial.println("[HTTP] NDJSON line too long");

                return false;
            }
        }
    }
};


// =====================================================
// WAV HEADER
// =====================================================

static void writeWavHeader(
    uint8_t *header,
    uint32_t dataSize
) {
    uint32_t fileSize = dataSize + 36;

    uint32_t sampleRate = SAMPLE_RATE;

    uint32_t byteRate = SAMPLE_RATE * 2;

    uint32_t subchunkSize = 16;

    uint16_t format = 1;

    uint16_t channels = 1;

    uint16_t blockAlign = 2;

    uint16_t bits = 16;

    memcpy(header, "RIFF", 4);

    memcpy(header + 4, &fileSize, 4);

    memcpy(header + 8, "WAVE", 4);

    memcpy(header + 12, "fmt ", 4);

    memcpy(header + 16, &subchunkSize, 4);

    memcpy(header + 20, &format, 2);

    memcpy(header + 22, &channels, 2);

    memcpy(header + 24, &sampleRate, 4);

    memcpy(header + 28, &byteRate, 4);

    memcpy(header + 32, &blockAlign, 2);

    memcpy(header + 34, &bits, 2);

    memcpy(header + 36, "data", 4);

    memcpy(header + 40, &dataSize, 4);
}


// =====================================================
// AUDIO MEMORY
// =====================================================

static int16_t *allocateAudioBuffer(size_t bytes) {

    int16_t *buffer = (int16_t *)heap_caps_malloc(
        bytes,
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT
    );

    if (buffer == nullptr) {
        buffer = (int16_t *)malloc(bytes);
    }

    return buffer;
}


// =====================================================
// RECORD AUDIO
// =====================================================

static bool recordAudio(int16_t *buffer) {

    if (buffer == nullptr) {
        return false;
    }

    Serial.println("[MIC] Recording 4 seconds...");

    jancokSetState(STATE_LISTENING);
    jancokSetMessage("Listening...");
    chatUISetStatus("Listening...");

    size_t totalRead = 0;

    while (totalRead < TOTAL_SAMPLES) {

        size_t received = 0;

        bool result = micRead(
            buffer + totalRead,
            TOTAL_SAMPLES - totalRead,
            received
        );

        if (!result || received == 0) {

            Serial.println("[MIC] Read failed");

            return false;
        }

        totalRead += received;
    }

    Serial.printf(
        "[MIC] Recorded %u samples\n",
        (unsigned int)totalRead
    );

    jancokSetState(STATE_THINKING);
    jancokSetMessage("Thinking...");
    return true;
}


// =====================================================
// SEND WAV MULTIPART
// =====================================================

static bool sendVoiceRequest(
    WiFiClient &client,
    int16_t *audioBuffer
) {
    uint8_t wavHeader[WAV_HEADER_SIZE];

    writeWavHeader(
        wavHeader,
        AUDIO_BYTES
    );

    String sessionPart =
        String("--") + BOUNDARY + "\r\n"
        "Content-Disposition: form-data; name=\"session_id\"\r\n\r\n"
        SESSION_ID "\r\n";

    String audioPart =
        String("--") + BOUNDARY + "\r\n"
        "Content-Disposition: form-data; name=\"file\"; filename=\"recording.wav\"\r\n"
        "Content-Type: audio/wav\r\n\r\n";

    String ending =
        String("\r\n--") + BOUNDARY + "--\r\n";

    size_t contentLength =
        sessionPart.length() +
        audioPart.length() +
        WAV_HEADER_SIZE +
        AUDIO_BYTES +
        ending.length();

    String request =
        String("POST ") + VOICE_PATH + " HTTP/1.1\r\n" +
        "Host: " + SERVER_IP + "\r\n" +
        "Content-Type: multipart/form-data; boundary=" +
        BOUNDARY + "\r\n" +
        "Content-Length: " + String(contentLength) + "\r\n" +
        "Connection: close\r\n\r\n";

    if (!writeText(client, request)) return false;

    if (!writeText(client, sessionPart)) return false;

    if (!writeText(client, audioPart)) return false;

    if (!writeAll(
        client,
        wavHeader,
        WAV_HEADER_SIZE
    )) return false;

    if (!writeAll(
        client,
        (const uint8_t *)audioBuffer,
        AUDIO_BYTES
    )) return false;

    if (!writeText(client, ending)) return false;

    Serial.println("[HTTP] WAV uploaded");

    return true;
}


// =====================================================
// BASE64 AUDIO DECODER
// =====================================================

static bool playBase64Audio(const char *encoded) {

    if (
        encoded == nullptr ||
        strlen(encoded) == 0
    ) {
        return false;
    }

    alignas(4) static uint8_t decoded[4096];

    size_t outputLength = 0;

    int result = mbedtls_base64_decode(
        decoded,
        sizeof(decoded),
        &outputLength,
        (const unsigned char *)encoded,
        strlen(encoded)
    );

    if (result != 0 || outputLength == 0) {

        Serial.println("[AUDIO] Base64 decode error");

        return false;
    }

    if (outputLength % 2 != 0) {

        Serial.println("[AUDIO] Invalid PCM length");

        return false;
    }

    return speakerPlay(
        (const int16_t *)decoded,
        outputLength / sizeof(int16_t)
    );
}


// =====================================================
// PROCESS NDJSON STREAM
// =====================================================

static bool processVoiceStream(
    WiFiClient &client,
    const HttpResponseInfo &info
) {
    HttpBodyReader reader(client, info);

    String line;

    bool receivedDone = false;

    bool streamError = false;

    chatUISetStatus("Receiving response...");

    while (reader.readLine(line)) {

        if (line.length() == 0) {
            continue;
        }

        DynamicJsonDocument doc(8192);

        DeserializationError error =
            deserializeJson(doc, line);

        if (error) {

            Serial.println("[JSON] Parse error");

            continue;
        }

        const char *type = doc["type"] | "";


        // =============================================
        // TRANSCRIPT
        // =============================================

        if (strcmp(type, "transcript") == 0) {

            const char *text = doc["text"] | "";

            Serial.println();

            Serial.println("[TRANSCRIPT]");

            Serial.println(text);

            chatUISetTranscript(String(text));

            chatUISetStatus("Thinking...");
        }


        // =============================================
        // TOKEN
        // =============================================

        else if (strcmp(type, "token") == 0) {

            const char *text = doc["text"] | "";

            Serial.print(text);

            chatUIAppendReply(String(text));

            jancokSetState(STATE_THINKING);
            chatUISetStatus("Jancok is thinking...");
        }


        // =============================================
        // AUDIO GENERATING
        // =============================================

        else if (strcmp(type, "audio_generating") == 0) {

            Serial.println();

            Serial.println("[AUDIO] Generating speech...");

            jancokSetState(STATE_THINKING);
            chatUISetStatus("Preparing voice...");
        }


        // =============================================
        // AUDIO START
        // =============================================

        else if (strcmp(type, "audio_start") == 0) {

            int sampleRate = doc["sample_rate"] | 0;

            int channels = doc["channels"] | 0;

            int bits = doc["bits_per_sample"] | 0;

            Serial.printf(
                "\n[AUDIO] %d Hz, %d channel, %d bit\n",
                sampleRate,
                channels,
                bits
            );

            if (
                sampleRate != 16000 ||
                channels != 1 ||
                bits != 16
            ) {

                Serial.println("[AUDIO] Unsupported format");

                chatUISetStatus("Unsupported audio");

                streamError = true;

                break;
            }

            jancokSetState(STATE_SPEAKING);
            jancokSetMessage("Speaking...");
            chatUISetStatus("Speaking...");
        }


        // =============================================
        // AUDIO CHUNK
        // =============================================

        else if (strcmp(type, "audio_chunk") == 0) {

            const char *data = doc["data"] | "";

            jancokSetState(STATE_SPEAKING);
            chatUISetStatus("Speaking...");

            if (!playBase64Audio(data)) {

                Serial.println("[AUDIO] Playback error");

                chatUISetStatus("Audio playback error");

                streamError = true;

                break;
            }
        }


        // =============================================
        // AUDIO END
        // =============================================

        else if (strcmp(type, "audio_end") == 0) {

            Serial.println("\n[AUDIO] Playback stream ended");

            chatUISetStatus("Finishing...");
        }


        // =============================================
        // DONE
        // =============================================

        else if (strcmp(type, "done") == 0) {

            Serial.println("\n\n[JANCOK] Response complete");

            chatUISetStatus("Response complete");
            jancokSetState(STATE_HAPPY);
            jancokSetMessage("Done!");

            receivedDone = true;

            break;
        }


        // =============================================
        // ERROR
        // =============================================

        else if (strcmp(type, "error") == 0) {

            const char *message =
                doc["message"] | "Unknown error";

            Serial.print("[SERVER ERROR] ");

            Serial.println(message);

            chatUISetStatus("Server error");
            jancokSetState(STATE_ERROR);
            jancokSetMessage("Server error");

            streamError = true;

            break;
        }
    }

    return receivedDone && !streamError;
}


// =====================================================
// AI VOICE
// =====================================================

bool aiVoice() {

    chatUIBegin("VOICE");

    chatUISetStatus("Checking WiFi...");

    if (WiFi.status() != WL_CONNECTED) {

        Serial.println("[AI] WiFi disconnected");

        chatUISetStatus("WiFi disconnected");
        jancokSetState(STATE_ERROR);
        return false;
    }

    int16_t *audioBuffer = allocateAudioBuffer(
        AUDIO_BYTES
    );

    if (audioBuffer == nullptr) {

        Serial.println("[AI] Audio memory allocation failed");

        chatUISetStatus("Memory error");
        jancokSetState(STATE_ERROR);
        return false;
    }

    bool recorded = recordAudio(audioBuffer);

    if (!recorded) {

        free(audioBuffer);

        chatUISetStatus("Recording failed");
        jancokSetState(STATE_ERROR);
        return false;
    }

    WiFiClient client;

    client.setTimeout(RESPONSE_TIMEOUT);

    Serial.println("[AI] Connecting to server...");

    chatUISetStatus("Connecting server...");

    if (!client.connect(
        SERVER_IP,
        SERVER_PORT
    )) {

        Serial.println("[AI] Server connection failed");

        free(audioBuffer);

        chatUISetStatus("Server unavailable");
        jancokSetState(STATE_ERROR);
        return false;
    }

    chatUISetStatus("Uploading audio...");

    if (!sendVoiceRequest(
        client,
        audioBuffer
    )) {

        Serial.println("[AI] Upload failed");

        client.stop();

        free(audioBuffer);

        chatUISetStatus("Upload failed");
        jancokSetState(STATE_ERROR);
        return false;
    }

    free(audioBuffer);

    HttpResponseInfo info;

    if (!readHttpHeaders(
        client,
        info
    )) {

        Serial.println("[AI] HTTP response error");

        client.stop();

        chatUISetStatus("HTTP error");
        jancokSetState(STATE_ERROR);
        return false;
    }

    Serial.println("[AI] Streaming response started");

    bool result = processVoiceStream(
        client,
        info
    );

    client.stop();

    if (!result) {

        chatUISetStatus("Conversation failed");
        jancokSetState(STATE_ERROR);

    } else {

        chatUISetStatus("Done - BACK to exit");
    }

    return result;
}


// =====================================================
// NORMAL TEXT CHAT
// aiChat()
// =====================================================

bool aiChat(
    const String &message,
    String &reply
) {
    reply = "";

    chatUIBegin("TEXT");

    chatUISetTranscript(message);

    chatUISetStatus("Thinking...");
    jancokSetState(STATE_THINKING);

    if (WiFi.status() != WL_CONNECTED) {

        Serial.println("[CHAT] WiFi disconnected");

        chatUISetStatus("WiFi disconnected");

        return false;
    }

    WiFiClient client;

    client.setTimeout(RESPONSE_TIMEOUT);

    if (!client.connect(
        SERVER_IP,
        SERVER_PORT
    )) {

        Serial.println("[CHAT] Server connection failed");

        chatUISetStatus("Server unavailable");

        return false;
    }

    DynamicJsonDocument requestDoc(2048);

    requestDoc["message"] = message;

    requestDoc["session_id"] = SESSION_ID;

    String requestBody;

    serializeJson(
        requestDoc,
        requestBody
    );

    String request =
        String("POST ") + CHAT_PATH + " HTTP/1.1\r\n" +
        "Host: " + SERVER_IP + "\r\n" +
        "Content-Type: application/json\r\n" +
        "Content-Length: " + String(requestBody.length()) + "\r\n" +
        "Connection: close\r\n\r\n";

    if (
        !writeText(client, request) ||
        !writeText(client, requestBody)
    ) {

        client.stop();

        chatUISetStatus("Request failed");

        return false;
    }

    HttpResponseInfo info;

    if (!readHttpHeaders(
        client,
        info
    )) {

        client.stop();

        chatUISetStatus("HTTP error");

        return false;
    }

    HttpBodyReader reader(
        client,
        info
    );

    String responseBody;

    while (true) {

        int value = reader.readByte();

        if (value < 0) {
            break;
        }

        responseBody += (char)value;

        if (responseBody.length() > 16000) {

            Serial.println("[CHAT] Response too large");

            client.stop();

            chatUISetStatus("Response too large");

            return false;
        }
    }

    client.stop();

    DynamicJsonDocument responseDoc(8192);

    DeserializationError error =
        deserializeJson(
            responseDoc,
            responseBody
        );

    if (error) {

        Serial.println("[CHAT] JSON response error");

        chatUISetStatus("JSON error");

        return false;
    }

    reply = responseDoc["reply"] | "";

    if (reply.length() == 0) {

        Serial.println("[CHAT] Empty reply");

        chatUISetStatus("Empty response");

        return false;
    }

    Serial.println("[JANCOK]");

    Serial.println(reply);

    chatUISetReply(reply);

    chatUISetStatus("Response complete");
    jancokSetState(STATE_HAPPY);
    jancokSetMessage("Done!");

    return true;
}
