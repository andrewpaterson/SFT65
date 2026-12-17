#ifndef __SFT_EMULATOR_TICK_H__
#define __SFT_EMULATOR_TICK_H__
#include "WindowLib/WindowTick.h"


class CSFTEmulatorApp;
class CSFTEmulatorRunner;


//The board runs on CSFTEmulatorRunner's thread, not in the ticks, so that it keeps running while a dialog is shown over the
//window, which stops them.  The tick does the app's own part (CSFTEmulatorApp::Tick), and stops the window when the runner has
//finished, as the debugger said to close, and after SFT_EMULATOR_SECONDS.
class CSFTEmulatorTick : public CWindowTick
{
CONSTRUCTABLE(CSFTEmulatorTick);
DESTRUCTABLE(CSFTEmulatorTick);
protected:
	CSFTEmulatorApp*	mpcApp;
	CSFTEmulatorRunner*	mpcRunner;
	int64				miStopTime;		//SFT_EMULATOR_SECONDS (environment): the window stops after it, or -1.

public:
	void	Init(CSFTEmulatorApp* pcApp, CSFTEmulatorRunner* pcRunner);
	void	Class(void) override;
	void	Free(void) override;
	void	Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override;
};


#endif // __SFT_EMULATOR_TICK_H__
