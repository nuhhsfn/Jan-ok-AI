#pragma once

#include <Arduino.h>

bool micInit();
bool micRead(int16_t *buffer, size_t samples, size_t &samplesRead);
void micStop();
