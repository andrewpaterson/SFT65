#include "BaseLib/StringHelper.h"
#include "SFT.h"
#include "SFTKeyboard.h"


#define SFT_KEY_CAPS_LOCK	0xFF		//In the table below: the key changes Caps Lock and sends nothing.


//A US keyboard, Num Lock on.  The keys that aren't here send nothing.
static const SSFTKey gasSFTKeys[] =
{
	{ "Escape", 0x1B, 0x1B }, { "Backspace", 0x08, 0x08 }, { "Tab", 0x09, 0x09 }, { "Enter", 0x0D, 0x0D }, { "Space", ' ', ' ' },
	{ "Delete", 0x7F, 0x7F }, { "Caps Lock", SFT_KEY_CAPS_LOCK, SFT_KEY_CAPS_LOCK },
	{ "`", '`', '~' }, { "1", '1', '!' }, { "2", '2', '@' }, { "3", '3', '#' }, { "4", '4', '$' }, { "5", '5', '%' },
	{ "6", '6', '^' }, { "7", '7', '&' }, { "8", '8', '*' }, { "9", '9', '(' }, { "0", '0', ')' }, { "-", '-', '_' }, { "=", '=', '+' },
	{ "[", '[', '{' }, { "]", ']', '}' }, { "\\", '\\', '|' }, { ";", ';', ':' }, { "'", '\'', '"' },
	{ ",", ',', '<' }, { ".", '.', '>' }, { "/", '/', '?' },
	{ "A", 'a', 'A' }, { "B", 'b', 'B' }, { "C", 'c', 'C' }, { "D", 'd', 'D' }, { "E", 'e', 'E' }, { "F", 'f', 'F' }, { "G", 'g', 'G' },
	{ "H", 'h', 'H' }, { "I", 'i', 'I' }, { "J", 'j', 'J' }, { "K", 'k', 'K' }, { "L", 'l', 'L' }, { "M", 'm', 'M' }, { "N", 'n', 'N' },
	{ "O", 'o', 'O' }, { "P", 'p', 'P' }, { "Q", 'q', 'Q' }, { "R", 'r', 'R' }, { "S", 's', 'S' }, { "T", 't', 'T' }, { "U", 'u', 'U' },
	{ "V", 'v', 'V' }, { "W", 'w', 'W' }, { "X", 'x', 'X' }, { "Y", 'y', 'Y' }, { "Z", 'z', 'Z' },
	{ "Numpad 0", '0', '0' }, { "Numpad 1", '1', '1' }, { "Numpad 2", '2', '2' }, { "Numpad 3", '3', '3' }, { "Numpad 4", '4', '4' },
	{ "Numpad 5", '5', '5' }, { "Numpad 6", '6', '6' }, { "Numpad 7", '7', '7' }, { "Numpad 8", '8', '8' }, { "Numpad 9", '9', '9' },
	{ "Numpad /", '/', '/' }, { "Numpad *", '*', '*' }, { "Numpad -", '-', '-' }, { "Numpad +", '+', '+' }, { "Numpad .", '.', '.' },
	{ "Numpad Enter", 0x0D, 0x0D },
};


struct SSFTModifier
{
	const char*	szName;
	uint8		uiModifier;
};

static const SSFTModifier gasSFTModifiers[] =
{
	{ "Left Shift", SFT_KEYBOARD_SHIFT }, { "Right Shift", SFT_KEYBOARD_SHIFT },
	{ "Left Control", SFT_KEYBOARD_CONTROL }, { "Right Control", SFT_KEYBOARD_CONTROL },
	{ "Left Alt", SFT_KEYBOARD_ALT }, { "Right Alt", SFT_KEYBOARD_ALT },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::Init(void)
{
	mcEventsMutex.Init();
	mcEvents.Init();
	mcBytes.Init();
	muiModifiers = 0;
	mbCapsLock = false;
	mpsHeld = NULL;
	muiRepeat = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::Kill(void)
{
	mcBytes.Kill();
	mcEvents.Kill();
	mcEventsMutex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The bytes waiting are lost.  The keys that are held still are.
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::Reset(void)
{
	TakeEvents(0);
	mcBytes.ReInit();
	mbCapsLock = false;
	mpsHeld = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// One of the host's keys going down or up, on any thread.  False if the
// board's keyboard sends nothing for it.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTKeyboard::Key(const char* szName, bool bDown)
{
	SSFTKeyEvent	sEvent;
	size			i;

	sEvent.psKey = NULL;
	sEvent.uiModifier = 0;
	sEvent.bDown = bDown;
	for (i = 0; i < sizeof(gasSFTModifiers) / sizeof(SSFTModifier); i++)
	{
		if (StringCompare(szName, gasSFTModifiers[i].szName) == 0)
		{
			sEvent.uiModifier = gasSFTModifiers[i].uiModifier;
		}
	}
	for (i = 0; i < sizeof(gasSFTKeys) / sizeof(SSFTKey); i++)
	{
		if (StringCompare(szName, gasSFTKeys[i].szName) == 0)
		{
			sEvent.psKey = &gasSFTKeys[i];
		}
	}
	if (!sEvent.psKey && (sEvent.uiModifier == 0))
	{
		return false;
	}
	mcEventsMutex.Lock();
	mcEvents.Push(&sEvent);
	mcEventsMutex.Unlock();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The next byte, which is then gone, or SFT_KEYBOARD_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint8 CSFTKeyboard::Read(uint64 uiTick)
{
	uint8	uiByte;

	TakeEvents(uiTick);
	while (mpsHeld && (muiRepeat <= uiTick))
	{
		SendKey(mpsHeld);
		muiRepeat += SFT_KEYBOARD_REPEAT_PERIOD;
		if (mcBytes.NumElements() >= SFT_KEYBOARD_WAITING)
		{
			//Nobody has read for a while: the ones between are lost.
			muiRepeat = uiTick + SFT_KEYBOARD_REPEAT_PERIOD;
		}
	}
	return mcBytes.Pop(&uiByte) ? uiByte : SFT_KEYBOARD_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The host's keys since the last time.
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::TakeEvents(uint64 uiTick)
{
	SSFTKeyEvent	sEvent;
	bool			bEvent;

	do
	{
		mcEventsMutex.Lock();
		bEvent = mcEvents.Pop(&sEvent);
		mcEventsMutex.Unlock();
		if (bEvent)
		{
			Event(&sEvent, uiTick);
		}
	}
	while (bEvent);
}


//////////////////////////////////////////////////////////////////////////
//
// The host repeats its keys too, which the board's keyboard does by
// itself.
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::Event(const SSFTKeyEvent* psEvent, uint64 uiTick)
{
	uint8	uiModifiers;

	if (!psEvent->psKey)
	{
		uiModifiers = psEvent->bDown ? (muiModifiers | psEvent->uiModifier) : (muiModifiers & ~psEvent->uiModifier);
		if (uiModifiers != muiModifiers)
		{
			muiModifiers = uiModifiers;
			Send(SFT_KEYBOARD_MODIFIERS | muiModifiers);
		}
	}
	else if (!psEvent->bDown)
	{
		if (mpsHeld == psEvent->psKey)
		{
			mpsHeld = NULL;
		}
	}
	else if (mpsHeld != psEvent->psKey)
	{
		if (psEvent->psKey->uiCharacter == SFT_KEY_CAPS_LOCK)
		{
			mbCapsLock = !mbCapsLock;
		}
		mpsHeld = psEvent->psKey;
		muiRepeat = uiTick + SFT_KEYBOARD_REPEAT_DELAY;
		SendKey(mpsHeld);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a key types with the modifiers held: Control and a letter is 1 to
// 26, and Caps Lock is for the letters.
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::SendKey(const SSFTKey* psKey)
{
	bool	bLetter;
	bool	bShift;

	if (psKey->uiCharacter == SFT_KEY_CAPS_LOCK)
	{
		return;
	}
	//noinspection HelperBypassed: the islower it finds is Libc65's, for the programs the board runs.
	bLetter = (psKey->uiCharacter >= 'a') && (psKey->uiCharacter <= 'z');
	bShift = (muiModifiers & SFT_KEYBOARD_SHIFT) != 0;
	if (bLetter && (muiModifiers & SFT_KEYBOARD_CONTROL))
	{
		Send((uint8)(psKey->uiCharacter - 'a' + 1));
		return;
	}
	if (bLetter && mbCapsLock)
	{
		bShift = !bShift;
	}
	Send(bShift ? psKey->uiShifted : psKey->uiCharacter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::Send(uint8 uiByte)
{
	if (mcBytes.NumElements() < SFT_KEYBOARD_WAITING)
	{
		*mcBytes.Push() = uiByte;
	}
}
