#ifdef _WIN32
#include <windows.h>
#include "BaseLib/LeakDetector.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "InputLib/Input.h"
#include "WinGdiLib/WinGDIWindowFactory.h"
#include "WinWaveoutLib/WinWaveoutSoundFactory.h"
#include "WinInputLib/WinInput.h"
#include "VulkanWindowLib/VulkanWinGDIWindowFactory.h"
#include "SFTEmulator.h"


//////////////////////////////////////////////////////////////////////////
//
// The emulator on Windows: Windows' windows, raw input and waveOut sound.
// The windows are drawn with Vulkan and presented through a swapchain
// (CommonLibraries' WindowLib/Vulkan.txt), if there's a device that can;
// otherwise, and with --gdi, GDI.
//
//////////////////////////////////////////////////////////////////////////
int PASCAL WinMain(HINSTANCE hInstance,	HINSTANCE hPrevInstance, LPTSTR lpCmdLine, int nCmdShow)
{
	BreakOnAllocation(0);

	gcLogger.Init();
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();

	bool	bResult;
	bool	bVulkan;
	int		i;

	bVulkan = true;
	for (i = 1; i < __argc; i++)
	{
		if (StringCompare(__argv[i], SFT_EMULATOR_ARGUMENT_GDI) == 0)
		{
			bVulkan = false;
		}
	}

	{
		Ptr<CWinGDIWindowFactory>		pNativeFactory;
		Ptr<CWinWaveoutSoundFactory>	pSoundFactory;
		CWinInput						cWinInput;

		//Both rooted while the emulator runs.  Its windows and mixer hold them too, so they're freed after the last of those.
		pNativeFactory = CreateVulkanOrGDIWindowFactory(bVulkan, &gcMemoryAllocator, hInstance, hPrevInstance, nCmdShow, "SFTEmulator");
		ORoot()->Add(pNativeFactory);
		pSoundFactory = OMallocHeldByRoot<CWinWaveoutSoundFactory>(&gcMemoryAllocator);

		//The emulator's input reads the devices from the XML, then adds these.
		cWinInput.Init(NULL, false);
		pNativeFactory->SetRawInput(WinRawInputCallback, cWinInput.GetRaw());

		bResult = SFTEmulatorRun(&pNativeFactory, &pSoundFactory, &cWinInput, "../../../CommonLibraries/Libraries/WinInputLib/xml", __argc, __argv);

		pNativeFactory->SetRawInput(NULL, NULL);
		cWinInput.Kill();
		ORoot()->Remove(pSoundFactory);
		pSoundFactory = NULL;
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

	LeakDetection();

	return bResult ? 0 : 1;
}


#endif // _WIN32

