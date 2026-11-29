#include "temperature_signal.h"

#include "random_utils.h"

void TemperatureSignal::step() {
    using namespace signal_model;

    active = active ? (random_uniform() > P_BECOME_CALM)
                    : (random_uniform() < P_BECOME_ACTIVE);

    const float sigma = active ? STEP_SIGMA_ACTIVE : STEP_SIGMA_CALM;
    value += random_gauss(sigma) - MEAN_REVERSION * (value - BASELINE_TEMP);
}
