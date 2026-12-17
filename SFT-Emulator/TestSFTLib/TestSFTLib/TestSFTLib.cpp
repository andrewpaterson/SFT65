#include "BaseLib/GlobalMemory.h"
#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestSFT(void);
void TestSFTVideo(void);
void TestSFTSerial(void);
void TestSFTSerialLine(void);
void TestSFTInput(void);
void TestSFTSDCard(void);
void TestSFTDebug(void);
void TestSFTSprites(void);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(void)
{
	int	iResult;

	BreakOnAllocation(0);
	InitTotalStatistics();

	TypesInit();
	TypeConverterInit();
	MemoryInit();

	TestSFT();
	TestSFTVideo();
	TestSFTSerial();
	TestSFTSerialLine();
	TestSFTInput();
	TestSFTSDCard();
	TestSFTDebug();
	TestSFTSprites();

	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}
