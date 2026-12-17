#include <string.h>
#include "SFTBoardLib/SFTBoard.h"
#include "Sprites.h"


//Maki walking on a stage, as the HCP65's SPRITES.EXE has her (HCP65/Sprites), on the SFT board: a ROM of its own.  The
//board has no blitter, so the processor draws everything.
//
//The first SNES pad walks her left and right, a frame of her walk every SPRITES_WALK_FRAMES of the screen's; she stands
//still facing the way she went when neither is pressed, and at the stage's edges.  The flower at the stage's bottom right is
//in front of her: it is drawn again over her whenever she is across it.
//
//Two pages are shown in turn.  In the one that isn't, only the stage she covers in it is drawn again (of each of her
//rows, from her first pixel to her last), then she is, and it is shown from the next blank.  That is well under a frame's
//time, so she moves on every frame.
#define SPRITES_MAKI_Y			103		//Her top, so that she stands on the stage's ground.
#define SPRITES_MAKI_LAST_X		(BOARD_SCREEN_WIDTH - SPRITES_MAKI_WIDTH)
#define SPRITES_MAKI_START_X	(SPRITES_MAKI_LAST_X / 2)
#define SPRITES_MAKI_STEP		2		//Pixels a frame as she walks.
#define SPRITES_WALK_FRAMES		5		//Screen frames each of her walk's is shown for.
#define SPRITES_FLOWER_X		277		//Where the flower is on the stage,
#define SPRITES_FLOWER_Y		153
#define SPRITES_FLOWER_WIDTH	40		//and how wide.
#define SPRITES_PAGES			2		//Pages 0 and 1.
#define SPRITES_NOT_DRAWN		0xFFFF	//SSpritesDrawn's uiX when she isn't in the page yet.

#define SPRITES_TO(x, y)		((uint16)((uint16)(y) * BOARD_SCREEN_WIDTH + (uint16)(x)))


//Where Maki was drawn in a page, and which of her frames.
struct SSpritesDrawn
{
	uint16	uiX;
	uint16	uiFrame;
};


SSpritesDrawn	gasSpritesDrawn[SPRITES_PAGES];


//////////////////////////////////////////////////////////////////////////
//
// Maki's frame uiFrame at x, into uiPage, over the stage where she was
// drawn in it last, and behind the flower.
//
//////////////////////////////////////////////////////////////////////////
static void SpritesDrawMaki(uint16 uiPage, uint16 uiFrame, uint16 uiX)
{
	SSpritesDrawn*	psDrawn;

	psDrawn = &gasSpritesDrawn[uiPage];
	if (psDrawn->uiX != SPRITES_NOT_DRAWN)
	{
		SpritesRestore(gsSpritesPictures.asMaki[psDrawn->uiFrame].uiSpans, SPRITES_TO(psDrawn->uiX, SPRITES_MAKI_Y), uiPage);
	}
	SpritesDraw(gsSpritesPictures.asMaki[uiFrame].uiRuns, SPRITES_TO(uiX, SPRITES_MAKI_Y), uiPage);
	psDrawn->uiX = uiX;
	psDrawn->uiFrame = uiFrame;
	if (uiX + SPRITES_MAKI_WIDTH > SPRITES_FLOWER_X)
	{
		SpritesDraw(gsSpritesPictures.uiFlower, SPRITES_TO(SPRITES_FLOWER_X, SPRITES_FLOWER_Y), uiPage);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int main(void)
{
	uint16	uiPage;
	uint16	uiPad;
	uint16	uiStep;
	uint16	uiFrame;
	uint16	uiX;
	bool	bLeft;
	bool	bWalking;

	BoardChoosePad1();
	for (uiPage = 0; uiPage < SPRITES_PAGES; uiPage++)
	{
		memcpy(BOARD_PAGE(uiPage), gauiSpritesStage, BOARD_SCREEN_SIZE);
		gasSpritesDrawn[uiPage].uiX = SPRITES_NOT_DRAWN;
	}

	uiX = SPRITES_MAKI_START_X;
	uiStep = 0;
	uiPage = 1;
	bLeft = false;
	for (;;)
	{
		uiPad = (uint16)(BoardPad() & (BOARD_PAD_LEFT | BOARD_PAD_RIGHT));
		bWalking = false;
		if (uiPad == BOARD_PAD_LEFT)
		{
			bLeft = true;
			bWalking = uiX > 0;
			if (bWalking)
			{
				uiX = (uint16)((uiX > SPRITES_MAKI_STEP) ? uiX - SPRITES_MAKI_STEP : 0);
			}
		}
		else if (uiPad == BOARD_PAD_RIGHT)
		{
			bLeft = false;
			bWalking = uiX < SPRITES_MAKI_LAST_X;
			if (bWalking)
			{
				uiX = (uint16)((uiX < SPRITES_MAKI_LAST_X - SPRITES_MAKI_STEP) ? uiX + SPRITES_MAKI_STEP : SPRITES_MAKI_LAST_X);
			}
		}

		uiFrame = 0;
		if (bWalking)
		{
			uiStep++;
			if (uiStep == SPRITES_MAKI_WALK * SPRITES_WALK_FRAMES)
			{
				uiStep = 0;
			}
			uiFrame = (uint16)(1 + uiStep / SPRITES_WALK_FRAMES);
		}
		else
		{
			uiStep = 0;
		}
		if (bLeft)
		{
			uiFrame = (uint16)(uiFrame + SPRITES_MAKI_FACING);
		}

		SpritesDrawMaki(uiPage, uiFrame, uiX);
		BoardFlip(uiPage);
		BoardWaitFlip();
		uiPage ^= 1;
	}
}
