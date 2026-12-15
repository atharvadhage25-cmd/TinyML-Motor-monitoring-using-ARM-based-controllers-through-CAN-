# Phase 2: Sensor Interfacing on STM32F407

**Status:** ✅ Done  ·  [← Phase 1](../phase-1-foundation-and-hardware/README.md)  ·  [Phase 3 →](../phase-3-rtos-and-signal-processing/README.md)

## Goal
Read every sensor reliably on the STM32F407, one at a time, before any RTOS, machine learning or networking is added.

## Flow
- **Needs from earlier phases:** Phase 1 (BOM, pin and power plan)
- **Hands over to later phases:** Verified drivers for ADXL345, SCT-013, LM35 and the OLED, plus agreed sampling rates → used by Phase 3.

## Suggested split of work
Swap tasks between members if needed and update this table when you do. *(All four sensor and display interfaces were completed by Shantanu.)*

| Who | Task | Output |
|---|---|---|
| Shantanu | ADXL345 vibration sensor over SPI: device-ID check, init, 3-axis data read, sampling rate | SPI driver, test results |
| Atharva | SCT-013 current sensor: bias circuit, ADC with DMA, sample buffers ready for RMS | ADC+DMA driver, current waveform capture |
| Rithik | LM35 temperature on ADC (with RC filter) and SSD1306 OLED over I²C | Temperature driver, OLED driver |

## Exit criteria (the phase is finished when all are ticked)
- [x] ADXL345 returns device ID 0xE5 and stable 3-axis data over SPI
- [x] Current waveform captured through ADC+DMA and centred around the 1.65 V bias
- [x] LM35 reading matches a reference thermometer and the OLED shows live values
- [x] Sampling rate for each sensor decided and written down

## Work already in this phase

- `shared/SPI_ADXL345.md` + `shared/SPI_&_ADXL345_CODES/` – SPI theory and driver code
- `shared/adc_dma_for_sct_013_current_sensing.md` + `shared/ADC_&_SCT-013_CODES/` – ADC+DMA theory and `current_adc` driver
- `shared/images/` – SPI modes figure used by the SPI notes
- `shantanu/` – Completed standalone LM35 temperature ADC driver and SSD1306 I²C OLED driver (ready to copy into `shared/`)

## Folder guide
| Folder | Purpose |
|---|---|
| `shantanu/`, `atharva/`, `rithik/` | Each member's own work for this phase: code, notes, results, photos |
| `shared/` | Material the whole team uses: theory notes, agreed designs, final merged results |

Work in your own folder. When something becomes the agreed version, copy or move it into `shared/` and mention it here.