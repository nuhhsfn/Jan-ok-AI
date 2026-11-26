#pragma once

enum CharacterState {
    STATE_IDLE,
    STATE_LISTENING,
    STATE_THINKING,
    STATE_SPEAKING,
    STATE_HAPPY,
    STATE_ERROR
};

void setCharacterState(CharacterState state);
CharacterState getCharacterState();
