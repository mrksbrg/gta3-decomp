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

static void
DeleteFarAwayRwObjectsInSector(int x, int y)
{
	CSector *sect;

	sect = CWorld::GetSector(x, y);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS]);
	CStreaming::DeleteRwObjectsInOverlapSectorList(sect->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], CStreaming::ms_oldSectorX, CStreaming::ms_oldSectorY);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES]);
}

static void
DeleteFarAwayRwObjectsInColumn(int x, int r)
{
	int y, i;

	for(i = -r; i <= r; i++){
		y = CStreaming::ms_oldSectorY + i;
		if(y < 0)
			continue;
		if(y >= NUMSECTORS_Y)
			break;

		DeleteFarAwayRwObjectsInSector(x, y);
	}
}

static void
DeleteFarAwayRwObjectsInRow(int y, int r)
{
	int x, i;

	for(i = -r; i <= r; i++){
		x = CStreaming::ms_oldSectorX + i;
		if(x < 0)
			continue;
		if(x >= NUMSECTORS_X)
			break;

		DeleteFarAwayRwObjectsInSector(x, y);
	}
}

static void
DeleteRwObjectsLeftInTheEast()
{
	int r, x;

	for(r = 2; r <= 10; r++){
		x = CStreaming::ms_oldSectorX + r;
		if(x < 0)
			continue;
		if(x >= NUMSECTORS_X)
			break;

		DeleteFarAwayRwObjectsInColumn(x, r);
	}
}

static void
DeleteRwObjectsLeftInTheNorth()
{
	int r, y;

	for(r = 2; r <= 10; r++){
		y = CStreaming::ms_oldSectorY + r;
		if(y < 0)
			continue;
		if(y >= NUMSECTORS_Y)
			break;

		DeleteFarAwayRwObjectsInRow(y, r);
	}
}

static void
DeleteRwObjectsLeftInTheWest()
{
	int r, x;

	for(r = 2; r <= 10; r++){
		x = CStreaming::ms_oldSectorX - r;
		if(x < 0)
			break;
		if(x >= NUMSECTORS_X)
			continue;

		DeleteFarAwayRwObjectsInColumn(x, r);
	}
}

static void
DeleteRwObjectsLeftInTheSouth()
{
	int r, y;

	for(r = 2; r <= 10; r++){
		y = CStreaming::ms_oldSectorY - r;
		if(y < 0)
			break;
		if(y >= NUMSECTORS_Y)
			continue;

		DeleteFarAwayRwObjectsInRow(y, r);
	}
}

static void
MoveOldSectorEastOrWest(int posx)
{
	while(posx != CStreaming::ms_oldSectorX){
		if(posx < CStreaming::ms_oldSectorX){
			DeleteRwObjectsLeftInTheEast();
			CStreaming::ms_oldSectorX--;
		}else{
			DeleteRwObjectsLeftInTheWest();
			CStreaming::ms_oldSectorX++;
		}
	}
}

static void
MoveOldSectorNorthOrSouth(int posy)
{
	while(posy != CStreaming::ms_oldSectorY){
		if(posy < CStreaming::ms_oldSectorY){
			DeleteRwObjectsLeftInTheNorth();
			CStreaming::ms_oldSectorY--;
		}else{
			DeleteRwObjectsLeftInTheSouth();
			CStreaming::ms_oldSectorY++;
		}
	}
}

void
CStreaming::DeleteFarAwayRwObjects(const CVector &pos)
{
	int posx, posy;

	posx = CWorld::GetSectorIndexX(pos.x);
	posy = CWorld::GetSectorIndexY(pos.y);

	// Move oldSectorX/Y to new sector and delete RW objects in its "wake" for every step:
	// O is the old sector, <- is the direction in which we move it,
	// X are the sectors we delete RW objects from (except we go up to 10)
	//            X
	//          X X
	//        X X X
	//        X X X
	// <- O   X X X
	//        X X X
	//        X X X
	//          X X
	//            X

	MoveOldSectorEastOrWest(posx);

	MoveOldSectorNorthOrSouth(posy);
}

static void
DeleteAllRwObjectsInSector(int x, int y)
{
	CSector *sect = CWorld::GetSector(x, y);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS_OVERLAP]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
}

void
CStreaming::DeleteAllRwObjects(void)
{
	int x, y;

	for(x = 0; x < NUMSECTORS_X; x++)
		for(y = 0; y < NUMSECTORS_Y; y++){
			DeleteAllRwObjectsInSector(x, y);
		}
}

void
CStreaming::DeleteRwObjectsAfterDeath(const CVector &pos)
{
	int ix, iy;
	int x, y;
	CSector *sect;

	ix = CWorld::GetSectorIndexX(pos.x);
	iy = CWorld::GetSectorIndexY(pos.y);

	for(x = 0; x < NUMSECTORS_X; x++)
		for(y = 0; y < NUMSECTORS_Y; y++)
			if(Abs(ix - x) > 3.0f &&
			   Abs(iy - y) > 3.0f){
				sect = CWorld::GetSector(x, y);
				DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS]);
				DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
				DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS]);
				DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS_OVERLAP]);
				DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES]);
				DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
			}
}

static bool
DeleteRwObjectsBehindCameraInSector(CSector *sect, size_t mem)
{
	return CStreaming::DeleteRwObjectsBehindCameraInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS], mem) ||
	       CStreaming::DeleteRwObjectsBehindCameraInSectorList(sect->m_lists[ENTITYLIST_DUMMIES], mem) ||
	       CStreaming::DeleteRwObjectsBehindCameraInSectorList(sect->m_lists[ENTITYLIST_OBJECTS], mem);
}

static bool
DeleteRwObjectsNotInFrustumInSector(CSector *sect, size_t mem)
{
	return CStreaming::DeleteRwObjectsNotInFrustumInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS], mem) ||
	       CStreaming::DeleteRwObjectsNotInFrustumInSectorList(sect->m_lists[ENTITYLIST_DUMMIES], mem) ||
	       CStreaming::DeleteRwObjectsNotInFrustumInSectorList(sect->m_lists[ENTITYLIST_OBJECTS], mem);
}

// The sectors from xmin to xmax and from ymin to ymax; inc is the step in the direction of the view
struct SectorBlock
{
	int xmin, xmax, ymin, ymax;
	int inc;
};

static bool
DeleteBehindCameraRowByRow(const SectorBlock &block, size_t mem)
{
	int x, y;
	CSector *sect;

	for(y = block.ymin; y <= block.ymax; y++){
		for(x = block.xmin; x != block.xmax; x += block.inc){
			sect = CWorld::GetSector(x, y);
			if(DeleteRwObjectsBehindCameraInSector(sect, mem))
				return true;
		}
	}
	return false;
}

static bool
DeleteNotInFrustumRowByRow(const SectorBlock &block, size_t mem)
{
	int x, y;
	CSector *sect;

	for(y = block.ymin; y <= block.ymax; y++){
		for(x = block.xmin; x != block.xmax; x += block.inc){
			sect = CWorld::GetSector(x, y);
			if(DeleteRwObjectsNotInFrustumInSector(sect, mem))
				return true;
		}
	}
	return false;
}

static void
DeleteFromFarthestColumn(const SectorBlock &block, size_t mem)
{
	int x, y;
	CSector *sect;

	for(y = block.ymin; y <= block.ymax; y++){
		for(x = block.xmax; x != block.xmin; x -= block.inc){
			sect = CWorld::GetSector(x, y);
			if(DeleteRwObjectsBehindCameraInSector(sect, mem))
				return;
		}
	}
}

static void
DeleteRwObjectsWestOrEast(int ix, int iy, size_t mem)
{
	int xmin, xmax, ymin, ymax;
	int inc;

	// looking west/east

	ymin = Max(iy - 10, 0);
	ymax = Min(iy + 10, NUMSECTORS_Y - 1);
	assert(ymin <= ymax);

	// Delete a block of sectors that we know is behind the camera
	if(TheCamera.GetForward().x > 0.0f){
		// looking east
		xmax = Max(ix - 2, 0);
		xmin = Max(ix - 10, 0);
		inc = 1;
	}else{
		// looking west
		xmax = Min(ix + 2, NUMSECTORS_X - 1);
		xmin = Min(ix + 10, NUMSECTORS_X - 1);
		inc = -1;
	}
	if(DeleteBehindCameraRowByRow({ xmin, xmax, ymin, ymax, inc }, mem))
		return;


	// Now a block that intersects with the camera's frustum
	if(TheCamera.GetForward().x > 0.0f){
		// looking east
		xmax = Max(ix + 10, 0);
		xmin = Max(ix - 2, 0);
		inc = 1;
	}else{
		// looking west
		xmax = Min(ix - 10, NUMSECTORS_X - 1);
		xmin = Min(ix + 2, NUMSECTORS_X - 1);
		inc = -1;
	}
	if(DeleteNotInFrustumRowByRow({ xmin, xmax, ymin, ymax, inc }, mem))
		return;


	if(CStreaming::RemoveReferencedTxds(mem))
		return;

	// As last resort, delete objects from the last step more aggressively
	DeleteFromFarthestColumn({ xmin, xmax, ymin, ymax, inc }, mem);
}

static bool
DeleteBehindCameraColumnByColumn(const SectorBlock &block, size_t mem)
{
	int x, y;
	CSector *sect;

	for(x = block.xmin; x <= block.xmax; x++){
		for(y = block.ymin; y != block.ymax; y += block.inc){
			sect = CWorld::GetSector(x, y);
			if(DeleteRwObjectsBehindCameraInSector(sect, mem))
				return true;
		}
	}
	return false;
}

static bool
DeleteNotInFrustumColumnByColumn(const SectorBlock &block, size_t mem)
{
	int x, y;
	CSector *sect;

	for(x = block.xmin; x <= block.xmax; x++){
		for(y = block.ymin; y != block.ymax; y += block.inc){
			sect = CWorld::GetSector(x, y);
			if(DeleteRwObjectsNotInFrustumInSector(sect, mem))
				return true;
		}
	}
	return false;
}

static void
DeleteFromFarthestRow(const SectorBlock &block, size_t mem)
{
	int x, y;
	CSector *sect;

	for(x = block.xmin; x <= block.xmax; x++){
		for(y = block.ymax; y != block.ymin; y -= block.inc){
			sect = CWorld::GetSector(x, y);
			if(DeleteRwObjectsBehindCameraInSector(sect, mem))
				return;
		}
	}
}

static void
DeleteRwObjectsNorthOrSouth(int ix, int iy, size_t mem)
{
	int xmin, xmax, ymin, ymax;
	int inc;

	// looking north/south

	xmin = Max(ix - 10, 0);
	xmax = Min(ix + 10, NUMSECTORS_X - 1);
	assert(xmin <= xmax);

	// Delete a block of sectors that we know is behind the camera
	if(TheCamera.GetForward().y > 0.0f){
		// looking north
		ymax = Max(iy - 2, 0);
		ymin = Max(iy - 10, 0);
		inc = 1;
	}else{
		// looking south
		ymax = Min(iy + 2, NUMSECTORS_Y - 1);
		ymin = Min(iy + 10, NUMSECTORS_Y - 1);
		inc = -1;
	}
	if(DeleteBehindCameraColumnByColumn({ xmin, xmax, ymin, ymax, inc }, mem))
		return;

	// Now a block that intersects with the camera's frustum
	if(TheCamera.GetForward().y > 0.0f){
		// looking north
		ymax = Max(iy + 10, 0);
		ymin = Max(iy - 2, 0);
		inc = 1;
	}else{
		// looking south
		ymax = Min(iy - 10, NUMSECTORS_Y - 1);
		ymin = Min(iy + 2, NUMSECTORS_Y - 1);
		inc = -1;
	}
	if(DeleteNotInFrustumColumnByColumn({ xmin, xmax, ymin, ymax, inc }, mem))
		return;

	if(CStreaming::RemoveReferencedTxds(mem))
		return;

	// As last resort, delete objects from the last step more aggressively
	DeleteFromFarthestRow({ xmin, xmax, ymin, ymax, inc }, mem);
}

void
CStreaming::DeleteRwObjectsBehindCamera(size_t mem)
{
	int ix, iy;

	if(ms_memoryUsed < mem)
		return;

	ix = CWorld::GetSectorIndexX(TheCamera.GetPosition().x);
	iy = CWorld::GetSectorIndexY(TheCamera.GetPosition().y);

	if(Abs(TheCamera.GetForward().x) > Abs(TheCamera.GetForward().y)){
		DeleteRwObjectsWestOrEast(ix, iy, mem);
	}else{
		DeleteRwObjectsNorthOrSouth(ix, iy, mem);
	}
}

void
CStreaming::DeleteRwObjectsInSectorList(CPtrList &list)
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;
		if(!e->bStreamingDontDelete && !e->bImBeingRendered)
			e->DeleteRwObject();
	}
}

static bool
IsObjectUnused(CEntity *e)
{
	return e->m_rwObject && !e->bStreamingDontDelete && !e->bImBeingRendered;
}

void
CStreaming::DeleteRwObjectsInOverlapSectorList(CPtrList &list, int32 x, int32 y)
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;
		if(IsObjectUnused(e)){
			// Now this is pretty weird...
			if(Abs(CWorld::GetSectorIndexX(e->GetPosition().x) - x) >= 2.0f)
//			{
				e->DeleteRwObject();
//				return;		// BUG?
//			}
			else	// FIX?
			if(Abs(CWorld::GetSectorIndexY(e->GetPosition().y) - y) >= 2.0f)
				e->DeleteRwObject();
		}
	}
}

static bool
CanDeleteObject(CEntity *e)
{
	return !e->bStreamingDontDelete && !e->bImBeingRendered &&
		e->m_rwObject && CStreaming::ms_aInfoForModel[e->GetModelIndex()].m_next;
}

bool
CStreaming::DeleteRwObjectsBehindCameraInSectorList(CPtrList &list, size_t mem)
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;
		if(!CanDeleteObject(e))
			continue;
		e->DeleteRwObject();
		if(CModelInfo::GetModelInfo(e->GetModelIndex())->GetNumRefs() != 0)
			continue;
		RemoveModel(e->GetModelIndex());
		if(ms_memoryUsed < mem)
			return true;
	}
	return false;
}

static bool
CanDeleteHiddenObject(CEntity *e)
{
	return !e->bStreamingDontDelete && !e->bImBeingRendered &&
		e->m_rwObject && !e->IsVisible() && CStreaming::ms_aInfoForModel[e->GetModelIndex()].m_next;
}

bool
CStreaming::DeleteRwObjectsNotInFrustumInSectorList(CPtrList &list, size_t mem)
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;
		if(!CanDeleteHiddenObject(e))
			continue;
		e->DeleteRwObject();
		if(CModelInfo::GetModelInfo(e->GetModelIndex())->GetNumRefs() != 0)
			continue;
		RemoveModel(e->GetModelIndex());
		if(ms_memoryUsed < mem)
			return true;
	}
	return false;
}
