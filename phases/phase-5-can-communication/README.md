    # Phase 5: CAN Communication (STM32 ↔ BeagleBone Black)

    **Status:** 🟡 Theory done  ·  [← Phase 4](../phase-4-dataset-and-tinyml/README.md)  ·  [Phase 6 →](../phase-6-embedded-linux-gateway/README.md)

    ## Goal
    Send the STM32's results (measurements, features, fault status) over CAN and receive them on the BeagleBone Black.

    ## Flow
    - **Needs from earlier phases:** Phase 4 (the real data and fault status that has to be sent)
    - **Hands over to later phases:** Working CAN link and a frozen message/ID table → used by Phase 6 (the gateway decodes these messages).

    ## Suggested split of work
    Swap tasks between members if needed and update this table when you do.

    | Who | Task | Output |
    |---|---|---|
    | Shantanu | Message design from the real payload (IDs, layout, priorities), wiring, 120 Ω termination, loopback and bus tests | Message table, wiring and test report |
| Atharva | STM32 side: bxCAN configuration, bit timing, CAN transmit task added to the RTOS firmware, error handling | STM32 CAN driver and task |
| Rithik | BeagleBone side: enable DCAN1, SocketCAN (`can1`), `candump` / `cansend` checks | BBB CAN setup guide |

    ## Exit criteria (the phase is finished when all are ticked)
    - [ ] Frames sent by the STM32 appear in `candump can1` on the BeagleBone
- [ ] Zero bus errors during a 10-minute continuous test at the chosen bit rate
- [ ] Message ID table frozen and written in `shared/`

## Work already in this phase

- `shared/CAN_Communication.md` – full CAN theory, proposed message design, STM32 and BBB setup, bring-up order, troubleshooting
- Still to do: hardware bring-up and tests (the CAN notes can be used to prepare while Phase 4 is running)

    ## Folder guide
    | Folder | Purpose |
    |---|---|
    | `shantanu/`, `atharva/`, `rithik/` | Each member's own work for this phase: code, notes, results, photos |
    | `shared/` | Material the whole team uses: theory notes, agreed designs, final merged results |

    Work in your own folder. When something becomes the agreed version, copy or move it into `shared/` and mention it here.
