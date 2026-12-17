#include "SFTSPI.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTSPI::Init(void)
{
	mcCard.Init();
	mbSelected = false;
	muiSend = 0;
	muiReceive = 0;
	miCount = SFT_SPI_COUNTS;
	muiCountLength = SFT_SPI_COUNT;
	muiCycle = 0;
}


void CSFTSPI::Kill(void)
{
	mcCard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The counter starts from 0, so the board sends eight clocks by itself.
// The card has no way to know of a reset, only that it's let go of.  The
// CPU's cycles may have started again.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSPI::Reset(uint64 uiCycle)
{
	miCount = SFT_SPI_COUNTS;
	Choose(false, 0, uiCycle);
	Start(uiCycle);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the card is selected, and the clock setting, 0 to 7.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSPI::Choose(bool bSelect, int iClock, uint64 uiCycle)
{
	CatchUp(uiCycle);
	if (mbSelected && !bSelect)
	{
		mcCard.Deselect();
	}
	mbSelected = bSelect;
	muiCountLength = (uint64)SFT_SPI_COUNT << iClock;
}


void CSFTSPI::Load(uint8 uiByte, uint64 uiCycle)
{
	CatchUp(uiCycle);
	muiSend = uiByte;
}


void CSFTSPI::Start(uint64 uiCycle)
{
	CatchUp(uiCycle);
	miCount = 0;
	muiCycle = uiCycle;
}


uint8 CSFTSPI::Read(uint64 uiCycle)
{
	CatchUp(uiCycle);
	return muiReceive;
}


bool CSFTSPI::IsDone(uint64 uiCycle)
{
	CatchUp(uiCycle);
	return miCount == SFT_SPI_COUNTS;
}


//////////////////////////////////////////////////////////////////////////
//
// Of every four counts the first is the clock's rise, when the card and
// the board each take a bit, and the third moves the next one up.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSPI::CatchUp(uint64 uiCycle)
{
	bool	bIn;

	while ((miCount < SFT_SPI_COUNTS) && (uiCycle >= muiCycle + muiCountLength))
	{
		muiCycle += muiCountLength;
		miCount++;
		if ((miCount & 3) == 1)
		{
			bIn = mbSelected ? mcCard.Clock((muiSend & 0x80) != 0) : true;
			muiReceive = (uint8)((muiReceive << 1) | (bIn ? 1 : 0));
		}
		else if ((miCount & 3) == 3)
		{
			muiSend = (uint8)(muiSend << 1);
		}
	}
}


CSFTSDCard* CSFTSPI::GetCard(void) { return &mcCard; }
