; The start up of a program for the SFT board (SFTBoard.h), from the ROM at reset to main in RAM.
;
; At reset the ROM is at $000000 and RAM0 at $100000.  The program is linked to run where it is in the ROM, so the start
; up copies the whole ROM into RAM0, swaps the two, and carries on at the same addresses, now in RAM.
;
; The timer and the picture both start at the reset, and the timer asks for its interrupt every 12,500 clocks.  So the
; number of ticks since the reset says where in a frame the picture is, as long as none is missed, and there is no other
; way to know (Hardware/Programming.md).  Before the swap the stack would be in ROM, so there can be no interrupts: the
; copy looks at the timer itself, more often than it ticks.
;
; What is counted is the beam's place in the frame, in units of 500 clocks: a tick is 25 of them and a frame (210,000
; clocks) is 420.  84 ticks are 5 frames.
;
; A program has no heap, and its globals can't have constructors.


STACK_TOP		= 0xEFFF
TICK_UNITS		= 25
FRAME_UNITS		= 420
BLANK_UNITS		= 352			; The beam is past the last row of the picture: its line 440 of 525.
							; The board's timer is taken to start with the picture: if the flip is seen part
							; way down the screen, this is the number to change.
COPY_BYTES		= 128			; From each of the 8 banks between looks at the timer: 7,300 clocks or so.

VIDEO_PAGE		= 0x280000
VIDEO_CLOCK		= 0x280001
VIDEO_STATUS	= 0x280002
IO_SWAP			= 0x380000


		.section rodata.NativeVectors, at 0xFFE4, keep
		.word OtherStub				; $FFE4 COP
		.word OtherStub				; $FFE6 BRK
		.word OtherStub				; $FFE8 ABORT
		.word OtherStub				; $FFEA NMI
		.word 0						; $FFEC
		.word IrqStub				; $FFEE IRQ

		.section rodata.EmulationVectors, at 0xFFF4, keep
		.word OtherStub				; $FFF4 COP
		.word 0						; $FFF6
		.word OtherStub				; $FFF8 ABORT
		.word OtherStub				; $FFFA NMI
		.word ResetStub				; $FFFC RESET
		.word OtherStub				; $FFFE IRQ and BRK

		.section text.Stubs, at 0xFF00, keep
ResetStub:
		jml Start
IrqStub:
		jml BoardIrq
OtherStub:
		rti


		.section text.BoardStart, keep
Start:
		.width (A, X), 8
		sei
		cld
		clc
		xce
		rep (m, x)
		.width (A, X), 16

		; The copy, COPY_BYTES from the same place in each bank at a time.  There is no stack yet, so S is the place and
		; D is the beam's.
		lda 0
		tcs
		tcd
StartCopy:
		tsc
		tax
		tay
		lda COPY_BYTES - 1
		mvn 0x00, 0x10
		tsc
		tax
		tay
		lda COPY_BYTES - 1
		mvn 0x01, 0x11
		tsc
		tax
		tay
		lda COPY_BYTES - 1
		mvn 0x02, 0x12
		tsc
		tax
		tay
		lda COPY_BYTES - 1
		mvn 0x03, 0x13
		tsc
		tax
		tay
		lda COPY_BYTES - 1
		mvn 0x04, 0x14
		tsc
		tax
		tay
		lda COPY_BYTES - 1
		mvn 0x05, 0x15
		tsc
		tax
		tay
		lda COPY_BYTES - 1
		mvn 0x06, 0x16
		tsc
		tax
		tay
		lda COPY_BYTES - 1
		mvn 0x07, 0x17

		lda [VIDEO_STATUS - 1]:24	; The status is the high byte: negative if the timer has ticked.
		bpl StartNoTick
		sta [VIDEO_STATUS]:24
		tdc
		clc
		adc TICK_UNITS
		cmp FRAME_UNITS
		bcc StartSameFrame
		sbc FRAME_UNITS
StartSameFrame:
		tcd
StartNoTick:
		tsc
		clc
		adc COPY_BYTES
		tcs
		bne StartCopy

		; The swap, and the fast clock now that nothing is read from the ROM.
		sep m
		lda 0x40
		sta [IO_SWAP]:24
		lda 0x80
		sta [VIDEO_CLOCK]:24
		rep m
		tdc
		sta [BoardBeam]:24
		lda STACK_TOP
		tcs
		lda 0
		tcd
		phk
		plb
		cli

		; bss (globals with no initialiser) isn't in the ROM, nor is the thread_local data that follows it.
		lda __bss_start & 0xFFFF
		sta [D + 0]
		lda __bss_start >> 16
		sta [D + 2]
StartClear:
		lda [D + 0]
		cmp __tdata_end & 0xFFFF
		bne StartClearByte
		lda [D + 2]
		cmp __tdata_end >> 16
		beq StartMain
StartClearByte:
		sep m
		lda 0
		sta [[D + 0]:24]
		rep m
		inc [D + 0]
		bne StartClear
		inc [D + 2]
		bra StartClear

StartMain:
		jsl _main

		; C's _Exit(int), and where main returns to: there is nowhere to go.
		.global __Exit
__Exit:
		wai
		bra __Exit


; The timer's tick: where the beam has got to.  The first tick of each blank counts the frame and shows the page that is
; waiting to be (BoardFlip), so a page is never changed while the picture is being read from it.  Only A is used.
BoardIrq:
		rep m
		.width A, 16
		pha
		sta [VIDEO_STATUS]:24
		lda [BoardBeam]:24
		clc
		adc TICK_UNITS
		cmp FRAME_UNITS
		bcc IrqSameFrame
		sbc FRAME_UNITS
IrqSameFrame:
		sta [BoardBeam]:24
		cmp BLANK_UNITS
		bcc IrqDone
		cmp BLANK_UNITS + TICK_UNITS
		bcs IrqDone
		lda [_guiBoardFrames]:24
		inc A
		sta [_guiBoardFrames]:24
		lda [_giBoardFlip]:24
		bmi IrqDone
		sep m
		sta [VIDEO_PAGE]:24
		rep m
		lda 0xFFFF
		sta [_giBoardFlip]:24
IrqDone:
		pla
		rti


; extern "C" void BoardWait(void): sleeps until the next tick.
		.section text.BoardWait
		.global _BoardWait
_BoardWait:
		wai
		rtl


; Not bss, which is cleared after the interrupts start.
		.section data.Board
BoardBeam:							; In units of 500 clocks from the top of the frame.
		.word 0
		.global _guiBoardFrames
_guiBoardFrames:
		.word 0
		.global _giBoardFlip
_giBoardFlip:						; The page to show at the next blank, -1 for none.
		.word 0xFFFF


; The running thread's distance from the linked thread_local data, which the compiler adds to a thread_local's address:
; there is one thread, so it is always 0.
		.section rodata.ThreadDelta, keep
		.align 4
		.global __ThreadDelta
__ThreadDelta:
		.long 0
