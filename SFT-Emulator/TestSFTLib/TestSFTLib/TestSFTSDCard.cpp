#include <string.h>
#include "BaseLib/Chars.h"
#include "SFTLib/SFT.h"
#include "TestLib/Assert.h"


#define TEST_SFT_SPI_DATA		0x380001
#define TEST_SFT_SPI_START		0x380002
#define TEST_SFT_CONTROL		0x380005
#define TEST_SFT_SELECT			0x10
#define TEST_SFT_SECTORS		8


static uint8	gauiTestSFTImage[TEST_SFT_SECTORS * SFT_SD_SECTOR];


//////////////////////////////////////////////////////////////////////////
//
// The board with a card in it, each sector's bytes its own.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTCardBoard(CSFT* pcSFT)
{
	int	i;

	for (i = 0; i < (int)sizeof(gauiTestSFTImage); i++)
	{
		gauiTestSFTImage[i] = (uint8)(i * 7 + i / SFT_SD_SECTOR);
	}
	pcSFT->Init();
	pcSFT->Reset();
	AssertTrue(pcSFT->GetCard()->Insert(gauiTestSFTImage, sizeof(gauiTestSFTImage)));
	pcSFT->GetMPU()->Idle(64);
}


//////////////////////////////////////////////////////////////////////////
//
// A byte each way through the registers, as a program does it.
//
//////////////////////////////////////////////////////////////////////////
static uint8 TestSFTSPI(CSFT* pcSFT, uint8 uiByte)
{
	int	i;

	pcSFT->Write(TEST_SFT_SPI_DATA, uiByte);
	pcSFT->Write(TEST_SFT_SPI_START, 0);
	for (i = 0; (i < 10000) && !(pcSFT->Read(TEST_SFT_CONTROL) & 0x08); i++)
	{
		pcSFT->GetMPU()->Idle(8);
	}
	return pcSFT->Read(TEST_SFT_SPI_DATA);
}


//////////////////////////////////////////////////////////////////////////
//
// The first byte that isn't uiNot.
//
//////////////////////////////////////////////////////////////////////////
static uint8 TestSFTWaitFor(CSFT* pcSFT, uint8 uiNot)
{
	uint8	uiByte;
	int		i;

	uiByte = uiNot;
	for (i = 0; (i < 100) && (uiByte == uiNot); i++)
	{
		uiByte = TestSFTSPI(pcSFT, 0xFF);
	}
	return uiByte;
}


static uint8 TestSFTCommand(CSFT* pcSFT, uint8 uiCommand, uint32 uiArgument, uint8 uiCRC = 0xFF)
{
	TestSFTSPI(pcSFT, 0x40 | uiCommand);
	TestSFTSPI(pcSFT, (uint8)(uiArgument >> 24));
	TestSFTSPI(pcSFT, (uint8)(uiArgument >> 16));
	TestSFTSPI(pcSFT, (uint8)(uiArgument >> 8));
	TestSFTSPI(pcSFT, (uint8)uiArgument);
	TestSFTSPI(pcSFT, uiCRC);
	return TestSFTWaitFor(pcSFT, 0xFF);
}


//////////////////////////////////////////////////////////////////////////
//
// What every program does first.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTStartCard(CSFT* pcSFT)
{
	pcSFT->Write(TEST_SFT_CONTROL, TEST_SFT_SELECT);
	AssertIntHex(0x01, TestSFTCommand(pcSFT, 0, 0, 0x95));
	AssertIntHex(0x01, TestSFTCommand(pcSFT, 8, 0x1AA, 0x87));
	AssertIntHex(0x00, TestSFTSPI(pcSFT, 0xFF));
	AssertIntHex(0x00, TestSFTSPI(pcSFT, 0xFF));
	AssertIntHex(0x01, TestSFTSPI(pcSFT, 0xFF));
	AssertIntHex(0xAA, TestSFTSPI(pcSFT, 0xFF));
	AssertIntHex(0x01, TestSFTCommand(pcSFT, 55, 0));
	AssertIntHex(0x01, TestSFTCommand(pcSFT, 41, 0x40000000));
	AssertIntHex(0x01, TestSFTCommand(pcSFT, 55, 0));
	AssertIntHex(0x00, TestSFTCommand(pcSFT, 41, 0x40000000));
}


//////////////////////////////////////////////////////////////////////////
//
// A block the card sends, after its token.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTReadBlock(CSFT* pcSFT, uint8* puiBlock, int iLength)
{
	uint16	uiCRC;
	int		i;

	AssertIntHex(SFT_SD_TOKEN_BLOCK, TestSFTWaitFor(pcSFT, 0xFF));
	for (i = 0; i < iLength; i++)
	{
		puiBlock[i] = TestSFTSPI(pcSFT, 0xFF);
	}
	uiCRC = (uint16)(TestSFTSPI(pcSFT, 0xFF) << 8);
	uiCRC |= TestSFTSPI(pcSFT, 0xFF);
	AssertIntHex(CSFTSDCard::CRC16(puiBlock, iLength), uiCRC);
}


static uint8 TestSFTWriteBlock(CSFT* pcSFT, uint8 uiToken, uint8 uiFirst, bool bGoodCRC)
{
	uint8	auiBlock[SFT_SD_SECTOR];
	uint16	uiCRC;
	uint8	uiResponse;
	int		i;

	TestSFTSPI(pcSFT, uiToken);
	for (i = 0; i < SFT_SD_SECTOR; i++)
	{
		auiBlock[i] = (uint8)(uiFirst + i);
		TestSFTSPI(pcSFT, auiBlock[i]);
	}
	uiCRC = (uint16)(CSFTSDCard::CRC16(auiBlock, SFT_SD_SECTOR) ^ (bGoodCRC ? 0 : 1));
	TestSFTSPI(pcSFT, (uint8)(uiCRC >> 8));
	TestSFTSPI(pcSFT, (uint8)uiCRC);
	uiResponse = TestSFTSPI(pcSFT, 0xFF);
	if (uiResponse == SFT_SD_WRITE_ACCEPTED)
	{
		AssertIntHex(0x00, TestSFTSPI(pcSFT, 0xFF));
		AssertIntHex(0xFF, TestSFTWaitFor(pcSFT, 0x00));
	}
	return uiResponse;
}


//////////////////////////////////////////////////////////////////////////
//
// The port by itself: the time a byte takes, the detect switch, and that
// the byte is shifted out with zeros behind it.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTSPIPort(void)
{
	CSFT	cSFT;
	int		i;

	cSFT.Init();
	cSFT.Reset();
	AssertIntHex(0x80, cSFT.Read(TEST_SFT_CONTROL));
	cSFT.GetMPU()->Idle(64);
	AssertIntHex(0x88, cSFT.Read(TEST_SFT_CONTROL));
	for (i = 0; i < 8; i++)
	{
		cSFT.Write(TEST_SFT_CONTROL, (uint8)i);
		cSFT.Write(TEST_SFT_SPI_START, 0);
		cSFT.GetMPU()->Idle((64 << i) - 1);
		AssertIntHex(0x80 | i, cSFT.Read(TEST_SFT_CONTROL));
		cSFT.GetMPU()->Idle(1);
		AssertIntHex(0x88 | i, cSFT.Read(TEST_SFT_CONTROL));
		AssertIntHex(0xFF, cSFT.Read(TEST_SFT_SPI_DATA));
	}
	cSFT.Kill();

	//CMD0's first byte sent once: the zeros behind it are its argument.  Its checksum has to be loaded.
	TestSFTCardBoard(&cSFT);
	AssertIntHex(0x08, cSFT.Read(TEST_SFT_CONTROL));
	cSFT.Write(TEST_SFT_CONTROL, TEST_SFT_SELECT);
	cSFT.Write(TEST_SFT_SPI_DATA, 0x40);
	for (i = 0; i < 5; i++)
	{
		cSFT.Write(TEST_SFT_SPI_START, 0);
		cSFT.GetMPU()->Idle(64);
	}
	AssertIntHex(0xFF, TestSFTSPI(&cSFT, 0x95));
	AssertIntHex(0x01, TestSFTWaitFor(&cSFT, 0xFF));

	//A start after three bits sends eight more from there, so the card is three bits into a byte and understands nothing.
	cSFT.Write(TEST_SFT_CONTROL, 0);
	cSFT.Write(TEST_SFT_CONTROL, TEST_SFT_SELECT);
	cSFT.Write(TEST_SFT_SPI_DATA, 0xFF);
	cSFT.Write(TEST_SFT_SPI_START, 0);
	cSFT.GetMPU()->Idle(20);
	cSFT.Write(TEST_SFT_SPI_START, 0);
	cSFT.GetMPU()->Idle(63);
	AssertIntHex(0x10, cSFT.Read(TEST_SFT_CONTROL));
	cSFT.GetMPU()->Idle(1);
	AssertIntHex(0x18, cSFT.Read(TEST_SFT_CONTROL));
	AssertIntHex(0xFF, TestSFTCommand(&cSFT, 0, 0, 0x95));

	//Selected afresh it's in step again.
	cSFT.Write(TEST_SFT_CONTROL, 0);
	cSFT.Write(TEST_SFT_CONTROL, TEST_SFT_SELECT);
	AssertIntHex(0x01, TestSFTCommand(&cSFT, 0, 0, 0x95));
	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Starting the card up, what it says it is, and what it won't do.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTCardStart(void)
{
	CSFT	cSFT;
	uint8	auiBlock[SFT_SD_SECTOR];
	uint8	auiFF[SFT_SD_SECTOR];

	memset(auiFF, 0xFF, SFT_SD_SECTOR);
	AssertIntHex(0x7FA1, CSFTSDCard::CRC16(auiFF, SFT_SD_SECTOR));

	//Nothing before CMD0, nor for one whose checksum is wrong, nor to a card that isn't selected.
	TestSFTCardBoard(&cSFT);
	cSFT.Write(TEST_SFT_CONTROL, TEST_SFT_SELECT);
	AssertIntHex(0xFF, TestSFTCommand(&cSFT, 8, 0x1AA, 0x87));
	AssertIntHex(0xFF, TestSFTCommand(&cSFT, 0, 0, 0x94));
	cSFT.Write(TEST_SFT_CONTROL, 0);
	AssertIntHex(0xFF, TestSFTCommand(&cSFT, 0, 0, 0x95));

	TestSFTStartCard(&cSFT);
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 58, 0));
	AssertIntHex(0xC0, TestSFTSPI(&cSFT, 0xFF));
	AssertIntHex(0xFF, TestSFTSPI(&cSFT, 0xFF));
	AssertIntHex(0x80, TestSFTSPI(&cSFT, 0xFF));
	AssertIntHex(0x00, TestSFTSPI(&cSFT, 0xFF));
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 16, 512));
	AssertIntHex(SFT_SD_R1_PARAMETER, TestSFTCommand(&cSFT, 16, 1024));
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 13, 0));
	AssertIntHex(0x00, TestSFTSPI(&cSFT, 0xFF));
	AssertIntHex(SFT_SD_R1_ILLEGAL, TestSFTCommand(&cSFT, 5, 0));
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 10, 0));
	TestSFTReadBlock(&cSFT, auiBlock, 16);
	AssertInt(0, memcmp(&auiBlock[3], "SFT65", 5));
	AssertIntHex((CSFTSDCard::CRC7(auiBlock, 15) << 1) | 1, auiBlock[15]);
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 9, 0));
	TestSFTReadBlock(&cSFT, auiBlock, 16);
	AssertIntHex(0x40, auiBlock[0]);

	//CMD0 starts it all over again: it won't read until it's ready, nor for a program that doesn't know of such cards.
	AssertIntHex(0x01, TestSFTCommand(&cSFT, 0, 0, 0x95));
	AssertIntHex(0x05, TestSFTCommand(&cSFT, 17, 0));
	TestSFTCommand(&cSFT, 55, 0);
	AssertIntHex(0x01, TestSFTCommand(&cSFT, 41, 0));
	TestSFTCommand(&cSFT, 55, 0);
	AssertIntHex(0x01, TestSFTCommand(&cSFT, 41, 0));

	//The reset button lets go of the card but doesn't reset it.
	TestSFTStartCard(&cSFT);
	cSFT.Reset();
	cSFT.GetMPU()->Idle(64);
	cSFT.Write(TEST_SFT_CONTROL, TEST_SFT_SELECT);
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 13, 0));
	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Sectors read one at a time and one after the other.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTCardRead(void)
{
	CSFT	cSFT;
	uint8	auiBlock[SFT_SD_SECTOR];
	int		i;

	TestSFTCardBoard(&cSFT);
	TestSFTStartCard(&cSFT);
	for (i = TEST_SFT_SECTORS - 1; i >= 0; i--)
	{
		AssertIntHex(0x00, TestSFTCommand(&cSFT, 17, i));
		TestSFTReadBlock(&cSFT, auiBlock, SFT_SD_SECTOR);
		AssertInt(0, memcmp(&gauiTestSFTImage[i * SFT_SD_SECTOR], auiBlock, SFT_SD_SECTOR));
	}
	AssertIntHex(SFT_SD_R1_PARAMETER, TestSFTCommand(&cSFT, 17, TEST_SFT_SECTORS));

	//Three in a row, stopped, then one that was let go of half way.
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 18, 2));
	for (i = 2; i < 5; i++)
	{
		TestSFTReadBlock(&cSFT, auiBlock, SFT_SD_SECTOR);
		AssertInt(0, memcmp(&gauiTestSFTImage[i * SFT_SD_SECTOR], auiBlock, SFT_SD_SECTOR));
	}
	TestSFTCommand(&cSFT, 12, 0);
	AssertIntHex(0xFF, TestSFTWaitFor(&cSFT, 0x00));
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 17, 1));
	TestSFTWaitFor(&cSFT, 0xFF);
	TestSFTSPI(&cSFT, 0xFF);
	cSFT.Write(TEST_SFT_CONTROL, 0);
	AssertIntHex(0xFF, TestSFTSPI(&cSFT, 0xFF));
	cSFT.Write(TEST_SFT_CONTROL, TEST_SFT_SELECT);
	AssertIntHex(0xFF, TestSFTSPI(&cSFT, 0xFF));

	//To the end of the card and no further.
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 18, TEST_SFT_SECTORS - 1));
	TestSFTReadBlock(&cSFT, auiBlock, SFT_SD_SECTOR);
	AssertIntHex(SFT_SD_TOKEN_PAST_END, TestSFTWaitFor(&cSFT, 0xFF));
	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Sectors written one at a time and one after the other, with checksums
// checked only once they're asked for, and the card saved.
//
//////////////////////////////////////////////////////////////////////////
void TestSFTCardWrite(void)
{
	CSFT	cSFT;
	CChars	szError;
	uint8	auiBlock[SFT_SD_SECTOR];
	uint8	auiWrite[5] = { 0x40 | 24, 0, 0, 0, 4 };
	uint8	auiCheckOff[5] = { 0x40 | 59, 0, 0, 0, 0 };
	int		i;

	TestSFTCardBoard(&cSFT);
	TestSFTStartCard(&cSFT);
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 24, 3));
	AssertIntHex(SFT_SD_WRITE_ACCEPTED, TestSFTWriteBlock(&cSFT, SFT_SD_TOKEN_BLOCK, 100, false));
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 17, 3));
	TestSFTReadBlock(&cSFT, auiBlock, SFT_SD_SECTOR);
	AssertInt(100, auiBlock[0]);
	AssertInt(101, auiBlock[1]);

	AssertIntHex(0x00, TestSFTCommand(&cSFT, 59, 1, (uint8)((0x41 << 1) | 1)));
	AssertIntHex(SFT_SD_R1_BAD_CRC, TestSFTCommand(&cSFT, 24, 4, 0x00));
	TestSFTSPI(&cSFT, 0xFF);
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 24, 4, (uint8)((CSFTSDCard::CRC7(auiWrite, 5) << 1) | 1)));
	AssertIntHex(SFT_SD_WRITE_BAD_CRC, TestSFTWriteBlock(&cSFT, SFT_SD_TOKEN_BLOCK, 50, false));
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 24, 4, (uint8)((CSFTSDCard::CRC7(auiWrite, 5) << 1) | 1)));
	AssertIntHex(SFT_SD_WRITE_ACCEPTED, TestSFTWriteBlock(&cSFT, SFT_SD_TOKEN_BLOCK, 60, true));
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 59, 0, (uint8)((CSFTSDCard::CRC7(auiCheckOff, 5) << 1) | 1)));

	AssertIntHex(0x00, TestSFTCommand(&cSFT, 25, TEST_SFT_SECTORS - 2));
	AssertIntHex(SFT_SD_WRITE_ACCEPTED, TestSFTWriteBlock(&cSFT, SFT_SD_TOKEN_MULTIPLE, 1, true));
	AssertIntHex(SFT_SD_WRITE_ACCEPTED, TestSFTWriteBlock(&cSFT, SFT_SD_TOKEN_MULTIPLE, 2, true));
	AssertIntHex(0x0D, TestSFTWriteBlock(&cSFT, SFT_SD_TOKEN_MULTIPLE, 3, true));
	TestSFTSPI(&cSFT, SFT_SD_TOKEN_STOP);
	TestSFTSPI(&cSFT, 0xFF);
	AssertIntHex(0x00, TestSFTSPI(&cSFT, 0xFF));
	AssertIntHex(0xFF, TestSFTWaitFor(&cSFT, 0x00));
	AssertIntHex(0x00, TestSFTCommand(&cSFT, 13, 0));
	AssertInt(4, cSFT.GetCard()->NumSectorsWritten());

	//The file has it all, and nothing else changed.
	AssertTrue(cSFT.GetCard()->Save("Output/Card.img"));
	for (i = 0; i < SFT_SD_SECTOR; i++)
	{
		gauiTestSFTImage[3 * SFT_SD_SECTOR + i] = (uint8)(100 + i);
		gauiTestSFTImage[4 * SFT_SD_SECTOR + i] = (uint8)(60 + i);
		gauiTestSFTImage[6 * SFT_SD_SECTOR + i] = (uint8)(1 + i);
		gauiTestSFTImage[7 * SFT_SD_SECTOR + i] = (uint8)(2 + i);
	}
	szError.Init();
	cSFT.GetCard()->Remove();
	AssertFalse(cSFT.GetCard()->HasCard());
	AssertFalse(cSFT.GetCard()->Save("Output/Nothing.img"));
	AssertFalse(cSFT.GetCard()->Insert("Output/Missing.img", &szError));
	AssertString("It can't be read.", szError.Text());
	AssertFalse(cSFT.GetCard()->Insert("Input/Graphics.sft", &szError));
	AssertString("It isn't a whole number of 512 byte sectors.", szError.Text());
	AssertTrue(cSFT.GetCard()->Insert("Output/Card.img", &szError));
	AssertInt(TEST_SFT_SECTORS, cSFT.GetCard()->NumSectors());
	AssertInt(0, memcmp(gauiTestSFTImage, cSFT.GetCard()->GetImage(), sizeof(gauiTestSFTImage)));
	szError.Kill();
	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSFTSDCard(void)
{
	BeginTests();

	TestSFTSPIPort();
	TestSFTCardStart();
	TestSFTCardRead();
	TestSFTCardWrite();

	TestStatistics();
}
