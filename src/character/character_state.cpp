
#include "character_state.h"

// Menyimpan kondisi karakter saat ini
static CharacterState currentState = STATE_IDLE;

// Mengubah kondisi karakter
void setCharacterState(CharacterState state) {
    currentState = state;
}

// Mengambil kondisi karakter
CharacterState getCharacterState() {
    return currentState;
}
