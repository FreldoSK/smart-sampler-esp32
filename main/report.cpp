#include "report.h"

#include <cstdio>

#include "config.h"
#include "model_data.h"

namespace {

constexpr const char* HEADER_GROUPS =
    "  time  |   temp    | regime |      RL agent       |    fixed period     |  RL vs fixed   | infer\n";
constexpr const char* HEADER_COLUMNS =
    "        |           |        |  meas   new     MAE |  meas   new     MAE |   meas   error |  [us]\n";
constexpr const char* HEADER_LINE =
    "--------+-----------+--------+---------------------+---------------------+----------------+------\n";

void tick_to_time(int tick, int& minutes, int& seconds) {
    const int total_seconds = tick * demo::TICK_MS / 1000;
    minutes = total_seconds / 60;
    seconds = total_seconds % 60;
}

// Negative = RL value is lower than the fixed one.
float percent_diff(float rl, float fixed) {
    return fixed > 0 ? (rl / fixed - 1.0f) * 100.0f : 0.0f;
}

}  // namespace

void Reporter::print_banner(const RlAgent& agent) const {
    if (demo::CSV_OUTPUT) {
        printf("tick,true,active,rl_meas,rl_mae,fixed_meas,fixed_mae,inf_us\n");
        return;
    }

    printf("\n");
    printf("=================================================================\n");
    printf("  RL adaptive sampling demo\n");
    printf("=================================================================\n");
    printf("  Model           : %u B, tensor arena used: %u B\n",
           g_model_len, static_cast<unsigned>(agent.arena_used_bytes()));
    printf("  Simulation step : %d ms\n", demo::TICK_MS);
    printf("  Fixed baseline  : measures every %d steps (%.1f s)\n",
           demo::FIXED_PERIOD, demo::FIXED_PERIOD * demo::TICK_MS / 1000.0);
    printf("  Report interval : %.0f s\n", demo::REPORT_EVERY * demo::TICK_MS / 1000.0);
    printf("  Press BOOT to force an active (fast-changing) temperature event.\n");
    printf("\n");
    printf("  meas  = measurements so far, new = measurements in the last interval\n");
    printf("  MAE   = mean absolute error vs. true temperature [C]\n");
    printf("  RL vs fixed: negative %% = RL needs fewer measurements / has lower error\n");
    printf("\n");
}

void Reporter::print_row(int tick, const TemperatureSignal& signal, const SensorNode& rl_node,
                         const SensorNode& fixed_node, const RlAgent& agent) {
    const float rl_mae = rl_node.mean_abs_error(tick);
    const float fixed_mae = fixed_node.mean_abs_error(tick);
    const double inference_us = static_cast<double>(agent.total_inference_us()) / tick;

    if (demo::CSV_OUTPUT) {
        printf("%d,%.3f,%d,%d,%.4f,%d,%.4f,%.1f\n",
               tick, signal.value, signal.active,
               rl_node.measurement_count, rl_mae,
               fixed_node.measurement_count, fixed_mae, inference_us);
        return;
    }

    if (rows_printed_ % HEADER_EVERY_ROWS == 0) {
        print_table_header();
    }

    int minutes, seconds;
    tick_to_time(tick, minutes, seconds);

    const int rl_new = rl_node.measurement_count - prev_rl_count_;
    const int fixed_new = fixed_node.measurement_count - prev_fixed_count_;
    const float meas_diff = percent_diff(rl_node.measurement_count, fixed_node.measurement_count);
    const float error_diff = percent_diff(rl_mae, fixed_mae);

    printf(" %3d:%02d | %6.2f C  | %-6s | %5d  %+4d  %6.4f | %5d  %+4d  %6.4f |  %+4.0f%%   %+4.0f%% | %5.1f\n",
           minutes, seconds, signal.value, signal.active ? "ACTIVE" : "calm",
           rl_node.measurement_count, rl_new, rl_mae,
           fixed_node.measurement_count, fixed_new, fixed_mae,
           meas_diff, error_diff, inference_us);

    prev_rl_count_ = rl_node.measurement_count;
    prev_fixed_count_ = fixed_node.measurement_count;
    rows_printed_++;
}

void Reporter::print_event(int tick, const char* message) const {
    if (demo::CSV_OUTPUT) {
        return;
    }
    int minutes, seconds;
    tick_to_time(tick, minutes, seconds);
    printf(" %3d:%02d | >> %s\n", minutes, seconds, message);
}

void Reporter::print_table_header() const {
    printf("\n%s%s%s", HEADER_GROUPS, HEADER_COLUMNS, HEADER_LINE);
}
