#define WITHWINDOWS
#include "common.h"
#ifdef PS2_MENU
#include "crossplatform.h"
#include "MemoryCard.h"
#include "main.h"
#include "DMAudio.h"
#include "AudioScriptObject.h"
#include "Camera.h"
#include "CarGen.h"
#include "Cranes.h"
#include "Clock.h"
#include "MBlur.h"
#include "Date.h"
#include "Font.h"
#include "FileMgr.h"
#include "Game.h"
#include "GameLogic.h"
#include "Gangs.h"
#include "Garages.h"
#include "GenericGameStorage.h"
#include "Pad.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "PathFind.h"
#include "PCSave.h"
#include "Phones.h"
#include "Pickups.h"
#include "PlayerPed.h"
#include "ProjectileInfo.h"
#include "Pools.h"
#include "Radar.h"
#include "Restart.h"
#include "Script.h"
#include "Stats.h"
#include "Streaming.h"
#include "Sprite2d.h"
#include "Timer.h"
#include "TimeStep.h"
#include "Weather.h"
#include "World.h"
#include "Zones.h"
#include "Frontend_PS2.h"

#define ReadDataFromBufferPointer(buf, to) memcpy(&to, buf, sizeof(to)); buf += align4bytes(sizeof(to));

static int
align4bytes(int32 size)
{
	return (size + 3) & 0xFFFFFFFC;
}

static void
ReadLevelAndLanguage(int32 &level, int32 &lang)
{
	uint8 *pBuf = work_buff + sizeof(uint32);
	ReadDataFromBufferPointer(pBuf, level);
	pBuf += sizeof(uint32) * 29;
	ReadDataFromBufferPointer(pBuf, lang);
}

static bool
ReadBlock(CMemoryCard *card, int32 file, int32 &size, int32 &lastblocksize)
{
	card->ReadFromMemCard(file, &size, sizeof(size));
	
	if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
		return false;
	
	lastblocksize = card->ReadFromMemCard(file, work_buff, align4bytes(size));
	
	if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
		return false;
	
	return true;
}

static void
AddToCheckSum(int32 size, int32 lastblocksize, int32 &bytes_processed)
{
	uint8 sizebuff[4];
	memcpy(sizebuff, &size, sizeof(size));
	
	for ( int32 i = 0; i < ARRAY_SIZE(sizebuff); i++ )
		CheckSum += sizebuff[i];
	
	uint8 *pWork_buf = work_buff;
	for ( int32 i = 0; i < lastblocksize; i++ )
	{
		CheckSum += *pWork_buf++;
		bytes_processed++;
	}
}

static void
MakePathOfSave(CMemoryCard *card, char *buf, size_t size, char *filename)
{
	for ( int32 i = 0; i < size; i++ )
		buf[i] = '\0';
	
	strncpy(buf, card->Cards[card->CurrentCard].dir, size - 1);
	strncat(buf, "/", size - 1);
	strcat (buf, filename);
}

static void
ReadFirstBlock(int32 blocknum, int32 &level, int32 &lang)
{
	if ( blocknum == 0 )
	{
		ReadLevelAndLanguage(level, lang);
	}
}

int32
CMemoryCard::CheckDataNotCorrupt(char *filename)
{
	CheckSum = 0;
	
	int32 lang = 0;
	int32 level = 0;
	
	LastBlockSize = 0;
	
	char buf[100*4];
	
	MakePathOfSave(this, buf, sizeof(buf), filename);
	
	ChangeDirectory(CurrentCard, Cards[CurrentCard].dir);
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	int32 file = OpenMemCardFileForReading(CurrentCard, buf);
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	int32 bytes_processed = 0;
	int32 blocknum = 0; 	
	int32 lastblocksize;
	
	while ( SAVE_FILE_SIZE - sizeof(int32) > bytes_processed && blocknum < 8 )
	{
		int32 size;
		
		if ( !ReadBlock(this, file, size, lastblocksize) )
			return RES_FAILED;
		
		AddToCheckSum(size, lastblocksize, bytes_processed);
		
		ReadFirstBlock(blocknum, level, lang);
		
		blocknum++;
	}
	
	int32 checkSum;
	ReadFromMemCard(file, &checkSum, sizeof(checkSum));
	CloseMemCardFile(file);
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	if ( CheckSum == checkSum )
	{
		m_LevelToLoad    = level;
		m_LanguageToLoad = lang;
		LastBlockSize    = lastblocksize;
		
		return RES_SUCCESS;
	}
	
	nError = ERR_DATACORRUPTED;
	return RES_FAILED;
}

#endif
