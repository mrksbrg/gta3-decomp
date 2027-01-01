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

static bool
IsCarInRange(float radius, CVehicle *veh, float x, float y)
{
	return Abs(veh->GetPosition().x - x) < radius &&
		Abs(veh->GetPosition().y - y) < radius;
}

static bool
CanCarBurn(CVehicle *veh)
{
	return !veh->m_pCarFire && !veh->bFireProof;
}

static bool
IsIntactCar(CVehicle *veh)
{
	return veh && veh->GetStatus() != STATUS_WRECKED;
}

void
CWorld::SetCarsOnFire(const FireRange &range, CEntity *reason)
{
	int poolSize = CPools::GetVehiclePool()->GetSize();
	for(int poolIndex = poolSize - 1; poolIndex >= 0; poolIndex--) {
		CVehicle *veh = CPools::GetVehiclePool()->GetSlot(poolIndex);
		if(IsIntactCar(veh) && CanCarBurn(veh)) {
			if(Abs(veh->GetPosition().z - range.z) < 5.0f && IsCarInRange(range.radius, veh, range.x, range.y))
				gFireManager.StartFire(veh, reason, 0.8f, true);
		}
	}
}

static bool
CanPedCatchFire(CPed *pPed)
{
	return pPed && pPed->m_nPedState != PED_DEAD && !pPed->bInVehicle && !pPed->m_pFire && !pPed->bFireProof;
}

static bool
IsPedInRange(CPed *pPed, float radius, float x, float y)
{
	return Abs(pPed->GetPosition().x - x) < radius &&
		Abs(pPed->GetPosition().y - y) < radius;
}

void
CWorld::SetPedsOnFire(const FireRange &range, CEntity *reason)
{
	int32 poolSize = CPools::GetPedPool()->GetSize();
	for(int32 i = poolSize - 1; i >= 0; i--) {
		CPed *pPed = CPools::GetPedPool()->GetSlot(i);
		if(CanPedCatchFire(pPed)) {
			if(Abs(pPed->GetPosition().z - range.z) < 5.0f && IsPedInRange(pPed, range.radius, range.x, range.y))
				gFireManager.StartFire(pPed, reason, 0.8f, true);
		}
	}
}

void
CWorld::TriggerExplosion(const CVector &position, const Blast &blast)
{
	CVector2D vecStartPos(position.x - blast.fRadius, position.y - blast.fRadius);
	CVector2D vecEndPos(position.x + blast.fRadius, position.y + blast.fRadius);
	const int32 nStartX = Max(GetSectorIndexX(vecStartPos.x), 0);
	const int32 nStartY = Max(GetSectorIndexY(vecStartPos.y), 0);
	const int32 nEndX = Min(GetSectorIndexX(vecEndPos.x), NUMSECTORS_X - 1);
	const int32 nEndY = Min(GetSectorIndexY(vecEndPos.y), NUMSECTORS_Y - 1);
	for(int32 y = nStartY; y <= nEndY; y++) {
		for(int32 x = nStartX; x <= nEndX; x++) {
			CSector *pSector = GetSector(x, y);
			TriggerExplosionSectorList(pSector->m_lists[ENTITYLIST_VEHICLES], position,
			                           { blast.fRadius, blast.fPower, blast.pCreator, blast.bProcessVehicleBombTimer });
			TriggerExplosionSectorList(pSector->m_lists[ENTITYLIST_PEDS], position,
			                           { blast.fRadius, blast.fPower, blast.pCreator, blast.bProcessVehicleBombTimer });
			TriggerExplosionSectorList(pSector->m_lists[ENTITYLIST_OBJECTS], position,
			                           { blast.fRadius, blast.fPower, blast.pCreator, blast.bProcessVehicleBombTimer });
		}
	}
}

static void
AffectPedByExplosion(CPed *pPed, CEntity *pCreator, const CVector &vecForceDir, float fDamageMultiplier)
{
	int8 direction = pPed->GetLocalDirection(-vecForceDir);
	pPed->bIsStanding = false;
	pPed->ApplyMoveForce(0.0, 0.0, 2.0f);
	float fDamage = 250.0f * fDamageMultiplier;
	pPed->InflictDamage(pCreator, WEAPONTYPE_EXPLOSION, fDamage,
	                    { PEDPIECE_TORSO, (uint8)direction });
	if(pPed->m_nPedState != PED_DIE)
		pPed->SetFall(2000,
		              (AnimationId)(direction + ANIM_STD_HIGHIMPACT_FRONT), 0);
	if(pCreator && pCreator->IsPed()) {
		eEventType eventType = EVENT_SHOOT_PED;
		if(pPed->m_nPedType == PEDTYPE_COP) eventType = EVENT_SHOOT_COP;
		CEventList::RegisterEvent(eventType, { EVENT_ENTITY_PED, pPed },
		                          (CPed *)pCreator, 10000);
		pPed->RegisterThreatWithGangPeds(pCreator);
	}
}

static void
TurnEntityByExplosion(CPhysical *pEntity, const CVector &position, const CVector &vecForceDir)
{
	float fBoundRadius = pEntity->GetBoundRadius();
	float fDistanceZ = position.z - pEntity->GetPosition().z;
	float fPointZ = fBoundRadius;
	if(Max(fDistanceZ, -fBoundRadius) < fBoundRadius) {
		if(fDistanceZ <= -fBoundRadius)
			fPointZ = -fBoundRadius;
		else
			fPointZ = fDistanceZ;
	}
	pEntity->ApplyTurnForce(vecForceDir.x, vecForceDir.y, vecForceDir.z,
	                        0.0f, 0.0f, fPointZ);
}

static bool
IsHarmlessObject(int16 modelId, CPhysical *pEntity)
{
	return pEntity->IsObject() &&
		modelId != MI_EXPLODINGBARREL &&
		modelId != MI_PETROLPUMP;
}

static void
DamageUprootedObject(CPhysical *pEntity, CObject *pObject)
{
	int16 modelId = pEntity->GetModelIndex();
	if(modelId != MI_FIRE_HYDRANT ||
	   pObject->bHasBeenDamaged) {
		if(IsHarmlessObject(modelId, pEntity))
			pObject->bHasBeenDamaged = true;
	} else {
		CVector pos = pEntity->GetPosition();
		pos.z -= 0.5f;
		CParticleObject::AddObject(POBJECT_FIRE_HYDRANT,
		                           pos, true);
		pObject->bHasBeenDamaged = true;
	}
}

static void
SwitchToPhysics(CPhysical *pEntity, CVehicle *pVehicle)
{
	if(pEntity->GetStatus() == STATUS_SIMPLE) {
		pEntity->SetStatus(STATUS_PHYSICS);
		CCarCtrl::SwitchVehicleToRealPhysics(pVehicle);
	}
}

static bool
IsNotInVehicle(CPhysical *pEntity, CPed *pPed)
{
	return !pEntity->IsPed() || !pPed->bInVehicle;
}

static void
UprootObjectByExplosion(float fPower, CPhysical *pEntity, CObject *pObject, const CVector &position)
{
	if (fPower > pObject->m_fUprootLimit || IsFence(pObject->GetModelIndex())) {
		if (IsGlass(pObject->GetModelIndex())) {
			CGlass::WindowRespondsToExplosion(pObject, position);
		} else {
			pObject->SetIsStatic(false);
			pObject->AddToMovingList();
			DamageUprootedObject(pEntity, pObject);
		}
	}
}

static void
ShortenBombTimer(bool bProcessVehicleBombTimer, CVehicle *pVehicle)
{
	if(bProcessVehicleBombTimer) {
		if(pVehicle->m_nBombTimer) pVehicle->m_nBombTimer /= 10;
	}
}

static void
PushEntityByExplosion(CPhysical *pEntity, const CVector &position, CVector &vecForceDir)
{
	vecForceDir.z = Max(vecForceDir.z, 0.0f);
	if(pEntity == FindPlayerPed()) vecForceDir.z = Min(vecForceDir.z, 1.0f);
	pEntity->ApplyMoveForce(vecForceDir);
	if(!pEntity->bPedPhysics) {
		TurnEntityByExplosion(pEntity, position, vecForceDir);
	}
}

static void
DamageStaticObject(float fMagnitude, float fRadius, CPhysical *pEntity, CObject *pObject)
{
	if(pEntity->GetIsStatic()) {
		float fDamageMultiplier =
		    (fRadius - fMagnitude) * 2.0f / fRadius;
		float fDamage = 300.0f * Min(fDamageMultiplier, 1.0f);
		pObject->ObjectDamage(fDamage);
	}
}

static bool
CanExplosionHit(CPhysical *pEntity, CPed *pPed)
{
	return !pEntity->bExplosionProof && (IsNotInVehicle(pEntity, pPed));
}

static void
HurtByBlast(CPhysical *pEntity, const CVector &vecForceDir, float fDamageMultiplier, const Blast &blast)
{
	CPed *pPed = (CPed *)pEntity;
	CObject *pObject = (CObject *)pEntity;
	CVehicle *pVehicle = (CVehicle *)pEntity;
	switch(pEntity->GetType()) {
	case ENTITY_TYPE_VEHICLE:
		SwitchToPhysics(pEntity, pVehicle);
		pVehicle->InflictDamage(blast.pCreator, WEAPONTYPE_EXPLOSION,
		                        1100.0f * fDamageMultiplier);
		ShortenBombTimer(blast.bProcessVehicleBombTimer, pVehicle);
		break;
	case ENTITY_TYPE_PED:
		AffectPedByExplosion(pPed, blast.pCreator, vecForceDir, fDamageMultiplier);
		break;
	case ENTITY_TYPE_OBJECT:
		pObject->ObjectDamage(300.0f * fDamageMultiplier);
		break;
	default: break;
	}
}

static void
ShakeStaticEntityLoose(CPhysical *pEntity, const CVector &position, float fMagnitude, const Blast &blast)
{
	CObject *pObject = (CObject *)pEntity;
	if(pEntity->GetIsStatic()) {
		if(pEntity->IsObject()) {
			UprootObjectByExplosion(blast.fPower, pEntity, pObject, position);
			DamageStaticObject(fMagnitude, blast.fRadius, pEntity, pObject);
		} else {
			pEntity->SetIsStatic(false);
			pEntity->AddToMovingList();
		}
	}
}

void
CWorld::TriggerExplosionSectorList(CPtrList &list, const CVector &position, const Blast &blast)
{
	for(CPtrNode *pNode = list.first; pNode; pNode = pNode->next) {
		CPhysical *pEntity = (CPhysical *)pNode->item;
		CVector vecDistance = pEntity->GetPosition() - position;
		float fMagnitude = vecDistance.Magnitude();
		if(!(blast.fRadius > fMagnitude))
			continue;
		CWeapon::BlowUpExplosiveThings(pEntity);
		CPed *pPed = (CPed *)pEntity;
		if(!CanExplosionHit(pEntity, pPed))
			continue;
		ShakeStaticEntityLoose(pEntity, position, fMagnitude, blast);
		if(!pEntity->GetIsStatic()) {
			float fDamageMultiplier = Min((blast.fRadius - fMagnitude) * 2.0f / blast.fRadius, 1.0f);
			CVector vecForceDir =
			    vecDistance * (blast.fPower * pEntity->m_fMass / 1400.0f * fDamageMultiplier /
			                   Max(fMagnitude, 0.01f));
			PushEntityByExplosion(pEntity, position, vecForceDir);
			HurtByBlast(pEntity, vecForceDir, fDamageMultiplier, blast);
		}
	}
}

static bool
HasRemoteBombOf(CEntity *pEntity, CAutomobile *pVehicle)
{
	return pVehicle && !pVehicle->m_vehType && pVehicle->m_bombType == CARBOMB_REMOTE &&
		pVehicle->m_pBombRigger == pEntity;
}

void
CWorld::UseDetonator(CEntity *pEntity)
{
	int32 i = CPools::GetVehiclePool()->GetSize();
	while(--i >= 0) {
		CAutomobile *pVehicle = (CAutomobile *)CPools::GetVehiclePool()->GetSlot(i);
		if(HasRemoteBombOf(pEntity, pVehicle)) {
			pVehicle->m_bombType = CARBOMB_NONE;
			pVehicle->m_nBombTimer = 500;
			pVehicle->m_pBlowUpEntity = pVehicle->m_pBombRigger;
			if(pVehicle->m_pBlowUpEntity)
				pVehicle->m_pBlowUpEntity->RegisterReference(&pVehicle->m_pBlowUpEntity);
		}
	}
}
