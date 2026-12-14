    # Phase 3: FreeRTOS and Signal Processing

    **Status:** ⬜ Not started  ·  [← Phase 2](../phase-2-sensor-interfacing/README.md)  ·  [Phase 4 →](../phase-4-dataset-and-tinyml/README.md)

    ## Goal
    Combine all sensors into one real-time firmware on the STM32: FreeRTOS tasks, windowing and feature extraction, OLED display and a serial debug stream.

    ## Flow
    - **Needs from earlier phases:** Phase 2 (sensor drivers and sampling rates)
    - **Hands over to later phases:** Firmware that produces one feature vector per window and can stream it to a PC over UART → used by Phase 4 (data collection and model input).

    ## Suggested split of work
    Swap tasks between members if needed and update this table when you do.

    | Who | Task | Output |
    |---|---|---|
    | Shantanu | FreeRTOS task design: acquisition tasks, queues, priorities, timing and stack sizing | RTOS architecture and skeleton |
| Atharva | Feature extraction on windowed data: RMS, peak, crest factor, FFT band energies (vibration), RMS (current), mean (temperature) | Feature extraction library, validated against Python |
| Rithik | OLED status task and UART streaming of raw data and features to a PC (needed for dataset collection), watchdog and error paths | Display task, UART logger |

    ## Exit criteria (the phase is finished when all are ticked)
    - [ ] All sensors sampled concurrently with no missed deadlines
- [ ] Feature values match an offline Python reference computed on the same data
- [ ] OLED shows live measurements and features stream to a PC as CSV over a USB-UART adapter

    ## Folder guide
    | Folder | Purpose |
    |---|---|
    | `shantanu/`, `atharva/`, `rithik/` | Each member's own work for this phase: code, notes, results, photos |
    | `shared/` | Material the whole team uses: theory notes, agreed designs, final merged results |

    Work in your own folder. When something becomes the agreed version, copy or move it into `shared/` and mention it here.
