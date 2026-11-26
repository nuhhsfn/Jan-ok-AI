#pragma once

#include <Arduino.h>

enum UIScreen {
    UI_HOME,
    UI_MENU,
    UI_CHAT,
    UI_SETTINGS,
    UI_ABOUT
};

enum UIAction {
    UI_ACTION_NONE,
    UI_ACTION_UP,
    UI_ACTION_DOWN,
    UI_ACTION_OK,
    UI_ACTION_BACK
};

void uiInit();
void uiUpdate();
void uiHandleInput(UIAction action);

UIScreen uiGetScreen();

bool uiTakeTalkRequest();