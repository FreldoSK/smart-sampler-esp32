// RL adaptive sampling demo: an RL agent (TFLite Micro) decides when to measure
// a simulated temperature, compared against a fixed-period baseline.

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "board.h"
#include "config.h"
#include "report.h"
#include "rl_agent.h"
#include "sensor_node.h"
#include "temperature_signal.h"

extern "C" void app_main(void) {
    RlAgent agent;
    if (!agent.init()) {
        return;
    }

    init_button();
    led_strip_handle_t led = init_led();
    ButtonPressDetector button;

    TemperatureSignal signal;
    SensorNode rl_node(signal.value);
    SensorNode fixed_node(signal.value);

    Reporter report;
    report.print_banner(agent);

    for (int tick = 1;; tick++) {
        // The order of these steps must match the Colab environment.
        float obs[SensorNode::OBS_SIZE];
        rl_node.observation(obs);
        const bool rl_wants = agent.wants_measurement(obs);

        const bool was_active = signal.active;
        const bool button_pressed = button.pressed_now();
        if (button_pressed) {
            signal.force_active();
        }
        signal.step();

        if (signal.active && !was_active) {
            report.print_event(tick, button_pressed ? "active regime started (BOOT button)"
                                                    : "active regime started");
        } else if (!signal.active && was_active) {
            report.print_event(tick, "calm regime again");
        }

        const int rl_count_before = rl_node.measurement_count;
        rl_node.tick(signal.value, rl_wants);
        fixed_node.tick(signal.value, fixed_node.ticks_since_meas + 1 >= demo::FIXED_PERIOD);

        show_status(led, signal.active, rl_node.measurement_count > rl_count_before);

        if (tick % demo::REPORT_EVERY == 0) {
            report.print_row(tick, signal, rl_node, fixed_node, agent);
        }

        vTaskDelay(pdMS_TO_TICKS(demo::TICK_MS));
    }
}
