#include <string.h>
#include "BaseLib/Chars.h"
#include "SFTLib/SFT.h"
#include "TestLib/Assert.h"


#define TEST_SFT_KEYBOARD	0x380007
#define TEST_SFT_CONTROL	0x380005
#define TEST_SFT_PAD_HIGH	0x380004
#define TEST_SFT_PAD_LOW	0x380003


//////////////////////////////////////////////////////////////////////////
//
// Everything the board reads from its keyboard until there is nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTKeys(const char* szExpected, CSFT* pcSFT)
{
	CChars	szKeys;
	uint8	uiByte;
	int		i;

	szKeys.Init();
	for (i = 0; i < 100; i++)
	{
		uiByte = pcSFT->Read(TEST_SFT_KEYBOARD);
		if (uiByte == SFT_KEYBOARD_NONE)
		{
			break;
		}
		szKeys.Append((char)uiByte);
	}
	AssertString(szExpected, szKeys.Text());
	szKeys.Kill();
}


static void TestSFTPress(CSFT* pcSFT, const char* szName)
{
	AssertTrue(pcSFT->GetKeyboard()->Key(szName, true));
	AssertTrue(pcSFT->GetKeyboard()->Key(szName, false));
}


//////////////////////////////////////////////////////////////////////////
//
// The codes of Andre's decoder as each key goes down, and nothing after.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTKeyboard(void)
{
	CSFT			cSFT;
	CSFTKeyboard*	pcKeyboard;
	int				i;

	cSFT.Init();
	cSFT.Reset();
	pcKeyboard = cSFT.GetKeyboard();
	AssertIntHex(0, cSFT.Read(TEST_SFT_KEYBOARD));
	TestSFTPress(&cSFT, "H");
	TestSFTPress(&cSFT, "I");
	TestSFTPress(&cSFT, "1");
	TestSFTPress(&cSFT, "Space");
	TestSFTPress(&cSFT, "Enter");
	TestSFTPress(&cSFT, "Backspace");
	TestSFTPress(&cSFT, "Tab");
	TestSFTPress(&cSFT, "/");
	TestSFTKeys("HI1 \r\b\t/", &cSFT);

	//Shift gives small letters and the shifted symbols, and nothing for the keys it has no symbol for.
	pcKeyboard->Key("Left Shift", true);
	pcKeyboard->Key("Left Shift", true);
	TestSFTPress(&cSFT, "H");
	TestSFTPress(&cSFT, "1");
	TestSFTPress(&cSFT, "Space");
	TestSFTPress(&cSFT, "'");
	pcKeyboard->Key("Left Shift", false);
	TestSFTPress(&cSFT, "1");
	TestSFTKeys("h!\"1", &cSFT);

	//Control, Alt and Escape held with a letter.
	pcKeyboard->Key("Left Control", true);
	TestSFTPress(&cSFT, "A");
	TestSFTPress(&cSFT, "Z");
	TestSFTPress(&cSFT, "1");
	pcKeyboard->Key("Left Control", false);
	pcKeyboard->Key("Left Alt", true);
	TestSFTPress(&cSFT, "C");
	pcKeyboard->Key("Left Alt", false);
	pcKeyboard->Key("Escape", true);
	TestSFTPress(&cSFT, "Z");
	pcKeyboard->Key("Escape", false);
	TestSFTPress(&cSFT, "B");
	AssertIntHex(SFT_KEYBOARD_CONTROL_A, cSFT.Read(TEST_SFT_KEYBOARD));
	AssertIntHex(SFT_KEYBOARD_CONTROL_A + 25, cSFT.Read(TEST_SFT_KEYBOARD));
	AssertIntHex(SFT_KEYBOARD_ALT_A + 2, cSFT.Read(TEST_SFT_KEYBOARD));
	AssertIntHex(SFT_KEYBOARD_ESCAPE_A + 25, cSFT.Read(TEST_SFT_KEYBOARD));
	TestSFTKeys("B", &cSFT);

	//The function keys, and Caps Lock, which is a code and not a lock.
	TestSFTPress(&cSFT, "F1");
	TestSFTPress(&cSFT, "F12");
	TestSFTPress(&cSFT, "Caps Lock");
	TestSFTPress(&cSFT, "A");
	AssertIntHex(SFT_KEYBOARD_F1, cSFT.Read(TEST_SFT_KEYBOARD));
	AssertIntHex(SFT_KEYBOARD_F1 + 11, cSFT.Read(TEST_SFT_KEYBOARD));
	TestSFTKeys("\x01" "A", &cSFT);

	//The keypad's arrows as they go down; the grey ones only as they come up.
	TestSFTPress(&cSFT, "Numpad 8");
	TestSFTPress(&cSFT, "Numpad 4");
	TestSFTPress(&cSFT, "Numpad 7");
	TestSFTKeys("\x04\x05", &cSFT);
	AssertTrue(pcKeyboard->Key("Cursor Down", true));
	AssertIntHex(0, cSFT.Read(TEST_SFT_KEYBOARD));
	pcKeyboard->Key("Cursor Down", false);
	TestSFTPress(&cSFT, "Numpad Enter");
	TestSFTPress(&cSFT, "Insert");
	TestSFTKeys("\x06\r", &cSFT);

	//Right Control coming up is taken as Control going down, until Left Control comes up.
	TestSFTPress(&cSFT, "Right Control");
	TestSFTPress(&cSFT, "A");
	TestSFTPress(&cSFT, "Left Control");
	TestSFTPress(&cSFT, "A");
	AssertIntHex(SFT_KEYBOARD_CONTROL_A, cSFT.Read(TEST_SFT_KEYBOARD));
	TestSFTKeys("A", &cSFT);

	//Print Screen and Pause send nothing.  Print Screen coming up ends in Left Shift's code, taken as Shift going down,
	//until a Shift comes up.
	TestSFTPress(&cSFT, "Pause/Break");
	TestSFTPress(&cSFT, "A");
	TestSFTPress(&cSFT, "Print Screen");
	TestSFTPress(&cSFT, "A");
	TestSFTPress(&cSFT, "Right Shift");
	TestSFTPress(&cSFT, "A");
	TestSFTKeys("AaA", &cSFT);

	AssertFalse(pcKeyboard->Key("Volume Up", true));
	AssertFalse(pcKeyboard->Key("Button 1", true));
	AssertIntHex(0, cSFT.Read(TEST_SFT_KEYBOARD));

	//What nobody reads is lost after a while, and a reset loses it all, and what the decoder took to be held.
	for (i = 0; i < 30; i++)
	{
		TestSFTPress(&cSFT, (i & 1) ? "B" : "A");
	}
	TestSFTKeys("ABABABABABABABAB", &cSFT);
	TestSFTPress(&cSFT, "A");
	pcKeyboard->Key("Left Shift", true);
	cSFT.Reset();
	AssertIntHex(0, cSFT.Read(TEST_SFT_KEYBOARD));
	TestSFTPress(&cSFT, "A");
	pcKeyboard->Key("Left Shift", false);
	TestSFTKeys("A", &cSFT);
	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A key held: again after half a second, then 11 times a second, of the
// board's time.  The last to go down is the one that repeats.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTKeyboardRepeat(void)
{
	CSFTKeyboard	cKeyboard;
	uint64			uiSecond;
	int				i;
	int				iRead;

	uiSecond = SFT_CLOCK_RATE;
	cKeyboard.Init();
	cKeyboard.Key("A", true);
	AssertIntHex('A', cKeyboard.Read(0));
	cKeyboard.Key("A", true);
	AssertIntHex(0, cKeyboard.Read(uiSecond / 2 - 1));
	AssertIntHex('A', cKeyboard.Read(uiSecond / 2));
	AssertIntHex(0, cKeyboard.Read(uiSecond / 2));
	iRead = 0;
	for (i = 1; i <= 1000; i++)
	{
		iRead += (cKeyboard.Read(uiSecond / 2 + (uiSecond * i) / 1000) == 'A') ? 1 : 0;
	}
	AssertInt(11, iRead);

	cKeyboard.Key("B", true);
	cKeyboard.Key("A", false);
	AssertIntHex('B', cKeyboard.Read(uiSecond * 2));
	AssertIntHex('B', cKeyboard.Read(uiSecond * 3));
	cKeyboard.Key("B", false);
	while (cKeyboard.Read(uiSecond * 3) != 0)
	{
	}
	AssertIntHex(0, cKeyboard.Read(uiSecond * 10));

	//Held for an hour nobody read in: the few that wait, then at its own pace again.
	cKeyboard.Key("C", true);
	cKeyboard.Read(uiSecond * 10);
	iRead = 0;
	while (cKeyboard.Read(uiSecond * 3600) == 'C')
	{
		iRead++;
	}
	AssertInt(SFT_KEYBOARD_WAITING, iRead);
	AssertIntHex(0, cKeyboard.Read(uiSecond * 3600 + uiSecond / 12));
	AssertIntHex('C', cKeyboard.Read(uiSecond * 3600 + uiSecond / 11));
	cKeyboard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The pad registers, for each button and each pad.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTPads(void)
{
	static const uint16	auiShown[12] =
	{
		//B, Y, Select, Start, Up, Down, Left, Right, A, X, L, R: the high register, then the low one, which ends in four 1s.
		0x800F, 0x400F, 0x200F, 0x100F, 0x080F, 0x040F, 0x020F, 0x010F, 0x008F, 0x004F, 0x002F, 0x001F,
	};
	CSFT	cSFT;
	int		i;

	cSFT.Init();
	cSFT.Reset();
	cSFT.Write(TEST_SFT_CONTROL, 0x20);
	for (i = 0; i < 12; i++)
	{
		cSFT.GetPads()->SetButtons(0, (uint16)(SNES_B << i));
		cSFT.GetMPU()->Idle(8192);
		AssertIntHex(auiShown[i], (cSFT.Read(TEST_SFT_PAD_HIGH) << 8) | cSFT.Read(TEST_SFT_PAD_LOW));
	}

	//Each pad by itself, and nothing from one that isn't plugged in.
	cSFT.GetPads()->SetButtons(0, SNES_B | SNES_R);
	cSFT.GetPads()->SetButtons(1, SNES_Y);
	cSFT.GetMPU()->Idle(1000000);
	AssertIntHex(0x80, cSFT.Read(TEST_SFT_PAD_HIGH));
	AssertIntHex(0x1F, cSFT.Read(TEST_SFT_PAD_LOW));
	cSFT.Write(TEST_SFT_CONTROL, 0x00);
	cSFT.GetMPU()->Idle(8192);
	AssertIntHex(0x40, cSFT.Read(TEST_SFT_PAD_HIGH));
	AssertIntHex(0x0F, cSFT.Read(TEST_SFT_PAD_LOW));
	cSFT.GetPads()->SetKeys(1, "");
	cSFT.GetMPU()->Idle(8192);
	AssertIntHex(0x00, cSFT.Read(TEST_SFT_PAD_HIGH));

	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// When the registers change: a press is seen once a whole read that began
// after it ends, and a read the pad was changed in has some of each.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTPadTiming(void)
{
	CSFTPads	cPads;

	cPads.Init();
	cPads.Reset(0);
	cPads.Choose(0, 0);
	cPads.SetButtons(0, SNES_B);
	AssertIntHex(0x000F, cPads.Read(4096));
	AssertIntHex(0x000F, cPads.Read(8191));
	AssertIntHex(0x800F, cPads.Read(8192));
	cPads.SetButtons(0, SNES_BUTTONS);
	cPads.SetButtons(1, 0);
	AssertIntHex(0x800F, cPads.Read(12288));
	cPads.Choose(1, 12288 + 256 * 4);
	AssertIntHex(0xF00F, cPads.Read(16384));
	AssertIntHex(0x000F, cPads.Read(20480));
	cPads.Choose(0, 20480);
	AssertIntHex(0x000F, cPads.Read(24575));
	AssertIntHex(0xFFFF, cPads.Read(24576));
	cPads.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The control register reads back, with the LED, and a reset clears it.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTControl(void)
{
	CSFT	cSFT;

	cSFT.Init();
	cSFT.Reset();
	AssertIntHex(0x00, cSFT.Read(TEST_SFT_CONTROL) & 0x77);
	AssertFalse(cSFT.IsLEDOn());
	cSFT.Write(TEST_SFT_CONTROL, 0xFF);
	AssertIntHex(0x77, cSFT.Read(TEST_SFT_CONTROL) & 0x77);
	AssertTrue(cSFT.IsLEDOn());
	cSFT.Write(TEST_SFT_CONTROL, 0x25);
	AssertIntHex(0x25, cSFT.Read(TEST_SFT_CONTROL) & 0x77);
	cSFT.Write(0x380000, 0x40);
	AssertIntHex(0x25, cSFT.Read(TEST_SFT_CONTROL) & 0x77);
	cSFT.Reset();
	AssertIntHex(0x00, cSFT.Read(TEST_SFT_CONTROL) & 0x77);
	AssertIntHex(SFT_OPEN_BUS, cSFT.Read(0x380006));
	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSFTInput(void)
{
	BeginTests();

	TestSFTKeyboard();
	TestSFTKeyboardRepeat();
	TestSFTPads();
	TestSFTPadTiming();
	TestSFTControl();

	TestStatistics();
}
