#include "BaseLib/Chars.h"
#include "SFTLib/SFT.h"
#include "TestLib/Assert.h"


#define TEST_SFT_MAKI_MAIN		0x021990	//~~main in the link map (VideoRom.map) of each ROM.
#define TEST_SFT_CIRCLES_MAIN	0x021C08


//////////////////////////////////////////////////////////////////////////
//
// The memory map at reset and once the ROM and RAM0 have changed places.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTMemoryMap(void)
{
	CSFT	cSFT;
	CChars	szError;

	szError.Init();
	cSFT.Init();
	AssertTrue(cSFT.LoadROM("Input/Maki.hex", &szError));
	cSFT.Reset();

	//The ROM is at 0, which a write doesn't change, RAM0 at $100000 and RAM1 at $080000.
	AssertFalse(cSFT.IsSwapped());
	AssertIntHex(0x18, cSFT.Read(0x000000));
	cSFT.Write(0x000000, 0x55);
	AssertIntHex(0x18, cSFT.Read(0x000000));
	AssertIntHex(0x00, cSFT.Read(0x100000));
	cSFT.Write(0x100000, 0x12);
	cSFT.Write(0x17FFFF, 0x34);
	cSFT.Write(0x080000, 0x56);
	cSFT.Write(0x0FFFFF, 0x78);
	AssertIntHex(0x12, cSFT.Read(0x100000));
	AssertIntHex(0x34, cSFT.Read(0x17FFFF));
	AssertIntHex(0x56, cSFT.Read(0x080000));
	AssertIntHex(0x78, cSFT.Read(0x0FFFFF));

	//Only bit 6 of the register swaps them, and the register repeats every 8 bytes to $3FFFFF.
	cSFT.Write(0x380000, 0xBF);
	AssertFalse(cSFT.IsSwapped());
	cSFT.Write(0x380001, 0x40);
	AssertFalse(cSFT.IsSwapped());
	cSFT.Write(0x3FFFF8, 0x40);
	AssertTrue(cSFT.IsSwapped());
	AssertIntHex(0x12, cSFT.Read(0x000000));
	AssertIntHex(0x34, cSFT.Read(0x07FFFF));
	AssertIntHex(0x56, cSFT.Read(0x080000));
	AssertIntHex(0x18, cSFT.Read(0x100000));
	cSFT.Write(0x100000, 0x55);
	AssertIntHex(0x18, cSFT.Read(0x100000));
	cSFT.Write(0x000000, 0x9A);
	AssertIntHex(0x9A, cSFT.Read(0x000000));

	//They can be put back, and a reset puts them back, the RAM keeping what is in it.
	cSFT.Write(0x380000, 0);
	AssertIntHex(0x18, cSFT.Read(0x000000));
	cSFT.Write(0x380000, 0x40);
	cSFT.Reset();
	AssertFalse(cSFT.IsSwapped());
	AssertIntHex(0x9A, cSFT.Read(0x100000));

	//Nothing at $180000, in the expansion slots or past them.
	cSFT.Write(0x180000, 0x55);
	AssertIntHex(SFT_OPEN_BUS, cSFT.Read(0x180000));
	AssertIntHex(SFT_OPEN_BUS, cSFT.Read(0x400000));
	AssertIntHex(SFT_OPEN_BUS, cSFT.Read(0xC00000));
	AssertIntHex(SFT_OPEN_BUS, cSFT.Read(0xFFFFFF));
	AssertNull(cSFT.MemoryAt(0x180000));
	AssertNull(cSFT.MemoryAt(0x380000));

	cSFT.Kill();
	szError.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Files that aren't a ROM: the ROM is left as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTBadROM(void)
{
	CSFT	cSFT;
	CChars	szError;

	szError.Init();
	cSFT.Init();
	AssertTrue(cSFT.LoadROM("Input/Maki.hex", &szError));

	AssertFalse(cSFT.LoadROM("Input/Missing.hex", &szError));
	AssertFalse(szError.Empty());
	AssertFalse(cSFT.LoadROM("Input/Graphics.sft", &szError));
	AssertFalse(szError.Empty());
	AssertFalse(cSFT.LoadROM("Input/TooHigh.hex", &szError));
	AssertString("It has bytes past the ROM's 512KB.", szError.Text());
	AssertFalse(cSFT.LoadROM("Input/Empty.hex", &szError));
	AssertString("It has no bytes in it.", szError.Text());
	AssertIntHex(0x18, cSFT.Read(0x000000));

	cSFT.Kill();
	szError.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Start.asm copies the ROM to RAM0, changes their places and gets to main,
// which then runs from RAM with the ROM's bytes in it.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTStart(const char* szFilename, uint32 uiMain)
{
	CSFT			cSFT;
	CChars			szError;
	CFastW65C816*	pcMPU;

	szError.Init();
	cSFT.Init();
	AssertTrue(cSFT.LoadROM(szFilename, &szError));
	cSFT.Reset();
	pcMPU = cSFT.GetMPU();
	AssertIntHex(0x000000, (int)pcMPU->GetProgramAddress());

	//Eight banks at 7 cycles a byte, then the screen cleared: about 4.4 million cycles.
	pcMPU->GetBreakpoints()->Add(uiMain, true);
	cSFT.Run(5000000);
	AssertTrue(pcMPU->IsAtBreakpoint());
	AssertIntHex((int)uiMain, (int)pcMPU->GetProgramAddress());
	AssertTrue(cSFT.IsSwapped());
	AssertFalse(pcMPU->IsEmulation());
	AssertMemory(cSFT.MemoryAt(0x100000), cSFT.MemoryAt(0x000000), 0xE000);
	AssertMemory(cSFT.MemoryAt(0x110000), cSFT.MemoryAt(0x010000), SFT_MEMORY_SIZE - 0x10000);

	cSFT.Kill();
	szError.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSFT(void)
{
	BeginTests();

	TestSFTMemoryMap();
	TestSFTBadROM();
	TestSFTStart("Input/Maki.hex", TEST_SFT_MAKI_MAIN);
	TestSFTStart("Input/Circles.hex", TEST_SFT_CIRCLES_MAIN);

	TestStatistics();
}
