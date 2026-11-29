#pragma once

#include "driver/gpio.h"

namespace demo {
constexpr int  TICK_MS      = 100;
constexpr int  FIXED_PERIOD = 8;      // ~same number of measurements as the RL agent
constexpr int  REPORT_EVERY = 100;    // ticks
constexpr bool CSV_OUTPUT   = false;  // true = CSV for Colab/Excel, false = table
}  // namespace demo

namespace pins {
#if CONFIG_IDF_TARGET_ESP32S3
constexpr gpio_num_t BOOT_BUTTON = GPIO_NUM_0;  // YD-ESP32-S3 / ESP32-S3-DevKitC-1
constexpr int        RGB_LED     = 48;
#elif CONFIG_IDF_TARGET_ESP32C6
constexpr gpio_num_t BOOT_BUTTON = GPIO_NUM_9;  // ESP32-C6-DevKitC-1
constexpr int        RGB_LED     = 8;
#else
#error "Add BOOT button and RGB LED pins for this chip in config.h"
#endif
}  // namespace pins

// Must match the Colab environment the agent was trained on.
namespace signal_model {
constexpr float BASELINE_TEMP     = 22.0f;
constexpr float MEAN_REVERSION    = 0.01f;
constexpr float SENSOR_NOISE      = 0.02f;
constexpr float P_BECOME_ACTIVE   = 0.003f;
constexpr float P_BECOME_CALM     = 0.01f;
constexpr float STEP_SIGMA_CALM   = 0.003f;
constexpr float STEP_SIGMA_ACTIVE = 0.1f;
}  // namespace signal_model
