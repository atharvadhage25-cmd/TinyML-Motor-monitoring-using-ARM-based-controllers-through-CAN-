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
| | | |

## Files in this folder
- `RTOS_Notes.md` – My RTOS notes: tasks, states, priorities and preemption, delays, stacks, schedulability.
- `motor_rtos/` – Phase 3 part 1 firmware: `app_tasks.c`, `app_tasks.h` (task skeleton) and the ADXL345 driver copied from Phase 2 (`adxl345.h`, `adxl345_init.c`, `adxl345_data.c`, `adxl345_spi.c`). Its `README.md` has the CubeIDE settings and wiring.

## Results and findings
- **Part 1 (`motor_rtos/`):** code written and syntax-checked; not yet built or run on the board.
- **Heap:** the seven task stacks total 3328 words (13 KB), so the FreeRTOS heap must be raised from the CubeMX default (15360 bytes) to 24576 bytes.

## Open issues / help needed
- Build and run part 1 on the board, then record the measured task rates and stack high-water marks here.
- The Phase 2 drivers are still only in `phase-2-sensor-interfacing/shantanu/`, not in its `shared/` folder.
