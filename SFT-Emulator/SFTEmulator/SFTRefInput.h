#ifndef __SFT_REF_INPUT_H__
#define __SFT_REF_INPUT_H__
#include "BaseLib/Chars.h"
#include "InputLib/NativeInput.h"


class CWindow;


//SFTEmulatorRef's keyboard and mouse, which do what a script says: SFT_EMULATOR_INPUT's, so that a check can type, press the
//pads' keys and choose from the menus.  The script is words, each the milliseconds since the first update and what happens
//then, in the order of their times:
//
//	1000+41.1E		the key with that virtual key and scan code (hex) goes down, 1000-41.1E up; x at the end for an extended one
//	1000*40/16		the pointer is there in the window (SetWindow: the last made, so not after a dialog closes)
//	1000+m 1000-m	the mouse's left button goes down and up
class CSFTRefInput : public CNativeInput
{
protected:
	CChars		mszScript;
	size		muiNext;			//Where the next word is in it.
	int64		miStart;			//-1 until the first update.
	int			miKeyboard;			//The devices' IDs, -1 if they aren't described.
	int			miMouse;
	CWindow*	mpcWindow;

public:
	void	Init(const char* szScript);
	void	Kill(void) override;
	void	SetWindow(CWindow* pcWindow);

	void	AddDevicesTo(CInputDevices* pcDevices) override;
	void	Update(CInputDevices* pcDevices, uint32 uiSequence) override;

protected:
	int		AddDevice(CInputDevices* pcDevices, const char* szDescription);
	void	Do(const char* szWord, CInputDevices* pcDevices, uint32 uiSequence);
};


#endif // __SFT_REF_INPUT_H__
