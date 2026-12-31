#include "common.h"
#include "Game.h"
#include "General.h"
#include "World.h"
#include "Population.h"
#include "CopPed.h"
#include "Wanted.h"
#include "FileMgr.h"
#include "Gangs.h"
#include "ModelIndices.h"
#include "Zones.h"
#include "CivilianPed.h"
#include "EmergencyPed.h"
#include "Replay.h"
#include "Camera.h"
#include "CutsceneMgr.h"
#include "CarCtrl.h"
#include "IniFile.h"
#include "VisibilityPlugins.h"
#include "PedPlacement.h"
#include "DummyObject.h"
#include "Script.h"
#include "Shadows.h"
#include "Bike.h"

#define MIN_CREATION_DIST		40.0f // not for start of the game (look at the GeneratePedsAtStartOfGame)
#define CREATION_RANGE			10.0f // added over the MIN_CREATION_DIST.
#define OFFSCREEN_CREATION_MULT	0.5f
#define PED_REMOVE_DIST			(MIN_CREATION_DIST + CREATION_RANGE + 1.0f)
#define PED_REMOVE_DIST_SPECIAL	(MIN_CREATION_DIST + CREATION_RANGE + 15.0f) // for peds with bCullExtraFarAway flag

static void
ConvertIfPossible(CObject *obj)
{
	if (obj) {
		if (obj->CanBeDeleted())
			CPopulation::ConvertToDummyObject(obj);
	}
}

void
CPopulation::ConvertAllObjectsToDummyObjects()
{
	uint32 i = CPools::GetObjectPool()->GetSize();
	while(i--) {
		CObject *obj = CPools::GetObjectPool()->GetSlot(i);
		ConvertIfPossible(obj);
	}
}

static void
FloatBuoy(CObject *obj)
{
	obj->SetIsStatic(false);
	obj->m_vecMoveSpeed = CVector(0.0f, 0.0f, -0.001f);
	obj->bTouchingWater = true;
	obj->AddToMovingList();
}

void
CPopulation::ConvertToRealObject(CDummyObject *dummy)
{
	if (!TestSafeForRealObject(dummy))
		return;

	CObject *obj = new CObject(dummy);
	if (!obj)
		return;

	CWorld::Remove(dummy);
	delete dummy;
	CWorld::Add(obj);

	if (IsGlass(obj->GetModelIndex())) {
		obj->bIsVisible = false;
	} else if (obj->GetModelIndex() == MI_BUOY) {
		FloatBuoy(obj);
	}
}

void
CPopulation::ConvertToDummyObject(CObject *obj)
{
	CDummyObject *dummy = new CDummyObject(obj);

	dummy->GetMatrix() = obj->m_objectMatrix;
	dummy->GetMatrix().UpdateRW();
	dummy->UpdateRwFrame();

	if (IsGlass(obj->GetModelIndex()))
		dummy->bIsVisible = false;

	CWorld::Remove(obj);
	delete obj;
	CWorld::Add(dummy);
}

bool
CPopulation::TestRoomForDummyObject(CObject *obj)
{
	int16 collidingObjs;
	CWorld::FindObjectsKindaColliding(obj->m_objectMatrix.GetPosition(),
		{ CModelInfo::GetColModel(obj->GetModelIndex())->boundingSphere.radius, false, &collidingObjs, 2, nil },
		{ false, true, true, false, false });

	return collidingObjs == 0;
}

static int
GetFirstSectorX(CDummyObject *dummy, float radius)
{
	int minX = CWorld::GetSectorIndexX(dummy->GetPosition().x - radius);
	if (minX < 0) minX = 0;
	return minX;
}

static int
GetFirstSectorY(CDummyObject *dummy, float radius)
{
	int minY = CWorld::GetSectorIndexY(dummy->GetPosition().y - radius);
	if (minY < 0) minY = 0;
	return minY;
}

static int
GetLastSectorX(CDummyObject *dummy, float radius)
{
	int maxX = CWorld::GetSectorIndexX(dummy->GetPosition().x + radius);
#ifdef FIX_BUGS
	if (maxX >= NUMSECTORS_X) maxX = NUMSECTORS_X - 1;
#else
	if (maxX >= NUMSECTORS_X) maxX = NUMSECTORS_X;
#endif
	return maxX;
}

static bool
IsTouchedForFirstTime(CVehicle *veh, const CVUVECTOR &colCentre, const float &colRadius)
{
	return veh->m_scanCode != CWorld::GetCurrentScanCode() && veh->GetIsTouching(colCentre, colRadius);
}

// A dummy that wants to become an object, and where its collisions go
struct SearchedPlace
{
	CDummyObject *dummy;
	CColModel *dummyCol;
	CColPoint *aTempColPoints;
};

static bool
TouchesAnyVehicle(CPtrList &list, const SearchedPlace &place, const CVUVECTOR &colCentre, const float &colRadius)
{
	CPtrNode *ptrNode;
	for (ptrNode = list.first; ptrNode; ptrNode = ptrNode->next) {
		CVehicle *veh = (CVehicle*)ptrNode->item;
		if (IsTouchedForFirstTime(veh, colCentre, colRadius)) {
			veh->m_scanCode = CWorld::GetCurrentScanCode();
			if (CCollision::ProcessColModels(place.dummy->GetMatrix(), *place.dummyCol, veh->GetMatrix(), *veh->GetColModel(), place.aTempColPoints, nil, nil) > 0)
				return true;
		}
	}
	return false;
}

bool
CPopulation::TestSafeForRealObject(CDummyObject *dummy)
{
	CColModel *dummyCol = dummy->GetColModel();

	float radius = dummyCol->boundingSphere.radius;
	int minX = GetFirstSectorX(dummy, radius);
	int minY = GetFirstSectorY(dummy, radius);
	int maxX = GetLastSectorX(dummy, radius);

	int maxY = CWorld::GetSectorIndexY(dummy->GetPosition().y + radius);
#ifdef FIX_BUGS
	if (maxY >= NUMSECTORS_Y) maxY = NUMSECTORS_Y - 1;
#else
	if (maxY >= NUMSECTORS_Y) maxY = NUMSECTORS_Y;
#endif

	float colRadius = dummy->GetBoundRadius();
	CVUVECTOR colCentre;
	dummy->GetBoundCentre(colCentre);

	static CColPoint aTempColPoints[MAX_COLLISION_POINTS];

	for (int curY = minY; curY <= maxY; curY++) {
		for (int curX = minX; curX <= maxX; curX++) {
			CSector *sector = CWorld::GetSector(curX, curY);

			if (TouchesAnyVehicle(sector->m_lists[ENTITYLIST_VEHICLES], { dummy, dummyCol, aTempColPoints }, colCentre, colRadius))
				return false;

			if (TouchesAnyVehicle(sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], { dummy, dummyCol, aTempColPoints }, colCentre, colRadius))
				return false;
		}
	}
	return true;
}
