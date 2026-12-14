# Project phases

The project is built in eight phases, one after another. The STM32 is finished first (sensors → features → TinyML), then its results are sent over CAN to the BeagleBone Black.

Each phase has the same layout:

```
phase-N-name/
├── README.md     goal, task split, exit criteria
├── shantanu/     Shantanu's work for this phase
├── atharva/      Atharva's work for this phase
├── rithik/       Rithik's work for this phase
└── shared/       agreed designs, theory notes, merged results
```

| # | Phase | Status | Needs |
|---|---|---|---|
| 1 | [Foundation and Hardware Planning](phase-1-foundation-and-hardware/README.md) | ✅ Done | — |
| 2 | [Sensor Interfacing on STM32F407](phase-2-sensor-interfacing/README.md) | 🟡 In progress | 1 |
| 3 | [FreeRTOS and Signal Processing](phase-3-rtos-and-signal-processing/README.md) | ⬜ Not started | 2 |
| 4 | [Dataset and TinyML on STM32](phase-4-dataset-and-tinyml/README.md) | ⬜ Not started | 3 and the test motor |
| 5 | [CAN Communication (STM32 ↔ BeagleBone Black)](phase-5-can-communication/README.md) | 🟡 Theory done | 4 |
| 6 | [Embedded Linux Gateway (BeagleBone Black)](phase-6-embedded-linux-gateway/README.md) | ⬜ Not started | 5 |
| 7 | [Integration, Testing and Validation](phase-7-integration-and-testing/README.md) | ⬜ Not started | 6 |
| 8 | [Documentation and Final Demo](phase-8-documentation-and-demo/README.md) | ⬜ Not started | 7 |

Start a phase when the exit criteria of the previous one are ticked. Preparation can overlap (for example, reading the CAN notes while Phase 4 runs) but the exit criteria are the gate.
