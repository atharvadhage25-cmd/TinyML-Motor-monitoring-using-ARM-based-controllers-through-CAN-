# motor_rtos: Phase 3 firmware (FreeRTOS, STM32F407 Discovery)

All sensors run together under FreeRTOS. Every 0.64 s the firmware computes one feature vector, shows it on the OLED and sends it as one CSV line over UART for dataset collection (Phase 4).

**Status: builds with 0 errors in STM32CubeIDE 1.19.0 (1 warning, not looked at yet). Feature maths checked against NumPy. Ran on the Discovery board alone (no sensors) with `BENCH_TEST 1`: all seven tasks run at the right rates. One open problem: in the first seconds `log` sometimes shows 0 runs in a 2 s report (see "Still open"). Nothing has been measured with the real ADXL345, current sensor or LM35 yet.**

## Data flow

```mermaid
flowchart LR
    INT["ADXL345 INT1 (PB1)"] -- notify --> VIB["vib (6)"]
    DMA["ADC1 + DMA (TIM2 2 kHz)"] -- notify --> CUR["cur (5)"]
    TEMP["temp (4), 100 ms"] -- queue --> FEAT
    VIB -- "window ready" --> FEAT["feat (2)"]
    CUR -- "window ready" --> FEAT
    FEAT -- "queue (overwrite)" --> DISP["disp (3), OLED"]
    FEAT -- queue --> LOG["log (1), UART CSV"]
    WDG["wdg (3)"] -. "IWDG refresh if all tasks alive" .-> HW["IWDG ~4 s"]
```

Interrupts only wake a task (task notification). Tasks pass data with queues, or with double buffers handed over by a notification. Each peripheral has one owner task (SPI1 vib, ADC1 cur, ADC3 temp, I2C1 disp, USART2 log), so no mutexes are needed.

## Tasks (rate monotonic: shorter period, higher priority)

| Task | Priority | Wakes on | Period | Stack (words) | Job |
|---|---|---|---|---|---|
| vib | 6 | ADXL345 FIFO watermark (16 samples), 20 ms timeout | 10 ms | 384 | Drain FIFO into a 1024-sample window per axis |
| cur | 5 | DMA half / full transfer | 64 ms | 256 | Copy 128 samples into a 1280-sample window |
| temp | 4 | `vTaskDelayUntil` | 100 ms | 256 | LM35, average of 16 ADC3 conversions |
| disp | 3 | `vTaskDelayUntil` | 500 ms | 512 | Latest values on the SSD1306 |
| wdg | 3 | `vTaskDelayUntil` | 500 ms | 384 | Every 2 s: refresh IWDG only if every task ran; RTT report |
| feat | 2 | both windows ready | 640 ms | 512 | Features (below) |
| log | 1 | feature queue | 640 ms | 512 | One CSV line on USART2 |

Settings are in `Core/Inc/app_config.h`.

## Features (per 0.64 s window)

| Signal | Features |
|---|---|
| Vibration X, Y, Z (g) | RMS, peak, peak-to-peak, crest factor (std = RMS, also computed) |
| Vibration magnitude | Band energy 0–50, 50–200, 200–400, 400–800 Hz (1024-point FFT) |
| Current (A) | RMS, peak, crest factor (1.65 V bias removed as the mean) |
| Temperature (°C) | Mean of the readings in the window |

`Core/Src/motor_features.c` is plain C (no HAL), so it is tested on a PC: `test/check_features.py` compares it with NumPy on 5 signals (sines, two tones, noise, spike, constant). Worst relative error: **1.0e-5, PASS**.

```
cd test
gcc -O2 -I../Core/Inc features_test.c ../Core/Src/motor_features.c -lm -o features_test
python check_features.py ./features_test
```

## Output

**UART (USART2 TX = PA2, 115200 8N1)**: a header line, then one line per window:
`window,t_ms,vx_rms,vx_peak,vx_p2p,vx_crest,vy_…,vz_…,vb0_0_50,vb1_50_200,vb2_200_400,vb3_400_800,i_rms,i_peak,i_crest,temp_c,status`
Band energies are in milli-g². `status` bits: 1 ADXL345 error, 2 vibration window lost, 4 current window lost or ADC start failed, 8 temperature ADC error.

**OLED**: X/Y/Z RMS, current RMS, temperature, and "SENSORS OK" or "SENSOR CHECK". It does **not** show Normal/Abnormal: that needs the Phase 4 model.

**RTT** (J-Link RTT Viewer): start-up messages, then every 2 s each task's runs and free stack.

## Pins

| Function | Pin | Peripheral |
|---|---|---|
| ADXL345 SCL / SDO / SDA | PA5 / PA6 / PA7 | SPI1, mode 3, 2 MHz |
| ADXL345 CS | PB0 | GPIO out, starts high |
| ADXL345 INT1 | PB1 | EXTI1, rising edge, pull-down |
| Board LIS3DSH CS | PE3 | Held high (shares SPI1) |
| SCT-013 (via 1.65 V bias) | **PC2** | ADC1_IN12, TIM2 TRGO 2 kHz, DMA2 Stream0 circular |
| LM35 (via RC filter) | PC1 | ADC3_IN11 |
| OLED SCL / SDA | PB8 / PB9 | I2C1 400 kHz, address 0x3C |
| UART TX to USB-UART RX | PA2 | USART2 115200 |
| J-Link | PA13 / PA14 | SWD |

**Pin change from Phase 2:** the current sensor is on **PC2**, not PA0 (PA0 is the Discovery's user button) or PC0. Rewire before testing.

## Clock and timing notes
- System clock is the 16 MHz internal oscillator (no PLL). TIM2: prescaler 15, period 499 → 2 kHz. SPI1 16 MHz / 8 = 2 MHz.
- ADXL345 at 1600 Hz, FIFO stream mode, watermark 16 → about 10 ms per interrupt.
- IWDG: LSI 32 kHz / 64, reload 2000 → about 4 s. Frozen while the debugger halts the CPU.
- Interrupts that wake tasks (EXTI1, DMA2 Stream0, USART2) use priority 5, the FreeRTOS syscall limit.
- FreeRTOS heap 24576 bytes; stack overflow check 2; `uxTaskGetStackHighWaterMark` enabled.

## How to build
1. New STM32 project for the STM32F407VG, or copy an existing one; replace its `.ioc` with `motor_rtos.ioc` and generate code.
2. Copy `Core/Src`, `Core/Inc` and `SEGGER/` into the project. `main.c` and `freertos.c` here show the three user-code lines to keep: `App_Init()`, `App_CreateTasks()`, and `App_StackOverflow()` in the stack overflow hook.
3. Add `SEGGER` as a source folder and `../SEGGER` to the include paths (it now holds the SystemView files and `Global.h` too; `SYSVIEW_ENABLE` in `FreeRTOSConfig.h` is 0 by default, so tracing is off).
4. Build.

## Bench test without sensors
Set `BENCH_TEST` to 1 in `Core/Inc/app_config.h` to run with only the board and a J-Link. The vibration task then makes a test signal, Z = 1 g + 0.3 g at 25 Hz + 0.1 g at 300 Hz (X = Y = 0), and every CSV line is also printed on RTT. Expected in each line: `vz_rms` about 0.224, band 0–50 Hz about 45 milli-g², band 200–400 Hz about 5 milli-g², the other two bands about 0. Keep it at 0 for the real firmware.

## First run on the board (20 Dec) and what went wrong

I only had the Discovery board (no ADXL345, no OLED, nothing on the analog pins), so I used `BENCH_TEST 1`. The probe is the Discovery's own ST-LINK part, which carries J-Link firmware ("J-Link STLink V21"), so J-Link RTT Viewer works over it. The CN3 jumpers must be on. I first planned this with OpenOCD, which was the wrong tool for this board.

Problems, in the order I hit them:

1. **Debug would not start.** First "Communication timed out: requested 8 bytes, received 0", after I pushed the CN3 jumper caps in properly it became "Remote communication error". What fixed it was lowering the SWD speed in the debug configuration from 4000 to 1000 kHz.
2. **The board reset every 4 s.** RTT showed `TASK STALLED`, and `feat` and `log` had 0 runs per 2 s. The cause was the `disp` task. With no OLED on the I2C bus, the HAL calls sit in timeout loops, and `disp` (priority 3) never lets go of the CPU long enough for `feat` (2) and `log` (1). So `wdg` saw tasks not running and did not feed the IWDG. Fix in `vDispTask`: check once with `HAL_I2C_IsDeviceReady`, and if the OLED is missing print a line on RTT and skip all I2C work. It also means a loose OLED wire in the real setup no longer takes the whole system down.
3. **After the fix** the first RTT report said `healthy`. Runs per 2 s: vib 201, cur 31, temp 20, feat 2 to 3, log 1 to 3, disp 4, wdg 4; lost windows 0, SPI and UART errors 0. Test signal check on the CSV: `vz_rms` 0.2237 (expected 0.224), band 0-50 Hz 44.96 (expected 45), band 200-400 Hz 5.05 (expected 5), the other two bands about 0.0003 and 0.0007. Current RMS (about 1.6 A) and temperature (about 76 °C) are just noise from pins with nothing connected, so ignore them.

## SystemView task timeline (snapshot method)

Same idea as the q1 lab: record into a RAM buffer, stop the CPU, dump the buffer from the debugger, open the file in SystemView. In `Core/Inc/FreeRTOSConfig.h` the flag `SYSVIEW_ENABLE` (1 = record, 0 = off) switches it on. **It is 0 in the committed version**; set it to 1 to take a trace. The sources are in `SEGGER/`, copied from the course repo with the few edits listed below. The buffer is 32 KB, which is about 1.5 s of events, then new events are dropped.

How to take one: Debug, Resume, wait about 2 s, Suspend, then in the Debugger Console:
`dump binary memory <path>/motor_rtos.SVDat _SEGGER_RTT.aUp[1].pBuffer (_SEGGER_RTT.aUp[1].pBuffer + _SEGGER_RTT.aUp[1].WrOff)`
and open the file with File > Load Data in SystemView. I dumped one this way (buffer full, 32766 bytes, no reset). The `.SVDat` file itself is not in the repo.

What I had to change or work around:
- The build failed with 29 errors, all coming from one: `Global.h` not found (it is in the course repo's `Config/` folder, not next to the SEGGER sources). Copying it fixed all of them.
- SystemView uses RTT channel 0 by default, which is my text channel. Set `SEGGER_SYSVIEW_RTT_CHANNEL 1`.
- The course repo's SystemView FreeRTOS files are for FreeRTOS 10.5.1; CubeMX gave me 10.3.1. They compile only because the old trace macros (queue and notify events) are switched off by default, so **queue and notification events do not show up in the timeline**, only task switches, ready and delay states. ISRs are not recorded either (only their names are registered).
- `SYSVIEW_FREERTOS_MAX_NOF_TASKS` was 8, I have 7 tasks plus idle and timer, so raised to 16.
- `SYSVIEW_RAM_BASE` was 0x10000000 (CCM RAM on other boards); on this chip RAM starts at 0x20000000.
- Calling `SEGGER_SYSVIEW_Start()` from `App_Init` froze the board inside `vPortValidateInterruptPriority`, because it reads the tick count with a "FromISR" call before the scheduler is running. It is now called at the top of `vWdgTask`.
- Size with SystemView on: flash about 68 KB, RAM about 105 KB of 128 KB.

## Still open: `log` shows 0 runs in some early reports

When I re-checked on the board in the evening, RTT showed `healthy` at 2 s and then `TASK STALLED` with `log runs/2s 0` at 4 s and 6 s. I first blamed SystemView, but the same thing happens with `SYSVIEW_ENABLE 0`, so it is not SystemView. What I could read from the debugger after about 52 s of running (suspended in the debugger, `xTickCount` = 52639):
- `fv.window` = 82, so `feat` makes a window every 0.64 s as designed;
- `beat` (vib, cur, temp, feat, log, disp, wdg) = 5263, 822, 526, 82, 79, 105, 105, so every task runs at its rate and `log` has handled 79 of the 82 windows;
- the board was not stuck, and `feat` was simply in the middle of an FFT.

What I do not know yet: why `log` reports 0 runs for the first 4 to 6 s, and whether the watchdog resets the board in that time. The RTT window also stopped updating after the first KB of text, which looks like the viewer not draining the 1 KB buffer, not the target. Next step: watch for a reset (read the reset-cause flags in `RCC->CSR`) and try a bigger RTT buffer.

## Not done / to check on hardware
- [x] Board-only run with `BENCH_TEST 1`: every task runs, no resets (see above).
- [ ] Find out why `log` shows 0 runs in the first 4 to 6 s (see above), and check for watchdog resets.
- [ ] Look through the SystemView timeline (vib should run most often, log least).
- [ ] With the real ADXL345: ID `0xE5` check, and free stack well above 0.
- [ ] Confirm no lost windows (status 0) over 10 minutes.
- [ ] Current and temperature readings against a meter and thermometer.
- [ ] Record features on the motor and compare with `check_features.py` run on the same raw data (needs a raw-data logging mode, not added yet).
- [ ] Find the one build warning: in CubeIDE open Problems > Warnings.
- [ ] Optional: switch to 168 MHz (then change TIM2 and the SPI prescaler).
