#include "common.h"
#include "VuVector.h"
#include "main.h"
#include "Lists.h"
#include "Game.h"
#include "Zones.h"
#include "General.h"
#include "ZoneCull.h"
#include "World.h"
#include "Entity.h"
#include "Train.h"
#include "Streaming.h"
#include "Pad.h"
#include "DMAudio.h"
#include "Population.h"
#include "FileLoader.h"
#include "Replay.h"
#include "CutsceneMgr.h"
#include "RenderBuffer.h"
#include "SurfaceTable.h"
#include "Lines.h"
#include "Collision.h"
#include "Frontend.h"

#if GTA_VERSION <= GTA3_PS2_160
char *CCollision::ms_pColFiles[NUM_LEVELS] = {
	"models\\coll\\generic.col",
	"models\\coll\\indust.col",
	"models\\coll\\commer.col",
	"models\\coll\\suburb.col"
};
#endif
eLevelName CCollision::ms_collisionInMemory;
CLinkList<CColModel*> CCollision::ms_colModelCache;

void
CCollision::Init(void)
{
	ms_colModelCache.Init(NUMCOLCACHELINKS);
	ms_collisionInMemory = LEVEL_GENERIC;
}

void
CCollision::Shutdown(void)
{
	ms_colModelCache.Shutdown();
}

static bool
HasLeftSuburbs(const CVector &playerCoors)
{
	return CGame::currLevel == LEVEL_SUBURBAN &&
		playerCoors.x > -450.0f && playerCoors.y < -1400.0f;
}

static bool
IsOtherLevel(eLevelName level)
{
	return level != LEVEL_GENERIC && level != CGame::currLevel;
}

static void
LoadCollisionOfLevel(eLevelName level, bool forceLevelChange)
{
	if(IsOtherLevel(level))
		CGame::currLevel = level;
	if(CCollision::ms_collisionInMemory != CGame::currLevel)
		CCollision::LoadCollisionWhenINeedIt(forceLevelChange);
	CStreaming::HaveAllBigBuildingsLoaded(CGame::currLevel);
}

static bool
IsTooEarlyToLoad()
{
	return CTimer::GetTimeInMilliseconds() < 2000 || CCutsceneMgr::IsCutsceneProcessing();
}

static void
ChooseLevelFromPosition(const CVector &playerCoors, eLevelName &level, bool &forceLevelChange)
{
	if(CGame::currLevel == LEVEL_INDUSTRIAL &&
	   playerCoors.x < 400.0f){
		level = LEVEL_COMMERCIAL;
		forceLevelChange = true;
	}else if(HasLeftSuburbs(playerCoors)){
		level = LEVEL_COMMERCIAL;
		forceLevelChange = true;
	}else{
		if(playerCoors.x > 800.0f){
			level = LEVEL_INDUSTRIAL;
			forceLevelChange = true;
		}else if(playerCoors.x < -800.0f){
			level = LEVEL_SUBURBAN;
			forceLevelChange = true;
		}
	}
}

void
CCollision::Update(void)
{
	CVector playerCoors;
	playerCoors = FindPlayerCoors();
	eLevelName level = CTheZones::m_CurrLevel;
	bool forceLevelChange = false;

	if(IsTooEarlyToLoad())
		return;

	// hardcode a level if there are no zones
	if(level == LEVEL_GENERIC){
		ChooseLevelFromPosition(playerCoors, level, forceLevelChange);
	}
	LoadCollisionOfLevel(level, forceLevelChange);
}

eLevelName
GetCollisionInSectorList(CPtrList &list)
{
	CPtrNode *node;
	CEntity *e;
	int level;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;
		level = CModelInfo::GetColModel(e->GetModelIndex())->level;
		if(level != LEVEL_GENERIC)
			return (eLevelName)level;
	}
	return LEVEL_GENERIC;
}

// Get a level this sector is in based on collision models
eLevelName
GetCollisionInSector(CSector &sect)
{
	int level;

	level = GetCollisionInSectorList(sect.m_lists[ENTITYLIST_BUILDINGS]);
	if(level == LEVEL_GENERIC)
		level = GetCollisionInSectorList(sect.m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
	if(level == LEVEL_GENERIC)
		level = GetCollisionInSectorList(sect.m_lists[ENTITYLIST_OBJECTS]);
	if(level == LEVEL_GENERIC)
		level = GetCollisionInSectorList(sect.m_lists[ENTITYLIST_OBJECTS_OVERLAP]);
	if(level == LEVEL_GENERIC)
		level = GetCollisionInSectorList(sect.m_lists[ENTITYLIST_DUMMIES]);
	if(level == LEVEL_GENERIC)
		level = GetCollisionInSectorList(sect.m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
	return (eLevelName)level;
}

static bool
IsInBoat(CVehicle *veh)
{
	return veh && veh->IsBoat();
}

static bool
IsBoatBetweenLevels(bool multipleLevels, CVehicle *veh)
{
	return multipleLevels && IsInBoat(veh);
}

static void
FindLevelOfSectors(eLevelName &level, bool multipleLevels, CVehicle *veh)
{
	CEntryInfoNode *ei;

	if(IsBoatBetweenLevels(multipleLevels, veh))
		for(ei = veh->m_entryInfoList.first; ei; ei = ei->next){
			level = GetCollisionInSector(*ei->sector);
			if(level != LEVEL_GENERIC)
				break;
		}
}

static bool
IsInTrain(CVehicle *veh)
{
	return veh && veh->IsTrain();
}

static void
AddLevelOfSector(eLevelName l, eLevelName &level, bool &multipleLevels)
{
	if(level == LEVEL_GENERIC)
		level = l;
	if(level != l)
		multipleLevels = true;
}

static void
ShowCollisionScreen()
{
	DMAudio.SetEffectsFadeVol(0);
	CPad::StopPadsShaking();
	CCollision::LoadCollisionScreen(CGame::currLevel);
	DMAudio.Service();
}

static void
RemoveOtherIslands()
{
	ISLAND_LOADING_ISNT(HIGH)
	{
		CStreaming::RemoveIslandsNotUsed(LEVEL_INDUSTRIAL);
		CStreaming::RemoveIslandsNotUsed(LEVEL_COMMERCIAL);
		CStreaming::RemoveIslandsNotUsed(LEVEL_SUBURBAN);
	}
	ISLAND_LOADING_IS(LOW)
	{
		CStreaming::RemoveBigBuildings(LEVEL_INDUSTRIAL);
		CStreaming::RemoveBigBuildings(LEVEL_COMMERCIAL);
		CStreaming::RemoveBigBuildings(LEVEL_SUBURBAN);
		CModelInfo::RemoveColModelsFromOtherLevels(CGame::currLevel);
		CStreaming::RemoveUnusedModelsInLoadedList();
		CGame::TidyUpMemory(true, true);
		CFileLoader::LoadCollisionFromDatFile(CGame::currLevel);
	}
}

static void
RequestIsland()
{
	if (CGame::currLevel != LEVEL_GENERIC)
		LoadSplash(GetLevelSplashScreen(CGame::currLevel));
	CStreaming::RemoveUnusedBigBuildings(CGame::currLevel);
	CStreaming::RemoveUnusedBuildings(CGame::currLevel);
	CStreaming::RequestBigBuildings(CGame::currLevel);
}

static void
FindLevelsAround(int sx, int sy, eLevelName &level, bool &multipleLevels)
{
	eLevelName l;
	int xmin, xmax, ymin, ymax;
	int x, y;

	xmin = Max(sx - 1, 0);
	xmax = Min(sx + 1, NUMSECTORS_X-1);
	ymin = Max(sy - 1, 0);
	ymax = Min(sy + 1, NUMSECTORS_Y-1);

	for(x = xmin; x <= xmax; x++)
		for(y = ymin; y <= ymax; y++){
			l = GetCollisionInSector(*CWorld::GetSector(x, y));
			if(l != LEVEL_GENERIC){
				AddLevelOfSector(l, level, multipleLevels);
			}
		}
}

static void
LoadIslandCollision(void)
{
#ifdef FIX_BUGS
	CTimer::Suspend();
#else
	CTimer::Stop();
#endif
	ISLAND_LOADING_IS(LOW)
	{
		ShowCollisionScreen();
	}

	CPopulation::DealWithZoneChange(CCollision::ms_collisionInMemory, CGame::currLevel, false);

	RemoveOtherIslands();

	CCollision::ms_collisionInMemory = CGame::currLevel;
	CReplay::EmptyReplayBuffer();
	ISLAND_LOADING_IS(LOW)
	{
		RequestIsland();
	}
#ifdef NO_ISLAND_LOADING
	else if (CMenuManager::m_PrefsIslandLoading == CMenuManager::ISLAND_LOADING_MEDIUM)
		CStreaming::RequestIslands(CGame::currLevel);
#endif
	CStreaming::LoadAllRequestedModels(true);

	ISLAND_LOADING_IS(LOW)
	{
		CStreaming::HaveAllBigBuildingsLoaded(CGame::currLevel);

		CGame::TidyUpMemory(true, true);
	}
#ifdef FIX_BUGS
	CTimer::Resume();
#else
	CTimer::Update();
#endif
	ISLAND_LOADING_IS(LOW)
		DMAudio.SetEffectsFadeVol(127);
}

static bool
MustWaitToLoad(CVehicle *veh, const CVector &playerCoors)
{
	if(IsInTrain(veh)){
		if(((CTrain*)veh)->m_nDoorState != TRAIN_DOOR_OPEN)
			return true;
	}else if(playerCoors.z < -4.0f && !CCullZones::DoINeedToLoadCollision())
		return true;
	return false;
}

void
CCollision::LoadCollisionWhenINeedIt(bool forceChange)
{
	eLevelName level;
	bool multipleLevels;
	CVector playerCoors;
	CVehicle *veh;
	int sx, sy;

	level = LEVEL_GENERIC;

	playerCoors = FindPlayerCoors();
	sx = CWorld::GetSectorIndexX(playerCoors.x);
	sy = CWorld::GetSectorIndexY(playerCoors.y);
	multipleLevels = false;

	veh = FindPlayerVehicle();
	if(MustWaitToLoad(veh, playerCoors))
		return;

	// Figure out whose level's collisions we're most likely to be interested in
	if(!forceChange){
		if(IsInBoat(veh)){
			// on water we expect to be between levels
			multipleLevels = true;
		}else{
			FindLevelsAround(sx, sy, level, multipleLevels);
		}

		FindLevelOfSectors(level, multipleLevels, veh);
	}

	if (level == CGame::currLevel || forceChange) {
		LoadIslandCollision();
	}
}

#ifdef NO_ISLAND_LOADING
bool CCollision::bAlreadyLoaded = false;
#endif
void
CCollision::SortOutCollisionAfterLoad(void)
{
	if(ms_collisionInMemory == CGame::currLevel)
		return;
	ISLAND_LOADING_IS(LOW)
		CModelInfo::RemoveColModelsFromOtherLevels(CGame::currLevel);

	if (CGame::currLevel != LEVEL_GENERIC) {
#ifdef NO_ISLAND_LOADING
		if (CMenuManager::m_PrefsIslandLoading != CMenuManager::ISLAND_LOADING_LOW) {
			if (bAlreadyLoaded) {
				ms_collisionInMemory = CGame::currLevel;
				return;
			}
			bAlreadyLoaded = true;
			CFileLoader::LoadCollisionFromDatFile(LEVEL_INDUSTRIAL);
			CFileLoader::LoadCollisionFromDatFile(LEVEL_COMMERCIAL);
			CFileLoader::LoadCollisionFromDatFile(LEVEL_SUBURBAN);
		} else
#endif
		CFileLoader::LoadCollisionFromDatFile(CGame::currLevel);
		if(!CGame::playingIntro)
			LoadSplash(GetLevelSplashScreen(CGame::currLevel));
	}
	ms_collisionInMemory = CGame::currLevel;
	CGame::TidyUpMemory(true, false);
}

void
CCollision::LoadCollisionScreen(eLevelName level)
{
	static Const char *levelNames[4] = {
		"",
		"IND_ZON",
		"COM_ZON",
		"SUB_ZON"
	};

	// Why twice?
	LoadingIslandScreen(levelNames[level]);
	LoadingIslandScreen(levelNames[level]);
}
