#ifndef __SFT_DEBUG_TARGET_H__
#define __SFT_DEBUG_TARGET_H__
#include "EmulatorDebugLib/DebugTarget.h"
#include "EmulatorDebugLib/W65C816DebugDecoder.h"


class CSFT;


//The board for a debugger (EmulatorDebugLib's CEmulatorDebugger).  Memory is what the processor sees where it is now, so the
//ROM and RAM0 change places with the swap; the ROM can be written, for a debugger that loads its program.  The devices'
//registers aren't memory: reading one can change it.  Run's budget is the processor's cycles.
class CSFTDebugTarget : public CDebugTarget
{
protected:
	CSFT*					mpcSFT;
	CW65C816DebugDecoder	mcDecoder;

public:
	void			Init(CSFT* pcSFT);
	void			Kill(void);

	const char*		GetProcessorName(void) const override;
	size			NumAddressBits(void) const override;
	EDebugAddressFormat	GetAddressFormat(void) const override;
	size			NumRegisters(void) const override;
	void			GetRegister(size uiRegister, SDebugRegister* psDest) override;
	uint64			GetRegisterValue(size uiRegister) override;
	bool			SetRegisterValue(size uiRegister, uint64 uiValue) override;

	uint32			GetProgramAddress(void) override;
	void			SetProgramAddress(uint32 uiAddress) override;
	uint32			GetStackPointer(void) const override;

	CBreakpoints*	GetBreakpoints(void) override;
	bool			IsAtBreakpoint(void) const override;
	bool			IsStopped(void) const override;

	CDataWatches*			GetSpaceWatches(size uiSpace) override;
	void					WatchesChanged(void) override;
	const SDataWatchHit*	GetWatchHit(void) const override;

	void			Run(uint64 uiBudget) override;
	bool			Step(void) override;
	void			Reset(void) override;

	bool			CanProfile(void) const override;
	void			SetProfilers(CDebugProfilers* pcProfilers) override;

	size			PeekMemory(uint32 uiAddress, void* pvDest, size uiSize) override;
	size			PokeMemory(uint32 uiAddress, void* pvSource, size uiSize) override;
	CDebugDecoder*	GetDecoder(void) override;
};


#endif // __SFT_DEBUG_TARGET_H__
