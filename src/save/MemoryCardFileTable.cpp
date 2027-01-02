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

#if defined(GTA_PC)
extern char CardCurDir[MAX_CARDS][260];
extern char PCCardsPath[260];
extern char PCCardDir[MAX_CARDS][12];
#endif

#if defined(GTA_PC)
static void
AddFoundFile(CMemoryCardInfo &card, int32 num, const WIN32_FIND_DATA &fd)
{
	SYSTEMTIME st;
	FileTimeToSystemTime(&fd.ftCreationTime, &st);
	card.table[num]._Create.Sec = st.wSecond;
	card.table[num]._Create.Min = st.wMinute;
	card.table[num]._Create.Hour = st.wHour;
	card.table[num]._Create.Day = st.wDay;
	card.table[num]._Create.Month = st.wMonth;
	card.table[num]._Create.Year = st.wYear;
	FileTimeToSystemTime(&fd.ftLastWriteTime, &st);
	card.table[num]._Modify.Sec = st.wSecond;
	card.table[num]._Modify.Min = st.wMinute;
	card.table[num]._Modify.Hour = st.wHour;
	card.table[num]._Modify.Day = st.wDay;
	card.table[num]._Modify.Month = st.wMonth;
	card.table[num]._Modify.Year = st.wYear;
	card.table[num].FileSizeByte = fd.nFileSizeLow;
	strncpy((char *)card.table[num].EntryName, fd.cFileName, sizeof(card.table[num].EntryName) - 1);
}
#endif

static void
SetFreeAndFormat(CMemoryCardInfo &card, const CWantedCardInfo &wanted, int32 free, int32 format)
{
	if ( wanted.bFreeFlag )
		card.free = free;
	
	if ( wanted.bFormatFlag )
		card.format = format;
}

int32
CMemoryCard::PopulateCardFlags(int32 cardID, const CWantedCardInfo &wanted)
{
#if defined(PS2)
	int cmd = sceMcFuncNoCardInfo;
	int type = sceMcTypeNoCard;
	int free = 0;
	int format = 0;
	
	CTimer::Stop();
	
	Cards[cardID].type = 0;
	Cards[cardID].free = 0;
	Cards[cardID].format = 0;
	
	while ( sceMcGetInfo(Cards[cardID].port, 0, &type, &free, &format) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( type == sceMcTypePS2 )
	{
		if ( result == sceMcResChangedCard || result == sceMcResSucceed )
		{
			if ( wanted.bSlotFlag )
				Cards[cardID].slot = 0;
			
			//if ( bTypeFlag )
				Cards[cardID].type = type;
			
			SetFreeAndFormat(Cards[cardID], wanted, free, format);
			
			printf("Memory card %i present\n", cardID);
			
			nError = NO_ERR_SUCCESS;
			return nError;
		}
		else if ( result == sceMcResNoFormat )
		{
			nError = ERR_NOFORMAT;
			return nError;
		}
	}
	
	printf("Memory card %i not present\n", cardID);
	
	nError = ERR_NONE;
	return nError;
#else
	CTimer::Stop();
	
	Cards[cardID].type = 0;
	Cards[cardID].free = 0;
	Cards[cardID].format = 0;
	
	if ( wanted.bSlotFlag )
		Cards[cardID].slot = 0;
			
	//if ( bTypeFlag )
		Cards[cardID].type = 0;
			
	SetFreeAndFormat(Cards[cardID], wanted, 1024 * 1024 * 4, 0);
	
	printf("Memory card %i present\n", cardID);
	
	nError = NO_ERR_SUCCESS;
	return nError;
#endif
}

int32
CMemoryCard::FormatCard(int32 cardID)
{
	CTimer::Stop();
	
#if defined(PS2)
	int cmd = sceMcFuncNoFormat;
	
	int32 r = CheckCardInserted(cardID);
	if ( r == NO_ERR_SUCCESS )
	{
		while ( sceMcFormat(Cards[cardID].port, 0) != sceMcResSucceed )
			;
		
		int result;
		sceMcSync(0, &cmd, &result);
		
		if ( result < sceMcResSucceed )
		{
			printf("Memory card %i could not be formatted\n", cardID);
			
			nError = ERR_FORMATFAILED;
			return nError;
		}
		
		printf("Memory card %i present and formatted\n", cardID);
			
		nError = NO_ERR_SUCCESS;
		return nError;
	}

	return r;
#else
	printf("Memory card %i present and formatted\n", cardID);

	nError = NO_ERR_SUCCESS;
	return nError;
#endif
}

int32
CMemoryCard::PopulateFileTable(int32 cardID)
{
	CTimer::Stop();
	
#if defined (PS2)
	int cmd = sceMcFuncNoGetDir;
	
	ClearFileTableBuffer(cardID);
	
	while ( sceMcGetDir(Cards[cardID].port, 0, "*", 0, ARRAY_SIZE(Cards[cardID].table), Cards[cardID].table) != sceMcResSucceed )
		;
		
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result >= sceMcResSucceed )
	{
		printf("Memory card %i present PopulateFileTables function successfull \n", cardID);
		
		nError = NO_ERR_SUCCESS;
		return nError;
	}
	
	if ( result == sceMcResNoFormat )
	{
		printf("Memory card %i PopulateFileTables function successfull. MemoryCard not Formatted  \n", cardID);
		
		nError = ERR_NOFORMAT;
		return nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		printf("Memory card %i  PopulateFileTables function unsuccessfull. Path does not exist  \n", cardID);
		
		nError = ERR_FILETABLENOENTRY;
		return nError;
	}
	
	printf("Memory card %i not Present\n", cardID);
		
	nError = ERR_NONE;
	return nError;
#else
	ClearFileTableBuffer(cardID);

	char path[512];
	sprintf(path, "%s\\%s\\%s\\*", PCCardsPath, PCCardDir[cardID], CardCurDir[cardID]);
	
	memset(Cards[cardID].table, 0, sizeof(Cards[cardID].table));
	WIN32_FIND_DATA fd; HANDLE hFind; int32 num = 0;
	if ( (hFind = FindFirstFile(path, &fd)) == INVALID_HANDLE_VALUE )
	{
		printf("Memory card %i not Present\n", cardID);
		nError = ERR_NONE;
		return nError;
	}
	do
	{
		AddFoundFile(Cards[cardID], num, fd);
		num++;
	} while( FindNextFile(hFind, &fd) && num < ARRAY_SIZE(Cards[cardID].table) );
	FindClose(hFind);
	
	//todo errors
	
	printf("Memory card %i present PopulateFileTables function successfull \n", cardID);

	nError = NO_ERR_SUCCESS;
	return nError;
#endif
}

#endif
