# The SFT board

Andre's single-board W65C816 computer: "SFT - 65816 MAIN BOARD REV 1.0".  What is known of the board was worked out
from its CPLD projects, its software and photos, then checked against Andre's REV C schematic, which the board was made
from with a few changes (`Board Reconstruction.md`, "The two schematics").

- `Programming.md`: what a program sees: the memory map, the registers and the timing.  The emulator does what it says.
- `Board Reconstruction.md`: the chips and how they are connected, and how sure each connection is.

| Files | Are | From |
|---|---|---|
| `*.md`, `bdfnet.py` | Source | |
| `65C816_MEM_MAP/**`, `65C816_VIDEO/**` | Third-party | Andre's Quartus II 13.0sp1 projects for the board's two EPM7128SLC84 CPLDs: the memory map of 18 May 2024 and the video of 19 April 2024, with his agreement (2026-12-17).  The schematics are the `.bdf` files; `output_files` has the programming files (`.pof`) and the fitter's reports. |
| `Pictures/*.jpg` | Source | Photos of the board, 2026-12-17. |
| `65C816_REV_C.pdf` | Third-party | Andre's schematic of the board, 9 sheets printed from AccelEDA on 28 December 2023: the design the board was made from, before a few changes.  With his agreement (2026-12-21). |
| `65C816.pdf` | Third-party | Andre's earlier draft, 6 sheets printed from AccelEDA on 2 December 2023: one CPLD and no video, unfinished, not this board.  With his agreement (2026-12-21). |
| `AVR_PS2_KBD/**` | Third-party | Andre's Microchip Studio projects for the PS/2 keyboard microcontroller, sources and projects only: ATtiny84A (2021), ATtiny4313 (2023) and the board's AVR64DD32 (May 2024), with his agreement (2026-12-21). |
