# Phase 2 · Shantanu

**Phase:** Sensor Interfacing on STM32F407  
**Status:** 🟡 In progress (2 of 4 interfaces done — ADXL345 & SCT-013-030 complete; LM35 & OLED remaining)

## My task
Sensor interfacing and standalone driver bring-up on the STM32F407G-DISC1 before FreeRTOS integration:
- **Done:** ADXL345 accelerometer over SPI (`SPI_ADXL345.md`, `SPI_&_ADXL345_CODES/`)
- **Done:** SCT-013-030 current sensor over ADC + DMA (`adc_dma_for_sct_013_current_sensing.md`, `ADC_&_SCT-013_CODES/`)
- **Remaining:** LM35 temperature sensor on ADC (`PA1`) and SSD1306 OLED display over I²C

**Expected output:** Working standalone C drivers, register/wiring notes, and verified readings for all four peripherals.

## Progress log
| Date | What I did | Link to file or commit |
|---|---|---|
| 2026-12-07 | Worked through SPI Mode 3 (CPOL=1, CPHA=1) timing and ADXL345 register map; verified `DEVID` (`0xE5`) read over SPI. | `SPI_ADXL345.md`, `images/spi-modes.jpg` |
| 2026-12-08 | Split the ADXL345 code into init, SPI transport, and 3-axis data read modules (`adxl345.h`, `adxl345_init.c`, `adxl345_spi.c`, `adxl345_data.c`, `main.c`). | `SPI_&_ADXL345_CODES/` |
| 2026-12-09 | Set up ADC1 with DMA for the SCT-013-030 current transformer on `PA0` (`ADC1_IN0`) using the `1.65 V` bias circuit from Phase 1. | `adc_dma_for_sct_013_current_sensing.md` |
| 2026-12-10 | Wrote `current_adc.h` and `current_adc.c` to capture buffered ADC samples centered around the `~2048` mid-rail offset. | `ADC_&_SCT-013_CODES/` |

## Files in this folder
- `SPI_ADXL345.md` – Notes on SPI protocol modes, STM32 SPI configuration, and ADXL345 initialization/read sequence.
- `SPI_&_ADXL345_CODES/` – Driver source and header files (`Inc/adxl345.h`, `Src/adxl345_init.c`, `Src/adxl345_spi.c`, `Src/adxl345_data.c`, `Src/main.c`).
- `images/spi-modes.jpg` – Clock polarity and phase reference diagram for SPI Mode 3.
- `adc_dma_for_sct_013_current_sensing.md` – Notes on `ADC1` + DMA setup, circular/buffer transfers, and `1.65 V` bias handling for the SCT-013-030.
- `ADC_&_SCT-013_CODES/` – ADC+DMA capture files (`current_adc.h`, `current_adc.c`).

## Results and findings
- **ADXL345 (SPI):** Configured STM32 SPI in Mode 3 (`CPOL = 1`, `CPHA = 1`) with manual chip-select (`CS`) control. Reading register `0x00` returns the expected `0xE5` device ID, and enabling measurement mode (`POWER_CTL`) gives stable X, Y, and Z raw axis readings.
- **SCT-013-030 (ADC + DMA):** Sampling `PA0` (`ADC1_IN0`) via DMA avoids CPU polling overhead while capturing the AC current waveform. With the `1.65 V` divider connected to the TRS sleeve, zero-current readings sit near the `2048` mid-scale count on the 12-bit ADC, leaving headroom for both positive and negative half-cycles.
- **Buffer placement:** Kept DMA target arrays in regular SRAM rather than CCM RAM so the DMA controller can write to them directly.

## Open issues / help needed
- **LM35 interfacing (pending):** Wire LM35 (`Vs = 5 V`, `Vout` to `PA1` / `ADC1_IN1` through the `1 kΩ` + `100 nF` RC filter), add channel `IN1` to the ADC scan, and cross-check the converted °C reading against a reference thermometer.
- **SSD1306 OLED interfacing (pending):** Bring up the `0.96"` `128 × 64` I²C OLED driver to print live vibration, current, and temperature values on the board.
- **Sampling rates (pending):** Lock down the final sampling frequencies for ADXL345, SCT-013-030, and LM35 once all four drivers are tested together, then copy the agreed drivers into `../shared/`.
