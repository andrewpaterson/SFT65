#ifndef __SFT_KEYBOARD_H__
#define __SFT_KEYBOARD_H__
#include "BaseLib/Mutex.h"
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/QueueTemplate.h"


#define SFT_KEYBOARD_NONE			0x00		//What is read when no key is waiting, as in Andre's ATtiny4313 program.

//Some of the codes Andre's program sends (Hardware/Board Reconstruction.md, "The microcontroller's programs").
#define SFT_KEYBOARD_CAPS_LOCK		0x01
#define SFT_KEYBOARD_UP				0x04
#define SFT_KEYBOARD_LEFT			0x05
#define SFT_KEYBOARD_DOWN			0x06
#define SFT_KEYBOARD_RIGHT			0x07
#define SFT_KEYBOARD_CONTROL_A		128			//To 153 for Control and Z.
#define SFT_KEYBOARD_ALT_A			160			//To 185.
#define SFT_KEYBOARD_ESCAPE_A		192			//To 217: Escape held and a letter.
#define SFT_KEYBOARD_F1				224			//To 235 for F12.

#define SFT_KEYBOARD_REPEAT_DELAY	(SFT_CLOCK_RATE / 2)		//Ticks: a PS/2 keyboard's own, unless it is told otherwise.
#define SFT_KEYBOARD_REPEAT_PERIOD	(SFT_CLOCK_RATE / 11)
#define SFT_KEYBOARD_WAITING		16			//Bytes nobody has read; more are lost.


enum ESFTKeyScan
{
	SKS_Plain,			//Its code, and F0 and its code as it comes up.
	SKS_Extended,		//The same with E0 first.
	SKS_PrintScreen,	//E0 12 E0 7C, and E0 F0 7C E0 F0 12; it repeats E0 7C.
	SKS_Pause,			//E1 14 77 E1 F0 14 F0 77 as it goes down, nothing as it comes up, and no repeat.
};


//A key of the host's as a PS/2 keyboard has it, by its name in InputLib: what it sends, in scan code set 2.
struct SSFTKey
{
	const char*		szName;
	uint8			uiCode;
	ESFTKeyScan		eScan;
};


struct SSFTKeyEvent
{
	const SSFTKey*	psKey;
	bool			bDown;
};


//The board's PS/2 keyboard and the microcontroller that decodes it.  The keyboard sends its scan codes as keys go down
//and up, and the code of the last to go down again and again while it's held.  The microcontroller runs them through
//Andre's decoder (Convert_Keyboard_Code, the same in his ATtiny4313 and AVR64DD32 programs) and keeps what it gives for
//the board to read, a byte at a time.  Key is given the host's keys, on any thread; what is held is worked out as the
//board reads, in its own time (ticks of SFT_CLOCK_RATE).
class CSFTKeyboard
{
protected:
	CMutex							mcEventsMutex;
	CQueueTemplate<SSFTKeyEvent>	mcEvents;			//Under it.

	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	CQueueTemplate<uint8>			mcBytes;			//The rest is the board's thread's.
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	const SSFTKey*					mpsHeld;			//The key that repeats: the last to go down.  NULL for none.
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint64							muiRepeat;			//When it next does.

	//The decoder's: the keys it takes to be held, and whether it drops the next byte.
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	bool							mbShift;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	bool							mbControl;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	bool							mbAlt;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	bool							mbEscape;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	bool							mbDropNext;

public:
	void	Init(void);
	void	Kill(void);

	void	Reset(void);
	bool	Key(const char* szName, bool bDown);
	uint8	Read(uint64 uiTick);

protected:
	void	ResetDecoder(void);
	void	TakeEvents(uint64 uiTick);
	void	Event(const SSFTKeyEvent* psEvent, uint64 uiTick);
	void	Down(const SSFTKey* psKey);
	void	Up(const SSFTKey* psKey);
	void	Repeat(const SSFTKey* psKey);
	void	Scan(uint8 uiByte);
	uint8	Decode(uint8 uiByte);
	void	Send(uint8 uiByte);
};


#endif // __SFT_KEYBOARD_H__
