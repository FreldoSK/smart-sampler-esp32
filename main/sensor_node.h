#pragma once

// Same logic as SensorEnv in Colab.
struct SensorNode {
    static constexpr int OBS_SIZE = 4;

    float last_value = 0;
    float last_change = 0;     // |difference| between the last two measurements
    float avg_change = 0;      // exponential moving average of last_change
    int ticks_since_meas = 0;
    int last_gap = 1;          // ticks between the last two measurements
    int measurement_count = 0;
    float error_sum = 0;       // sum of |true value - last_value| over all ticks

    explicit SensorNode(float initial_value) : last_value(initial_value) {}

    void tick(float true_value, bool want_measure);
    void observation(float obs[OBS_SIZE]) const;
    float mean_abs_error(int ticks) const { return error_sum / ticks; }

private:
    bool must_measure() const;
    void measure(float true_value);
};
