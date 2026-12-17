#ifndef __SFT_SD_CARD_H__
#define __SFT_SD_CARD_H__
#include "BaseLib/Chars.h"
#include "BaseLib/PrimitiveTypes.h"


#define SFT_SD_SECTOR			512
#define SFT_SD_NOTHING			0xFF		//What the line to the board is when no card drives it.

//The first byte of every response.
#define SFT_SD_R1_IDLE			0x01		//It isn't ready yet: ACMD41 again.
#define SFT_SD_R1_ILLEGAL		0x04
#define SFT_SD_R1_BAD_CRC		0x08
#define SFT_SD_R1_PARAMETER		0x40		//A sector past the end.

#define SFT_SD_TOKEN_BLOCK		0xFE		//Before a block, but for CMD25's.
#define SFT_SD_TOKEN_MULTIPLE	0xFC		//Before each of CMD25's blocks.
#define SFT_SD_TOKEN_STOP		0xFD		//After the last of them.
#define SFT_SD_TOKEN_PAST_END	0x08		//In place of a block CMD18 got to that isn't there.
#define SFT_SD_WRITE_ACCEPTED	0x05
#define SFT_SD_WRITE_BAD_CRC	0x0B


enum ESFTSDWriting
{
	SSDW_None,
	SSDW_Token,				//Waiting for a block's token.
	SSDW_Block,
};


//An SD card (SDHC: sectors are numbered, not bytes) as it is over SPI.  Clock is one clock, a bit each way at once, highest
//first; eight of them since it was selected are a byte, and what the card sends in it was decided before it saw what it is
//sent.  Its sectors are an image in memory; Save writes them.
//
//It answers CMD0, 1, 8 to 10, 12, 13, 16 to 18, 24, 25, 55, 58 and 59 and ACMD23 and 41, and says any other is illegal.  As
//on a real card nothing works before CMD0, CMD0's and CMD8's checksums must be right, and the rest's are checked after CMD59.
class CSFTSDCard
{
protected:
	uint8*			mpuiImage;			//NULL for no card.
	uint32			muiSectors;

	bool			mbSPI;				//It has had CMD0.
	bool			mbReady;			//It has had ACMD41 twice.
	bool			mbStarting;			//Once.
	bool			mbApplication;		//CMD55 was the last command.
	bool			mbChecking;			//CMD59.

	uint8			muiSending;			//The byte each way, shifting, and the bits of it so far.
	uint8			muiReceiving;
	int				miBits;
	uint8			mauiCommand[6];
	int				miCommand;			//Bytes of it so far.
	uint8			mauiSend[SFT_SD_SECTOR + 16];
	int				miSend;				//Bytes there, and the next to go.
	int				miSent;
	int				miBusy;				//Bytes of busy to send after those.

	bool			mbReading;			//CMD18: muiSector next, until CMD12.
	ESFTSDWriting	meWriting;
	bool			mbWritingMany;		//CMD25.
	uint32			muiSector;
	uint8			mauiBlock[SFT_SD_SECTOR + 2];
	int				miBlock;
	uint32			muiSectorsWritten;

public:
	void	Init(void);
	void	Kill(void);

	bool	Insert(const char* szFilename, CChars* pszError);
	bool	Insert(const uint8* puiImage, size uiSize);
	void	Remove(void);
	bool	Save(const char* szFilename);
	bool	HasCard(void) const;

	bool	Clock(bool bIn);
	void	Deselect(void);

	uint8*	GetImage(void);
	uint32	NumSectors(void) const;
	uint32	NumSectorsWritten(void) const;

	static uint8	CRC7(const uint8* puiBytes, size uiLength);
	static uint16	CRC16(const uint8* puiBytes, size uiLength);

protected:
	void	PowerUp(void);
	uint8	NextByte(void);
	void	Receive(uint8 uiByte);
	void	ReceiveBlock(uint8 uiByte);
	void	ReceiveCommand(uint8 uiByte);
	void	Command(uint8 uiCommand, uint32 uiArgument);
	void	ApplicationCommand(uint8 uiCommand, uint32 uiArgument);
	void	Initialise(void);
	void	StartTransfer(uint8 uiCommand, uint32 uiSector);
	void	Respond(uint8 uiErrors = 0);
	void	Queue(uint8 uiByte);
	void	QueueBlock(const uint8* puiBytes, size uiLength);
	void	QueueSector(void);
	void	QueueCSD(void);
	void	QueueCID(void);
};


#endif // __SFT_SD_CARD_H__
