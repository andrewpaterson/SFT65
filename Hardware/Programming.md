# Programming the SFT board

What a program sees.  Worked out from the CPLD projects beside this page, so it is certain unless it says otherwise.

## Memory map

| Address | At reset | After the swap |
|---|---|---|
| `$000000-$07FFFF` | ROM, 512K | RAM0, 512K |
| `$080000-$0FFFFF` | RAM1, 512K | RAM1 |
| `$100000-$17FFFF` | RAM0 | ROM |
| `$180000-$1FFFFF` | nothing | nothing |
| `$200000-$27FFFF` | video RAM, 512K, eight pages of 64K | the same |
| `$280000-$2FFFFF` | video registers, repeating every 4 bytes | the same |
| `$300000-$37FFFF` | W65C51N serial chip, repeating every 4 bytes | the same |
| `$380000-$3FFFFF` | input and output, repeating every 8 bytes | the same |
| `$400000-$DFFFFF` | five expansion selects, 2 MB each | the same |
| `$E00000-$FFFFFF` | nothing | nothing |

- Writing `$40` to `$380000` swaps the ROM and RAM0.  A program copies itself to RAM0 first and carries on at the same
  address.
- Nothing drives the data bus for an address with nothing at it.  What a read gives is not known.

## Video registers

| Address | Write | Read |
|---|---|---|
| `$280000` | the page: bits 0-2 choose the 64K of video RAM shown | all eight bits written |
| `$280001` | bit 7: 1 is the 12.5 MHz clock, 0 is 6.25 MHz | not driven |
| `$280002` | anything: the timer interrupt is cleared | bit 0: the fast clock is on; bit 7: the timer interrupt is waiting; bits 1-6 not driven |
| `$280003` | nothing | not driven |

Reset clears the page, chooses 6.25 MHz and clears the timer interrupt.

### The picture

- 320 x 200, one byte a pixel, at `row * 320 + column` in the page shown.
- Red is bits 0-2, green bits 3-5 and blue bits 6-7.
- A pixel is one CPU clock, so **the frame rate follows the clock**: 59.5 a second at 12.5 MHz, half that at 6.25 MHz.

| In CPU clocks or lines | Shown | Front porch | Sync | Back porch | Total |
|---|---|---|---|---|---|
| A line | 320 | 8 | 48 | 24 | 400 |
| A frame | 400 (40 to 439) | 50 | 2 (490 and 491) | 73 | 525 |

- Each row of the picture is shown on two lines.
- The page register is used as each pixel is read, so changing it part way through a frame changes the rest of the frame.
- A program can't read the line being shown, but it can count its way to it: the timer and the picture both start at
  reset, and 84 of the timer's ticks are exactly 5 frames.  A program that has missed no tick since the reset knows
  where the picture is, and can change the page in the 50,000 clocks between the last row of one frame and the first of
  the next (`SFTBoardLib/SFTBoardStart.asm`).  This is from the design and hasn't been tried on the board.

### The colours

The DAC is resistors, so its steps are not quite even.  Each bit's part of full brightness:

| Colour | Bit 0 | Bit 1 | Bit 2 |
|---|---|---|---|
| Red, green | 0.142 | 0.279 | 0.579 |
| Blue | 0.338 | 0.662 | |

### The timer

Every 12,500 CPU clocks the timer asks for an interrupt: each millisecond at 12.5 MHz and every two at 6.25 MHz.  /IRQ
stays low until `$280002` is written.  Nothing turns the timer off but the CPU's I flag.

## Serial

The W65C51N, with data, status, command and control at `$300000` to `$300003`.  Its crystal is 1.8432 MHz, so control
`$1F` is 19,200 baud and `$10` is 115,200.

- **Transmit empty is always 1** (a fault in the chip), so a program must wait the time a byte takes before sending the
  next, or the byte being sent is spoilt.
- **Its interrupts don't work**, sending or receiving: the line is thought to be connected to the CPU, but they didn't
  arrive on the board.  Poll the status.

## Input and output

| Address | Write | Read |
|---|---|---|
| `$380000` | bit 6: 1 swaps the ROM and RAM0 | not driven |
| `$380001` | the byte to send to the SD card | the byte received |
| `$380002` | anything: sends and receives a byte | not driven |
| `$380003` | | SNES pad: bits 7-4 are A, X, L, R; bits 3-0 are 1 |
| `$380004` | | SNES pad: bits 7-0 are B, Y, Select, Start, Up, Down, Left, Right |
| `$380005` | control, below | control, and bits 3 and 7 |
| `$380007` | | the keyboard's byte |

Control, `$380005`, cleared by reset:

| Bit | |
|---|---|
| 0-2 | the SD card's clock: the CPU clock divided by 8, 16, 32, 64, 128, 256, 512 or 1,024 |
| 3 | read only: 1 when the last byte has been sent |
| 4 | 1 selects the SD card |
| 5 | the pad read: 1 is pad 1 and 0 is pad 2 |
| 6 | 1 lights the LED |
| 7 | read only: the card socket's detect switch |

- **SD card:** no card has been connected to the board yet, so all of this is from the design alone, with the detect
  switch taken to be 0 with a card in.  SPI mode 0, highest bit first.  A byte takes 64 CPU clocks at setting 0 and 8,192 at setting 7.  The sent
  byte is shifted out of its register with zeros behind it, so write `$380001` before every `$380002`, with `$FF` to
  read.  Wait for bit 3 before writing either: `$380002` only sets the bit counter back, so a byte started too soon
  leaves the card part of the way through one until it is deselected.  The board sends eight clocks by itself at a reset.
- **Pads:** the board reads the chosen pad over and over by itself, every 4,096 CPU clocks.  A pressed button is 1.
  After choosing the other pad, wait for two whole reads (8,192 clocks) before believing the registers.  The design
  turns the pad's line over once for `$380003`; whether it does for `$380004` depends on a Quartus part, and bits 3-0
  would be 0 with a standard pad, so both are to be checked on the board.
- **Keyboard:** reading `$380007` takes the next code, or gives 0 when there is none; up to 16 wait.  The codes are
  those of Andre's decoder (`Board Reconstruction.md`, "The microcontroller's programs"), sent as a key goes down and
  again while it's held: capitals without Shift and small letters with it, US punctuation, 8, 9 and 13 for Backspace,
  Tab and Enter, 1 for Caps Lock, 4-7 for Up, Left, Down and Right, 128-153 for Ctrl and a letter, 160-185 for Alt,
  192-217 for Escape held, and 224-235 for F1-F12.  Shift, Ctrl, Alt and Escape send nothing themselves.  The codes
  are certain; the 0 when there is none and the 16 are from his older ATtiny4313 program, as the program in U11 isn't
  known for certain.  The keyboard microcontroller is to be rewritten.
