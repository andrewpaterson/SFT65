# Andre's 65C816 SFT board: reconstructed connections

Worked out on 2026-12-17 without the board's schematic, and checked against the REV C schematic on 2026-12-21, from:

- the CPLD projects `65C816_MEM_MAP` (May 2024) and `65C816_VIDEO` (April 2024): pin numbers and logic
- the schematic `65C816_REV_C.pdf` (28 December 2023), see below
- the keyboard microcontroller's source, `AVR_PS2_KBD`
- the board's software: `Andre65\Tide\Video` and `Andre65\Video Test\RAM_TEST.asm`
- the W65C816S and W65C51N datasheets
- photos of both sides of the board, `Pictures\SFT65816_1_front.jpg` and `SFT65816_1_back.jpg`, and close-ups beside them

How each connection is known:

- **C, certain**: it is a pin assignment or logic in the CPLD projects.
- **D, drawn**: it is in the REV C schematic, and nothing on the board or in the CPLD projects says otherwise.  The
  board was made from a later edit of that drawing (below), so D is strong but not certain.
- **S, strong**: the CPLD logic or the running software only makes sense this way.
- **G, guess**: usual practice; nothing here proves it.
- **P, photo**: read or followed on the photos.

Names starting with `/` are active low. "MAP" is the 65C816_MEM_MAP CPLD and "VID" the 65C816_VIDEO CPLD.
CPLD pin numbers are for the 84-pin PLCC.

## The two schematics

Both are AccelEDA drawings printed to PDF as pictures, with no text to search.  Neither has its title block filled in.

**`65C816_REV_C.pdf` (9 sheets, 28 December 2023) is the board's design, a little older than the board itself.**

- Its reference numbers are the board's: U2 and U3 are the '573 and '245, U7 and U9 the RAMs, U11 the keyboard
  microcontroller, U12 the AC541, U13, U14 and U15 the SD card's parts, U17 VRAM, U18 the pixel latch, U19 the ACIA,
  J3-J7 the slots, J10 and J15 the headers, and so on through the capacitors and resistors on the photos.
- Its CPLD pins agree with both CPLD projects but for the seven below.
- The board was built with its DAC resistors, which were the wrong way round: Andrew took them off and swapped them
  (2026-12-21).
- The board's marking `4200524A_Y4_231230` ends in what reads as 30 December 2023, two days after the drawing was printed.

How the board differs from REV C.  The first six rows are in the board's layout, so it was laid out from a later edit
of the drawing; the last two are parts Andrew changed after the board was built (Parts changed from REV C):

| On the board | In REV C |
|---|---|
| U20, the SN74LVC2G07 by the CPU | not there; the ACIA's /IRQ goes straight to the CPU's |
| VID 48 drives /IRQ (the timer interrupt that Andre's programs wait for with `WAI`) | VID 48 not connected |
| D5 and R28, by MAP: MAP 77 drives an LED in the CPLD project | MAP 77 not connected |
| TP9, TP10, TP11 by MAP: MAP 36, 41, 52 in the CPLD project | MAP 36 and 52 not connected; test points only TP1-TP8 |
| TP13, by VID; TP14 is VID 55 in the CPLD project | VID 55 is A19 |
| CPU /VP on MAP 35 in the CPLD project | CPU /VP on MAP 41 |
| U18 is an AHC574, edge-triggered | SN74AC573, a transparent latch: the same pins but 11 |
| DAC resistors: 1.1K on bit 0 of red and green, 470 on bit 6 (swapped by Andrew) | 270 on bit 0, 1K1 on bit 2, 240 on bit 6, 470 on bit 7 |

The CPLD projects were fitted to the board as it is, and the board works, so where they differ from REV C they are
taken to be right.  MAP 41 and VID 55 matter: if the board were wired as REV C, MAP would drive TP10 against the CPU's
/VP, and VID would drive TP14 against A19, which RAM1 needs.

**`65C816.pdf` (6 sheets, 2 December 2023) is an earlier draft, not this board.** It has one ATF15xx CPLD and no
video: a 10 MHz oscillator, a 32K RAM, one 512K RAM and the flash, the ACIA, an ATtiny2313 behind a 74HC541 for the
keyboard, the SD card, two SNES sockets and five slots.  It is unfinished: the memories' /CE pins and the ATtiny2313 are
not wired, and many nets are still named `6502_`.  Its power supply, SD card circuit and slots are REV C's with other
reference numbers.  It helps only to show how the design grew.

## What the photos show

The board is marked "SFT - 65816 MAIN BOARD REV 1.0" and `4200524A_Y4_231230`.

| Ref | Part | Known |
|---|---|---|
| CPU | W65C816S6TPG-14, 40-pin DIP | P |
| ROM | SST 39SF040 70-4C-PHE (70 ns), in a ZIF socket | P |
| U7, U9 | AS7C4096A-12TCN, 512K x 8, 12 ns: U7 is RAM0 (MAP 68), U9 RAM1 (MAP 67) | P part, D use |
| U17 | VRAM: AS7C4096A in REV C, so the same as the RAMs | D |
| U3, U2 | AC245 data buffer, AC573 bank latch (SN74AC245DWR and SN74AC573DWR in REV C) | P, D |
| U19 | W65C51N6TPG-14 ACIA, 28-pin DIP | P |
| Socket by the VGA connector | VID: its pin 83 is tracked to oscillator Y1, and 79 and 80 are hand-marked /CLK and CLK | P |
| Socket by TP9, TP10, TP11 | MAP | S |
| U18 | AHC574, the pixel latch | P |
| R17-R27 | the video DAC (Andrew confirms); values under Video output | P |
| U11 | AVR64DD32, the keyboard microcontroller; the marking is not readable | D |
| U12 | AC541 (CD74AC541M96), 8-bit three-state buffer from U11 to the data bus | P, D |
| U14 | LVC125A, four three-state buffers, run from U13's output: lowers the SD card's clock, MOSI and select to 3.3 V | P, D |
| U13 | NCP115ASN330T2G, 3.3 V regulator for the SD card and U14, marked QAKMRS (read by Andrew) | D |
| U15 | 5-pin, marked B25J, which TI's datasheet lists for the SN74AHCT1G125 (REV C's part); it lifts the SD card's 3.3 V MISO to 5 V | D |
| R3 | marked 302, 3K (read by Andrew); "20E" is the same marking upside down.  In REV C it is the CPU's /ABORT pull-up | S, D |
| U20 | SN74LVC2G07, dual open-drain buffer: marked C07F (read by Andrew), which TI's datasheet lists for the 6-pin part.  Not in REV C | S |
| U4 | MIC6315-46D3UY reset supervisor, with S1 on its /MR | D |
| U5, U6 | TPS5420D 5 V switcher and MC7815CD2TG +15 V regulator, see Power | D |
| D5, R28 | an LED by MAP, probably MAP 77's (the LED in the CPLD project).  Not in REV C | G |
| R13, R14, R16 | marked 01C, 10K: the PS/2 data and clock pull-ups, and the SD card detect pull-up | P, D |
| R12 | looks like 01B, 1K: the resistor of LED D4 | P |
| Five expansion slots | 50 contacts in the one counted; most pins are joined straight across all five | P |

**The CPLDs are in the right sockets** (Andrew, 2026-12-17). Their stickers don't match the wiring, though: the chip
stickered "Memory" is in the socket by the VGA connector, whose pins 79, 80 and 83 carry the clocks as in the 65C816_VIDEO
project. So go by the socket, not the sticker, when reprogramming one: VID is by the VGA connector, MAP by TP9-TP11.

### The keyboard port

U11 is an AVR64DD32 (REV C, and the AVR64DD32 project in `AVR_PS2_KBD`).  A UPDI programmer on J11 can read its
signature to be sure, as the marking is not readable.

| U11 pin | Goes to | Known |
|---|---|---|
| 1 (PA3) | PS/2 data, with R13 as pull-up | D |
| 2 (PA4) | PS/2 clock, with R14 as pull-up | D |
| 6-9 (PC0-PC3) | U12 A1-A4, so data bits 0-3 | D |
| 14-17 (PD4-PD7) | U12 A5-A8, so data bits 4-7 | D |
| 11 (PD1) | /CPU_KBD_READ: the same track as U12 pins 1 and 19 | P, D |
| 10, 18, 28 (VDDIO2, VDD, VDD) | 5 V, each with 2.2 uF and 100 nF | P, D |
| 19, 29 | ground | D |
| 26 (PF6/RESET) | /RESET, the CPU's | D |
| 27 (PF7/UPDI) | J11 pin 1; J11 pin 2 is 5 V and pin 6 ground | D |
| 30, 31 (PA0, PA1) | J10 pins 1 and 2, a serial port for debugging; pin 3 is ground | D |
| 32 (PA2) | LED D4, lit low through R12 (1K) from 5 V | P, D |

The same pins are in `gpio.h` of the AVR64DD32 project.

- /CPU_KBD_READ (MAP 60) enables U12 through its pins 1 and 19, so reading `$380007` puts U11's byte on the data bus (D).
- U11 sees the same strobe on PD1, so it can tell when the CPU has taken a byte and offer the next (S). No "key waiting"
  line to the CPU was found.
- **U11's program sends ASCII on key down, with repeat, and the keyboard modifiers** (Andrew). It sends no key-up.

#### The microcontroller's programs

`AVR_PS2_KBD` has three of Andre's Microchip Studio projects, in the order they were written:

| Folder | For | Last changed | What it does |
|---|---|---|---|
| `AVR_PS2_KBD` | ATtiny84A | November 2021 | the first version |
| `AVR_PS2_KBD_2313A` | ATtiny4313 | June 2023 | keeps up to 64 keys; each read strobe (INT1) puts the next on port B, or 0 when none is waiting |
| `AVR_PS2_KBD_64DD32` | AVR64DD32 | May 2024 | this board's pins, but see below |

The AVR64DD32 program reads the keyboard on PA4's rising edge, turns each key-down into a code and puts it straight on
U11's port, where it stays until the next key.  It doesn't watch PD1, so the CPU can't tell a new key from the last one
read, nor a repeat from a key held.  Its key buffer is filled and never emptied, and its main loop does nothing.  It is
probably unfinished, and **it may not be the program in U11**: the ATtiny4313 program's "0 when no key" fits a polled
port better.  Reading U11 out with a UPDI programmer, if it isn't locked, would settle it.

The codes, the same in both programs:

| Keys | Code |
|---|---|
| letters, without Shift | capitals; with Shift, small letters |
| digits and punctuation | ASCII, shifted as on a US keyboard |
| Backspace, Tab, Enter | 8, 9, 13 |
| Caps Lock | 1 (it is not a lock: the program doesn't track it) |
| Up, Left, Down, Right | 4, 5, 6, 7: from the keypad's 8, 4, 2, 6, or the grey arrows as they come up (below) |
| Ctrl A-Z | 128-153 |
| Alt A-Z | 160-185 |
| Escape then A-Z | 192-217, while Escape is held |
| F1-F12 | 224-235 |

Shift, Ctrl, Alt and Escape send nothing themselves; the program only notes them held.  Its table has 27 for Escape
and 2 and 3 for Ctrl and Alt, but they are caught as modifiers first, so those codes are never sent.  A key-up (`F0`) or
an extended key's `E0` makes it drop the next byte.  So a grey key, which sends `E0` and its code, gives nothing going
down or repeating, but its code coming up (`E0 F0` and its code, the `F0` dropped): the grey arrows give the arrows as
they come up, and keypad Enter and `/` likewise.  Right Ctrl and Right Alt coming up (`E0 F0 14`) are taken as Left
Ctrl and Left Alt going down, so they stay held until the left one is pressed and let go.

- Andrew would rather have key-down and key-up codes, so a rewrite is planned for some time. Notes for it:
  - No board change is needed: U11 already has the PS/2 lines, the 8-bit port and the read strobe.
  - Read the old program out of U11 first, if it isn't locked, so it can be put back.
  - /CPU_KBD_READ is low only while the CPU clock is high: about 80 ns at 6.25 MHz and 40 ns at 12.5 MHz. U11's
    fastest clock is 24 MHz, or 42 ns, and PD1 is not one of the AVR's fully asynchronous pins (Px2 and Px6). So at
    12.5 MHz a read can be missed. A protocol that doesn't rely on seeing every read is safer.
  - J10 is for debugging output: the AVR64DD32 program sets up USART0 on PA0 at 115,200 baud, sending only.

### Hand-made changes on the back

**Neither was necessary in the end** (Andrew, 2026-12-17), so leave both out of a schematic or a new board.

1. **A clock buffer** on a small 6-pin adapter board, with a blue capacitor across its supply. Its chip is hidden.

   | Adapter wire | Goes to | Known |
   |---|---|---|
   | red | CPU pin 8, VDD | P |
   | black | CPU pin 21, VSS | P |
   | top left, through a resistor | VID 80, CPU_CLOCK | P |
   | top right, through a resistor | VID 79, NOT_CPU_CLOCK | P |
   | bottom left, through a resistor | CLK test point | P |
   | bottom right, through a resistor | expansion slot contact hand-marked /CLK | P |

   The wiring fits a dual non-inverting buffer such as a 74LVC2G34, turned half round on the adapter (S). The resistors'
   bands look like 10 ohm (G). It is not known whether the original clock tracks were cut.
2. **A 9-pin resistor network** on the ACIA: eight pull-ups from D0-D7 (pins 18-25) to VDD (pin 15). Value unknown.
   It is there so that an address with nothing at it reads `$FF`.

Both changes only strengthen signals; neither changes the logic. The bare wire at CLK on the front is at the same hole as the
buffer's resistor, so it is probably that resistor's lead.

### Parts changed from REV C

These two **were** needed, so a new board should have them (Andrew, 2026-12-21):

1. **The DAC resistors** were fitted as REV C has them, each colour's values the wrong way round, so Andrew took them
   off and swapped them.  The table under Video output is the board as it is now.
2. **The pixel latch**: REV C's 74AC573, a transparent latch, gave glitches in the picture, so Andrew put in the
   edge-triggered 74AHC574 that is there now.  The two have the same pins but 11, LE on one and the clock on the other.

## Parts

| Part | What | Known |
|---|---|---|
| CPU | W65C816S, run at 6.25 and 12.5 MHz, 5 V | S |
| MAP, VID | 2 x EPM7128SLC84-15 (REV C draws Atmel ATF15xx, the same pinout) | C (as compiled for), P |
| ROM | SST39SF040 (U10), 512K x 8 | D, P |
| RAM0, RAM1 | AS7C4096A-12 (U7, U9), 512K x 8, 12 ns | D, P |
| VRAM | AS7C4096A (U17) | D |
| Bank latch | 74AC573 (U2) | D, P |
| Data buffer | 74AC245 (U3) | D, P |
| ACIA | W65C51N | P |
| ACIA clock | 1.8432 MHz oscillator (Y2) | D |
| Main clock | 25 MHz oscillator (Y1) | C, D |
| Pixel latch | 74AHC574 (U18); REV C has a 74AC573 | P |
| DAC | 3-3-2 RGB, resistors | D, P |
| Keyboard port | AVR64DD32 (U11) behind an AC541 (U12) | D, P |
| SD card, 2 SNES pads, LED | on MAP | C |
| Reset | MIC6315-46 supervisor (U4) and the button S1 | D |
| Power | see Power | D |

## Clock and reset

| Net | From | To | Known |
|---|---|---|---|
| 25MHZ | oscillator | VID 83 | C |
| CPU_CLOCK | VID 80 | MAP 83 | C |
| CPU_CLOCK | VID 80 | CPU PHI2, ACIA PHI2, slot pin 1 | D |
| NOT_CPU_CLOCK | VID 79 | MAP 81 (not used inside) | C |
| NOT_CPU_CLOCK | VID 79 | '573 latch enable, '245 /OE, slot pin 2 | D |
| /RESET | U4 pin 2, with R6 (10K) to 5 V | VID 1, MAP 1 | C |
| /RESET | U4 pin 2 | CPU /RES, ACIA /RES, U11 RESET, slot pin 6 | D |

Neither CPLD makes an enable for the '573 or the '245, yet VID sends out an inverted clock that neither chip uses.
That is what WDC's recommended circuit (datasheet figure 5-1) needs: the '573 is open while the clock is low, and
the '245 drives while it is high.

## CPU

| CPU signal | Goes to | Known |
|---|---|---|
| A0-A15 | system address bus, directly | D |
| D0-D7 | '573 inputs, and the '245 B side | D |
| RWB | MAP 44 | C |
| RWB | ACIA R/W, and the slots | D |
| VDA, VPA | MAP 39, 40 | C |
| BE | MAP 45, the slots, and R5 (3K) to 5 V | C, D |
| E, /VP, RDY | MAP 46, 35, 37 (inputs, not used inside).  REV C has /VP on MAP 41 | C |
| RDY | R4 (3K) to 5 V, and the slots (the software uses `WAI`, which pulls RDY low) | D |
| /IRQ | VID 48, through U20 (below); R2 (3K) to 5 V; the ACIA; the slots | S, D for R2 |
| /NMI, /ABORT | R1 and R3 (3K) to 5 V; /NMI also to the slots | D |
| /RES | R6 (10K) to 5 V, and U4's /RESET | D |
| MLB, MX | not connected | D |

- '573 (U2): D = CPU D0-D7, Q = A16-A23, /OE = MAP 51 (the inverse of BE), LE = NOT_CPU_CLOCK (D).
- '245 (U3): A side = system data bus, B side = CPU, DIR = MAP 50, /OE = NOT_CPU_CLOCK (D). DIR is low only for a CPU
  write with BE high.

## System bus

| Net | MAP pins | VID pins | Other chips |
|---|---|---|---|
| D0-D7 | 12, 11, 10, 9, 8, 6, 5, 4 | 8, 9, 10, 11, 12, 15, 16, 17 | ROM, RAM0, RAM1, VRAM, ACIA, keyboard, pixel latch |
| A0-A6 | 15, 16, 17, 18, 20, 21, 22 | 84, 81, 77, 76, 75, 74, 73 | memories, ACIA (A0, A1) |
| A7-A14 | none | 70, 69, 68, 67, 65, 64, 63, 61 | memories |
| A15 | 24 | 60 | memories |
| A16-A18 | 25, 27, 28 | 58, 57, 56 | memories |
| A19-A23 | 29, 30, 31, 33, 34 | none (REV C: A19 on VID 55) | the slots (D) |
| /MEM_READ | 48 | 54 | ROM, RAM0, RAM1 /OE, the slots |
| /MEM_WRITE | 49 | 52 | ROM, RAM0, RAM1 /WE, the slots |

The CPLD pins are certain and the other chips drawn (D). MAP uses only A0-A2 and A19-A23; its A3-A6 and A15-A18 pins
are wired but not used.

**VRAM is on the same data bus as everything else (D).** In blanking VID drives zeros on its D0-D7 pins, which
only works if those pins reach the pixel latch. The same pins carry the CPU's register accesses. No CPLD output
enables a separate video data buffer. The bus is free for video while the clock is low, because the '245 is off and
/MEM_READ is high.

## Memories

| Chip | Address | /CE | /OE | /WE | Known |
|---|---|---|---|---|---|
| ROM (U10) | A0-A18 | MAP 69 | /MEM_READ | /MEM_WRITE | C, D |
| RAM0 (U7) | A0-A18 | MAP 68 | /MEM_READ | /MEM_WRITE | C, D |
| RAM1 (U9) | A0-A18 | MAP 67 | /MEM_READ | /MEM_WRITE | C, D |
| VRAM (U17) | VIDEO_ADDR0-18 | VID 25 | VID 39 | VID 27 | C, D |

- VIDEO_ADDR0-18 are VID 18, 20, 21, 22, 24, 28, 29, 30, 31, 34, 46, 45, 44, 41, 40, 37, 36, 35, 33 (C).
- VID takes /VIDEO_RAM_SELECT (MAP 65 to VID 51) and /VIDEO_REG_SELECT0 (MAP 64 to VID 50) (D).
- VID 49 (VIDEO_REG_SELECT1) and MAP 63 (CPU_VIDEO_SELECT2) are one track, spare at both ends (D).

What the startup code shows:

- `Start.asm` copies banks `$00-$07` to `$10-$17`, sets `$380000` bit 6, then carries on at the same address. So the
  ROM is at `$000000` at reset, RAM0 at `$100000`, and they change places. All eight banks are copied, so each is 512K.
- Nothing uses the stack before the swap, because bank 0 is still ROM.
- The 12.5 MHz clock is selected only **after** the swap, so the ROM is too slow for it.
- `MainCircles.c` shows pages 0 and 1 and keeps a background in page 2. It worked on the board, so VRAM holds at least
  those three separate 64K pages (the next chip size up is 256K), the CPU can read it, and page flipping works.
- `InitHeap` is given `$080000-$0FFFFF`, so RAM1 is fitted.

### Speeds needed

Worst case, from the 5 V datasheet figures, the CPLDs' 15 ns, and an assumed 6 ns each for the '573 and '245:

| Clock | /CE to data | /OE to data | So |
|---|---|---|---|
| 6.25 MHz | 90 ns | 49 ns | a 70 ns flash such as an SST39SF040-70 fits |
| 12.5 MHz | 10 ns | 9 ns | fast SRAM; a 55 or 70 ns part cannot work |

The RAMs fitted are 12 ns, so at 12.5 MHz /CE misses the worst-case figure by about 2 ns. It works in practice.

**CPU reads of VRAM at 12.5 MHz don't meet worst-case timing with any RAM.** The select passes through both CPLDs and is
valid 69 ns into an 80 ns cycle, when the data is needed by 64 ns. Real parts are faster than worst case, and
**it does work in practice**: Andrew remembers `MainCircles` working on the board. That program copies its background out of VRAM
every frame, and it must have been at 12.5 MHz, because the CPU clock is also the pixel clock and VGA needs 12.5 MHz.
So this is a lack of guaranteed margin (a hot board, or a slower replacement chip), not a fault.

## ACIA

| ACIA pin | Connects to | Known |
|---|---|---|
| RS0, RS1 | A0, A1 (data, status, command, control at `$300000-3`) | D |
| /CS1 | MAP 61 | C, D |
| CS0 | 5 V | D |
| XTAL1 | the 1.8432 MHz oscillator Y2; XTAL2 and RxC not connected | D |
| RTS (8), CTS (9), TxD (10), RxD (12) | J15 pins 2, 6, 5, 4, counted from the end marked B: the order of a 5 V FTDI cable (TTL-232R-5V); pin 1 ground, pin 3 not connected | P, D |
| DTR | not connected | D |
| DSR, DCD | ground | D |
| /IRQ | CPU /IRQ: straight in REV C, probably through U20 on the board, see below | D, G for U20 |

- `RAM_TEST.asm` writes control `$10`, commented 115200 baud. That value divides the crystal by 16, and
  1.8432 MHz / 16 = 115,200.
- The serial code waits a fixed time after each byte and never polls "transmit empty". The W65C51N needs exactly that,
  because of a fault in that status bit.
- VID drives /IRQ both high and low, not open-drain. An ACIA /IRQ tied straight to the same net would fight it, so it is
  either unconnected or joined through a gate or diode. No software here uses ACIA interrupts on this board.
- REV C joins the ACIA's /IRQ straight to the CPU's and leaves VID 48 unconnected, before VID made an interrupt.  U20
  is on the board but not in REV C, so it is probably the gate added for that (G): VID 48 and the ACIA's /IRQ on its
  inputs (pins 1 and 3), its two open-drain outputs (pins 6 and 4) joined on CPU pin 4.  The pull-up is probably R2
  (3K), the /IRQ pull-up in REV C, not R3 beside U20, which is the /ABORT pull-up there.  The line is thought to be
  connected, but the ACIA's interrupts, sending and receiving, didn't work on the board.

## Video output

| Net | From | To | Known |
|---|---|---|---|
| VIDEO_DATA_LATCH | VID 6 | pixel latch clock (pin 11) | D |
| D0-D7 | system data bus | pixel latch inputs, in order (D0 to 1D) | D |
| Red | latch bits 0-2 | DAC, VGA 1 | D |
| Green | latch bits 3-5 | DAC, VGA 2 | D |
| Blue | latch bits 6-7 | DAC, VGA 3 | D |
| HSYNC, VSYNC | VID 4, 5 | VGA 13, 14; VGA 5-10 are ground, 4, 11, 12 and 15 not connected | C, D |

- The colour bits come from `RGB()` in `Graphics.asm`.

The DAC, from `Pictures\SFT65816_3_R17toR23.jpg`:

| U18 output | Resistor | Value | Colour bit |
|---|---|---|---|
| Q1 (19) | R17 | 1.1K | red 0 |
| Q2 (18) | R18 | 560 | red 1 |
| Q3 (17) | R19 | 270 | red 2 |
| Q4 (16) | R20 | 1.1K | green 0 |
| Q5 (15) | R21 | 560 | green 1 |
| Q6 (14) | R22 | 270 | green 2 |
| Q7 (13) | R26 | 470 | blue 0 |
| Q8 (12) | R27 | 240 | blue 1 |
| none | R25, R24, R23 | 150 each | red, green and blue to ground |

- The tracks from U18 to the resistors are **P** and **D**, and D0-D7 reach U18 in order (D).
- These are the values after Andrew swapped them (Parts changed from REV C).  REV C has each colour the other way round:
  R17 and R20 270, R19 and R22 1K1, R26 240, R27 470.
- 150 and 560 are **P**. The others are blurred, and some upside down; read again on 2026-12-21, R17 and R20 look like
  the EIA-96 code 05B (1.10K), R19 and R22 like 271, R26 471 and R27 241, and R23-R25 are 18A (150, EIA-96).  So all
  are **P**, if not sharp.  They give weights of 1:2:4 and 1:2, and the same full brightness for all three colours.
- The weights are close to even steps: red and green 0.14, 0.28, 0.58 of full scale; blue 0.34, 0.66.
- U18 runs from 5 V in REV C (D).  Into a 75 ohm monitor that gives a full scale of about 1.2 V, where VGA wants 0.7 V:
  bright, but monitors take it.  From 3.3 V it would be 0.7 to 0.8 V.

- VIDEO_DATA_LATCH is the CPU clock. It must clock the latch on its **rising** edge, when the video half of the cycle ends.
  A transparent latch ('573) would put CPU traffic on the screen: REV C's '573 did, and was changed for the '574.

## Other I/O

| Net | Pin | Known |
|---|---|---|
| /CPU_KBD_READ, read strobe at `$380007` | MAP 60 | C |
| SPI clock, MOSI, MISO | MAP 74, 73, 76 | C |
| SD card select, detect | MAP 75, 70 | C |
| SNES clock, latch (shared by both pads) | MAP 80, 79 | C |
| SNES data, pads 1 and 2 | MAP 2, 84 | C |
| LED | MAP 77; probably D5 with R28 (not in REV C) | C, G for D5 |
| Selects for `$400000`, `$600000`, `$800000`, `$A00000`, `$C00000` | MAP 58, 57, 56, 55, 54, to pin 3 of J3, J4, J5, J6, J7 | C, D |
| Test points TP9, TP10, TP11 | MAP 36, 41, 52 (not in REV C) | C |
| Test point TP14 | VID 55 (A19 in REV C) | C |
| JTAG TDI, TMS, TCK, TDO | 14, 23, 62, 71 on both; header J2, with R10 (10K) pulling TMS up and R11 (1K) TCK down | C, D |

- JTAG is one chain: J2's TDI to MAP, MAP's TDO to VID's TDI, VID's TDO back to J2 (D).
- The SD card is 3.3 V and the CPLDs are 5 V. U14 (74LVC125, run from 3.3 V) lowers the clock, MOSI and select, and U15
  (74AHCT1G125, from 5 V) lifts MISO, which R15 (10K) pulls up to 3.3 V. R16 (10K) pulls the card detect up to 5 V,
  and the socket's write-protect pin is grounded (D).
- Test points: TP5 the card select (marked MOSI in REV C, wrongly), TP6 the clock, TP7 MOSI, TP8 MISO (D).
- The SNES sockets are J8 (pad 1) and J9 (pad 2), sharing 5 V, clock and latch (D).

## Expansion slots

J3-J7, TE 5530843-5, 50 contacts, all wired the same but for pin 3, the slot's select (D):

| Pins | Signal |
|---|---|
| 1, 2 | CPU_CLOCK, NOT_CPU_CLOCK |
| 3 | the slot's select: `$400000` J3, `$600000` J4, `$800000` J5, `$A00000` J6, `$C00000` J7 |
| 4, 5 | RDY, BE |
| 6, 7, 8 | /RESET, /NMI, /IRQ |
| 9 | R/W |
| 10, 11 | /MEM_READ, /MEM_WRITE |
| 12-19 | D7-D0 |
| 20, 21, 22 | A23, A22, A21 |
| 23, 28, 50 | ground |
| 24, 27 | 5 V |
| 25, 26 | +15 V |
| 29-49 | A20 down to A0 |

## Power

| Part | What | Known |
|---|---|---|
| J1 | DC jack (marked +18VDC on the board), then SW1 and D1 (SS36) against reversal; the input net is called +20V | D, P |
| U5 | TPS5420D switcher to 5 V: L1 33 uH, D3 (B350A), C7 330 uF; R8 10K and R9 3K24 set 1.221 V x (1 + 10/3.24) = 5.0 V | D |
| U6 | MC7815CD2TG, +15 V for the slots only, with 0.47 uF tantalum on each side (C14, C15) | D |
| D2, R7 | the power LED, through 3K | D, P |
| TP1, TP2 | 5 V and +15 V; TP3, TP4 ground | D |

Nothing on the board uses +15 V; it is there for cards.

## Not recoverable from these files

- what the board changed from REV C, beyond the parts seen on the photos: where U20, TP9-TP14 and D5 connect
- whether the program in the keyboard microcontroller is the AVR64DD32 project, and how the CPU learns a key is waiting

## Things that could mislead

- `Andre65\docs\serial_connection.jpg` shows a W65C51N, an EPM7128SLC84-15 and what looks like a 1.8432 MHz oscillator.
  It was taken on 2023-07-26, four months before the 65C816 CPLD projects were started, so it is probably the earlier
  6502 board. It supports the guesses above only if Andre used the same parts again.
- `RAM_TEST.asm` flashes `$380000` bit 7. That was the LED in the March 2024 CPLD, but it is now `$380005` bit 6. On the
  current CPLD the same writes also clear bit 6, which swaps the ROM back to `$000000`.
- `C02Monitor.asm` expects its I/O at `$FE00`, so it describes different hardware.

## Quick checks on the board

The ones REV C answered (the shared data bus, the bus circuit, the spare select, the keyboard strobe, U18's supply)
are gone.  What is left is where the board differs from REV C:

1. VID 48 to ACIA /IRQ: shows how interrupts are joined. For U20's part: CPU pin 4 to U20 pins 4 and 6, and to R2 or
   R3; VID 48 and ACIA pin 26 to U20 pins 1 and 3.
2. MAP 41 to TP10 and MAP 35 to CPU pin 1 (/VP): confirms the CPLD project's pins, not REV C's.
3. VID 55 to TP14, and not to A19 (U2 pin 16): the same for VID.
4. MAP 77 to R28 or D5: confirms the LED.
5. VID 80 to the CLK test point, power off: near 0 ohms means the original clock track is still there beside the buffer.
