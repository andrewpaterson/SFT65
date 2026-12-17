#include <stdlib.h>
#include "BaseLib/Logger.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "SFTEmulator.h"
#include "SFTRefInput.h"


//The window's size when the emulator hasn't one of its own.
#define SFT_REF_WINDOW_WIDTH	1280
#define SFT_REF_WINDOW_HEIGHT	800
#define SFT_REF_FRAME_INTERVAL	50


//Tells the input of each window it makes, for the pointer to move in.
class CSFTRefWindowFactory : public CWinRefWindowFactory
{
CONSTRUCTABLE(CSFTRefWindowFactory);
DESTRUCTABLE(CSFTRefWindowFactory);
public:
	CSFTRefInput*	mpcInput;

	void Init(CSFTRefInput* pcInput)
	{
		PreInit();
		CWinRefWindowFactory::Init(&gcMemoryAllocator, SFT_REF_WINDOW_WIDTH, SFT_REF_WINDOW_HEIGHT, getenv("SFT_EMULATOR_FRAMES"));
		mpcInput = pcInput;
		PostInit();
	}

	void Class(void) override
	{
		CWinRefWindowFactory::Class();
		U_Pointer(mpcInput);
	}

	CNativeWindow* CreateNativeWindow(CWindow* pcWindow) override
	{
		mpcInput->SetWindow(pcWindow);
		return CWinRefWindowFactory::CreateNativeWindow(pcWindow);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The emulator on WinRefLib's reference screen, drawn into memory with
// nothing on any display and no sound, for checks to run it in.  It takes
// the same arguments and SFT_EMULATOR_* variables as on screen, and is
// run from the SFTEmulator directory the same way.  Keys are
// pressed and the pointer moved only by SFT_EMULATOR_INPUT's script
// (CSFTRefInput).  SFT_EMULATOR_FRAMES names a folder for every
// SFT_REF_FRAME_INTERVALth picture of its window.
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	gcLogger.Init();
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();

	bool	bResult;

	{
		Ptr<CSFTRefWindowFactory>	pNativeFactory;
		CSFTRefInput				cRefInput;

		//Rooted while the emulator runs.  Its windows hold it too, so it's freed after the last of them.
		pNativeFactory = OMallocHeldByRoot<CSFTRefWindowFactory>(&cRefInput);
		pNativeFactory->SetFrameInterval(SFT_REF_FRAME_INTERVAL);
		cRefInput.Init(getenv("SFT_EMULATOR_INPUT"));
		bResult = SFTEmulatorRun(&pNativeFactory, NULL, &cRefInput, "../../../CommonLibraries/Libraries/WinInputLib/xml", argc, argv);
		cRefInput.Kill();
		ORoot()->Remove(pNativeFactory);
		pNativeFactory = NULL;
	}

	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();

	gcLogger.Kill();

	return bResult ? 0 : 1;
}
