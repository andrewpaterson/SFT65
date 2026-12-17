#ifndef __SFT_BOARD_H__
#define __SFT_BOARD_H__
#include "BaseLib/PrimitiveTypes.h"


//What a program for the SFT board needs of it (Hardware/Programming.md): the registers it uses, the page shown and the
//first SNES pad.  SFTBoardStart.asm starts the program and keeps its time.
//
//The picture is read from one of eight pages of video RAM, a byte a pixel: red bits 0 to 2, green 3 to 5 and blue 6 and 7.
//A program draws in a page that isn't shown, asks for it to be shown (BoardFlip) and waits until it is (BoardWaitFlip).
//The page changes in the blank between two frames, so a page half drawn is never seen.  There are BOARD_FRAMES_PER_SECOND.


#define BOARD_SCREEN_WIDTH			320
#define BOARD_SCREEN_HEIGHT			200
#define BOARD_SCREEN_SIZE			64000
#define BOARD_PAGE(uiPage)			((uint8*)(0x200000 + ((uint32)(uiPage) << 16)))
#define BOARD_PAGES					8

#define BOARD_IO_PAD_LOW			(*(volatile uint8*)0x380003)
#define BOARD_IO_PAD_HIGH			(*(volatile uint8*)0x380004)
#define BOARD_IO_CONTROL			(*(volatile uint8*)0x380005)
#define BOARD_IO_CONTROL_PAD_1		0x20

//The pad's buttons, a pressed one 1.
#define BOARD_PAD_B					0x8000
#define BOARD_PAD_Y					0x4000
#define BOARD_PAD_SELECT			0x2000
#define BOARD_PAD_START				0x1000
#define BOARD_PAD_UP				0x0800
#define BOARD_PAD_DOWN				0x0400
#define BOARD_PAD_LEFT				0x0200
#define BOARD_PAD_RIGHT				0x0100
#define BOARD_PAD_A					0x0080
#define BOARD_PAD_X					0x0040
#define BOARD_PAD_L					0x0020
#define BOARD_PAD_R					0x0010
#define BOARD_PAD_BUTTONS			0xFFF0


extern "C"
{
	extern volatile uint16	guiBoardFrames;		//The frames shown since the program started.
	extern volatile int16	giBoardFlip;		//The page waiting to be shown, -1 when there is none.

	void	BoardWait(void);
}


void	BoardFlip(uint16 uiPage);
void	BoardWaitFlip(void);
void	BoardChoosePad1(void);
uint16	BoardPad(void);


#endif // __SFT_BOARD_H__
