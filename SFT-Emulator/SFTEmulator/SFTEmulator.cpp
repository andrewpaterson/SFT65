#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/FontColours.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/JewelImageGenerator.h"
#include "WindowLib/JewelTheme.h"
#include "SFTEmulator.h"


//The window to start with: the picture four times as big, and room for the menu bar.
#define SFT_EMULATOR_WINDOW_WIDTH	(SFT_VIDEO_WIDTH * 4 + 40)
#define SFT_EMULATOR_WINDOW_HEIGHT	(SFT_VIDEO_HEIGHT * 4 + 80)


//Open ROM's types of file.
static SFileChooserType gasSFTEmulatorROMTypes[] =
{
	{ "Intel hex files (*.hex)", "hex" },
	{ "All files", NULL },
};


//Insert Card's and Save Card's.
static SFileChooserType gasSFTEmulatorCardTypes[] =
{
	{ "Card images (*.img)", "img" },
	{ "All files", NULL },
};


//////////////////////////////////////////////////////////////////////////
//
// The board, before anything is in its ROM.
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorApp::Init(void)
{
	PreInit();

	mcSFT.Init();
	mcDebugTarget.Init(&mcSFT);
	mcDebugger.Init();
	mcRunner.Init(&mcSFT, &mcDebugger);
	mcSerialLine.Init(mcSFT.GetSerial());
	mcSerialLine.SetPrint(stdout);
	mcSNESKeys.Init();
	mcSNESKeys.Load(SFT_EMULATOR_KEYS);
	mcSNESKeys.Attach(mcSFT.GetPads());
	mcSNESKeys.SetController(0, mcSNESKeys.FindMapping(SFT_EMULATOR_PAD_KEYS));
	mszROM.Init();
	mszCard.Init();
	mszKeepCard.Init();
	miStopTime = -1;
	memset(&msDialogLook, 0, sizeof(msDialogLook));
	mbValid = false;
	mbInputs = false;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The board's ROM and the window.  The devices are described by the XML
// in szInputDirectory; pcNativeInput (the platform's keyboard and mouse)
// is added to them.  Run fails if anything here did.
// Call it once the app is in the root, so that what is made here is
// built under the root rather than as an unrooted graph.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTEmulatorApp::Setup(CNativeWindowFactory* pcNativeFactory, CNativeSoundFactory* pcSoundFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[])
{
	mbValid = ParseArguments(argc, argv) && MakeWindow(pcNativeFactory, pcSoundFactory) && MakeInput(pcNativeInput, szInputDirectory);
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSFTEmulatorApp::ParseArguments(int argc, char* argv[])
{
	const char*	szROM;
	const char*	szCard;
	const char*	szKeepCard;
	const char*	szSeconds;
	int			i;

	for (i = 1; i < argc; i++)
	{
		if (StringCompare(argv[i], SFT_EMULATOR_ARGUMENT_FAST) == 0)
		{
			mcRunner.SetFast(true);
		}
	}
	szROM = DebugLaunchValue(argc, argv, SFT_EMULATOR_ARGUMENT_ROM);
	szCard = DebugLaunchValue(argc, argv, SFT_EMULATOR_ARGUMENT_CARD);
	szKeepCard = DebugLaunchValue(argc, argv, SFT_EMULATOR_ARGUMENT_KEEP);
	if (szKeepCard)
	{
		mszKeepCard.Set(szKeepCard);
	}
	szSeconds = DebugLaunchValue(argc, argv, SFT_EMULATOR_ARGUMENT_SECONDS);
	if (szSeconds)
	{
		miStopTime = (int64)atoi(szSeconds) * 1000;
	}
	return LoadROM(szROM ? szROM : SFT_EMULATOR_ROM) && (!szCard || InsertCard(szCard)) && JoinSerialLine(argc, argv) &&
		   mcDebugger.ParseArguments(argc, argv) && (!mcDebugger.IsEnabled() || mcDebugger.Start(&mcDebugTarget));
}


//////////////////////////////////////////////////////////////////////////
//
// What the arguments say is at the far end of the board's serial line.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTEmulatorApp::JoinSerialLine(int argc, char* argv[])
{
	const char*	szOutput;
	const char*	szInput;
	const char*	szPort;

	szOutput = DebugLaunchValue(argc, argv, SFT_EMULATOR_ARGUMENT_OUT);
	szInput = DebugLaunchValue(argc, argv, SFT_EMULATOR_ARGUMENT_IN);
	szPort = DebugLaunchValue(argc, argv, SFT_EMULATOR_ARGUMENT_PORT);
	return (!szOutput || mcSerialLine.OpenOutput(szOutput)) &&
		   (!szInput || mcSerialLine.SendFile(szInput)) &&
		   (!szPort || mcSerialLine.Listen(atoi(szPort)));
}


//////////////////////////////////////////////////////////////////////////
//
// szFilename into the ROM, and the reset button.  Logged if it can't be:
// the board is then left as it was.  The runner is paused, or not started.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: what is loaded, what is said if it can't be and the reset are all there is of either.
bool CSFTEmulatorApp::LoadROM(const char* szFilename)
{
	CChars	szError;
	bool	bResult;

	szError.Init();
	bResult = mcSFT.LoadROM(szFilename, &szError);
	if (bResult)
	{
		mcSFT.Reset();
		mszROM.Set(szFilename);
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Could not load the ROM [", szFilename, "]: ", szError.Text(), NULL);
	}
	szError.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of szFilename in the card socket, in place of any card there.
// Logged if it can't be.  The runner is paused, or not started.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTEmulatorApp::InsertCard(const char* szFilename)
{
	CChars	szError;
	bool	bResult;

	szError.Init();
	bResult = mcSFT.GetCard()->Insert(szFilename, &szError);
	if (bResult)
	{
		mszCard.Set(szFilename);
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Could not insert the card [", szFilename, "]: ", szError.Text(), NULL);
	}
	szError.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// --keep-card's copy of the card, once the board has stopped.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTEmulatorApp::KeepCard(void)
{
	if (mszKeepCard.Empty() || mcSFT.GetCard()->Save(mszKeepCard.Text()))
	{
		return true;
	}
	gcLogger.Error2(__METHOD__, " Could not write the card to [", mszKeepCard.Text(), "].", NULL);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The menu bar along the top, over the board's screen.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTEmulatorApp::MakeWindow(CNativeWindowFactory* pcNativeFactory, CNativeSoundFactory* pcSoundFactory)
{
	Ptr<CGridContainer>		pMain;
	Ptr<CClearCanvasDraw>	pBackground;
	Ptr<CFont>				pWhite;
	Ptr<CFont>				pDimFont;
	Ptr<CFontColours>		pFontColours;

	OTMallocHeld<CEmulatorScreenDraw>(mpScreenDraw, (ARGB32)0);  //Coloured once there is a theme.
	mpScreenDraw->SetScreen(mcSFT.GetVideo());
	OTMallocHeld<CSFTEmulatorTick>(mpTick, this, &mcRunner, miStopTime);
	pBackground = OTMalloc<CClearCanvasDraw>(0);
	OTMallocHeld<CWindow>(mpWindow, "SFT Emulator", pcNativeFactory, pcSoundFactory, mpTick, pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	mpWindow->SetContinuous(true);  //The board runs and its screen changes without telling the window.
	mpWindow->SetPartialRedraw(true);

	//The font is white and coloured as it is drawn.
	pWhite = ReadTrueTypeFont("Resources/InterVariable.ttf", "Inter 13px", 13.0f, mpWindow->GetColourOrder());
	if (pWhite.IsNull())
	{
		return false;
	}
	pFontColours = OTMalloc<CFontColours>(pWhite);
	mpTheme = CJewelTheme::CreateDarkTheme(mpWindow, pFontColours);
	pBackground->SetColour(mpTheme->GetColour(TC_Panel));
	mpScreenDraw->SetBackground(mpTheme->GetColour(TC_Editor));
	pDimFont = pFontColours->GetFont(mpTheme->GetColour(TC_DimText));
	mpTheme->GetMenuStyle()->SetDimFont(pDimFont);
	msDialogLook.Init(&mpTheme, &pDimFont);

	OTMallocHeld<CMenuBar>(mpMenuBar, mpWindow, mpTheme);
	mpMenuBar->SetAlignment(CSH_Stretch, CSV_Stretch);
	OTMallocHeld<CCanvas>(mpScreen, mpWindow, mpScreenDraw);
	mpScreen->SetDrawnEveryPaint(true);  //The board's screen changes without telling the canvas.
	mpScreen->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpScreen->SetCanGetFocus(true);
	mpScreen->AddInputAction(IAF_AnyKeyDown, NULL, this, &CSFTEmulatorApp::KeyDownAction);
	mpScreen->AddInputAction(IAF_AnyKeyUp, NULL, this, &CSFTEmulatorApp::KeyUpAction);
	pMain = OTMalloc<CGridContainer>(mpWindow);
	pMain->AddComponent(mpMenuBar, 0, 0, 1, 1, 1, 0);
	pMain->AddComponent(mpScreen, 0, 1, 1, 1, 1, 1);
	mpWindow->SetContainer(pMain);
	mpWindow->GetFocus()->SetFocus(mpScreen);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The menus and the host's keyboard and mouse.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTEmulatorApp::MakeInput(CNativeInput* pcNativeInput, const char* szInputDirectory)
{
	bool	bResult;

	mcMenuListener.Init(mpWindow, mpMenuBar, this, &mcRunner, &mcSNESKeys);
	mcMenuListener.ShowCard(mcSFT.GetCard()->HasCard());
	mpMenuBar->GetItemClickEvent()->Add(&mcMenuListener, &CSFTMenuListener::MenuItemClicked);

	OTMallocHeld<CInput>(mpInput, (CNativeInput*)NULL);
	bResult = mpInput->Read((char*)szInputDirectory);
	mpInput->AddNativeInput(pcNativeInput);
	OTMallocHeld<CWindowInputSource>(mpInputSource, mpInput);
	mcComponentInput.Init(&mpInputSource, &mpWindow);
	mbInputs = true;
	mcComponentInput.AddKeyboards();
	mcComponentInput.AddMice();
	mcComponentInput.SetRepeat(COMPONENT_INPUT_REPEAT_DELAY, COMPONENT_INPUT_REPEAT_PERIOD);
	mpWindow->SetComponentInput(&mcComponentInput);
	mpWindow->SetWindowSize(SFT_EMULATOR_WINDOW_WIDTH, SFT_EMULATOR_WINDOW_HEIGHT);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorApp::Class(void)
{
	U_Unknown(CSFT, mcSFT);
	U_Unknown(CSFTDebugTarget, mcDebugTarget);
	U_Unknown(CEmulatorDebugger, mcDebugger);
	U_Unknown(CSFTEmulatorRunner, mcRunner);
	U_Unknown(CSFTSerialLine, mcSerialLine);
	U_Unknown(CSNESKeys, mcSNESKeys);
	U_String(mszROM);
	U_String(mszCard);
	U_String(mszKeepCard);
	U_Int64(miStopTime);
	M_Pointer(mpWindow);
	M_Pointer(mpTheme);
	U_Pointer(msDialogLook.pcTheme);
	U_Pointer(msDialogLook.pcDimFont);
	U_Pointer(msDialogLook.pcWatcher);
	M_Pointer(mpMenuBar);
	U_Unknown(CSFTMenuListener, mcMenuListener);
	M_Pointer(mpTick);
	M_Pointer(mpScreenDraw);
	M_Pointer(mpScreen);
	M_Pointer(mpFileChooser);
	M_Pointer(mpMessageDialog);
	M_Pointer(mpMappingDialog);
	M_Pointer(mpInput);
	M_Pointer(mpInputSource);
	U_Unknown(CComponentInput, mcComponentInput);
	U_Bool(mbValid);
	U_Bool(mbInputs);
}


//////////////////////////////////////////////////////////////////////////
//
// Only this object's own members: the window, the menu bar and the input
// may already be freed (Run let go of them).
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorApp::Free(void)
{
	if (mbInputs)
	{
		if (mpMenuBar.IsNotNull())
		{
			mpMenuBar->GetItemClickEvent()->Remove(&mcMenuListener);
		}
		mcMenuListener.Kill();
		mcComponentInput.Kill();
	}
	msDialogLook.Kill();
	mszKeepCard.Kill();
	mszCard.Kill();
	mszROM.Kill();
	mcRunner.Kill();
	mcDebugger.Kill();
	mcDebugTarget.Kill();
	mcSNESKeys.Kill();
	mcSerialLine.Kill();
	mcSFT.Kill();
}


bool CSFTEmulatorApp::Save(CObjectWriter* pcFile) { return false; }
bool CSFTEmulatorApp::Load(CObjectReader* pcFile) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// Runs the board and the window's ticks until the window closes (if Setup
// worked), then takes the menus' listener and the component input out of
// the window.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTEmulatorApp::Run(void)
{
	if (mbValid)
	{
		mbValid = mcRunner.Start();
	}
	if (mbValid)
	{
		mpWindow->Show();
	}
	mcRunner.Stop();
	if (mbValid)
	{
		mbValid = KeepCard();
	}

	if (mbInputs)
	{
		mpWindow->CancelPosted(this);
		mpMenuBar->GetItemClickEvent()->Remove(&mcMenuListener);
		mpWindow->SetComponentInput(NULL);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// The board's new frames for the screen, and its serial line's bytes to
// and from the host.  The menus give the keys back to their buttons, but
// here they are the board's whenever no menu is open.
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorApp::Tick(void)
{
	mcSerialLine.Tick();
	mpScreenDraw->Update();
	if (mpMenuBar->GetOpenItem().IsNull() && (mpWindow->GetFocus()->GetFocussedComponent() != mpScreen))
	{
		mpWindow->GetFocus()->SetFocus(mpScreen);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Open ROM dialog, from a tick.  The board is reset with the ROM
// chosen in it; with one that can't be read it goes on as it was.
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorApp::ShowOpenROM(void)
{
	CChars	szFilename;
	bool	bLoaded;

	szFilename.Init(mszROM);
	if (ChooseFile("Open ROM", false, gasSFTEmulatorROMTypes, sizeof(gasSFTEmulatorROMTypes) / sizeof(SFileChooserType), &szFilename))
	{
		mcRunner.Pause();
		bLoaded = LoadROM(szFilename.Text());
		mcRunner.Resume();
		if (!bLoaded)
		{
			ShowMessage("Open ROM", "That file is not an Intel hex file that fits in the ROM.");
		}
	}
	szFilename.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The Insert Card dialog, from a tick.  The board isn't reset: it's as if
// the card were pushed in while it runs.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: one reads the file and one writes it; the rest of each is its words.
void CSFTEmulatorApp::ShowInsertCard(void)
{
	CChars	szFilename;
	bool	bInserted;

	szFilename.Init(mszCard);
	if (ChooseFile("Insert Card", false, gasSFTEmulatorCardTypes, sizeof(gasSFTEmulatorCardTypes) / sizeof(SFileChooserType), &szFilename))
	{
		mcRunner.Pause();
		bInserted = InsertCard(szFilename.Text());
		mcRunner.Resume();
		mcMenuListener.ShowCard(mcSFT.GetCard()->HasCard());
		if (!bInserted)
		{
			ShowMessage("Insert Card", "That file is not an image of a card: a whole number of 512 byte sectors.");
		}
	}
	szFilename.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The Save Card dialog, from a tick: the card as it is now, to any file.
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorApp::ShowSaveCard(void)
{
	CChars	szFilename;
	bool	bSaved;

	szFilename.Init(mszCard);
	if (ChooseFile("Save Card", true, gasSFTEmulatorCardTypes, sizeof(gasSFTEmulatorCardTypes) / sizeof(SFileChooserType), &szFilename))
	{
		mcRunner.Pause();
		bSaved = mcSFT.GetCard()->Save(szFilename.Text());
		mcRunner.Resume();
		if (!bSaved)
		{
			ShowMessage("Save Card", "Could not write that file.");
		}
	}
	szFilename.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the card out, and what was written to it since it was last saved
// with it.
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorApp::RemoveCard(void)
{
	mcRunner.Pause();
	mcSFT.GetCard()->Remove();
	mcRunner.Resume();
	mcMenuListener.ShowCard(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A file chooser at pszFilename, which is the file chosen if one was.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTEmulatorApp::ChooseFile(const char* szTitle, bool bSave, SFileChooserType* asTypes, size uiNumTypes, CChars* pszFilename)
{
	CColourFormatHelper	cFormat;
	Ptr<CImageCel>		pFolderIcon;
	Ptr<CImageCel>		pFileIcon;
	bool				bChosen;

	mpWindow->GetColourFormat(&cFormat);
	pFolderIcon = CJewelImageGenerator::CreateFolder(mpTheme->GetColour(TC_Icon), &cFormat);
	pFileIcon = CJewelImageGenerator::CreateFile(mpTheme->GetColour(TC_Icon), &cFormat);
	OTMallocHeld<CFileChooser>(mpFileChooser, mpWindow, &msDialogLook, szTitle, bSave, pszFilename->Text(), asTypes, uiNumTypes, pFolderIcon, pFileIcon);
	bChosen = mpFileChooser->Show();
	if (bChosen)
	{
		pszFilename->Set(mpFileChooser->GetChosen());
	}
	mpFileChooser = NULL;
	return bChosen;
}


//////////////////////////////////////////////////////////////////////////
//
// The pads' key mappings dialog, at the first pad's, from a tick.  On OK
// the mapping named is made or changed, they are all written to
// SFT_EMULATOR_KEYS, and the first pad has it.
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorApp::ShowKeyMappings(void)
{
	const char*	aszKeys[SNES_KEYS_BUTTONS];
	size		uiMapping;
	int			i;

	OTMallocHeld<CSNESMappingDialog>(mpMappingDialog, mpWindow, &msDialogLook, mpTheme, &mcSNESKeys, mcSNESKeys.GetController(0));
	if (mpMappingDialog->Show())
	{
		for (i = 0; i < SNES_KEYS_BUTTONS; i++)
		{
			aszKeys[i] = mpMappingDialog->GetKey(i);
		}
		uiMapping = mcSNESKeys.SetMapping(mpMappingDialog->GetMappingName(), aszKeys);
		if (uiMapping == SNES_KEYS_NONE)
		{
			ShowMessage("Key Mappings", "A mapping needs a name, and there can be only so many.");
		}
		else
		{
			mcSNESKeys.SetController(0, uiMapping);
			if (!mcSNESKeys.Save(SFT_EMULATOR_KEYS))
			{
				ShowMessage("Key Mappings", "Could not write " SFT_EMULATOR_KEYS ".");
			}
		}
		mcMenuListener.ShowMappings();
	}
	mpMappingDialog = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// One of the host's keys while the screen has the focus: a pad whose
// mapping has it, and the keyboard too, so that every key still types.
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorApp::KeyDownAction(SComponentInputEvent* psEvent)
{
	if (psEvent->szName)
	{
		mcSNESKeys.Key(psEvent->szName, true);
		mcSFT.GetKeyboard()->Key(psEvent->szName, true);
	}
}


void CSFTEmulatorApp::KeyUpAction(SComponentInputEvent* psEvent)
{
	if (psEvent->szName)
	{
		mcSNESKeys.Key(psEvent->szName, false);
		mcSFT.GetKeyboard()->Key(psEvent->szName, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szMessage and an OK button, from a tick.
//
//////////////////////////////////////////////////////////////////////////
void CSFTEmulatorApp::ShowMessage(const char* szTitle, const char* szMessage)
{
	OTMallocHeld<CMessageDialog>(mpMessageDialog, mpWindow, &msDialogLook, szTitle, szMessage);
	mpMessageDialog->GetDialog()->SetCancelCaption(NULL);
	mpMessageDialog->Show();
	mpMessageDialog = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The libraries the emulator needs, before a main makes anything, and after
// it has let go of it all.
//
//////////////////////////////////////////////////////////////////////////
void SFTEmulatorInit(void)
{
	gcLogger.Init();
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();
}


void SFTEmulatorKill(void)
{
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();

	gcLogger.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator, held by the root while it runs.  False if it couldn't.
//
//////////////////////////////////////////////////////////////////////////
bool SFTEmulatorRun(CNativeWindowFactory* pcNativeFactory, CNativeSoundFactory* pcSoundFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[])
{
	Ptr<CSFTEmulatorApp>	pApp;
	bool					bResult;

	//Validating every object each time one changes is too slow for the text's glyphs.  They are validated once at the end.
	gcObjects.DisableValidation();

	pApp = OTMallocHeldByRoot<CSFTEmulatorApp>();
	bResult = pApp->Setup(pcNativeFactory, pcSoundFactory, pcNativeInput, szInputDirectory, argc, argv) && pApp->Run();
	ORoot()->Remove(pApp);
	pApp = NULL;

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	return bResult;
}
