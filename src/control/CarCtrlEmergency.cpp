#include "common.h"

#include "CarCtrl.h"

#include "Accident.h"
#include "Automobile.h"
#include "CarAI.h"
#include "ModelIndices.h"
#include "PathFind.h"
#include "Ped.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Timer.h"
#include "Streaming.h"
#include "Vehicle.h"
#include "Fire.h"
#include "World.h"

#define INFINITE_Z 1000000000.0f

static void
SendAmbulanceTo(CAccident* pNearestAccident)
{
	CStreaming::RequestModel(MI_AMBULAN, STREAMFLAGS_DEPENDENCY);
	CStreaming::RequestModel(MI_MEDIC, STREAMFLAGS_DONT_REMOVE);
	if (CStreaming::HasModelLoaded(MI_AMBULAN) && CStreaming::HasModelLoaded(MI_MEDIC)){
		if (CCarCtrl::GenerateOneEmergencyServicesCar(MI_AMBULAN, pNearestAccident->m_pVictim->GetPosition()))
			CCarCtrl::LastTimeAmbulanceCreated = CTimer::GetTimeInMilliseconds();
	}
}

static void
GenerateAmbulanceFor(CAccident* pNearestAccident)
{
	if (CCarCtrl::CountCarsOfType(MI_AMBULAN) < 2 && CTimer::GetTimeInMilliseconds() > CCarCtrl::LastTimeAmbulanceCreated + 30000){
		SendAmbulanceTo(pNearestAccident);
	}
}

static void
GenerateFireTruckFor(CFire* pNearestFire)
{
	if (CCarCtrl::CountCarsOfType(MI_FIRETRUCK) < 2 && CTimer::GetTimeInMilliseconds() > CCarCtrl::LastTimeFireTruckCreated + 35000){
		CStreaming::RequestModel(MI_FIRETRUCK, STREAMFLAGS_DEPENDENCY);
		CStreaming::RequestModel(MI_FIREMAN, STREAMFLAGS_DONT_REMOVE);
		if (CStreaming::HasModelLoaded(MI_FIRETRUCK) && CStreaming::HasModelLoaded(MI_FIREMAN)){
			if (CCarCtrl::GenerateOneEmergencyServicesCar(MI_FIRETRUCK, pNearestFire->m_vecPos))
				CCarCtrl::LastTimeFireTruckCreated = CTimer::GetTimeInMilliseconds();
		}
	}
}

static void
AllowRemovingModel(int32 vehicleModel, int32 occupantModel)
{
	if (CStreaming::HasModelLoaded(vehicleModel))
		CStreaming::SetModelIsDeletable(occupantModel);
}

static void
GenerateAmbulanceIfNeeded(void)
{
	if (gAccidentManager.CountActiveAccidents() < 2){
		AllowRemovingModel(MI_AMBULAN, MI_MEDIC);
	}else{
		float distance = 30.0f;
		CAccident* pNearestAccident = gAccidentManager.FindNearestAccident(FindPlayerCoors(), &distance);
		if (pNearestAccident){
			GenerateAmbulanceFor(pNearestAccident);
		}
	}
}

static void
GenerateFireTruckForNearestFire(void)
{
	float distance = 30.0f;
	CFire* pNearestFire = gFireManager.FindNearestFire(FindPlayerCoors(), &distance);
	if (pNearestFire) {
		GenerateFireTruckFor(pNearestFire);
	}
}

void CCarCtrl::GenerateEmergencyServicesCar(void)
{
	if (FindPlayerPed()->m_pWanted->GetWantedLevel() > 3)
		return;
	if (NumFiretrucksOnDuty + NumAmbulancesOnDuty + NumParkedCars + NumMissionCars +
		NumLawEnforcerCars + NumRandomCars > MaxNumberOfCarsInUse)
		return;
	if (NumAmbulancesOnDuty == 0){
		GenerateAmbulanceIfNeeded();
	}
	if (NumFiretrucksOnDuty == 0){
		if (gFireManager.GetTotalActiveFires() < 3){
			AllowRemovingModel(MI_FIRETRUCK, MI_FIREMAN);
		}else{
			GenerateFireTruckForNearestFire();
		}
	}
}

static void
PutFireTruckOnDuty(CAutomobile* pVehicle)
{
	pVehicle->bIsFireTruckOnDuty = true;
	++CCarCtrl::NumFiretrucksOnDuty;
	CCarAI::AddFiretruckOccupants(pVehicle);
}

static void
PutOnDutyWithOccupants(CAutomobile* pVehicle, uint32 mi)
{
	switch (mi){
	case MI_FIRETRUCK:
		PutFireTruckOnDuty(pVehicle);
		break;
	case MI_AMBULAN:
		pVehicle->bIsAmbulanceOnDuty = true;
		++CCarCtrl::NumAmbulancesOnDuty;
		CCarAI::AddAmbulanceOccupants(pVehicle);
		break;
	}
}

static void
CheckSpawnPlaceIsFree(const CVector& spawnPos, bool& created)
{
	int16 colliding[2];
	CWorld::FindObjectsKindaColliding(spawnPos, { 10.0f, true, colliding, 2, nil }, { false, true, true, false, false });
	if (colliding[0] == 0)
		created = true;
}

static float
FindNearestGround(const CVector &spawnPos)
{
	float groundZ = INFINITE_Z;
	CColPoint colPoint;
	CEntity* pEntity;
	if (CWorld::ProcessVerticalLine(spawnPos, 1000.0f, { &colPoint, &pEntity, true, false, false, false, true, false }, nil))
		groundZ = colPoint.point.z;
	if (CWorld::ProcessVerticalLine(spawnPos, -1000.0f, { &colPoint, &pEntity, true, false, false, false, true, false }, nil) &&
	  ABS(colPoint.point.z - spawnPos.z) < ABS(groundZ - spawnPos.z))
		groundZ = colPoint.point.z;
	return groundZ;
}

bool CCarCtrl::GenerateOneEmergencyServicesCar(uint32 mi, CVector vecPos)
{
	CVector pPlayerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	bool created = false;
	int attempts = 0;
	CVector spawnPos;
	int curNode, nextNode;
	float posBetweenNodes;
	while (!created && attempts < 5){
		if (ThePaths.NewGenerateCarCreationCoors({ pPlayerPos.x, pPlayerPos.y, 0.707f, 0.707f,
		  120.0f, -1.0f, true }, { &spawnPos, &curNode, &nextNode, &posBetweenNodes }, false)){
			CheckSpawnPlaceIsFree(spawnPos, created);
		}
		attempts += 1;
	}
	if (attempts >= 5)
		return false;
	CAutomobile* pVehicle = new CAutomobile(mi, RANDOM_VEHICLE);
	pVehicle->AutoPilot.m_vecDestinationCoors = vecPos;
	pVehicle->SetPosition(spawnPos);
	pVehicle->AutoPilot.m_nCarMission = (JoinCarWithRoadSystemGotoCoors(pVehicle, vecPos, false)) ? MISSION_GOTOCOORDS_STRAIGHT : MISSION_GOTOCOORDS;
	pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed = 25;
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	CVector2D direction = vecPos - spawnPos;
	direction.NormaliseSafe();
	pVehicle->GetForward() = CVector(direction.x, direction.y, 0.0f);
	pVehicle->GetRight() = CVector(direction.y, -direction.x, 0.0f);
	pVehicle->GetUp() = CVector(0.0f, 0.0f, 1.0f);
	spawnPos.z = posBetweenNodes * ThePaths.m_pathNodes[curNode].GetZ() + (1.0f - posBetweenNodes) * ThePaths.m_pathNodes[nextNode].GetZ();
	float groundZ = FindNearestGround(spawnPos);
	if (groundZ == INFINITE_Z) {
		delete pVehicle;
		return false;
	}
	spawnPos.z = groundZ + pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
	pVehicle->SetPosition(spawnPos);
	pVehicle->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	pVehicle->SetStatus(STATUS_PHYSICS);
	PutOnDutyWithOccupants(pVehicle, mi);
	pVehicle->m_bSirenOrAlarm = true;
	CWorld::Add(pVehicle);
	printf("CREATED EMERGENCY VEHICLE\n");
	return true;
}
