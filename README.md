# PID Throttle Body Prototype

A working tabletop electronic throttle (drive-by-wire): a potentiometer acts as the pedal, an Arduino Uno runs a
200 Hz PID loop, and a geared DC motor turns a 3D-printed butterfly valve. The system was modelled in Simulink first,
then built, measured, and compared with the model.

*Türkçe: [README_TR.md](README_TR.md)*

<p align="center">
  <img src="docs/images/montaj_onizleme.png" alt="CAD assembly and cross-section with labelled parts (Turkish labels)" width="46%">
  <img src="docs/images/kelebek_simulasyonu.gif" alt="CAD assembly with the plate rotating from 0 to 90 degrees" width="52%">
</p>

Final project for a microcontrollers course, December 2026. The control approach builds on my earlier simulation project,
[dc-motor-position-control-mbd](https://github.com/semanurkoc11/dc-motor-position-control-mbd).

> **Scope.** This is a bench prototype. It has no return spring and no redundant sensors, and it must not be used on a real engine.

## Results

Step test on the real hardware, 20° → 60° → 20°, Kp 9.1, Ki 0, Kd 0.30:

![Step test: target and measured angle, and PWM](results/01_pid_basamak_testi_kp9.png)

| Goal | Simulink model | Real hardware |
|---|---|---|
| G1: settles in < 0.5 s | Pass | **Met** for a ±2° band: 0.32–0.33 s. For ±1.5°: 0.46 s opening, 0.92 s closing |
| G2: overshoot < 5 % | Pass | **Borderline**: 1.9° on a 40° step (about 4.8 %) |
| G3: steady-state error < 1° | Pass | **Not met**: 1.1° at 60° |
| G4: no oscillation at rest | Pass | **Not met**: slow oscillation between 18.4° and 21.9° at 20° |

The target is rate-limited to 180 °/s in software, so the "step" is a 0.22 s ramp. Settling time is counted from the step command.
The hardware results in this table come from **one step test**, so they do not show how repeatable the system is.

**Why the hardware misses two goals.** The motor needs about PWM 60 to start moving, but extrapolating the speed measurements suggests
that about PWM 30 keeps it moving. This was not measured directly: the lowest PWM tested was 60. The controller always adds 60, so near the target it pushes too hard, passes the target and comes back.
The Simulink model used one threshold for both cases, so it did not show this.

## How it works

```mermaid
flowchart LR
    P["Pedal pot (A0)"] -->|target angle| C["Arduino Uno<br/>PID, 5 ms loop"]
    K["Kp pot (A2)"] --> C
    C -->|"PWM (D5, D6)"| D["L9110S driver"]
    D --> M["GA25-370 motor<br/>6 V, 60 rpm"]
    M --> T["Throttle plate"]
    T --> S["Position pot (A1)"]
    S -->|measured angle| C
```

The controller adds friction compensation, a dead band (brake below 0.8° error, drive again above 1.5°) and limits on PWM and target speed.

**Safety in the firmware:** the motor always starts locked. It brakes and locks if the position sensor leaves its valid range or jumps,
if the plate is jammed, or if it moves the wrong way. A watchdog resets the Arduino if the code hangs.

## Hardware

| Part | Details |
|---|---|
| Controller | Arduino Uno, powered over USB |
| Motor | GA25-370 geared DC motor, 6 V, 60 rpm |
| Driver | L9110S, channel B |
| Sensors | 3 × 10 kΩ potentiometers: pedal, plate position, Kp |
| Motor supply | 6 V 2 A adapter |
| Mechanics | 5 PLA parts, 4 mm steel shaft, brass coupling |

| Connection | Arduino pin |
|---|---|
| Pedal pot (middle) | A0 |
| Plate position pot (middle) | A1 |
| Kp pot (middle) | A2 |
| L9110S B-IA / B-IB | D5 / D6 |
| Fault LED (with 220 Ω) | D8 |

Connect the adapter (+) only to the L9110S VCC, never to the Arduino 5 V pin. The adapter, driver and Arduino share one ground.

## Running it

1. Print the five files in [`cad/stl`](cad/stl). Print settings and dimensions are in [the parts sheet](cad/gaz_kelebegi_parcalar.pdf) (Turkish),
   and [the A4 template](cad/tahta_delik_sablonu_A4.pdf) shows where to drill the base board.
2. With the adapter **unplugged**, upload [`pot_testi`](firmware/pot_testi/pot_testi.ino) and check the three potentiometers.
3. Upload [`motor_testi`](firmware/motor_testi/motor_testi.ino) and check the motor direction and the lowest PWM that moves the plate.
4. Write your own A1 values into `A1_KAPALI` (closed) and `A1_ACIK` (open) in [`pid_kontrol`](firmware/pid_kontrol/pid_kontrol.ino).
   Update the safe range (`ARALIK_ALT`, `ARALIK_UST`) as well. The values in this repository fit only my assembly.
5. Upload `pid_kontrol`, open the Serial Monitor at 115200 baud, close the pedal, plug in the adapter and send `r`.

| Command | Action |
|---|---|
| `r` / `s` | Start / stop and lock |
| `t` | Step test 20 → 60 → 20°, prints CSV |
| `g` | Switch between plotter and text output |
| `p` / `?` | Print parameters / help |

Keep a hand near the adapter plug during tests.

## Model and measurement

Two separate models were used:

- **Simulink model**, built *before* the measurements. The speed gain K = 1.7 (°/s)/PWM was estimated from the motor label.
  Six PID settings were tried and three passed, which pointed to Kp between 8 and 10.
- **Digital twin**, a small JavaScript model built *after* the measurements, with K = 1.3 and separate start (60) and run (30) thresholds.
  It runs inside the presentation and reproduces the oscillation at 20°. It is not perfect: it has no gear backlash, and it also oscillates slightly at 60°, where the real plate stays still.

![Simulink model with K = 1.3 compared with the measurement](simulink/d5_karsilastirma.png)

The Simulink controller has the same core PID calculation as the Arduino code, but not its target speed limit, PWM ramp limit or start-up boost.

With the measured K = 1.3, the Simulink model follows the large movements but not the small oscillation.

To run the model, open [`simulink/gaz_kelebegi_v1.slx`](simulink/gaz_kelebegi_v1.slx) (saved in R2026a) and press Run. It loads its parameters from
[`init_gaz_kelebegi_v1.m`](simulink/init_gaz_kelebegi_v1.m), so keep the two files in the same folder. The values in that file are the pre-measurement estimates.

More: [measurement data and notes](data/README.md) (Turkish), [open-loop motor tests](results/02_acik_cevrim_motor_testleri.png),
[speed against PWM](results/03_hiz_pwm_iliskisi.png), [Simulink plots and block diagrams](simulink).

## Presentation

[`presentation/gaz_kelebegi_sunum.html`](presentation/gaz_kelebegi_sunum.html) is a self-contained slide deck in Turkish. Download it and open it in
Chrome or Edge. It works offline, can play back the recorded test, and can connect to the Arduino over USB for a live comparison with the digital twin.

## Repository structure

```
├── firmware/      Arduino sketches: pot_testi, motor_testi, pid_kontrol
├── cad/           Python source of the parts, STL files, parts sheet, drilling template
├── data/          Measured data (CSV), constants for MATLAB, raw screenshots
├── results/       Plots and the Python scripts that draw them
├── simulink/      Simulink model, its parameter file, simulation plots and block diagrams
├── presentation/  Interactive slide deck
└── docs/images/   Renders of the assembly
```

To regenerate the parts: `pip install manifold3d trimesh numpy`, then `python cad/tum_parcalar_kaynak_kodu.py stl`.
To redraw the plots: `pip install matplotlib`, then run the scripts from inside `results/`.

## Known limitations and next steps

- A broken pedal wire (A0) is not detected. The pedal pot uses the full 0–1023 range, so a fault can look like a valid position.
- With Ki > 0 the plate can stay stuck in braking before it reaches the target. Ki = 0 was used in the tests.
- Lower the friction compensation once the motor is moving. The digital twin predicts that 45 instead of 60 stops the oscillation. **This has not been tried on the hardware**, and it may not be enough, because the twin has no gear backlash.
- Add separate start and run thresholds to the Simulink model.
- Repeat the step test 3–5 times.
- Measure motor stall current and winding resistance.
- The top speed is unknown: the PID test reached at least 150–180 °/s but never a steady speed.

## AI usage

Hardware assembly, wiring, testing, and measurements were performed by the author. Claude (Anthropic) was used as an assistant for drafting the Arduino and CAD code, plots, presentation slides, and documentation. The firmware and printed parts were tested and refined on the physical setup.

## License

MIT, see [LICENSE](LICENSE). The presentation includes [three.js](https://threejs.org), also under the MIT license.
