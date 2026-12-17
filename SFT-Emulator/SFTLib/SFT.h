#ifndef __SFT_H__
#define __SFT_H__
#include "BaseLib/Chars.h"
#include "BaseLib/PrimitiveTypes.h"
#include "MicroprocessorLib/FastW65C816.h"


#define SFT_MEMORY_SIZE			0x80000		//The ROM, RAM0 and RAM1: 512KB each.
#define SFT_RAM_SIZE			0x100000	//RAM0 and RAM1.

//A23 to A19 choose what is at an address.
#define SFT_SELECT_SHIFT		19
#define SFT_ROM_OR_RAM0			0x00		//$000000: the ROM at reset, RAM0 once they have changed places.
#define SFT_RAM1				0x01		//$080000
#define SFT_RAM0_OR_ROM			0x02		//$100000
#define SFT_IO					0x07		//$380000

#define SFT_IO_REGISTERS		0x07		//A0 to A2 choose one of its registers:
#define SFT_IO_SWAP				0
#define SFT_IO_SWAP_ON			0x40		//SFT_IO_SWAP: RAM0 is at $000000 and the ROM at $100000.

#define SFT_OPEN_BUS			0xFF		//What an address with nothing at it reads (EmulatorPlan.txt Q4: a guess).


//Andre's SFT board: a W65C816S, 512KB of ROM and 1MB of RAM.  It does what Hardware/Programming.md says.
//
//RAM0 and RAM1 are the processor's flat memory, at $000000 and $080000, where they are once a program is running, so
//an access to them is direct.  Everything else is by the callbacks, the ROM at $000000 before the swap too.
//
//Time is counted in the processor's clock cycles.
class CSFT
{
protected:
	CFastW65C816	mcMPU;
	uint8*			mpuiRAM;			//RAM0 then RAM1.
	uint8*			mpuiROM;
	bool			mbSwapped;
	uint64			muiInstructions;

public:
	void			Init(void);
	void			Kill(void);

	bool			LoadROM(const char* szFilename, CChars* pszError);
	void			Reset(void);
	uint64			Run(uint64 uiCycles);

	CFastW65C816*	GetMPU(void);
	bool			IsSwapped(void) const;
	uint64			NumCycles(void) const;
	uint64			NumInstructions(void) const;

	uint8			Read(uint32 uiAddress);
	void			Write(uint32 uiAddress, uint8 uiValue);
	uint8*			MemoryAt(uint32 uiAddress);

protected:
	void			SetSwapped(bool bSwapped);
	uint8			ReadIO(uint32 uiRegister);
	void			WriteIO(uint32 uiRegister, uint8 uiValue);
};


#endif // __SFT_H__
