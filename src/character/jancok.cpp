#include "jancok.h"

#include "../core/display.h"
#include "animation.h"
#include "character_state.h"

// =====================================================
// CHARACTER VARIABLES
// =====================================================

static unsigned long lastAnimation = 0;
static unsigned long lastMouthFrame = 0;

static bool mouthOpen = false;
static uint8_t thinkingFrame = 0;

static String currentMessage = "";
static bool compactMode = false;

static const uint16_t COLOR_BG = 0x0000;
static const uint16_t COLOR_FACE = 0x18E3;
static const uint16_t COLOR_CYAN = 0x07FF;
static const uint16_t COLOR_WHITE = 0xFFFF;
static const uint16_t COLOR_YELLOW = 0xFFE0;
static const uint16_t COLOR_GREEN = 0x07E0;
static const uint16_t COLOR_RED = 0xF800;
static const uint16_t COLOR_BLUE = 0x001F;

// =====================================================
// DRAW HEADER
// =====================================================

static void drawHeader() {
    tft.fillRect(0, 0, 128, 20, COLOR_BG);

    tft.setTextSize(1);
    tft.setTextColor(COLOR_CYAN);
    tft.setCursor(7, 7);
    tft.print("JANCOK AI");

    tft.setTextColor(COLOR_WHITE);
    tft.setCursor(91, 7);
    tft.print("V1.0");

    tft.drawFastHLine(0, 20, 128, COLOR_BLUE);
}

// =====================================================
// DRAW EYES
// =====================================================

static void drawEyes(CharacterState state) {
    int leftX = 43;
    int rightX = 85;
    int eyeY = 65;

    if (animationBlinking()) {
        tft.drawFastHLine(
            leftX - 8, eyeY, 16, COLOR_CYAN
        );

        tft.drawFastHLine(
            rightX - 8, eyeY, 16, COLOR_CYAN
        );

        return;
    }

    int pupilOffsetX = 0;
    int pupilOffsetY = 0;

    if (state == STATE_LISTENING) {
        pupilOffsetY = 2;
    }

    if (state == STATE_THINKING) {
        pupilOffsetX = 3;
        pupilOffsetY = -2;
    }

    if (state == STATE_ERROR) {
        tft.drawLine(leftX - 8, eyeY - 5, leftX + 8, eyeY + 5, COLOR_RED);
        tft.drawLine(leftX - 8, eyeY + 5, leftX + 8, eyeY - 5, COLOR_RED);
        tft.drawLine(rightX - 8, eyeY - 5, rightX + 8, eyeY + 5, COLOR_RED);
        tft.drawLine(rightX - 8, eyeY + 5, rightX + 8, eyeY - 5, COLOR_RED);
        return;
    }

    if (state == STATE_HAPPY) {
        tft.drawLine(
            leftX - 8, eyeY,
            leftX, eyeY - 5,
            COLOR_CYAN
        );

        tft.drawLine(
            leftX, eyeY - 5,
            leftX + 8, eyeY,
            COLOR_CYAN
        );

        tft.drawLine(
            rightX - 8, eyeY,
            rightX, eyeY - 5,
            COLOR_CYAN
        );

        tft.drawLine(
            rightX, eyeY - 5,
            rightX + 8, eyeY,
            COLOR_CYAN
        );

        return;
    }

    tft.fillCircle(
        leftX, eyeY, 9, COLOR_CYAN
    );

    tft.fillCircle(
        rightX, eyeY, 9, COLOR_CYAN
    );

    tft.fillCircle(
        leftX + pupilOffsetX,
        eyeY + pupilOffsetY,
        4,
        COLOR_BG
    );

    tft.fillCircle(
        rightX + pupilOffsetX,
        eyeY + pupilOffsetY,
        4,
        COLOR_BG
    );
}

// =====================================================
// DRAW MOUTH
// =====================================================

static void drawMouth(CharacterState state) {
    int centerX = 64;
    int mouthY = 96;

    if (state == STATE_SPEAKING) {
        if (mouthOpen) {
            tft.fillRoundRect(
                centerX - 10,
                mouthY - 8,
                20,
                17,
                6,
                COLOR_WHITE
            );
        } else {
            tft.drawFastHLine(
                centerX - 11,
                mouthY,
                22,
                COLOR_WHITE
            );
        }

        return;
    }

    if (state == STATE_ERROR) {
        tft.drawLine(centerX - 10, mouthY + 5, centerX, mouthY - 2, COLOR_RED);
        tft.drawLine(centerX, mouthY - 2, centerX + 10, mouthY + 5, COLOR_RED);
        return;
    }

    if (state == STATE_HAPPY) {
        tft.drawLine(
            centerX - 13, mouthY - 3,
            centerX, mouthY + 6,
            COLOR_WHITE
        );

        tft.drawLine(
            centerX, mouthY + 6,
            centerX + 13, mouthY - 3,
            COLOR_WHITE
        );

        return;
    }

    if (state == STATE_THINKING) {
        tft.fillCircle(
            centerX,
            mouthY,
            3,
            COLOR_WHITE
        );

        return;
    }

    tft.drawFastHLine(
        centerX - 10,
        mouthY,
        20,
        COLOR_WHITE
    );
}

// =====================================================
// STATUS TEXT
// =====================================================

static const char *getStateText(CharacterState state) {
    switch (state) {
        case STATE_IDLE:
            return "READY";

        case STATE_LISTENING:
            return "LISTENING";

        case STATE_THINKING:
            return "THINKING";

        case STATE_SPEAKING:
            return "SPEAKING";

        case STATE_HAPPY:
            return "HAPPY";

        case STATE_ERROR:
            return "ERROR";

        default:
            return "READY";
    }
}

static uint16_t getStateColor(CharacterState state) {
    switch (state) {
        case STATE_LISTENING:
            return COLOR_GREEN;

        case STATE_THINKING:
            return COLOR_YELLOW;

        case STATE_SPEAKING:
            return COLOR_CYAN;

        case STATE_HAPPY:
            return COLOR_GREEN;

        case STATE_ERROR:
            return COLOR_RED;

        default:
            return COLOR_WHITE;
    }
}

// =====================================================
// DRAW STATUS
// =====================================================

static void drawStatus(CharacterState state) {
    tft.fillRect(0, 126, 128, 34, COLOR_BG);

    tft.setTextSize(1);
    tft.setTextColor(getStateColor(state));

    String status = getStateText(state);
    int textWidth = status.length() * 6;

    int x = (128 - textWidth) / 2;

    tft.setCursor(x, 130);
    tft.print(status);

    if (state == STATE_THINKING) {
        for (uint8_t i = 0; i < 3; i++) {
            int xDot = 48 + (i * 12);

            if (i <= thinkingFrame) {
                tft.fillCircle(
                    xDot,
                    148,
                    2,
                    COLOR_YELLOW
                );
            } else {
                tft.drawCircle(
                    xDot,
                    148,
                    2,
                    COLOR_YELLOW
                );
            }
        }
    } else {
        tft.setTextColor(COLOR_WHITE);
        tft.setCursor(40, 148);
        tft.print("NEXUS");
    }
}

// =====================================================
// DRAW MESSAGE
// =====================================================

static void drawMessage() {
    tft.fillRect(4, 112, 120, 13, COLOR_BG);

    if (currentMessage.length() == 0) {
        return;
    }

    tft.setTextSize(1);
    tft.setTextColor(COLOR_WHITE);
    tft.setCursor(5, 115);

    String message = currentMessage;

    if (message.length() > 19) {
        message = message.substring(0, 19);
    }

    tft.print(message);
}

// =====================================================
// MAIN DRAW
// =====================================================

void jancokDraw() {
    CharacterState state = getCharacterState();

    // Compact animated indicator in chat header.
    if (compactMode) {
        tft.fillRect(103, 1, 24, 18, COLOR_BG);

        if (state == STATE_ERROR) {
            tft.drawLine(107, 5, 113, 11, COLOR_RED);
            tft.drawLine(113, 5, 107, 11, COLOR_RED);
            tft.drawLine(117, 5, 123, 11, COLOR_RED);
            tft.drawLine(123, 5, 117, 11, COLOR_RED);
            tft.drawFastHLine(111, 15, 9, COLOR_RED);
        } else {
            uint16_t eyeColor = (state == STATE_LISTENING) ? COLOR_GREEN :
                                (state == STATE_THINKING) ? COLOR_YELLOW :
                                (state == STATE_HAPPY) ? COLOR_GREEN :
                                COLOR_CYAN;

            if (animationBlinking()) {
                tft.drawFastHLine(106, 8, 6, eyeColor);
                tft.drawFastHLine(117, 8, 6, eyeColor);
            } else if (state == STATE_HAPPY) {
                tft.drawLine(106, 8, 109, 4, eyeColor);
                tft.drawLine(109, 4, 112, 8, eyeColor);
                tft.drawLine(117, 8, 120, 4, eyeColor);
                tft.drawLine(120, 4, 123, 8, eyeColor);
            } else {
                tft.fillCircle(109, 7, 3, eyeColor);
                tft.fillCircle(120, 7, 3, eyeColor);
            }

            if (state == STATE_SPEAKING && mouthOpen) {
                tft.fillCircle(114, 14, 3, COLOR_WHITE);
            } else if (state == STATE_THINKING) {
                tft.fillCircle(114, 14, 2, COLOR_YELLOW);
            } else if (state == STATE_HAPPY) {
                tft.drawLine(110, 13, 114, 16, COLOR_WHITE);
                tft.drawLine(114, 16, 118, 13, COLOR_WHITE);
            } else {
                tft.drawFastHLine(110, 14, 9, COLOR_WHITE);
            }
        }
        return;
    }

    tft.fillScreen(COLOR_BG);
    drawHeader();

    tft.fillRoundRect(15, 30, 98, 88, 18, COLOR_FACE);
    tft.drawRoundRect(15, 30, 98, 88, 18, COLOR_YELLOW);
    tft.drawFastHLine(28, 43, 72, COLOR_BLUE);

    drawEyes(state);
    drawMouth(state);
    drawMessage();
    drawStatus(state);
}

void jancokInit() {
    compactMode = false;
    animationInit();

    setCharacterState(STATE_IDLE);

    mouthOpen = false;
    thinkingFrame = 0;
    currentMessage = "";

    lastAnimation = millis();
    lastMouthFrame = millis();

    jancokDraw();
}

// =====================================================
// SET STATE
// =====================================================

void jancokSetState(CharacterState state) {
    if (getCharacterState() == state) {
        return;
    }

    setCharacterState(state);

    mouthOpen = false;
    lastMouthFrame = millis();

    jancokDraw();
}

CharacterState jancokGetState() {
    return getCharacterState();
}

// =====================================================
// SET MESSAGE
// =====================================================

void jancokSetMessage(const String &message) {
    currentMessage = message;
    jancokDraw();
}

void jancokClearMessage() {
    currentMessage = "";
    jancokDraw();
}

// =====================================================
// ANIMATION UPDATE
// =====================================================

void jancokSetCompactMode(bool enabled) {
    compactMode = enabled;
    jancokDraw();
}

void jancokUpdate() {
    unsigned long now = millis();

    bool redraw = false;

    // Eye blinking
    if (animationUpdate()) {
        redraw = true;
    }

    CharacterState state = getCharacterState();

    // Speaking mouth animation
    if (state == STATE_SPEAKING) {
        if (now - lastMouthFrame >= 180) {
            lastMouthFrame = now;
            mouthOpen = !mouthOpen;
            redraw = true;
        }
    } else {
        mouthOpen = false;
    }

    // Thinking animation
    if (state == STATE_THINKING) {
        if (now - lastAnimation >= 350) {
            lastAnimation = now;

            thinkingFrame++;
            if (thinkingFrame > 2) {
                thinkingFrame = 0;
            }

            redraw = true;
        }
    }

    if (redraw) {
        jancokDraw();
    }
}


