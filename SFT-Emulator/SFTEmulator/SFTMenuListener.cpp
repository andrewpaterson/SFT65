#include <stdio.h>
#include "EmulatorLib/SNESKeys.h"
#include "SFTEmulator.h"
#include "SFTMenuListener.h"


//////////////////////////////////////////////////////////////////////////
//
// Adds the menus to pMenuBar.
//
//////////////////////////////////////////////////////////////////////////
void CSFTMenuListener::Init(Ptr<CWindow> pWindow, Ptr<CMenuBar> pMenuBar, CSFTEmulatorApp* pcApp, CSFTEmulatorRunner* pcRunner, CSNESKeys* pcKeys)
{
	Ptr<CMenuContainer>	pFile;
	Ptr<CMenuContainer>	pControllers;
	char				szPad[16];
	int					i;

	mpcWindow = &pWindow;
	mpcApp = pcApp;
	mpcRunner = pcRunner;
	mpcKeys = pcKeys;
	pFile = pMenuBar->CreateMenu("File");
	mpcOpenROM = &pFile->AddItem("Open ROM...");
	mpcReset = &pFile->AddItem("Reset");
	pFile->AddSeparator();
	mpcExit = &pFile->AddItem("Exit");
	pControllers = pMenuBar->CreateMenu("Controllers");
	for (i = 0; i < SNES_CONTROLLERS; i++)
	{
		snprintf(szPad, sizeof(szPad), "Pad %d", i + 1);
		mapcPads[i] = &pControllers->AddSubMenu(szPad);
	}
	pControllers->AddSeparator();
	mpcKeyMappings = &pControllers->AddItem("Key Mappings...");
	ShowMappings();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTMenuListener::Kill(void)
{
	int	i;

	mpcKeyMappings = NULL;
	for (i = 0; i < SNES_CONTROLLERS; i++)
	{
		mapcPads[i] = NULL;
	}
	mpcKeys = NULL;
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
	else if (mpcKeyMappings == pcItem)
	{
		mpcWindow->Post(mpcApp, &CSFTEmulatorApp::ShowKeyMappings);
	}
	else if (mpcExit == pcItem)
	{
		mpcWindow->Stop();
	}
	else
	{
		PadItemClicked(pcItem);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If it's in a pad's menu the pad has that mapping.
//
//////////////////////////////////////////////////////////////////////////
void CSFTMenuListener::PadItemClicked(CMenuItem* pcItem)
{
	size	uiMapping;
	size	ui;
	int		i;

	for (i = 0; i < SNES_CONTROLLERS; i++)
	{
		uiMapping = mapcPads[i]->NumItems();
		for (ui = 0; ui < mapcPads[i]->NumItems(); ui++)
		{
			if (&mapcPads[i]->GetItem(ui) == pcItem)
			{
				uiMapping = ui;
			}
		}
		if (uiMapping < mapcPads[i]->NumItems())
		{
			mpcKeys->SetController(i, uiMapping);
			for (ui = 0; ui < mapcPads[i]->NumItems(); ui++)
			{
				mapcPads[i]->GetItem(ui)->SetChecked(ui == uiMapping);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pads' menus again, with the mappings as they are now.  Not from one
// of their items' clicks: it would be freed.
//
//////////////////////////////////////////////////////////////////////////
void CSFTMenuListener::ShowMappings(void)
{
	size	ui;
	int		i;

	for (i = 0; i < SNES_CONTROLLERS; i++)
	{
		mapcPads[i]->RemoveAllItems();
		for (ui = 0; ui < mpcKeys->NumMappings(); ui++)
		{
			mapcPads[i]->AddItem(mpcKeys->GetName(ui))->SetChecked(ui == mpcKeys->GetController(i));
		}
	}
}
