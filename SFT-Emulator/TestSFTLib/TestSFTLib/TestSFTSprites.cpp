#include <stdlib.h>
#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/IntelHex.h"
#include "SFTLib/SFT.h"
#include "TestLib/Assert.h"


//Input/Sprites.hex is SFT65/Sprites' Release build (its Output folder's Sprites.hex): copy it here when that changes.
#define TEST_SFT_SPRITES_ROM		"Input/Sprites.hex"
#define TEST_SFT_SPRITES_PICTURES	"../../../Sprites/Images/Pictures.hex"
#define TEST_SFT_PIXELS				(SFT_VIDEO_WIDTH * SFT_VIDEO_HEIGHT)

#define TEST_SFT_MAKI_WIDTH			42
#define TEST_SFT_MAKI_HEIGHT		91
#define TEST_SFT_MAKI_Y				103
#define TEST_SFT_MAKI_LAST_X		(SFT_VIDEO_WIDTH - TEST_SFT_MAKI_WIDTH)
#define TEST_SFT_MAKI_START_X		139
#define TEST_SFT_MAKI_STEP			2
#define TEST_SFT_MAKI_FRAMES		7			//Standing, then her walk.
#define TEST_SFT_WALK_FRAMES		5			//Screen frames each of the walk's is shown for.
#define TEST_SFT_FLOWER_X			277
#define TEST_SFT_FLOWER_Y			153
#define TEST_SFT_TEXT_HEIGHT		16			//The stage's rows with the line of text in them.

#define TEST_SFT_START_CYCLES		8000000		//More than the start up and drawing the stage take.
#define TEST_SFT_FLIP_CYCLES		50			//Between looks at the page shown.
#define TEST_SFT_BLANK_START		((SFT_VIDEO_FIRST_LINE + SFT_VIDEO_HEIGHT * 2) * SFT_VIDEO_LINE_CYCLES)
#define TEST_SFT_BLANK_END			(SFT_VIDEO_FIRST_LINE * SFT_VIDEO_LINE_CYCLES)

int TestSFTCountDifferent(CSFTVideo* pcVideo, const uint8* puiExpected);
void TestSFTWritePicture(const char* szFilename, CSFTVideo* pcVideo);


//The program running, and what it should have drawn: the test's own idea of Maki's walk, a step for each page shown.
struct STestSFTSprites
{
	CSFT	cSFT;
	uint64	uiReset;			//The cycle of the board's reset, when a frame of the picture starts.
	uint64	uiFlip;				//The cycle of the last page shown.
	uint8*	puiStage;			//Pictures.hex's banks.
	uint8*	puiSprites;
	uint8*	puiGraphics;		//Graphics.sft.
	uint8*	puiExpected;
	uint16	uiButtons;
	int		iX;
	int		iStep;				//0 when she stands.
	bool	bWalking;
	bool	bLeft;
};


static uint16 TestSFTSpritesRead16(const uint8* pui) { return (uint16)(pui[0] | (pui[1] << 8)); }


//////////////////////////////////////////////////////////////////////////
//
// A step of Maki's walk with uiButtons held, as Sprites.cpp says.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTSpritesStep(STestSFTSprites* ps, uint16 uiButtons)
{
	bool	bMoved;

	uiButtons &= SNES_LEFT | SNES_RIGHT;
	bMoved = false;
	if (uiButtons == SNES_LEFT)
	{
		ps->bLeft = true;
		bMoved = ps->iX > 0;
		ps->iX = (ps->iX > TEST_SFT_MAKI_STEP) ? ps->iX - TEST_SFT_MAKI_STEP : 0;
	}
	else if (uiButtons == SNES_RIGHT)
	{
		ps->bLeft = false;
		bMoved = ps->iX < TEST_SFT_MAKI_LAST_X;
		ps->iX = (ps->iX + TEST_SFT_MAKI_STEP < TEST_SFT_MAKI_LAST_X) ? ps->iX + TEST_SFT_MAKI_STEP : TEST_SFT_MAKI_LAST_X;
	}
	ps->iStep = bMoved ? (ps->iStep + 1) % ((TEST_SFT_MAKI_FRAMES - 1) * TEST_SFT_WALK_FRAMES) : 0;
	ps->bWalking = bMoved;
}


//////////////////////////////////////////////////////////////////////////
//
// Graphics.sft's picture of Maki (0 standing, 1 to 6 walking) over
// puiPicture, where she is in it, the other way round if she faces left.
// The walking ones are cut to their pixels: aaiCut is what was cut off.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTSpritesDrawMaki(STestSFTSprites* ps, int iFrame)
{
	static const int	aaiCut[TEST_SFT_MAKI_FRAMES][2] = { { 0, 0 }, { 2, 1 }, { 6, 1 }, { 0, 2 }, { 2, 1 }, { 7, 1 }, { 0, 2 } };
	const uint8*		puiImage;
	int					i;
	int					x;
	int					y;
	int					iSkip;
	int					iRun;
	int					iAt;

	puiImage = &ps->puiGraphics[4];
	for (i = 0; i < iFrame + 1; i++)
	{
		puiImage += TestSFTSpritesRead16(puiImage);
	}
	puiImage += 2 + 6;
	x = 0;
	y = aaiCut[iFrame][1];
	for (;;)
	{
		iSkip = TestSFTSpritesRead16(puiImage);
		iRun = TestSFTSpritesRead16(&puiImage[2]);
		puiImage += 4;
		if ((iSkip == 0) || (iRun == 0))
		{
			break;
		}
		if (iSkip & 0x8000)
		{
			x = 0;
			y++;
		}
		x += iSkip & 0x7FFF;
		for (i = 0; i < iRun; i++, x++, puiImage++)
		{
			iAt = aaiCut[iFrame][0] + x;
			iAt = ps->iX + (ps->bLeft ? TEST_SFT_MAKI_WIDTH - 1 - iAt : iAt);
			ps->puiExpected[(TEST_SFT_MAKI_Y + y) * SFT_VIDEO_WIDTH + iAt] = *puiImage;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The whole picture: the stage, Maki, and the stage's flower over her.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTSpritesExpect(STestSFTSprites* ps)
{
	const uint8*	puiRun;
	int				iAt;
	int				iCount;

	memcpy(ps->puiExpected, ps->puiStage, TEST_SFT_PIXELS);
	TestSFTSpritesDrawMaki(ps, ps->bWalking ? 1 + ps->iStep / TEST_SFT_WALK_FRAMES : 0);

	puiRun = &ps->puiSprites[TestSFTSpritesRead16(ps->puiSprites)];
	iAt = TEST_SFT_FLOWER_Y * SFT_VIDEO_WIDTH + TEST_SFT_FLOWER_X;
	while (TestSFTSpritesRead16(&puiRun[2]) != 0x8000)
	{
		iAt += TestSFTSpritesRead16(puiRun);
		iCount = TestSFTSpritesRead16(&puiRun[2]) + 1;
		memcpy(&ps->puiExpected[iAt], &ps->puiStage[iAt], iCount);
		iAt += iCount;
		puiRun += 4 + iCount;
	}
}


static bool TestSFTSpritesIsExpected(STestSFTSprites* ps, uint8 uiPage)
{
	TestSFTSpritesExpect(ps);
	return memcmp(ps->puiExpected, &ps->cSFT.GetVideo()->GetMemory()[uiPage * SFT_VIDEO_PAGE_SIZE], TEST_SFT_PIXELS) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// iFrames more frames with uiButtons held: each shows the other page, a
// frame after the last, while no row of the picture is being read, and is
// the next step of the walk in every pixel.  The pad takes a moment to be
// read, so the first frame or two may be as the buttons were.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTSpritesWalk(STestSFTSprites* ps, uint16 uiButtons, int iFrames)
{
	CSFTVideo*	pcVideo;
	uint64		uiCycle;
	uint64		uiBeam;
	uint8		uiPage;
	int			i;
	int			iLate;
	int			iX;
	int			iStep;
	bool		bLeft;
	bool		bWalking;

	pcVideo = ps->cSFT.GetVideo();
	ps->cSFT.GetPads()->SetButtons(0, uiButtons);
	iLate = 0;
	for (i = 0; i < iFrames; i++)
	{
		uiPage = pcVideo->GetPage();
		do
		{
			ps->cSFT.Run(TEST_SFT_FLIP_CYCLES);
			uiCycle = ps->cSFT.NumCycles();
		}
		while ((pcVideo->GetPage() == uiPage) && (uiCycle - ps->uiFlip < 2 * SFT_VIDEO_FRAME_CYCLES));
		AssertInt(uiPage ^ 1, pcVideo->GetPage());
		uiPage = pcVideo->GetPage();

		uiBeam = (uiCycle - ps->uiReset) % SFT_VIDEO_FRAME_CYCLES;
		AssertTrue((uiBeam >= TEST_SFT_BLANK_START) || (uiBeam < TEST_SFT_BLANK_END));
		AssertTrue(uiCycle - ps->uiFlip < SFT_VIDEO_FRAME_CYCLES + SFT_VIDEO_TIMER_CYCLES);
		ps->uiFlip = uiCycle;

		iX = ps->iX;
		iStep = ps->iStep;
		bLeft = ps->bLeft;
		bWalking = ps->bWalking;
		TestSFTSpritesStep(ps, ps->uiButtons);
		if (!TestSFTSpritesIsExpected(ps, uiPage) && (ps->uiButtons != uiButtons))
		{
			ps->iX = iX;
			ps->iStep = iStep;
			ps->bLeft = bLeft;
			ps->bWalking = bWalking;
			ps->uiButtons = uiButtons;
			iLate = i;
			TestSFTSpritesStep(ps, ps->uiButtons);
		}
		AssertTrue(TestSFTSpritesIsExpected(ps, uiPage));
	}
	AssertTrue(iLate <= 2);
	ps->uiButtons = uiButtons;

	//What the screen shows is the page, once its last row has been read.
	uiBeam = (ps->cSFT.NumCycles() - ps->uiReset) % SFT_VIDEO_FRAME_CYCLES;
	ps->cSFT.Run((TEST_SFT_BLANK_START + SFT_VIDEO_FRAME_CYCLES - uiBeam) % SFT_VIDEO_FRAME_CYCLES);
	AssertInt(0, TestSFTCountDifferent(pcVideo, ps->puiExpected));
}


//////////////////////////////////////////////////////////////////////////
//
// A bank of Pictures.hex.
//
//////////////////////////////////////////////////////////////////////////
static uint8* TestSFTSpritesBank(CIntelHex* pcHex, uint32 uiBank)
{
	uint8*	puiBank;

	puiBank = (uint8*)malloc(0x10000);
	pcHex->Fill(uiBank << 16, 0x10000, 0xFF, puiBank);
	return puiBank;
}


//////////////////////////////////////////////////////////////////////////
//
// The stage is Graphics.sft's but for the line of text, which is white
// with a black edge.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTSpritesStage(STestSFTSprites* ps)
{
	const uint8*	puiGraphics;
	int				iWhite;
	int				iOther;
	int				i;

	puiGraphics = &ps->puiGraphics[4 + 2 + 6];
	iWhite = 0;
	iOther = 0;
	for (i = 0; i < TEST_SFT_TEXT_HEIGHT * SFT_VIDEO_WIDTH; i++)
	{
		if (ps->puiStage[i] != puiGraphics[i])
		{
			iWhite += (ps->puiStage[i] == 0xFF) ? 1 : 0;
			iOther += ((ps->puiStage[i] != 0xFF) && (ps->puiStage[i] != 0x00)) ? 1 : 0;
		}
	}
	AssertTrue(iWhite > 300);
	AssertInt(0, iOther);
	AssertMemory(&puiGraphics[i], &ps->puiStage[i], TEST_SFT_PIXELS - i);
}


//////////////////////////////////////////////////////////////////////////
//
// SFT65/Sprites' program: Maki stands, walks to the right edge behind the
// flower, all the way to the left one and back, with every frame drawn in
// time and shown between two of the picture's.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTSpritesMaki(void)
{
	STestSFTSprites	s;
	CIntelHex		cHex;
	CFileUtil		cFileUtil;
	CChars			szError;
	size			uiSize;
	uint8			uiPage;

	cHex.Init();
	AssertTrue(cHex.Read(TEST_SFT_SPRITES_PICTURES));
	s.puiStage = TestSFTSpritesBank(&cHex, 0);
	s.puiSprites = TestSFTSpritesBank(&cHex, 1);
	cHex.Kill();
	s.puiGraphics = (uint8*)cFileUtil.ReadAll("Input/Graphics.sft", &uiSize);
	AssertNotNull(s.puiGraphics);
	s.puiExpected = (uint8*)malloc(TEST_SFT_PIXELS);
	TestSFTSpritesStage(&s);

	szError.Init();
	s.cSFT.Init();
	AssertTrue(s.cSFT.LoadROM(TEST_SFT_SPRITES_ROM, &szError));
	s.uiReset = s.cSFT.NumCycles();
	s.cSFT.Reset();
	s.uiButtons = 0;
	s.iX = TEST_SFT_MAKI_START_X;
	s.iStep = 0;
	s.bWalking = false;
	s.bLeft = false;
	s.cSFT.Run(TEST_SFT_START_CYCLES);
	AssertTrue(s.cSFT.GetVideo()->IsFast());

	//In step with its frames, then standing.
	uiPage = s.cSFT.GetVideo()->GetPage();
	while (s.cSFT.GetVideo()->GetPage() == uiPage)
	{
		s.cSFT.Run(TEST_SFT_FLIP_CYCLES);
		AssertTrue(s.cSFT.NumCycles() < 2 * TEST_SFT_START_CYCLES);
	}
	s.uiFlip = s.cSFT.NumCycles();
	TestSFTSpritesWalk(&s, 0, 4);
	TestSFTWritePicture("Output/SpritesStanding.ppm", s.cSFT.GetVideo());

	//Half way across the flower, behind it.
	TestSFTSpritesWalk(&s, SNES_RIGHT, 60);
	AssertTrue(s.iX + TEST_SFT_MAKI_WIDTH > TEST_SFT_FLOWER_X);
	TestSFTWritePicture("Output/SpritesFlower.ppm", s.cSFT.GetVideo());
	TestSFTSpritesWalk(&s, SNES_RIGHT, 20);
	AssertInt(TEST_SFT_MAKI_LAST_X, s.iX);
	AssertFalse(s.bWalking);

	//Both at once is neither, and she goes on facing the way she was.
	TestSFTSpritesWalk(&s, SNES_LEFT, 20);
	TestSFTSpritesWalk(&s, SNES_LEFT | SNES_RIGHT, 5);
	AssertTrue(s.bLeft);
	AssertFalse(s.bWalking);
	TestSFTWritePicture("Output/SpritesLeft.ppm", s.cSFT.GetVideo());
	TestSFTSpritesWalk(&s, SNES_LEFT | SNES_B, 140);
	AssertInt(0, s.iX);
	AssertFalse(s.bWalking);
	TestSFTSpritesWalk(&s, SNES_RIGHT, 20);

	s.cSFT.Kill();
	szError.Kill();
	free(s.puiExpected);
	free(s.puiGraphics);
	free(s.puiSprites);
	free(s.puiStage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSFTSprites(void)
{
	BeginTests();

	TestSFTSpritesMaki();

	TestStatistics();
}
