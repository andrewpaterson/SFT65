#include "BaseLib/StringHelper.h"
#include "SFT.h"
#include "SFTKeyboard.h"


//A US keyboard's keys, by InputLib's names, and their scan codes in set 2.  Keys that aren't here send nothing.  A real
//keyboard also sends a Shift up or down around the grey keys while Num Lock or Shift is on; that isn't done here.
static const SSFTKey gasSFTKeys[] =
{
	{ "Escape", 0x76, SKS_Plain }, { "F1", 0x05, SKS_Plain }, { "F2", 0x06, SKS_Plain }, { "F3", 0x04, SKS_Plain },
	{ "F4", 0x0C, SKS_Plain }, { "F5", 0x03, SKS_Plain }, { "F6", 0x0B, SKS_Plain }, { "F7", 0x83, SKS_Plain },
	{ "F8", 0x0A, SKS_Plain }, { "F9", 0x01, SKS_Plain }, { "F10", 0x09, SKS_Plain }, { "F11", 0x78, SKS_Plain },
	{ "F12", 0x07, SKS_Plain }, { "Print Screen", 0x7C, SKS_PrintScreen }, { "Scroll Lock", 0x7E, SKS_Plain },
	{ "Pause/Break", 0x77, SKS_Pause },

	{ "`", 0x0E, SKS_Plain }, { "1", 0x16, SKS_Plain }, { "2", 0x1E, SKS_Plain }, { "3", 0x26, SKS_Plain },
	{ "4", 0x25, SKS_Plain }, { "5", 0x2E, SKS_Plain }, { "6", 0x36, SKS_Plain }, { "7", 0x3D, SKS_Plain },
	{ "8", 0x3E, SKS_Plain }, { "9", 0x46, SKS_Plain }, { "0", 0x45, SKS_Plain }, { "-", 0x4E, SKS_Plain },
	{ "=", 0x55, SKS_Plain }, { "Backspace", 0x66, SKS_Plain },

	{ "Tab", 0x0D, SKS_Plain }, { "Q", 0x15, SKS_Plain }, { "W", 0x1D, SKS_Plain }, { "E", 0x24, SKS_Plain },
	{ "R", 0x2D, SKS_Plain }, { "T", 0x2C, SKS_Plain }, { "Y", 0x35, SKS_Plain }, { "U", 0x3C, SKS_Plain },
	{ "I", 0x43, SKS_Plain }, { "O", 0x44, SKS_Plain }, { "P", 0x4D, SKS_Plain }, { "[", 0x54, SKS_Plain },
	{ "]", 0x5B, SKS_Plain }, { "\\", 0x5D, SKS_Plain },

	{ "Caps Lock", 0x58, SKS_Plain }, { "A", 0x1C, SKS_Plain }, { "S", 0x1B, SKS_Plain }, { "D", 0x23, SKS_Plain },
	{ "F", 0x2B, SKS_Plain }, { "G", 0x34, SKS_Plain }, { "H", 0x33, SKS_Plain }, { "J", 0x3B, SKS_Plain },
	{ "K", 0x42, SKS_Plain }, { "L", 0x4B, SKS_Plain }, { ";", 0x4C, SKS_Plain }, { "'", 0x52, SKS_Plain },
	{ "Enter", 0x5A, SKS_Plain },

	{ "Left Shift", 0x12, SKS_Plain }, { "Z", 0x1A, SKS_Plain }, { "X", 0x22, SKS_Plain }, { "C", 0x21, SKS_Plain },
	{ "V", 0x2A, SKS_Plain }, { "B", 0x32, SKS_Plain }, { "N", 0x31, SKS_Plain }, { "M", 0x3A, SKS_Plain },
	{ ",", 0x41, SKS_Plain }, { ".", 0x49, SKS_Plain }, { "/", 0x4A, SKS_Plain }, { "Right Shift", 0x59, SKS_Plain },

	{ "Left Control", 0x14, SKS_Plain }, { "Left Special", 0x1F, SKS_Extended }, { "Left Alt", 0x11, SKS_Plain },
	{ "Space", 0x29, SKS_Plain }, { "Right Alt", 0x11, SKS_Extended }, { "Right Special", 0x27, SKS_Extended },
	{ "Menu", 0x2F, SKS_Extended }, { "Right Control", 0x14, SKS_Extended },

	{ "Insert", 0x70, SKS_Extended }, { "Home", 0x6C, SKS_Extended }, { "Page Up", 0x7D, SKS_Extended },
	{ "Delete", 0x71, SKS_Extended }, { "End", 0x69, SKS_Extended }, { "Page Down", 0x7A, SKS_Extended },
	{ "Cursor Up", 0x75, SKS_Extended }, { "Cursor Left", 0x6B, SKS_Extended }, { "Cursor Down", 0x72, SKS_Extended },
	{ "Cursor Right", 0x74, SKS_Extended },

	{ "Num Lock", 0x77, SKS_Plain }, { "Numpad /", 0x4A, SKS_Extended }, { "Numpad *", 0x7C, SKS_Plain },
	{ "Numpad -", 0x7B, SKS_Plain }, { "Numpad 7", 0x6C, SKS_Plain }, { "Numpad 8", 0x75, SKS_Plain },
	{ "Numpad 9", 0x7D, SKS_Plain }, { "Numpad +", 0x79, SKS_Plain }, { "Numpad 4", 0x6B, SKS_Plain },
	{ "Numpad 5", 0x73, SKS_Plain }, { "Numpad 6", 0x74, SKS_Plain }, { "Numpad 1", 0x69, SKS_Plain },
	{ "Numpad 2", 0x72, SKS_Plain }, { "Numpad 3", 0x7A, SKS_Plain }, { "Numpad 0", 0x70, SKS_Plain },
	{ "Numpad .", 0x71, SKS_Plain }, { "Numpad Enter", 0x5A, SKS_Extended },
};


struct SSFTScanCode
{
	uint8	uiCode;
	uint8	uiSent;
};


//Andre's decoder's tables, in his order.  The letters A to Z, for Control, Alt and Escape: 128, 160 or 192 and the letter.
static const uint8 gauiSFTLetters[26] =
{
	0x1C, 0x32, 0x21, 0x23, 0x24, 0x2B, 0x34, 0x33, 0x43, 0x3B, 0x42, 0x4B, 0x3A,
	0x31, 0x44, 0x4D, 0x15, 0x2D, 0x1B, 0x2C, 0x3C, 0x2A, 0x1D, 0x22, 0x35, 0x1A,
};

//With Shift held: small letters, and the shifted symbols of a US keyboard.
static const SSFTScanCode gasSFTShifted[] =
{
	{ 0x1C, 'a' }, { 0x32, 'b' }, { 0x21, 'c' }, { 0x23, 'd' }, { 0x24, 'e' }, { 0x2B, 'f' }, { 0x34, 'g' }, { 0x33, 'h' },
	{ 0x43, 'i' }, { 0x3B, 'j' }, { 0x42, 'k' }, { 0x4B, 'l' }, { 0x3A, 'm' }, { 0x31, 'n' }, { 0x44, 'o' }, { 0x4D, 'p' },
	{ 0x15, 'q' }, { 0x2D, 'r' }, { 0x1B, 's' }, { 0x2C, 't' }, { 0x3C, 'u' }, { 0x2A, 'v' }, { 0x1D, 'w' }, { 0x22, 'x' },
	{ 0x35, 'y' }, { 0x1A, 'z' },
	{ 0x0E, '~' }, { 0x4E, '_' }, { 0x55, '+' }, { 0x5D, '|' }, { 0x54, '{' }, { 0x5B, '}' }, { 0x4C, ':' }, { 0x45, ')' },
	{ 0x16, '!' }, { 0x1E, '@' }, { 0x26, '#' }, { 0x25, '$' }, { 0x2E, '%' }, { 0x36, '^' }, { 0x3D, '&' }, { 0x3E, '*' },
	{ 0x46, '(' }, { 0x52, '"' }, { 0x41, '<' }, { 0x49, '>' }, { 0x4A, '?' },
};

//With nothing held: capital letters.  Escape, Control and Alt (0x76, 0x14, 0x11) are in Andre's table too, but are
//taken as held keys before it is looked in, so are never sent.
static const SSFTScanCode gasSFTPlain[] =
{
	{ 0x1C, 'A' }, { 0x32, 'B' }, { 0x21, 'C' }, { 0x23, 'D' }, { 0x24, 'E' }, { 0x2B, 'F' }, { 0x34, 'G' }, { 0x33, 'H' },
	{ 0x43, 'I' }, { 0x3B, 'J' }, { 0x42, 'K' }, { 0x4B, 'L' }, { 0x3A, 'M' }, { 0x31, 'N' }, { 0x44, 'O' }, { 0x4D, 'P' },
	{ 0x15, 'Q' }, { 0x2D, 'R' }, { 0x1B, 'S' }, { 0x2C, 'T' }, { 0x3C, 'U' }, { 0x2A, 'V' }, { 0x1D, 'W' }, { 0x22, 'X' },
	{ 0x35, 'Y' }, { 0x1A, 'Z' },
	{ 0x0E, '`' }, { 0x4E, '-' }, { 0x55, '=' }, { 0x5D, '\\' }, { 0x66, 0x08 }, { 0x29, ' ' }, { 0x0D, 0x09 },
	{ 0x58, SFT_KEYBOARD_CAPS_LOCK }, { 0x5A, 0x0D },
	{ 0x75, SFT_KEYBOARD_UP }, { 0x6B, SFT_KEYBOARD_LEFT }, { 0x72, SFT_KEYBOARD_DOWN }, { 0x74, SFT_KEYBOARD_RIGHT },
	{ 0x54, '[' }, { 0x5B, ']' }, { 0x4C, ';' }, { 0x45, '0' }, { 0x16, '1' }, { 0x1E, '2' }, { 0x26, '3' }, { 0x25, '4' },
	{ 0x2E, '5' }, { 0x36, '6' }, { 0x3D, '7' }, { 0x3E, '8' }, { 0x46, '9' }, { 0x52, '\'' }, { 0x41, ',' }, { 0x49, '.' },
	{ 0x4A, '/' },
	{ 0x05, SFT_KEYBOARD_F1 }, { 0x06, SFT_KEYBOARD_F1 + 1 }, { 0x04, SFT_KEYBOARD_F1 + 2 }, { 0x0C, SFT_KEYBOARD_F1 + 3 },
	{ 0x03, SFT_KEYBOARD_F1 + 4 }, { 0x0B, SFT_KEYBOARD_F1 + 5 }, { 0x83, SFT_KEYBOARD_F1 + 6 }, { 0x0A, SFT_KEYBOARD_F1 + 7 },
	{ 0x01, SFT_KEYBOARD_F1 + 8 }, { 0x09, SFT_KEYBOARD_F1 + 9 }, { 0x78, SFT_KEYBOARD_F1 + 10 }, { 0x07, SFT_KEYBOARD_F1 + 11 },
};


//////////////////////////////////////////////////////////////////////////
//
// What a table of Andre's gives for a scan code: 0 for nothing.
//
//////////////////////////////////////////////////////////////////////////
static uint8 SFTLookUp(const SSFTScanCode* pasTable, size iCount, uint8 uiCode)
{
	size	i;

	for (i = 0; i < iCount; i++)
	{
		if (pasTable[i].uiCode == uiCode)
		{
			return pasTable[i].uiSent;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// 128, 160 or 192 and the letter (A is 0), or 0 for a code that isn't a
// letter.
//
//////////////////////////////////////////////////////////////////////////
static uint8 SFTLetter(uint8 uiFirst, uint8 uiCode)
{
	size	i;

	for (i = 0; i < 26; i++)
	{
		if (gauiSFTLetters[i] == uiCode)
		{
			return (uint8)(uiFirst + i);
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::Init(void)
{
	mcEventsMutex.Init();
	mcEvents.Init();
	mcBytes.Init();
	mpsHeld = NULL;
	muiRepeat = 0;
	ResetDecoder();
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
// The microcontroller is reset with the processor (REV C): the bytes
// waiting are lost, and so is what it took to be held.  The keyboard isn't:
// a key held still repeats.
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::Reset(void)
{
	TakeEvents(0);
	mcBytes.ReInit();
	ResetDecoder();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::ResetDecoder(void)
{
	mbShift = false;
	mbControl = false;
	mbAlt = false;
	mbEscape = false;
	mbDropNext = false;
}


//////////////////////////////////////////////////////////////////////////
//
// One of the host's keys going down or up, on any thread.  False if a
// PS/2 keyboard has no such key.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTKeyboard::Key(const char* szName, bool bDown)
{
	SSFTKeyEvent	sEvent;
	size			i;

	sEvent.psKey = NULL;
	sEvent.bDown = bDown;
	for (i = 0; i < sizeof(gasSFTKeys) / sizeof(SSFTKey); i++)
	{
		if (StringCompare(szName, gasSFTKeys[i].szName) == 0)
		{
			sEvent.psKey = &gasSFTKeys[i];
		}
	}
	if (!sEvent.psKey)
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
		Repeat(mpsHeld);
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
// itself: a key going down again while it repeats is the host's.
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::Event(const SSFTKeyEvent* psEvent, uint64 uiTick)
{
	if (!psEvent->bDown)
	{
		Up(psEvent->psKey);
		if (mpsHeld == psEvent->psKey)
		{
			mpsHeld = NULL;
		}
	}
	else if (mpsHeld != psEvent->psKey)
	{
		Down(psEvent->psKey);
		mpsHeld = (psEvent->psKey->eScan != SKS_Pause) ? psEvent->psKey : NULL;
		muiRepeat = uiTick + SFT_KEYBOARD_REPEAT_DELAY;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the keyboard sends as a key goes down.
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::Down(const SSFTKey* psKey)
{
	switch (psKey->eScan)
	{
	case SKS_Plain:
		Scan(psKey->uiCode);
		break;
	case SKS_Extended:
		Scan(0xE0);
		Scan(psKey->uiCode);
		break;
	case SKS_PrintScreen:
		Scan(0xE0);
		Scan(0x12);
		Scan(0xE0);
		Scan(0x7C);
		break;
	case SKS_Pause:
		Scan(0xE1);
		Scan(0x14);
		Scan(0x77);
		Scan(0xE1);
		Scan(0xF0);
		Scan(0x14);
		Scan(0xF0);
		Scan(0x77);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the keyboard sends as a key comes up.
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::Up(const SSFTKey* psKey)
{
	switch (psKey->eScan)
	{
	case SKS_Plain:
		Scan(0xF0);
		Scan(psKey->uiCode);
		break;
	case SKS_Extended:
		Scan(0xE0);
		Scan(0xF0);
		Scan(psKey->uiCode);
		break;
	case SKS_PrintScreen:
		Scan(0xE0);
		Scan(0xF0);
		Scan(0x7C);
		Scan(0xE0);
		Scan(0xF0);
		Scan(0x12);
		break;
	case SKS_Pause:
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the keyboard sends again and again while a key is held.
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::Repeat(const SSFTKey* psKey)
{
	if (psKey->eScan == SKS_Plain)
	{
		Scan(psKey->uiCode);
	}
	else
	{
		Scan(0xE0);
		Scan(psKey->uiCode);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A byte from the keyboard, through the decoder.
//
//////////////////////////////////////////////////////////////////////////
void CSFTKeyboard::Scan(uint8 uiByte)
{
	uint8	uiSent;

	uiSent = Decode(uiByte);
	if (uiSent != 0)
	{
		Send(uiSent);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Andre's Convert_Keyboard_Code, as written: 0 for nothing.  Shift,
// Control, Alt and Escape send nothing but are taken as held.  F0 (a key
// coming up) and E0 (an extended key) make it drop the next byte, after
// taking it to be a held key coming up.  So a grey key (E0 and its code)
// sends nothing going down or repeating, but its code coming up (E0 F0 and
// its code: the F0 is dropped): the grey arrows give the arrows as they come
// up.  And Right Control and Right Alt coming up are taken as Left Control
// and Left Alt going down.
//
//////////////////////////////////////////////////////////////////////////
uint8 CSFTKeyboard::Decode(uint8 uiByte)
{
	if (mbDropNext)
	{
		mbDropNext = false;
		switch (uiByte)
		{
		case 0x12:
		case 0x59:
			mbShift = false;
			break;
		case 0x14:
			mbControl = false;
			break;
		case 0x11:
			mbAlt = false;
			break;
		case 0x76:
			mbEscape = false;
			break;
		}
		return 0;
	}

	switch (uiByte)
	{
	case 0x12:
	case 0x59:
		mbShift = true;
		return 0;
	case 0x14:
		mbControl = true;
		return 0;
	case 0x11:
		mbAlt = true;
		return 0;
	case 0x76:
		mbEscape = true;
		return 0;
	case 0xF0:
	case 0xE0:
		mbDropNext = true;
		return 0;
	}

	if (mbShift)
	{
		return SFTLookUp(gasSFTShifted, sizeof(gasSFTShifted) / sizeof(SSFTScanCode), uiByte);
	}
	if (mbControl)
	{
		return SFTLetter(SFT_KEYBOARD_CONTROL_A, uiByte);
	}
	if (mbAlt)
	{
		return SFTLetter(SFT_KEYBOARD_ALT_A, uiByte);
	}
	if (mbEscape)
	{
		return SFTLetter(SFT_KEYBOARD_ESCAPE_A, uiByte);
	}
	return SFTLookUp(gasSFTPlain, sizeof(gasSFTPlain) / sizeof(SSFTScanCode), uiByte);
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
