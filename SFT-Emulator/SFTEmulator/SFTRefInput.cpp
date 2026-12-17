#include <stdlib.h>
#include <string.h>
#include "BaseLib/Timer.h"
#include "BaseLib/Logger.h"
#include "InputLib/InputDevices.h"
#include "WindowLib/Window.h"
#include "SFTRefInput.h"


#define SFT_REF_KEY_UP			0x01
#define SFT_REF_KEY_EXTENDED	0x02
#define SFT_REF_MOUSE_DOWN		0x01
#define SFT_REF_MOUSE_UP		0x02


//As Windows' raw input gives them, which WinInputLib's XML describes (X11Lib's X11Input.h has the same).
struct SSFTRefKeyboardEvent
{
	uint16	usMakeCode;
	uint16	usFlags;
	uint16	usReserved;
	uint16	usVKey;
	uint32	uiMessage;
	uint32	uiExtraInformation;
};


struct SSFTRefMouseEvent
{
	uint16	usFlags;
	uint16	usPadding;
	uint16	usButtonFlags;
	int16	sButtonData;
	uint32	ulRawButtons;
	int32	lLastX;
	int32	lLastY;
	uint32	ulExtraInformation;
};


//////////////////////////////////////////////////////////////////////////
//
// szScript is NULL for nothing ever pressed.
//
//////////////////////////////////////////////////////////////////////////
void CSFTRefInput::Init(const char* szScript)
{
	mszScript.Init(szScript ? szScript : "");
	muiNext = 0;
	miStart = -1;
	miKeyboard = -1;
	miMouse = -1;
	mpcWindow = NULL;
}


void CSFTRefInput::Kill(void)
{
	mszScript.Kill();
}


void CSFTRefInput::SetWindow(CWindow* pcWindow) { mpcWindow = pcWindow; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTRefInput::AddDevicesTo(CInputDevices* pcDevices)
{
	miKeyboard = AddDevice(pcDevices, "WinRAW Keyboard: Standard 104 Button Keyboard");
	miMouse = AddDevice(pcDevices, "WinRAW Mouse: Standard 5 Button Mouse");
}


//noinspection NearDuplicate: CWinRefInput presses nothing, so it doesn't keep the devices' IDs.
int CSFTRefInput::AddDevice(CInputDevices* pcDevices, const char* szDescription)
{
	CInputDeviceDesc*	pcDesc;
	CInputDevice*		pcDevice;

	pcDesc = pcDevices->GetDescription(szDescription);
	if (pcDesc == NULL)
	{
		gcLogger.Error2(__METHOD__, " [", szDescription, "] has not been described.  Has WinInputLib's XML been read?", NULL);
		return -1;
	}
	pcDevice = pcDevices->CreateDevice(pcDesc);
	pcDevice->GenerateRestState();
	return pcDevice->GetDeviceID();
}


//////////////////////////////////////////////////////////////////////////
//
// The next word that is due.  One an update, so that what happens first is
// seen first.
//
//////////////////////////////////////////////////////////////////////////
void CSFTRefInput::Update(CInputDevices* pcDevices, uint32 uiSequence)
{
	const char*	szWord;
	char*		szWhat;
	int64		iTime;

	if (miStart < 0)
	{
		miStart = GetDebugTickCount();
	}
	while (mszScript.Text()[muiNext] == ' ')
	{
		muiNext++;
	}
	szWord = mszScript.Text() + muiNext;
	iTime = strtol(szWord, &szWhat, 10);
	if ((*szWord != 0) && (GetDebugTickCount() - miStart >= iTime))
	{
		Do(szWhat, pcDevices, uiSequence);
		muiNext += strcspn(szWord, " ");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A word without its time.
//
//////////////////////////////////////////////////////////////////////////
void CSFTRefInput::Do(const char* szWord, CInputDevices* pcDevices, uint32 uiSequence)
{
	SSFTRefKeyboardEvent	sKey;
	SSFTRefMouseEvent		sMouse;
	char*					szRest;
	int						x;
	int						y;
	bool					bDown;

	memset(&sKey, 0, sizeof(sKey));
	memset(&sMouse, 0, sizeof(sMouse));
	bDown = (szWord[0] == '+');
	if (szWord[0] == '*')
	{
		x = strtol(szWord + 1, &szRest, 10);
		y = strtol(szRest + 1, &szRest, 10);
		if (mpcWindow)
		{
			mpcWindow->PointerMoved(x, y);
		}
		return;
	}
	if (szWord[1] == 'm')
	{
		sMouse.usButtonFlags = bDown ? SFT_REF_MOUSE_DOWN : SFT_REF_MOUSE_UP;
		if (miMouse >= 0)
		{
			pcDevices->GetDevice(miMouse)->Process(&sMouse, uiSequence);
		}
		return;
	}
	sKey.usVKey = (uint16)strtol(szWord + 1, &szRest, 16);
	sKey.usMakeCode = (uint16)strtol(szRest + 1, &szRest, 16);
	sKey.usFlags = (uint16)((bDown ? 0 : SFT_REF_KEY_UP) | ((*szRest == 'x') ? SFT_REF_KEY_EXTENDED : 0));
	if (miKeyboard >= 0)
	{
		pcDevices->GetDevice(miKeyboard)->Process(&sKey, uiSequence);
	}
}
