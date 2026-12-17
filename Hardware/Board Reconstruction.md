# Andre's 65C816 SFT board: reconstructed connections

Worked out on 2026-12-17 without the board's schematic, from:

- the CPLD projects `65C816_MEM_MAP` (May 2024) and `65C816_VIDEO` (April 2024): pin numbers and logic
- the board's software: `Andre65\Tide\Video` and `Andre65\Video Test\RAM_TEST.asm`
- the W65C816S and W65C51N datasheets
- photos of both sides of the board, `Pictures\SFT65816_1_front.jpg` and `SFT65816_1_back.jpg`, and close-ups beside them

How each connection is known:

- **C, certain**: it is a pin assignment or logic in the CPLD projects.
- **S, strong**: the CPLD logic or the running software only makes sense this way.
- **G, guess**: usual practice; nothing here proves it.
- **P, photo**: read or followed on the photos.

Names starting with `/` are active low. "MAP" is the 65C816_MEM_MAP CPLD and "VID" the 65C816_VIDEO CPLD.
CPLD pin numbers are for the 84-pin PLCC.

## What the photos show

The board is marked "SFT - 65816 MAIN BOARD REV 1.0" and `4200524A_Y4_231230`.

| Ref | Part | Known |
|---|---|---|
| CPU | W65C816S6TPG-14, 40-pin DIP | P |
| ROM | SST 39SF040 70-4C-PHE (70 ns), in a ZIF socket | P |
| U7, U9 | AS7C4096A-12TCN, 512K x 8, 12 ns: RAM0 and RAM1, which is which unknown | P part, S use |
| U17 | Alliance SRAM by the video parts, probably the same type: VRAM | G |
| U3, U2 | AC245 data buffer, AC573 bank latch | P |
| U19 | W65C51N6TPG-14 ACIA, 28-pin DIP | P |
| Socket by the VGA connector | VID: its pin 83 is tracked to oscillator Y1, and 79 and 80 are hand-marked /CLK and CLK | P |
| Socket by TP9, TP10, TP11 | MAP | S |
| U18 | AHC574, the pixel latch | P |
| R17-R27 | the video DAC (Andrew confirms); values under Video output | P |
| U11 | 32-pin microcontroller for the keyboard, marking not readable: a Microchip AVR DB or DD by its pinout, for example AVR128DB32 | S family, G size |
| U12 | AC541, 8-bit three-state buffer from U11 to the data bus | P |
| U14 | LVC125A, four three-state buffers, run from U13's output: lowers the SD card's clock, MOSI and select to 3.3 V | P part, S use |
| U13 | 5-pin, marked QAKMRS (read by Andrew; part not found): by its wiring the 3.3 V regulator for the SD card and U14 | S |
| U15 | 5-pin, marked B25J, which TI's datasheet lists for the SN74AHCT1G125; it lifts the SD card's 3.3 V MISO to 5 V | S |
| R3 | marked 302, 3K (read by Andrew); "20E" is the same marking upside down | S |
| U20 | SN74LVC2G07, dual open-drain buffer: marked C07F (read by Andrew), which TI's datasheet lists for the 6-pin part | S |
| U4, U5, U6 | not identified | |
| R13, R14, R16 | marked 01C, 10K | P |
| R12 | looks like 01B, 1K: the resistor of LED D4 | P |
| Five expansion slots | 50 contacts in the one counted; most pins are joined straight across all five | P |

**The CPLDs are in the right sockets** (Andrew, 2026-12-17). Their stickers don't match the wiring, though: the chip
stickered "Memory" is in the socket by the VGA connector, whose pins 79, 80 and 83 carry the clocks as in the 65C816_VIDEO
project. So go by the socket, not the sticker, when reprogramming one: VID is by the VGA connector, MAP by TP9-TP11.

### The keyboard port

Andrew confirms that U11 is an 8-bit Microchip microcontroller that decodes the PS/2 keyboard, but not which one.
U11's power and programming pins are where the AVR DB datasheet (DS40002247) puts them on the 32-pin package.
A UPDI programmer on the 6-pin header can read the chip's signature, which gives the exact model without the marking.

| U11 pin | Goes to | Known |
|---|---|---|
| 1, 2 (PA3, PA4) | PS/2 clock and data, with R13 and R14 as pull-ups; which is which unknown | S |
| 6-9 (PC0-PC3), 14-17 (PD4-PD7) | the eight inputs of U12; bit order not followed | P |
| 11 (PD1) | /CPU_KBD_READ: the same track as U12 pin 19 | P |
| 10, 18, 28 (VDDIO2, AVDD, VDD) | supply, each with its own capacitors | P |
| 26 (RESET), 27 (UPDI) | the 6-pin programming header | P |
| 26 (RESET) | also a track towards MAP, probably /RESET | G |
| 30, 31 (PA0, PA1) | probably two pins of J10, a serial port for debugging | G |
| 32 (PA2) | LED D4 | P |

- /CPU_KBD_READ (MAP 60) enables U12 through its pin 19, so reading `$380007` puts U11's byte on the data bus (S).
- U11 sees the same strobe on PD1, so it can tell when the CPU has taken a byte and offer the next (S). No "key waiting"
  line to the CPU was found, so the program in U11 probably gives a special value, such as 0, when there is none (G).
- **U11's program sends ASCII on key down, with repeat, and the keyboard modifiers** (Andrew). It sends no key-up. How the
  modifiers are coded is not known. Its source is not in these files.
- Andrew would rather have key-down and key-up codes, so a rewrite is planned for some time. Notes for it:
  - No board change is needed: U11 already has the PS/2 lines, the 8-bit port and the read strobe.
  - Read the old program out of U11 first, if it isn't locked, so it can be put back.
  - /CPU_KBD_READ is low only while the CPU clock is high: about 80 ns at 6.25 MHz and 40 ns at 12.5 MHz. U11's
    fastest clock is 24 MHz, or 42 ns, and PD1 is not one of the AVR's fully asynchronous pins (Px2 and Px6). So at
    12.5 MHz a read can be missed. A protocol that doesn't rely on seeing every read is safer.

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

## Parts

| Part | What | Known |
|---|---|---|
| CPU | W65C816S, run at 6.25 and 12.5 MHz, 5 V | S |
| MAP, VID | 2 x EPM7128SLC84-15 | C (as compiled for) |
| ROM | 512K x 8, one chip select | S |
| RAM0, RAM1 | 2 x 512K x 8 SRAM, 12 ns | S size, P speed |
| VRAM | 512K x 8 SRAM, fast | S |
| Bank latch | 74x573 | C that there is one, S wiring |
| Data buffer | 74x245 | C that there is one, S wiring |
| ACIA | W65C51N | P |
| ACIA clock | 1.8432 MHz | S |
| Main clock | 25 MHz oscillator | C |
| Pixel latch | 74AHC574 | P |
| DAC | 3-3-2 RGB, resistors | S format, P resistors |
| Keyboard port | AVR microcontroller behind an AC541 | S, P |
| SD card, 2 SNES pads, LED | on MAP | C |

## Clock and reset

| Net | From | To | Known |
|---|---|---|---|
| 25MHZ | oscillator | VID 83 | C |
| CPU_CLOCK | VID 80 | MAP 83 | C |
| CPU_CLOCK | VID 80 | CPU PHI2, ACIA PHI2 | S |
| NOT_CPU_CLOCK | VID 79 | MAP 81 (not used inside) | C |
| NOT_CPU_CLOCK | VID 79 | '573 latch enable, '245 /OE | S |
| /RESET | reset circuit | VID 1, MAP 1 | C |
| /RESET | reset circuit | CPU /RES, ACIA /RES | S |

Neither CPLD makes an enable for the '573 or the '245, yet VID sends out an inverted clock that neither chip uses.
That is what WDC's recommended circuit (datasheet figure 5-1) needs: the '573 is open while the clock is low, and
the '245 drives while it is high.

## CPU

| CPU signal | Goes to | Known |
|---|---|---|
| A0-A15 | system address bus, directly | S |
| D0-D7 | '573 inputs, and the '245 B side | S |
| RWB | MAP 44 | C |
| RWB | ACIA R/W | S |
| VDA, VPA | MAP 39, 40 | C |
| BE | MAP 45; pulled up or a jumper | C, G pull-up |
| E, /VP, RDY | MAP 46, 35, 37 (inputs, not used inside) | C |
| RDY | pull-up resistor (the software uses `WAI`, which pulls RDY low) | G |
| /IRQ | VID 48 | S |
| /NMI, /ABORT | pull-ups | G |

- '573: D = CPU D0-D7, Q = A16-A23, /OE = MAP 51 (the inverse of BE).
- '245: A side = system data bus, B side = CPU, DIR = MAP 50. DIR is low only for a CPU write with BE high.

## System bus

| Net | MAP pins | VID pins | Other chips |
|---|---|---|---|
| D0-D7 | 12, 11, 10, 9, 8, 6, 5, 4 | 8, 9, 10, 11, 12, 15, 16, 17 | ROM, RAM0, RAM1, VRAM, ACIA, keyboard, pixel latch |
| A0-A6 | 15, 16, 17, 18, 20, 21, 22 | 84, 81, 77, 76, 75, 74, 73 | memories, ACIA (A0, A1) |
| A7-A14 | none | 70, 69, 68, 67, 65, 64, 63, 61 | memories |
| A15 | 24 | 60 | memories |
| A16-A18 | 25, 27, 28 | 58, 57, 56 | memories |
| A19-A23 | 29, 30, 31, 33, 34 | none | expansion (G) |
| /MEM_READ | 48 | 54 | ROM, RAM0, RAM1 /OE |
| /MEM_WRITE | 49 | 52 | RAM0, RAM1 /WE |

The CPLD pins are certain and the other chips strong. MAP uses only A0-A2 and A19-A23; its A3-A6 and A15-A18 pins
are wired but not used.

**VRAM looks to be on the same data bus as everything else (S).** In blanking VID drives zeros on its D0-D7 pins, which
only works if those pins reach the pixel latch. The same pins carry the CPU's register accesses. No CPLD output
enables a separate video data buffer. The bus is free for video while the clock is low, because the '245 is off and
/MEM_READ is high. To check: there should be continuity from ROM D0 to VRAM D0.

## Memories

| Chip | Address | /CE | /OE | /WE | Known |
|---|---|---|---|---|---|
| ROM | A0-A18 | MAP 69 | /MEM_READ | high, or /MEM_WRITE | S, G for /WE |
| RAM0 | A0-A18 | MAP 68 | /MEM_READ | /MEM_WRITE | S |
| RAM1 | A0-A18 | MAP 67 | /MEM_READ | /MEM_WRITE | S |
| VRAM | VIDEO_ADDR0-18 | VID 25 | VID 39 | VID 27 | S |

- VIDEO_ADDR0-18 are VID 18, 20, 21, 22, 24, 28, 29, 30, 31, 34, 46, 45, 44, 41, 40, 37, 36, 35, 33 (C).
- VID takes /VIDEO_RAM_SELECT (MAP 65 to VID 51) and /VIDEO_REG_SELECT0 (MAP 64 to VID 50) (S).
- VID 49 (VIDEO_REG_SELECT1) and MAP 63 (CPU_VIDEO_SELECT2) are both spare inputs; they may be one track (G).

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
| RS0, RS1 | A0, A1 (data, status, command, control at `$300000-3`) | S |
| /CS1 | MAP 61 | S |
| CS0 | high | G |
| XTAL1 | 1.8432 MHz | S |
| RTS (8), CTS (9), TxD (10), RxD (12) | J15 pins 2, 6, 5, 4, counted from the end marked B: the order of a 5 V FTDI cable (TTL-232R-5V) | P |
| /IRQ | CPU /IRQ, probably through U20, see below | G |

- `RAM_TEST.asm` writes control `$10`, commented 115200 baud. That value divides the crystal by 16, and
  1.8432 MHz / 16 = 115,200.
- The serial code waits a fixed time after each byte and never polls "transmit empty". The W65C51N needs exactly that,
  because of a fault in that status bit.
- VID drives /IRQ both high and low, not open-drain. An ACIA /IRQ tied straight to the same net would fight it, so it is
  either unconnected or joined through a gate or diode. No software here uses ACIA interrupts on this board.
- U20 is probably that gate (G): VID 48 and the ACIA's /IRQ on its inputs (pins 1 and 3), its two open-drain outputs
  (pins 6 and 4) joined on CPU pin 4, and R3 (3K) pulling the line up. The line is thought to be connected, but the
  ACIA's interrupts, sending and receiving, didn't work on the board.

## Video output

| Net | From | To | Known |
|---|---|---|---|
| VIDEO_DATA_LATCH | VID 6 | pixel latch clock | S |
| D0-D7 | system data bus | pixel latch inputs | S |
| Red | latch bits 0-2 | DAC | S |
| Green | latch bits 3-5 | DAC | S |
| Blue | latch bits 6-7 | DAC | S |
| HSYNC, VSYNC | VID 4, 5 | VGA 13, 14 | S |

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

- The tracks from U18 to the resistors are **P**. The colour bits are **S**: they assume D0-D7 reach U18 in order.
- 150 and 560 are **P**. The 1.1K, 270, 470 and 240 markings are blurred, and some are upside down, so they are **S**: the
  readings that also give weights of 1:2:4 and 1:2, and the same full brightness for all three colours. Measure R17, R19,
  R26 and R27 before building another board.
- The weights are close to even steps: red and green 0.14, 0.28, 0.58 of full scale; blue 0.34, 0.66.
- Into a 75 ohm monitor, full scale is about 0.7 to 0.8 V if U18 runs from 3.3 V, and 1.1 to 1.2 V from 5 V. VGA wants
  0.7 V, so 3.3 V is likely (G).

- VIDEO_DATA_LATCH is the CPU clock. It must clock the latch on its **rising** edge, when the video half of the cycle ends.
  A transparent latch ('573) would put CPU traffic on the screen.

## Other I/O

| Net | Pin | Known |
|---|---|---|
| /CPU_KBD_READ, read strobe at `$380007` | MAP 60 | C |
| SPI clock, MOSI, MISO | MAP 74, 73, 76 | C |
| SD card select, detect | MAP 75, 70 | C |
| SNES clock, latch (shared by both pads) | MAP 80, 79 | C |
| SNES data, pads 1 and 2 | MAP 2, 84 | C |
| LED | MAP 77 | C |
| Selects for `$400000`, `$600000`, `$800000`, `$A00000`, `$C00000` | MAP 58, 57, 56, 55, 54 | C, G that they go to a connector |
| Test points TP9, TP10, TP11 | MAP 36, 41, 52 | C |
| Test point TP14 | VID 55 | C |
| JTAG TDI, TMS, TCK, TDO | 14, 23, 62, 71 on both | C |

- JTAG is one chain, MAP then VID, as the programmer files list both chips (S).
- The SD card is 3.3 V and the CPLDs are 5 V, so something must shift the clock, MOSI and select (S). U15 does MISO, and U14 the others.

## Not recoverable from these files

- the parts not identified in the photo table
- the power supply, reset circuit and decoupling
- U13's exact part number
- the program in the keyboard microcontroller, and how the CPU learns a key is waiting
- the ACIA's /IRQ, /NMI, /ABORT and the pull-ups
- the expansion connector's pinout

## Things that could mislead

- `Andre65\docs\serial_connection.jpg` shows a W65C51N, an EPM7128SLC84-15 and what looks like a 1.8432 MHz oscillator.
  It was taken on 2023-07-26, four months before the 65C816 CPLD projects were started, so it is probably the earlier
  6502 board. It supports the guesses above only if Andre used the same parts again.
- `RAM_TEST.asm` flashes `$380000` bit 7. That was the LED in the March 2024 CPLD, but it is now `$380005` bit 6. On the
  current CPLD the same writes also clear bit 6, which swaps the ROM back to `$000000`.
- `C02Monitor.asm` expects its I/O at `$FE00`, so it describes different hardware.

## Quick checks on the board

1. Measure U13 pin 5, which should be 3.3 V. Measure the voltage on U18 pin 20 (3.3 or 5 V).
2. ROM D0 to VRAM D0: continuity means one shared data bus.
3. VID 79 to '573 pin 11 and '245 pin 19: continuity confirms the bus circuit.
4. VID 48 to ACIA /IRQ: shows how interrupts are joined. For U20's part: CPU pin 4 to U20 pins 4 and 6 and to R3; VID 48
   and ACIA pin 26 to U20 pins 1 and 3.
5. VID 49 to MAP 63: shows whether the spare select is wired.
6. MAP 60 to U12 pin 19: confirms the keyboard read strobe.
7. VID 80 to the CLK test point, power off: near 0 ohms means the original clock track is still there beside the buffer.
