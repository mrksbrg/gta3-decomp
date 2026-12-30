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

extern char icon_one[16];
extern char icon_two[16];
extern char icon_three[16];
extern char TheGameRootDirectory[64];

#if defined(GTA_PC)
extern char CardCurDir[MAX_CARDS][260];
extern char PCCardsPath[260];
extern char PCCardDir[MAX_CARDS][12];
#endif

#define ReadDataFromBufferPointer(buf, to) memcpy(&to, buf, sizeof(to)); buf += align4bytes(sizeof(to));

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
WaitAMoment(void)
{
	CTimer::Update();
	uint32 startTime = CTimer::GetTimeInMillisecondsPauseMode();
	
	while ( CTimer::GetTimeInMillisecondsPauseMode()-startTime < 1250 )
	{
		for ( int32 i = 0; i < 1000; i++ )
			powf(3.33f, 3.444f);
		
		CTimer::Update();
	}
}

static int
align4bytes(int32 size)
{
	return (size + 3) & 0xFFFFFFFC;
}

int32
CMemoryCard::LookForRootDirectory(int32 cardID)
{
	CTimer::Stop();
	
#if defined(PS2)	
	int cmd = sceMcFuncNoGetDir;
	
	while ( sceMcGetDir(Cards[cardID].port, 0, Cards[cardID].dir, 0, ARRAY_SIZE(Cards[cardID].table), Cards[cardID].table) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result == 0 )
	{
		nError = NO_ERR_SUCCESS;
		return ERR_NOROOTDIR;
	}
	
	if ( result > sceMcResSucceed )
	{
		printf("Memory card %i present PopulateFileTables function NO_ERR_SUCCESSfull \n", cardID);
		
		nError = NO_ERR_SUCCESS;
		return nError;
	}
	
	if ( result == sceMcResNoFormat )
	{
		printf("Memory card %i PopulateFileTables function unNO_ERR_SUCCESSfull. MemoryCard not Formatted  \n", cardID);
		
		nError = ERR_NOFORMAT;
		return nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		printf("Memory card %i  PopulateFileTables function unNO_ERR_SUCCESSfull. Path does not exist  \n", cardID);
		
		nError = ERR_FILETABLENOENTRY;
		return nError;
	}
	
	printf("Memory card %i not Present\n", cardID);
		
	nError = ERR_NONE;
	return nError;
#else
	char path[512];
	sprintf(path, "%s\\%s\\%s", PCCardsPath, PCCardDir[cardID], Cards[cardID].dir);
	
	memset(Cards[cardID].table, 0, sizeof(Cards[cardID].table));
	WIN32_FIND_DATA fd; HANDLE hFind; int32 num = 0;
	if ( (hFind = FindFirstFile(path, &fd)) == INVALID_HANDLE_VALUE )
	{
		nError = NO_ERR_SUCCESS;
		return ERR_NOROOTDIR;
	}
	do
	{
		AddFoundFile(Cards[cardID], num, fd);
		num++;
	} while( FindNextFile(hFind, &fd) && num < ARRAY_SIZE(Cards[cardID].table) );
	FindClose(hFind);
	
	if ( num == 0 )
	{
		nError = NO_ERR_SUCCESS;
		return ERR_NOROOTDIR;
	}
	
	//todo errors
	
	printf("Memory card %i present PopulateFileTables function NO_ERR_SUCCESSfull \n", cardID);
	
	nError = NO_ERR_SUCCESS;
	return nError;
#endif
}

int32
CMemoryCard::FillFirstFileWithGuff(int32 cardID)
{
	CTimer::Stop();
	
	char buff[80];
	strncpy(buff, Cards[cardID].dir+1, sizeof(buff) - 1);
	
	int32 file = CreateMemCardFileReadWrite(Cards[cardID].port, buff);
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	const int32 kBlockSize = GUFF_FILE_SIZE / 3;
	
	work_buff[kBlockSize-1] = 5;
	WritetoMemCard(file, work_buff, kBlockSize);
	WritetoMemCard(file, work_buff, kBlockSize);
	WritetoMemCard(file, work_buff, kBlockSize);
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	CloseMemCardFile(file);
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	return RES_SUCCESS;
}

template<class T> static bool
IsTimeSet(const T &time)
{
	return time.Sec   != 0
		|| time.Min   != 0
		|| time.Hour  != 0
		|| time.Day   != 0
		|| time.Month != 0
		|| time.Year  != 0;
}

template<class T> static void
SetDate(CDate &date, const T &time)
{
	date.m_nSecond = time.Sec;
	date.m_nMinute = time.Min;
	date.m_nHour   = time.Hour; 
	date.m_nDay    = time.Day;
	date.m_nMonth  = time.Month;
	date.m_nYear   = time.Year;
}

static bool
IsDateSet(const CDate &date)
{
	return date.m_nSecond != 0
		|| date.m_nMinute != 0
		|| date.m_nHour   != 0
		|| date.m_nDay    != 0
		|| date.m_nMonth  != 0
		|| date.m_nYear   != 0;
}

static bool
IsSaveFile(CMemoryCard *card, int32 entry)
{
	return card->Cards[CARD_ONE].table[entry].FileSizeByte != 0
		&& card->Cards[CARD_ONE].table[entry].FileSizeByte >= SAVE_FILE_SIZE;
}

static bool
ReadDateOfSaveFile(CMemoryCard *card, int32 entry, CDate &date1)
{
	bool found = false;
					
	if ( IsTimeSet(card->Cards[CARD_ONE].table[entry]._Modify) )
	{
		SetDate(date1, card->Cards[CARD_ONE].table[entry]._Modify);
		
		if ( IsSaveFile(card, entry) )
		{
			found = true;
		}
	}
	else
	if ( IsTimeSet(card->Cards[CARD_ONE].table[entry]._Create) )
	{
		SetDate(date1, card->Cards[CARD_ONE].table[entry]._Create);
		
		if ( IsSaveFile(card, entry) )
		{
			found = true;
		}
	}
	
	return found;
}

bool
CMemoryCard::FindMostRecentFileName(int32 cardID, char *filename)
{
	CDate date1, date2;
	
	CTimer::Stop();
	
#if defined(PS2)
	int cmd = sceMcFuncNoGetDir;
	
	ClearFileTableBuffer(cardID);
	
	while ( sceMcGetDir(Cards[cardID].port, 0, "*", 0, ARRAY_SIZE(Cards[cardID].table), Cards[cardID].table) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result >= sceMcResSucceed )
	{
		printf("Memory card %i present PopulateFileTables function NO_ERR_SUCCESSfull \n", cardID);
		nError = NO_ERR_SUCCESS;
		
		for ( int32 entry = 7; entry < ARRAY_SIZE(Cards[CARD_ONE].table); entry++ )
		{
			bool found = false;
							
			if ( IsTimeSet(Cards[CARD_ONE].table[entry]._Modify) )
			{
				SetDate(date1, Cards[CARD_ONE].table[entry]._Modify);
				
				if ( Cards[CARD_ONE].table[entry].FileSizeByte != 0
					&& Cards[CARD_ONE].table[entry].AttrFile & sceMcFileAttrClosed
					&& Cards[CARD_ONE].table[entry].FileSizeByte >= SAVE_FILE_SIZE )
				{
					found = true;
				}
			}
			else
			if ( IsTimeSet(Cards[CARD_ONE].table[entry]._Create) )
			{
				SetDate(date1, Cards[CARD_ONE].table[entry]._Create);
				
				if ( Cards[CARD_ONE].table[entry].FileSizeByte != 0
					&& Cards[CARD_ONE].table[entry].AttrFile & sceMcFileAttrClosed
					&& Cards[CARD_ONE].table[entry].FileSizeByte >= SAVE_FILE_SIZE )
				{
					found = true;
				}
			}
			
			if ( found )
			{
				int32 d;
				if ( date1 > date2 )      d = 1;
				else if ( date1 < date2 ) d = 2;
				else                      d = 0;
				
				if ( d == 1 )
				{
					char *entryname = (char *)Cards[CARD_ONE].table[entry].EntryName;
					
					date2 = date1;
					strncpy(filename, entryname, 28);
				}
				else
				{
					int32 d;
					if ( date1 > date2 )      d = 1;
					else if ( date1 < date2 ) d = 2;
					else                      d = 0;
					
					if ( d == 0 )
					{
						char *entryname = (char *)Cards[CARD_ONE].table[entry].EntryName;
						date2 = date1;
						strncpy(filename, entryname, 28);
					}
				}
			}
		}
		
		if ( IsDateSet(date2) )
		{
			return true;
		}
		
		return false;
	}
	
	if ( result == sceMcResNoFormat )
	{
		printf("Memory card %i PopulateFileTables function unNO_ERR_SUCCESSfull. MemoryCard not Formatted  \n", cardID);
		nError = ERR_NOFORMAT;
		return false;
	}
	
	if ( result == sceMcResNoEntry )
	{
		printf("Memory card %i  PopulateFileTables function unNO_ERR_SUCCESSfull. Path does not exist  \n", cardID);
		nError = ERR_FILETABLENOENTRY;
		return false;
	}
	
	printf("Memory card %i not Present\n", cardID);
	nError = ERR_NONE;
	return false;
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
	
	if ( num > 0 )
	{
		printf("Memory card %i present PopulateFileTables function NO_ERR_SUCCESSfull \n", cardID);
		nError = NO_ERR_SUCCESS;
		
		for ( int32 entry = 0; entry < ARRAY_SIZE(Cards[CARD_ONE].table); entry++ )
		{
			if ( ReadDateOfSaveFile(this, entry, date1) )
			{
				int32 d;
				if ( date1 > date2 )      d = 1;
				else if ( date1 < date2 ) d = 2;
				else                      d = 0;
				
				if ( d == 1 )
				{
					char *entryname = (char *)Cards[CARD_ONE].table[entry].EntryName;
					
					date2 = date1;
					strncpy(filename, entryname, 28);
				}
				else
				{
					int32 d;
					if ( date1 > date2 )      d = 1;
					else if ( date1 < date2 ) d = 2;
					else                      d = 0;
					
					if ( d == 0 )
					{
						char *entryname = (char *)Cards[CARD_ONE].table[entry].EntryName;
						date2 = date1;
						strncpy(filename, entryname, 28);
					}
				}
			}
		}
		
		if ( IsDateSet(date2) )
		{
			return true;
		}
		
		return false;
	}
	
	//todo errors
	
	nError = ERR_NONE;
	return false;
#endif
}

void
CMemoryCard::ClearFileTableBuffer(int32 cardID)
{
	for ( int32 i = 0; i < ARRAY_SIZE(Cards[cardID].table); i++ )
	{
		Cards[cardID].table[i].FileSizeByte = 0;
		strncpy((char *)Cards[cardID].table[i].EntryName, " ", sizeof(Cards[cardID].table[i].EntryName) - 1);
	}
}

int32
CMemoryCard::GetClusterAmountForFileCreation(int32 port)
{
#if defined(PS2)
	int cmd = sceMcFuncNoEntSpace;
	int result = 0;
	
	CTimer::Stop();
	
	while ( sceMcGetEntSpace(port, 0, TheGameRootDirectory) != sceMcResSucceed )
		;
	
	sceMcSync(0, &cmd, &result);
	
	if ( result >= sceMcResSucceed )
	{
		nError = NO_ERR_SUCCESS;
		return result;
	}
	
	if ( result == sceMcResNoFormat )
	{
		nError = ERR_NOFORMAT;
		return nError;
	}
	
	nError = ERR_NONE;
	return nError;
#else
	CTimer::Stop();
	nError = NO_ERR_SUCCESS;
	return 0;
#endif
}

bool
CMemoryCard::DeleteEverythingInGameRoot(int32 cardID)
{
	CTimer::Stop();
	
	ChangeDirectory(CurrentCard, Cards[CurrentCard].dir);
	
	if ( nError != NO_ERR_SUCCESS )
		return false;
	
	PopulateFileTable(cardID);
	
	for ( int32 i = ARRAY_SIZE(Cards[cardID].table) - 1; i >= 0; i--)
		DeleteMemoryCardFile(cardID, (char *)Cards[cardID].table[i].EntryName);
	
	ChangeDirectory(CurrentCard, "/");
	
	DeleteMemoryCardFile(cardID, Cards[CurrentCard].dir);
	
	if ( nError != NO_ERR_SUCCESS )
		return false;
	
	return true;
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

int32
CMemoryCard::CheckDataNotCorrupt(char *filename)
{
	CheckSum = 0;
	
	int32 lang = 0;
	int32 level = 0;
	
	LastBlockSize = 0;
	
	char buf[100*4];
	
	for ( int32 i = 0; i < sizeof(buf); i++ )
		buf[i] = '\0';
	
	strncpy(buf, Cards[CurrentCard].dir, sizeof(buf) - 1);
	strncat(buf, "/", sizeof(buf) - 1);
	strcat (buf, filename);
	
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
		
		if ( blocknum == 0 )
		{
			ReadLevelAndLanguage(level, lang);
		}
		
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

int32
CMemoryCard::GetLanguageToLoad(void)
{
	return m_LanguageToLoad;
}

int32
CMemoryCard::GetLevelToLoad(void)
{
	return m_LevelToLoad;
}

static bool
HasFile(int32 cardID, const char *name)
{
	bool entryExist = false;
	if ( TheMemoryCard.PopulateFileTable(cardID) == CMemoryCard::NO_ERR_SUCCESS )
	{
		for ( int32 i = 0; i < ARRAY_SIZE(TheMemoryCard.Cards[cardID].table); i++ )
		{
			if ( !strcmp(name, (char *)TheMemoryCard.Cards[cardID].table[i].EntryName) )
			{
				entryExist = true;
				break;
			}
		}
	}
	return entryExist;
}

static bool
LookForIcon(CMemoryCard *card, const char *name, int32 &err)
{
	if ( !HasFile(CARD_ONE, name) )
		err = CMemoryCard::RES_FAILED;
	
	return card->nError == CMemoryCard::NO_ERR_SUCCESS;
}

static bool
OpenGameDirectory(CMemoryCard *card)
{
	TheMemoryCard.ChangeDirectory(CARD_ONE, "/");
	
	if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
		return false;

	int32 r = card->LookForRootDirectory(CARD_ONE);
	
	if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
		return false;
	
	if ( r == CMemoryCard::ERR_NOROOTDIR )
	{
		card->CreateRootDirectory(CARD_ONE);
		
		if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
			card->DeleteEverythingInGameRoot(CARD_ONE);
	}
	
	card->ChangeDirectory(CARD_ONE, card->Cards[CARD_ONE].dir);
	
	if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
		return false;
	
	card->PopulateFileTable(CARD_ONE);
	
	if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
		return false;
	
	return true;
}

bool
CMemoryCard::CreateGameDirectoryFromScratch(int32 cardID)
{
	TheMemoryCard.PopulateCardFlags(cardID, false, false, true, true);
	
	int32 err = RES_SUCCESS;
	
	if ( nError != NO_ERR_SUCCESS )
		return false;
	
	if ( Cards[CurrentCard].free < 500 )
	{
		WaitAMoment();
		nError = ERR_DIRFULLDEVICE;
		return false;
	}
	
	if ( !OpenGameDirectory(this) )
		return false;
	
#if defined(PS2)
	if ( !LookForIcon(this, "icon.sys", err) )
		return false;
	
	if ( !LookForIcon(this, icon_one, err) )
		return false;
	
	if ( !LookForIcon(this, icon_two, err) )
		return false;
	
	if ( !LookForIcon(this, icon_three, err) )
		return false;
	
	if ( err != RES_SUCCESS )
	{
		int32 icon = CreateIconFiles(CARD_ONE, icon_one, icon_two, icon_three);
		
		if ( nError != NO_ERR_SUCCESS )
			return false;
		
		if ( icon != RES_SUCCESS )
			DeleteEverythingInGameRoot(CARD_ONE);
	}
#endif
	
	int32 guff = FillFirstFileWithGuff(CARD_ONE);
	
	if ( nError != NO_ERR_SUCCESS )
		return false;
	
	if ( guff == RES_SUCCESS )
	{
		printf("Game Default directory present");
		return true;
	}
	
	DeleteEverythingInGameRoot(CARD_ONE);
	
	return false;
}

bool
CMemoryCard::CheckGameDirectoryThere(int32 cardID)
{
	TheMemoryCard.PopulateCardFlags(cardID, false, false, true, true);
	
	if ( TheMemoryCard.nError != NO_ERR_SUCCESS )
		return false;
	
	TheMemoryCard.ChangeDirectory(cardID, Cards[CARD_ONE].dir);
	
	if ( TheMemoryCard.nError != NO_ERR_SUCCESS )
		return false;
	
	PopulateFileTable(cardID);
	
	if ( TheMemoryCard.nError != NO_ERR_SUCCESS )
		return false;
	
#if defined(PS2)
	if ( !HasFile(cardID, "icon.sys") )
		return false;
	
	if ( !HasFile(cardID, icon_one) )
		return false;
	
	if ( !HasFile(cardID, icon_two) )
		return false;
	
	if ( !HasFile(cardID, icon_three) )
		return false;
#endif
	
	char buff[80];
	
	strncpy(buff, Cards[cardID].dir+1, sizeof(buff) - 1);


	if ( !HasFile(cardID, buff) )
		return false;
	
	printf("Game directory present");
	
	return true;
}

#endif
