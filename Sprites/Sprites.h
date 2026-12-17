#ifndef __SPRITES_H__
#define __SPRITES_H__
#include "BaseLib/PrimitiveTypes.h"


#define SPRITES_MAKI_WIDTH		42
#define SPRITES_MAKI_HEIGHT		91
#define SPRITES_MAKI_WALK		6							//Her walk's frames.
#define SPRITES_MAKI_FACING		(1 + SPRITES_MAKI_WALK)		//Frames facing each way: standing, then walking.
#define SPRITES_MAKI_FRAMES		(2 * SPRITES_MAKI_FACING)	//Those facing right, then the same facing left.


//One of Maki's frames, as offsets from the start of SSpritesPictures.
struct SSpritesFrame
{
	uint16	uiRuns;		//Her pixels, for SpritesDraw.
	uint16	uiSpans;	//Each row from her first pixel to her last, for SpritesRestore.
};


//What the sprites' bank starts with (Images/MakePictures.py).
struct SSpritesPictures
{
	uint16			uiFlower;	//The flower's runs.
	SSpritesFrame	asMaki[SPRITES_MAKI_FRAMES];
};


//Pictures.asm's.
extern "C"
{
	extern const uint8				gauiSpritesStage[];
	extern const SSpritesPictures	gsSpritesPictures;

	void	SpritesDraw(uint16 uiRuns, uint16 uiTo, uint16 uiPage);
	void	SpritesRestore(uint16 uiSpans, uint16 uiTo, uint16 uiPage);
}


#endif // __SPRITES_H__
