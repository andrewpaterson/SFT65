#ifndef __SFT_MENU_LISTENER_H__
#define __SFT_MENU_LISTENER_H__
#include "WindowLib/Window.h"
#include "WindowLib/MenuBar.h"


class CSFTEmulatorApp;
class CSFTEmulatorRunner;


//The menu bar's menus.  Reset is the board's reset button, which the runner does between the board's runs.  Open ROM has
//the app show its dialog at the next tick: a dialog can't be shown from input.  Exit stops the window's ticks, which
//closes it.  MenuItemClicked is on the menu bar's item click event.  The window holds the menus; the listener only
//points to their items.
class CSFTMenuListener
{
protected:
	CWindow*			mpcWindow;
	CSFTEmulatorApp*	mpcApp;
	CSFTEmulatorRunner*	mpcRunner;
	CMenuItem*			mpcOpenROM;
	CMenuItem*			mpcReset;
	CMenuItem*			mpcExit;

public:
	void	Init(Ptr<CWindow> pWindow, Ptr<CMenuBar> pMenuBar, CSFTEmulatorApp* pcApp, CSFTEmulatorRunner* pcRunner);
	void	Kill(void);

	void	MenuItemClicked(CMenuItem* pcItem);
};


#endif // __SFT_MENU_LISTENER_H__
