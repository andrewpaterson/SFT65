#include <string.h>
#include "BaseLib/Chars.h"
#include "SFTLib/SFT.h"
#include "TestLib/Assert.h"


#define TEST_SFT_SERIAL_TICKS	1085	//A byte at 115200 baud: 10 bits of 108.5 ticks.


//The other end of the line: what the board sent.
class CTestSerialHost : public CSFTSerialHost
{
public:
	CChars	mszReceived;

	void Init(void) { mszReceived.Init(); }
	void Kill(void) { mszReceived.Kill(); }
	void Received(uint8 uiByte) override { mszReceived.Append((char)uiByte); }
};


//////////////////////////////////////////////////////////////////////////
//
// A board running a program of the test's own in RAM, at $0200, with its
// interrupt at $0300.
//
//////////////////////////////////////////////////////////////////////////
static uint8* TestSFTSerialProgram(CSFT* pcSFT, const uint8* puiProgram, size uiProgram, const uint8* puiInterrupt, size uiInterrupt)
{
	uint8*	puiRAM;

	pcSFT->Reset();
	pcSFT->Write(0x380000, 0x40);
	puiRAM = pcSFT->MemoryAt(0);
	memcpy(&puiRAM[0x200], puiProgram, uiProgram);
	memcpy(&puiRAM[0x300], puiInterrupt, uiInterrupt);
	puiRAM[0xFFFE] = 0x00;
	puiRAM[0xFFFF] = 0x03;
	pcSFT->GetMPU()->TestSetProgramCounter(0, 0x0200);
	return puiRAM;
}


//////////////////////////////////////////////////////////////////////////
//
// The registers by themselves, and the time a byte takes for each way the
// chip can be set.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTSerialRegisters(void)
{
	CSFTSerial		cSerial;
	CTestSerialHost	cHost;
	const uint8		auiBytes[3] = { 0xC1, 0xC2, 0xC3 };

	cHost.Init();
	cSerial.Init();
	cSerial.SetHost(&cHost);
	AssertIntHex(0x10, cSerial.Read(SFT_SERIAL_STATUS));
	AssertIntHex(0x00, cSerial.Read(SFT_SERIAL_COMMAND));
	AssertIntHex(0x00, cSerial.Read(SFT_SERIAL_CONTROL));
	cSerial.Write(SFT_SERIAL_CONTROL, 0x10, 0);
	cSerial.Write(SFT_SERIAL_COMMAND, 0x07, 0);
	AssertIntHex(0x10, cSerial.Read(SFT_SERIAL_CONTROL));
	AssertIntHex(0x07, cSerial.Read(SFT_SERIAL_COMMAND));

	//115200 and 19200 baud; then 8 bits with parity, 7 bits and 2 stop bits, and 5 bits with 1 and a half.
	AssertLong(TEST_SFT_SERIAL_TICKS, cSerial.ByteTicks());
	cSerial.Write(SFT_SERIAL_CONTROL, 0x1F, 0);
	AssertLong(6510, cSerial.ByteTicks());
	cSerial.Write(SFT_SERIAL_CONTROL, 0x90, 0);
	AssertLong(1193, cSerial.ByteTicks());
	cSerial.Write(SFT_SERIAL_COMMAND, 0x27, 0);
	AssertLong(1193, cSerial.ByteTicks());
	cSerial.Write(SFT_SERIAL_COMMAND, 0x07, 0);
	cSerial.Write(SFT_SERIAL_CONTROL, 0xB0, 0);
	AssertLong(1085, cSerial.ByteTicks());
	cSerial.Write(SFT_SERIAL_CONTROL, 0xF0, 0);
	AssertLong(813, cSerial.ByteTicks());

	//A byte sent arrives when its time has passed.  One written before takes its place.  7 bits: the top one isn't sent.
	cSerial.Write(SFT_SERIAL_CONTROL, 0x10, 0);
	cSerial.CatchUp(1000);
	cSerial.Write(SFT_SERIAL_DATA, 'A', 1000);
	AssertLong(1000 + TEST_SFT_SERIAL_TICKS, cSerial.NextEvent());
	cSerial.CatchUp(1000 + TEST_SFT_SERIAL_TICKS - 1);
	AssertString("", cHost.mszReceived.Text());
	cSerial.CatchUp(1000 + TEST_SFT_SERIAL_TICKS);
	AssertString("A", cHost.mszReceived.Text());
	cSerial.Write(SFT_SERIAL_DATA, 'B', 3000);
	cSerial.Write(SFT_SERIAL_DATA, 'C', 4000);
	cSerial.CatchUp(10000);
	AssertString("AC", cHost.mszReceived.Text());
	AssertLong(1, cSerial.NumLost());
	cSerial.Write(SFT_SERIAL_CONTROL, 0x30, 10000);
	cSerial.Write(SFT_SERIAL_DATA, 0x80 | 'D', 10000);
	cSerial.CatchUp(20000);
	AssertString("ACD", cHost.mszReceived.Text());
	AssertIntHex(0x10, cSerial.Read(SFT_SERIAL_STATUS));

	//Nothing is sent with the transmitter off.
	cSerial.Write(SFT_SERIAL_CONTROL, 0x10, 20000);
	cSerial.Write(SFT_SERIAL_COMMAND, 0x03, 20000);
	cSerial.Write(SFT_SERIAL_DATA, 'E', 20000);
	cSerial.CatchUp(30000);
	AssertString("ACD", cHost.mszReceived.Text());
	AssertLong(2, cSerial.NumLost());

	//Bytes wait for the receiver, then come one after the other.  The first not read in time, the second is lost.
	cSerial.Write(SFT_SERIAL_COMMAND, 0x00, 30000);
	cSerial.Send(auiBytes, 3);
	cSerial.CatchUp(40000);
	AssertSize(3, cSerial.NumWaiting());
	AssertIntHex(0x10, cSerial.Read(SFT_SERIAL_STATUS));
	cSerial.Write(SFT_SERIAL_COMMAND, 0x05, 40000);
	cSerial.CatchUp(40000);
	AssertSize(2, cSerial.NumWaiting());
	cSerial.CatchUp(40000 + TEST_SFT_SERIAL_TICKS);
	AssertTrue(cSerial.IsInterrupting());
	AssertIntHex(0x98, cSerial.Read(SFT_SERIAL_STATUS));
	AssertFalse(cSerial.IsInterrupting());
	AssertIntHex(0x18, cSerial.Read(SFT_SERIAL_STATUS));
	cSerial.CatchUp(40000 + TEST_SFT_SERIAL_TICKS * 2);
	AssertIntHex(0x9C, cSerial.Read(SFT_SERIAL_STATUS));
	AssertIntHex(0xC1, cSerial.Read(SFT_SERIAL_DATA));
	AssertIntHex(0x10, cSerial.Read(SFT_SERIAL_STATUS));
	cSerial.CatchUp(40000 + TEST_SFT_SERIAL_TICKS * 3);
	AssertIntHex(0xC3, cSerial.Read(SFT_SERIAL_DATA));
	AssertLong(1, cSerial.NumOverruns());

	//Without its interrupt, then echoed.  Writing the status turns the receiver off but keeps the parity.
	cSerial.Read(SFT_SERIAL_STATUS);
	cSerial.Write(SFT_SERIAL_COMMAND, 0x33, 50000);
	cSerial.Send((const uint8*)"e", 1);
	cSerial.CatchUp(50000);
	cSerial.CatchUp(60000);
	AssertFalse(cSerial.IsInterrupting());
	AssertString("ACDe", cHost.mszReceived.Text());
	cSerial.Write(SFT_SERIAL_STATUS, 0, 60000);
	AssertIntHex(0x20, cSerial.Read(SFT_SERIAL_COMMAND));
	AssertIntHex(0x10, cSerial.Read(SFT_SERIAL_CONTROL));

	cSerial.Kill();
	cHost.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Andre65's putch (SF_004_XMODEM/putch.asm) sends text: a byte, then 50
// times round a loop, long enough for the byte on the slow clock.  On the
// fast one it isn't, and bytes are lost as they are on the board.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTSerialPutch(void)
{
	static const uint8	auiProgram[] =
	{
		0xA9, 0x10,					//0200	LDA #$10		;115200 baud, 8 bits.
		0x8F, 0x03, 0x00, 0x30,		//0202	STA $300003
		0xA9, 0x07,					//0206	LDA #$07		;As Andre65's RAM_TEST.asm.
		0x8F, 0x02, 0x00, 0x30,		//0208	STA $300002
		0xA0, 0x00,					//020C	LDY #0
		0xB9, 0x80, 0x02,			//020E	LDA $0280,Y
		0xF0, 0x0F,					//0211	BEQ $0222
		0x8F, 0x00, 0x00, 0x30,		//0213	STA $300000
		0xA2, 0x32,					//0217	LDX #50
		0xCA,						//0219	DEX
		0xEA, 0xEA, 0xEA,			//021A	NOP, three times
		0xD0, 0xFA,					//021D	BNE $0219
		0xC8,						//021F	INY
		0x80, 0xEC,					//0220	BRA $020E
		0x80, 0xFE,					//0222	BRA $0222
	};
	CSFT			cSFT;
	CTestSerialHost	cHost;
	uint8*			puiRAM;
	int				i;

	cHost.Init();
	cSFT.Init();
	cSFT.GetSerial()->SetHost(&cHost);

	puiRAM = TestSFTSerialProgram(&cSFT, auiProgram, sizeof(auiProgram), NULL, 0);
	memcpy(&puiRAM[0x280], "Hello from the SFT", 19);
	cSFT.Run(20000);
	AssertString("Hello from the SFT", cHost.mszReceived.Text());
	AssertLong(0, cSFT.GetSerial()->NumLost());

	cHost.mszReceived.Clear();
	TestSFTSerialProgram(&cSFT, auiProgram, sizeof(auiProgram), NULL, 0);
	cSFT.Write(0x280001, 0x80);
	cSFT.Run(40000);
	i = (int)cHost.mszReceived.Length();
	AssertTrue(i < 18);
	AssertLong(18 - i, cSFT.GetSerial()->NumLost());

	//A reset turns the chip off.
	cSFT.Reset();
	AssertIntHex(0x00, cSFT.Read(0x300002));
	AssertIntHex(0x10, cSFT.Read(0x37FFFD));

	cSFT.Kill();
	cHost.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Bytes received by polling, all of them in order, with the chip's receive
// interrupt on: it doesn't reach the processor, so only the video's timer
// interrupts.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTSerialReceive(void)
{
	static const uint8	auiProgram[] =
	{
		0xA9, 0x10,					//0200	LDA #$10
		0x8F, 0x03, 0x00, 0x30,		//0202	STA $300003
		0xA9, 0x05,					//0206	LDA #$05		;A byte received should interrupt.
		0x8F, 0x02, 0x00, 0x30,		//0208	STA $300002
		0x58,						//020C	CLI
		0xAF, 0x01, 0x00, 0x30,		//020D	LDA $300001
		0x29, 0x08,					//0211	AND #$08
		0xF0, 0xF8,					//0213	BEQ $020D
		0xAF, 0x00, 0x00, 0x30,		//0215	LDA $300000
		0xA6, 0x10,					//0219	LDX $10
		0x9D, 0x00, 0x04,			//021B	STA $0400,X
		0xE6, 0x10,					//021E	INC $10
		0x80, 0xEB,					//0220	BRA $020D
	};
	static const uint8	auiInterrupt[] =
	{
		0x8F, 0x02, 0x00, 0x28,		//0300	STA $280002
		0xE6, 0x11,					//0304	INC $11
		0x40,						//0306	RTI
	};
	CSFT	cSFT;
	uint8*	puiRAM;
	uint8	auiBytes[200];
	int		i;
	int		iPass;
	int		iTimers;
	uint64	uiCycles;

	for (i = 0; i < 200; i++)
	{
		auiBytes[i] = (uint8)(i * 37 + 11);
	}
	cSFT.Init();
	for (iPass = 0; iPass < 2; iPass++)
	{
		puiRAM = TestSFTSerialProgram(&cSFT, auiProgram, sizeof(auiProgram), auiInterrupt, sizeof(auiInterrupt));
		puiRAM[0x10] = 0;
		puiRAM[0x11] = 0;
		memset(&puiRAM[0x400], 0, 256);
		cSFT.Write(0x280001, (iPass == 1) ? 0x80 : 0);
		cSFT.GetSerial()->Send(auiBytes, 200);

		//As long as 200 bytes take, and a little more for the last to be noticed.
		uiCycles = cSFT.Run((200 * TEST_SFT_SERIAL_TICKS) / ((iPass == 1) ? 1 : 2) + 1000);
		iTimers = (int)(uiCycles / 12500);
		AssertTrue((puiRAM[0x11] == iTimers) || (puiRAM[0x11] == iTimers + 1));
		AssertInt(200, puiRAM[0x10]);
		AssertInt(0, memcmp(auiBytes, &puiRAM[0x400], 200));
		AssertSize(0, cSFT.GetSerial()->NumWaiting());
	}
	AssertLong(0, cSFT.GetSerial()->NumOverruns());
	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSFTSerial(void)
{
	BeginTests();

	TestSFTSerialRegisters();
	TestSFTSerialPutch();
	TestSFTSerialReceive();

	TestStatistics();
}
