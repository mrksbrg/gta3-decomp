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

#define WriteDataToBufferPointer(buf, from) memcpy(buf, &from, sizeof(from)); buf += align4bytes(sizeof(from));

static int
align4bytes(int32 size)
{
	return (size + 3) & 0xFFFFFFFC;
}

static inline void
MakeSpaceForSizeInBufferPointer(uint8 *&presize, uint8 *&buf, uint8 *&postsize)
{
	presize = buf;
	buf += sizeof(uint32);
	postsize = buf;
}

static inline void
CopySizeAndPreparePointer(uint8 *&buf, uint8 *&postbuf, uint8 *&postbuf2, uint32 &unused, uint32 &size)
{
	memcpy(buf, &size, sizeof(size));
	size = align4bytes(size);
	postbuf2 += size;
	postbuf = postbuf2;
}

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
RememberSavedName(void)
{
	strncpy(SaveFileNameJustSaved, ValidSaveName, sizeof(SaveFileNameJustSaved) - 1);
}

static void
SavePlace(uint8 *&buf)
{
	WriteDataToBufferPointer(buf, CGame::currLevel);
	WriteDataToBufferPointer(buf, TheCamera.GetPosition().x);
	WriteDataToBufferPointer(buf, TheCamera.GetPosition().y);
	WriteDataToBufferPointer(buf, TheCamera.GetPosition().z);
}

static void
SaveTimeSteps(uint8 *&buf)
{
	WriteDataToBufferPointer(buf, CTimeStep::ms_fTimeStep);
	WriteDataToBufferPointer(buf, CTimeStep::ms_fFramesPerUpdate);
	WriteDataToBufferPointer(buf, CTimeStep::ms_fTimeScale);
}

static void
SaveWeather(uint8 *&buf)
{
	WriteDataToBufferPointer(buf, CWeather::OldWeatherType);
	WriteDataToBufferPointer(buf, CWeather::NewWeatherType);
	WriteDataToBufferPointer(buf, CWeather::ForcedWeatherType);
	WriteDataToBufferPointer(buf, CWeather::InterpolationValue);
}

static void
SavePreferences(uint8 *&buf)
{
	WriteDataToBufferPointer(buf, CMenuManager::m_PrefsMusicVolume);
	WriteDataToBufferPointer(buf, CMenuManager::m_PrefsSfxVolume);
	WriteDataToBufferPointer(buf, CMenuManager::m_PrefsControllerConfig);
	WriteDataToBufferPointer(buf, CMenuManager::m_PrefsUseVibration);
	WriteDataToBufferPointer(buf, CMenuManager::m_PrefsStereoMono);
	WriteDataToBufferPointer(buf, CMenuManager::m_PrefsRadioStation);
	WriteDataToBufferPointer(buf, CMenuManager::m_PrefsBrightness);
	WriteDataToBufferPointer(buf, CMenuManager::m_PrefsShowTrails);
	WriteDataToBufferPointer(buf, CMenuManager::m_PrefsShowSubtitles);
	WriteDataToBufferPointer(buf, CMenuManager::m_PrefsLanguage);
	WriteDataToBufferPointer(buf, CMenuManager::m_PrefsUseWideScreen);
}

static void
SaveDate(uint8 *&buf)
{
	WriteDataToBufferPointer(buf, CompileDateAndTime.m_nSecond);
	WriteDataToBufferPointer(buf, CompileDateAndTime.m_nMinute);
	WriteDataToBufferPointer(buf, CompileDateAndTime.m_nHour);
	WriteDataToBufferPointer(buf, CompileDateAndTime.m_nDay);
	WriteDataToBufferPointer(buf, CompileDateAndTime.m_nMonth);
	WriteDataToBufferPointer(buf, CompileDateAndTime.m_nYear);
}

static void
FillSaveFile(CMemoryCard *card, int32 file, uint32 saveSize, uint32 totalSize)
{
	uint32 size;
	
	for (int32 i = 0; i < 3; i++)
	{
		size = align4bytes(saveSize - totalSize - 4);
		if (size > sizeof(work_buff))
			size = sizeof(work_buff);
		if (size > 4) {
			card->DoClassSaveRoutine(file, work_buff, size);
			totalSize += size;
		}
	}
}

static bool
IsRoomForSave(CMemoryCard *card)
{
	int32 minfree = 198;
	
	card->PopulateCardFlags(card->CurrentCard, { false, false, true, false });
	
	if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
		return false;
	
	minfree += card->GetClusterAmountForFileCreation(card->CurrentCard);
	
	if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
		return false;
	
	if ( card->Cards[card->CurrentCard].free < 200 )
	{
		WaitAMoment();
		card->nError = CMemoryCard::ERR_SAVEFAILED;
		return false;
	}
	
	if ( card->Cards[card->CurrentCard].free < minfree )
	{
		WaitAMoment();
		card->nError = CMemoryCard::ERR_SAVEFAILED;
		return false;
	}
	
	return true;
}

static void
SaveClock(uint8 *&buf)
{
	WriteDataToBufferPointer(buf, CClock::ms_nMillisecondsPerGameMinute);
	WriteDataToBufferPointer(buf, CClock::ms_nLastClockTick);
	WriteDataToBufferPointer(buf, CClock::ms_nGameClockHours);
	WriteDataToBufferPointer(buf, CClock::ms_nGameClockMinutes);
}

static void
SaveScriptsAndPools(uint8 *&buf, uint32 &reserved, uint32 &size)
{
	uint8 *presize;
	uint8 *postsize;
	
	#define WriteSaveDataBlock(save_func)\
		do {\
			MakeSpaceForSizeInBufferPointer(presize, buf, postsize);\
			save_func(buf, &size);\
			CopySizeAndPreparePointer(presize, buf, postsize, reserved, size);\
		} while (0)
	
	WriteSaveDataBlock(CTheScripts::SaveAllScripts);
	printf("Script Save Size %d, \n", size);
	
	WriteSaveDataBlock(CPools::SavePedPool);
	printf("PedPool Save Size %d, \n", size);
	
	WriteSaveDataBlock(CGarages::Save);
	printf("Garage Save Size %d, \n", size);
	
	WriteSaveDataBlock(CPools::SaveVehiclePool);
	printf("Vehicle Save Size %d, \n", size);
}

static void
SaveObjectsAndPaths(uint8 *&buf, uint32 &reserved, uint32 &size)
{
	uint8 *presize;
	uint8 *postsize;
	
	WriteSaveDataBlock(CPools::SaveObjectPool);
	printf("Object Save Size %d, \n", size);
	
	WriteSaveDataBlock(ThePaths.Save);
	printf("The Paths Save Size %d, \n", size);
	
	WriteSaveDataBlock(CCranes::Save);
	printf("Cranes Save Size %d, \n", size);
}

static void
SavePeopleAndPlaces(uint8 *&buf, uint32 &reserved, uint32 &size)
{
	uint8 *presize;
	uint8 *postsize;
	
	WriteSaveDataBlock(CPickups::Save);
	printf("Pick Ups Save Size %d, \n", size);
	
	WriteSaveDataBlock(gPhoneInfo.Save);
	printf("Phones Save Size %d, \n", size);
	
	WriteSaveDataBlock(CRestart::SaveAllRestartPoints);
	printf("RestartPoints Save Size %d, \n", size);
	
	WriteSaveDataBlock(CRadar::SaveAllRadarBlips);
	printf("Radar Save Size %d, \n", size);
	
	WriteSaveDataBlock(CTheZones::SaveAllZones);
	printf("Save Size %d, \n", size);
	
	WriteSaveDataBlock(CGangs::SaveAllGangData);
	printf("Gangs Save Size %d, \n", size);
	
	WriteSaveDataBlock(CTheCarGenerators::SaveAllCarGenerators);
	printf("Car Gens Save Size %d, \n", size);
	
	WriteSaveDataBlock(CParticleObject::SaveParticle);
	printf("Particles Save Size %d, \n", size);
	
	WriteSaveDataBlock(cAudioScriptObject::SaveAllAudioScriptObjects);
	printf("Audio Script Save Size %d, \n", size);
	
	WriteSaveDataBlock(CWorld::Players[CWorld::PlayerInFocus].SavePlayerInfo);
	printf("Player Info Save Size %d, \n", size);
	
	WriteSaveDataBlock(CStats::SaveStats);
	printf("Stats Save Size %d, \n", size);
	
	WriteSaveDataBlock(CStreaming::MemoryCardSave);
	printf("Streaming Save Size %d, \n", size);
	
	WriteSaveDataBlock(CPedType::Save);
	printf("PedType Save Size %d, \n", size);
}

static void
SaveSettingsAndDate(uint8 *&buf)
{
	SaveTimeSteps(buf);
	SaveWeather(buf);
	SavePreferences(buf);
	WriteDataToBufferPointer(buf, CPad::GetPad(0)->Mode);
#ifdef PS2
	WriteDataToBufferPointer(buf, BlurOn);
#else
	WriteDataToBufferPointer(buf, CMBlur::BlurOn);
#endif
	SaveDate(buf);
	WriteDataToBufferPointer(buf, CWeather::WeatherTypeInList);
	WriteDataToBufferPointer(buf, TheCamera.CarZoomIndicator);
	WriteDataToBufferPointer(buf, TheCamera.PedZoomIndicator);
}

static void
WriteBlock(CMemoryCard *card, int32 file, uint8 *buf, uint32 &totalSize)
{
	card->DoClassSaveRoutine(file, work_buff, buf - work_buff);
	totalSize += buf - work_buff;
}

static void
StartNextBlock(uint8 *&buf, uint32 &reserved)
{
	buf = work_buff;
	reserved = 0;
}

bool
CMemoryCard::SaveGame(void)
{
	uint32 saveSize = 0;
	uint32 totalSize = 0;
	
	CurrentCard = CARD_ONE;
	
	CheckSum = 0;
	
	CGameLogic::PassTime(360);
	CPlayerPed *ped = FindPlayerPed();
	ped->m_fCurrentStamina = ped->m_fMaxStamina;
	CGame::TidyUpMemory(true, false);
	
	saveSize = SAVE_FILE_SIZE;
	if ( !IsRoomForSave(this) )
		return false;
	
	uint32 size;
	uint8 *buf = work_buff;
	uint32 reserved = 0;
	
	int32 file = CreateMemCardFileReadWrite(CurrentCard, ValidSaveName);
	
	if ( nError != NO_ERR_SUCCESS )
	{
		RememberSavedName();
		return false;
	}
	
	WriteDataToBufferPointer(buf, saveSize);
	SavePlace(buf);
	SaveClock(buf);
	WriteDataToBufferPointer(buf, CPad::GetPad(0)->Mode);
	WriteDataToBufferPointer(buf, CTimer::m_snTimeInMilliseconds);
	WriteDataToBufferPointer(buf, CTimer::ms_fTimeScale);
	WriteDataToBufferPointer(buf, CTimer::ms_fTimeStep);
	WriteDataToBufferPointer(buf, CTimer::ms_fTimeStepNonClipped);
	WriteDataToBufferPointer(buf, CTimer::m_FrameCounter);
	SaveSettingsAndDate(buf);
	
	if ( nError != NO_ERR_SUCCESS )
	{
		RememberSavedName();
		return false;
	}
	
	SaveScriptsAndPools(buf, reserved, size);
	
	WriteBlock(this, file, buf, totalSize);
	
	if ( nError != NO_ERR_SUCCESS )
		return false;
	
	StartNextBlock(buf, reserved);
	
	SaveObjectsAndPaths(buf, reserved, size);
	
	WriteBlock(this, file, buf, totalSize);
	
	if ( nError != NO_ERR_SUCCESS )
		return false;
	
	StartNextBlock(buf, reserved);
	
	SavePeopleAndPlaces(buf, reserved, size);
	
	WriteBlock(this, file, buf, totalSize);
	
	if ( nError != NO_ERR_SUCCESS )
		return false;
	
	StartNextBlock(buf, reserved);
	
	FillSaveFile(this, file, saveSize, totalSize);

	WritetoMemCard(file, &CheckSum, sizeof(CheckSum));
	
	CloseMemCardFile(file);
	
	#undef WriteSaveDataBlock
	
	if ( nError != NO_ERR_SUCCESS )
	{
		RememberSavedName();
		DoHackRoundSTUPIDSonyDateTimeStuff(CARD_ONE, ValidSaveName);
		return false;
	}
	
	DoHackRoundSTUPIDSonyDateTimeStuff(CARD_ONE, ValidSaveName);
	RememberSavedName();
	return true;
}

bool
CMemoryCard::DoHackRoundSTUPIDSonyDateTimeStuff(int32 port, char *filename)
{
#if defined(PS2)
	int cmd = sceMcFuncNoFileInfo;
	int result = sceMcResSucceed;
	
	sceCdCLOCK rtc;
	sceCdReadClock(&rtc);
	
	sceScfGetLocalTimefromRTC(&rtc);
	
	#define ROUNDHACK(a) ( ((a) & 15) + ( ( ( ((a) >> 4) << 2 ) + ((a) >> 4) ) << 1 ) )
	
	sceMcTblGetDir info;
	
	info._Create.Sec   = ROUNDHACK(rtc.second);
	info._Create.Min   = ROUNDHACK(rtc.minute);
	info._Create.Hour  = ROUNDHACK(rtc.hour);
	info._Create.Day   = ROUNDHACK(rtc.day);
	info._Create.Month = ROUNDHACK(rtc.month);
	info._Create.Year  = ROUNDHACK(rtc.year) + 2000;
	
	#undef ROUNDHACK
	
	while ( sceMcSetFileInfo(port, 0, filename, (char *)&info, sceMcFileInfoCreate) != sceMcResSucceed )
		;
	
	sceMcSync(0, &cmd, &result);
	
	return sceMcResSucceed >= result;
#else
	return true;
#endif
}

#endif
