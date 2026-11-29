#pragma once

#include "led_strip.h"

void init_button();
led_strip_handle_t init_led();

// Blue flash = RL node measured, dim red = active regime.
void show_status(led_strip_handle_t led, bool active, bool rl_measured);

class ButtonPressDetector {
public:
    // True only on the tick when the button goes from released to pressed.
    bool pressed_now();

private:
    bool was_high_ = true;
};
