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

int32
CMemoryCard::RestoreForStartLoad(void)
{
	uint8 buf[30];
	
	int32 file = OpenMemCardFileForReading(CurrentCard, LoadFileName);
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	ReadFromMemCard(file, buf, sizeof(buf) - 1);
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	uint8 *pBuf = buf + sizeof(uint32) + sizeof(uint32);
	ReadDataFromBufferPointer(pBuf, CGame::currLevel);
	ReadDataFromBufferPointer(pBuf, TheCamera.GetMatrix().GetPosition().x);
	ReadDataFromBufferPointer(pBuf, TheCamera.GetMatrix().GetPosition().y);
	ReadDataFromBufferPointer(pBuf, TheCamera.GetMatrix().GetPosition().z);
	
	if ( CGame::currLevel != LEVEL_INDUSTRIAL )
		CStreaming::RemoveBigBuildings(LEVEL_INDUSTRIAL);
	
	if ( CGame::currLevel != LEVEL_COMMERCIAL )
		CStreaming::RemoveBigBuildings(LEVEL_COMMERCIAL);
	
	if ( CGame::currLevel != LEVEL_SUBURBAN )
		CStreaming::RemoveBigBuildings(LEVEL_SUBURBAN);
	
	CStreaming::RemoveIslandsNotUsed(CGame::currLevel);
	CCollision::SortOutCollisionAfterLoad();
	CStreaming::RequestBigBuildings(CGame::currLevel);
	CStreaming::LoadAllRequestedModels(false);
	CStreaming::HaveAllBigBuildingsLoaded(CGame::currLevel);
	CGame::TidyUpMemory(true, false);
	
	CloseMemCardFile(file);
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	return RES_SUCCESS;
}

static void
LoadPlace(uint8 *&buf)
{
	ReadDataFromBufferPointer(buf, CGame::currLevel);
	ReadDataFromBufferPointer(buf, TheCamera.GetMatrix().GetPosition().x);
	ReadDataFromBufferPointer(buf, TheCamera.GetMatrix().GetPosition().y);
	ReadDataFromBufferPointer(buf, TheCamera.GetMatrix().GetPosition().z);
}

static void
LoadTimeSteps(uint8 *&buf)
{
	ReadDataFromBufferPointer(buf, CTimeStep::ms_fTimeStep);
	ReadDataFromBufferPointer(buf, CTimeStep::ms_fFramesPerUpdate);
	ReadDataFromBufferPointer(buf, CTimeStep::ms_fTimeScale);
}

static void
LoadWeather(uint8 *&buf)
{
	ReadDataFromBufferPointer(buf, CWeather::OldWeatherType);
	ReadDataFromBufferPointer(buf, CWeather::NewWeatherType);
	ReadDataFromBufferPointer(buf, CWeather::ForcedWeatherType);
	ReadDataFromBufferPointer(buf, CWeather::InterpolationValue);
}

static void
LoadPreferences(uint8 *&buf)
{
	ReadDataFromBufferPointer(buf, CMenuManager::m_PrefsMusicVolume);
	ReadDataFromBufferPointer(buf, CMenuManager::m_PrefsSfxVolume);
	ReadDataFromBufferPointer(buf, CMenuManager::m_PrefsControllerConfig);
	ReadDataFromBufferPointer(buf, CMenuManager::m_PrefsUseVibration);
	ReadDataFromBufferPointer(buf, CMenuManager::m_PrefsStereoMono);
	ReadDataFromBufferPointer(buf, CMenuManager::m_PrefsRadioStation);
	ReadDataFromBufferPointer(buf, CMenuManager::m_PrefsBrightness);
	ReadDataFromBufferPointer(buf, CMenuManager::m_PrefsShowTrails);
	ReadDataFromBufferPointer(buf, CMenuManager::m_PrefsShowSubtitles);
	ReadDataFromBufferPointer(buf, CMenuManager::m_PrefsLanguage);
	ReadDataFromBufferPointer(buf, CMenuManager::m_PrefsUseWideScreen);
}

static void
LoadDate(uint8 *&buf, CDate &date)
{
	ReadDataFromBufferPointer(buf, date.m_nSecond);
	ReadDataFromBufferPointer(buf, date.m_nMinute);
	ReadDataFromBufferPointer(buf, date.m_nHour);
	ReadDataFromBufferPointer(buf, date.m_nDay);
	ReadDataFromBufferPointer(buf, date.m_nMonth);
	ReadDataFromBufferPointer(buf, date.m_nYear);
}

static void
LoadClock(uint8 *&buf)
{
	ReadDataFromBufferPointer(buf, CClock::ms_nMillisecondsPerGameMinute);
	ReadDataFromBufferPointer(buf, CClock::ms_nLastClockTick);
	ReadDataFromBufferPointer(buf, CClock::ms_nGameClockHours);
	ReadDataFromBufferPointer(buf, CClock::ms_nGameClockMinutes);
}

static void
LoadScriptsAndPools(uint8 *&buf, uint32 &size)
{
	#define ReadDataFromBlock(load_func)\
		do {\
			ReadDataFromBufferPointer(buf, size);\
			load_func(buf, size);\
			size = align4bytes(size);\
			buf += size;\
		} while (0)
	
	

	printf("Loading Scripts \n");
	ReadDataFromBlock(CTheScripts::LoadAllScripts);
	
	printf("Loading PedPool \n");
	ReadDataFromBlock(CPools::LoadPedPool);
	
	printf("Loading Garages \n");
	ReadDataFromBlock(CGarages::Load);
	
	printf("Loading Vehicles \n");
	ReadDataFromBlock(CPools::LoadVehiclePool);
}

static void
LoadObjectsAndPaths(uint8 *&buf, uint32 &size)
{
	printf("Loading Objects \n");
	ReadDataFromBlock(CPools::LoadObjectPool);
	
	printf("Loading Paths \n");
	ReadDataFromBlock(ThePaths.Load);
	
	printf("Loading Cranes \n");
	ReadDataFromBlock(CCranes::Load);
}

static void
LoadPeopleAndPlaces(uint8 *&buf, uint32 &size)
{
	printf("Loading Pickups \n");
	ReadDataFromBlock(CPickups::Load);
	
	printf("Loading Phoneinfo \n");
	ReadDataFromBlock(gPhoneInfo.Load);
	
	printf("Loading Restart \n");
	ReadDataFromBlock(CRestart::LoadAllRestartPoints);
	
	printf("Loading Radar Blips \n");
	ReadDataFromBlock(CRadar::LoadAllRadarBlips);
	
	printf("Loading Zones \n");
	ReadDataFromBlock(CTheZones::LoadAllZones);
	
	printf("Loading Gang Data \n");
	ReadDataFromBlock(CGangs::LoadAllGangData);
	
	printf("Loading Car Generators \n");
	ReadDataFromBlock(CTheCarGenerators::LoadAllCarGenerators);
	
	printf("Loading Particles \n");
	ReadDataFromBlock(CParticleObject::LoadParticle);
	
	printf("Loading AudioScript Objects \n");
	ReadDataFromBlock(cAudioScriptObject::LoadAllAudioScriptObjects);
	
	printf("Loading Player Info \n");
	ReadDataFromBlock(CWorld::Players[CWorld::PlayerInFocus].LoadPlayerInfo);
	
	printf("Loading Stats \n");
	ReadDataFromBlock(CStats::LoadStats);
	
	printf("Loading Streaming Stuff \n");
	ReadDataFromBlock(CStreaming::MemoryCardLoad);
	
	printf("Loading PedType Stuff \n");
	ReadDataFromBlock(CPedType::Load);
}

static void
ReloadTextIfLanguageChanged(int32 oldLang)
{
	if ( oldLang != CMenuManager::m_PrefsLanguage )
	{
		TheText.Unload();
		TheText.Load();
	}
}

static void
CompareWithCompileDate(CDate &date)
{
	if ( date > CompileDateAndTime )
		;
	else
	if ( date < CompileDateAndTime )
		;
}

static void
LoadSettingsAndDate(uint8 *&buf, CDate &date)
{
	LoadTimeSteps(buf);
	LoadWeather(buf);
	LoadPreferences(buf);
	ReadDataFromBufferPointer(buf, CPad::GetPad(0)->Mode);
#ifdef PS2
	ReadDataFromBufferPointer(buf, BlurOn);
#else
	ReadDataFromBufferPointer(buf, CMBlur::BlurOn);
#endif
	LoadDate(buf, date);
	ReadDataFromBufferPointer(buf, CWeather::WeatherTypeInList);
	ReadDataFromBufferPointer(buf, TheCamera.CarZoomIndicator);
	ReadDataFromBufferPointer(buf, TheCamera.PedZoomIndicator);
}

int32
CMemoryCard::LoadSavedGame(void)
{
	CheckSum = 0;
	CDate date;
	
	int32 saveSize = 0;
	uint32 size = 0;
	
	int32 oldLang = CMenuManager::m_PrefsLanguage;
	
	CPad::ResetCheats();
	
	ChangeDirectory(CurrentCard, Cards[CurrentCard].dir);
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	int32 file = OpenMemCardFileForReading(CurrentCard, LoadFileName);
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	
	#define LoadSaveDataBlock()\
		do {\
			ReadFromMemCard(file, &size, sizeof(size)); \
			if ( nError != NO_ERR_SUCCESS ) return RES_FAILED; \
			size = align4bytes(size); \
			ReadFromMemCard(file, work_buff, size); \
			if ( nError != NO_ERR_SUCCESS ) return RES_FAILED; \
			buf = work_buff; \
		} while (0)
	
	uint8 *buf;
	
	LoadSaveDataBlock();
	
	ReadDataFromBufferPointer(buf, saveSize);
	LoadPlace(buf);
	LoadClock(buf);
	ReadDataFromBufferPointer(buf, CPad::GetPad(0)->Mode);
	ReadDataFromBufferPointer(buf, CTimer::m_snTimeInMilliseconds);
	ReadDataFromBufferPointer(buf, CTimer::ms_fTimeScale);
	ReadDataFromBufferPointer(buf, CTimer::ms_fTimeStep);
	ReadDataFromBufferPointer(buf, CTimer::ms_fTimeStepNonClipped);
	ReadDataFromBufferPointer(buf, CTimer::m_FrameCounter);
	LoadSettingsAndDate(buf, date);
	
	CompareWithCompileDate(date);
	
	LoadScriptsAndPools(buf, size);
	
	LoadSaveDataBlock();
	
	CProjectileInfo::RemoveAllProjectiles();
	CObject::DeleteAllTempObjects();
	
	LoadObjectsAndPaths(buf, size);
	
	LoadSaveDataBlock();
	
	LoadPeopleAndPlaces(buf, size);
	
	#undef LoadSaveDataBlock
	#undef ReadDataFromBlock
	
	FrontEndMenuManager.SetSoundLevelsForMusicMenu();
	FrontEndMenuManager.InitialiseMenuContentsAfterLoadingGame();
	
	CloseMemCardFile(file);
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	ReloadTextIfLanguageChanged(oldLang);
	
	JustLoadedDontFadeInYet = true;
	StillToFadeOut = true;
	
	CTheScripts::Process();
	
	printf("Game sucessfully loaded \n");
	
	return RES_SUCCESS;
}

#endif
