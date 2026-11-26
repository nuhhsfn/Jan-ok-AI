#pragma once

#include <Arduino.h>

void animationInit();
bool animationUpdate();

bool animationBlinking();
bool animationIsEnable();

void animationToggle();
void animationSetEnable(bool enabled);
