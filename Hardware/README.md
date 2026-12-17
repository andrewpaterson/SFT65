# The SFT board

Andre's single-board W65C816 computer: "SFT - 65816 MAIN BOARD REV 1.0".  There is no schematic; what is known of the
board was worked out from its CPLD projects, its software and photos.

- `Programming.md`: what a program sees: the memory map, the registers and the timing.  The emulator does what it says.
- `Board Reconstruction.md`: the chips and how they are connected, and how sure each connection is.

| Files | Are | From |
|---|---|---|
| `*.md`, `bdfnet.py` | Source | |
| `65C816_MEM_MAP/**`, `65C816_VIDEO/**` | Third-party | Andre's Quartus II 13.0sp1 projects for the board's two EPM7128SLC84 CPLDs: the memory map of 18 May 2024 and the video of 19 April 2024, with his agreement (2026-12-17).  The schematics are the `.bdf` files; `output_files` has the programming files (`.pof`) and the fitter's reports. |
| `Pictures/*.jpg` | Source | Photos of the board, 2026-12-17. |
