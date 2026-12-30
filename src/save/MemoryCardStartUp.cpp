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

static bool
IsRoomForSaveMissing(CMemoryCard *card, int32 cardID)
{
	TheMemoryCard.PopulateCardFlags(cardID, false, false, true, true);
	return card->Cards[card->CurrentCard].free < 200;
}

static bool
NeedsRoomForSave(CMemoryCard *card, int32 cardID)
{
	if ( TheMemoryCard.ChangeDirectory(CARD_ONE, card->Cards[CARD_ONE].dir) == CMemoryCard::ERR_NONE )
		return false;
	
	if ( TheMemoryCard.FindMostRecentFileName(CARD_ONE, card->MostRecentFile) == true )
	{
		if ( TheMemoryCard.CheckDataNotCorrupt(card->MostRecentFile) == CMemoryCard::RES_FAILED )
		{
			if ( IsRoomForSaveMissing(card, cardID) )
				return true;
		}
	}
	else
	{
		if ( IsRoomForSaveMissing(card, cardID) )
			return true;
	}
	
	return false;
}

static int32
StateWithoutGameDirectory(CMemoryCard *card, int32 cardID)
{
	if ( card->nError == CMemoryCard::ERR_NONE )
		return CMemoryCard::MCSTATE_NOCARD;
	
	card->DeleteEverythingInGameRoot(cardID);
	if ( card->nError == CMemoryCard::ERR_NONE )
		return CMemoryCard::MCSTATE_NOCARD;
	
	TheMemoryCard.PopulateCardFlags(cardID, false, false, true, true);
	if ( card->nError == CMemoryCard::ERR_NONE )
		return CMemoryCard::MCSTATE_NOCARD;
	
	if ( card->Cards[card->CurrentCard].free < 500 )
		return CMemoryCard::MCSTATE_NEED_500KB;
	
	return CMemoryCard::MCSTATE_OK;
}

int32
CMemoryCard::CheckCardStateAtGameStartUp(int32 cardID)
{
	CheckCardInserted(cardID);
	if ( nError == ERR_NOFORMAT )
		return MCSTATE_OK;
	if ( nError == ERR_NONE )
		return MCSTATE_NOCARD;
	
	if ( !CheckGameDirectoryThere(cardID) )
		return StateWithoutGameDirectory(this, cardID);
	
	TheMemoryCard.CheckCardInserted(CARD_ONE);
	
	if ( nError == NO_ERR_SUCCESS )
	{
		if ( NeedsRoomForSave(this, cardID) )
			return MCSTATE_NEED_200KB;
	}
	
	if ( TheMemoryCard.CheckCardInserted(CARD_ONE) != NO_ERR_SUCCESS )
		return MCSTATE_NOCARD;
	
	return MCSTATE_OK;
}

#endif
