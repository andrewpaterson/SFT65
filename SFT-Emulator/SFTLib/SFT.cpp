#include <stdlib.h>
#include <string.h>
#include "BaseLib/IntelHex.h"
#include "EmulatorDebugLib/FlatW65C816DebugTarget.h"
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
	mcSerial.Init();
	mcKeyboard.Init();
	mcPads.Init();
	mcSPI.Init();
	muiControl = 0;
	muiInstructions = 0;
	mpcProfiler = NULL;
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
	mcSPI.Kill();
	mcPads.Kill();
	mcKeyboard.Kill();
	mcSerial.Kill();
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
	mcSerial.Reset();
	mcKeyboard.Reset();
	mcPads.Reset(mcMPU.NumCycles());
	WriteControl(0);
	mcSPI.Reset(mcMPU.NumCycles());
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
	bool	bStepped;

	uiStart = mcMPU.NumCycles();
	uiEnd = uiStart + uiCycles;
	bStepped = true;
	//The host may have sent the board something since the last run.
	CatchUpDevices();
	while (bStepped && (mcMPU.NumCycles() < uiEnd))
	{
		muiChunkEnd = NextDeviceEvent();
		if (muiChunkEnd > uiEnd)
		{
			muiChunkEnd = uiEnd;
		}
		do
		{
			if (mcMPU.IsWaiting() && !IsInterrupting())
			{
				//WAI: nothing happens before the chunk's end.
				mcMPU.Idle(muiChunkEnd - mcMPU.NumCycles());
				break;
			}
			bStepped = StepMPU();
		}
		while (bStepped && (mcMPU.NumCycles() < muiChunkEnd));
		CatchUpDevices();
		mcMPU.SetIRQ(IsInterrupting());
	}
	return mcMPU.NumCycles() - uiStart;
}


//////////////////////////////////////////////////////////////////////////
//
// One instruction, or a cycle of waiting for an interrupt, for a debugger.
// False at a breakpoint, after a watched access or if it stopped.
//
//////////////////////////////////////////////////////////////////////////
bool CSFT::Step(void)
{
	bool	bStepped;

	CatchUpDevices();
	DevicesChanged();
	bStepped = StepMPU();
	CatchUpDevices();
	DevicesChanged();
	return bStepped;
}


//////////////////////////////////////////////////////////////////////////
//
// The processor's step, counted unless it was a cycle of waiting or it
// stayed at a breakpoint.
//
//////////////////////////////////////////////////////////////////////////
bool CSFT::StepMPU(void)
{
	bool	bWaiting;
	bool	bStepped;
	uint8*	puiOpcode;

	bWaiting = mcMPU.IsWaiting();
	if (mpcProfiler)
	{
		puiOpcode = MemoryAt(mcMPU.GetProgramAddress());
		bStepped = StepW65C816Profiled(&mcMPU, puiOpcode ? *puiOpcode : SFT_OPEN_BUS, mpcProfiler);
	}
	else
	{
		bStepped = mcMPU.Step();
	}
	if (!bWaiting && !mcMPU.IsAtBreakpoint())
	{
		muiInstructions++;
	}
	return bStepped;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CSFT::SetProfiler(CDebugProfiler* pcProfiler)
{
	mpcProfiler = pcProfiler;
}


CFastW65C816* CSFT::GetMPU(void) { return &mcMPU; }
CSFTVideo* CSFT::GetVideo(void) { return &mcVideo; }
CSFTSerial* CSFT::GetSerial(void) { return &mcSerial; }
CSFTKeyboard* CSFT::GetKeyboard(void) { return &mcKeyboard; }
CSFTPads* CSFT::GetPads(void) { return &mcPads; }
CSFTSDCard* CSFT::GetCard(void) { return mcSPI.GetCard(); }
bool CSFT::IsLEDOn(void) const { return (muiControl & SFT_IO_CONTROL_LED) != 0; }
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
	mcSerial.CatchUp(GetTicks());
}


//////////////////////////////////////////////////////////////////////////
//
// The next cycle one of the devices does something by itself.
//
//////////////////////////////////////////////////////////////////////////
uint64 CSFT::NextDeviceEvent(void)
{
	uint64	uiVideo;
	uint64	uiSerial;

	uiVideo = mcVideo.NextEvent();
	uiSerial = TickToCycle(mcSerial.NextEvent());
	return (uiVideo < uiSerial) ? uiVideo : uiSerial;
}


//////////////////////////////////////////////////////////////////////////
//
// The first cycle at or after uiTick, which isn't in the past, at the clock
// the processor has now.  If the program changes its clock on the way the
// chunk is cut again (DevicesChanged).
//
//////////////////////////////////////////////////////////////////////////
uint64 CSFT::TickToCycle(uint64 uiTick) const
{
	uint64	uiTicks;

	uiTicks = uiTick - GetTicks();
	if (!mcVideo.IsFast())
	{
		uiTicks = uiTicks / SFT_SLOW_CYCLE_TICKS + uiTicks % SFT_SLOW_CYCLE_TICKS;
	}
	return (uiTicks > 0xFFFFFFFFFFFFFFFFULL - mcMPU.NumCycles()) ? 0xFFFFFFFFFFFFFFFFULL : mcMPU.NumCycles() + uiTicks;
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


//////////////////////////////////////////////////////////////////////////
//
// The processor's /IRQ: the video's timer.  The serial chip's line is
// thought to be connected, but its interrupts didn't work on the board
// (EmulatorPlan.txt Q5), so a program has to poll it.
//
//////////////////////////////////////////////////////////////////////////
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
	case SFT_SERIAL:
		return ReadSerial(uiAddress);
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
	case SFT_SERIAL:
		CatchUpDevices();
		mcSerial.Write(uiAddress, uiValue, GetTicks());
		DevicesChanged();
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
// Reading its status lets go of its interrupt, which the processor never
// sees (IsInterrupting).
//
//////////////////////////////////////////////////////////////////////////
uint8 CSFT::ReadSerial(uint32 uiRegister)
{
	uint8	uiValue;

	CatchUpDevices();
	uiValue = mcSerial.Read(uiRegister);
	DevicesChanged();
	return uiValue;
}


//////////////////////////////////////////////////////////////////////////
//
// The registers at $380000.  Reading the keyboard takes the key.
//
//////////////////////////////////////////////////////////////////////////
uint8 CSFT::ReadIO(uint32 uiRegister)
{
	switch (uiRegister)
	{
	case SFT_IO_SPI_DATA:
		return mcSPI.Read(mcMPU.NumCycles());
	case SFT_IO_PAD_LOW:
		return (uint8)mcPads.Read(mcMPU.NumCycles());
	case SFT_IO_PAD_HIGH:
		return (uint8)(mcPads.Read(mcMPU.NumCycles()) >> 8);
	case SFT_IO_CONTROL:
		return ReadControl();
	case SFT_IO_KEYBOARD:
		return mcKeyboard.Read(GetTicks());
	default:
		return SFT_OPEN_BUS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFT::WriteIO(uint32 uiRegister, uint8 uiValue)
{
	switch (uiRegister)
	{
	case SFT_IO_SWAP:
		SetSwapped((uiValue & SFT_IO_SWAP_ON) != 0);
		break;
	case SFT_IO_SPI_DATA:
		mcSPI.Load(uiValue, mcMPU.NumCycles());
		break;
	case SFT_IO_SPI_START:
		mcSPI.Start(mcMPU.NumCycles());
		break;
	case SFT_IO_CONTROL:
		WriteControl(uiValue);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CSFT::ReadControl(void)
{
	uint8	uiValue;

	uiValue = muiControl;
	uiValue |= mcSPI.IsDone(mcMPU.NumCycles()) ? SFT_IO_CONTROL_DONE : 0;
	uiValue |= mcSPI.GetCard()->HasCard() ? 0 : SFT_IO_CONTROL_NO_CARD;
	return uiValue;
}


//////////////////////////////////////////////////////////////////////////
//
// 0 at a reset.
//
//////////////////////////////////////////////////////////////////////////
void CSFT::WriteControl(uint8 uiValue)
{
	muiControl = uiValue & SFT_IO_CONTROL_WRITTEN;
	mcSPI.Choose((muiControl & SFT_IO_CONTROL_CARD) != 0, muiControl & SFT_IO_CONTROL_CLOCK, mcMPU.NumCycles());
	mcPads.Choose((muiControl & SFT_IO_CONTROL_PAD_1) ? 0 : 1, mcMPU.NumCycles());
}
