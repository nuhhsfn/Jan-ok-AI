#pragma once

#include <Arduino.h>

bool audioInit();

void audioSetRecording(bool enabled);
bool audioIsRecording();

void audioRecord();
void audioPlay(const int16_t *buffer, size_t samples);
