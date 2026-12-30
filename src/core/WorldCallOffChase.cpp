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

// what a value may be
struct CRange
{
	float min;
	float max;
};

static bool
IsBetween(float value, const CRange &range)
{
	return value > range.min && value < range.max;
}

struct CChaseArea
{
	float x1;
	float y1;
	float x2;
	float y2;
};

static bool
IsInArea(const CVector &position, const CChaseArea &area)
{
	return IsBetween(position.x, { area.x1, area.x2 }) && IsBetween(position.y, { area.y1, area.y2 });
}

void
CWorld::CallOffChaseForArea(float x1, float y1, float x2, float y2)
{
	AdvanceCurrentScanCode();
	float fStartX = x1 - 10.0f;
	float fStartY = y1 - 10.0f;
	float fEndX = x2 + 10.0f;
	float fEndY = y2 + 10.0f;
	const int32 nStartX = Max(GetSectorIndexX(fStartX), 0);
	const int32 nStartY = Max(GetSectorIndexY(fStartY), 0);
	const int32 nEndX = Min(GetSectorIndexX(fEndX), NUMSECTORS_X - 1);
	const int32 nEndY = Min(GetSectorIndexY(fEndY), NUMSECTORS_Y - 1);
	for(int32 y = nStartY; y <= nEndY; y++) {
		for(int32 x = nStartX; x <= nEndX; x++) {
			CSector *pSector = GetSector(x, y);
			CallOffChaseForAreaSectorListVehicles(pSector->m_lists[ENTITYLIST_VEHICLES],
			                                      { x1, y1, x2, y2 }, { fStartX, fStartY, fEndX, fEndY });
			CallOffChaseForAreaSectorListVehicles(pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP],
			                                      { x1, y1, x2, y2 }, { fStartX, fStartY, fEndX, fEndY });
			CallOffChaseForAreaSectorListPeds(pSector->m_lists[ENTITYLIST_PEDS], { x1, y1, x2, y2 });
			CallOffChaseForAreaSectorListPeds(pSector->m_lists[ENTITYLIST_PEDS_OVERLAP], { x1, y1, x2, y2 });
		}
	}
}

static void
StopVehicleAtArea(CVehicle *pVehicle, const CChaseArea &area)
{
	if(pVehicle->GetPosition().x <= (area.x1 + area.x2) * 0.5f)
		pVehicle->m_vecMoveSpeed.x = Min(pVehicle->m_vecMoveSpeed.x, 0.0f);
	else
		pVehicle->m_vecMoveSpeed.x = Max(pVehicle->m_vecMoveSpeed.x, 0.0f);
	if(pVehicle->GetPosition().y <= (area.y1 + area.y2) * 0.5f)
		pVehicle->m_vecMoveSpeed.y = Min(pVehicle->m_vecMoveSpeed.y, 0.0f);
	else
		pVehicle->m_vecMoveSpeed.y = Max(pVehicle->m_vecMoveSpeed.y, 0.0f);
}

static bool
IsChaseMission(uint8 carMission)
{
	return carMission == MISSION_RAMPLAYER_FARAWAY || carMission == MISSION_RAMPLAYER_CLOSE ||
	       carMission == MISSION_BLOCKPLAYER_FARAWAY || carMission == MISSION_BLOCKPLAYER_CLOSE;
}

static bool
OverlapsRange(float value, float fRadius, float min, float max)
{
	return value + fRadius > min && value - fRadius < max;
}

static bool
IsPoliceCarInChase(uint8 carMission, CVehicle *pVehicle)
{
	return pVehicle->bIsLawEnforcer &&
		IsChaseMission(carMission);
}

static void
CallOffChaseOfVehicle(CVehicle *pVehicle, const CChaseArea &area)
{
	pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
	CColModel *pColModel = pVehicle->GetColModel();
	bool bInsideSphere = false;
	for(int32 i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = pVehicle->GetMatrix() * pColModel->spheres[i].center;
		float fRadius = pColModel->spheres[i].radius;
		if(OverlapsRange(pos.x, fRadius, area.x1, area.x2) && OverlapsRange(pos.y, fRadius, area.y1, area.y2))
			bInsideSphere = true;
		// Maybe break the loop when bInsideSphere is set to true?
	}
	if(bInsideSphere)
		StopVehicleAtArea(pVehicle, area);
}

static bool
IsChasingInArea(CVehicle *pVehicle, const CVector &vehiclePos, const CChaseArea &searched, uint8 carMission)
{
	return pVehicle != FindPlayerVehicle() && IsInArea(vehiclePos, searched) &&
		IsPoliceCarInChase(carMission, pVehicle);
}

void
CWorld::CallOffChaseForAreaSectorListVehicles(CPtrList &list, const CChaseArea &area, const CChaseArea &searched)
{
	for(CPtrNode *pNode = list.first; pNode; pNode = pNode->next) {
		CVehicle *pVehicle = (CVehicle *)pNode->item;
		if(pVehicle->m_scanCode != GetCurrentScanCode()) {
			pVehicle->m_scanCode = GetCurrentScanCode();
			const CVector &vehiclePos = pVehicle->GetPosition();
			uint8 carMission = pVehicle->AutoPilot.m_nCarMission;
			if(IsChasingInArea(pVehicle, vehiclePos, searched, carMission)) {
				CallOffChaseOfVehicle(pVehicle, area);
			}
		}
	}
}

static void
StopChaseOfPed(CPed *pPed)
{
	if(pPed->IsPedInControl()) {
		if(pPed->m_nPedType == PEDTYPE_COP)
			((CCopPed *)pPed)->ClearPursuit();
		else
			pPed->SetIdle();
		pPed->SetObjective(OBJECTIVE_NONE);
	} else {
		pPed->m_prevObjective = OBJECTIVE_NONE;
		pPed->m_nLastPedState = PED_IDLE;
	}
}

static bool
IsPedChasingPlayer(CPed *pPed)
{
	return (pPed->m_pedInObjective == FindPlayerPed() ||
		pPed->m_carInObjective && pPed->m_carInObjective == FindPlayerVehicle()) &&
		pPed->m_nPedState != PED_DEAD && pPed->m_nPedState != PED_DIE &&
		(pPed->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT ||
		pPed->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER ||
		pPed->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS);
}

static bool
IsNotWithPlayer(CPed *pPed)
{
	return pPed != FindPlayerPed() && pPed->m_leader != FindPlayerPed();
}

static bool
IsChasingPlayerInArea(CPed *pPed, const CVector &pedPos, const CChaseArea &area)
{
	return IsNotWithPlayer(pPed) && IsInArea(pedPos, area) &&
		IsPedChasingPlayer(pPed);
}

void
CWorld::CallOffChaseForAreaSectorListPeds(CPtrList &list, const CChaseArea &area)
{
	for(CPtrNode *pNode = list.first; pNode; pNode = pNode->next) {
		CPed *pPed = (CPed *)pNode->item;
		const CVector &pedPos = pPed->GetPosition();
		if(pPed->m_scanCode != GetCurrentScanCode()) {
			pPed->m_scanCode = GetCurrentScanCode();
			if(IsChasingPlayerInArea(pPed, pedPos, area)) {
				StopChaseOfPed(pPed);
			}
		}
	}
}
