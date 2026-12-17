#include "SFT.h"
#include "SFTSerial.h"


#define SFT_SERIAL_NEVER	0xFFFFFFFFFFFFFFFFULL


//What the crystal, divided by 16, is divided by again for each SFT_SERIAL_CONTROL_RATE: 115200 baud, then 50, 75, 109.92,
//134.58, 150, 300, 600, 1200, 1800, 2400, 3600, 4800, 7200, 9600 and 19200.
static const uint16 gauiSFTSerialDivisors[16] = { 1, 2304, 1536, 1048, 856, 768, 384, 192, 96, 64, 48, 32, 24, 16, 12, 6 };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerial::Init(void)
{
	mpcHost = NULL;
	muiReceived = 0;
	muiLost = 0;
	muiOverruns = 0;
	mcWaitingMutex.Init();
	mcWaiting.Init();
	Reset();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerial::Kill(void)
{
	mcWaiting.Kill();
	mcWaitingMutex.Kill();
	mpcHost = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The reset button: bytes on the line are lost.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerial::Reset(void)
{
	muiCommand = 0;
	muiControl = 0;
	mbInterrupt = false;
	mbOverrun = false;
	mbReceived = false;
	mbSending = false;
	muiSending = 0;
	muiSent = SFT_SERIAL_NEVER;
	mbArriving = false;
	muiArriving = 0;
	muiArrived = SFT_SERIAL_NEVER;
}


//////////////////////////////////////////////////////////////////////////
//
// Reading the status lets go of the interrupt; reading the data takes the
// byte.  The modem lines read as joined to something that is ready.
//
//////////////////////////////////////////////////////////////////////////
uint8 CSFTSerial::Read(uint32 uiRegister)
{
	uint8	uiStatus;

	switch (uiRegister & SFT_SERIAL_REGISTERS)
	{
	case SFT_SERIAL_DATA:
		mbReceived = false;
		mbOverrun = false;
		return muiReceived;
	case SFT_SERIAL_STATUS:
		uiStatus = SFT_SERIAL_STATUS_EMPTY;
		uiStatus |= mbOverrun ? SFT_SERIAL_STATUS_OVERRUN : 0;
		uiStatus |= mbReceived ? SFT_SERIAL_STATUS_RECEIVED : 0;
		uiStatus |= mbInterrupt ? SFT_SERIAL_STATUS_INTERRUPT : 0;
		mbInterrupt = false;
		return uiStatus;
	case SFT_SERIAL_COMMAND:
		return muiCommand;
	default:
		return muiControl;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The chip has caught up to uiTick.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerial::Write(uint32 uiRegister, uint8 uiValue, uint64 uiTick)
{
	switch (uiRegister & SFT_SERIAL_REGISTERS)
	{
	case SFT_SERIAL_DATA:
		StartSending(uiValue, uiTick);
		break;
	case SFT_SERIAL_STATUS:
		//The programmed reset: the parity and the control stay.
		muiCommand &= 0xE0;
		mbOverrun = false;
		break;
	case SFT_SERIAL_COMMAND:
		muiCommand = uiValue;
		break;
	default:
		muiControl = uiValue;
		break;
	}
	if (!(muiCommand & SFT_SERIAL_COMMAND_READY))
	{
		mbInterrupt = false;
	}
	if (!IsReceiverOn())
	{
		mbArriving = false;
		muiArrived = SFT_SERIAL_NEVER;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// uiByte onto the line, in place of one that hadn't gone yet.  Lost too if
// the transmitter is off.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerial::StartSending(uint8 uiByte, uint64 uiTick)
{
	uint8	uiTransmit;

	if (mbSending)
	{
		muiLost++;
	}
	uiTransmit = muiCommand & SFT_SERIAL_COMMAND_TRANSMIT;
	mbSending = (uiTransmit != 0) && (uiTransmit != SFT_SERIAL_COMMAND_TRANSMIT);
	muiSending = uiByte & ByteMask();
	muiSent = mbSending ? uiTick + ByteTicks() : SFT_SERIAL_NEVER;
	if (!mbSending)
	{
		muiLost++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The next byte waiting onto the line, if the board's receiver is on.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerial::StartArriving(uint64 uiTick)
{
	mbArriving = false;
	if (IsReceiverOn())
	{
		mcWaitingMutex.Lock();
		mbArriving = mcWaiting.Pop(&muiArriving);
		mcWaitingMutex.Unlock();
	}
	muiArrived = mbArriving ? uiTick + ByteTicks() : SFT_SERIAL_NEVER;
}


//////////////////////////////////////////////////////////////////////////
//
// Every byte that has gone or arrived by uiTick, in order.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerial::CatchUp(uint64 uiTick)
{
	uint64	uiArrived;

	while (NextEvent() <= uiTick)
	{
		if (muiSent <= muiArrived)
		{
			ByteSent();
		}
		else
		{
			uiArrived = muiArrived;
			ByteArrived();
			StartArriving(uiArrived);
		}
	}
	if (!mbArriving)
	{
		StartArriving(uiTick);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerial::ByteSent(void)
{
	mbSending = false;
	muiSent = SFT_SERIAL_NEVER;
	if (mpcHost)
	{
		mpcHost->Received(muiSending);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If the last byte hasn't been read this one is lost.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerial::ByteArrived(void)
{
	if (mbReceived)
	{
		mbOverrun = true;
		muiOverruns++;
	}
	else
	{
		mbReceived = true;
		muiReceived = muiArriving & ByteMask();
	}
	if (!(muiCommand & SFT_SERIAL_COMMAND_NO_INTERRUPT))
	{
		mbInterrupt = true;
	}
	if ((muiCommand & (SFT_SERIAL_COMMAND_ECHO | SFT_SERIAL_COMMAND_TRANSMIT)) == SFT_SERIAL_COMMAND_ECHO)
	{
		if (mpcHost)
		{
			mpcHost->Received(muiArriving & ByteMask());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tick the chip next does something by itself.
//
//////////////////////////////////////////////////////////////////////////
uint64 CSFTSerial::NextEvent(void) const
{
	return (muiSent < muiArrived) ? muiSent : muiArrived;
}


bool CSFTSerial::IsInterrupting(void) const { return mbInterrupt; }


bool CSFTSerial::IsReceiverOn(void) const
{
	return (muiCommand & SFT_SERIAL_COMMAND_READY) && (muiControl & SFT_SERIAL_CONTROL_INTERNAL);
}


//////////////////////////////////////////////////////////////////////////
//
// A byte's data bits.
//
//////////////////////////////////////////////////////////////////////////
uint8 CSFTSerial::ByteMask(void) const
{
	return (uint8)(0xFF >> ((muiControl & SFT_SERIAL_CONTROL_LENGTH) >> 5));
}


//////////////////////////////////////////////////////////////////////////
//
// The time a byte takes as the chip is set: a start bit, its data, its
// parity if it has one, and its stop bits (one, or with
// SFT_SERIAL_CONTROL_STOP two, but one for 8 bits and parity and one and a
// half for 5 bits with none).
//
//////////////////////////////////////////////////////////////////////////
uint64 CSFTSerial::ByteTicks(void) const
{
	uint64	uiHalfBits;
	uint32	uiDataBits;
	bool	bParity;

	uiDataBits = 8 - ((muiControl & SFT_SERIAL_CONTROL_LENGTH) >> 5);
	bParity = (muiCommand & SFT_SERIAL_COMMAND_PARITY) != 0;
	uiHalfBits = 2 + uiDataBits * 2 + (bParity ? 2 : 0) + 2;
	if (muiControl & SFT_SERIAL_CONTROL_STOP)
	{
		if ((uiDataBits == 5) && !bParity)
		{
			uiHalfBits += 1;
		}
		else if ((uiDataBits != 8) || !bParity)
		{
			uiHalfBits += 2;
		}
	}
	return (uiHalfBits * gauiSFTSerialDivisors[muiControl & SFT_SERIAL_CONTROL_RATE] * 16 * SFT_CLOCK_RATE) / (2 * SFT_SERIAL_CRYSTAL);
}


//////////////////////////////////////////////////////////////////////////
//
// Before the board runs, or with it paused.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerial::SetHost(CSFTSerialHost* pcHost)
{
	mpcHost = pcHost;
}


//////////////////////////////////////////////////////////////////////////
//
// Any thread.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerial::Send(const uint8* puiBytes, size uiLength)
{
	size	i;

	mcWaitingMutex.Lock();
	for (i = 0; i < uiLength; i++)
	{
		*mcWaiting.Push() = puiBytes[i];
	}
	mcWaitingMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The bytes sent to the board that aren't on the line yet.  Any thread.
//
//////////////////////////////////////////////////////////////////////////
size CSFTSerial::NumWaiting(void)
{
	size	uiWaiting;

	mcWaitingMutex.Lock();
	uiWaiting = mcWaiting.NumElements();
	mcWaitingMutex.Unlock();
	return uiWaiting;
}


uint64 CSFTSerial::NumLost(void) const { return muiLost; }
uint64 CSFTSerial::NumOverruns(void) const { return muiOverruns; }
