#include "common.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "CopPed.h"
#include "CutsceneMgr.h"
#include "DMAudio.h"
#include "EventList.h"
#include "Explosion.h"
#include "Fire.h"
#include "Garages.h"
#include "Glass.h"
#include "Messages.h"
#include "ModelIndices.h"
#include "ParticleObject.h"
#include "Population.h"
#include "ProjectileInfo.h"
#include "Record.h"
#include "References.h"
#include "Replay.h"
#include "RpAnimBlend.h"
#include "Shadows.h"
#include "TempColModels.h"
#include "WaterLevel.h"
#include "World.h"

extern CColPoint gaTempSphereColPoints[MAX_COLLISION_POINTS];

static int
LimitMinSector(const CVector &centre, float radius, int &minX)
{
	if(minX <= 0) minX = 0;

	int minY = CWorld::GetSectorIndexY(centre.y - radius);
	if(minY <= 0) minY = 0;
	return minY;
}

static bool
FindsInTwoLists(CPtrList *list, CPtrList *overlapList, const CSphereToTest &sphere, CEntity *&foundE)
{
	foundE = CWorld::TestSphereAgainstSectorList(*list, sphere);
	if(foundE) return true;

	foundE = CWorld::TestSphereAgainstSectorList(*overlapList, sphere);
	if(foundE) return true;
	return false;
}

static bool
FindsBuildingVehicleOrPed(CSector *sector, const CSphereToTest &sphere, const CThingsToHit &things, CEntity *&foundE)
{
	if(things.checkBuildings &&
	   FindsInTwoLists(&sector->m_lists[ENTITYLIST_BUILDINGS], &sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], sphere, foundE))
		return true;
	if(things.checkVehicles &&
	   FindsInTwoLists(&sector->m_lists[ENTITYLIST_VEHICLES], &sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], sphere, foundE))
		return true;
	if(things.checkPeds &&
	   FindsInTwoLists(&sector->m_lists[ENTITYLIST_PEDS], &sector->m_lists[ENTITYLIST_PEDS_OVERLAP], sphere, foundE))
		return true;
	return false;
}

static int
LimitMaxSector(int sector, int numSectors)
{
#ifdef FIX_BUGS
	if(sector >= numSectors) sector = numSectors - 1;
#else
	if(sector >= numSectors) sector = numSectors;
#endif
	return sector;
}

static bool
FindsObject(CSector *sector, const CSphereToTest &sphere, const CThingsToHit &things, CEntity *&foundE)
{
	foundE = CWorld::TestSphereAgainstSectorList(sector->m_lists[ENTITYLIST_OBJECTS], { sphere.spherePos, sphere.radius, sphere.entityToIgnore, things.ignoreSomeObjects });
	if(foundE) return true;

	foundE = CWorld::TestSphereAgainstSectorList(sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], { sphere.spherePos, sphere.radius, sphere.entityToIgnore, things.ignoreSomeObjects });
	if(foundE) return true;
	return false;
}

static bool
FindsInSector(CSector *sector, const CSphereToTest &sphere, const CThingsToHit &things, CEntity *&foundE)
{
	if(FindsBuildingVehicleOrPed(sector, sphere, things, foundE))
		return true;
	if(things.checkObjects &&
	   FindsObject(sector, sphere, things, foundE))
		return true;
	if(!things.checkDummies)
		return false;
	if(FindsInTwoLists(&sector->m_lists[ENTITYLIST_DUMMIES], &sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], sphere, foundE))
		return true;
	return false;
}

CEntity *
CWorld::TestSphereAgainstWorld(CVector centre, float radius, CEntity *entityToIgnore, const CThingsToHit &things)
{
	CEntity *foundE = nil;

	int minX = GetSectorIndexX(centre.x - radius);
	int minY = LimitMinSector(centre, radius, minX);

	int maxX = GetSectorIndexX(centre.x + radius);
	maxX = LimitMaxSector(maxX, NUMSECTORS_X);

	int maxY = GetSectorIndexY(centre.y + radius);
	maxY = LimitMaxSector(maxY, NUMSECTORS_Y);

	AdvanceCurrentScanCode();

	for(int curY = minY; curY <= maxY; curY++) {
		for(int curX = minX; curX <= maxX; curX++) {
			CSector *sector = GetSector(curX, curY);
			if(FindsInSector(sector, { centre, radius, entityToIgnore, false }, things, foundE))
				return foundE;
		}
	}
	return foundE;
}

static bool
CanSphereHit(CEntity *e, CEntity *entityToIgnore, bool ignoreSomeObjects)
{
	return e != entityToIgnore && e->bUsesCollision &&
		!(ignoreSomeObjects && CWorld::CameraToIgnoreThisObject(e));
}

static bool
IsCarButNoDodo(CEntity *e)
{
	return ((CVehicle *)e)->m_vehType == VEHICLE_TYPE_CAR && e->GetModelIndex() != MI_DODO;
}

static bool
ReachesCar(float distance, CEntity *e, CColModel *eCol, float radius)
{
	return e->IsVehicle() && IsCarButNoDodo(e) &&
		radius + eCol->boundingBox.max.x > distance;
}

static bool
IsHitBySphere(CEntity *e, CMatrix &sphereMat, CColModel &OurColModel, const CSphereToTest &sphere)
{
#ifdef FIX_BUGS
	CVector diff = sphere.spherePos - e->GetBoundCentre();
#else
	CVector diff = sphere.spherePos - e->GetPosition();
#endif
	float distance = diff.Magnitude();

	if(e->GetBoundRadius() + sphere.radius > distance) {
		CColModel *eCol = CModelInfo::GetColModel(e->GetModelIndex());
		int collidedSpheres =
		    CCollision::ProcessColModels(sphereMat, OurColModel, e->GetMatrix(), *eCol,
		                                 gaTempSphereColPoints, nil, nil);

		if(collidedSpheres != 0 ||
		   (ReachesCar(distance, e, eCol, sphere.radius))) {
			return true;
		}
	}
	return false;
}

CEntity *
CWorld::TestSphereAgainstSectorList(CPtrList &list, const CSphereToTest &sphere)
{
	static CColModel OurColModel;

	OurColModel.boundingSphere.center.x = 0.0f;
	OurColModel.boundingSphere.center.y = 0.0f;
	OurColModel.boundingSphere.center.z = 0.0f;
	OurColModel.boundingSphere.radius = sphere.radius;
	OurColModel.boundingBox.min.x = -sphere.radius;
	OurColModel.boundingBox.min.y = -sphere.radius;
	OurColModel.boundingBox.min.z = -sphere.radius;
	OurColModel.boundingBox.max.x = sphere.radius;
	OurColModel.boundingBox.max.y = sphere.radius;
	OurColModel.boundingBox.max.z = sphere.radius;
	OurColModel.numSpheres = 1;
	OurColModel.spheres = &OurColModel.boundingSphere;
	OurColModel.numLines = 0;
	OurColModel.numBoxes = 0;
	OurColModel.numTriangles = 0;
	OurColModel.ownsCollisionVolumes = false;

	CMatrix sphereMat;
	sphereMat.SetTranslate(sphere.spherePos);

	for(CPtrNode *node = list.first; node; node = node->next) {
		CEntity *e = (CEntity *)node->item;

		if(e->m_scanCode != GetCurrentScanCode()) {
			e->m_scanCode = GetCurrentScanCode();

			if(CanSphereHit(e, sphere.entityToIgnore, sphere.ignoreSomeObjects) &&
			   IsHitBySphere(e, sphereMat, OurColModel, sphere))
				return e;
		}
	}

	return nil;
}
