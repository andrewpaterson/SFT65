#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "SFTLib/SFT.h"
#include "TestLib/Assert.h"


#define TEST_SFT_PIXELS			(SFT_VIDEO_WIDTH * SFT_VIDEO_HEIGHT)
#define TEST_SFT_MAKI_CYCLES	60000000	//By when Maki is drawn and the program loops for ever.
#define TEST_SFT_CIRCLES_CYCLES	400000000	//By when the circles move over the background.
#define TEST_SFT_CIRCLES		7
#define TEST_SFT_CIRCLE_PIXELS	169			//The most pixels of a circle: its radius is at most 6.

#define TEST_SFT_OPAQUE			0xE457		//A sprite's type in Graphics.sft.
#define TEST_SFT_TRANSPARENT	0xE4F9


//////////////////////////////////////////////////////////////////////////
//
// The registers, the picture's timing and the timer, in the processor's
// cycles.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTVideoRegisters(void)
{
	CSFTVideo	cVideo;
	uint32		auiFrame[4];
	uint32		uiWidth;
	uint32		uiHeight;

	cVideo.Init();
	cVideo.Reset(1000);

	//The page register keeps every bit; the clock's can't be read but shows in the status.
	cVideo.Write(SFT_VIDEO_PAGE, 0xA5);
	AssertIntHex(0xA5, cVideo.Read(SFT_VIDEO_PAGE));
	AssertIntHex(0x7E, cVideo.Read(SFT_VIDEO_STATUS));
	AssertFalse(cVideo.IsFast());
	cVideo.Write(SFT_VIDEO_CLOCK, 0x7F);
	AssertFalse(cVideo.IsFast());
	cVideo.Write(SFT_VIDEO_CLOCK, 0x80);
	AssertTrue(cVideo.IsFast());
	AssertIntHex(0x7F, cVideo.Read(SFT_VIDEO_STATUS));
	AssertIntHex(SFT_OPEN_BUS, cVideo.Read(SFT_VIDEO_CLOCK));

	//The timer, every 12,500 cycles from the reset, its interrupt kept until it's cleared.
	cVideo.CatchUp(1000 + 12499);
	AssertFalse(cVideo.IsInterrupting());
	cVideo.CatchUp(1000 + 12500);
	AssertTrue(cVideo.IsInterrupting());
	AssertIntHex(0xFF, cVideo.Read(SFT_VIDEO_STATUS));
	cVideo.Write(SFT_VIDEO_STATUS, 0);
	AssertFalse(cVideo.IsInterrupting());
	cVideo.CatchUp(1000 + 24999);
	AssertFalse(cVideo.IsInterrupting());
	cVideo.CatchUp(1000 + 25000);
	AssertTrue(cVideo.IsInterrupting());

	//A frame is whole when its last row has been read, and the next 525 lines of 400 cycles later.
	AssertFalse(cVideo.GetFrame(auiFrame, 4, 1, &uiWidth, &uiHeight));
	AssertInt(0, uiWidth);
	cVideo.CatchUp(1000 + 438 * 400 + 319);
	AssertLong(0, cVideo.NumFrames());
	cVideo.CatchUp(1000 + 438 * 400 + 320);
	AssertLong(1, cVideo.NumFrames());
	cVideo.CatchUp(1000 + 438 * 400 + 320 + 209999);
	AssertLong(1, cVideo.NumFrames());
	cVideo.CatchUp(1000 + 438 * 400 + 320 + 210000);
	AssertLong(2, cVideo.NumFrames());
	AssertTrue(cVideo.GetFrame(auiFrame, 4, 1, &uiWidth, &uiHeight));
	AssertInt(320, uiWidth);
	AssertInt(200, uiHeight);

	//A reset clears them and starts again.
	cVideo.Reset(500000);
	AssertIntHex(0, cVideo.Read(SFT_VIDEO_PAGE));
	AssertIntHex(0x7E, cVideo.Read(SFT_VIDEO_STATUS));
	AssertLong(500000 + 12500, cVideo.NextEvent());

	cVideo.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The colours, and the rows below where the page is changed part way down
// a frame coming from the new page.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTVideoPicture(void)
{
	CSFTVideo	cVideo;
	uint32*		puiFrame;
	uint32		uiWidth;
	uint32		uiHeight;

	AssertIntHex(0xFF000000, CSFTVideo::GetColour(0x00));
	AssertIntHex(0xFFFFFFFF, CSFTVideo::GetColour(0xFF));
	AssertIntHex(0xFF240000, CSFTVideo::GetColour(0x01));
	AssertIntHex(0xFF470000, CSFTVideo::GetColour(0x02));
	AssertIntHex(0xFF940000, CSFTVideo::GetColour(0x04));
	AssertIntHex(0xFF009400, CSFTVideo::GetColour(0x20));
	AssertIntHex(0xFF000056, CSFTVideo::GetColour(0x40));
	AssertIntHex(0xFF0000A9, CSFTVideo::GetColour(0x80));

	cVideo.Init();
	memset(&cVideo.GetMemory()[0x00000], 0x07, SFT_VIDEO_PAGE_SIZE);
	memset(&cVideo.GetMemory()[0x50000], 0x38, SFT_VIDEO_PAGE_SIZE);
	cVideo.GetMemory()[0x50000 + 199 * 320 + 319] = 0xC0;

	//After row 99 (lines 238 and 239) has been read; bits 3 to 7 of the page change nothing.
	cVideo.CatchUp(240 * 400);
	cVideo.Write(SFT_VIDEO_PAGE, 0xFD);
	cVideo.CatchUp(440 * 400);
	puiFrame = (uint32*)malloc(TEST_SFT_PIXELS * sizeof(uint32));
	AssertTrue(cVideo.GetFrame(puiFrame, SFT_VIDEO_WIDTH, SFT_VIDEO_HEIGHT, &uiWidth, &uiHeight));
	AssertIntHex(0xFFFF0000, puiFrame[0]);
	AssertIntHex(0xFFFF0000, puiFrame[99 * 320 + 319]);
	AssertIntHex(0xFF00FF00, puiFrame[100 * 320]);
	AssertIntHex(0xFF00FF00, puiFrame[199 * 320 + 318]);
	AssertIntHex(0xFF0000FF, puiFrame[199 * 320 + 319]);
	free(puiFrame);
	cVideo.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A program that counts the timer's interrupts in $10, waiting for each:
// the processor takes each one once, on either clock, and the ticks of
// real time go twice as fast on the slow one.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTTimerInterrupt(void)
{
	static const uint8	auiProgram[] =
	{
		0x58,						//0200	CLI
		0xCB,						//0201	WAI
		0x80, 0xFD,					//0202	BRA $0201
	};
	static const uint8	auiInterrupt[] =
	{
		0xE6, 0x10,					//0300	INC $10
		0x8F, 0x02, 0x00, 0x28,		//0302	STA $280002
		0x40,						//0306	RTI
	};
	CSFT	cSFT;
	uint8*	puiRAM;
	uint64	uiTicks;
	uint64	uiCycles;

	cSFT.Init();
	cSFT.Reset();
	cSFT.Write(0x380000, 0x40);
	puiRAM = cSFT.MemoryAt(0);
	memcpy(&puiRAM[0x200], auiProgram, sizeof(auiProgram));
	memcpy(&puiRAM[0x300], auiInterrupt, sizeof(auiInterrupt));
	puiRAM[0xFFFE] = 0x00;
	puiRAM[0xFFFF] = 0x03;
	cSFT.GetMPU()->TestSetProgramCounter(0, 0x0200);

	uiTicks = cSFT.GetTicks();
	uiCycles = cSFT.Run(125100);
	AssertInt(10, puiRAM[0x10]);
	AssertLong(uiCycles * 2, cSFT.GetTicks() - uiTicks);
	AssertFalse(cSFT.GetVideo()->IsInterrupting());

	cSFT.Write(0x280001, 0x80);
	uiTicks = cSFT.GetTicks();
	uiCycles = cSFT.Run(125000);
	AssertInt(20, puiRAM[0x10]);
	AssertLong(uiCycles, cSFT.GetTicks() - uiTicks);

	//While it isn't cleared it asks again at once.
	puiRAM[0x305] = 0x20;
	cSFT.Run(12500);
	AssertTrue(puiRAM[0x10] > 22);
	AssertTrue(cSFT.GetVideo()->IsInterrupting());

	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The sprite at *ppuiSprite of Graphics.sft into puiPicture with its top
// left at x, y, and *ppuiSprite to the next.  A sprite is its type, width
// and height then its pixels; a transparent one's are runs, each the
// pixels to miss (bit 15: on the next row) and the pixels that follow.
//
//////////////////////////////////////////////////////////////////////////
static uint16 TestSFTRead16(const uint8* pui) { return (uint16)(pui[0] | (pui[1] << 8)); }

void TestSFTDrawSprite(uint8* puiPicture, int x, int y, const uint8* puiSprite)
{
	int		iWidth;
	int		iHeight;
	int		i;
	int		iSkip;
	int		iRun;
	int		iStart;

	iWidth = TestSFTRead16(&puiSprite[2]);
	iHeight = TestSFTRead16(&puiSprite[4]);
	if (TestSFTRead16(puiSprite) == TEST_SFT_OPAQUE)
	{
		for (i = 0; i < iHeight; i++)
		{
			memcpy(&puiPicture[(y + i) * SFT_VIDEO_WIDTH + x], &puiSprite[6 + i * iWidth], iWidth);
		}
		return;
	}
	AssertIntHex(TEST_SFT_TRANSPARENT, TestSFTRead16(puiSprite));
	puiSprite += 6;
	iStart = x;
	while ((TestSFTRead16(puiSprite) != 0) && (TestSFTRead16(&puiSprite[2]) != 0))
	{
		iSkip = TestSFTRead16(puiSprite);
		iRun = TestSFTRead16(&puiSprite[2]);
		puiSprite += 4;
		if (iSkip & 0x8000)
		{
			x = iStart;
			y++;
		}
		x += iSkip & 0x7FFF;
		memcpy(&puiPicture[y * SFT_VIDEO_WIDTH + x], puiSprite, iRun);
		puiSprite += iRun;
		x += iRun;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "Done!" as the program writes it, in Font5x7.c's characters.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTDrawDone(uint8* puiPicture, int x, int y)
{
	static const char*	aszDone[7] =
	{
		"####.                     #  ",
		" #  #                     #  ",
		" #  #  ###  # ##   ###    #  ",
		" #  # #   # ##  # #   #   #  ",
		" #  # #   # #   # #####   #  ",
		" #  # #   # #   # #          ",
		"####.  ###  #   #  ####   #  ",
	};
	int		i;
	int		j;

	for (j = 0; j < 7; j++)
	{
		for (i = 0; aszDone[j][i] != 0; i++)
		{
			if (aszDone[j][i] == '#')
			{
				puiPicture[(y + j) * SFT_VIDEO_WIDTH + x + i] = 0xFF;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The number of pixels of the last frame that aren't puiExpected's.
//
//////////////////////////////////////////////////////////////////////////
int TestSFTCountDifferent(CSFTVideo* pcVideo, const uint8* puiExpected)
{
	uint32*	puiFrame;
	uint32	uiWidth;
	uint32	uiHeight;
	int		iDifferent;
	int		i;

	puiFrame = (uint32*)malloc(TEST_SFT_PIXELS * sizeof(uint32));
	AssertTrue(pcVideo->GetFrame(puiFrame, SFT_VIDEO_WIDTH, SFT_VIDEO_HEIGHT, &uiWidth, &uiHeight));
	iDifferent = 0;
	for (i = 0; i < TEST_SFT_PIXELS; i++)
	{
		iDifferent += (puiFrame[i] != CSFTVideo::GetColour(puiExpected[i])) ? 1 : 0;
	}
	free(puiFrame);
	return iDifferent;
}


//////////////////////////////////////////////////////////////////////////
//
// The last frame as a picture file (PPM), to look at or compare.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTWritePicture(const char* szFilename, CSFTVideo* pcVideo)
{
	uint32*	puiFrame;
	uint32	uiWidth;
	uint32	uiHeight;
	uint8	auiColour[3];
	FILE*	pfFile;
	int		i;

	puiFrame = (uint32*)malloc(TEST_SFT_PIXELS * sizeof(uint32));
	AssertTrue(pcVideo->GetFrame(puiFrame, SFT_VIDEO_WIDTH, SFT_VIDEO_HEIGHT, &uiWidth, &uiHeight));
	pfFile = fopen(szFilename, "wb");
	AssertNotNull(pfFile);
	if (pfFile)
	{
		fprintf(pfFile, "P6\n%d %d\n255\n", SFT_VIDEO_WIDTH, SFT_VIDEO_HEIGHT);
		for (i = 0; i < TEST_SFT_PIXELS; i++)
		{
			auiColour[0] = (uint8)(puiFrame[i] >> 16);
			auiColour[1] = (uint8)(puiFrame[i] >> 8);
			auiColour[2] = (uint8)puiFrame[i];
			fwrite(auiColour, 1, 3, pfFile);
		}
		fclose(pfFile);
	}
	free(puiFrame);
}


//////////////////////////////////////////////////////////////////////////
//
// The Maki program's finished picture is the one worked out here from
// Graphics.sft alone, in every pixel: the background, Maki standing at
// 70, 84 and "Done!" under the program's list of the sprites.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTMaki(void)
{
	CSFT			cSFT;
	CChars			szError;
	CFileUtil		cFileUtil;
	uint8*			puiGraphics;
	size			uiSize;
	const uint8*	puiMaki;
	uint8*			puiExpected;

	puiGraphics = (uint8*)cFileUtil.ReadAll("Input/Graphics.sft", &uiSize);
	AssertNotNull(puiGraphics);
	AssertInt(8, TestSFTRead16(&puiGraphics[2]));
	puiMaki = &puiGraphics[4 + TestSFTRead16(&puiGraphics[4])];
	puiExpected = (uint8*)malloc(TEST_SFT_PIXELS);
	TestSFTDrawSprite(puiExpected, 0, 0, &puiGraphics[6]);
	TestSFTDrawSprite(puiExpected, 70, 84, &puiMaki[2]);
	TestSFTDrawDone(puiExpected, 4 + 1, 76);		//DrawFontCharUnsafeASM starts a pixel right of where it is told.

	szError.Init();
	cSFT.Init();
	AssertTrue(cSFT.LoadROM("Input/Maki.hex", &szError));
	cSFT.Reset();
	cSFT.Run(TEST_SFT_MAKI_CYCLES);
	TestSFTWritePicture("Output/Maki.ppm", cSFT.GetVideo());
	AssertTrue(cSFT.GetVideo()->IsFast());
	AssertInt(0, cSFT.GetVideo()->GetPage());
	AssertMemory(puiExpected, cSFT.GetVideo()->GetMemory(), TEST_SFT_PIXELS);
	AssertInt(0, TestSFTCountDifferent(cSFT.GetVideo(), puiExpected));

	cSFT.Kill();
	szError.Kill();
	free(puiExpected);
	free(puiGraphics);
}


//////////////////////////////////////////////////////////////////////////
//
// The circles program keeps its background in page 2 and shows pages 0 and
// 1 in turn.  A frame it shows is the background but for the circles, and
// is the saved one.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTCircles(void)
{
	CSFT		cSFT;
	CChars		szError;
	CSFTVideo*	pcVideo;
	CFileUtil	cFileUtil;
	int			iDifferent;
	int			iPages;
	uint8		uiPage;
	int			i;

	szError.Init();
	cSFT.Init();
	AssertTrue(cSFT.LoadROM("Input/Circles.hex", &szError));
	cSFT.Reset();
	cSFT.Run(TEST_SFT_CIRCLES_CYCLES);
	pcVideo = cSFT.GetVideo();

	//Both pages are shown, one after the other.
	iPages = 0;
	uiPage = pcVideo->GetPage();
	for (i = 0; i < 100; i++)
	{
		cSFT.Run(SFT_VIDEO_FRAME_CYCLES);
		iPages += (pcVideo->GetPage() != uiPage) ? 1 : 0;
		uiPage = pcVideo->GetPage();
		AssertTrue(uiPage <= 1);
	}
	AssertTrue(iPages > 10);

	iDifferent = TestSFTCountDifferent(pcVideo, &pcVideo->GetMemory()[2 * SFT_VIDEO_PAGE_SIZE]);
	AssertTrue(iDifferent > 0);
	AssertTrue(iDifferent <= TEST_SFT_CIRCLES * TEST_SFT_CIRCLE_PIXELS);

	TestSFTWritePicture("Output/Circles.ppm", pcVideo);
	AssertTrue(cFileUtil.Compare("Input/Circles.ppm", "Output/Circles.ppm"));

	cSFT.Kill();
	szError.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSFTVideo(void)
{
	CFileUtil	cFileUtil;

	BeginTests();
	AssertTrue(cFileUtil.MakeDirs(true, "Output", NULL));

	TestSFTVideoRegisters();
	TestSFTVideoPicture();
	TestSFTTimerInterrupt();
	TestSFTMaki();
	TestSFTCircles();

	TestStatistics();
}
