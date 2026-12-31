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

void
CMemoryCard::PopulateErrorMessage()
{
	switch ( nError )
	{
		case ERR_WRITEFULLDEVICE:
		case ERR_DIRFULLDEVICE:
			pErrorMsg = TheText.Get("SLONDR"); break; // Insufficient space to save. Please insert a Memory Card (PS2) with at least 500KB of free space available into MEMORY CARD slot 1.
		case ERR_FORMATFAILED:
			pErrorMsg = TheText.Get("SLONFM"); break; // Error formatting Memory Card (PS2) in MEMORY CARD slot 1.
		case ERR_SAVEFAILED:
			pErrorMsg = TheText.Get("SLNSP");  break; // Insufficient space to save. Please insert a Memory Card (PS2) with at least 200KB of free space available into MEMORY CARD slot 1.
		case ERR_DELETEDENIED:
		case ERR_NOFORMAT:
			pErrorMsg = TheText.Get("SLONNF"); break; // Memory Card (PS2) in MEMORY CARD slot 1 is unformatted.
		case ERR_NONE:
			pErrorMsg = TheText.Get("SLONNO"); break; // No Memory Card (PS2) in MEMORY CARD slot 1.
	}
}

#if defined(PS2)
static void
SayWhatWasWritten(int32 file, int result, int result1)
{
	if ( result > 0 && result1 == sceMcResSucceed )
	{
		printf("%i Bytes written for Filehandle %i \n", result, file);
	}
	else if ( result == sceMcResSucceed && result1 == sceMcResSucceed )
	{
		printf("Filehandle %i was flushed\n", file);
	}
}
#endif

int32
CMemoryCard::WritetoMemCard(int32 file, void *buff, int32 size)
{
#if defined(PS2)
	int cmd = sceMcFuncNoWrite;
	int result = sceMcResSucceed;
	int result1 = sceMcResSucceed;
	
	CTimer::Stop();
	
	while ( sceMcWrite(file, buff, size) != sceMcResSucceed )
		;
	
	sceMcSync(0, &cmd, &result);
	
	if ( result == sceMcResNoFormat )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		nError = ERR_NOFORMAT;
		return nError;
	}
	
	if ( result == sceMcResFullDevice )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		nError = ERR_WRITEFULLDEVICE;
		return nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		nError = ERR_WRITENOENTRY;
		return nError;
	}
	
	if ( result == sceMcResDeniedPermit )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		nError = ERR_WRITEDENIED;
		return nError;
	}
	
	if ( result == sceMcResFailReplace )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		nError = ERR_WRITEFAILED;
		return nError;
	}
	
	if ( result <= -10 )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		nError = ERR_NONE;
		return nError;
	}
	
	cmd = sceMcFuncNoFlush;
	
	while ( sceMcFlush(file) != sceMcResSucceed )
		;
	
	sceMcSync(0, &cmd, &result1);
	
	if ( result1 == sceMcResNoFormat )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		nError = ERR_NOFORMAT;
		return nError;
	}
	
	if ( result1 == sceMcResNoEntry )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		nError = ERR_FLUSHNOENTRY;
		return nError;
	}
	
	if ( result1 <= -10 )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		nError = ERR_NONE;
		return nError;
	}
	
	SayWhatWasWritten(file, result, result1);
	
	nError = NO_ERR_SUCCESS;
	return nError;
#else
	CTimer::Stop();

	int32 s = CFileMgr::Write(file, (const char *)buff, size);
	if ( s == size )
	{
		printf("%i Bytes written for Filehandle %i \n", s, file);
		nError = NO_ERR_SUCCESS;
		return s;
	}
	
	nError = ERR_NONE;
	return s;
#endif
}

#endif
