#include "BaseLib/Logger.h"
#include "BaseLib/NaiveFile.h"
#include "SFTSerialLine.h"


#define SFT_SERIAL_LINE_ADDRESS		"127.0.0.1"		//Nothing on another computer can join.
#define SFT_SERIAL_LINE_BLOCK		1024			//The most taken from the terminal program at once.


//////////////////////////////////////////////////////////////////////////
//
// Joined to the board's chip, which isn't running.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerialLine::Init(CSFTSerial* pcSerial)
{
	mpcSerial = pcSerial;
	mpfPrint = NULL;
	mpfOutput = NULL;
	mbListening = false;
	mcTerminal.Init(0);
	mcMutex.Init();
	maiReceived.Init();
	maiWriting.Init();
	mpcSerial->SetHost(this);
}


//////////////////////////////////////////////////////////////////////////
//
// What the board sent last is written first.  The board isn't running.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerialLine::Kill(void)
{
	mpcSerial->SetHost(NULL);
	WriteReceived();
	if (mpfOutput)
	{
		fclose(mpfOutput);
		mpfOutput = NULL;
	}
	mcTerminal.Kill();
	if (mbListening)
	{
		mcListen.Kill();
		SocketsKill();
		mbListening = false;
	}
	maiWriting.Kill();
	maiReceived.Kill();
	mcMutex.Kill();
}


void CSFTSerialLine::SetPrint(FILE* pfPrint) { mpfPrint = pfPrint; }


//////////////////////////////////////////////////////////////////////////
//
// False if it can't be written, which is logged.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTSerialLine::OpenOutput(const char* szFilename)
{
	mpfOutput = fopen(szFilename, "wb");
	if (!mpfOutput)
	{
		gcLogger.Error2(__METHOD__, " Could not write [", szFilename, "].", NULL);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The whole file to the board, as fast as the line goes once the board's
// receiver is on.  False if it can't be read, which is logged.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTSerialLine::SendFile(const char* szFilename)
{
	CNaiveFile	cFile;
	bool		bResult;

	cFile.Init();
	bResult = cFile.Read(szFilename);
	if (bResult)
	{
		mpcSerial->Send((const uint8*)cFile.Get(), (size)cFile.Size());
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Could not read [", szFilename, "].", NULL);
	}
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Waits on a port of this computer for a terminal program, one at a time;
// port 0 is any that is free (GetPort says which).  False if the port
// can't be had, which is logged.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTSerialLine::Listen(int iPort)
{
	SocketsInit();
	mbListening = mcListen.Init(SFT_SERIAL_LINE_ADDRESS, iPort);
	if (!mbListening)
	{
		SocketsKill();
	}
	return mbListening;
}


int CSFTSerialLine::GetPort(void) { return mbListening ? mcListen.GetPort() : 0; }
bool CSFTSerialLine::HasTerminal(void) { return mcTerminal.IsOpen(); }


//////////////////////////////////////////////////////////////////////////
//
// On the board's thread.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerialLine::Received(uint8 uiByte)
{
	mcMutex.Lock();
	maiReceived.Add(uiByte);
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerialLine::Tick(void)
{
	if (mbListening)
	{
		TickTerminal();
	}
	WriteReceived();
}


//////////////////////////////////////////////////////////////////////////
//
// What the terminal program has sent, to the board.  One that has gone is
// let go of, and the next can join.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerialLine::TickTerminal(void)
{
	uint8	auiBlock[SFT_SERIAL_LINE_BLOCK];
	int		iReceived;

	if (!mcTerminal.IsOpen())
	{
		if (mcListen.Accept(&mcTerminal, 0))
		{
			mcTerminal.SetNoDelay(true);
		}
	}
	while (mcTerminal.IsOpen() && (mcTerminal.WaitForData(0) != SOCKET_WAIT_TIMEOUT))
	{
		iReceived = mcTerminal.Receive(auiBlock, SFT_SERIAL_LINE_BLOCK);
		if (iReceived > 0)
		{
			mpcSerial->Send(auiBlock, (size)iReceived);
		}
		else
		{
			mcTerminal.Close();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the board has sent since the last time, to everything joined.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerialLine::WriteReceived(void)
{
	size	uiLength;

	mcMutex.Lock();
	uiLength = maiReceived.NumElements();
	if (uiLength > 0)
	{
		maiWriting.InsertBlockAfterEnd(maiReceived.GetData(), uiLength);
		maiReceived.ReInit();
	}
	mcMutex.Unlock();
	if (uiLength == 0)
	{
		return;
	}

	if (mpfPrint)
	{
		PrintText();
	}
	if (mpfOutput)
	{
		fwrite(maiWriting.GetData(), 1, uiLength, mpfOutput);
		fflush(mpfOutput);
	}
	if (mcTerminal.IsOpen())
	{
		if (!mcTerminal.SendAll(maiWriting.GetData(), (int)uiLength))
		{
			mcTerminal.Close();
		}
	}
	maiWriting.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTSerialLine::PrintText(void)
{
	size	i;
	uint8	uiByte;

	for (i = 0; i < maiWriting.NumElements(); i++)
	{
		uiByte = maiWriting.GetValue(i);
		if (uiByte != '\r')
		{
			fputc(uiByte, mpfPrint);
		}
	}
	fflush(mpfPrint);
}
