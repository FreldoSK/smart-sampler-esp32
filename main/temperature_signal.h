#pragma once

#include "config.h"

struct TemperatureSignal {
    float value = signal_model::BASELINE_TEMP;
    bool active = false;

    void force_active() { active = true; }
    void step();
};
