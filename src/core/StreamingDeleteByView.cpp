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

// The sectors in front of or behind a camera that looks along one axis of the map
struct SectorStrip
{
	int from, to, inc;	// along the axis
	int min, max;	// across it
	bool alongX;
};

// Where the camera is and looks, along one axis of the map
struct ViewAlongAxis
{
	int along, across;
	int numAlong, numAcross;
	float forward;
	bool alongX;
};

static bool
DeleteLineByLine(const SectorStrip &strip, size_t mem, bool (*deleteInSector)(CSector*, size_t))
{
	int along, across;
	CSector *sect;

	for(across = strip.min; across <= strip.max; across++){
		for(along = strip.from; along != strip.to; along += strip.inc){
			sect = strip.alongX ? CWorld::GetSector(along, across) : CWorld::GetSector(across, along);
			if(deleteInSector(sect, mem))
				return true;
		}
	}
	return false;
}

static void
DeleteRwObjectsAlongAxis(const ViewAlongAxis &view, size_t mem)
{
	int min, max;
	int from, to;
	int inc;

	min = Max(view.across - 10, 0);
	max = Min(view.across + 10, view.numAcross - 1);
	assert(min <= max);

	// Delete a block of sectors that we know is behind the camera
	if(view.forward > 0.0f){
		// looking east/north
		to = Max(view.along - 2, 0);
		from = Max(view.along - 10, 0);
		inc = 1;
	}else{
		// looking west/south
		to = Min(view.along + 2, view.numAlong - 1);
		from = Min(view.along + 10, view.numAlong - 1);
		inc = -1;
	}
	if(DeleteLineByLine({ from, to, inc, min, max, view.alongX }, mem, DeleteRwObjectsBehindCameraInSector))
		return;

	// Now a block that intersects with the camera's frustum
	if(view.forward > 0.0f){
		// looking east/north
		to = Max(view.along + 10, 0);
		from = Max(view.along - 2, 0);
		inc = 1;
	}else{
		// looking west/south
		to = Min(view.along - 10, view.numAlong - 1);
		from = Min(view.along + 2, view.numAlong - 1);
		inc = -1;
	}
	if(DeleteLineByLine({ from, to, inc, min, max, view.alongX }, mem, DeleteRwObjectsNotInFrustumInSector))
		return;

	if(CStreaming::RemoveReferencedTxds(mem))
		return;

	// As last resort, delete objects from the last step more aggressively
	DeleteLineByLine({ to, from, -inc, min, max, view.alongX }, mem, DeleteRwObjectsBehindCameraInSector);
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
		DeleteRwObjectsAlongAxis({ ix, iy, NUMSECTORS_X, NUMSECTORS_Y, TheCamera.GetForward().x, true }, mem);
	}else{
		DeleteRwObjectsAlongAxis({ iy, ix, NUMSECTORS_Y, NUMSECTORS_X, TheCamera.GetForward().y, false }, mem);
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

static bool
DeleteRwObjectsInList(CPtrList &list, size_t mem, bool (*canDelete)(CEntity*))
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
	return DeleteRwObjectsInList(list, mem, CanDeleteObject);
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
	return DeleteRwObjectsInList(list, mem, CanDeleteHiddenObject);
}
