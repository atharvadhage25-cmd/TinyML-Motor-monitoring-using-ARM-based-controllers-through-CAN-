# TinyML Motor Monitoring using ARM-based Controllers through CAN

A condition-monitoring system for a three-phase induction motor. An **STM32F407** reads vibration (ADXL345), current (SCT-013) and temperature (LM35), extracts features under **FreeRTOS**, classifies the motor as *Normal* or *Abnormal* with a **TinyML** model and shows the result on an OLED. The results are then sent over **CAN** to a **BeagleBone Black** running Embedded Linux for logging and a basic dashboard.

System architecture: [phases/phase-1-foundation-and-hardware/shared/architecture.md](phases/phase-1-foundation-and-hardware/shared/architecture.md)

## Team

| Member | Folder name |
|---|---|
| Shantanu | `shantanu/` |
| Atharva | `atharva/` |
| Rithik | `rithik/` |

## How this repository is organised

The work is split into **8 phases** that follow the order in which the system is built. Every phase folder has one folder per member plus a shared folder:

```
phases/
└── phase-N-name/
    ├── README.md     goal, task split, exit criteria
    ├── shantanu/
    ├── atharva/
    ├── rithik/
    └── shared/       agreed designs, theory notes, merged results
```

## Roadmap

```mermaid
flowchart LR
    subgraph STM["STM32F407"]
        P1["Phase 1<br/>Foundation and<br/>hardware"] --> P2["Phase 2<br/>Sensor<br/>interfacing"]
        P2 --> P3["Phase 3<br/>FreeRTOS and<br/>signal processing"]
        P3 --> P4["Phase 4<br/>Dataset and<br/>TinyML"]
    end
    subgraph LNX["CAN and Linux"]
        P5["Phase 5<br/>CAN<br/>communication"] --> P6["Phase 6<br/>Embedded Linux<br/>gateway"]
    end
    P4 --> P5
    P6 --> P7["Phase 7<br/>Integration<br/>and testing"]
    P7 --> P8["Phase 8<br/>Documentation<br/>and demo"]
```

## Status

| # | Phase | What it delivers | Status |
|---|---|---|---|
| 1 | [Foundation and hardware](phases/phase-1-foundation-and-hardware/README.md) | Requirements, BOM, architecture | ✅ Done |
| 2 | [Sensor interfacing](phases/phase-2-sensor-interfacing/README.md) | ADXL345 (SPI), SCT-013 (ADC+DMA), LM35, OLED drivers | 🟡 In progress |
| 3 | [FreeRTOS and signal processing](phases/phase-3-rtos-and-signal-processing/README.md) | Integrated firmware, feature extraction, UART data stream | ⬜ Not started |
| 4 | [Dataset and TinyML](phases/phase-4-dataset-and-tinyml/README.md) | Labelled dataset, trained model, on-device inference | ⬜ Not started |
| 5 | [CAN communication](phases/phase-5-can-communication/README.md) | STM32 ↔ BeagleBone CAN link, message table | 🟡 Theory done |
| 6 | [Embedded Linux gateway](phases/phase-6-embedded-linux-gateway/README.md) | CAN receiver, logging, dashboard | ⬜ Not started |
| 7 | [Integration and testing](phases/phase-7-integration-and-testing/README.md) | End-to-end tests, validation on the motor | ⬜ Not started |
| 8 | [Documentation and demo](phases/phase-8-documentation-and-demo/README.md) | Final report, demo, clean repo | ⬜ Not started |

Update this table whenever a phase changes status.

## Team workflow

See [CONTRIBUTING.md](CONTRIBUTING.md).
