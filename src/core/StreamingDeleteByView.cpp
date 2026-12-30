#include "common.h"
#include "World.h"
#include "Camera.h"
#include "CutsceneMgr.h"
#include "Streaming.h"

// The sectors from xmin to xmax and from ymin to ymax; inc is the step in the direction of the view
struct SectorBlock
{
	int xmin, xmax, ymin, ymax;
	int inc;
};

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

// Lines of sectors: for every line from first to last the places from start up to end, in steps of inc
struct SectorLines
{
	int first, last, start, end;
	int inc;
};

// Visits the sectors until `visit` returns true
template<typename Visit>
static bool
VisitLineByLine(const SectorLines &lines, Visit visit)
{
	for(int line = lines.first; line <= lines.last; line++){
		for(int place = lines.start; place != lines.end; place += lines.inc){
			if(visit(line, place))
				return true;
		}
	}
	return false;
}

static bool
DeleteBehindCameraRowByRow(const SectorBlock &block, size_t mem)
{
	return VisitLineByLine({ block.ymin, block.ymax, block.xmin, block.xmax, block.inc },
		[&](int y, int x) { return DeleteRwObjectsBehindCameraInSector(CWorld::GetSector(x, y), mem); });
}

static bool
DeleteNotInFrustumRowByRow(const SectorBlock &block, size_t mem)
{
	return VisitLineByLine({ block.ymin, block.ymax, block.xmin, block.xmax, block.inc },
		[&](int y, int x) { return DeleteRwObjectsNotInFrustumInSector(CWorld::GetSector(x, y), mem); });
}

static void
DeleteFromFarthestColumn(const SectorBlock &block, size_t mem)
{
	VisitLineByLine({ block.ymin, block.ymax, block.xmax, block.xmin, -block.inc },
		[&](int y, int x) { return DeleteRwObjectsBehindCameraInSector(CWorld::GetSector(x, y), mem); });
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
	return VisitLineByLine({ block.xmin, block.xmax, block.ymin, block.ymax, block.inc },
		[&](int x, int y) { return DeleteRwObjectsBehindCameraInSector(CWorld::GetSector(x, y), mem); });
}

static bool
DeleteNotInFrustumColumnByColumn(const SectorBlock &block, size_t mem)
{
	return VisitLineByLine({ block.xmin, block.xmax, block.ymin, block.ymax, block.inc },
		[&](int x, int y) { return DeleteRwObjectsNotInFrustumInSector(CWorld::GetSector(x, y), mem); });
}

static void
DeleteFromFarthestRow(const SectorBlock &block, size_t mem)
{
	VisitLineByLine({ block.xmin, block.xmax, block.ymax, block.ymin, -block.inc },
		[&](int x, int y) { return DeleteRwObjectsBehindCameraInSector(CWorld::GetSector(x, y), mem); });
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

static bool
IsLookingWestOrEast(void)
{
	return Abs(TheCamera.GetForward().x) > Abs(TheCamera.GetForward().y);
}

void
CStreaming::DeleteRwObjectsBehindCamera(size_t mem)
{
	int ix, iy;

	if(ms_memoryUsed < mem)
		return;

	ix = CWorld::GetSectorIndexX(TheCamera.GetPosition().x);
	iy = CWorld::GetSectorIndexY(TheCamera.GetPosition().y);

	if(IsLookingWestOrEast()){
		DeleteRwObjectsWestOrEast(ix, iy, mem);
	}else{
		DeleteRwObjectsNorthOrSouth(ix, iy, mem);
	}
}

static bool
CanDeleteObject(CEntity *e)
{
	return !e->bStreamingDontDelete && !e->bImBeingRendered &&
		e->m_rwObject && CStreaming::ms_aInfoForModel[e->GetModelIndex()].m_next;
}

static bool
FreesEnoughMemory(CEntity *e, size_t mem)
{
	e->DeleteRwObject();
	if(CModelInfo::GetModelInfo(e->GetModelIndex())->GetNumRefs() != 0)
		return false;
	CStreaming::RemoveModel(e->GetModelIndex());
	return CStreaming::ms_memoryUsed < mem;
}

// Deletes the objects of the list for which `canDelete` holds, until less than mem is used
template<typename CanDelete>
static bool
DeleteObjectsInList(CPtrList &list, size_t mem, CanDelete canDelete)
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;
		if(!canDelete(e))
			continue;
		if(FreesEnoughMemory(e, mem))
			return true;
	}
	return false;
}

bool
CStreaming::DeleteRwObjectsBehindCameraInSectorList(CPtrList &list, size_t mem)
{
	return DeleteObjectsInList(list, mem, CanDeleteObject);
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
	return DeleteObjectsInList(list, mem, CanDeleteHiddenObject);
}
