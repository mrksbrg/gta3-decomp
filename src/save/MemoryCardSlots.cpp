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

static void
ClearSlot(CMemoryCard *card, int32 i)
{
	card->Slots[i] = CMemoryCard::SLOT_NOTPRESENT;
	
	for ( int32 j = 0; j < ARRAY_SIZE(card->SlotFileName[i]); j++ )
		card->SlotFileName[i][j] = L'\0';
	
	for ( int32 j = 0; j < ARRAY_SIZE(card->SlotSaveDate[i]); j++ )
		card->SlotSaveDate[i][j] = L'\0';
	
	UnicodeStrcpy(card->SlotSaveDate[i], TheText.Get("DEFDT"));
}

struct tMonthName
{
	int32 month;
	const char *key;
};

static const tMonthName aMonthNames[] = {
	{ 1, "JAN" },
	{ 2, "FEB" },
	{ 3, "MAR" },
	{ 4, "APR" },
	{ 5, "MAY" },
	{ 6, "JUN" },
	{ 7, "JUL" },
	{ 8, "AUG" },
	{ 9, "SEP" },
	{ 10, "OCT" },
	{ 11, "NOV" },
	{ 12, "DEC" },
};

static void
SetSaveDate(CMemoryCard *card, int32 slot, int32 entry)
{
	char slotdate[30];
	
	int32 sec   = card->Cards[CARD_ONE].table[entry]._Create.Sec;
	int32 month = card->Cards[CARD_ONE].table[entry]._Create.Month;
	int32 year  = card->Cards[CARD_ONE].table[entry]._Create.Year;
	int32 min   = card->Cards[CARD_ONE].table[entry]._Create.Min;
	int32 hour  = card->Cards[CARD_ONE].table[entry]._Create.Hour;
	int32 day   = card->Cards[CARD_ONE].table[entry]._Create.Day;
	
	for ( int32 j = 0; j < ARRAY_SIZE(card->SlotSaveDate[slot]); j++ )
		card->SlotSaveDate[slot][j] = L'\0';
	
	for ( int32 j = 0; j < ARRAY_SIZE(slotdate); j++ )
		slotdate[j] = '\0';
	
	char *monthstr;
	for ( const tMonthName &name : aMonthNames )
		if ( name.month == month )
		{
			monthstr = UnicodeToAsciiForMemoryCard(TheText.Get(name.key));
			break;
		}
	
	sprintf(slotdate, "%02d %s %04d %02d:%02d:%02d", day, monthstr, year, hour, min, sec);
	AsciiToUnicode(slotdate, card->SlotSaveDate[slot]);
}

static bool
IsNameOfSlot(const char *entryname, int32 slot)
{
	char slotnum[30];
	char slotname[30];

	sprintf(slotnum, "%i ", slot+1);
	
	for ( int32 j = 0; j < sizeof(slotname); j++ )
		slotname[j] = '\0';
	
	strncat(slotname, slotnum, sizeof(slotnum)-1);
	
	return !strncmp(slotname, entryname, 1);
}

// A file in the table of the card, and the slot it may belong to
struct CSaveOnCard
{
	int32 slot;
	int32 entry;
	const char *entryname;
};

static void
ShowIfNamed(CMemoryCard *card, const CSaveOnCard &save, bool &bFound)
{
	if ( IsNameOfSlot(save.entryname, save.slot) )
	{
		bFound = true;

		card->Slots[save.slot] = CMemoryCard::SLOT_PRESENT;							
		AsciiToUnicode(save.entryname, card->SlotFileName[save.slot]);
		
		SetSaveDate(card, save.slot, save.entry);
	}
}

static void
ShowSaveInSlot(CMemoryCard *card, int32 cardID, int32 slot, int32 entry)
{
	char *entryname = (char *)card->Cards[cardID].table[entry].EntryName;
	
	bool bFound = false;
#if defined(PS2)
	for ( int32 i = 7; i < ARRAY_SIZE(card->Cards[cardID].table) && !bFound; i++ )
#else
	for ( int32 i = 0; i < ARRAY_SIZE(card->Cards[cardID].table) && !bFound; i++ )
#endif
	{
		ShowIfNamed(card, { slot, entry, entryname }, bFound);
	}
}

static void
ShowBrokenSaveInSlot(CMemoryCard *card, int32 cardID, int32 slot, int32 entry)
{
	char *entryname = (char *)card->Cards[cardID].table[entry].EntryName;
	
	bool bFound = false;
#if defined(PS2)
	for ( int32 i = 7; i < ARRAY_SIZE(card->Cards[cardID].table) && !bFound; i++ ) // again ...
#else
	for ( int32 i = 0; i < ARRAY_SIZE(card->Cards[cardID].table) && !bFound; i++ ) // again ...
#endif
	{
		if ( IsNameOfSlot(entryname, slot) )
		{							
			bFound = true;

			card->Slots[slot] = CMemoryCard::SLOT_CORRUPTED;							
			AsciiToUnicode(entryname, card->SlotFileName[slot]);
		}
	}
}

static void
ShowEntryInSlot(CMemoryCard *card, int32 cardID, int32 slot, int32 entry)
{
	if ( TheMemoryCard.Cards[CARD_ONE].table[entry].FileSizeByte != 0 )
	{
		if (
#if defined(PS2)
			TheMemoryCard.Cards[CARD_ONE].table[entry].AttrFile & sceMcFileAttrClosed &&
#endif
			TheMemoryCard.Cards[CARD_ONE].table[entry].FileSizeByte >= SAVE_FILE_SIZE )
		{
			ShowSaveInSlot(card, cardID, slot, entry);
		}
		else
		{
			ShowBrokenSaveInSlot(card, cardID, slot, entry);
		}
	}
}

static void
FillSlots(CMemoryCard *card, int32 cardID)
{
	for ( int32 slot = 0; slot < CMemoryCard::MAX_SLOTS; slot++ )
	{
#if defined(PS2)
		for ( int32 entry = 7; entry < ARRAY_SIZE(card->Cards[cardID].table); entry++ )
#else
		for ( int32 entry = 0; entry < ARRAY_SIZE(card->Cards[cardID].table); entry++ )
#endif
		{
			ShowEntryInSlot(card, cardID, slot, entry);
		}
	}
}

void
CMemoryCard::PopulateSlotInfo(int32 cardID)
{
	CTimer::Stop();
	
	for ( int32 i = 0; i < MAX_SLOTS; i++ )
		ClearSlot(this, i);
	
	TheMemoryCard.PopulateCardFlags(cardID, { false, false, true, true });
	
	if ( nError != NO_ERR_SUCCESS )
		return;
	
	TheMemoryCard.ChangeDirectory(cardID, TheMemoryCard.Cards[CARD_ONE].dir);
	
	if ( nError != NO_ERR_SUCCESS && nError != ERR_DIRNOENTRY )
		return;
	
	PopulateFileTable(cardID);
	
	if ( nError != NO_ERR_SUCCESS && nError != ERR_FILETABLENOENTRY )
		return;
	
	FillSlots(this, cardID);
	
	nError = NO_ERR_SUCCESS;
	return;
}

int32
CMemoryCard::GetInfoOnSpecificSlot(int32 slotID)
{
	return Slots[slotID];
}

wchar *
CMemoryCard::GetDateAndTimeOfSavedGame(int32 slotID)
{
	return SlotSaveDate[slotID];
}

void
CMemoryCard::SaveSlot(int32 slotID)
{
	bool bSave = true;
	
	for ( int32 j = 0; j < sizeof(ValidSaveName); j++ )
		ValidSaveName[j] = '\0';
						
	char buff[100];
	
	sprintf(buff, "%i ", slotID+1);
	strncat(ValidSaveName, buff, sizeof(ValidSaveName) - 1);
	
	if ( CStats::LastMissionPassedName[0] != '\0' )
	{
		char mission[100];
		
		strcpy(mission, UnicodeToAsciiForMemoryCard(TheText.Get(CStats::LastMissionPassedName)));
		
#ifdef FIX_BUGS
		strncat(ValidSaveName, mission, sizeof(ValidSaveName)-1);
#else
		strncat(ValidSaveName, mission, 21);
		strncat(ValidSaveName, "...", strlen("..."));
#endif
	}
	
	if ( !CheckGameDirectoryThere(CARD_ONE) )
	{
		DeleteEverythingInGameRoot(CARD_ONE);
		bSave = CreateGameDirectoryFromScratch(CARD_ONE);
	}
	
	if ( bSave )
	{
		if ( Slots[slotID] == SLOT_PRESENT )
		{
			TheMemoryCard.ChangeDirectory(CARD_ONE, Cards[CurrentCard].dir);
			if ( nError == NO_ERR_SUCCESS )
				TheMemoryCard.DeleteMemoryCardFile(CARD_ONE, UnicodeToAsciiForMemoryCard(SlotFileName[slotID]));
		}
		
		SaveGame();
	}
	
	CTimer::Stop();
	CStreaming::FlushRequestList();
	CStreaming::DeleteRwObjectsAfterDeath(FindPlayerPed()->GetPosition());
	CStreaming::RemoveUnusedModelsInLoadedList();
	CGame::DrasticTidyUpMemory(false);
	CTimer::Update();
}

void
CMemoryCard::DeleteSlot(int32 slotID)
{
	TheMemoryCard.ChangeDirectory(CARD_ONE, Cards[CurrentCard].dir);
	
	if ( nError == NO_ERR_SUCCESS )
		TheMemoryCard.DeleteMemoryCardFile(CARD_ONE, UnicodeToAsciiForMemoryCard(SlotFileName[slotID]));
}

void
CMemoryCard::LoadSlotToBuffer(int32 slotID)
{
	CStreaming::DeleteAllRwObjects();
	
	strcpy(LoadFileName, UnicodeToAsciiForMemoryCard(SlotFileName[slotID]));
	
	TheMemoryCard.ChangeDirectory(CARD_ONE, Cards[CurrentCard].dir);
	
	if ( nError == NO_ERR_SUCCESS )
		TheMemoryCard.CheckDataNotCorrupt(LoadFileName);
}

wchar *
CMemoryCard::GetNameOfSavedGame(int32 slotID)
{
	return SlotFileName[slotID];
}

#endif
