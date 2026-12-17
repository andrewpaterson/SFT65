#include "EmulatorDebugLib/DebugProfiler.h"
#include "EmulatorDebugLib/W65C816DebugRegisters.h"
#include "SFT.h"
#include "SFTDebugTarget.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTDebugTarget::Init(CSFT* pcSFT)
{
	mpcSFT = pcSFT;
	mcDecoder.Init();
}


void CSFTDebugTarget::Kill(void)
{
	mcDecoder.Kill();
	mpcSFT = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSFTDebugTarget::GetProcessorName(void) const	{ return "W65C816"; }
size CSFTDebugTarget::NumAddressBits(void) const	{ return 24; }
EDebugAddressFormat CSFTDebugTarget::GetAddressFormat(void) const	{ return DAF_Bank; }
size CSFTDebugTarget::NumRegisters(void) const	{ return DW65C816R_NumRegisters; }
void CSFTDebugTarget::GetRegister(size uiRegister, SDebugRegister* psDest)	{ GetW65C816DebugRegister(uiRegister, psDest); }
uint64 CSFTDebugTarget::GetRegisterValue(size uiRegister)	{ return GetW65C816DebugRegisterValue(mpcSFT->GetMPU(), uiRegister); }
bool CSFTDebugTarget::SetRegisterValue(size uiRegister, uint64 uiValue)	{ return SetW65C816DebugRegisterValue(mpcSFT->GetMPU(), uiRegister, uiValue); }
uint32 CSFTDebugTarget::GetProgramAddress(void)	{ return mpcSFT->GetMPU()->GetProgramAddress(); }
void CSFTDebugTarget::SetProgramAddress(uint32 uiAddress)	{ mpcSFT->GetMPU()->TestSetProgramCounter((uint8)(uiAddress >> 16), (uint16)uiAddress); }
uint32 CSFTDebugTarget::GetStackPointer(void) const	{ return mpcSFT->GetMPU()->GetS(); }
CBreakpoints* CSFTDebugTarget::GetBreakpoints(void)	{ return mpcSFT->GetMPU()->GetBreakpoints(); }
bool CSFTDebugTarget::IsAtBreakpoint(void) const	{ return mpcSFT->GetMPU()->IsAtBreakpoint(); }
bool CSFTDebugTarget::IsStopped(void) const	{ return mpcSFT->GetMPU()->IsStopped(); }
CDataWatches* CSFTDebugTarget::GetSpaceWatches(size uiSpace)	{ return (uiSpace == 0) ? mpcSFT->GetMPU()->GetWatches() : NULL; }
void CSFTDebugTarget::WatchesChanged(void)	{ mpcSFT->GetMPU()->WatchesChanged(); }
const SDataWatchHit* CSFTDebugTarget::GetWatchHit(void) const	{ return mpcSFT->GetMPU()->GetWatchHit(); }
void CSFTDebugTarget::Run(uint64 uiBudget)	{ mpcSFT->Run(uiBudget); }
bool CSFTDebugTarget::Step(void)	{ return mpcSFT->Step(); }
void CSFTDebugTarget::Reset(void)	{ mpcSFT->Reset(); }
CDebugDecoder* CSFTDebugTarget::GetDecoder(void)	{ return &mcDecoder; }


//////////////////////////////////////////////////////////////////////////
//
// The board is all one space and process.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTDebugTarget::CanProfile(void) const	{ return true; }
void CSFTDebugTarget::SetProfilers(CDebugProfilers* pcProfilers)
{
	mpcSFT->SetProfiler(pcProfilers ? pcProfilers->Find(DEBUG_SPACE_ANY, DEBUG_PROCESS_ANY) : NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: the copy's direction is the function.
size CSFTDebugTarget::PeekMemory(uint32 uiAddress, void* pvDest, size uiSize)
{
	uint8*	puiMemory;
	size	i;

	for (i = 0; i < uiSize; i++)
	{
		puiMemory = mpcSFT->MemoryAt(uiAddress + (uint32)i);
		if (!puiMemory)
		{
			break;
		}
		((uint8*)pvDest)[i] = *puiMemory;
	}
	return i;
}


size CSFTDebugTarget::PokeMemory(uint32 uiAddress, void* pvSource, size uiSize)
{
	uint8*	puiMemory;
	size	i;

	for (i = 0; i < uiSize; i++)
	{
		puiMemory = mpcSFT->MemoryAt(uiAddress + (uint32)i);
		if (!puiMemory)
		{
			break;
		}
		*puiMemory = ((uint8*)pvSource)[i];
	}
	return i;
}
