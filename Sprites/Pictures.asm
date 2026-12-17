; The pictures (Images/MakePictures.py), and drawing with them.  Each is in a bank of its own, so an offset in the stage's
; is the same pixel's in a page of the screen.
;
; C functions with the W65C816 compiler's register arguments: 16 bit values in A, X and Y.  The plain labels are the
; stack entries.  m and x are 16 bit on entry and on return; D and DBR are kept.


VIDEO_BANK	= 0x20					; Page 0's bank.


		.section rodata.Pictures
		.align $10000
		.global _gauiSpritesStage
_gauiSpritesStage:
		.inchex "Images/Pictures.hex", 0, 0x10000
		.global _gsSpritesPictures
_gsSpritesPictures:
		.inchex "Images/Pictures.hex", 0x10000


; extern "C" void SpritesDraw(uint16 uiRuns, uint16 uiTo, uint16 uiPage): the picture whose runs are at uiRuns, with its
; top left at uiTo in the page.  A run takes 31 clocks and 7 a pixel.
		.section text.SpritesDraw
		.global _SpritesDraw
_SpritesDraw:
		.width (A, X), 16
		lda [S + 8]
		tay
		lda [S + 6]
		tax
		lda [S + 4]

		.global _SpritesDraw.axy
_SpritesDraw.axy:
		.width (A, X), 16
		phb
		pha
		tya
		clc
		adc VIDEO_BANK
		sep m
		sta [DrawMove + 1]:24			; The bank mvn writes to is in the instruction, and the code is in RAM.
		rep m
		txy								; Y: where in the page.
		plx								; X: the runs.
DrawRun:
		tya
		clc
		adc [_gsSpritesPictures + X]:24
		tay
		lda [_gsSpritesPictures + 2 + X]:24
		bmi DrawDone
		inx
		inx
		inx
		inx
DrawMove:
		mvn _gsSpritesPictures >> 16, VIDEO_BANK
		bra DrawRun
DrawDone:
		plb
		rtl


; extern "C" void SpritesRestore(uint16 uiSpans, uint16 uiTo, uint16 uiPage): the stage where the picture whose spans are
; at uiSpans was drawn.
		.section text.SpritesRestore
		.global _SpritesRestore
_SpritesRestore:
		.width (A, X), 16
		lda [S + 8]
		tay
		lda [S + 6]
		tax
		lda [S + 4]

		.global _SpritesRestore.axy
_SpritesRestore.axy:
		.width (A, X), 16
		phb
		phd
		pha								; D + 1: the next span.
		tya
		clc
		adc VIDEO_BANK
		sep m
		sta [RestoreMove + 1]:24
		rep m
		txy
		tsc
		tcd
RestoreSpan:
		ldx [D + 1]
		tya
		clc
		adc [_gsSpritesPictures + X]:24
		tay
		lda [_gsSpritesPictures + 2 + X]:24
		bmi RestoreDone
		inx
		inx
		inx
		inx
		stx [D + 1]
		tyx
RestoreMove:
		mvn _gauiSpritesStage >> 16, VIDEO_BANK
		bra RestoreSpan
RestoreDone:
		pla
		pld
		plb
		rtl
