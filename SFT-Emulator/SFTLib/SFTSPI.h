#ifndef __SFT_SPI_H__
#define __SFT_SPI_H__
#include "SFTSDCard.h"


#define SFT_SPI_COUNTS		32			//The port's counter for eight clocks, four counts each.
#define SFT_SPI_COUNT		2			//The CPU clocks in a count at the fastest setting; each one more is twice as many.


//The board's SPI port, to its SD card socket, as its CPLD makes it: two shift registers and a counter.  Starting it only
//sets the counter back, so a start before the last eight clocks are done goes on from the bit the registers had got to, and
//the card is left part of the way through a byte.  Zeros go in behind the byte being sent, so it's loaded again for each
//byte, whatever it was.  The clocks are caught up with when a register is used.
class CSFTSPI
{
protected:
	CSFTSDCard	mcCard;
	bool		mbSelected;
	uint8		muiSend;
	uint8		muiReceive;
	int			miCount;			//SFT_SPI_COUNTS when it has finished.
	uint64		muiCountLength;		//In CPU clocks.
	uint64		muiCycle;			//The cycle miCount was reached at.

public:
	void		Init(void);
	void		Kill(void);

	void		Reset(uint64 uiCycle);
	void		Choose(bool bSelect, int iClock, uint64 uiCycle);
	void		Load(uint8 uiByte, uint64 uiCycle);
	void		Start(uint64 uiCycle);
	uint8		Read(uint64 uiCycle);
	bool		IsDone(uint64 uiCycle);

	CSFTSDCard*	GetCard(void);

protected:
	void		CatchUp(uint64 uiCycle);
};


#endif // __SFT_SPI_H__
