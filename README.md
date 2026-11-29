# smart-sampler-esp32

**On-device reinforcement learning for energy-aware adaptive sampling on ESP32 microcontrollers**

## Abstract

Battery-powered sensor nodes must balance measurement fidelity against energy consumption: frequent sampling yields accurate tracking of the observed quantity but shortens battery life, whereas sparse sampling conserves energy at the cost of delayed detection of changes. This project demonstrates an adaptive sampling policy learned with reinforcement learning (RL) and deployed directly on a microcontroller. A compact Q-network (4–16–16–2, fully connected, int8-quantized, 3.6 kB) decides at every time step whether to acquire a new measurement. The policy is evaluated in real time on an ESP32-S3 and an ESP32-C6 against a fixed-period baseline with a comparable sampling budget, using a stochastic regime-switching temperature process. Inference requires approximately 67–75 µs and about 1 kB of tensor memory per decision.

## 1. Problem formulation

At each discrete time step $t$ (period $\Delta t = 100$ ms) the agent selects an action $a_t \in \{0, 1\}$, where $a_t = 1$ triggers a measurement. Between measurements the node holds its last measured value (zero-order hold). The objective is to minimise the tracking error while using as few measurements as possible.

### 1.1 Signal model

The latent temperature $x_t$ follows a mean-reverting random walk whose volatility is modulated by a two-state Markov chain $s_t \in \{\text{calm}, \text{active}\}$:

$$x_{t+1} = x_t + \varepsilon_t - \lambda\,(x_t - \mu), \qquad \varepsilon_t \sim \mathcal{N}(0, \sigma_{s_t}^2)$$

| Parameter | Symbol | Value |
|---|---|---|
| Baseline temperature | $\mu$ | 22.0 °C |
| Mean-reversion rate | $\lambda$ | 0.01 |
| Step std. dev. (calm / active) | $\sigma_\text{calm}, \sigma_\text{active}$ | 0.003 / 0.1 °C |
| Transition probability calm → active | $p_\text{on}$ | 0.003 |
| Transition probability active → calm | $p_\text{off}$ | 0.01 |
| Measurement noise std. dev. | $\sigma_\eta$ | 0.02 °C |

The expected sojourn times are therefore approximately 33 s in the calm regime and 10 s in the active regime, with the process spending roughly 23 % of the time in the active regime. A measurement returns $y_t = x_t + \eta_t$, $\eta_t \sim \mathcal{N}(0, \sigma_\eta^2)$.

### 1.2 Observation space

The agent observes a four-dimensional feature vector derived solely from its own measurement history:

| Feature | Definition |
|---|---|
| Last change | $\min(d / D, 3)$, where $d = \lvert y_k - y_{k-1} \rvert$ |
| Last inter-sample gap | $g / G$ |
| Time since last measurement | $\tau / G$ |
| Smoothed change | $\min(\bar{d} / D, 3)$, where $\bar{d} \leftarrow 0.7\,\bar{d} + 0.3\,d$ |

with normalisation constant $D = 0.1$ °C and maximum gap $G = 60$ steps. A measurement is forced whenever the gap would reach $G$, which bounds the worst-case staleness to 6 s.

### 1.3 Policy

The policy network outputs two Q-values and the agent acts greedily, $a_t = \arg\max_a Q(o_t, a)$. Training was performed in a Python implementation of the same environment (Google Colab); the network was subsequently converted to TensorFlow Lite with full int8 post-training quantization. Because both outputs share one quantization scale, the greedy action is computed directly on the int8 outputs without dequantization. The training notebook is not part of this repository.

## 2. Experimental setup

- **Hardware:** ESP32-S3 (YD-ESP32-S3) and ESP32-C6 (ESP32-C6-DevKitC-1), 160 MHz, ESP-IDF v6.1, TensorFlow Lite Micro (`esp-tflite-micro`).
- **Baseline:** a fixed-period policy measuring every 8 steps (0.8 s), chosen to approximately match the agent's average sampling rate.
- **Protocol:** both policies observe the identical realisation of the process and the identical true value at every step, which makes their comparison paired.
- **Metrics:** the number of measurements $N$ (a proxy for energy) and the mean absolute tracking error $\text{MAE} = \frac{1}{T}\sum_{t=1}^{T} \lvert x_t - \hat{x}_t \rvert$, where $\hat{x}_t$ is the last measured value.
- **Interaction:** the on-board BOOT button forces a transition to the active regime, allowing the behaviour of the agent to be inspected during an event.

## 3. Preliminary results

Two runs of 140 s ($T = 1400$ steps) each:

| Platform | $N_\text{RL}$ | $\text{MAE}_\text{RL}$ [°C] | $N_\text{fixed}$ | $\text{MAE}_\text{fixed}$ [°C] | Inference [µs] |
|---|---|---|---|---|---|
| ESP32-C6 | 149 | 0.0449 | 175 | 0.0456 | 75.3 |
| ESP32-S3 | 163 | 0.0484 | 175 | 0.0475 | 67.0 |

Qualitatively, the agent reduces its sampling rate to 3–5 measurements per 10 s in the calm regime and increases it to 20–33 measurements per 10 s during active episodes, whereas the baseline remains at 12–13. During active episodes the agent achieved up to 43 % lower cumulative MAE than the baseline; over a full run it used 7–15 % fewer measurements at a comparable error.

These figures come from single, short runs and are not statistically conclusive. A rigorous evaluation would require multiple seeds, longer horizons and confidence intervals.

## 4. Limitations

- The temperature signal is simulated on the device; no physical sensor is attached.
- The energy cost is approximated by the number of measurements; the cost of inference itself (~70 µs of CPU time per step) is not accounted for.
- The policy is valid only for the signal statistics it was trained on. Changing the parameters in `main/config.h` breaks the correspondence with the training environment.

## 5. Reproducing the experiment

Requires [ESP-IDF](https://docs.espressif.com/projects/esp-idf/) v5.1 or newer (tested with v6.1).

```bash
idf.py set-target esp32s3      # or esp32c6
idf.py -p <PORT> flash monitor
```

The `esp-tflite-micro` and `led_strip` components are fetched automatically on the first build. Setting `CSV_OUTPUT = true` in `main/config.h` switches the serial output to CSV for offline analysis.

| Board | BOOT button | RGB LED |
|---|---|---|
| ESP32-S3 (YD-ESP32-S3, DevKitC-1) | GPIO 0 | GPIO 48 |
| ESP32-C6 (DevKitC-1) | GPIO 9 | GPIO 8 |

Pins are selected automatically from the build target. On some YD-ESP32-S3 boards the "RGB" solder pad must be bridged to enable the LED.

### Serial output

```
  time  |   temp    | regime |      RL agent       |    fixed period     |  RL vs fixed   | infer
        |           |        |  meas   new     MAE |  meas   new     MAE |   meas   error |  [us]
--------+-----------+--------+---------------------+---------------------+----------------+------
   0:40 |  21.44 C  | ACTIVE |    62   +33  0.0640 |    50   +13  0.0750 |   +24%    -15% |  67.0
```

`meas` is the cumulative number of measurements, `new` the number in the last reporting interval, and `RL vs fixed` the relative difference (negative values favour the agent). The LED flashes blue on each agent measurement and glows dim red during the active regime.

## 6. Repository structure

```
main/
  main.cpp                simulation loop
  config.h                parameters, pin mapping, output format
  rl_agent.*              TFLite Micro inference
  sensor_node.*           sensor state and observation features
  temperature_signal.*    regime-switching signal model
  board.*                 button and LED
  report.*                serial reporting
  random_utils.*          uniform and Gaussian random numbers
  models/model_data.h     quantized model exported from training
```
