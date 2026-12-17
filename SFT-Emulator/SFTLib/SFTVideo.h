#ifndef __SFT_VIDEO_H__
#define __SFT_VIDEO_H__
#include "BaseLib/Mutex.h"
#include "BaseLib/PrimitiveTypes.h"
#include "EmulatorLib/EmulatorScreen.h"


#define SFT_VIDEO_MEMORY_SIZE		0x80000		//512KB, shown a 64KB page at a time.
#define SFT_VIDEO_PAGE_SIZE			0x10000
#define SFT_VIDEO_WIDTH				320
#define SFT_VIDEO_HEIGHT			200

//The timing is in the processor's clock cycles, whichever clock it has: a pixel is one cycle.
#define SFT_VIDEO_LINE_CYCLES		400
#define SFT_VIDEO_FRAME_LINES		525
#define SFT_VIDEO_FIRST_LINE		40			//The lines above the picture.  Each of its rows is two lines.
#define SFT_VIDEO_FRAME_CYCLES		(SFT_VIDEO_LINE_CYCLES * SFT_VIDEO_FRAME_LINES)
#define SFT_VIDEO_TIMER_CYCLES		12500		//Between the timer's interrupts.

#define SFT_VIDEO_PAGE				0			//$280000 to $280003.
#define SFT_VIDEO_CLOCK				1
#define SFT_VIDEO_STATUS			2			//A write clears the timer's interrupt.
#define SFT_VIDEO_REGISTERS			0x03

#define SFT_VIDEO_PAGE_SHOWN		0x07		//SFT_VIDEO_PAGE: the page the picture is read from.
#define SFT_VIDEO_CLOCK_FAST		0x80		//SFT_VIDEO_CLOCK: 12.5MHz, not 6.25MHz.
#define SFT_VIDEO_STATUS_FAST		0x01
#define SFT_VIDEO_STATUS_TIMER		0x80		//The timer's interrupt is waiting.


//The board's 65C816_VIDEO CPLD, its video RAM, pixel latch and DAC: a 320 by 200 picture, one byte a pixel, shown from
//one of eight pages, the choice of the processor's clock, and a timer that interrupts every SFT_VIDEO_TIMER_CYCLES.
//
//Time is in the processor's cycles, given by CatchUp, which the owner calls at least at each NextEvent and before
//each write to a register.  Each row of the picture is read from the video RAM as its first line ends, so a page
//changed part way down a frame changes the rows below.
//
//The frames are for the host (CEmulatorScreen): GetFrame gives the last whole one, under a lock, as the host may take them
//on another thread; NumFrames and IsSignal take the lock too.  There is a picture from the end of the first frame.
class CSFTVideo : public CEmulatorScreen
{
protected:
	uint8*	mpuiMemory;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint8	muiPage;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	bool	mbFast;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	bool	mbTimerInterrupt;

	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint64	muiFrameStart;			//The cycle of the frame being drawn's first line.
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	int		miRow;					//The next row to read.
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint64	muiTimerDue;

	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint8*	mpuiDrawing;			//The rows read of the frame being drawn.
	uint8*	mpuiShown;				//The last whole frame, under mcFrameMutex with muiFrames.
	uint64	muiFrames;
	CMutex	mcFrameMutex;

public:
	void	Init(void);
	void	Kill(void);

	void	Reset(uint64 uiCycle);
	uint8	Read(uint32 uiRegister);
	void	Write(uint32 uiRegister, uint8 uiValue);

	void	CatchUp(uint64 uiCycle);
	uint64	NextEvent(void);
	bool	IsInterrupting(void) const;
	bool	IsFast(void) const;
	uint8	GetPage(void) const;
	uint8*	GetMemory(void);

	bool	GetFrame(uint32* puiDest, uint32 uiMaxWidth, uint32 uiMaxHeight, uint32* puiWidth, uint32* puiHeight) override;
	uint64	NumFrames(void) override;
	bool	IsSignal(void) override;
	uint32	GetPixelRepeat(void) const override;

	static uint32	GetColour(uint8 uiPixel);

protected:
	uint64	RowDue(void) const;
	void	ReadRow(void);
};


#endif // __SFT_VIDEO_H__
