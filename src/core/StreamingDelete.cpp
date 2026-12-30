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

// Visits the sectors from oldSector + first to oldSector + last that exist, in this order
template<int numSectors, typename Visit>
static void
VisitSectorsUpwards(const int32 &oldSector, int first, int last, Visit visit)
{
	for(int i = first; i <= last; i++){
		int sector = oldSector + i;
		if(sector < 0)
			continue;
		if(sector >= numSectors)
			break;

		visit(sector, i);
	}
}

// Visits the sectors from oldSector - first to oldSector - last that exist, in this order
template<int numSectors, typename Visit>
static void
VisitSectorsDownwards(const int32 &oldSector, int first, int last, Visit visit)
{
	for(int i = first; i <= last; i++){
		int sector = oldSector - i;
		if(sector < 0)
			break;
		if(sector >= numSectors)
			continue;

		visit(sector, i);
	}
}

static void
DeleteFarAwayRwObjectsInColumn(int x, int r)
{
	VisitSectorsUpwards<NUMSECTORS_Y>(CStreaming::ms_oldSectorY, -r, r, [&](int y, int) { DeleteFarAwayRwObjectsInSector(x, y); });
}

static void
DeleteFarAwayRwObjectsInRow(int y, int r)
{
	VisitSectorsUpwards<NUMSECTORS_X>(CStreaming::ms_oldSectorX, -r, r, [&](int x, int) { DeleteFarAwayRwObjectsInSector(x, y); });
}

static void
DeleteRwObjectsLeftInTheEast()
{
	VisitSectorsUpwards<NUMSECTORS_X>(CStreaming::ms_oldSectorX, 2, 10, [&](int x, int r) { DeleteFarAwayRwObjectsInColumn(x, r); });
}

static void
DeleteRwObjectsLeftInTheNorth()
{
	VisitSectorsUpwards<NUMSECTORS_Y>(CStreaming::ms_oldSectorY, 2, 10, [&](int y, int r) { DeleteFarAwayRwObjectsInRow(y, r); });
}

static void
DeleteRwObjectsLeftInTheWest()
{
	VisitSectorsDownwards<NUMSECTORS_X>(CStreaming::ms_oldSectorX, 2, 10, [&](int x, int r) { DeleteFarAwayRwObjectsInColumn(x, r); });
}

static void
DeleteRwObjectsLeftInTheSouth()
{
	VisitSectorsDownwards<NUMSECTORS_Y>(CStreaming::ms_oldSectorY, 2, 10, [&](int y, int r) { DeleteFarAwayRwObjectsInRow(y, r); });
}

// Moves oldSector to pos step by step and cleans up behind every step
template<typename CleanAbove, typename CleanBelow>
static void
MoveOldSector(int pos, int32 &oldSector, CleanAbove cleanAbove, CleanBelow cleanBelow)
{
	while(pos != oldSector){
		if(pos < oldSector){
			cleanAbove();
			oldSector--;
		}else{
			cleanBelow();
			oldSector++;
		}
	}
}

static void
MoveOldSectorEastOrWest(int posx)
{
	MoveOldSector(posx, CStreaming::ms_oldSectorX, DeleteRwObjectsLeftInTheEast, DeleteRwObjectsLeftInTheWest);
}

static void
MoveOldSectorNorthOrSouth(int posy)
{
	MoveOldSector(posy, CStreaming::ms_oldSectorY, DeleteRwObjectsLeftInTheNorth, DeleteRwObjectsLeftInTheSouth);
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
