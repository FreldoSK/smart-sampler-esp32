#include "sensor_node.h"

#include <cmath>

#include "config.h"
#include "model_data.h"
#include "random_utils.h"

void SensorNode::tick(float true_value, bool want_measure) {
    if (want_measure || must_measure()) {
        measure(true_value);
    } else {
        ticks_since_meas++;
    }
    error_sum += fabsf(true_value - last_value);
}

// Normalised the same way as SensorEnv._obs in Colab.
void SensorNode::observation(float obs[OBS_SIZE]) const {
    obs[0] = fminf(last_change / D_SCALE, 3.0f);
    obs[1] = static_cast<float>(last_gap) / MAX_GAP;
    obs[2] = static_cast<float>(ticks_since_meas) / MAX_GAP;
    obs[3] = fminf(avg_change / D_SCALE, 3.0f);
}

bool SensorNode::must_measure() const {
    return ticks_since_meas + 1 >= MAX_GAP;
}

void SensorNode::measure(float true_value) {
    const float measured = true_value + random_gauss(signal_model::SENSOR_NOISE);
    last_change = fabsf(measured - last_value);
    last_value = measured;
    last_gap = ticks_since_meas + 1;
    ticks_since_meas = 0;
    avg_change = 0.7f * avg_change + 0.3f * last_change;
    measurement_count++;
}
