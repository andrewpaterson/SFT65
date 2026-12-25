#ifndef __SFT_EMULATOR_H__
#define __SFT_EMULATOR_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "InputLib/Input.h"
#include "InputLib/NativeInput.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/FileChooser.h"
#include "WindowLib/MenuBar.h"
#include "WindowLib/MessageDialog.h"
#include "WindowLib/NativeSoundFactory.h"
#include "WindowLib/NativeWindowFactory.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowInputSource.h"
#include "EmulatorDebugLib/DebugLaunch.h"
#include "EmulatorDebugLib/EmulatorDebugger.h"
#include "EmulatorLib/EmulatorScreenDraw.h"
#include "EmulatorLib/SNESKeys.h"
#include "EmulatorLib/SNESMappingDialog.h"
#include "SFTLib/SFT.h"
#include "SFTLib/SFTDebugTarget.h"
#include "SFTLib/SFTSerialLine.h"
#include "SFTEmulatorRunner.h"
#include "SFTEmulatorTick.h"
#include "SFTMenuListener.h"


//Relative to the emulator's directory (SFT-Emulator/SFTEmulator), as Visual Studio runs it.
#define SFT_EMULATOR_ROM			"../TestSFTLib/TestSFTLib/Input/Maki.hex"	//Without --rom.
#define SFT_EMULATOR_KEYS			"SNESMappings.xml"	//Key Mappings' file.  Without it there are only CSNESKeys's own.
#define SFT_EMULATOR_PAD_KEYS		"Arrows"			//The first pad's mapping to start with.  The second isn't plugged in.
#define SFT_EMULATOR_ARGUMENT_ROM	"--rom"			//The program: an Intel hex file, as Andre65's make.bat makes.
#define SFT_EMULATOR_ARGUMENT_FAST	"--fast"		//The board runs as fast as the host can, not at its clock's rate.
#define SFT_EMULATOR_ARGUMENT_OUT	"--serial-out"	//A file what the board sends on its serial line is written to.
#define SFT_EMULATOR_ARGUMENT_IN	"--serial-in"	//A file sent to the board on it.
#define SFT_EMULATOR_ARGUMENT_PORT	"--serial-tcp"	//A port of this computer for a terminal program (PuTTY's Raw) to join it at.
#define SFT_EMULATOR_ARGUMENT_CARD	DEBUG_ARGUMENT_CARD	//The SD card: an image of a whole one.  The file isn't changed.
#define SFT_EMULATOR_ARGUMENT_KEEP	"--keep-card"	//A file the card is written to as the emulator closes.
#define SFT_EMULATOR_ARGUMENT_GDI	"--gdi"			//The window drawn and presented through GDI (X11Lib on Linux), not Vulkan.
#define SFT_EMULATOR_ARGUMENT_SECONDS	"--seconds"	//The window closes after that many seconds.
#define SFT_EMULATOR_ARGUMENT_FRAMES	"--frames"	//SFTEmulatorRef: a folder pictures of its window are saved in.
#define SFT_EMULATOR_ARGUMENT_INPUT	"--input"	//SFTEmulatorRef: the script of keys and the pointer (SFTRefInput.h).


//The emulator: the SFT board in a window with a menu bar, which shows what the board's VGA connector does, as big as fits
//by a whole number.  SFTEmulatorRun makes it, adds it to the root, runs it and removes it from the root.  The board runs
//on a thread of its own (CSFTEmulatorRunner) while the window shows, and anything else that changes it pauses that first, but
//for what can be given to it as it runs: its keys, its pads' buttons and its serial line's bytes.
//
//With one of DebugLaunch.h's arguments a debugger (HCP65-IDE) can attach to it, and then runs it.
class CSFTEmulatorApp : public CObject
{
CONSTRUCTABLE(CSFTEmulatorApp);
DESTRUCTABLE(CSFTEmulatorApp);
protected:
	CSFT						mcSFT;
	CSFTDebugTarget				mcDebugTarget;
	CEmulatorDebugger			mcDebugger;
	CSFTEmulatorRunner			mcRunner;
	CSFTSerialLine				mcSerialLine;		//What the board sends is printed, whatever else is joined to it.
	CSNESKeys					mcSNESKeys;			//The host's keys that are the pads' buttons.
	CChars						mszROM;				//The file the ROM was read from.
	CChars						mszCard;			//The SD card's, or empty.
	CChars						mszKeepCard;		//--keep-card's file, or empty.
	int64						miStopTime;			//--seconds, in milliseconds, or -1.
	Ptr<CWindow>				mpWindow;
	Ptr<CWindowTheme>			mpTheme;
	SDialogLook					msDialogLook;
	Ptr<CMenuBar>				mpMenuBar;
	CSFTMenuListener			mcMenuListener;
	Ptr<CSFTEmulatorTick>		mpTick;
	Ptr<CEmulatorScreenDraw>	mpScreenDraw;
	Ptr<CCanvas>				mpScreen;
	Ptr<CFileChooser>			mpFileChooser;		//While it's shown.
	Ptr<CMessageDialog>			mpMessageDialog;	//While it's shown.
	Ptr<CSNESMappingDialog>		mpMappingDialog;	//While it's shown.
	Ptr<CInput>					mpInput;
	Ptr<CWindowInputSource>		mpInputSource;
	CComponentInput				mcComponentInput;
	bool						mbValid;
	bool						mbInputs;			//The menu listener and the component input are initialised.

public:
	void	Init(void);
	bool	Setup(CNativeWindowFactory* pcNativeFactory, CNativeSoundFactory* pcSoundFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[]);
	void	Class(void) override;
	void	Free(void) override;

	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;

	bool	Run(void);

	void	Tick(void);
	void	ShowOpenROM(void);
	void	ShowInsertCard(void);
	void	ShowSaveCard(void);
	void	RemoveCard(void);
	void	ShowKeyMappings(void);

	void	KeyDownAction(SComponentInputEvent* psEvent);
	void	KeyUpAction(SComponentInputEvent* psEvent);

protected:
	bool	ParseArguments(int argc, char* argv[]);
	bool	JoinSerialLine(int argc, char* argv[]);
	bool	LoadROM(const char* szFilename);
	bool	InsertCard(const char* szFilename);
	bool	KeepCard(void);
	bool	MakeWindow(CNativeWindowFactory* pcNativeFactory, CNativeSoundFactory* pcSoundFactory);
	bool	MakeInput(CNativeInput* pcNativeInput, const char* szInputDirectory);
	bool	ChooseFile(const char* szTitle, bool bSave, SFileChooserType* asTypes, size uiNumTypes, CChars* pszFilename);
	void	ShowMessage(const char* szTitle, const char* szMessage);
};


void SFTEmulatorInit(void);
void SFTEmulatorKill(void);
bool SFTEmulatorRun(CNativeWindowFactory* pcNativeFactory, CNativeSoundFactory* pcSoundFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[]);


#endif // __SFT_EMULATOR_H__
