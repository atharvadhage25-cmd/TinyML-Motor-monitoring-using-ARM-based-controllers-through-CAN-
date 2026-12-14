# Problem Statement and System Requirements

**Project:** TinyML Motor Monitoring using ARM-based Controllers through CAN  
**Phase:** 1 – Foundation and Hardware Planning  
**Author:** Shantanu

---

## 1. Problem Statement

Three-phase AC induction motors drive critical continuous-duty industrial equipment such as pumps, conveyors, fans, and compressors. When a motor begins developing a mechanical or electrical defect—such as bearing wear, shaft misalignment, rotor imbalance, mechanical looseness, or cooling degradation—it rarely fails instantaneously. Instead, its operating signature shifts gradually:

- **Mechanical behavior** changes first, altering vibration amplitude and frequency patterns.
- **Electrical loading** shifts as friction or winding issues cause the motor to draw abnormal phase current.
- **Thermal condition** rises over time due to increased friction, electrical losses, or restricted airflow.

If these early warning signs go unnoticed, minor degradation escalates into unplanned downtime and costly equipment damage. At the same time, relying on a single sensor often triggers false alarms—for example, a temporary load change can raise current without indicating a mechanical fault.

This project addresses that gap by building a **real-time, multiparameter edge condition-monitoring prototype**. An **STM32F407** microcontroller acquires vibration, current, and temperature signals under **FreeRTOS**, extracts time/frequency features, runs local **TinyML** inference to classify the motor state as *Normal* or *Abnormal*, displays live status on a local **OLED**, and transmits telemetry over **CAN** to a **BeagleBone Black** Embedded Linux gateway for logging and web dashboard visualization.

---

## 2. Monitoring Scope: Condition Monitoring vs. Predictive Maintenance

| Term | Scope in This Project |
|---|---|
| **Condition Monitoring** | Continuously measuring vibration, current, and frame temperature during motor operation. |
| **Fault Detection** | Classifying motor operating state as *Normal* or *Abnormal* on the STM32F407 using TinyML. |
| **Fault Diagnosis** | Analyzing extracted vibration/current/thermal trends to narrow down probable causes (e.g., imbalance vs. overload). |
| **Predictive Maintenance** | Logging historical CAN telemetry on the BeagleBone Black to support maintenance scheduling before breakdown. |

---

## 3. Why We Monitor These Three Parameters

Combining three independent physical domains provides cross-checked fault visibility and allows each sensor to be sampled at a rate suited to its dynamics:

| Parameter | Sensor Selected | Physical Domain | Faults & Conditions Captured |
|---|---|---|---|
| **Vibration** | **ADXL345** (3-axis MEMS accelerometer, SPI) | Mechanical | Misalignment, rotor imbalance, mechanical looseness, early bearing wear |
| **Current** | **YHDC SCT-013-030** (30 A / 1 V split-core CT, ADC) | Electrical | Overload, phase current rise due to mechanical drag, abnormal electrical load |
| **Temperature** | **LM35** (Analog precision centigrade sensor, ADC) | Thermal | Sustained overload, cooling failure, excessive friction, ambient overheating |

### Key Sensor Selection & Conditioning Rationale

1. **Vibration (`ADXL345`):**
   - Measures X, Y, and Z acceleration (`m/s²` / `g`, where `1g = 9.81 m/s²`) with selectable ranges (`±2g`, `±4g`, `±8g`, `±16g`) and 13-bit full resolution (`3.9 mg/LSB`).
   - Supports up to `3200 Hz` output data rate (`1600 Hz` bandwidth), well above a `50 Hz` fundamental shaft rotation frequency, and includes a **32-level hardware FIFO** to reduce STM32 SPI interrupt overhead.
   - Chosen as the Phase 1 baseline over higher-cost industrial sensors (`IIS3DWB`) to fit prototype budget constraints.

2. **Current (`YHDC SCT-013-030`):**
   - Non-invasive split-core current transformer (`0–30 A AC` input → `0–1 V AC RMS` output, `Vout = Iin / 30`, `±1%` accuracy, `1000–3500 V AC` isolation).
   - Includes an **internal burden resistor**, eliminating dangerous open-circuit secondary voltage spikes if wiring loosens.
   - Connected via a `3.5 mm` TRS breakout board with **Tip (`S1`)** wired to `PA0` (`ADC1_IN0`), **Ring** left unconnected (`N.C.`), and **Sleeve (`S2`)** biased at `1.65 V DC` (`2 × 10 kΩ` divider + `10–47 µF` capacitor) so the bipolar AC waveform swings safely inside the STM32's `0–3.3 V` ADC window (`~807` to `~3289` 12-bit ADC counts at full scale).

3. **Temperature (`LM35`):**
   - Linear `10 mV/°C` analog output (`2 °C` to `150 °C` standard range, max `1.5 V` at `150 °C`), read on `PA1` (`ADC1_IN1`) alongside current via ADC+DMA without blocking FreeRTOS tasks with 1-Wire timing.
   - Powered from `5 V` (`Vs` = `4–30 V` spec) and filtered with a `1 kΩ` series resistor and `100 nF` capacitor to ground at `PA1` to reject motor electromagnetic noise (`Temp (°C) = (ADC_val * 330.0) / 4096.0`).

---

## 4. System Requirements

### 4.1 Hardware & Electrical Requirements
- **Edge MCU:** `STM32F407G-DISC1` (`STM32F407VG`, ARM Cortex-M4 with FPU & DSP instructions, `168 MHz`, `1 MB` Flash, `192 KB` SRAM + `64 KB` CCM RAM, `3 × 12-bit ADC`, `3 × SPI`, `2 × bxCAN`).
- **Linux Gateway:** `BeagleBone Black` (`TI Sitara AM3358`, ARM Cortex-A8 `1 GHz`, `512 MB` DDR3L, `4 GB` eMMC, Debian Linux, integrated `DCAN` controller, Ethernet).
- **Local Display:** `SSD1306` `0.96-inch` `128 × 64` I²C OLED display for real-time measurements and *Normal* / *Abnormal* status.
- **CAN Physical Layer:** Two `TI SN65HVD230` `3.3 V` CAN transceivers connected over twisted-pair `CANH`/`CANL` with `120 Ω` termination resistors at both physical ends of the bus (`60 Ω` unpowered bus resistance).
- **Power Rails:**
  - `3.3 V` regulated supply (from STM32 discovery board) for `STM32F407`, `ADXL345`, `SSD1306`, `SN65HVD230`, and the `1.65 V` CT bias divider.
  - Regulated `5 V` supply for `BeagleBone Black` and `LM35` `Vs`.

### 4.2 Embedded Firmware & TinyML Requirements (STM32F407)
- **Deterministic Task Scheduling:** Run acquisition, signal processing, TinyML inference, display updates, and CAN transmission as separate tasks under **FreeRTOS**.
- **Peripheral & Memory Discipline:** Use `SPI` + hardware FIFO for `ADXL345` and `ADC1 + DMA` for `SCT-013-030` and `LM35`. Place all DMA buffers in DMA-accessible SRAM (not `64 KB` CCM RAM).
- **Feature Extraction:** Compute time-domain and spectral features (RMS, peak, peak-to-peak, standard deviation, crest factor, and basic FFT features) using CMSIS-DSP / FPU hardware support.
- **Edge Classification:** Run a quantized TinyML model (TensorFlow Lite for Microcontrollers / CMSIS-NN) on-device to classify operating state as *Normal* or *Abnormal* with low latency.

### 4.3 Communication & Gateway Requirements (CAN + BeagleBone Black)
- **CAN Bus Link:** Operate at `250 kbps` initial prototype bit rate (scalable to `500 kbps` after physical bus validation) using native `bxCAN` (STM32) and `SocketCAN` / `can0` (BeagleBone Black).
- **Data Logging & Dashboard:** Receive CAN frames on the BeagleBone Black, persist timestamped sensor values and fault flags to local storage (CSV/SQLite), and serve a lightweight web dashboard for live monitoring and trend review.

---

## 5. Known Prototype Limitations & Scope Boundaries

- **AC-Only Current Measurement:** The `SCT-013-030` measures AC current only and cannot measure DC motor currents.
- **30 A Current Ceiling & Single-Phase Clamp:** Test motor continuous current must remain below `30 A RMS`, and the clamp must fit the `13 × 13 mm` core aperture. Monitoring all three motor phases simultaneously would require three CTs.
- **Accelerometer Bandwidth Ceiling:** The `ADXL345` (`1600 Hz` max bandwidth) captures shaft-speed harmonics, imbalance, misalignment, and gross bearing abnormalities, but cannot resolve ultra-high-frequency acoustic/bearing fault bands above `1.6 kHz`.
- **Motor Noise Sensitivity:** Analog lines (`SCT-013-030` and `LM35`) require short shielded/twisted routing, RC filtering, and heat-shrink insulation against the metal motor housing.
