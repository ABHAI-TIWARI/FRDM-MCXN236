# FRDM-MCXN236 Board Bringup

This is a learning project for full bare-metal development on NXP FRDM-MCXN236.
The first milestone is the onboard RGB LED; later milestones add register-level
drivers. Keep startup, vector table, linker script, register access, and build
steps visible and understandable. Do not add an RTOS or SDK runtime dependency.

Use official NXP register definitions and board documentation as references.
Keep explanations next to non-obvious hardware operations. Preserve Windows
and Linux build support. Run `python tools/build.py` and
`python -m unittest discover -s tests -v` after relevant changes. Report compiler
validation separately from testing on physical hardware. Do not change boot
configuration or security provisioning as a routine bring-up step.

The onboard RGB LED milestone passed on physical hardware. See README.md and
docs/BRINGUP.md for validation results.
