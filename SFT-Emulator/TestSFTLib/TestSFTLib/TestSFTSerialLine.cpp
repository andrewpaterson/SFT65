#include <stdio.h>
#include <string.h>
#include "BaseLib/ConnectSocket.h"
#include "BaseLib/NaiveFile.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/Logger.h"
#include "SFTLib/SFT.h"
#include "SFTLib/SFTSerialLine.h"
#include "TestLib/Assert.h"


#define TEST_SFT_LINE_WAIT		2000		//ms, for what comes through the host's sockets.


//Has the chip send back every byte itself.  A program can't: the chip never says it is still sending, so a byte sent back a
//moment sooner than the one before it was spoils that one.
static const uint8	gauiSFTEchoProgram[] =
{
	0xA9, 0x10,					//0200	LDA #$10
	0x8F, 0x03, 0x00, 0x30,		//0202	STA $300003
	0xA9, 0x13,					//0206	LDA #$13		;Echo, and no interrupts.
	0x8F, 0x02, 0x00, 0x30,		//0208	STA $300002
	0x80, 0xFE,					//020C	BRA $020C
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTEchoBoard(CSFT* pcSFT)
{
	pcSFT->Init();
	pcSFT->Reset();
	pcSFT->Write(0x380000, 0x40);
	memcpy(pcSFT->MemoryAt(0x0200), gauiSFTEchoProgram, sizeof(gauiSFTEchoProgram));
	pcSFT->GetMPU()->TestSetProgramCounter(0, 0x0200);
}


static void TestSFTFile(const char* szFilename, const void* pvExpected, size uiLength)
{
	CNaiveFile	cFile;

	cFile.Init();
	AssertTrue(cFile.Read(szFilename));
	AssertLong((int64)uiLength, cFile.Size());
	if (cFile.Size() == (filePos)uiLength)
	{
		AssertInt(0, memcmp(cFile.Get(), pvExpected, uiLength));
	}
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file each way: every byte as it was, and as text without its CRs.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTSerialFiles(void)
{
	static const uint8	auiSent[] = { 'O', 'n', 'e', '\r', '\n', 0x00, 0xFF, 0x1A, 'T', 'w', 'o', '\r', '\n' };
	static const uint8	auiPrinted[] = { 'O', 'n', 'e', '\n', 0x00, 0xFF, 0x1A, 'T', 'w', 'o', '\n' };
	CSFT			cSFT;
	CSFTSerialLine	cLine;
	FILE*			pf;
	SLogConfig		sLogConfig;

	pf = fopen("Output/SerialIn.bin", "wb");
	AssertNotNull(pf);
	fwrite(auiSent, 1, sizeof(auiSent), pf);
	fclose(pf);

	TestSFTEchoBoard(&cSFT);
	cLine.Init(cSFT.GetSerial());
	pf = fopen("Output/SerialPrint.bin", "wb");
	cLine.SetPrint(pf);
	AssertTrue(cLine.OpenOutput("Output/SerialOut.bin"));
	sLogConfig = gcLogger.SetSilent();  //A file that can't be read is logged.
	AssertFalse(cLine.SendFile("Output/Missing.bin"));
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(cLine.SendFile("Output/SerialIn.bin"));
	cSFT.Run(4000);
	cLine.Tick();
	AssertFalse(cLine.HasTerminal());
	AssertInt(0, cLine.GetPort());

	//What the board sends after the last tick is written as the line goes.
	cSFT.Run(16000);
	cLine.Kill();
	fclose(pf);
	TestSFTFile("Output/SerialOut.bin", auiSent, sizeof(auiSent));
	TestSFTFile("Output/SerialPrint.bin", auiPrinted, sizeof(auiPrinted));
	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A terminal program joins, sends a line, has it back and goes; then
// another does.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTSerialTerminal(void)
{
	CSFT			cSFT;
	CSFTSerialLine	cLine;
	CConnectSocket	cTerminal;
	char			szReceived[8];
	int				i;
	int				iWait;

	TestSFTEchoBoard(&cSFT);
	cSFT.Run(100);
	cLine.Init(cSFT.GetSerial());
	AssertTrue(cLine.Listen(0));
	AssertTrue(cLine.GetPort() != 0);
	for (i = 0; i < 2; i++)
	{
		cTerminal.Init("127.0.0.1", cLine.GetPort());
		AssertTrue(cTerminal.Connect());
		AssertTrue(cTerminal.SendAll((void*)"Hello", 5));
		for (iWait = 0; (iWait < TEST_SFT_LINE_WAIT) && (cSFT.GetSerial()->NumWaiting() < 5); iWait++)
		{
			ThreadSleep(1);
			cLine.Tick();
		}
		AssertTrue(cLine.HasTerminal());
		AssertSize(5, cSFT.GetSerial()->NumWaiting());
		cSFT.Run(10000);
		cLine.Tick();
		memset(szReceived, 0, sizeof(szReceived));
		AssertInt(SOCKET_WAIT_READY, cTerminal.WaitForData(TEST_SFT_LINE_WAIT));
		AssertInt(5, cTerminal.WaitForData(0) == SOCKET_WAIT_READY ? cTerminal.Receive(szReceived, 5) : 0);
		AssertString("Hello", szReceived);

		cTerminal.Kill();
		for (iWait = 0; (iWait < TEST_SFT_LINE_WAIT) && cLine.HasTerminal(); iWait++)
		{
			ThreadSleep(1);
			cLine.Tick();
		}
		AssertFalse(cLine.HasTerminal());
	}
	cLine.Kill();
	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSFTSerialLine(void)
{
	BeginTests();

	TestSFTSerialFiles();
	TestSFTSerialTerminal();

	TestStatistics();
}
