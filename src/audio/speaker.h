#pragma once

#include <Arduino.h>

bool speakerInit();
bool speakerPlay(const int16_t *buffer, size_t samples);
void speakerStop();
