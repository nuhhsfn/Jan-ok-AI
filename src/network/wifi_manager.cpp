#include "wifi_manager.h"
#include <WiFi.h>

// GANTI dengan WiFi milikmu
#define WIFI_SSID "hasib"
#define WIFI_PASSWORD "najwa3131"

bool wifiInit() {
    Serial.println();
    Serial.println("Connecting to WiFi...");

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int timeout = 0;

    while (WiFi.status() != WL_CONNECTED && timeout < 40) {
        delay(500);
        Serial.print(".");
        timeout++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println();
        Serial.println("WIFI CONNECTED");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
        return true;
    }

    Serial.println();
    Serial.println("WIFI CONNECTION FAILED");
    return false;
}

void wifiUpdate() {
    static unsigned long lastCheck = 0;

    if (millis() - lastCheck >= 3000) {
        lastCheck = millis();

        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("WiFi disconnected. Reconnecting...");
            WiFi.reconnect();
        }
    }
}

bool wifiConnected() {
    return WiFi.status() == WL_CONNECTED;
}