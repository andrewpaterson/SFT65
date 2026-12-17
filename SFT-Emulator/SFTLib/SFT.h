#ifndef __SFT_H__
#define __SFT_H__
#include "BaseLib/Chars.h"
#include "BaseLib/PrimitiveTypes.h"
#include "MicroprocessorLib/FastW65C816.h"
#include "SFTKeyboard.h"
#include "SFTPads.h"
#include "SFTSerial.h"
#include "SFTSPI.h"
#include "SFTVideo.h"


#define SFT_MEMORY_SIZE			0x80000		//The ROM, RAM0 and RAM1: 512KB each.
#define SFT_RAM_SIZE			0x100000	//RAM0 and RAM1.

//A23 to A19 choose what is at an address.
#define SFT_SELECT_SHIFT		19
#define SFT_ROM_OR_RAM0			0x00		//$000000: the ROM at reset, RAM0 once they have changed places.
#define SFT_RAM1				0x01		//$080000
#define SFT_RAM0_OR_ROM			0x02		//$100000
#define SFT_VIDEO_RAM			0x04		//$200000
#define SFT_VIDEO				0x05		//$280000
#define SFT_SERIAL				0x06		//$300000
#define SFT_IO					0x07		//$380000

#define SFT_IO_REGISTERS		0x07		//A0 to A2 choose one of its registers:
#define SFT_IO_SWAP				0
#define SFT_IO_SPI_DATA			1
#define SFT_IO_SPI_START		2			//Anything written starts the eight clocks.
#define SFT_IO_PAD_LOW			3			//A, X, L and R, and four bits of nothing.
#define SFT_IO_PAD_HIGH			4			//B, Y, Select, Start, Up, Down, Left and Right.
#define SFT_IO_CONTROL			5
#define SFT_IO_KEYBOARD			7
#define SFT_IO_SWAP_ON			0x40		//SFT_IO_SWAP: RAM0 is at $000000 and the ROM at $100000.
#define SFT_IO_CONTROL_CLOCK	0x07		//SFT_IO_CONTROL: the SPI clock, 0 the fastest.
#define SFT_IO_CONTROL_DONE		0x08		//Read only: the last byte has been sent.
#define SFT_IO_CONTROL_CARD		0x10		//The SD card is selected.
#define SFT_IO_CONTROL_PAD_1	0x20		//The pad registers are the first pad's, not the second's.
#define SFT_IO_CONTROL_LED		0x40
#define SFT_IO_CONTROL_NO_CARD	0x80		//Read only: the socket's switch, which a card closes (EmulatorPlan.txt Q9).
#define SFT_IO_CONTROL_WRITTEN	0x77		//The bits that read back as they were written.

#define SFT_CLOCK_RATE			12500000	//Ticks a second: a tick is a cycle of the fast clock.
#define SFT_SLOW_CYCLE_TICKS	2			//A cycle of the slow clock, 6.25MHz.

#define SFT_OPEN_BUS			0xFF		//What an address with nothing at it reads (a resistor array pulls the bus up).


class CDebugProfiler;


//Andre's SFT board: a W65C816S, 512KB of ROM, 1MB of RAM, its video, its serial chip, its keyboard, its game pads and
//its SD card.  It does what Hardware/Programming.md says.
//
//RAM0 and RAM1 are the processor's flat memory, at $000000 and $080000, where they are once a program is running, so
//an access to them is direct.  Everything else is by the callbacks, the ROM at $000000 before the swap too.
//
//Run cuts its time into chunks that end where a device does something by itself, so an interrupt is raised on the
//instruction it should be.  The video and its timer count the processor's cycles; what keeps real time counts ticks of
//SFT_CLOCK_RATE (GetTicks), as a cycle is longer on the slow clock.
class CSFT
{
protected:
	CFastW65C816	mcMPU;
	uint8*			mpuiRAM;			//RAM0 then RAM1.
	uint8*			mpuiROM;
	CSFTVideo		mcVideo;
	CSFTSerial		mcSerial;
	CSFTKeyboard	mcKeyboard;
	CSFTPads		mcPads;
	CSFTSPI			mcSPI;
	uint8			muiControl;			//What was last written to SFT_IO_CONTROL.
	bool			mbSwapped;
	uint64			muiChunkEnd;		//Where Run looks at the devices next.
	uint64			muiClockCycle;		//The cycle and tick the clock was last chosen at.
	uint64			muiClockTick;
	uint64			muiInstructions;
	CDebugProfiler*	mpcProfiler;		//Told of each instruction, while there is one.

public:
	void			Init(void);
	void			Kill(void);

	bool			LoadROM(const char* szFilename, CChars* pszError);
	void			Reset(void);
	uint64			Run(uint64 uiCycles);
	bool			Step(void);
	void			SetProfiler(CDebugProfiler* pcProfiler);

	CFastW65C816*	GetMPU(void);
	CSFTVideo*		GetVideo(void);
	CSFTSerial*		GetSerial(void);
	CSFTKeyboard*	GetKeyboard(void);
	CSFTPads*		GetPads(void);
	CSFTSDCard*		GetCard(void);
	bool			IsLEDOn(void) const;
	bool			IsSwapped(void) const;
	uint64			NumCycles(void) const;
	uint64			GetTicks(void) const;
	uint64			NumInstructions(void) const;

	uint8			Read(uint32 uiAddress);
	void			Write(uint32 uiAddress, uint8 uiValue);
	uint8*			MemoryAt(uint32 uiAddress);

protected:
	bool			StepMPU(void);
	void			SetSwapped(bool bSwapped);
	void			CatchUpDevices(void);
	uint64			NextDeviceEvent(void);
	uint64			TickToCycle(uint64 uiTick) const;
	void			DevicesChanged(void);
	bool			IsInterrupting(void) const;
	void			WriteVideo(uint32 uiRegister, uint8 uiValue);
	uint8			ReadSerial(uint32 uiRegister);
	uint8			ReadIO(uint32 uiRegister);
	uint8			ReadControl(void);
	void			WriteIO(uint32 uiRegister, uint8 uiValue);
	void			WriteControl(uint8 uiValue);
};


#endif // __SFT_H__
