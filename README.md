# smart-sampler-esp32

**Senzor, ktorý sám vie, kedy má zmerať teplotu.** Malá neurónová sieť natrénovaná posilňovaným učením (reinforcement learning) beží priamo na mikrokontroléri ESP32 a v každom kroku rozhoduje, či má zmerať teplotu, alebo šetriť energiu.

Senzor na batérii stojí pred dilemou: ak meria často, je presný, ale rýchlo vybije batériu. Ak meria zriedka, šetrí, ale zmeny zachytí neskoro. Agent sa naučil **merať vtedy, keď sa niečo deje**, a v pokoji šetriť.

## Ako to funguje

Simulovaná teplota sa drží okolo 22 °C a náhodne prepína medzi dvoma režimami:
- **pokoj**: teplota sa takmer nemení,
- **aktívny režim**: teplota výrazne kolíše (napr. otvorené okno).

Tú istú teplotu sledujú dva senzory:

| Senzor | Stratégia |
|---|---|
| **RL agent** | neurónová sieť (TFLite Micro, int8, 3,6 kB) rozhoduje každých 100 ms |
| **Fixný senzor** | meria pravidelne každých 0,8 s |

Fixná perióda je zvolená tak, aby oba senzory merali približne rovnako často. Agent je lepší, ak pri rovnakom alebo menšom počte meraní sleduje teplotu presnejšie.

## Čo uvidíš

```
  time  |   temp    | regime |      RL agent       |    fixed period     |  RL vs fixed   | infer
        |           |        |  meas   new     MAE |  meas   new     MAE |   meas   error |  [us]
--------+-----------+--------+---------------------+---------------------+----------------+------
   0:30 |  21.25 C  | ACTIVE |    29   +23  0.0579 |    37   +12  0.0441 |   -22%    +31% |  67.0
   0:40 |  21.44 C  | ACTIVE |    62   +33  0.0640 |    50   +13  0.0750 |   +24%    -15% |  67.0
   0:41 | >> calm regime again
   1:00 |  21.47 C  | calm   |   112   +32  0.0641 |    75   +13  0.0793 |   +49%    -19% |  67.0
```

- `meas` / `new`: počet meraní celkovo / za posledných 10 s
- `MAE`: priemerná chyba voči skutočnej teplote
- `RL vs fixed`: záporné percento znamená, že agent je lepší
- **LED:** modré bliknutie = agent meral, slabá červená = aktívny režim
- **Tlačidlo BOOT** okamžite spustí aktívny režim

## Hardvér

- **ESP32-S3** (napr. YD-ESP32-S3, ESP32-S3-DevKitC-1): BOOT = GPIO 0, RGB LED = GPIO 48
- **ESP32-C6** (ESP32-C6-DevKitC-1): BOOT = GPIO 9, RGB LED = GPIO 8

Piny sa vyberú automaticky podľa zvoleného čipu (`main/config.h`). Na niektorých doskách YD-ESP32-S3 treba pre LED spojiť spájkovaciu plôšku „RGB“.

## Spustenie

Potrebuješ [ESP-IDF](https://docs.espressif.com/projects/esp-idf/) v5.1 alebo novší (testované s v6.1).

```bash
idf.py set-target esp32s3      # alebo esp32c6
idf.py -p COM5 flash monitor
```

Knižnice `esp-tflite-micro` a `led_strip` sa stiahnu automaticky pri prvom builde.

Pre spracovanie dát v Colabe alebo Exceli nastav v `main/config.h` hodnotu `CSV_OUTPUT = true`.

## Štruktúra

```
main/
  main.cpp                hlavná slučka
  config.h                nastavenia, piny, parametre simulácie
  rl_agent.*              neurónová sieť (TFLite Micro)
  sensor_node.*           stav senzora a vstupy pre agenta
  temperature_signal.*    simulácia teploty
  board.*                 tlačidlo a LED
  report.*                výpis na sériový port
  random_utils.*          náhodné čísla
  models/model_data.h     natrénovaný model z Colabu
```

Parametre simulácie v `config.h` musia zodpovedať prostrediu, v ktorom bol agent natrénovaný.
