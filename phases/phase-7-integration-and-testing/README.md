    # Phase 7: Integration, Testing and Validation

    **Status:** ⬜ Not started  ·  [← Phase 6](../phase-6-embedded-linux-gateway/README.md)  ·  [Phase 8 →](../phase-8-documentation-and-demo/README.md)

    ## Goal
    Run the complete chain and prove it works on the real motor.

    ## Flow
    - **Needs from earlier phases:** Phase 6
    - **Hands over to later phases:** Test evidence and measured results → used by Phase 8.

    ## Suggested split of work
    Swap tasks between members if needed and update this table when you do.

    | Who | Task | Output |
    |---|---|---|
    | Shantanu | Validation on the motor: accuracy in the field, latency, CAN message loss, long-run stability | Validation report |
| Atharva | Unit tests for feature extraction, message encode/decode and logging; test automation | Unit tests |
| Rithik | End-to-end integration: sensors → STM32 → TinyML → CAN → BBB → dashboard; failure cases (cable pulled, sensor missing) | Integration tests, bug list |

    ## Exit criteria (the phase is finished when all are ticked)
    - [ ] End-to-end run works without manual intervention
- [ ] Measured accuracy, latency and CAN loss recorded
- [ ] All known bugs fixed or documented as limitations

    ## Folder guide
    | Folder | Purpose |
    |---|---|
    | `shantanu/`, `atharva/`, `rithik/` | Each member's own work for this phase: code, notes, results, photos |
    | `shared/` | Material the whole team uses: theory notes, agreed designs, final merged results |

    Work in your own folder. When something becomes the agreed version, copy or move it into `shared/` and mention it here.
