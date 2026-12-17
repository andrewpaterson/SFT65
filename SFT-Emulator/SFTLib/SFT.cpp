#include <stdlib.h>
#include <string.h>
#include "BaseLib/IntelHex.h"
#include "SFT.h"


static uint8 SFTReadByte(void* pvContext, uint32 uiAddress) { return ((CSFT*)pvContext)->Read(uiAddress); }
static void SFTWriteByte(void* pvContext, uint32 uiAddress, uint8 uiValue) { ((CSFT*)pvContext)->Write(uiAddress, uiValue); }


//////////////////////////////////////////////////////////////////////////
//
// Its RAM is zeroes and its ROM erased ($FF); LoadROM then Reset start it.
//
//////////////////////////////////////////////////////////////////////////
void CSFT::Init(void)
{
	mpuiRAM = (uint8*)calloc(SFT_RAM_SIZE, 1);
	mpuiROM = (uint8*)malloc(SFT_MEMORY_SIZE);
	memset(mpuiROM, 0xFF, SFT_MEMORY_SIZE);
	mcVideo.Init();
	muiInstructions = 0;
	muiChunkEnd = 0;
	muiClockCycle = 0;
	muiClockTick = 0;
	mcMPU.Init(SFTReadByte, SFTWriteByte, this, mpuiRAM, SFT_RAM_SIZE);
	SetSwapped(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFT::Kill(void)
{
	mcMPU.Kill();
	mcVideo.Kill();
	free(mpuiROM);
	free(mpuiRAM);
	mpuiROM = NULL;
	mpuiRAM = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The Intel hex file szFilename (make.bat's Rom.hex) into the ROM, whose
// other bytes are erased.  False, with the ROM as it was, if it can't be
// read or doesn't fit.  The processor isn't reset.
//
//////////////////////////////////////////////////////////////////////////
bool CSFT::LoadROM(const char* szFilename, CChars* pszError)
{
	CIntelHex	cHex;
	bool		bResult;

	cHex.Init();
	bResult = false;
	if (!cHex.Read(szFilename))
	{
		pszError->Set(cHex.GetError());
	}
	else if (cHex.IsEmpty())
	{
		pszError->Set("It has no bytes in it.");
	}
	else if (cHex.GetEndAddress() > SFT_MEMORY_SIZE)
	{
		pszError->Set("It has bytes past the ROM's 512KB.");
	}
	else
	{
		cHex.Fill(0, SFT_MEMORY_SIZE, 0xFF, mpuiROM);
		bResult = true;
	}
	cHex.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The reset button: the RAM keeps what is in it.
//
//////////////////////////////////////////////////////////////////////////
void CSFT::Reset(void)
{
	CatchUpDevices();
	muiClockTick = GetTicks();
	muiClockCycle = mcMPU.NumCycles();
	SetSwapped(false);
	mcVideo.Reset(mcMPU.NumCycles());
	DevicesChanged();
	mcMPU.Reset();
}


//////////////////////////////////////////////////////////////////////////
//
// Runs for at least uiCycles cycles (it finishes the instruction that
// crosses the end), or until the processor stops (STP), the next
// instruction is at a breakpoint or a watched address was accessed.
// Returns the cycles run.
//
//////////////////////////////////////////////////////////////////////////
uint64 CSFT::Run(uint64 uiCycles)
{
	uint64	uiStart;
	uint64	uiEnd;
	bool	bWaiting;
	bool	bStepped;

	uiStart = mcMPU.NumCycles();
	uiEnd = uiStart + uiCycles;
	bStepped = true;
	while (bStepped && (mcMPU.NumCycles() < uiEnd))
	{
		muiChunkEnd = NextDeviceEvent();
		if (muiChunkEnd > uiEnd)
		{
			muiChunkEnd = uiEnd;
		}
		do
		{
			bWaiting = mcMPU.IsWaiting();
			if (bWaiting && !IsInterrupting())
			{
				//WAI: nothing happens before the chunk's end.
				mcMPU.Idle(muiChunkEnd - mcMPU.NumCycles());
				break;
			}
			bStepped = mcMPU.Step();
			if (!bWaiting && !mcMPU.IsAtBreakpoint())
			{
				//Not a cycle of waiting, nor a return before an instruction at a breakpoint.
				muiInstructions++;
			}
		}
		while (bStepped && (mcMPU.NumCycles() < muiChunkEnd));
		CatchUpDevices();
		mcMPU.SetIRQ(IsInterrupting());
	}
	return mcMPU.NumCycles() - uiStart;
}


CFastW65C816* CSFT::GetMPU(void) { return &mcMPU; }
CSFTVideo* CSFT::GetVideo(void) { return &mcVideo; }
bool CSFT::IsSwapped(void) const { return mbSwapped; }
uint64 CSFT::NumCycles(void) const { return mcMPU.NumCycles(); }
uint64 CSFT::NumInstructions(void) const { return muiInstructions; }


//////////////////////////////////////////////////////////////////////////
//
// The board's time, in ticks of SFT_CLOCK_RATE since Init.
//
//////////////////////////////////////////////////////////////////////////
uint64 CSFT::GetTicks(void) const
{
	uint64	uiCycles;

	uiCycles = mcMPU.NumCycles() - muiClockCycle;
	return muiClockTick + (mcVideo.IsFast() ? uiCycles : uiCycles * SFT_SLOW_CYCLE_TICKS);
}


//////////////////////////////////////////////////////////////////////////
//
// Each device to the processor's time.
//
//////////////////////////////////////////////////////////////////////////
void CSFT::CatchUpDevices(void)
{
	mcVideo.CatchUp(mcMPU.NumCycles());
}


//////////////////////////////////////////////////////////////////////////
//
// The next cycle one of the devices does something by itself.
//
//////////////////////////////////////////////////////////////////////////
uint64 CSFT::NextDeviceEvent(void)
{
	return mcVideo.NextEvent();
}


//////////////////////////////////////////////////////////////////////////
//
// After the processor has changed a device: whether it interrupts and
// when it next does something may have changed.
//
//////////////////////////////////////////////////////////////////////////
void CSFT::DevicesChanged(void)
{
	uint64	uiEvent;

	uiEvent = NextDeviceEvent();
	if (uiEvent < muiChunkEnd)
	{
		muiChunkEnd = uiEvent;
	}
	mcMPU.SetIRQ(IsInterrupting());
}


bool CSFT::IsInterrupting(void) const { return mcVideo.IsInterrupting(); }


//////////////////////////////////////////////////////////////////////////
//
// The ROM and RAM0 change places, or go back.  Until they have, RAM0's
// half of the flat memory is a hole, where the callbacks read the ROM.
//
//////////////////////////////////////////////////////////////////////////
void CSFT::SetSwapped(bool bSwapped)
{
	mbSwapped = bSwapped;
	mcMPU.SetHole(0, bSwapped ? 0 : SFT_MEMORY_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// The memory at an address, NULL where there is none: looking at it
// changes nothing on the board.
//
//////////////////////////////////////////////////////////////////////////
uint8* CSFT::MemoryAt(uint32 uiAddress)
{
	uint32	uiOffset;

	uiOffset = uiAddress & (SFT_MEMORY_SIZE - 1);
	switch (uiAddress >> SFT_SELECT_SHIFT)
	{
	case SFT_ROM_OR_RAM0:
		return mbSwapped ? &mpuiRAM[uiOffset] : &mpuiROM[uiOffset];
	case SFT_RAM1:
		return &mpuiRAM[SFT_MEMORY_SIZE + uiOffset];
	case SFT_RAM0_OR_ROM:
		return mbSwapped ? &mpuiROM[uiOffset] : &mpuiRAM[uiOffset];
	case SFT_VIDEO_RAM:
		return &mcVideo.GetMemory()[uiOffset];
	default:
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the processor reads from an address, whatever is there.
//
//////////////////////////////////////////////////////////////////////////
uint8 CSFT::Read(uint32 uiAddress)
{
	uint8*	puiMemory;

	puiMemory = MemoryAt(uiAddress);
	if (puiMemory)
	{
		return *puiMemory;
	}
	switch (uiAddress >> SFT_SELECT_SHIFT)
	{
	case SFT_VIDEO:
		CatchUpDevices();
		return mcVideo.Read(uiAddress);
	case SFT_IO:
		return ReadIO(uiAddress & SFT_IO_REGISTERS);
	default:
		return SFT_OPEN_BUS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The processor writes to an address, whatever is there.  A write to the
// ROM does nothing.
//
//////////////////////////////////////////////////////////////////////////
void CSFT::Write(uint32 uiAddress, uint8 uiValue)
{
	uint8*	puiMemory;

	puiMemory = MemoryAt(uiAddress);
	if (puiMemory)
	{
		if ((uiAddress >> SFT_SELECT_SHIFT) != (uint32)(mbSwapped ? SFT_RAM0_OR_ROM : SFT_ROM_OR_RAM0))
		{
			*puiMemory = uiValue;
		}
		return;
	}
	switch (uiAddress >> SFT_SELECT_SHIFT)
	{
	case SFT_VIDEO:
		WriteVideo(uiAddress, uiValue);
		break;
	case SFT_IO:
		WriteIO(uiAddress & SFT_IO_REGISTERS, uiValue);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A video register.  One of them chooses the clock, so the time up to now
// is counted first.
//
//////////////////////////////////////////////////////////////////////////
void CSFT::WriteVideo(uint32 uiRegister, uint8 uiValue)
{
	CatchUpDevices();
	muiClockTick = GetTicks();
	muiClockCycle = mcMPU.NumCycles();
	mcVideo.Write(uiRegister, uiValue);
	DevicesChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The registers at $380000.
//
//////////////////////////////////////////////////////////////////////////
uint8 CSFT::ReadIO(uint32 uiRegister)
{
	return SFT_OPEN_BUS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFT::WriteIO(uint32 uiRegister, uint8 uiValue)
{
	if (uiRegister == SFT_IO_SWAP)
	{
		SetSwapped((uiValue & SFT_IO_SWAP_ON) != 0);
	}
}
