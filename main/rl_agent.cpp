#include "rl_agent.h"

#include <cmath>
#include <cstdio>

#include "esp_timer.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/micro/schema/schema_generated.h"

#include "model_data.h"

namespace {

constexpr int ARENA_SIZE = 8 * 1024;
alignas(16) uint8_t tensor_arena[ARENA_SIZE];

int8_t quantize(float x) {
    const long q = lroundf(x / INPUT_SCALE) + INPUT_ZP;
    if (q < -128) return -128;
    if (q > 127) return 127;
    return static_cast<int8_t>(q);
}

}  // namespace

bool RlAgent::init() {
    const tflite::Model* model = tflite::GetModel(g_model);
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        printf("Model schema version mismatch\n");
        return false;
    }

    // The model has only FULLY_CONNECTED layers (ReLU is fused into them).
    static tflite::MicroMutableOpResolver<1> resolver;
    resolver.AddFullyConnected();

    static tflite::MicroInterpreter interpreter(model, resolver, tensor_arena, ARENA_SIZE);
    if (interpreter.AllocateTensors() != kTfLiteOk) {
        printf("AllocateTensors failed\n");
        return false;
    }

    interpreter_ = &interpreter;
    input_ = interpreter.input(0);
    output_ = interpreter.output(0);
    return true;
}

bool RlAgent::wants_measurement(const float obs[SensorNode::OBS_SIZE]) {
    for (int i = 0; i < SensorNode::OBS_SIZE; i++) {
        input_->data.int8[i] = quantize(obs[i]);
    }

    const int64_t start_us = esp_timer_get_time();
    interpreter_->Invoke();
    total_inference_us_ += esp_timer_get_time() - start_us;

    // Both Q-values share one quantization scale, so raw int8 values can be compared.
    const int8_t q_skip = output_->data.int8[0];
    const int8_t q_measure = output_->data.int8[1];
    return q_measure > q_skip;
}
