#pragma once

#include "rl_agent.h"
#include "sensor_node.h"
#include "temperature_signal.h"

class Reporter {
public:
    void print_banner(const RlAgent& agent) const;
    void print_row(int tick, const TemperatureSignal& signal, const SensorNode& rl_node,
                   const SensorNode& fixed_node, const RlAgent& agent);
    void print_event(int tick, const char* message) const;

private:
    static constexpr int HEADER_EVERY_ROWS = 20;

    void print_table_header() const;

    int rows_printed_ = 0;
    int prev_rl_count_ = 0;
    int prev_fixed_count_ = 0;
};
