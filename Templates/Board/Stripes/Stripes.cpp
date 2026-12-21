//stripes.rom, SFT65's Board template (Templates/README.md): a ROM for the SFT board that fills the screen with coloured
//bars, moved up and down by the first SNES pad.  It draws each frame in the page that isn't shown, then shows it.
#include <string.h>
#include "SFTBoardLib/SFTBoard.h"


#define STRIPES_ROWS	8		//The rows of each bar.
#define STRIPES_STEP	37		//How far a bar's colour is from the one above it.


//////////////////////////////////////////////////////////////////////////
//
// Draws the bars in uiPage, moved uiShift rows up.
//
//////////////////////////////////////////////////////////////////////////
static void DrawStripes(uint16 uiPage, uint16 uiShift)
{
	uint8*	puiRow;
	uint16	y;

	puiRow = BOARD_PAGE(uiPage);
	for (y = 0; y < BOARD_SCREEN_HEIGHT; y++)
	{
		memset(puiRow, (uint8)(((y + uiShift) / STRIPES_ROWS) * STRIPES_STEP), BOARD_SCREEN_WIDTH);
		puiRow += BOARD_SCREEN_WIDTH;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int main(void)
{
	uint16	uiPage;
	uint16	uiShift;
	uint16	uiPad;

	BoardChoosePad1();
	uiPage = 1;
	uiShift = 0;
	for (;;)
	{
		uiPad = BoardPad();
		if (uiPad & BOARD_PAD_UP)
		{
			uiShift++;
		}
		else if (uiPad & BOARD_PAD_DOWN)
		{
			uiShift--;
		}
		DrawStripes(uiPage, uiShift);
		BoardFlip(uiPage);
		BoardWaitFlip();
		uiPage ^= 1;
	}
}
