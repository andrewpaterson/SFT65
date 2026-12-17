#ifndef __SFT_EMULATOR_TICK_H__
#define __SFT_EMULATOR_TICK_H__
#include "WindowLib/WindowTick.h"
#include "EmulatorLib/EmulatorScreenDraw.h"


class CSFTEmulatorRunner;


//The board runs on CSFTEmulatorRunner's thread, not in the ticks, so that it keeps running while a dialog is shown over the
//window, which stops them.  The tick takes the board's new frames for the screen, and stops the window when the runner has
//finished, as the debugger said to close, and after SFT_EMULATOR_SECONDS.
class CSFTEmulatorTick : public CWindowTick
{
CONSTRUCTABLE(CSFTEmulatorTick);
DESTRUCTABLE(CSFTEmulatorTick);
protected:
	CSFTEmulatorRunner*			mpcRunner;
	Ptr<CEmulatorScreenDraw>	mpScreen;
	int64						miStopTime;		//SFT_EMULATOR_SECONDS (environment): the window stops after it, or -1.

public:
	void	Init(CSFTEmulatorRunner* pcRunner, Ptr<CEmulatorScreenDraw> pScreen);
	void	Class(void) override;
	void	Free(void) override;
	void	Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override;
};


#endif // __SFT_EMULATOR_TICK_H__
