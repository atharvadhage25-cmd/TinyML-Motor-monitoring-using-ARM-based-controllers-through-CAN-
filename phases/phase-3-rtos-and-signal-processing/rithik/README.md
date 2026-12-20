# Phase 3 · Rithik

**Phase:** FreeRTOS and Signal Processing

## My task
OLED status task and UART streaming of raw data and features to a PC (needed for dataset collection), watchdog and error paths

**Expected output:** Display task, UART logger

## Progress log
| Date | What I did | Link to file or commit |
|---|---|---|
| 2026-12-18 | Studied RTOS basics: tasks, states, priorities and preemption, delays, stacks, utilization and rate monotonic. Wrote my notes. | `RTOS_Notes.md` |
| 2026-12-19 | Phase 3 part 1: RTOS skeleton with seven tasks (rate monotonic priorities), ADXL345 ID check at start-up, vibration task reading X, Y, Z every 10 ms, and a once-a-second RTT status report (task runs and free stack). Reused the ADXL345 driver from Phase 2. | `motor_rtos/` |
| 2026-12-20 | Phase 3 part 2: vibration via ADXL345 FIFO (1600 Hz) + INT1 interrupt + task notification; current via ADC1 + DMA triggered by TIM2 (2 kHz); LM35 on ADC3; features (RMS, peak, peak-to-peak, crest factor, FFT band energies) every 0.64 s; OLED display; CSV logger on USART2; IWDG watchdog fed only when all tasks run; stack overflow hook. Feature library checked against NumPy. Builds in CubeIDE with 0 errors. | `motor_rtos/` |
| 2026-12-20 | Phase 3 part 3 (evening): first run on the Discovery board alone (no sensors) with the bench test signal. Fixed a reset loop caused by the display task waiting on a missing OLED, added SEGGER SystemView (snapshot method from the q1 lab) and took a trace. Notes on what went wrong are in `motor_rtos/README.md`. | `motor_rtos/` |
| | | |

## Files in this folder
- `Phase3_Day_by_Day.md` – What I did each day (Thu to Sun), what went wrong, and how the three commits map to it.
- `RTOS_Notes.md` – My RTOS notes: tasks, states, priorities and preemption, delays, stacks, schedulability.
- `motor_rtos/` – Phase 3 firmware for the STM32F407 Discovery. `README.md` there has the task table, data flow, pins, CSV format and build steps.
  - `Core/Src`, `Core/Inc` – tasks (`app_tasks.c`), settings (`app_config.h`), feature library (`motor_features.c`), ADXL345 driver from Phase 2 plus FIFO setup (`adxl345_fifo.c`), SSD1306 library from Phase 2, and the CubeMX `main.c` / `freertos.c` with my user code.
  - `motor_rtos.ioc` – CubeMX configuration (FreeRTOS, SPI1, ADC1+DMA, ADC3, TIM2, I2C1, USART2, EXTI1, IWDG).
  - `SEGGER/` – RTT and SystemView files from the course repo (a few small edits, listed in `motor_rtos/README.md`).
  - `test/` – PC test of the feature library against NumPy.

## Results and findings
- **Build:** 0 errors, 1 warning in STM32CubeIDE 1.19.0 (warning not yet looked at).
- **Feature library vs NumPy:** worst relative error 1.0e-5 on 5 test signals (PASS).
- **Board run (no sensors, bench test signal):** all seven tasks run at the right rates, no lost windows, test-signal features matched the expected values (`vz_rms` 0.2237 vs 0.224). The first run reset every 4 s because the display task starved the others when no OLED was connected; fixed. Still open: `log` shows 0 runs in some of the first 2 s reports (details in `motor_rtos/README.md`).
- **SystemView:** snapshot trace taken over J-Link (off by default, `SYSVIEW_ENABLE 0`). Queue and notify events are not in it (FreeRTOS version mismatch) and I have not gone through the timeline yet.
- **Not measured yet:** anything with the real ADXL345, current sensor and LM35.
- **Pin change:** current sensor moved to PC2 (ADC1_IN12); PA0 is the Discovery user button.
- **Clock:** 16 MHz internal oscillator for now (TIM2 and SPI set for it).
- **Heap:** FreeRTOS heap 24576 bytes for the seven task stacks.

## Open issues / help needed
- Find out why `log` shows 0 runs early on, then run with the real sensors and record task rates, free stack and status over 10 minutes.
- Check current and temperature against a meter and a thermometer.
- Compare on-board features with the NumPy reference on recorded data (needs a raw-data logging mode).
- Phase 2 drivers are still only in `phase-2-sensor-interfacing/shantanu/`, not in its `shared/` folder.
