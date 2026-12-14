    # Phase 1: Foundation and Hardware Planning

    **Status:** ✅ Done  ·  —  ·  [Phase 2 →](../phase-2-sensor-interfacing/README.md)

    ## Goal
    Define the problem, freeze the requirements, select the hardware and fix the overall system architecture so every later phase builds on the same baseline.

    ## Flow
    - **Needs from earlier phases:** None (starting point)
    - **Hands over to later phases:** Frozen bill of materials, system architecture, block diagram, power and bias-circuit design → used by Phase 2.

    ## Suggested split of work
    Swap tasks between members if needed and update this table when you do.

    | Who | Task | Output |
    |---|---|---|
    | Shantanu | Problem statement, requirements, what we monitor (vibration, current, temperature) and why | Problem and requirements document |
| Atharva | Hardware selection, bill of materials, power budget, sensor bias and filter circuits | Frozen BOM, circuit diagrams |
| Rithik | System architecture, block diagram, end-to-end data flow, repository and workflow setup | Architecture docs, diagrams |

    ## Exit criteria (the phase is finished when all are ticked)
    - [ ] BOM frozen and main boards (STM32F407-DISC1, BeagleBone Black) in hand
- [ ] Architecture and data flow agreed by all three members
- [ ] Each member can explain the full system in two minutes

## Work already in this phase

- `shared/Hardware_detail.md` – day-wise notes on motor monitoring, sensors, STM32 basics, power and BeagleBone selection
- `shared/List_updated.docx` – updated component list
- `shared/architecture.md` – Mermaid system architecture
- `shared/images/` – block diagram and bias-circuit images

    ## Folder guide
    | Folder | Purpose |
    |---|---|
    | `shantanu/`, `atharva/`, `rithik/` | Each member's own work for this phase: code, notes, results, photos |
    | `shared/` | Material the whole team uses: theory notes, agreed designs, final merged results |

    Work in your own folder. When something becomes the agreed version, copy or move it into `shared/` and mention it here.
