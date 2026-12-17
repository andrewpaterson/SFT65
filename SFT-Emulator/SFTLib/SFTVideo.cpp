#include <stdlib.h>
#include <string.h>
#include "SFT.h"
#include "SFTVideo.h"


#define SFT_VIDEO_PIXELS	(SFT_VIDEO_WIDTH * SFT_VIDEO_HEIGHT)


//The DAC's brightness of each value of red and green (three bits) and of blue (two), of 255: its resistors give the
//bits 0.142, 0.279 and 0.579 of full brightness, and blue's 0.338 and 0.662 (Hardware/Board Reconstruction.md).
static const uint8	gauiSFTVideoRedGreen[8] = { 0, 36, 71, 107, 148, 184, 219, 255 };
static const uint8	gauiSFTVideoBlue[4] = { 0, 86, 169, 255 };


//////////////////////////////////////////////////////////////////////////
//
// The video RAM is zeroes.  Reset starts it.
//
//////////////////////////////////////////////////////////////////////////
void CSFTVideo::Init(void)
{
	mpuiMemory = (uint8*)calloc(SFT_VIDEO_MEMORY_SIZE, 1);
	mpuiDrawing = (uint8*)calloc(SFT_VIDEO_PIXELS, 1);
	mpuiShown = (uint8*)calloc(SFT_VIDEO_PIXELS, 1);
	muiFrames = 0;
	mcFrameMutex.Init();
	Reset(0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTVideo::Kill(void)
{
	mcFrameMutex.Kill();
	free(mpuiShown);
	free(mpuiDrawing);
	free(mpuiMemory);
	mpuiShown = NULL;
	mpuiDrawing = NULL;
	mpuiMemory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The board is reset at uiCycle: the registers clear, and a frame and the
// timer start again.  The video RAM keeps what is in it.
//
//////////////////////////////////////////////////////////////////////////
void CSFTVideo::Reset(uint64 uiCycle)
{
	muiPage = 0;
	mbFast = false;
	mbTimerInterrupt = false;
	muiFrameStart = uiCycle;
	miRow = 0;
	muiTimerDue = uiCycle + SFT_VIDEO_TIMER_CYCLES;
}


//////////////////////////////////////////////////////////////////////////
//
// The status register's other bits, and the registers that can't be read,
// aren't driven.
//
//////////////////////////////////////////////////////////////////////////
uint8 CSFTVideo::Read(uint32 uiRegister)
{
	uint8	uiStatus;

	switch (uiRegister & SFT_VIDEO_REGISTERS)
	{
	case SFT_VIDEO_PAGE:
		return muiPage;
	case SFT_VIDEO_STATUS:
		uiStatus = SFT_OPEN_BUS & ~(SFT_VIDEO_STATUS_FAST | SFT_VIDEO_STATUS_TIMER);
		uiStatus |= mbFast ? SFT_VIDEO_STATUS_FAST : 0;
		uiStatus |= mbTimerInterrupt ? SFT_VIDEO_STATUS_TIMER : 0;
		return uiStatus;
	default:
		return SFT_OPEN_BUS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// After CatchUp to the cycle of the write.
//
//////////////////////////////////////////////////////////////////////////
void CSFTVideo::Write(uint32 uiRegister, uint8 uiValue)
{
	switch (uiRegister & SFT_VIDEO_REGISTERS)
	{
	case SFT_VIDEO_PAGE:
		muiPage = uiValue;
		break;
	case SFT_VIDEO_CLOCK:
		mbFast = (uiValue & SFT_VIDEO_CLOCK_FAST) != 0;
		break;
	case SFT_VIDEO_STATUS:
		mbTimerInterrupt = false;
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The rows read and the timer's interrupts up to and at uiCycle.
//
//////////////////////////////////////////////////////////////////////////
void CSFTVideo::CatchUp(uint64 uiCycle)
{
	while (RowDue() <= uiCycle)
	{
		ReadRow();
	}
	while (muiTimerDue <= uiCycle)
	{
		mbTimerInterrupt = true;
		muiTimerDue += SFT_VIDEO_TIMER_CYCLES;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The next cycle something happens by itself.
//
//////////////////////////////////////////////////////////////////////////
uint64 CSFTVideo::NextEvent(void)
{
	uint64	uiRow;

	uiRow = RowDue();
	return (uiRow < muiTimerDue) ? uiRow : muiTimerDue;
}


bool CSFTVideo::IsInterrupting(void) const { return mbTimerInterrupt; }
bool CSFTVideo::IsFast(void) const { return mbFast; }
uint8 CSFTVideo::GetPage(void) const { return muiPage; }
uint8* CSFTVideo::GetMemory(void) { return mpuiMemory; }


//////////////////////////////////////////////////////////////////////////
//
// The cycle by which the next row's first line has been read.
//
//////////////////////////////////////////////////////////////////////////
uint64 CSFTVideo::RowDue(void) const
{
	return muiFrameStart + (uint64)(SFT_VIDEO_FIRST_LINE + miRow * 2) * SFT_VIDEO_LINE_CYCLES + SFT_VIDEO_WIDTH;
}


//////////////////////////////////////////////////////////////////////////
//
// The next row is read from the page shown; after the last the frame is
// the host's.
//
//////////////////////////////////////////////////////////////////////////
void CSFTVideo::ReadRow(void)
{
	uint8*	puiPage;
	uint8*	puiWhole;

	puiPage = &mpuiMemory[(size)(muiPage & SFT_VIDEO_PAGE_SHOWN) * SFT_VIDEO_PAGE_SIZE];
	memcpy(&mpuiDrawing[miRow * SFT_VIDEO_WIDTH], &puiPage[miRow * SFT_VIDEO_WIDTH], SFT_VIDEO_WIDTH);
	miRow++;
	if (miRow == SFT_VIDEO_HEIGHT)
	{
		mcFrameMutex.Lock();
		puiWhole = mpuiDrawing;
		mpuiDrawing = mpuiShown;
		mpuiShown = puiWhole;
		muiFrames++;
		mcFrameMutex.Unlock();
		miRow = 0;
		muiFrameStart += SFT_VIDEO_FRAME_CYCLES;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The last whole frame's colours (0xFFRRGGBB), as much of it as fits, each
// row uiMaxWidth after the last, and its size.  False, with a size of 0,
// before the first.  Any thread.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTVideo::GetFrame(uint32* puiDest, uint32 uiMaxWidth, uint32 uiMaxHeight, uint32* puiWidth, uint32* puiHeight)
{
	uint32	x;
	uint32	y;
	bool	bFrame;

	mcFrameMutex.Lock();
	bFrame = muiFrames > 0;
	*puiWidth = bFrame ? SFT_VIDEO_WIDTH : 0;
	*puiHeight = bFrame ? SFT_VIDEO_HEIGHT : 0;
	for (y = 0; (y < *puiHeight) && (y < uiMaxHeight); y++)
	{
		for (x = 0; (x < *puiWidth) && (x < uiMaxWidth); x++)
		{
			puiDest[(size)y * uiMaxWidth + x] = GetColour(mpuiShown[y * SFT_VIDEO_WIDTH + x]);
		}
	}
	mcFrameMutex.Unlock();
	return bFrame;
}


//////////////////////////////////////////////////////////////////////////
//
// Any thread.
//
//////////////////////////////////////////////////////////////////////////
uint64 CSFTVideo::NumFrames(void)
{
	uint64	uiFrames;

	mcFrameMutex.Lock();
	uiFrames = muiFrames;
	mcFrameMutex.Unlock();
	return uiFrames;
}


//////////////////////////////////////////////////////////////////////////
//
// Any thread.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTVideo::IsSignal(void)
{
	return NumFrames() > 0;
}


uint32 CSFTVideo::GetPixelRepeat(void) const
{
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel's colour on the monitor (0xFFRRGGBB): red is bits 0 to 2, green
// 3 to 5 and blue 6 and 7.
//
//////////////////////////////////////////////////////////////////////////
uint32 CSFTVideo::GetColour(uint8 uiPixel)
{
	return 0xFF000000 | ((uint32)gauiSFTVideoRedGreen[uiPixel & 7] << 16) | ((uint32)gauiSFTVideoRedGreen[(uiPixel >> 3) & 7] << 8) | gauiSFTVideoBlue[uiPixel >> 6];
}
