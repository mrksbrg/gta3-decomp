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

#define STREAM_DIST 80.0f

static int
FindMaxSectorX(float xmax)
{
	int ixmax = CWorld::GetSectorIndexX(xmax);
	if(ixmax >= NUMSECTORS_X) ixmax = NUMSECTORS_X-1;
	return ixmax;
}

static int
FindMaxSectorY(float ymax)
{
	int iymax = CWorld::GetSectorIndexY(ymax);
	if(iymax >= NUMSECTORS_Y) iymax = NUMSECTORS_Y-1;
	return iymax;
}

static bool
AreEnoughModelsRequested(void)
{
	return CRenderer::m_loadingPriority && CStreaming::ms_numModelsRequested > 5;
}

static void
RequestEntitiesOfSector(CSector *sect)
{
	CStreaming::ProcessEntitiesInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS]);
	CStreaming::ProcessEntitiesInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
	CStreaming::ProcessEntitiesInSectorList(sect->m_lists[ENTITYLIST_OBJECTS]);
	CStreaming::ProcessEntitiesInSectorList(sect->m_lists[ENTITYLIST_DUMMIES]);
}

void
CStreaming::AddModelsToRequestList(const CVector &pos)
{
	float xmin, xmax, ymin, ymax;
	int ixmin, ixmax, iymin, iymax;
	int ix, iy;
	int dx, dy, d;
	CSector *sect;

	xmin = pos.x - STREAM_DIST;
	ymin = pos.y - STREAM_DIST;
	xmax = pos.x + STREAM_DIST;
	ymax = pos.y + STREAM_DIST;

	ixmin = CWorld::GetSectorIndexX(xmin);
	if(ixmin < 0) ixmin = 0;
	ixmax = FindMaxSectorX(xmax);
	iymin = CWorld::GetSectorIndexY(ymin);
	if(iymin < 0) iymin = 0;
	iymax = FindMaxSectorY(ymax);

	CWorld::AdvanceCurrentScanCode();

	for(iy = iymin; iy <= iymax; iy++){
		dy = iy - CWorld::GetSectorIndexY(pos.y);
		for(ix = ixmin; ix <= ixmax; ix++){

			if(AreEnoughModelsRequested())
				return;

			dx = ix - CWorld::GetSectorIndexX(pos.x);
			d = dx*dx + dy*dy;
			sect = CWorld::GetSector(ix, iy);
			if(d <= 1){
				RequestEntitiesOfSector(sect);
			}else if(d <= 4*4){
				ProcessEntitiesInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS], pos.x, pos.y, xmin, ymin, xmax, ymax);
				ProcessEntitiesInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], pos.x, pos.y, xmin, ymin, xmax, ymax);
				ProcessEntitiesInSectorList(sect->m_lists[ENTITYLIST_OBJECTS], pos.x, pos.y, xmin, ymin, xmax, ymax);
				ProcessEntitiesInSectorList(sect->m_lists[ENTITYLIST_DUMMIES], pos.x, pos.y, xmin, ymin, xmax, ymax);
			}
		}
	}
}

static bool
IsNotTemporaryObject(CEntity *e)
{
	return !e->IsObject() || ((CObject*)e)->ObjectCreatedBy != TEMP_OBJECT;
}

static bool
IsShownAtThisTime(CTimeModelInfo *mi)
{
	return mi->GetModelType() != MITYPE_TIME || CClock::GetIsTimeInRange(mi->GetTimeOn(), mi->GetTimeOff());
}

static bool
IsStreamable(CEntity *e)
{
	return !e->bStreamingDontDelete && !e->bIsSubway &&
		(IsNotTemporaryObject(e));
}

static void
RequestIfNotHidden(CEntity *e)
{
	if(CRenderer::IsEntityCullZoneVisible(e))
		CStreaming::RequestModel(e->GetModelIndex(), 0);
}

// What is streamed: the point from which the distance counts, and the bounds
struct StreamedArea
{
	float x;
	float y;
	float xmin;
	float ymin;
	float xmax;
	float ymax;
};

static bool
IsInStreamedArea(const StreamedArea &area, const CVector2D &pos)
{
	return area.xmin < pos.x && pos.x < area.xmax &&
	       area.ymin < pos.y && pos.y < area.ymax;
}

static void
RequestIfNear(CEntity *e, CTimeModelInfo *mi, const StreamedArea &area)
{
	float lodDistSq;
	CVector2D pos;

	lodDistSq = sq(mi->GetLargestLodDistance());
	lodDistSq = Min(lodDistSq, sq(STREAM_DIST));
	pos = CVector2D(e->GetPosition());
	if(IsInStreamedArea(area, pos) &&
	   (CVector2D(area.x, area.y) - pos).MagnitudeSqr() < lodDistSq)
		RequestIfNotHidden(e);
}

void
CStreaming::ProcessEntitiesInSectorList(CPtrList &list, float x, float y, float xmin, float ymin, float xmax, float ymax)
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;

		if(e->m_scanCode == CWorld::GetCurrentScanCode())
			continue;

		e->m_scanCode = CWorld::GetCurrentScanCode();
		if(!IsStreamable(e))
			continue;
		CTimeModelInfo *mi = (CTimeModelInfo*)CModelInfo::GetModelInfo(e->GetModelIndex());
		if (!IsShownAtThisTime(mi))
			continue;
		RequestIfNear(e, mi, { x, y, xmin, ymin, xmax, ymax });
	}
}

static void
RequestVisibleEntity(CEntity *e)
{
	CTimeModelInfo *mi = (CTimeModelInfo*)CModelInfo::GetModelInfo(e->GetModelIndex());
	if (mi->GetModelType() != MITYPE_TIME || CClock::GetIsTimeInRange(mi->GetTimeOn(), mi->GetTimeOff()))
		if(CRenderer::IsEntityCullZoneVisible(e))
			CStreaming::RequestModel(e->GetModelIndex(), 0);
}

void
CStreaming::ProcessEntitiesInSectorList(CPtrList &list)
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;

		if(e->m_scanCode == CWorld::GetCurrentScanCode())
			continue;

		e->m_scanCode = CWorld::GetCurrentScanCode();
		if(!e->bStreamingDontDelete && !e->bIsSubway &&
		   (IsNotTemporaryObject(e))){
			RequestVisibleEntity(e);
		}
	}
}
