# Phase 1 · Shantanu

**Phase:** Foundation and Hardware Planning  
**Status:** ✅ Done

## My task
Problem statement, system requirements, multiparameter monitoring rationale (vibration, current, temperature), hardware selection, signal-conditioning design, and initial system architecture.

**Expected output:** Problem and requirements document (`problem_and_requirements.md`) plus agreed Phase 1 baselines in `../shared/`.

## Progress log
| Date | What I did | Link to file or commit |
|---|---|---|
| 2026-11-30 | Defined the industrial induction motor monitoring problem, multiparameter sensing rationale, and STM32F407 peripheral/task split (Day 1 notes). | `../shared/Hardware_detail.md` |
| 2026-12-01 | Selected ADXL345, SCT-013-030, and LM35; designed the 1.65 V DC bias divider for the CT and the RC low-pass filter for the LM35 (Day 2 notes). | `../shared/Hardware_detail.md`, `../shared/images/day1-bias-circuit.png` |
| 2026-12-02 | Evaluated SN65HVD230 vs. TJA1050 CAN transceivers, set initial CAN bus parameters (250 kbps, 120 Ω termination), power regulation notes, and BeagleBone Black gateway role (Day 3 notes). | `../shared/Hardware_detail.md` |
| 2026-12-03 | Finalized the end-to-end Mermaid system architecture, updated the component BOM, and documented the Phase 1 problem statement and requirements. | `problem_and_requirements.md`, `../shared/architecture.md`, `../shared/List_updated.docx`, `../shared/images/system_block_diagram.png` |

## Deliverables in this phase
- **`problem_and_requirements.md`** (this folder) – Problem statement, multiparameter monitoring justification, sensor/controller selection rationale, and functional/hardware requirements.
- **`../shared/Hardware_detail.md`** – Day 1–3 technical notes covering motor fault behavior, sensor specs, bias/filter circuits, STM32F407VG resources, CAN physical layer, power supply considerations, and BeagleBone Black integration.
- **`../shared/architecture.md` & `../shared/images/system_block_diagram.png`** – End-to-end system data flow from motor sensors through STM32F407 + FreeRTOS + TinyML and CAN bus to the BeagleBone Black Linux gateway.
- **`../shared/List_updated.docx`** – Phase 1 hardware component list and stock/procurement status.
- **`../shared/images/day1-bias-circuit.png`** – 1.65 V DC mid-rail bias circuit schematic for the SCT-013-030 current transformer.

## Results and findings
- **Multiparameter approach:** A single abnormal reading is not enough to confirm a fault. Combining vibration (mechanical), current (electrical load), and housing temperature (thermal state) gives reliable fault context while allowing slower sampling for temperature than for vibration and current.
- **Sensor selection & trade-offs:**
  - **ADXL345 (SPI):** Chosen over IIS3DWB to stay within budget while still getting 3-axis sensing, 13-bit full resolution (`3.9 mg/LSB`), up to `3200 Hz` ODR (`1600 Hz` bandwidth), and a 32-level hardware FIFO to reduce STM32 interrupt load.
  - **YHDC SCT-013-030 (30 A / 1 V):** Selected over the `SCT-013-000` because its internal burden resistor prevents hazardous open-circuit voltage spikes and gives better ADC resolution for motors under 30 A.
  - **LM35:** Preferred over DS18B20 because analog conversion on `ADC1_IN1` (`PA1`) fits cleanly into the DMA scan without blocking FreeRTOS tasks with 1-Wire microsecond timing.
- **Signal conditioning & MCU constraints:**
  - Lifting the SCT-013-030 Sleeve (`S2`) to a `1.65 V` divider (`2 × 10 kΩ` resistors + `10–47 µF` decoupling capacitor) keeps the `±1 V` AC swing centered inside the STM32's `0–3.3 V` unipolar ADC range (`~807` to `~3289` counts at full scale).
  - Adding a `1 kΩ` + `100 nF` RC filter on `PA1` suppresses high-frequency motor switching noise on the LM35 line (`10 mV/°C`).
  - On the STM32F407VG, DMA buffers must reside in standard SRAM rather than the `64 KB` CCM RAM because CCM RAM is not accessible by the DMA controllers.
- **CAN & Linux gateway:** Using the STM32F407's built-in `bxCAN` and the BeagleBone Black's built-in `DCAN` with two 3.3 V `SN65HVD230` transceivers eliminates external SPI CAN controllers (`MCP2515`). Starting at `250 kbps` with `120 Ω` termination resistors at both physical ends of the twisted pair.

## Open issues / help needed
- Finalize the three-phase AC induction test motor (must stay within the `30 A` continuous rating of the SCT-013-030).
- Finalize the regulated `5 V` supply rail for the BeagleBone Black and LM35, plus the perfboard / KiCad layout and LM35 thermal mounting accessories (heat-shrink tubing, thermal paste, mounting tape).
- Verify whether the `SN65HVD230` breakout boards already have onboard `120 Ω` termination resistors before adding external ones on the bus.
