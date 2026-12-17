#include "SFTPads.h"


#define SFT_PADS_READ	(SFT_PADS_CLOCK * SFT_PADS_BITS)		//Cycles.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTPads::Init(void)
{
	int	i;

	for (i = 0; i < SNES_CONTROLLERS; i++)
	{
		mauiButtons[i] = 0;
		maszKeys[i].Init();
	}
	Reset(0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTPads::Kill(void)
{
	int	i;

	for (i = 0; i < SNES_CONTROLLERS; i++)
	{
		maszKeys[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTPads::Reset(uint64 uiCycle)
{
	miPad = 1;
	muiShown = 0;
	muiReading = 0;
	miBit = 0;
	muiNextBit = uiCycle + SFT_PADS_CLOCK;
	Latch();
}


//////////////////////////////////////////////////////////////////////////
//
// Both pads take their buttons at once; only the one chosen is read.  A
// whole read ends in four 1s, whatever is pressed.
//
//////////////////////////////////////////////////////////////////////////
void CSFTPads::Latch(void)
{
	int	i;

	for (i = 0; i < SNES_CONTROLLERS; i++)
	{
		mauiLatched[i] = mauiButtons[i] | SFT_PADS_LAST_BITS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// iPad (0 or 1) is the one read from now on.
//
//////////////////////////////////////////////////////////////////////////
void CSFTPads::Choose(int iPad, uint64 uiCycle)
{
	CatchUp(uiCycle);
	miPad = iPad;
}


uint16 CSFTPads::Read(uint64 uiCycle)
{
	CatchUp(uiCycle);
	return muiShown;
}


//////////////////////////////////////////////////////////////////////////
//
// The bits read by uiCycle.  Whole reads nobody looked at are missed out:
// the last two are enough, as the pad chosen hasn't changed.
//
//////////////////////////////////////////////////////////////////////////
void CSFTPads::CatchUp(uint64 uiCycle)
{
	uint64	uiReads;

	if (uiCycle >= muiNextBit + SFT_PADS_READ * 3)
	{
		uiReads = (uiCycle - muiNextBit) / SFT_PADS_READ - 2;
		muiNextBit += uiReads * SFT_PADS_READ;
	}
	while (muiNextBit <= uiCycle)
	{
		muiReading = (uint16)((muiReading << 1) | ((mauiLatched[miPad] >> miBit) & 1));
		muiNextBit += SFT_PADS_CLOCK;
		miBit++;
		if (miBit == SFT_PADS_BITS)
		{
			muiShown = muiReading;
			miBit = 0;
			Latch();
		}
	}
}


void CSFTPads::SetButtons(int iController, uint16 uiButtons) { mauiButtons[iController] = uiButtons & SNES_BUTTONS; }


//////////////////////////////////////////////////////////////////////////
//
// With no pad plugged in nothing is pressed.
//
//////////////////////////////////////////////////////////////////////////
void CSFTPads::SetKeys(int iController, const char* szKeys)
{
	maszKeys[iController].Set(szKeys);
	if (maszKeys[iController].Empty())
	{
		mauiButtons[iController] = 0;
	}
}


const char* CSFTPads::GetKeys(int iController) { return maszKeys[iController].Text(); }
