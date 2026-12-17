#ifndef __SFT_PADS_H__
#define __SFT_PADS_H__
#include "BaseLib/Chars.h"
#include "EmulatorLib/SNESControllers.h"


#define SFT_PADS_CLOCK		256			//CPU clocks to a bit, at either speed.
#define SFT_PADS_BITS		16
#define SFT_PADS_LAST_BITS	0xF000		//The four bits after the buttons, as SNES_* are: 1s (EmulatorPlan.txt Q6).


//The board's two SNES pads.  The board reads the one chosen by itself, over and over, a bit every SFT_PADS_CLOCK of the
//processor's cycles, and shows a whole read once it has it.  If the other is chosen half way through, that read has some
//of the bits of each.  The buttons are set on the window's thread (CSNESControllers) and seen as the next read starts.
class CSFTPads : public CSNESControllers
{
protected:
	volatile uint16	mauiButtons[SNES_CONTROLLERS];		//SNES_* bits.  0 with no pad plugged in.
	CChars			maszKeys[SNES_CONTROLLERS];			//The window's: the key mapping each is given, "" for no pad.

	int				miPad;				//The one being read.
	uint16			muiShown;			//The last whole read: the first bit the pad sends is the highest.
	uint16			muiReading;
	uint16			mauiLatched[SNES_CONTROLLERS];
	int				miBit;				//The next to be read.
	uint64			muiNextBit;			//The cycle it is read at.

public:
	void		Init(void);
	void		Kill(void);

	void		Reset(uint64 uiCycle);
	void		Choose(int iPad, uint64 uiCycle);
	uint16		Read(uint64 uiCycle);

	void		SetButtons(int iController, uint16 uiButtons) override;
	void		SetKeys(int iController, const char* szKeys) override;
	const char*	GetKeys(int iController) override;

protected:
	void		CatchUp(uint64 uiCycle);
	void		Latch(void);
};


#endif // __SFT_PADS_H__
