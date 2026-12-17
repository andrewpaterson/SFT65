#include <string.h>
#include "EmulatorDebugLib/DebugClient.h"
#include "EmulatorDebugLib/EmulatorDebugger.h"
#include "EmulatorDebugLib/W65C816DebugRegisters.h"
#include "SFTLib/SFT.h"
#include "SFTLib/SFTDebugTarget.h"
#include "ThreadLib/SharedMemoryChannel.h"
#include "TestLib/Assert.h"


#define TEST_SFT_COUNTER		0x080000
#define TEST_SFT_TIMEOUT		5000
#define TEST_SFT_BUDGET			10000


//Calls Count for ever, from RAM0 once it has changed places with the ROM.
static uint8	gauiTestSFTProgram[] =
{
	0x18, 0xFB,						//008000	CLC, XCE
	0xE2, 0x30,						//008002	SEP #$30
	0xA9, 0x40,						//008004	LDA #$40
	0x8F, 0x00, 0x00, 0x38,			//008006	STA $380000: the swap.
	0x8F, 0x05, 0x00, 0x38,			//00800A	STA $380005: the LED.
	0x20, 0x20, 0x80,				//00800E	JSR Count
	0x80, 0xFB,						//008011	BRA $800E
	0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA,
	0xAF, 0x00, 0x00, 0x08,			//008020	Count:	LDA $080000
	0x1A,							//008024	INC A
	0x8F, 0x00, 0x00, 0x08,			//008025	STA $080000
	0x60,							//008029	RTS
};


//////////////////////////////////////////////////////////////////////////
//
// The program in the ROM and, for after the swap, in RAM0.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTDebugBoard(CSFT* pcSFT, CSFTDebugTarget* pcTarget)
{
	uint8	auiVector[2] = { 0x00, 0x80 };

	pcSFT->Init();
	pcTarget->Init(pcSFT);
	AssertSize(sizeof(gauiTestSFTProgram), pcTarget->PokeMemory(0x008000, gauiTestSFTProgram, sizeof(gauiTestSFTProgram)));
	AssertSize(sizeof(gauiTestSFTProgram), pcTarget->PokeMemory(0x108000, gauiTestSFTProgram, sizeof(gauiTestSFTProgram)));
	AssertSize(2, pcTarget->PokeMemory(0x00FFFC, auiVector, 2));
	pcTarget->Reset();
}


//////////////////////////////////////////////////////////////////////////
//
// The target by itself: breakpoints, steps, watches, memory, text.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTDebugTarget(void)
{
	CSFT				cSFT;
	CSFTDebugTarget		cTarget;
	SDebugInstruction	asInstructions[8];
	uint8				auiBytes[4];

	TestSFTDebugBoard(&cSFT, &cTarget);
	AssertIntHex(0x008000, cTarget.GetProgramAddress());
	AssertSize(8, DecodeDebugInstructions(&cTarget, 0x008000, 8, asInstructions));
	AssertString("XCE", asInstructions[1].szText);
	AssertString("LDA #$40", asInstructions[3].szText);
	AssertString("STA $380000", asInstructions[4].szText);
	AssertString("JSR $8020", asInstructions[6].szText);
	AssertInt(DI_Call, asInstructions[6].uiKind);
	AssertIntHex(0x008020, asInstructions[6].uiTarget);
	AssertString("BRA $800E", asInstructions[7].szText);

	//It stops before the instruction, as long as it's asked to run, and steps from there.
	cTarget.GetBreakpoints()->Add(0x008024, true);
	cTarget.Run(TEST_SFT_BUDGET);
	AssertTrue(cTarget.IsAtBreakpoint());
	AssertIntHex(0x008024, cTarget.GetProgramAddress());
	AssertTrue(cSFT.IsLEDOn());
	AssertIntHex(0x00, (int)cTarget.GetRegisterValue(DW65C816R_C) & 0xFF);
	cTarget.GetBreakpoints()->Clear();
	AssertTrue(cTarget.SetRegisterValue(DW65C816R_C, 0x77));
	AssertTrue(cTarget.Step());
	AssertTrue(cTarget.Step());
	AssertIntHex(0x008029, cTarget.GetProgramAddress());
	AssertSize(1, cTarget.PeekMemory(TEST_SFT_COUNTER, auiBytes, 1));
	AssertIntHex(0x78, auiBytes[0]);

	//A watched write stops it after the instruction; a read of the same address doesn't.
	cTarget.GetSpaceWatches(0)->GetWrites()->Add(TEST_SFT_COUNTER, true);
	cTarget.WatchesChanged();
	cTarget.Run(TEST_SFT_BUDGET);
	AssertTrue(cTarget.IsAtWatch());
	AssertTrue(cTarget.GetWatchHit()->bWrite);
	AssertIntHex(0x008029, cTarget.GetProgramAddress());
	cTarget.GetSpaceWatches(0)->Clear();
	cTarget.WatchesChanged();

	//The devices' registers aren't memory, and peeking doesn't touch them.  Memory goes up to the first of them.
	AssertSize(0, cTarget.PeekMemory(0x380005, auiBytes, 1));
	AssertSize(0, cTarget.PokeMemory(0x380005, auiBytes, 1));
	AssertSize(2, cTarget.PeekMemory(0x27FFFE, auiBytes, 4));
	AssertSize(4, cTarget.PeekMemory(0x07FFFE, auiBytes, 4));

	cTarget.Kill();
	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same cycles run and stepped leave two boards the same, video too.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTDebugStepsAsItRuns(void)
{
	CSFT			cRun;
	CSFT			cStep;
	CSFTDebugTarget	cRunTarget;
	CSFTDebugTarget	cStepTarget;
	int				i;

	TestSFTDebugBoard(&cRun, &cRunTarget);
	TestSFTDebugBoard(&cStep, &cStepTarget);
	cRunTarget.Run(600000);
	while (cStep.NumCycles() < cRun.NumCycles())
	{
		cStepTarget.Step();
	}
	AssertLong(cRun.NumCycles(), cStep.NumCycles());
	AssertLong(cRun.NumInstructions(), cStep.NumInstructions());
	for (i = 0; i < DW65C816R_NumRegisters; i++)
	{
		AssertLongLongIntHex(cRunTarget.GetRegisterValue(i), cStepTarget.GetRegisterValue(i));
	}
	for (i = 0; i < 4; i++)
	{
		AssertIntHex(cRun.Read(SFT_VIDEO << SFT_SELECT_SHIFT | i), cStep.Read(SFT_VIDEO << SFT_SELECT_SHIFT | i));
	}
	cRunTarget.Kill();
	cStepTarget.Kill();
	cRun.Kill();
	cStep.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ticks the emulator's end and polls the debugger's until it has counted
// uiCount of what fCount counts.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSFTDebugWait(CEmulatorDebugger* pcDebugger, CDebugClient* pcClient, size (CDebugClient::*fCount)(void), size uiCount)
{
	int	i;

	for (i = 0; i < TEST_SFT_TIMEOUT; i++)
	{
		pcDebugger->Tick(TEST_SFT_BUDGET);
		pcClient->Poll(1);
		if ((pcClient->*fCount)() >= uiCount)
		{
			return true;
		}
	}
	return false;
}


static void TestSFTDebugStop(CEmulatorDebugger* pcDebugger, CDebugClient* pcClient, size uiStop, EDebugStop eReason, uint32 uiAddress)
{
	AssertTrue(TestSFTDebugWait(pcDebugger, pcClient, &CDebugClient::NumStops, uiStop));
	AssertInt(eReason, pcClient->GetStopReason());
	AssertIntHex(uiAddress, pcClient->GetStopAddress());
}


//////////////////////////////////////////////////////////////////////////
//
// As HCP65-IDE does it, started with --debug-wait: breakpoints, steps into,
// over and out, a data breakpoint, memory, a profile and a reset.
//
//////////////////////////////////////////////////////////////////////////
static void TestSFTDebugger(void)
{
	CSFT					cSFT;
	CSFTDebugTarget			cTarget;
	CEmulatorDebugger		cDebugger;
	CSharedMemoryChannel	cChannel;
	CDebugClient			cClient;
	SDebugBreakpoint		sBreakpoint;
	CAsmProfileProgram		cProgram;
	CAsmProfileCounts		cCounts;
	SAsmProfileRange*		psFunction;
	uint8					uiByte;
	int						i;
	const char*				aszArguments[] = { "SFTEmulator", DEBUG_ARGUMENT_SHARED_MEMORY, "TestSFTDebug", DEBUG_ARGUMENT_WAIT };

	TestSFTDebugBoard(&cSFT, &cTarget);
	cDebugger.Init();
	AssertTrue(cDebugger.ParseArguments(4, (char**)aszArguments));
	AssertTrue(cDebugger.Start(&cTarget));
	cChannel.Init();
	AssertTrue(cChannel.Connect("TestSFTDebug"));
	cClient.Init(&cChannel);
	cClient.Hello();
	TestSFTDebugStop(&cDebugger, &cClient, 1, DS_Start, 0x008000);
	AssertString("W65C816", cClient.GetProcessorName());
	AssertTrue(cClient.CanDecode());
	AssertTrue(cClient.CanWatch());
	AssertTrue(cClient.CanProfile());

	cClient.AddBreakpoint(0x00800E, true);
	cClient.Continue();
	TestSFTDebugStop(&cDebugger, &cClient, 2, DS_Breakpoint, 0x00800E);
	cClient.Step(1);
	TestSFTDebugStop(&cDebugger, &cClient, 3, DS_Step, 0x008020);
	cClient.StepOut();
	TestSFTDebugStop(&cDebugger, &cClient, 4, DS_Step, 0x008011);
	cClient.Step(1);
	TestSFTDebugStop(&cDebugger, &cClient, 5, DS_Step, 0x00800E);
	cClient.StepOver();
	TestSFTDebugStop(&cDebugger, &cClient, 6, DS_Step, 0x008011);
	cClient.RemoveBreakpoint(0x00800E);

	uiByte = 0x55;
	cClient.WriteMemory(TEST_SFT_COUNTER, &uiByte, 1);
	sBreakpoint.Init(TEST_SFT_COUNTER, true, DEBUG_SPACE_ANY, DEBUG_PROCESS_ANY, DBK_Write, 1);
	cClient.SetBreakpoints(&sBreakpoint, 1);
	cClient.Continue();
	TestSFTDebugStop(&cDebugger, &cClient, 7, DS_DataBreakpoint, 0x008029);
	AssertSize(1, cClient.GetStopData(&uiByte, 1));
	AssertIntHex(0x56, uiByte);
	cClient.SetBreakpoints(NULL, 0);

	//Count is a function: each of its calls is 4 instructions, of 5, 2, 5 and 6 cycles.
	cProgram.Init();
	psFunction = cProgram.masFunctions.Add();
	psFunction->uiStart = 0x008020;
	psFunction->uiEnd = 0x00802A;
	cClient.Profile(&cProgram);
	cClient.Continue();
	for (i = 0; i < 20; i++)
	{
		cDebugger.Tick(TEST_SFT_BUDGET);
		cClient.Poll(1);
	}
	AssertTrue(cClient.IsRunning());
	cClient.Pause();
	AssertTrue(TestSFTDebugWait(&cDebugger, &cClient, &CDebugClient::NumStops, 8));
	cClient.EndProfile();
	AssertTrue(TestSFTDebugWait(&cDebugger, &cClient, &CDebugClient::NumProfileCounts, 1));
	cCounts.Init();
	AssertTrue(cClient.GetProfileCounts(&cCounts));
	AssertTrue(cCounts.Fits(&cProgram));
	AssertTrue(cCounts.masFunctions.Get(0)->ulliCalls > 100);
	cCounts.Kill();
	cProgram.Kill();

	//The window's Reset, as the runner does it.
	cDebugger.Reset();
	TestSFTDebugStop(&cDebugger, &cClient, 9, DS_Reset, 0x008000);
	AssertFalse(cSFT.IsSwapped());
	AssertSize(0, cClient.NumErrors());

	cClient.Kill();
	cChannel.Kill();
	cDebugger.Kill();
	cTarget.Kill();
	cSFT.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSFTDebug(void)
{
	BeginTests();

	TestSFTDebugTarget();
	TestSFTDebugStepsAsItRuns();
	TestSFTDebugger();

	TestStatistics();
}
