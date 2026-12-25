#include "common.h"

#include "World.h"
#include "ModelIndices.h"
#include "Streaming.h"
#include "Renderer.h"
#include "RendererShared.h"

extern int32 EntitiesRendered;
extern int32 EntitiesNotRendered;
extern int32 RenderedBigBuildings;
extern int32 RenderedBuildings;
extern int32 RenderedCars;
extern int32 RenderedPeds;
extern int32 RenderedObjects;
extern int32 RenderedDummies;

#ifndef MASTER
static void
CountRenderedBuilding(CEntity *ent)
{
	if(ent->bIsBIGBuilding)
		RenderedBigBuildings++;
	else
		RenderedBuildings++;
}

static void
CountRenderedEntity(CEntity *ent)
{
	switch(ent->GetType()){
	case ENTITY_TYPE_BUILDING:
		CountRenderedBuilding(ent);
		break;
	case ENTITY_TYPE_VEHICLE:
		RenderedCars++;
		break;
	case ENTITY_TYPE_PED:
		RenderedPeds++;
		break;
	case ENTITY_TYPE_OBJECT:
		RenderedObjects++;
		break;
	case ENTITY_TYPE_DUMMY:
		RenderedDummies++;
		break;
	}
}
#endif

static void
RequestModelUnlessPriority(CEntity *ent)
{
	if(!CRenderer::m_loadingPriority || CStreaming::ms_numModelsRequested < 10)
		CStreaming::RequestModel(ent->GetModelIndex(), 0);
}

static bool
IsNearCamera(float dx, float dy)
{
	return dx > -65.0f && dx < 65.0f &&
	       dy > -65.0f && dy < 65.0f;
}

static void
AddInvisibleEntityIfNear(CEntity *ent, const CVector &ms_vecCameraPosition, int32 &ms_nNoOfInVisibleEntities, CEntity **ms_aInVisibleEntityPtrs)
{
	float dx, dy;
	dx = ms_vecCameraPosition.x - ent->GetPosition().x;
	dy = ms_vecCameraPosition.y - ent->GetPosition().y;
	if(IsNearCamera(dx, dy) &&
	   ms_nNoOfInVisibleEntities < NUMINVISIBLEENTITIES - 1)
		ms_aInVisibleEntityPtrs[ms_nNoOfInVisibleEntities++] = ent;
}

static bool
IsStreamableRoad(CEntity *ent)
{
	return IsRoad(ent) && !CStreaming::ms_disableStreaming;
}

static void
RequestModelIfStreaming(CEntity *ent)
{
	if(!CStreaming::ms_disableStreaming)
		RequestModelUnlessPriority(ent);
}

static bool
MarkAsSeen(CEntity *ent)
{
	if(ent->m_scanCode == CWorld::GetCurrentScanCode())
		return false;
	ent->m_scanCode = CWorld::GetCurrentScanCode();
	return true;
}

static void
RequestRoadIfNeeded(CEntity *ent)
{
	if(CRenderer::SetupEntityVisibility(ent) == VIS_STREAMME)
		RequestModelUnlessPriority(ent);
}

static void
AddSeenEntityToLists(CEntity *ent, const CVector &ms_vecCameraPosition, int32 &ms_nNoOfInVisibleEntities, CEntity **ms_aInVisibleEntityPtrs)
{
	switch(CRenderer::SetupEntityVisibility(ent)){
	case VIS_VISIBLE:
		CRenderer::InsertEntityIntoList(ent);
		break;
	case VIS_INVISIBLE:
		if(!IsGlass(ent->GetModelIndex()))
			break;
		// fall through
	case VIS_OFFSCREEN:
		AddInvisibleEntityIfNear(ent, ms_vecCameraPosition, ms_nNoOfInVisibleEntities, ms_aInVisibleEntityPtrs);
		break;
	case VIS_STREAMME:
		RequestModelIfStreaming(ent);
		break;
	}
}

void
CRenderer::ScanSectorEntity(CEntity *ent)
{
	if(!MarkAsSeen(ent))
		return;	// already seen

	if(IsEntityCullZoneVisible(ent)){
		AddSeenEntityToLists(ent, ms_vecCameraPosition, ms_nNoOfInVisibleEntities, ms_aInVisibleEntityPtrs);
#ifndef MASTER
		EntitiesRendered++;
		CountRenderedEntity(ent);
#endif
	}else if(IsStreamableRoad(ent)){
		RequestRoadIfNeeded(ent);
	}else{
#ifndef MASTER
		EntitiesNotRendered++;
#endif
	}
}

void
CRenderer::ScanSectorList(CPtrList *lists)
{
	CPtrNode *node;
	CPtrList *list;
	CEntity *ent;
	int i;

	for(i = 0; i < NUMSECTORENTITYLISTS; i++){
		list = &lists[i];
		for(node = list->first; node; node = node->next){
			ent = (CEntity*)node->item;
			ScanSectorEntity(ent);
		}
	}
}

static void
RequestModelWithPriority(CEntity *ent)
{
	if(!CStreaming::ms_disableStreaming){
		CStreaming::RequestModel(ent->GetModelIndex(), 0);
		if(CStreaming::ms_aInfoForModel[ent->GetModelIndex()].m_loadState != STREAMSTATE_LOADED)
			CRenderer::m_loadingPriority = true;
	}
}

static void
AddEntityToRenderLists(CEntity *ent, const CVector &ms_vecCameraPosition, int32 &ms_nNoOfInVisibleEntities, CEntity **ms_aInVisibleEntityPtrs)
{
	switch(CRenderer::SetupEntityVisibility(ent)){
	case VIS_VISIBLE:
		CRenderer::InsertEntityIntoList(ent);
		break;
	case VIS_INVISIBLE:
		if(!IsGlass(ent->GetModelIndex()))
			break;
		// fall through
	case VIS_OFFSCREEN:
		AddInvisibleEntityIfNear(ent, ms_vecCameraPosition, ms_nNoOfInVisibleEntities, ms_aInVisibleEntityPtrs);
		break;
	case VIS_STREAMME:
		RequestModelWithPriority(ent);
		break;
	}
}

static void
RequestRoadWithoutFlags(CEntity *ent)
{
	if(CRenderer::SetupEntityVisibility(ent) == VIS_STREAMME)
		CStreaming::RequestModel(ent->GetModelIndex(), 0);
}

void
CRenderer::ScanSectorList_Priority(CPtrList *lists)
{
	CPtrNode *node;
	CPtrList *list;
	CEntity *ent;
	int i;

	for(i = 0; i < NUMSECTORENTITYLISTS; i++){
		list = &lists[i];
		for(node = list->first; node; node = node->next){
			ent = (CEntity*)node->item;
			if(!MarkAsSeen(ent))
				continue;	// already seen

			if(IsEntityCullZoneVisible(ent)){
				AddEntityToRenderLists(ent, ms_vecCameraPosition, ms_nNoOfInVisibleEntities, ms_aInVisibleEntityPtrs);
#ifndef MASTER
				// actually missing in game
				EntitiesRendered++;
				CountRenderedEntity(ent);
#endif
			}else if(IsStreamableRoad(ent)){
				RequestRoadWithoutFlags(ent);
			}else{
#ifndef MASTER
				// actually missing in game
				EntitiesNotRendered++;
#endif
			}
		}
	}
}

static bool
IsWithinSubwayRange(float dx, float dy)
{
	return dx > -65.0f && dx < 65.0f &&
		dy > -65.0f && dy < 65.0f;
}

static void
AddSubwayEntityToRenderLists(CEntity *ent, const CVector &ms_vecCameraPosition, int32 &ms_nNoOfInVisibleEntities, CEntity **ms_aInVisibleEntityPtrs)
{
	float dx;
	float dy;
	switch(CRenderer::SetupEntityVisibility(ent)){
	case VIS_VISIBLE:
		CRenderer::InsertEntityIntoList(ent);
		break;
	case VIS_OFFSCREEN:
		dx = ms_vecCameraPosition.x - ent->GetPosition().x;
		dy = ms_vecCameraPosition.y - ent->GetPosition().y;
		if(IsWithinSubwayRange(dx, dy) &&
		   ms_nNoOfInVisibleEntities < NUMINVISIBLEENTITIES - 1)
			ms_aInVisibleEntityPtrs[ms_nNoOfInVisibleEntities++] = ent;
		break;
	}
}

void
CRenderer::ScanSectorList_Subway(CPtrList *lists)
{
	CPtrNode *node;
	CPtrList *list;
	CEntity *ent;
	int i;

	for(i = 0; i < NUMSECTORENTITYLISTS; i++){
		list = &lists[i];
		for(node = list->first; node; node = node->next){
			ent = (CEntity*)node->item;
			if(!MarkAsSeen(ent))
				continue;	// already seen
			AddSubwayEntityToRenderLists(ent, ms_vecCameraPosition, ms_nNoOfInVisibleEntities, ms_aInVisibleEntityPtrs);
		}
	}
}

// Put big buildings in front
// This seems pointless because the sector lists shouldn't have big buildings in the first place
void
CRenderer::SortBIGBuildings(void)
{
	int x, y;
	for(y = 0; y < NUMSECTORS_Y; y++)
		for(x = 0; x < NUMSECTORS_X; x++){
			SortBIGBuildingsForSectorList(&CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS]);
			SortBIGBuildingsForSectorList(&CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
		}
}

static void
MoveToFront(CPtrList *list, CPtrNode *node)
{
	list->RemoveNode(node);
	list->InsertNode(node);
}

void
CRenderer::SortBIGBuildingsForSectorList(CPtrList *list)
{
	CPtrNode *node;
	CEntity *ent;

	for(node = list->first; node; node = node->next){
		ent = (CEntity*)node->item;
		if(ent->bIsBIGBuilding){
			MoveToFront(list, node);
		}
	}
}
