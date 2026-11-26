
#pragma once

#include <Arduino.h>

bool aiVoice();

bool aiChat(
    const String &message,
    String &reply
);
