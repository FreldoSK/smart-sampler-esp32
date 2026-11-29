#pragma once

#include <cstdint>

#include "sensor_node.h"
#include "tensorflow/lite/micro/micro_interpreter.h"

class RlAgent {
public:
    bool init();
    bool wants_measurement(const float obs[SensorNode::OBS_SIZE]);

    int64_t total_inference_us() const { return total_inference_us_; }
    size_t arena_used_bytes() const { return interpreter_->arena_used_bytes(); }

private:
    tflite::MicroInterpreter* interpreter_ = nullptr;
    TfLiteTensor* input_ = nullptr;
    TfLiteTensor* output_ = nullptr;
    int64_t total_inference_us_ = 0;
};
