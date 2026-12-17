#ifndef __SFT_SERIAL_LINE_H__
#define __SFT_SERIAL_LINE_H__
#include <stdio.h>
#include "BaseLib/ArrayUint8.h"
#include "BaseLib/ListenSocket.h"
#include "BaseLib/Mutex.h"
#include "BaseLib/Socket.h"
#include "SFTSerial.h"


//The far end of the board's serial line on the host.  What the board sends goes to a file (byte for byte), or is printed as
//text with its CRs dropped (SetPrint), and to a terminal program joined to a port on this computer (Listen); what that sends,
//and the files given to SendFile, go to the board.
//
//The board only leaves its bytes here (Received, on the board's thread): Tick, called often on one other thread, writes
//them and looks at the port.  A terminal program that stops reading holds Tick up once the host's buffers are full.
class CSFTSerialLine : public CSFTSerialHost
{
protected:
	CSFTSerial*		mpcSerial;
	FILE*			mpfPrint;			//NULL for none.
	FILE*			mpfOutput;			//NULL for none.
	bool			mbListening;
	CListenSocket	mcListen;
	CSocket			mcTerminal;			//Open while a terminal program is joined.

	CMutex			mcMutex;
	CArrayUint8		maiReceived;		//Under it: what the board sent since the last Tick.
	CArrayUint8		maiWriting;			//Tick's own.

public:
	void	Init(CSFTSerial* pcSerial);
	void	Kill(void);

	void	SetPrint(FILE* pfPrint);
	bool	OpenOutput(const char* szFilename);
	bool	SendFile(const char* szFilename);
	bool	Listen(int iPort);
	int		GetPort(void);
	bool	HasTerminal(void);

	void	Received(uint8 uiByte) override;
	void	Tick(void);

protected:
	void	WriteReceived(void);
	void	PrintText(void);
	void	TickTerminal(void);
};


#endif // __SFT_SERIAL_LINE_H__
