# motor_rtos, part 1: RTOS skeleton + vibration task

Part 1 of the Phase 3 firmware (STM32F407 Discovery, FreeRTOS). Part 2 adds current, temperature, queues, features and the OLED.

## What it does
- Checks the ADXL345 at start-up (device ID must be `0xE5`).
- Creates seven tasks with **rate monotonic** priorities (shorter period = higher priority).
- The vibration task reads X, Y, Z every 10 ms with `vTaskDelayUntil`.
- The other tasks only keep their period for now (placeholders).
- Once a second the `wdg` task prints over SEGGER RTT: the latest X, Y, Z, read errors, and for each task how often it ran and its free stack.

| Task | Period | Priority | Stack (words) | Part 1 | Part 2 |
|---|---|---|---|---|---|
| vib | 10 ms | 6 | 256 | Reads ADXL345 | FIFO + interrupt + task notification |
| log | 10 ms | 5 | 512 | Placeholder | UART CSV logger |
| cur | 64 ms | 4 | 256 | Placeholder | ADC1 + DMA, woken by notification |
| temp | 100 ms | 3 | 256 | Placeholder | LM35 on ADC3 |
| disp | 500 ms | 2 | 512 | Placeholder | OLED |
| wdg | 500 ms | 2 | 512 | Prints the status report | Watchdog (IWDG) |
| feat | 640 ms | 1 | 1024 | Placeholder | RMS, peak, crest factor |

Expected `runs/s` in the report: vib 100, log 100, cur about 15 to 16, temp 10, disp 2, wdg 2, feat 1 to 2. If a number is lower, a task is missing its period.

## Files
| File | From |
|---|---|
| `app_tasks.c`, `app_tasks.h` | New: the tasks |
| `adxl345.h`, `adxl345_init.c`, `adxl345_data.c` | Copied unchanged from Phase 2 (Shantanu) |
| `adxl345_spi.c` | Copied from Phase 2; only change: includes `main.h` and declares `extern hspi1` instead of `spi.h` |
| `SEGGER_RTT.c`, `SEGGER_RTT.h`, `SEGGER_RTT_Conf.h`, `SEGGER_RTT_printf.c` | Not included: copy from your SEGGER folder (for example `lab_practise\common`) |

## CubeIDE project settings
New STM32 project, board **STM32F407G-DISC1**, name `motor_rtos`, "Initialize all peripherals with their default mode": **No**.

| Where | Setting |
|---|---|
| RCC | HSE: Crystal/Ceramic Resonator |
| Clock Configuration | HSE 8 MHz, PLL, HCLK **168 MHz** (APB2 84 MHz) |
| SYS | Debug: **Serial Wire**; Timebase Source: **TIM6** |
| SPI1 | Full-Duplex Master on PA5, PA6, PA7; 8 bit, MSB first; **CPOL High, CPHA 2 Edge**; prescaler **32** (2.625 MHz); NSS software |
| PB0 | GPIO_Output, initial level **High** (ADXL345 CS) |
| PE3 | GPIO_Output, initial level **High** (keeps the board's LIS3DSH off SPI1) |
| FreeRTOS | Interface CMSIS_V2 |
| FreeRTOS > Config parameters | TOTAL_HEAP_SIZE **24576**; CHECK_FOR_STACK_OVERFLOW **Option2** |
| FreeRTOS > Include parameters | `uxTaskGetStackHighWaterMark` **Enabled** |

The seven stacks are 3328 words (13 KB), so the default heap of 15360 bytes is too small.

## Adding the code to the project
1. Copy `app_tasks.*` and `adxl345*` into `Core/Src` and `Core/Inc`; copy the SEGGER RTT files into the project and add their folder to the include paths.
2. In `main.c`:
```c
/* USER CODE BEGIN Includes */
#include "app_tasks.h"
/* USER CODE END Includes */

/* USER CODE BEGIN 2 */
App_Init();
/* USER CODE END 2 */

/* USER CODE BEGIN RTOS_THREADS */
App_CreateTasks();
/* USER CODE END RTOS_THREADS */
```
3. CubeMX creates an empty `vApplicationStackOverflowHook`. Put `Error_Handler();` inside it.
4. Debug with the J-Link, open **J-Link RTT Viewer**, and watch the report.

## Wiring
| ADXL345 | Discovery |
|---|---|
| VCC | 3V |
| GND | GND |
| CS | PB0 |
| SCL | PA5 |
| SDO | PA6 |
| SDA | PA7 |

## Status
Code is syntax-checked on a PC only. **Not yet built or run on the board.**
