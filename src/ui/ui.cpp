#include "ui.h"

#include "../core/display.h"

#include "../character/jancok.h"
#include "../character/animation.h"

#include "chat/chat_ui.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 160

#define COLOR_BG      0x0000
#define COLOR_WHITE   0xFFFF
#define COLOR_CYAN    0x07FF
#define COLOR_YELLOW  0xFFE0
#define COLOR_GRAY    0x8410
#define COLOR_DARK    0x2104

static UIScreen currentScreen = UI_HOME;

static int menuIndex = 0;

static bool talkRequest = false;

static const char *menuItems[] = {
    "Start Talking",
    "Character",
    "Settings",
    "About"
};

static const int MENU_COUNT = 4;


// ==========================================
// HOME
// ==========================================

static void showHome() {

    currentScreen = UI_HOME;

    jancokSetCompactMode(false);
    jancokSetMessage("Press OK to open menu");

    jancokDraw();
}


// ==========================================
// MENU
// ==========================================

static void drawMenu() {

    currentScreen = UI_MENU;

    tft.fillScreen(COLOR_BG);

    tft.fillRect(
        0,
        0,
        128,
        22,
        COLOR_DARK
    );

    tft.setTextColor(COLOR_CYAN);
    tft.setTextSize(1);

    tft.setCursor(5, 7);
    tft.print("JANCOK AI");

    tft.setTextColor(COLOR_WHITE);
    tft.setCursor(91, 7);
    tft.print("MENU");

    tft.drawFastHLine(
        0,
        22,
        128,
        COLOR_CYAN
    );

    tft.setTextColor(COLOR_GRAY);
    tft.setCursor(8, 32);
    tft.print("Select option");

    for (int i = 0; i < MENU_COUNT; i++) {

        int y = 52 + i * 24;

        if (i == menuIndex) {

            tft.fillRoundRect(
                5,
                y - 4,
                118,
                21,
                4,
                COLOR_CYAN
            );

            tft.setTextColor(COLOR_BG);

        } else {

            tft.setTextColor(COLOR_WHITE);
        }

        tft.setCursor(13, y + 2);

        tft.print(i == menuIndex ? "> " : "  ");
        tft.print(menuItems[i]);
    }

    tft.setTextColor(COLOR_GRAY);
    tft.setCursor(8, 151);
    tft.print("UP/DOWN  OK  BACK");
}


// ==========================================
// SETTINGS
// ==========================================

static void drawSettings() {

    currentScreen = UI_SETTINGS;

    tft.fillScreen(COLOR_BG);

    tft.setTextSize(1);
    tft.setTextColor(COLOR_CYAN);

    tft.setCursor(5, 7);
    tft.print("JANCOK AI");

    tft.setTextColor(COLOR_WHITE);
    tft.setCursor(75, 7);
    tft.print("SETTINGS");

    tft.drawFastHLine(
        0,
        22,
        128,
        COLOR_CYAN
    );

    tft.setTextColor(COLOR_WHITE);
    tft.setCursor(8, 40);
    tft.print("Character Settings");

    tft.drawFastHLine(
        8,
        54,
        112,
        COLOR_GRAY
    );

    tft.setCursor(8, 75);
    tft.print("Blink Animation:");

    tft.setTextColor(COLOR_CYAN);
    tft.setCursor(8, 92);

    tft.print(
        animationIsEnable() ? "ON" : "OFF"
    );

    tft.setTextColor(COLOR_YELLOW);
    tft.setCursor(8, 120);
    tft.print("OK: Toggle");

    tft.setTextColor(COLOR_GRAY);
    tft.setCursor(8, 145);
    tft.print("BACK: Return");
}


// ==========================================
// ABOUT
// ==========================================

static void drawAbout() {

    currentScreen = UI_ABOUT;

    tft.fillScreen(COLOR_BG);

    tft.setTextSize(1);
    tft.setTextColor(COLOR_CYAN);

    tft.setCursor(5, 7);
    tft.print("JANCOK AI");

    tft.setTextColor(COLOR_WHITE);
    tft.setCursor(91, 7);
    tft.print("ABOUT");

    tft.drawFastHLine(
        0,
        22,
        128,
        COLOR_CYAN
    );

    tft.setTextSize(2);
    tft.setTextColor(COLOR_CYAN);

    tft.setCursor(12, 42);
    tft.print("JANCOK");

    tft.setCursor(12, 62);
    tft.print("AI");

    tft.setTextSize(1);
    tft.setTextColor(COLOR_WHITE);

    tft.setCursor(8, 100);
    tft.print("AI Voice Assistant");

    tft.setCursor(8, 115);
    tft.print("ESP32-S3");

    tft.setCursor(8, 130);
    tft.print("Version 1.0");

    tft.setTextColor(COLOR_GRAY);
    tft.setCursor(8, 151);
    tft.print("BACK: Return");
}


// ==========================================
// INITIALIZATION
// ==========================================

void uiInit() {

    currentScreen = UI_HOME;

    menuIndex = 0;

    talkRequest = false;

    showHome();
}


// ==========================================
// UPDATE
// ==========================================

void uiUpdate() {
    // Character animation is serviced by main.cpp continuously,
    // including while voice/network operations are active.
}


// ==========================================
// GET SCREEN
// ==========================================

UIScreen uiGetScreen() {

    return currentScreen;
}


// ==========================================
// TALK REQUEST
// ==========================================

bool uiTakeTalkRequest() {

    if (!talkRequest) {
        return false;
    }

    talkRequest = false;

    return true;
}


// ==========================================
// INPUT
// ==========================================

void uiHandleInput(UIAction action) {

    if (action == UI_ACTION_NONE) {
        return;
    }

    // HOME

    if (currentScreen == UI_HOME) {

        if (
            action == UI_ACTION_OK ||
            action == UI_ACTION_DOWN
        ) {

            menuIndex = 0;

            drawMenu();
        }

        return;
    }

    // MENU

    if (currentScreen == UI_MENU) {

        if (action == UI_ACTION_UP) {

            menuIndex--;

            if (menuIndex < 0) {
                menuIndex = MENU_COUNT - 1;
            }

            drawMenu();
        }

        else if (action == UI_ACTION_DOWN) {

            menuIndex++;

            if (menuIndex >= MENU_COUNT) {
                menuIndex = 0;
            }

            drawMenu();
        }

        else if (action == UI_ACTION_BACK) {

            showHome();
        }

        else if (action == UI_ACTION_OK) {

            switch (menuIndex) {

                case 0:

                    currentScreen = UI_CHAT;

                    chatUIBegin("VOICE");

                    chatUISetStatus("Starting...");

                    talkRequest = true;

                    break;

                case 1:

                    showHome();

                    break;

                case 2:

                    drawSettings();

                    break;

                case 3:

                    drawAbout();

                    break;
            }
        }

        return;
    }

    // CHAT

    if (currentScreen == UI_CHAT) {

        if (action == UI_ACTION_BACK) {
            showHome();
        }

        return;
    }

    // SETTINGS

    if (currentScreen == UI_SETTINGS) {

        if (action == UI_ACTION_OK) {

            animationToggle();

            drawSettings();
        }

        else if (action == UI_ACTION_BACK) {

            drawMenu();
        }

        return;
    }

    // ABOUT

    if (currentScreen == UI_ABOUT) {

        if (action == UI_ACTION_BACK) {

            drawMenu();
        }

        return;
    }
}
