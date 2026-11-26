
#pragma once

#include <Arduino.h>
#include "character_state.h"

// Character lifecycle
void jancokInit();
void jancokUpdate();
void jancokDraw();

// Character state
void jancokSetState(CharacterState state);
CharacterState jancokGetState();

// Character message
void jancokSetMessage(const String &message);
void jancokClearMessage();

// Compact mode for chat screen
void jancokSetCompactMode(bool enabled);
