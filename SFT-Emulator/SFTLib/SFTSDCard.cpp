#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/PointerFunctions.h"
#include "SFTSDCard.h"


#define SFT_SD_ACCESS		4			//Bytes of nothing before a sector: a real card takes far longer, and no program can tell.
#define SFT_SD_WRITE_BUSY	16			//Bytes of busy after one.
#define SFT_SD_STOP_BUSY	2


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::Init(void)
{
	mpuiImage = NULL;
	muiSectors = 0;
	muiSectorsWritten = 0;
	PowerUp();
}


void CSFTSDCard::Kill(void)
{
	Remove();
}


//////////////////////////////////////////////////////////////////////////
//
// As it is when it's pushed into its socket.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::PowerUp(void)
{
	mbSPI = false;
	mbReady = false;
	mbStarting = false;
	mbApplication = false;
	mbChecking = false;
	miBusy = 0;
	Deselect();
}


//////////////////////////////////////////////////////////////////////////
//
// A card with a copy of szFilename on it.  False if there can't be, with
// why in pszError and the socket left as it was.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTSDCard::Insert(const char* szFilename, CChars* pszError)
{
	CFileUtil	cFileUtil;
	uint8*		puiImage;
	size		uiSize;
	bool		bResult;

	puiImage = (uint8*)cFileUtil.ReadAll(szFilename, &uiSize);
	if (!puiImage)
	{
		pszError->Set("It can't be read.");
		return false;
	}
	bResult = Insert(puiImage, uiSize);
	if (!bResult)
	{
		pszError->Set("It isn't a whole number of 512 byte sectors.");
	}
	SafeFree(puiImage);
	return bResult;
}


bool CSFTSDCard::Insert(const uint8* puiImage, size uiSize)
{
	if ((uiSize == 0) || (uiSize % SFT_SD_SECTOR != 0))
	{
		return false;
	}
	Remove();
	mpuiImage = (uint8*)malloc(uiSize);
	memcpy(mpuiImage, puiImage, uiSize);
	muiSectors = (uint32)(uiSize / SFT_SD_SECTOR);
	PowerUp();
	return true;
}


void CSFTSDCard::Remove(void)
{
	SafeFree(mpuiImage);
	muiSectors = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The card as it is now to a file.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTSDCard::Save(const char* szFilename)
{
	FILE*	pf;
	bool	bResult;

	if (!mpuiImage)
	{
		return false;
	}
	pf = fopen(szFilename, "wb");
	if (!pf)
	{
		return false;
	}
	bResult = fwrite(mpuiImage, SFT_SD_SECTOR, muiSectors, pf) == muiSectors;
	return (fclose(pf) == 0) && bResult;
}


bool CSFTSDCard::HasCard(void) const { return mpuiImage != NULL; }
uint8* CSFTSDCard::GetImage(void) { return mpuiImage; }
uint32 CSFTSDCard::NumSectors(void) const { return muiSectors; }
uint32 CSFTSDCard::NumSectorsWritten(void) const { return muiSectorsWritten; }


//////////////////////////////////////////////////////////////////////////
//
// One clock with the card selected.
//
//////////////////////////////////////////////////////////////////////////
bool CSFTSDCard::Clock(bool bIn)
{
	bool	bOut;

	if (!mpuiImage)
	{
		return true;
	}
	if (miBits == 0)
	{
		muiSending = NextByte();
	}
	bOut = (muiSending & 0x80) != 0;
	muiSending = (uint8)(muiSending << 1);
	muiReceiving = (uint8)((muiReceiving << 1) | (bIn ? 1 : 0));
	miBits++;
	if (miBits == 8)
	{
		miBits = 0;
		Receive(muiReceiving);
	}
	return bOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::Receive(uint8 uiByte)
{
	if (meWriting != SSDW_None)
	{
		ReceiveBlock(uiByte);
	}
	else
	{
		ReceiveCommand(uiByte);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The card lets go of the line, and what it was in the middle of is lost,
// but for a sector it is writing.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::Deselect(void)
{
	muiSending = 0;
	muiReceiving = 0;
	miBits = 0;
	miCommand = 0;
	miSend = 0;
	miSent = 0;
	mbReading = false;
	meWriting = SSDW_None;
	mbWritingMany = false;
	muiSector = 0;
	miBlock = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CSFTSDCard::NextByte(void)
{
	if (miSent < miSend)
	{
		return mauiSend[miSent++];
	}
	if (miBusy > 0)
	{
		miBusy--;
		return 0x00;
	}
	if (mbReading)
	{
		QueueSector();
	}
	return SFT_SD_NOTHING;
}


//////////////////////////////////////////////////////////////////////////
//
// A command is six bytes, the first of them 01 and its number.  The card
// looks for one whatever it is sending.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::ReceiveCommand(uint8 uiByte)
{
	uint8	uiCommand;
	uint32	uiArgument;
	bool	bApplication;

	if ((miCommand == 0) && ((uiByte & 0xC0) != 0x40))
	{
		return;
	}
	mauiCommand[miCommand] = uiByte;
	miCommand++;
	if (miCommand < 6)
	{
		return;
	}

	miCommand = 0;
	uiCommand = mauiCommand[0] & 0x3F;
	uiArgument = ((uint32)mauiCommand[1] << 24) | ((uint32)mauiCommand[2] << 16) | ((uint32)mauiCommand[3] << 8) | mauiCommand[4];
	if (!mbSPI && (uiCommand != 0))
	{
		return;
	}
	if (((uiCommand == 0) || (uiCommand == 8) || mbChecking) && (mauiCommand[5] != (uint8)((CRC7(mauiCommand, 5) << 1) | 1)))
	{
		if (mbSPI)
		{
			Respond(SFT_SD_R1_BAD_CRC);
		}
		return;
	}
	bApplication = mbApplication;
	mbApplication = false;
	if (bApplication)
	{
		ApplicationCommand(uiCommand, uiArgument);
	}
	else
	{
		Command(uiCommand, uiArgument);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::Command(uint8 uiCommand, uint32 uiArgument)
{
	if (!mbReady && (uiCommand != 0) && (uiCommand != 1) && (uiCommand != 8) && (uiCommand != 55) && (uiCommand != 58) && (uiCommand != 59))
	{
		Respond(SFT_SD_R1_ILLEGAL);
		return;
	}
	switch (uiCommand)
	{
	case 0:
		PowerUp();
		mbSPI = true;
		Respond();
		break;
	case 1:
		Initialise();
		break;
	case 8:
		//The voltage it can work at and the pattern, sent back.
		Respond();
		Queue(0);
		Queue(0);
		Queue((uint8)((uiArgument >> 8) & 0x01));
		Queue((uint8)uiArgument);
		break;
	case 9:
		Respond();
		QueueCSD();
		break;
	case 10:
		Respond();
		QueueCID();
		break;
	case 12:
		//A byte of what it was sending may still come first.
		mbReading = false;
		Respond();
		miBusy = SFT_SD_STOP_BUSY;
		break;
	case 13:
		Respond();
		Queue(0);
		break;
	case 16:
		Respond((uiArgument == SFT_SD_SECTOR) ? 0 : SFT_SD_R1_PARAMETER);
		break;
	case 17:
	case 18:
	case 24:
	case 25:
		StartTransfer(uiCommand, uiArgument);
		break;
	case 55:
		mbApplication = true;
		Respond();
		break;
	case 58:
		//2.7V to 3.6V, and once it is ready that it is and that it has sector addresses.
		Respond();
		Queue(mbReady ? 0xC0 : 0x00);
		Queue(0xFF);
		Queue(0x80);
		Queue(0x00);
		break;
	case 59:
		mbChecking = (uiArgument & 1) != 0;
		Respond();
		break;
	default:
		Respond(SFT_SD_R1_ILLEGAL);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// After CMD55.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::ApplicationCommand(uint8 uiCommand, uint32 uiArgument)
{
	switch (uiCommand)
	{
	case 23:
		//Sectors to erase first, which makes no difference here.
		Respond(mbReady ? 0 : SFT_SD_R1_ILLEGAL);
		break;
	case 41:
		if (uiArgument & 0x40000000)
		{
			Initialise();
		}
		else
		{
			//The program doesn't know of cards with sector addresses, so this one never gets ready for it.
			Respond();
		}
		break;
	default:
		Command(uiCommand, uiArgument);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first time of asking the card is still starting up.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::Initialise(void)
{
	mbReady = mbStarting;
	mbStarting = true;
	Respond();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::StartTransfer(uint8 uiCommand, uint32 uiSector)
{
	if (uiSector >= muiSectors)
	{
		Respond(SFT_SD_R1_PARAMETER);
		return;
	}
	Respond();
	muiSector = uiSector;
	if ((uiCommand == 17) || (uiCommand == 18))
	{
		QueueSector();
		mbReading = (uiCommand == 18);
	}
	else
	{
		meWriting = SSDW_Token;
		mbWritingMany = (uiCommand == 25);
		miBlock = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// After CMD24 or CMD25: each block's token, the block and its checksum,
// which is answered at once, and then the card is busy.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::ReceiveBlock(uint8 uiByte)
{
	uint16	uiCRC;

	if (meWriting == SSDW_Token)
	{
		if ((miSent < miSend) || (miBusy > 0))
		{
			return;
		}
		if (uiByte == (mbWritingMany ? SFT_SD_TOKEN_MULTIPLE : SFT_SD_TOKEN_BLOCK))
		{
			meWriting = SSDW_Block;
			miBlock = 0;
		}
		else if (mbWritingMany && (uiByte == SFT_SD_TOKEN_STOP))
		{
			meWriting = SSDW_None;
			miSend = 0;
			miSent = 0;
			Queue(SFT_SD_NOTHING);
			miBusy = SFT_SD_STOP_BUSY;
		}
		return;
	}

	mauiBlock[miBlock] = uiByte;
	miBlock++;
	if (miBlock < SFT_SD_SECTOR + 2)
	{
		return;
	}
	miSend = 0;
	miSent = 0;
	meWriting = mbWritingMany ? SSDW_Token : SSDW_None;
	uiCRC = (uint16)((mauiBlock[SFT_SD_SECTOR] << 8) | mauiBlock[SFT_SD_SECTOR + 1]);
	if (mbChecking && (uiCRC != CRC16(mauiBlock, SFT_SD_SECTOR)))
	{
		Queue(SFT_SD_WRITE_BAD_CRC);
	}
	else if (muiSector < muiSectors)
	{
		memcpy(&mpuiImage[(size)muiSector * SFT_SD_SECTOR], mauiBlock, SFT_SD_SECTOR);
		muiSector++;
		muiSectorsWritten++;
		Queue(SFT_SD_WRITE_ACCEPTED);
		miBusy = SFT_SD_WRITE_BUSY;
	}
	else
	{
		//Past the end, where CMD25 got to.
		Queue(0x0D);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In place of whatever it was sending: a byte of nothing, then how it is
// and uiErrors.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::Respond(uint8 uiErrors)
{
	miSend = 0;
	miSent = 0;
	miBusy = 0;
	Queue(SFT_SD_NOTHING);
	Queue(uiErrors | (mbReady ? 0 : SFT_SD_R1_IDLE));
}


void CSFTSDCard::Queue(uint8 uiByte)
{
	mauiSend[miSend] = uiByte;
	miSend++;
}


//////////////////////////////////////////////////////////////////////////
//
// After the card has found it: its token, the bytes and their checksum.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::QueueBlock(const uint8* puiBytes, size uiLength)
{
	uint16	uiCRC;
	int		i;

	for (i = 0; i < SFT_SD_ACCESS; i++)
	{
		Queue(SFT_SD_NOTHING);
	}
	Queue(SFT_SD_TOKEN_BLOCK);
	memcpy(&mauiSend[miSend], puiBytes, uiLength);
	miSend += (int)uiLength;
	uiCRC = CRC16(puiBytes, uiLength);
	Queue((uint8)(uiCRC >> 8));
	Queue((uint8)uiCRC);
}


//////////////////////////////////////////////////////////////////////////
//
// The next sector to be read.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::QueueSector(void)
{
	if (miSent == miSend)
	{
		miSend = 0;
		miSent = 0;
	}
	if (muiSector >= muiSectors)
	{
		Queue(SFT_SD_TOKEN_PAST_END);
		mbReading = false;
		return;
	}
	QueueBlock(&mpuiImage[(size)muiSector * SFT_SD_SECTOR], SFT_SD_SECTOR);
	muiSector++;
}


//////////////////////////////////////////////////////////////////////////
//
// What sort of card it is, version 2: the size is in units of 512KB, less
// one.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::QueueCSD(void)
{
	uint8	auiCSD[16] = { 0x40, 0x0E, 0x00, 0x32, 0x5B, 0x59, 0x00, 0x00, 0x00, 0x00, 0x7F, 0x80, 0x0A, 0x40, 0x00, 0x00 };
	uint32	uiSize;

	uiSize = (muiSectors < 1024) ? 0 : muiSectors / 1024 - 1;
	auiCSD[7] = (uint8)((uiSize >> 16) & 0x3F);
	auiCSD[8] = (uint8)(uiSize >> 8);
	auiCSD[9] = (uint8)uiSize;
	auiCSD[15] = (uint8)((CRC7(auiCSD, 15) << 1) | 1);
	QueueBlock(auiCSD, 16);
}


//////////////////////////////////////////////////////////////////////////
//
// Who made it: nobody.
//
//////////////////////////////////////////////////////////////////////////
void CSFTSDCard::QueueCID(void)
{
	uint8	auiCID[16] = { 0x00, 'S', 'F', 'S', 'F', 'T', '6', '5', 0x10, 0x00, 0x00, 0x00, 0x01, 0x01, 0xAC, 0x00 };

	auiCID[15] = (uint8)((CRC7(auiCID, 15) << 1) | 1);
	QueueBlock(auiCID, 16);
}


//////////////////////////////////////////////////////////////////////////
//
// A command's checksum: x^7 + x^3 + 1.
//
//////////////////////////////////////////////////////////////////////////
uint8 CSFTSDCard::CRC7(const uint8* puiBytes, size uiLength)
{
	uint8	uiCRC;
	size	i;
	int		iBit;

	uiCRC = 0;
	for (i = 0; i < uiLength; i++)
	{
		uiCRC ^= puiBytes[i];
		for (iBit = 0; iBit < 8; iBit++)
		{
			uiCRC = (uint8)((uiCRC & 0x80) ? (uiCRC << 1) ^ (0x09 << 1) : (uiCRC << 1));
		}
	}
	return uiCRC >> 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A block's: x^16 + x^12 + x^5 + 1, from 0.
//
//////////////////////////////////////////////////////////////////////////
uint16 CSFTSDCard::CRC16(const uint8* puiBytes, size uiLength)
{
	uint16	uiCRC;
	size	i;
	int		iBit;

	uiCRC = 0;
	for (i = 0; i < uiLength; i++)
	{
		uiCRC ^= (uint16)(puiBytes[i] << 8);
		for (iBit = 0; iBit < 8; iBit++)
		{
			uiCRC = (uint16)((uiCRC & 0x8000) ? (uiCRC << 1) ^ 0x1021 : (uiCRC << 1));
		}
	}
	return uiCRC;
}
