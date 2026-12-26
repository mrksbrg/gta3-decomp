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

void
CWorld::RemoveEntityInsteadOfProcessingIt(CEntity *ent)
{
	if(ent->IsPed()) {
		if(FindPlayerPed() == ent)
			Remove(ent);
		else
			CPopulation::RemovePed((CPed *)ent);
	} else {
		Remove(ent);
		delete ent;
	}
}

static void
ReturnOrRemoveFallenPed(CPed *ped)
{
	if(ped->GetPosition().z < MAP_Z_LOW_LIMIT) {
		if(ped->CharCreatedBy != RANDOM_CHAR || ped->IsPlayer()) {
			int closestNode = ThePaths.FindNodeClosestToCoors(ped->GetPosition(), PATH_PED,
			                                                  999999.9f, false, false);
			CVector newPos = ThePaths.m_pathNodes[closestNode].GetPosition();
			newPos.z += 2.0f;
			ped->Teleport(newPos);
			ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		} else {
			CPopulation::RemovePed(ped);
		}
	}
}

void
CWorld::RemoveFallenPeds(void)
{
	int poolSize = CPools::GetPedPool()->GetSize();
	for(int poolIndex = poolSize - 1; poolIndex >= 0; poolIndex--) {
		CPed *ped = CPools::GetPedPool()->GetSlot(poolIndex);
		if(ped) {
			ReturnOrRemoveFallenPed(ped);
		}
	}
}

static bool
MustCarBeKept(CVehicle *veh)
{
	return veh->VehicleCreatedBy == MISSION_VEHICLE || veh == FindPlayerVehicle() ||
		(veh->pDriver && veh->pDriver->IsPlayer());
}

static void
ReturnFallenCar(int poolIndex)
{
	CVehicle *veh = CPools::GetVehiclePool()->GetSlot(poolIndex);
	if(veh) {
		if(veh->GetPosition().z < MAP_Z_LOW_LIMIT) {
			if(MustCarBeKept(veh)) {
				int closestNode = ThePaths.FindNodeClosestToCoors(veh->GetPosition(), PATH_CAR,
				                                                  999999.9f, false, false);
				CVector newPos = ThePaths.m_pathNodes[closestNode].GetPosition();
				newPos.z += 3.0f;
				veh->Teleport(newPos);
				veh->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			} else if(veh->VehicleCreatedBy == RANDOM_VEHICLE ||
			          veh->VehicleCreatedBy == PARKED_VEHICLE) {
				CWorld::Remove(veh);
				delete veh;
			}
		}
	}
}

void
CWorld::RemoveFallenCars(void)
{
	int poolSize = CPools::GetVehiclePool()->GetSize();
	for(int poolIndex = poolSize - 1; poolIndex >= 0; poolIndex--) {
		ReturnFallenCar(poolIndex);
	}
}

static bool
IsObjectAnimated(CCutsceneObject *csObj)
{
	return csObj->m_rwObject && RwObjectGetType(csObj->m_rwObject) == rpCLUMP &&
		RpAnimBlendClumpGetFirstAssociation(csObj->GetClump());
}

static void
ProcessCutsceneObjects()
{
	for(int i = 0; i < NUMCUTSCENEOBJECTS; i++) {
		CCutsceneObject *csObj = CCutsceneMgr::GetCutsceneObject(i);
		if(csObj && csObj->m_entryInfoList.first) {
			if(IsObjectAnimated(csObj)) {
				RpAnimBlendClumpUpdateAnimations(csObj->GetClump(),
				                                 csObj->IsObject()
				                                              ? CTimer::GetTimeStepNonClippedInSeconds()
				                                              : CTimer::GetTimeStepInSeconds());
			}
			csObj->ProcessControl();
			csObj->ProcessCollision();
			csObj->GetMatrix().UpdateRW();
			csObj->UpdateRwFrame();
		}
	}
}

static void
ProcessPedInVehicle(CPed *movingPed)
{
	switch(movingPed->m_nPedState) {
	case PED_ENTER_CAR:
	case PED_CARJACK: movingPed->EnterCar(); break;
	case PED_DRAG_FROM_CAR: movingPed->BeingDraggedFromCar(); break;
	case PED_EXIT_CAR: movingPed->ExitCar(); break;
	case PED_ARRESTED:
		if(movingPed->m_nLastPedState == PED_DRAG_FROM_CAR) {
			movingPed->BeingDraggedFromCar();
			break;
		}
		// fall through
	default: movingPed->SetPedPositionInCar(); break;
	}
}

static bool
IsPedWithVehicle(CPed *movingPed)
{
	return movingPed->bInVehicle && movingPed->m_nPedState != PED_EXIT_TRAIN ||
		movingPed->EnteringCar();
}

static void
PlacePedInVehicle(CPed *movingPed)
{
	if(IsPedWithVehicle(movingPed)) {
		CVehicle *movingCar = movingPed->m_pMyVehicle;
		if(movingCar) {
			if(movingCar->IsTrain()) {
				movingPed->SetPedPositionInTrain();
			} else {
				ProcessPedInVehicle(movingPed);
			}
			movingPed->GetMatrix().UpdateRW();
			movingPed->UpdateRwFrame();
		} else {
			movingPed->bInVehicle = false;
			movingPed->QuitEnteringCar();
		}
	}
}

static void
ProcessPedsInVehicles(CPtrList &movingList)
{
	for(CPtrNode *node = movingList.first; node; node = node->next) {
		CPed *movingPed = (CPed *)node->item;
		if(movingPed->IsPed()) {
			PlacePedInVehicle(movingPed);
		}
	}
}

static void
ProcessControlOfEntity(CPhysical *movingEnt)
{
	if(movingEnt->bRemoveFromWorld) {
		CWorld::RemoveEntityInsteadOfProcessingIt(movingEnt);
	} else {
		movingEnt->ProcessControl();
		if(movingEnt->GetIsStatic()) { movingEnt->RemoveFromMovingList(); }
	}
}

static void
ShiftOrStopEntity(CPtrNode *node)
{
	CPhysical *movingEnt = (CPhysical *)node->item;
	if(!movingEnt->bIsInSafePosition) {
		movingEnt->ProcessShift();
		movingEnt->GetMatrix().UpdateRW();
		movingEnt->UpdateRwFrame();
		if(!movingEnt->bIsInSafePosition) {
			movingEnt->bIsStuck = true;
			if(movingEnt->GetStatus() == STATUS_PLAYER) {
				printf("STUCK: Final Step: Player Entity %d Is Stuck\n", movingEnt->GetModelIndex());
				movingEnt->m_vecMoveSpeed *= 0.3f;
				movingEnt->ApplyMoveSpeed();
				movingEnt->ApplyTurnSpeed();
			}
		}
	}
}

static void
CollideAgainOrMarkStuck(CEntity *movingEnt)
{
	if(!movingEnt->bIsInSafePosition) {
		movingEnt->bIsStuck = true;
		movingEnt->ProcessCollision();
		movingEnt->GetMatrix().UpdateRW();
		movingEnt->UpdateRwFrame();
		if(!movingEnt->bIsInSafePosition) { movingEnt->bIsStuck = true; }
	}
}

static void
ShiftOrMarkStuck(CPtrNode *node)
{
	CEntity *movingEnt = (CEntity *)node->item;
	if(!movingEnt->bIsInSafePosition) {
		movingEnt->ProcessShift();
		movingEnt->GetMatrix().UpdateRW();
		movingEnt->UpdateRwFrame();
		if(!movingEnt->bIsInSafePosition) { movingEnt->bIsStuck = true; }
	}
}

static void
CollideIfNotSafe(CEntity *movingEnt)
{
	if(!movingEnt->bIsInSafePosition) {
		movingEnt->ProcessCollision();
		movingEnt->GetMatrix().UpdateRW();
		movingEnt->UpdateRwFrame();
	}
}

static void
PlaceEntitiesOfReplay(CPtrList &list)
{
	for(CPtrNode *node = list.first; node; node = node->next) {
		CEntity *movingEnt = (CEntity *)node->item;
		movingEnt->bIsInSafePosition = true;
		movingEnt->GetMatrix().UpdateRW();
		movingEnt->UpdateRwFrame();
	}
}

static void
CollideFourTimes(CPtrList &list)
{
	for(int i = 0; i < 4; i++) {
		for(CPtrNode *node = list.first; node; node = node->next) {
			CEntity *movingEnt = (CEntity *)node->item;
			CollideIfNotSafe(movingEnt);
		}
	}
}

static void
ProcessPostponedEntities(CPtrList &list)
{
	CWorld::bForceProcessControl = true;
	for(CPtrNode *node = list.first; node; node = node->next) {
		CPhysical *movingEnt = (CPhysical *)node->item;
		if(movingEnt->bWasPostponed) {
			ProcessControlOfEntity(movingEnt);
		}
	}
	CWorld::bForceProcessControl = false;
}

static void
CollideOnce(CPtrList &list)
{
	CWorld::bNoMoreCollisionTorque = false;
	for(CPtrNode *node = list.first; node; node = node->next) {
		CEntity *movingEnt = (CEntity *)node->item;
		CollideIfNotSafe(movingEnt);
	}
}

static void
ShiftEntities(CPtrList &list)
{
	CWorld::bSecondShift = false;
	for(CPtrNode *node = list.first; node; node = node->next) {
		ShiftOrMarkStuck(node);
	}
	CWorld::bSecondShift = true;
	for(CPtrNode *node = list.first; node; node = node->next) {
		ShiftOrStopEntity(node);
	}
}

static void
CollideAgainOrMarkEntitiesStuck(CPtrList &list)
{
	for(CPtrNode *node = list.first; node; node = node->next) {
		CEntity *movingEnt = (CEntity *)node->item;
		CollideAgainOrMarkStuck(movingEnt);
	}
}

static void
ProcessControlOfEntities(CPtrList &list)
{
	for(CPtrNode *node = list.first; node; node = node->next) {
		CPhysical *movingEnt = (CPhysical *)node->item;
		ProcessControlOfEntity(movingEnt);
	}
}

static bool
HasClump(CEntity *movingEnt)
{
	return !movingEnt->bRemoveFromWorld && movingEnt->m_rwObject && RwObjectGetType(movingEnt->m_rwObject) == rpCLUMP;
}

static void
UpdateAnimations(CEntity *movingEnt)
{
	RpAnimBlendClumpUpdateAnimations(movingEnt->GetClump(),
	                                 movingEnt->IsObject()
	                                              ? CTimer::GetTimeStepNonClippedInSeconds()
	                                              : CTimer::GetTimeStepInSeconds());
}

static void
UpdateAnimationsOfEntities(CPtrList &list)
{
	for(CPtrNode *node = list.first; node; node = node->next) {
		CEntity *movingEnt = (CEntity *)node->item;
#ifdef FIX_BUGS // from VC
		if(HasClump(movingEnt) &&
#else
		if(movingEnt->m_rwObject && RwObjectGetType(movingEnt->m_rwObject) == rpCLUMP &&
#endif
		   RpAnimBlendClumpGetFirstAssociation(movingEnt->GetClump())) {
			UpdateAnimations(movingEnt);
		}
	}
}

void
CWorld::Process(void)
{
	if(!(CTimer::GetFrameCounter() & 63)) CReferences::PruneAllReferencesInWorld();

	if(bProcessCutsceneOnly) {
		ProcessCutsceneObjects();
		CRecordDataForChase::ProcessControlCars();
		CRecordDataForChase::SaveOrRetrieveCarPositions();
	} else {
		UpdateAnimationsOfEntities(ms_listMovingEntityPtrs);
		ProcessControlOfEntities(ms_listMovingEntityPtrs);
		ProcessPostponedEntities(ms_listMovingEntityPtrs);
		if(CReplay::IsPlayingBack()) {
			PlaceEntitiesOfReplay(ms_listMovingEntityPtrs);
		} else {
			CollideOnce(ms_listMovingEntityPtrs);
			bNoMoreCollisionTorque = true;
			CollideFourTimes(ms_listMovingEntityPtrs);
			CollideAgainOrMarkEntitiesStuck(ms_listMovingEntityPtrs);
			ShiftEntities(ms_listMovingEntityPtrs);
		}
		ProcessPedsInVehicles(ms_listMovingEntityPtrs);
		CMessages::Process();
		Players[PlayerInFocus].Process();
		CRecordDataForChase::SaveOrRetrieveCarPositions();
		if((CTimer::GetFrameCounter() & 7) == 1) {
			RemoveFallenPeds();
		} else if((CTimer::GetFrameCounter() & 7) == 5) {
			RemoveFallenCars();
		}
	}
}
