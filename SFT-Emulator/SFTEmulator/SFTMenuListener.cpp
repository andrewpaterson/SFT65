#include "SFTEmulator.h"
#include "SFTMenuListener.h"


//////////////////////////////////////////////////////////////////////////
//
// Adds the menus to pMenuBar.
//
//////////////////////////////////////////////////////////////////////////
void CSFTMenuListener::Init(Ptr<CWindow> pWindow, Ptr<CMenuBar> pMenuBar, CSFTEmulatorApp* pcApp, CSFTEmulatorRunner* pcRunner)
{
	Ptr<CMenuContainer>	pFile;

	mpcWindow = &pWindow;
	mpcApp = pcApp;
	mpcRunner = pcRunner;
	pFile = pMenuBar->CreateMenu("File");
	mpcOpenROM = &pFile->AddItem("Open ROM...");
	mpcReset = &pFile->AddItem("Reset");
	pFile->AddSeparator();
	mpcExit = &pFile->AddItem("Exit");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTMenuListener::Kill(void)
{
	mpcExit = NULL;
	mpcReset = NULL;
	mpcOpenROM = NULL;
	mpcRunner = NULL;
	mpcApp = NULL;
	mpcWindow = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Called between the window's ticks.
//
//////////////////////////////////////////////////////////////////////////
void CSFTMenuListener::MenuItemClicked(CMenuItem* pcItem)
{
	if (mpcOpenROM == pcItem)
	{
		mpcWindow->Post(mpcApp, &CSFTEmulatorApp::ShowOpenROM);
	}
	else if (mpcReset == pcItem)
	{
		mpcRunner->Reset();
	}
	else if (mpcExit == pcItem)
	{
		mpcWindow->Stop();
	}
}
