#ifndef __SFT_EMULATOR_RUNNER_H__
#define __SFT_EMULATOR_RUNNER_H__
#include "EmulatorLib/EmulatorRunner.h"


class CSFT;


//Runs the board on a thread of its own (CEmulatorRunner: Pause before touching the board, and Resume).  Its time is in the
//board's ticks (CSFT::GetTicks), so it keeps real time whichever clock the program chooses.
class CSFTEmulatorRunner : public CEmulatorRunner
{
protected:
	CSFT*	mpcSFT;

public:
	void	Init(CSFT* pcSFT, CEmulatorDebugger* pcDebugger);
	void	Kill(void);

protected:
	uint64	GetClockRate(void) override;
	uint64	NumTicks(void) override;
	void	RunMachine(uint64 uiCycles) override;
	void	ResetMachine(void) override;
	bool	IsStopped(void) override;
	uint64	TicksToCycles(uint64 uiTicks) override;
};


#endif // __SFT_EMULATOR_RUNNER_H__
