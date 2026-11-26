#include "chat_ui.h"

#include "../../core/display.h"
#include "../../character/jancok.h"

#define CHAT_BG       0x0000
#define CHAT_WHITE    0xFFFF
#define CHAT_CYAN     0x07FF
#define CHAT_YELLOW   0xFFE0
#define CHAT_GRAY     0x8410
#define CHAT_GREEN    0x07E0
#define CHAT_DARK     0x2104

static String transcriptText;
static String replyText;
static String statusText;
static String screenTitle;

static const int MAX_REPLY_LENGTH = 300;
static const int MAX_TRANSCRIPT_LENGTH = 100;

static void drawWrappedText(
    const String &text,
    int startX,
    int startY,
    int maxLines,
    uint16_t color
) {
    int x = startX;
    int y = startY;
    int lines = 0;

    tft.setTextSize(1);
    tft.setTextColor(color);

    for (unsigned int i = 0; i < text.length(); i++) {

        char c = text.charAt(i);

        if (c == '\n') {
            x = startX;
            y += 9;
            lines++;

            if (lines >= maxLines) break;

            continue;
        }

        if (x > 121) {
            x = startX;
            y += 9;
            lines++;

            if (lines >= maxLines) break;
        }

        tft.setCursor(x, y);
        tft.write(c);

        x += 6;
    }
}

static void drawHeader() {

    tft.fillRect(
        0,
        0,
        128,
        20,
        CHAT_DARK
    );

    tft.setTextSize(1);
    tft.setTextColor(CHAT_CYAN);

    tft.setCursor(4, 7);
    tft.print("JANCOK AI");

    tft.setTextColor(CHAT_WHITE);

    tft.setCursor(75, 7);
    tft.print(screenTitle);

    tft.drawFastHLine(
        0,
        20,
        128,
        CHAT_CYAN
    );
}

static void drawChat() {

    tft.fillScreen(CHAT_BG);

    drawHeader();

    // USER SECTION

    tft.setTextSize(1);
    tft.setTextColor(CHAT_YELLOW);

    tft.setCursor(4, 27);
    tft.print("YOU:");

    drawWrappedText(
        transcriptText,
        4,
        39,
        3,
        CHAT_WHITE
    );

    tft.drawFastHLine(
        4,
        69,
        120,
        CHAT_GRAY
    );

    // AI SECTION

    tft.setTextColor(CHAT_CYAN);

    tft.setCursor(4, 76);
    tft.print("JANCOK:");

    drawWrappedText(
        replyText,
        4,
        89,
        6,
        CHAT_WHITE
    );

    // STATUS BAR

    tft.fillRect(
        0,
        148,
        128,
        12,
        CHAT_DARK
    );

    tft.setTextColor(CHAT_GREEN);
    tft.setCursor(4, 151);

    tft.print(statusText);

    // Keep the character visible as a small animated icon in chat mode.
    jancokDraw();
}

void chatUIBegin(const String &title) {

    jancokSetCompactMode(true);
    screenTitle = title;

    transcriptText = "";
    replyText = "";

    statusText = "Initializing...";

    drawChat();
}

void chatUISetTranscript(const String &text) {

    transcriptText = text;

    if (transcriptText.length() > MAX_TRANSCRIPT_LENGTH) {
        transcriptText =
            transcriptText.substring(0, MAX_TRANSCRIPT_LENGTH);
    }

    drawChat();
}

void chatUISetReply(const String &text) {

    replyText = text;

    if (replyText.length() > MAX_REPLY_LENGTH) {
        replyText = replyText.substring(
            replyText.length() - MAX_REPLY_LENGTH
        );
    }

    drawChat();
}

void chatUIAppendReply(const String &text) {

    replyText += text;

    if (replyText.length() > MAX_REPLY_LENGTH) {
        replyText = replyText.substring(
            replyText.length() - MAX_REPLY_LENGTH
        );
    }

    drawChat();
}

void chatUISetStatus(const String &status) {

    statusText = status;

    tft.fillRect(
        0,
        148,
        128,
        12,
        CHAT_DARK
    );

    tft.setTextSize(1);
    tft.setTextColor(CHAT_GREEN);

    tft.setCursor(4, 151);
    tft.print(statusText);
}

void chatUIClear() {

    transcriptText = "";
    replyText = "";
    statusText = "";

    drawChat();
}
