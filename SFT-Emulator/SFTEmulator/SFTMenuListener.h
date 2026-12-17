#ifndef __SFT_MENU_LISTENER_H__
#define __SFT_MENU_LISTENER_H__
#include "WindowLib/Window.h"
#include "WindowLib/MenuBar.h"
#include "EmulatorLib/SNESControllers.h"


class CSFTEmulatorApp;
class CSFTEmulatorRunner;
class CSNESKeys;


//The menu bar's menus.  Reset is the board's reset button, which the runner does between the board's runs.  The items
//ending in dots have the app show their dialogs at the next tick: a dialog can't be shown from input.  Save Card and Remove
//Card are greyed without a card (ShowCard).  Each pad's menu has the mappings of the host's keys it can be given, the one it
//has ticked (ShowMappings, again when they change).  Exit stops the window's ticks, which closes it.  MenuItemClicked is on
//the menu bar's item click event.  The window holds the menus; the listener only points to their items.
class CSFTMenuListener
{
protected:
	CWindow*			mpcWindow;
	CSFTEmulatorApp*	mpcApp;
	CSFTEmulatorRunner*	mpcRunner;
	CMenuItem*			mpcOpenROM;
	CMenuItem*			mpcReset;
	CMenuItem*			mpcInsertCard;
	CMenuItem*			mpcSaveCard;
	CMenuItem*			mpcRemoveCard;
	CMenuItem*			mpcExit;
	CMenuContainer*		mapcPads[SNES_CONTROLLERS];		//An item for each of mpcKeys's mappings, in their order.
	CMenuItem*			mpcKeyMappings;
	CSNESKeys*			mpcKeys;

public:
	void	Init(Ptr<CWindow> pWindow, Ptr<CMenuBar> pMenuBar, CSFTEmulatorApp* pcApp, CSFTEmulatorRunner* pcRunner, CSNESKeys* pcKeys);
	void	Kill(void);

	void	MenuItemClicked(CMenuItem* pcItem);
	void	ShowMappings(void);
	void	ShowCard(bool bCard);

protected:
	void	PadItemClicked(CMenuItem* pcItem);
};


#endif // __SFT_MENU_LISTENER_H__
