#include "input.h"
#include "../../include/pins.h"

#define DEBOUNCE_TIME 40

Button buttons[4] = {
    {BTN_UP, HIGH, HIGH, 0},
    {BTN_DOWN, HIGH, HIGH, 0},
    {BTN_OK, HIGH, HIGH, 0},
    {BTN_BACK, HIGH, HIGH, 0}
};

void inputInit() {
    for(Button &button : buttons) {
        pinMode(button.pin, INPUT_PULLUP);
    }
}

bool buttonPressed(Button &button){
    bool reading = digitalRead(button.pin);

    if(reading != button.lastState){
        button.lastChange = millis();
        button.lastState = reading;
    }
    if(millis() - button.lastChange > DEBOUNCE_TIME){
        if(reading != button.stableState){
            button.stableState = reading;

            if(button.stableState == LOW){
                return true;
            }
        }
    }
    return false;
}