# Team workflow

## Where to put your work
- Put everything you produce for a phase in **your own folder**: `phases/phase-N-name/<your-name>/` (`shantanu`, `atharva` or `rithik`).
- When a result becomes the agreed version (final driver, frozen message table, merged dataset), move or copy it to that phase's `shared/` folder and mention it in the phase README.
- Log your progress in your own folder's `README.md` so the others can see what you did.

## Moving between phases
1. Tick the exit criteria in the phase README as they are met.
2. When all are ticked, change the phase status in the root `README.md` to ✅ Done.
3. The next phase starts from the files in the previous phase's `shared/` folder.

## Git habits
- Pull before you start and push at the end of each working session.
- Commit messages start with the phase and your name, for example `P2-Shantanu: read ADXL345 device ID over SPI`.
- Do not edit another member's folder. If something there needs a change, tell them.
- Do not commit generated build output (`Debug/`, `Release/`, `*.o`, `*.elf`) or large raw datasets. Keep large data outside Git and note where it is in the phase README.
