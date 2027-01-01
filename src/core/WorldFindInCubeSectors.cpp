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

static void
AddFoundEntity(CEntity **entities, int16 *count, CEntity *entity)
{
	if(entities) entities[*count] = entity;
	++*count;
}

static bool
IsInCube(const CVector &entityPos, float fRadius, const CVector &vecStartPos, const CVector &vecEndPos)
{
	return fRadius + entityPos.x >= vecStartPos.x && entityPos.x - fRadius <= vecEndPos.x &&
	       fRadius + entityPos.y >= vecStartPos.y && entityPos.y - fRadius <= vecEndPos.y &&
	       fRadius + entityPos.z >= vecStartPos.z && entityPos.z - fRadius <= vecEndPos.z;
}

// Two corners of a cube
struct CubeToSearch
{
	const CVector *start;
	const CVector *end;
};

static bool
IsWantedInCube(bool bIsWanted, const CVector &entityPos, float fRadius, const CubeToSearch &cube)
{
	return bIsWanted && IsInCube(entityPos, fRadius, *cube.start, *cube.end);
}

void
CWorld::FindObjectsIntersectingCubeSectorList(CPtrList &list, const CVector &vecStartPos, const CVector &vecEndPos, const CThingsFound &found)
{
	for(CPtrNode *pNode = list.first; pNode; pNode = pNode->next) {
		CEntity *pEntity = (CEntity *)pNode->item;
		if(pEntity->m_scanCode != GetCurrentScanCode()) {
			pEntity->m_scanCode = GetCurrentScanCode();
			float fRadius = pEntity->GetBoundRadius();
			const CVector &entityPos = pEntity->GetPosition();
			if(IsInCube(entityPos, fRadius, vecStartPos, vecEndPos) && *found.count < found.max) {
				AddFoundEntity(found.entities, found.count, pEntity);
			}
		}
	}
}

void
CWorld::FindObjectsIntersectingAngledCollisionBoxSectorList(CPtrList &list, const CAngledBox &box, const CThingsFound &found)
{
	for(CPtrNode *pNode = list.first; pNode; pNode = pNode->next) {
		CEntity *pEntity = (CEntity *)pNode->item;
		if(pEntity->m_scanCode != GetCurrentScanCode()) {
			pEntity->m_scanCode = GetCurrentScanCode();
			CColSphere sphere;
			CVector vecDistance = pEntity->GetPosition() - *box.position;
			sphere.radius = pEntity->GetBoundRadius();
			sphere.center = Multiply3x3(vecDistance, *box.matrix);
			if(CCollision::TestSphereBox(sphere, *box.boundingBox) && *found.count < found.max) {
				AddFoundEntity(found.entities, found.count, pEntity);
			}
		}
	}
}

void
CWorld::FindMissionEntitiesIntersectingCubeSectorList(CPtrList &list, const CVector &vecStartPos, const CVector &vecEndPos, const CMissionListSearch &search)
{
	for(CPtrNode *pNode = list.first; pNode; pNode = pNode->next) {
		CEntity *pEntity = (CEntity *)pNode->item;
		if(pEntity->m_scanCode != GetCurrentScanCode()) {
			pEntity->m_scanCode = GetCurrentScanCode();
			bool bIsMissionEntity = false;
			if(search.isVehicleList)
				bIsMissionEntity = ((CVehicle *)pEntity)->VehicleCreatedBy == MISSION_VEHICLE;
			else if(search.isPedList)
				bIsMissionEntity = ((CPed *)pEntity)->CharCreatedBy == MISSION_CHAR;
			else
				bIsMissionEntity = ((CObject *)pEntity)->ObjectCreatedBy == MISSION_OBJECT;
			float fRadius = pEntity->GetBoundRadius();
			const CVector &entityPos = pEntity->GetPosition();
			if(IsWantedInCube(bIsMissionEntity, entityPos, fRadius, { &vecStartPos, &vecEndPos }) && *search.count < search.max) {
				AddFoundEntity(search.entities, search.count, pEntity);
			}
		}
	}
}
