    # Phase 4: Dataset and TinyML on STM32

    **Status:** ⬜ Not started  ·  [← Phase 3](../phase-3-rtos-and-signal-processing/README.md)  ·  [Phase 5 →](../phase-5-can-communication/README.md)

    ## Goal
    Collect labelled motor data, train a Normal/Abnormal classifier and run it on the STM32F407, with the result shown on the OLED.

    ## Flow
    - **Needs from earlier phases:** Phase 3 (feature extraction, UART streaming) and the test motor
    - **Hands over to later phases:** Trained, quantised model running on the STM32, producing a fault status per window → used by Phase 5 (what CAN has to carry).

    ## Suggested split of work
    Swap tasks between members if needed and update this table when you do.

    | Who | Task | Output |
    |---|---|---|
    | Shantanu | Training: feature selection, train/validation/test split by session, model, int8 quantisation, accuracy and confusion matrix | Training notebooks, trained model |
| Atharva | Deployment: convert and integrate the model into the firmware, measure latency, RAM and flash, show result on OLED | Model running on STM32, benchmark report |
| Rithik | Data collection plan and runs: normal operation at different loads, safe and supervised abnormal conditions, labelling and metadata (logged to a PC over UART) | Dataset with documented protocol |

    ## Exit criteria (the phase is finished when all are ticked)
    - [ ] Dataset covers several loads and sessions with labels checked
- [ ] Test accuracy reported on sessions not used in training
- [ ] Inference fits the memory and latency budget and the OLED shows Normal / Abnormal live

    ## Folder guide
    | Folder | Purpose |
    |---|---|
    | `shantanu/`, `atharva/`, `rithik/` | Each member's own work for this phase: code, notes, results, photos |
    | `shared/` | Material the whole team uses: theory notes, agreed designs, final merged results |

    Work in your own folder. When something becomes the agreed version, copy or move it into `shared/` and mention it here.
