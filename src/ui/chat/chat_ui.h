#pragma once

#include <Arduino.h>

void chatUIBegin(const String &title);
void chatUISetTranscript(const String &text);
void chatUISetReply(const String &text);
void chatUIAppendReply(const String &text);
void chatUISetStatus(const String &status);
void chatUIClear();