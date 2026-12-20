# Phase 3, day by day (Rithik)

Written on Sunday 20 Dec. It says what I did on each day, what went wrong, and what is still open. The Thursday part is from my lab notes, so it is shorter.

## The three commits

| Commit | Day | What it is |
|---|---|---|
| `ab48a76`, `b52538f` | Fri 18 Dec | Phase A: RTOS notes and the progress log |
| `e342c26` | Sat 19 Dec | Phase B: part 1, the RTOS skeleton with the vibration task |
| The newest commit, "phase 3 part 2 firmware, first board run fixes, SystemView" (the one this file comes with) | Sun 20 Dec | Phase C: part 2, the full firmware, and the first run on the board |

Each phase builds on the last one. I did not rewrite the earlier commits.

## Thursday 17 Dec: getting the tools ready
- Set up the lab laptop: STM32CubeIDE 1.19, the SEGGER tools (SystemView), the course repo cloned, and a first test project (`q1`) that builds.
- Read the Phase 3 task from the team README and thought about what the firmware needs: seven jobs (vibration, current, temperature, display, watchdog, features, logger) and how to give them priorities.
- Nothing was committed on this day.

## Friday 18 Dec: Phase A, the notes
- Studied what an RTOS is, tasks and their states, priorities and preemption, delays, stack size, CPU utilization and rate monotonic scheduling.
- Wrote it up in `RTOS_Notes.md` and pushed it (`ab48a76`), then added the progress log (`b52538f`).
- Mistake: I pushed a wrong commit first and had to remove it with a force-push. Lesson: check `git status` before every push.

## Saturday 19 Dec: Phase B, the skeleton (part 1)
- Made the CubeIDE project `motor_rtos` with seven tasks and rate monotonic priorities (shorter period gets the higher priority).
- The vibration task reads the ADXL345 every 10 ms. The other six tasks only kept their period.
- Once a second the `wdg` task prints a report over SEGGER RTT: runs per task and free stack.
- Reused the ADXL345 driver from Phase 2 (only the include for `hspi1` changed).
- Committed as `e342c26`. It built, but I had not run it on a board yet.

## Sunday 20 Dec, morning: Phase C part 2, the real firmware
- Vibration now comes from the ADXL345 FIFO at 1600 Hz with an interrupt that wakes the task (task notification), so no samples are lost between reads.
- Current: ADC1 with DMA, triggered by timer 2 at 2 kHz. Temperature: LM35 on ADC3.
- Features every 0.64 s: RMS, peak, peak-to-peak, crest factor and four FFT band energies. This part is plain C, so I could test it on the PC against NumPy: worst error 1.0e-5.
- OLED display task, CSV logger on USART2, and the IWDG watchdog that is fed only if every task ran.
- Moved the project into the normal CubeIDE layout (`Core/`, `motor_rtos.ioc`). It builds with 0 errors and 1 warning that I have not read yet.
- Pin change: the current sensor is on PC2, because PA0 is the Discovery's user button.

## Sunday 20 Dec, evening: Phase C part 3, first run on the board
I only had the Discovery board, no sensors, so I used the bench test (`BENCH_TEST 1`), which makes a fake vibration signal.

What went wrong, in order:
1. **Wrong probe idea.** I planned for ST-LINK with OpenOCD. The board's debugger actually runs J-Link firmware, so J-Link RTT Viewer works. The CN3 jumpers have to be on.
2. **Debug would not connect.** First a timeout, then "Remote communication error". Pushing the CN3 jumper caps in fully and lowering the SWD speed from 4000 to 1000 kHz fixed it.
3. **Board reset every 4 s.** With no OLED, the display task sat in I2C timeouts and the two lowest tasks (`feat`, `log`) never got the CPU, so the watchdog was not fed. Fix: check once whether the OLED answers, and skip the display if not.
4. **SystemView.** The first build had 29 errors, all from one missing header (`Global.h`). Then it froze at start-up because I started tracing before the scheduler was running. Both fixed (details in `motor_rtos/README.md`). I took a snapshot trace with the same method as the q1 lab, but I have not gone through the timeline yet. Queue events are not recorded because the SEGGER files are for a newer FreeRTOS than CubeMX gave me.
5. **Re-check before committing.** In the evening I checked RTT again and saw `TASK STALLED` with `log` at 0 runs in the first reports. I first thought SystemView caused it, so I switched it off and tried again: same result, so it is not SystemView (and I changed the committed default to off anyway). In the debugger after about 52 s all tasks were running at the right rate, so it looks like an early start-up effect, but I do not know the cause yet.

Results from the board: vz_rms 0.2237 (expected 0.224), band 0 to 50 Hz 44.96 (45), band 200 to 400 Hz 5.05 (5), all task rates as designed. The current and temperature numbers (about 1.6 A and 76 °C) are noise from pins with nothing on them.

## What is still open
- Why `log` shows 0 runs in the first 4 to 6 s, and whether the watchdog resets the board then.
- Go through the SystemView timeline.
- Run with the real ADXL345, current sensor and LM35, and check against a meter and thermometer.
- Read the one build warning.
- A raw-data logging mode, to compare on-board features with Python on real data.
