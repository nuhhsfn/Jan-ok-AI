#pragma once

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

extern Adafruit_ST7735 tft;

void displayInit();

void displayChatStart();
void displayChatAppend(const String &text);
void displayChatMessage(const String &text);

