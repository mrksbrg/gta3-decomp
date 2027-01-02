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
LookInTable(int32 cardID, const char *name, bool &entryExist)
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

static bool
HasFile(int32 cardID, const char *name)
{
	bool entryExist = false;
	if ( TheMemoryCard.PopulateFileTable(cardID) == CMemoryCard::NO_ERR_SUCCESS )
	{
		LookInTable(cardID, name, entryExist);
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

static void
MakeRootDirectory(CMemoryCard *card)
{
	card->CreateRootDirectory(CARD_ONE);
	
	if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
		card->DeleteEverythingInGameRoot(CARD_ONE);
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
		MakeRootDirectory(card);
	}
	
	card->ChangeDirectory(CARD_ONE, card->Cards[CARD_ONE].dir);
	
	if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
		return false;
	
	card->PopulateFileTable(CARD_ONE);
	
	if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
		return false;
	
	return true;
}

#if defined(PS2)
static bool
FailsToMakeIcons(CMemoryCard *card)
{
	int32 icon = card->CreateIconFiles(CARD_ONE, icon_one, icon_two, icon_three);
	
	if ( card->nError != card->NO_ERR_SUCCESS )
		return true;
	
	if ( icon != card->RES_SUCCESS )
		card->DeleteEverythingInGameRoot(CARD_ONE);
	
	return false;
}
#endif

#if defined(PS2)
// Looks for the icon files and makes them if one is missing; true if the card reports an error
static bool
FailsToProvideIcons(CMemoryCard *card, int32 &err)
{
	if ( !LookForIcon(card, "icon.sys", err) )
		return true;
	
	if ( !LookForIcon(card, icon_one, err) )
		return true;
	
	if ( !LookForIcon(card, icon_two, err) )
		return true;
	
	if ( !LookForIcon(card, icon_three, err) )
		return true;
	
	if ( err != card->RES_SUCCESS )
	{
		if ( FailsToMakeIcons(card) )
			return true;
	}
	
	return false;
}
#endif

bool
CMemoryCard::CreateGameDirectoryFromScratch(int32 cardID)
{
	TheMemoryCard.PopulateCardFlags(cardID, { false, false, true, true });
	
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
	if ( FailsToProvideIcons(this, err) )
		return false;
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

static bool
FailsToReadDirectory(CMemoryCard *card, int32 cardID)
{
	TheMemoryCard.PopulateCardFlags(cardID, { false, false, true, true });
	
	if ( TheMemoryCard.nError != card->NO_ERR_SUCCESS )
		return true;
	
	TheMemoryCard.ChangeDirectory(cardID, card->Cards[CARD_ONE].dir);
	
	if ( TheMemoryCard.nError != card->NO_ERR_SUCCESS )
		return true;
	
	card->PopulateFileTable(cardID);
	
	if ( TheMemoryCard.nError != card->NO_ERR_SUCCESS )
		return true;
	
	return false;
}

#if defined(PS2)
// One of the icon files isn't in the directory
static bool
MissesAnIcon(int32 cardID)
{
	if ( !HasFile(cardID, "icon.sys") )
		return true;
	
	if ( !HasFile(cardID, icon_one) )
		return true;
	
	if ( !HasFile(cardID, icon_two) )
		return true;
	
	if ( !HasFile(cardID, icon_three) )
		return true;
	
	return false;
}
#endif

bool
CMemoryCard::CheckGameDirectoryThere(int32 cardID)
{
	if ( FailsToReadDirectory(this, cardID) )
		return false;
	
#if defined(PS2)
	if ( MissesAnIcon(cardID) )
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
