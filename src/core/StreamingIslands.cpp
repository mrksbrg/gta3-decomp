#include "common.h"

#include "General.h"
#include "Pad.h"
#include "Hud.h"
#include "Text.h"
#include "Clock.h"
#include "Renderer.h"
#include "ModelInfo.h"
#include "TxdStore.h"
#include "ModelIndices.h"
#include "Pools.h"
#include "Wanted.h"
#include "Directory.h"
#include "RwHelper.h"
#include "World.h"
#include "Entity.h"
#include "FileMgr.h"
#include "FileLoader.h"
#include "Zones.h"
#include "ZoneCull.h"
#include "Radar.h"
#include "Camera.h"
#include "Record.h"
#include "CarCtrl.h"
#include "Population.h"
#include "Gangs.h"
#include "CutsceneMgr.h"
#include "CdStream.h"
#include "Streaming.h"
#ifdef FIX_BUGS
#include "Replay.h"
#endif
#include "main.h"
#include "Frontend.h"
#include "Font.h"
#include "MemoryMgr.h"
#include "MemoryHeap.h"

extern CEntity *pIslandLODindustEntity;
extern CEntity *pIslandLODcomIndEntity;
extern CEntity *pIslandLODcomSubEntity;
extern CEntity *pIslandLODsubIndEntity;
extern CEntity *pIslandLODsubComEntity;
extern int32 islandLODindust;
extern int32 islandLODcomInd;
extern int32 islandLODcomSub;
extern int32 islandLODsubInd;
extern int32 islandLODsubCom;

#define BIGBUILDINGFLAGS STREAMFLAGS_DONT_REMOVE|STREAMFLAGS_PRIORITY

#ifdef NO_ISLAND_LOADING
static bool
IsBigBuildingNeeded(CBuilding *b, eLevelName level)
{
	return ((CMenuManager::m_PrefsIslandLoading != CMenuManager::ISLAND_LOADING_LOW) && (b != pIslandLODindustEntity) && (b != pIslandLODcomIndEntity) &&
	        (b != pIslandLODcomSubEntity) && (b != pIslandLODsubIndEntity) && (b != pIslandLODsubComEntity)
	       ) || (b->m_level == level);
}
#endif

static bool
IsBigBuilding(CBuilding *b)
{
	return b && b->bIsBIGBuilding;
}

static bool
IsBigBuildingWanted(CBuilding *b, eLevelName level)
{
	return IsBigBuilding(b)
#ifdef NO_ISLAND_LOADING
	       && IsBigBuildingNeeded(b, level)
#else
	       && b->m_level == level
#endif
	;
}

void
CStreaming::RequestBigBuildings(eLevelName level)
{
	int i, n;
	CBuilding *b;

	n = CPools::GetBuildingPool()->GetSize()-1;
	for(i = n; i >= 0; i--){
		b = CPools::GetBuildingPool()->GetSlot(i);
		if(IsBigBuildingWanted(b, level))
			RequestModel(b->GetModelIndex(), BIGBUILDINGFLAGS);
	}
	RequestIslands(level);
	ms_hasLoadedLODs = false;
}

void
CStreaming::RequestIslands(eLevelName level)
{
	ISLAND_LOADING_ISNT(HIGH)
	switch(level){
	case LEVEL_INDUSTRIAL:
		RequestModel(islandLODcomInd, BIGBUILDINGFLAGS);
		RequestModel(islandLODsubInd, BIGBUILDINGFLAGS);
		break;
	case LEVEL_COMMERCIAL:
		RequestModel(islandLODindust, BIGBUILDINGFLAGS);
		RequestModel(islandLODsubCom, BIGBUILDINGFLAGS);
		break;
	case LEVEL_SUBURBAN:
		RequestModel(islandLODindust, BIGBUILDINGFLAGS);
		RequestModel(islandLODcomSub, BIGBUILDINGFLAGS);
		break;
	default: break;
	}
}

static void
RemoveBuildingsOfFirstIslands(eLevelName level)
{
	if(level != LEVEL_INDUSTRIAL)
		CStreaming::RemoveBuildings(LEVEL_INDUSTRIAL);
	if(level != LEVEL_COMMERCIAL)
		CStreaming::RemoveBuildings(LEVEL_COMMERCIAL);
}

void
CStreaming::RemoveUnusedBuildings(eLevelName level)
{
	RemoveBuildingsOfFirstIslands(level);
	if(level != LEVEL_SUBURBAN)
		RemoveBuildings(LEVEL_SUBURBAN);
}

static void
RemoveEntityModel(CEntity *e, CBaseModelInfo *mi)
{
	e->DeleteRwObject();
	if (mi->GetNumRefs() == 0)
		CStreaming::RemoveModel(e->GetModelIndex());
}

static bool
IsEntityOfLevel(CEntity *e, eLevelName level)
{
	return e && e->m_level == level;
}

static void
RemoveEntityOfLevel(CEntity *e, eLevelName level)
{
	if(IsEntityOfLevel(e, level)){
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(e->GetModelIndex());
		if(!e->bImBeingRendered){
			RemoveEntityModel(e, mi);
		}
	}
}

static void
RemoveObjectsOfLevel(eLevelName level)
{
	int i, n;
	CEntity *e;
	CBaseModelInfo *mi;

	n = CPools::GetObjectPool()->GetSize()-1;
	for(i = n; i >= 0; i--){
		e = CPools::GetObjectPool()->GetSlot(i);
		if(IsEntityOfLevel(e, level)){
			mi = CModelInfo::GetModelInfo(e->GetModelIndex());
			if(!e->bImBeingRendered && ((CObject*)e)->ObjectCreatedBy == GAME_OBJECT){
				RemoveEntityModel(e, mi);
			}
		}
	}
}

void
CStreaming::RemoveBuildings(eLevelName level)
{
	int i, n;
	CEntity *e;

	n = CPools::GetBuildingPool()->GetSize()-1;
	for(i = n; i >= 0; i--){
		e = CPools::GetBuildingPool()->GetSlot(i);
		RemoveEntityOfLevel(e, level);
	}

	n = CPools::GetTreadablePool()->GetSize()-1;
	for(i = n; i >= 0; i--){
		e = CPools::GetTreadablePool()->GetSlot(i);
		RemoveEntityOfLevel(e, level);
	}

	RemoveObjectsOfLevel(level);

	n = CPools::GetDummyPool()->GetSize()-1;
	for(i = n; i >= 0; i--){
		e = CPools::GetDummyPool()->GetSlot(i);
		RemoveEntityOfLevel(e, level);
	}
}

void
CStreaming::RemoveUnusedBigBuildings(eLevelName level)
{
	ISLAND_LOADING_IS(LOW)
	{
		if (level != LEVEL_INDUSTRIAL)
			RemoveBigBuildings(LEVEL_INDUSTRIAL);
		if (level != LEVEL_COMMERCIAL)
			RemoveBigBuildings(LEVEL_COMMERCIAL);
		if (level != LEVEL_SUBURBAN)
			RemoveBigBuildings(LEVEL_SUBURBAN);
	}
	RemoveIslandsNotUsed(level);
}

void
DeleteIsland(CEntity *island)
{
	if(island == nil)
		return;
	if(island->bImBeingRendered)
		debug("Didn't delete island because it was being rendered\n");
	else{
		island->DeleteRwObject();
		CStreaming::RemoveModel(island->GetModelIndex());
	}
}

void
CStreaming::RemoveIslandsNotUsed(eLevelName level)
{
#ifdef NO_ISLAND_LOADING
	if (CMenuManager::m_PrefsIslandLoading == CMenuManager::ISLAND_LOADING_HIGH) {
		DeleteIsland(pIslandLODindustEntity);
		DeleteIsland(pIslandLODcomIndEntity);
		DeleteIsland(pIslandLODcomSubEntity);
		DeleteIsland(pIslandLODsubIndEntity);
		DeleteIsland(pIslandLODsubComEntity);
	} else
#endif
	switch(level){
	case LEVEL_INDUSTRIAL:
		DeleteIsland(pIslandLODindustEntity);
		DeleteIsland(pIslandLODcomSubEntity);
		DeleteIsland(pIslandLODsubComEntity);
		break;
	case LEVEL_COMMERCIAL:
		DeleteIsland(pIslandLODcomIndEntity);
		DeleteIsland(pIslandLODcomSubEntity);
		DeleteIsland(pIslandLODsubIndEntity);
		break;
	case LEVEL_SUBURBAN:
		DeleteIsland(pIslandLODsubIndEntity);
		DeleteIsland(pIslandLODsubComEntity);
		DeleteIsland(pIslandLODcomIndEntity);
		break;
	default:
		DeleteIsland(pIslandLODindustEntity);
		DeleteIsland(pIslandLODcomIndEntity);
		DeleteIsland(pIslandLODcomSubEntity);
		DeleteIsland(pIslandLODsubIndEntity);
		DeleteIsland(pIslandLODsubComEntity);
		break;
	}
}

static void
RemoveBigBuilding(CEntity *e)
{
	CBaseModelInfo *mi;
	mi = CModelInfo::GetModelInfo(e->GetModelIndex());
	if(!e->bImBeingRendered){
		e->DeleteRwObject();
		if (mi->GetNumRefs() == 0)
			CStreaming::RemoveModel(e->GetModelIndex());
	}
}

static bool
IsBigBuildingOfLevel(CEntity *e, eLevelName level)
{
	return e && e->bIsBIGBuilding && e->m_level == level;
}

void
CStreaming::RemoveBigBuildings(eLevelName level)
{
	int i, n;
	CEntity *e;

	n = CPools::GetBuildingPool()->GetSize()-1;
	for(i = n; i >= 0; i--){
		e = CPools::GetBuildingPool()->GetSlot(i);
		if(IsBigBuildingOfLevel(e, level)){
			RemoveBigBuilding(e);
		}
	}
}

static bool
IsBigBuildingMissing(CEntity *e, eLevelName level)
{
	return e && e->bIsBIGBuilding && e->m_level == level &&
		CStreaming::ms_aInfoForModel[e->GetModelIndex()].m_loadState != STREAMSTATE_LOADED;
}

static bool
AreIslandsLoaded(eLevelName level)
{
	if(level == LEVEL_INDUSTRIAL){
		return CStreaming::HasModelLoaded(islandLODcomInd) && CStreaming::HasModelLoaded(islandLODsubInd);
	}else if(level == LEVEL_COMMERCIAL){
		return CStreaming::HasModelLoaded(islandLODindust) && CStreaming::HasModelLoaded(islandLODsubCom);
	}else if(level == LEVEL_SUBURBAN){
		return CStreaming::HasModelLoaded(islandLODindust) && CStreaming::HasModelLoaded(islandLODcomSub);
	}
	return true;
}

void
CStreaming::HaveAllBigBuildingsLoaded(eLevelName level)
{
	int i, n;
	CEntity *e;

	if(ms_hasLoadedLODs)
		return;

	if(!AreIslandsLoaded(level))
		return;

	n = CPools::GetBuildingPool()->GetSize()-1;
	for(i = n; i >= 0; i--){
		e = CPools::GetBuildingPool()->GetSlot(i);
		if(IsBigBuildingMissing(e, level))
			return;
	}

	RemoveUnusedBigBuildings(level);
	ms_hasLoadedLODs = true;
}
