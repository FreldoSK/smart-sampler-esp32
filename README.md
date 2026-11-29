# smart-sampler-esp32

**A sensor that knows when to measure.** A tiny neural network trained with reinforcement learning runs directly on an ESP32 microcontroller and decides at every step whether to take a temperature measurement or save energy.

A battery-powered sensor faces a trade-off: measure often and stay accurate but drain the battery, or measure rarely and save energy but react to changes too late. The agent learned to **measure when something is happening** and stay quiet when nothing is.

## How it works

A simulated temperature hovers around 22 °C and randomly switches between two regimes:
- **calm**: the temperature barely changes,
- **active**: the temperature fluctuates strongly (e.g. an open window).

Two sensors track the same temperature:

| Sensor | Strategy |
|---|---|
| **RL agent** | a neural network (TFLite Micro, int8, 3.6 kB) decides every 100 ms |
| **Fixed sensor** | measures regularly every 0.8 s |

The fixed period is chosen so both sensors measure roughly equally often. The agent wins if it tracks the temperature more accurately with the same or fewer measurements.

## What you will see

```
  time  |   temp    | regime |      RL agent       |    fixed period     |  RL vs fixed   | infer
        |           |        |  meas   new     MAE |  meas   new     MAE |   meas   error |  [us]
--------+-----------+--------+---------------------+---------------------+----------------+------
   0:30 |  21.25 C  | ACTIVE |    29   +23  0.0579 |    37   +12  0.0441 |   -22%    +31% |  67.0
   0:40 |  21.44 C  | ACTIVE |    62   +33  0.0640 |    50   +13  0.0750 |   +24%    -15% |  67.0
   0:41 | >> calm regime again
   1:00 |  21.47 C  | calm   |   112   +32  0.0641 |    75   +13  0.0793 |   +49%    -19% |  67.0
```

- `meas` / `new`: total measurements / measurements in the last 10 s
- `MAE`: mean absolute error vs. the true temperature
- `RL vs fixed`: a negative percentage means the agent is better
- **LED:** blue flash = agent measured, dim red = active regime
- **BOOT button** immediately triggers an active event

## Hardware

- **ESP32-S3** (e.g. YD-ESP32-S3, ESP32-S3-DevKitC-1): BOOT = GPIO 0, RGB LED = GPIO 48
- **ESP32-C6** (ESP32-C6-DevKitC-1): BOOT = GPIO 9, RGB LED = GPIO 8

Pins are selected automatically from the chosen target (`main/config.h`). On some YD-ESP32-S3 boards the "RGB" solder pad must be bridged for the LED to work.

## Getting started

Requires [ESP-IDF](https://docs.espressif.com/projects/esp-idf/) v5.1 or newer (tested with v6.1).

```bash
idf.py set-target esp32s3      # or esp32c6
idf.py -p COM5 flash monitor
```

The `esp-tflite-micro` and `led_strip` components are downloaded automatically on the first build.

To analyse the data in Colab or Excel, set `CSV_OUTPUT = true` in `main/config.h`.

## Project structure

```
main/
  main.cpp                main loop
  config.h                settings, pins, simulation parameters
  rl_agent.*              neural network (TFLite Micro)
  sensor_node.*           sensor state and agent inputs
  temperature_signal.*    temperature simulation
  board.*                 button and LED
  report.*                serial output
  random_utils.*          random numbers
  models/model_data.h     trained model exported from Colab
```

The simulation parameters in `config.h` must match the environment the agent was trained in.
