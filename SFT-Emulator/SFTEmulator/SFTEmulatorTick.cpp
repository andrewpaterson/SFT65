#include <stdlib.h>
#include "StandardLib/ClassDefines.h"
#include "WindowLib/Window.h"
#include "SFTEmulatorRunner.h"
#include "SFTEmulatorTick.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorTick::Init(CSFTEmulatorRunner* pcRunner, Ptr<CEmulatorScreenDraw> pScreen)
{
	PreInit();

	CWindowTick::Init();
	mpcRunner = pcRunner;
	mpScreen = pScreen;
	miStopTime = getenv("SFT_EMULATOR_SECONDS") ? (int64)atoi(getenv("SFT_EMULATOR_SECONDS")) * 1000 : -1;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorTick::Class(void)
{
	CWindowTick::Class();
	U_Pointer(mpcRunner);
	M_Pointer(mpScreen);
	U_Int64(miStopTime);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorTick::Free(void)
{
	CWindowTick::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorTick::Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds)
{
	if (mpcRunner->IsFinished() || ((miStopTime >= 0) && (iTotalTimeInMillieconds >= miStopTime)))
	{
		pWindow->Stop();
	}
	mpScreen->Update();
}
