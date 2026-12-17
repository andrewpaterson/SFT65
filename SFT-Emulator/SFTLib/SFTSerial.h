#ifndef __SFT_SERIAL_H__
#define __SFT_SERIAL_H__
#include "BaseLib/Mutex.h"
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/QueueTemplate.h"


#define SFT_SERIAL_DATA					0			//$300000 to $300003.
#define SFT_SERIAL_STATUS				1			//A write is the chip's programmed reset.
#define SFT_SERIAL_COMMAND				2
#define SFT_SERIAL_CONTROL				3
#define SFT_SERIAL_REGISTERS			0x03

#define SFT_SERIAL_STATUS_OVERRUN		0x04
#define SFT_SERIAL_STATUS_RECEIVED		0x08		//There is a byte to read.
#define SFT_SERIAL_STATUS_EMPTY			0x10		//Always 1: the chip's fault.
#define SFT_SERIAL_STATUS_INTERRUPT		0x80

#define SFT_SERIAL_COMMAND_READY		0x01		//DTR: the receiver and the interrupts are on.
#define SFT_SERIAL_COMMAND_NO_INTERRUPT	0x02		//A byte received doesn't interrupt.
#define SFT_SERIAL_COMMAND_TRANSMIT		0x0C		//0 is the transmitter off, 3 a break.
#define SFT_SERIAL_COMMAND_ECHO			0x10		//With the transmitter off: what is received is sent back.
#define SFT_SERIAL_COMMAND_PARITY		0x20

#define SFT_SERIAL_CONTROL_RATE			0x0F
#define SFT_SERIAL_CONTROL_INTERNAL		0x10		//The receiver's clock is the chip's own: 0 is a pin with nothing on it.
#define SFT_SERIAL_CONTROL_LENGTH		0x60		//0 is 8 bits, and each one more a bit fewer.
#define SFT_SERIAL_CONTROL_STOP			0x80

#define SFT_SERIAL_CRYSTAL				1843200		//Hz.


//What is at the other end of the serial line: it is given each byte the board sends as the byte's last bit arrives, on the
//thread the board runs on.
class CSFTSerialHost
{
public:
	virtual			~CSFTSerialHost(void) {}

	virtual void	Received(uint8 uiByte) =0;
};


//The board's W65C51N, its serial chip.  Time is in the board's ticks (SFT_CLOCK_RATE), as it has a crystal of its own.
//
//The chip always says it is ready for the next byte, so a program waits the time one takes.  A byte written before the
//last has gone takes its place: the last one is lost (NumLost counts them).
//
//Send gives the board bytes, from any thread.  They arrive one after the other at the rate the chip is set to, and wait
//while its receiver is off.  One that arrives before the last was read is lost, as on the real chip.
class CSFTSerial
{
protected:
	CSFTSerialHost*			mpcHost;			//NULL for none.
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint8					muiCommand;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint8					muiControl;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	bool					mbInterrupt;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	bool					mbOverrun;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	bool					mbReceived;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint8					muiReceived;		//The last byte received, read or not.

	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	bool					mbSending;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint8					muiSending;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint64					muiSent;			//When it will have been sent.
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	bool					mbArriving;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint8					muiArriving;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint64					muiArrived;
	uint64					muiLost;
	//noinspection LockConsistency: the board's thread's; the window's only in a pause (CEmulatorRunner) or before it starts.
	uint64					muiOverruns;

	CMutex					mcWaitingMutex;
	CQueueTemplate<uint8>	mcWaiting;			//Under it: what Send gave, not yet on the line.

public:
	void	Init(void);
	void	Kill(void);

	void	Reset(void);
	uint8	Read(uint32 uiRegister);
	void	Write(uint32 uiRegister, uint8 uiValue, uint64 uiTick);

	void	CatchUp(uint64 uiTick);
	uint64	NextEvent(void) const;
	bool	IsInterrupting(void) const;

	void	SetHost(CSFTSerialHost* pcHost);
	void	Send(const uint8* puiBytes, size uiLength);
	size	NumWaiting(void);
	uint64	NumLost(void) const;
	uint64	NumOverruns(void) const;
	uint64	ByteTicks(void) const;

protected:
	bool	IsReceiverOn(void) const;
	uint8	ByteMask(void) const;
	void	StartSending(uint8 uiByte, uint64 uiTick);
	void	StartArriving(uint64 uiTick);
	void	ByteSent(void);
	void	ByteArrived(void);
};


#endif // __SFT_SERIAL_H__
