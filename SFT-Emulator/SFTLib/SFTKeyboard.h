#ifndef __SFT_KEYBOARD_H__
#define __SFT_KEYBOARD_H__
#include "BaseLib/Mutex.h"
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/QueueTemplate.h"


//EmulatorPlan.txt Q1 to Q3: guesses, until the microcontroller's program is found.
#define SFT_KEYBOARD_NONE			0x00		//What is read when no key is waiting.
#define SFT_KEYBOARD_MODIFIERS		0x80		//With the modifiers held: sent when they change.
#define SFT_KEYBOARD_SHIFT			0x01
#define SFT_KEYBOARD_CONTROL		0x02
#define SFT_KEYBOARD_ALT			0x04

#define SFT_KEYBOARD_REPEAT_DELAY	(SFT_CLOCK_RATE / 2)		//Ticks: a PS/2 keyboard's own, unless it is told otherwise.
#define SFT_KEYBOARD_REPEAT_PERIOD	(SFT_CLOCK_RATE / 11)
#define SFT_KEYBOARD_WAITING		16			//Bytes nobody has read; more are lost.


//A key of the host's as the keyboard has it, by its name in InputLib.
struct SSFTKey
{
	const char*	szName;
	uint8		uiCharacter;
	uint8		uiShifted;
};


struct SSFTKeyEvent
{
	const SSFTKey*	psKey;			//NULL for a modifier.
	uint8			uiModifier;
	bool			bDown;
};


//The board's PS/2 keyboard and the microcontroller that decodes it: ASCII as a key goes down, again and again while it's
//held, and the modifiers held whenever that changes.  Key is given the host's keys, on any thread; the board reads a byte
//at a time.  What is held is worked out as the board reads, in its own time (ticks of SFT_CLOCK_RATE).
class CSFTKeyboard
{
protected:
	CMutex							mcEventsMutex;
	CQueueTemplate<SSFTKeyEvent>	mcEvents;			//Under it.

	CQueueTemplate<uint8>			mcBytes;			//The rest is the board's thread's.
	uint8							muiModifiers;
	bool							mbCapsLock;
	const SSFTKey*					mpsHeld;			//The key that repeats: the last to go down.  NULL for none.
	uint64							muiRepeat;			//When it next does.

public:
	void	Init(void);
	void	Kill(void);

	void	Reset(void);
	bool	Key(const char* szName, bool bDown);
	uint8	Read(uint64 uiTick);

protected:
	void	TakeEvents(uint64 uiTick);
	void	Event(const SSFTKeyEvent* psEvent, uint64 uiTick);
	void	SendKey(const SSFTKey* psKey);
	void	Send(uint8 uiByte);
};


#endif // __SFT_KEYBOARD_H__
