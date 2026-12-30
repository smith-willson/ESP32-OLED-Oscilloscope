# ESP32 OLED Oscilloscope & 5V-to-9V Cockcroft-Walton Voltage Doubler

A pocket-sized **ESP32 + SH1106 OLED oscilloscope** paired with a built-in square-wave pulse generator driving a **2-stage Cockcroft-Walton voltage doubler**—stepping a standard **5V USB supply up to a steady ~9.02V DC** using only a transistor, two diodes, two capacitors, and two resistors.

![5V to 9V Cockcroft-Walton Voltage Doubler Schematic](ociloscope.jpeg)

## Key Results
* **Input:** 5V USB rail
* **Driver Signal:** ESP32 PWM on `GPIO 25` (`500 Hz` configured / `~515 Hz` measured, `50%` duty cycle, `3.3V` logic)
* **Output:** **~9.02V DC** steady (measured on multimeter)

## Hardware Components
| Component | Value / Part | Role |
|---|---|---|
| Microcontroller | ESP32 | Pulse generator & OLED oscilloscope |
| Display | 1.3" SH1106 I2C OLED (`128x64`) | Live readings & waveform graph |
| Switching Transistor | `Q1` – `2N2222` (NPN) | Switches `C1(-)` between GND and +5V |
| Base Resistor | `R1` – `1 kΩ` | Current-limiting resistor from `GPIO 25` to Base |
| Pull-Up Resistor | `R2` – `1 kΩ` | Pulls Collector up to `+5V` |
| Diodes | `D1`, `D2` – `1N4007` | Clamping & rectifying diodes |
| Capacitors | `C1`, `C2` – `47 µF / 25V` | Pumping & output smoothing capacitors |
| Probe Voltage Divider | `100 kΩ` / `27 kΩ` | Scales input down for ESP32 `ADC` (`GPIO 34`) |

## ESP32 Pinout
* **GPIO 21 (SDA) / GPIO 22 (SCL):** SH1106 I2C OLED (`0x3C`)
* **GPIO 34:** Oscilloscope probe input (voltage divider junction)
* **GPIO 25:** Always-on test pulse output (to `2N2222` Base via `1 kΩ`)
* **GPIO 18:** Mode toggle button to `GND` (switches between Reading Mode and Graph Mode)

## Circuit Connections
* **Transistor (`Q1`):** Emitter to `GND`; Base to `GPIO 25` via `1 kΩ`; Collector to `R2` (`+5V`) and `C1 (-)`
* **Stage 1 (`C1` & `D1`):** `C1 (+)` to Middle Strip; `D1` Anode to `+5V`, Cathode to Middle Strip
* **Stage 2 (`D2` & `C2`):** `D2` Anode to Middle Strip, Cathode to Output Strip; `C2 (+)` to Output Strip, `C2 (-)` to `GND`

## Oscilloscope Features
* **Reading Mode:** Displays live `V`, `Vpp`, `Vrms`, `Vavg`, `Freq`, and `Duty %`
* **Graph Mode:** Auto-scaling waveform plotter with dotted reference grid (fixed `0–12V` scale for DC signals)
* **Required Libraries:** `Adafruit_GFX`, `Adafruit_SH110X`, `Wire`

*(Note: The sketch uses ESP32 Arduino Core v3.x `ledcAttach` / `ledcWrite`. If you are on Core v2.x, replace those lines with `ledcSetup` and `ledcAttachPin`.)*

---
**Designed by:** Muhammad Haseeb  
**Date:** December 2026
