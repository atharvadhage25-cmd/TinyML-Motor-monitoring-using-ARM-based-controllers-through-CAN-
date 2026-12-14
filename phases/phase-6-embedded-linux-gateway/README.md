    # Phase 6: Embedded Linux Gateway (BeagleBone Black)

    **Status:** ⬜ Not started  ·  [← Phase 5](../phase-5-can-communication/README.md)  ·  [Phase 7 →](../phase-7-integration-and-testing/README.md)

    ## Goal
    Decode the CAN messages on the BeagleBone Black, log them and show them on a basic monitoring dashboard.

    ## Flow
    - **Needs from earlier phases:** Phase 5 (CAN link and message table)
    - **Hands over to later phases:** CAN receiver, logging service and dashboard → used by Phase 7.

    ## Suggested split of work
    Swap tasks between members if needed and update this table when you do.

    | Who | Task | Output |
    |---|---|---|
    | Shantanu | Data logging: timestamped CSV or SQLite, log rotation, start on boot (systemd) | Logging service |
| Atharva | Basic dashboard: live values, Normal/Abnormal status, history plot | Dashboard |
| Rithik | CAN receiver service: read SocketCAN, decode frames by ID, handle timeouts and bus-off | can_receiver service |

    ## Exit criteria (the phase is finished when all are ticked)
    - [ ] Receiver runs for hours without crashing and starts automatically at boot
- [ ] Logged data loads straight into Python
- [ ] Dashboard updates live and shows the fault status sent by the STM32

    ## Folder guide
    | Folder | Purpose |
    |---|---|
    | `shantanu/`, `atharva/`, `rithik/` | Each member's own work for this phase: code, notes, results, photos |
    | `shared/` | Material the whole team uses: theory notes, agreed designs, final merged results |

    Work in your own folder. When something becomes the agreed version, copy or move it into `shared/` and mention it here.
