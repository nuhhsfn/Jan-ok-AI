#include "display.h"
#include "../../include/pins.h"
#include <SPI.h>

static int chatX = 2;
static int chatY = 26;

static const int CHAT_LINE_HEIGHT = 10;
static const int CHAT_MAX_X = 124;
static const int CHAT_MAX_Y = 154;

Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

void displayInit() {
    SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);

    tft.initR(INITR_BLACKTAB);
    tft.setRotation(0);
    tft.fillScreen(ST77XX_BLACK);
    tft.setTextWrap(false);
    tft.setTextSize(1);
    tft.setTextColor(ST77XX_WHITE);
}

void displayChatStart() {
    tft.fillScreen(ST77XX_BLACK);

    tft.setTextSize(1);
    tft.setTextColor(ST77XX_CYAN);
    tft.setCursor(2, 3);
    tft.print("JANCOK AI");

    tft.drawFastHLine(
        0, 17, 128, ST77XX_BLUE
    );

    tft.setTextColor(ST77XX_WHITE);

    chatX = 2;
    chatY = 26;

    tft.setCursor(chatX, chatY);
}

void displayChatAppend(const String &text) {
    for (size_t i = 0; i < text.length(); i++) {
        char c = text[i];

        if (c == '\r') {
            continue;
        }

        if (c == '\n') {
            chatX = 2;
            chatY += CHAT_LINE_HEIGHT;
        } else {
            if (chatX + 6 > CHAT_MAX_X) {
                chatX = 2;
                chatY += CHAT_LINE_HEIGHT;
            }

            tft.setCursor(chatX, chatY);
            tft.write(c);

            chatX += 6;
        }

        if (chatY > CHAT_MAX_Y) {
            tft.fillRect(
                0, 19, 128, 141,
                ST77XX_BLACK
            );

            chatX = 2;
            chatY = 26;
        }

        delay(8);
    }
}

void displayChatMessage(const String &text) {
    displayChatStart();
    displayChatAppend(text);
}