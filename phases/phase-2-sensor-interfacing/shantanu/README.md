# Phase 2 · Shantanu

**Phase:** Sensor Interfacing on STM32F407  
**Status:** ✅ Done (all 4 interfaces complete — ADXL345, SCT-013-030, LM35, and SSD1306 OLED)

## My task
Sensor interfacing and standalone driver bring-up on the STM32F407G-DISC1 before FreeRTOS integration:
- **Done:** ADXL345 accelerometer over SPI (`SPI_ADXL345.md`, `SPI_&_ADXL345_CODES/`)
- **Done:** SCT-013-030 current sensor over ADC + DMA (`adc_dma_for_sct_013_current_sensing.md`, `ADC_&_SCT-013_CODES/`)
- **Done:** LM35 temperature sensor on ADC (`PA1` / `ADC1_IN1` with `1 kΩ` + `100 nF` RC filter)
- **Done:** SSD1306 0.96-inch `128 × 64` OLED display over I²C

**Expected output:** Working standalone C drivers, register/wiring notes, and verified readings for all four peripherals.

## Progress log
| Date | What I did | Link to file or commit |
|---|---|---|
| 2026-12-07 | Worked through SPI Mode 3 (CPOL=1, CPHA=1) timing and ADXL345 register map; verified `DEVID` (`0xE5`) read over SPI. | `SPI_ADXL345.md`, `images/spi-modes.jpg` |
| 2026-12-08 | Split the ADXL345 code into init, SPI transport, and 3-axis data read modules (`adxl345.h`, `adxl345_init.c`, `adxl345_spi.c`, `adxl345_data.c`, `main.c`). | `SPI_&_ADXL345_CODES/` |
| 2026-12-09 | Set up ADC1 with DMA for the SCT-013-030 current transformer on `PA0` (`ADC1_IN0`) using the `1.65 V` bias circuit from Phase 1. | `adc_dma_for_sct_013_current_sensing.md` |
| 2026-12-10 | Wrote `current_adc.h` and `current_adc.c` to capture buffered ADC samples centered around the `~2048` mid-rail offset. | `ADC_&_SCT-013_CODES/` |
| 2026-12-15 | Wired LM35 (`Vs = 5 V`, `Vout` through `1 kΩ` + `100 nF` RC filter to `PA1` / `ADC1_IN1`), added temperature conversion, and verified readings against a reference thermometer. | LM35 driver files (this folder) |
| 2026-12-15 | Brought up the SSD1306 `0.96"` `128 × 64` OLED over I²C (`0x3C`) to display live vibration, current, and temperature values; decided sampling rates for Phase 3. | SSD1306 OLED driver files (this folder) |

## Files in this folder
- `SPI_ADXL345.md` – Notes on SPI protocol modes, STM32 SPI configuration, and ADXL345 initialization/read sequence.
- `SPI_&_ADXL345_CODES/` – Driver source and header files (`Inc/adxl345.h`, `Src/adxl345_init.c`, `Src/adxl345_spi.c`, `Src/adxl345_data.c`, `Src/main.c`).
- `images/spi-modes.jpg` – Clock polarity and phase reference diagram for SPI Mode 3.
- `adc_dma_for_sct_013_current_sensing.md` – Notes on `ADC1` + DMA setup, circular/buffer transfers, and `1.65 V` bias handling for the SCT-013-030.
- `ADC_&_SCT-013_CODES/` – ADC+DMA capture files (`current_adc.h`, `current_adc.c`).
- LM35 temperature ADC driver files and SSD1306 I²C OLED driver files (added 2026-12-15).

## Results and findings
- **ADXL345 (SPI):** Configured STM32 SPI in Mode 3 (`CPOL = 1`, `CPHA = 1`) with manual chip-select (`CS`) control. Reading register `0x00` returns the expected `0xE5` device ID, and enabling measurement mode (`POWER_CTL`) gives stable X, Y, and Z raw axis readings.
- **SCT-013-030 (ADC + DMA):** Sampling `PA0` (`ADC1_IN0`) via DMA avoids CPU polling overhead while capturing the AC current waveform. With the `1.65 V` divider connected to the TRS sleeve, zero-current readings sit near the `2048` mid-scale count on the 12-bit ADC, leaving headroom for both positive and negative half-cycles.
- **LM35 (ADC1_IN1):** Powered from `5 V` with `Vout` connected to `PA1` (`ADC1_IN1`) through the `1 kΩ` + `100 nF` RC filter. Converting the 12-bit ADC reading (`Temp (°C) = (ADC_val * 330.0) / 4096.0`) matches a reference thermometer without noise spikes.
- **SSD1306 OLED (I²C):** Configured I²C on the STM32F407 for the `0.96"` `128 × 64` module (7-bit address `0x3C`, `0x78` shifted write address in HAL) and verified live display of vibration, current, and temperature readings.
- **Buffer placement:** Kept DMA target arrays in regular SRAM rather than CCM RAM so the DMA controller can write to them directly.
- **Agreed sampling rates for Phase 3:**
  - `ADXL345` (vibration): `1600 Hz` ODR (`800 Hz` bandwidth) over SPI with hardware FIFO
  - `SCT-013-030` (current): `2000 Hz` over `ADC1` + DMA (`40` samples per `50 Hz` cycle)
  - `LM35` (temperature): `10 Hz` over `ADC1`
  - `SSD1306 OLED` (display refresh): `2–5 Hz` over I²C

## Open issues / help needed
- Copy the verified LM35 and SSD1306 OLED driver folders into `../shared/` so the whole team has all four Phase 2 drivers in one place before starting Phase 3.