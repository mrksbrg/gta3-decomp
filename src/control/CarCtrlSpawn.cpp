#include "common.h"

#include "CarCtrl.h"

#include "Automobile.h"
#include "Camera.h"
#include "CarAI.h"
#include "CarGen.h"
#include "Curves.h"
#include "CutsceneMgr.h"
#include "General.h"
#include "IniFile.h"
#include "ModelIndices.h"
#include "PathFind.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Timer.h"
#include "VisibilityPlugins.h"
#include "Vehicle.h"
#include "World.h"
#include "Zones.h"

#define INFINITE_Z 1000000000.0f

static void
GenerateCarsForThisFrame(void)
{
	if (CCarCtrl::CountDownToCarsAtStart == 0){
		CCarCtrl::GenerateOneRandomCar();
	}
	else if (--CCarCtrl::CountDownToCarsAtStart == 0) {
		for (int i = 0; i < 50; i++)
			CCarCtrl::GenerateOneRandomCar();
		CTheCarGenerators::GenerateEvenIfPlayerIsCloseCounter = 20;
	}
}

void
CCarCtrl::GenerateRandomCars()
{
	if (CCutsceneMgr::IsRunning())
		return;
	if (NumRandomCars < 30){
		GenerateCarsForThisFrame();
	}
	/* Approximately once per 4 seconds. */
	if ((CTimer::GetTimeInMilliseconds() & 0xFFFFF000) != (CTimer::GetPreviousTimeInMilliseconds() & 0xFFFFF000))
		GenerateEmergencyServicesCar();
}

static bool
ShouldSpawnPoliceCar(CWanted* pWanted)
{
	/* Last pWanted->GetWantedLevel() > 1 is unnecessary but I added it for better readability. */
	/* Wouldn't be surprised it was there originally but was optimized out. */
	return pWanted->GetWantedLevel() > 1 && CCarCtrl::NumLawEnforcerCars < pWanted->m_MaximumLawEnforcerVehicles &&
		pWanted->m_CurrentCops < pWanted->m_MaxCops && (
			pWanted->GetWantedLevel() > 3 ||
			pWanted->GetWantedLevel() > 2 && CTimer::GetTimeInMilliseconds() > CCarCtrl::LastTimeLawEnforcerCreated + 5000 ||
			pWanted->GetWantedLevel() > 1 && CTimer::GetTimeInMilliseconds() > CCarCtrl::LastTimeLawEnforcerCreated + 8000);
}

static void
ChooseCruiseSpeed(CAutomobile* pVehicle, int carClass)
{
	pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(9, 14);
	if (carClass == CCarCtrl::EXEC)
		pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(12, 18);
	else if (carClass == CCarCtrl::POOR || carClass == CCarCtrl::SPECIAL)
		pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(7, 10);
}

static void
StartCruising(CAutomobile* pVehicle)
{
	pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;
	pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
}

static void
SetUpCruisingCar(CAutomobile* pVehicle, int carClass)
{
	ChooseCruiseSpeed(pVehicle, carClass);
	CVehicleModelInfo* pVehicleInfo = pVehicle->GetModelInfo();
	if (pVehicleInfo->GetColModel()->boundingBox.max.y - pVehicle->GetModelInfo()->GetColModel()->boundingBox.min.y > 10.0f || carClass == CCarCtrl::BIG) {
		pVehicle->AutoPilot.m_nCruiseSpeed *= 3;
		pVehicle->AutoPilot.m_nCruiseSpeed /= 4;
	}
	StartCruising(pVehicle);
}

static bool
IsNewCarBadlyPlaced(CVehicle* pVehicle, const CVector& vecTargetPos)
{
	if (!pVehicle->GetIsOnScreen())
		/* Too far away cars that are not visible aren't needed. */
		return (vecTargetPos - pVehicle->GetPosition()).Magnitude2D() > 50.0f;
	return (vecTargetPos - pVehicle->GetPosition()).Magnitude2D() > TheCamera.GenerationDistMultiplier * 130.0f ||
		(vecTargetPos - pVehicle->GetPosition()).Magnitude2D() < TheCamera.GenerationDistMultiplier * 110.0f ||
		(TheCamera.GetPosition() - pVehicle->GetPosition()).Magnitude2D() < 90.0f * TheCamera.GenerationDistMultiplier;
}

static float
FindGroundZForCar(const CVector& finalPosition)
{
	float groundZ = INFINITE_Z;
	CColPoint colPoint;
	CEntity* pEntity;
	if (CWorld::ProcessVerticalLine(finalPosition, 1000.0f, colPoint, pEntity, true, false, false, false, true, false, nil))
		groundZ = colPoint.point.z;
	if (CWorld::ProcessVerticalLine(finalPosition, -1000.0f, colPoint, pEntity, true, false, false, false, true, false, nil)){
		if (ABS(colPoint.point.z - finalPosition.z) < ABS(groundZ - finalPosition.z))
			groundZ = colPoint.point.z;
	}
	return groundZ;
}

struct SpawnArea
{
	float frontX, frontY;
	float preferredDistance, angleLimit;
	bool invertAngleLimitTest;
	bool testForCollision;
};

static void
AimSpawnAreaWithCamera(SpawnArea& area)
{
	area.testForCollision = true;
	area.frontX = TheCamera.CamFrontXNorm;
	area.frontY = TheCamera.CamFrontYNorm;
	switch (CTimer::GetFrameCounter() & 1) {
	case 0:
		/* Spawn a vehicle relatively far away from player. */
		/* Forward to his current direction (camera direction). */
		area.angleLimit = 0.707f; /* 45 degrees */
		area.invertAngleLimitTest = true;
		area.preferredDistance = 120.0f * TheCamera.GenerationDistMultiplier;
		break;
	case 1:
		/* Spawn a vehicle close to player to his side. */
		/* Kinda not within camera angle. */
		area.angleLimit = 0.707f; /* 45 degrees */
		area.invertAngleLimitTest = false;
		area.preferredDistance = 40.0f;
		break;
	}
}

static void
SetNarrowSpawnAreaAhead(SpawnArea& area)
{
	/* Spawn a vehicle in a very narrow gap in front of a player */
	area.angleLimit = 0.85f; /* approx 30 degrees */
	area.invertAngleLimitTest = true;
	area.preferredDistance = 120.0f * TheCamera.GenerationDistMultiplier;
}

static void
SetSpawnAreaAhead(SpawnArea& area)
{
	/* Spawn a vehicle relatively far away from player. */
	/* Forward to his current direction (camera direction). */
	area.angleLimit = 0.707f; /* 45 degrees */
	area.invertAngleLimitTest = true;
	area.preferredDistance = 120.0f * TheCamera.GenerationDistMultiplier;
}

static void
SetSpawnAreaAside(SpawnArea& area)
{
	/* Spawn a vehicle close to player to his side. */
	/* Kinda not within camera angle. */
	area.angleLimit = 0.707f; /* 45 degrees */
	area.invertAngleLimitTest = false;
	area.preferredDistance = 40.0f;
}

static void
AimSpawnAreaWithVehicle(SpawnArea& area, const CVector2D& vecPlayerVehicleSpeed, float fPlayerVehicleSpeed)
{
	area.frontX = vecPlayerVehicleSpeed.x / fPlayerVehicleSpeed;
	area.frontY = vecPlayerVehicleSpeed.y / fPlayerVehicleSpeed;
	area.testForCollision = false;
}

static void
SetSpawnAreaForFastVehicle(SpawnArea& area)
{
	switch (CTimer::GetFrameCounter() & 3) {
	case 0:
	case 1:
		SetNarrowSpawnAreaAhead(area);
		break;
	case 2:
		SetSpawnAreaAhead(area);
		break;
	case 3:
		SetSpawnAreaAside(area);
		break;
	}
}

static void
SetSpawnAreaForSlowVehicle(SpawnArea& area)
{
	switch (CTimer::GetFrameCounter() & 3) {
	case 0:
		SetNarrowSpawnAreaAhead(area);
		break;
	case 1:
		SetSpawnAreaAhead(area);
		break;
	case 2:
	case 3:
		SetSpawnAreaAside(area);
		break;
	}
}

static SpawnArea
ChooseSpawnArea(CVehicle* pPlayerVehicle)
{
	SpawnArea area;
	CVector2D vecPlayerVehicleSpeed;
	float fPlayerVehicleSpeed;
	if (pPlayerVehicle) {
		vecPlayerVehicleSpeed = FindPlayerVehicle()->GetMoveSpeed();
		fPlayerVehicleSpeed = vecPlayerVehicleSpeed.Magnitude();
	}
	if (TheCamera.GetForward().z < -0.9f){
		/* Player uses topdown camera. */
		/* Spawn essentially anywhere. */
		area.frontX = area.frontY = 0.707f; /* 45 degrees */
		area.angleLimit = -1.0f;
		area.invertAngleLimitTest = true;
		area.preferredDistance = 40.0f;
		/* BUG: testForCollision not initialized in original game. */
		area.testForCollision = false;
	}else if (!pPlayerVehicle){
		/* Player is not in vehicle. */
		AimSpawnAreaWithCamera(area);
	}else if (fPlayerVehicleSpeed > 0.4f){ /* 72 km/h */
		/* Player is moving fast in vehicle */
		/* Prefer spawning vehicles very far away from him. */
		AimSpawnAreaWithVehicle(area, vecPlayerVehicleSpeed, fPlayerVehicleSpeed);
		SetSpawnAreaForFastVehicle(area);
	}else if (fPlayerVehicleSpeed > 0.1f){ /* 18 km/h */
		/* Player is moving moderately fast in vehicle */
		/* Spawn more vehicles to player's side. */
		AimSpawnAreaWithVehicle(area, vecPlayerVehicleSpeed, fPlayerVehicleSpeed);
		SetSpawnAreaForSlowVehicle(area);
	}else{
		/* Player is in vehicle but moving very slow. */
		/* Then use camera direction instead of vehicle direction. */
		AimSpawnAreaWithCamera(area);
	}
	return area;
}

static int16
FindConnection(CPathNode* pCurNode, int32 nextNodeId)
{
	int16 idInNode = 0;
	while (idInNode < pCurNode->numLinks &&
		ThePaths.ConnectedNode(idInNode + pCurNode->firstLink) != nextNodeId)
		idInNode++;
	return ThePaths.m_carPathConnections[idInNode + pCurNode->firstLink];
}

static float
FitCarBetweenNodes(CAutomobile* pVehicle, float distanceBetweenNodes, float positionBetweenNodes)
{
	CColBox* boundingBox = &CModelInfo::GetColModel(pVehicle->GetModelIndex())->boundingBox;
	float carLength = 1.0f + (boundingBox->max.y - boundingBox->min.y) / 2;
	/* If car is so long that it doesn't fit between two car nodes, place it directly in the middle. */
	/* Otherwise put it at least in a way that full vehicle length fits between two nodes. */
	if (distanceBetweenNodes / 2 < carLength)
		positionBetweenNodes = 0.5f;
	else
		positionBetweenNodes = Min(1.0f - carLength / distanceBetweenNodes, Max(carLength / distanceBetweenNodes, positionBetweenNodes));
	return positionBetweenNodes;
}

static void
SetCarDirection(CAutomobile* pVehicle, float forwardX, float forwardY)
{
	pVehicle->GetForward() = CVector(forwardX, forwardY, 0.0f);
	pVehicle->GetRight() = CVector(forwardY, -forwardX, 0.0f);
	pVehicle->GetUp() = CVector(0.0f, 0.0f, 1.0f);
}

static void
TurnCarTowardsNode(CAutomobile* pVehicle, const CVector2D& vecBetweenNodes, float distanceBetweenNodes)
{
	float forwardX, forwardY;
	float distBetweenNodes = vecBetweenNodes.Magnitude();
	if (distanceBetweenNodes == 0.0f){
		forwardX = 1.0f;
		forwardY = 0.0f;
	}else{
		forwardX = vecBetweenNodes.x / distBetweenNodes;
		forwardY = vecBetweenNodes.y / distBetweenNodes;
	}
	/* I think the following might be some form of SetRotateZOnly. */
	/* Setting up direction between two car nodes. */
	SetCarDirection(pVehicle, forwardX, forwardY);
}

static void
ChooseLinkToComeFrom(CAutomobile* pVehicle, CPathNode* pCurNode, int32 curNodeId)
{
	int16 nextConnection = pVehicle->AutoPilot.m_nNextPathNodeInfo;
	int16 newLink;
	while (nextConnection == pVehicle->AutoPilot.m_nNextPathNodeInfo){
		newLink = CGeneral::GetRandomNumber() % pCurNode->numLinks;
		nextConnection = ThePaths.m_carPathConnections[newLink + pCurNode->firstLink];
	}
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = nextConnection;
	pVehicle->AutoPilot.m_nCurrentDirection = (ThePaths.ConnectedNode(newLink + pCurNode->firstLink) >= curNodeId) ? 1 : -1;
}

static bool
IsNearOtherObjects(CAutomobile* pVehicle, bool testForCollision)
{
	int16 colliding;
	float radiusToTest = pVehicle->GetModelInfo()->GetColModel()->boundingSphere.radius;
	if (testForCollision){
		CWorld::FindObjectsKindaColliding(pVehicle->GetPosition(), radiusToTest + 20.0f, true, &colliding, 2, nil, false, true, false, false, false);
		if (colliding)
			return true;
	}
	CWorld::FindObjectsKindaColliding(pVehicle->GetPosition(), radiusToTest, true, &colliding, 2, nil, false, true, false, false, false);
	return colliding != 0;
}

static void
SetUpPoliceCar(CAutomobile* pVehicle, int carModel)
{
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pWanted->GetWantedLevel() != 0){
		pVehicle->AutoPilot.m_nCruiseSpeed = CCarAI::FindPoliceCarSpeedForWantedLevel(pVehicle);
		pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed / 2;
		pVehicle->AutoPilot.m_nCarMission = CCarAI::FindPoliceCarMissionForWantedLevel();
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	}else{
		pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(12, 16);
		pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
	}
	if (carModel == MI_FBICAR){
		pVehicle->m_currentColour1 = 0;
		pVehicle->m_currentColour2 = 0;
		/* FBI cars are gray in carcols, but we want them black if they going after player. */
	}
}

static void
TurnOnIceCreamMusic(CAutomobile *pVehicle)
{
	if (pVehicle && pVehicle->GetModelIndex() == MI_MRWHOOP)
		pVehicle->m_bSirenOrAlarm = true;
}

static void
AddCarWithOccupants(CAutomobile *pVehicle, int carClass)
{
	CWorld::Add(pVehicle);
	if (carClass == CCarCtrl::COPS)
		CCarAI::AddPoliceCarOccupants(pVehicle);
	else
		pVehicle->SetUpDriver();
}

static void
MakeSomeDriversReckless(CAutomobile *pVehicle)
{
	if ((CGeneral::GetRandomNumber() & 0x3F) == 0){ /* 1/64 probability */
		pVehicle->SetStatus(STATUS_PHYSICS);
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		pVehicle->AutoPilot.m_nCruiseSpeed += 10;
	}
}

static bool
IsGroundTooFar(float groundZ, const CVector &finalPosition)
{
	return groundZ == INFINITE_Z || ABS(groundZ - finalPosition.z) > 7.0f;
}

static bool
IsCopChasingPlayer(int carClass, CWanted *pWanted)
{
	return carClass == CCarCtrl::COPS && pWanted->GetWantedLevel() >= 1;
}

static bool
IsClosedToCar(int16 lanesOnCurrentRoad, CVehicleModelInfo *pModelInfo)
{
	return lanesOnCurrentRoad == 0 || pModelInfo->m_vehicleType == VEHICLE_TYPE_BIKE;
}

static void
AddCarToTraffic(CAutomobile *pVehicle, int carClass)
{
	AddCarWithOccupants(pVehicle, carClass);
	MakeSomeDriversReckless(pVehicle);
	if (carClass == CCarCtrl::COPS)
		CCarCtrl::LastTimeLawEnforcerCreated = CTimer::GetTimeInMilliseconds();
}

static void
SetFirstRouteNodes(CAutomobile *pVehicle, int32 curNodeId, int32 nextNodeId)
{
	pVehicle->AutoPilot.m_nPrevRouteNode = 0;
	pVehicle->AutoPilot.m_nCurrentRouteNode = curNodeId;
	pVehicle->AutoPilot.m_nNextRouteNode = nextNodeId;
}

static bool
AreAllAllowedCarsInUse()
{
	return CCarCtrl::NumFiretrucksOnDuty + CCarCtrl::NumAmbulancesOnDuty + CCarCtrl::NumParkedCars +
		CCarCtrl::NumMissionCars + CCarCtrl::NumLawEnforcerCars + CCarCtrl::NumRandomCars >= CCarCtrl::MaxNumberOfCarsInUse;
}

static bool
IsMovingAway(const CVector2D &speedDifference, const CVector2D &distance)
{
	return speedDifference.x * distance.x + speedDifference.y * distance.y >= 0.0f;
}

static void
SetPoliceCarOnDuty(CAutomobile *pVehicle)
{
	pVehicle->SetStatus((pVehicle->AutoPilot.m_nCarMission == MISSION_CRUISE) ? STATUS_SIMPLE : STATUS_PHYSICS);
	pVehicle->ChangeLawEnforcerState(1);
}

static void
PutCarOnGround(CAutomobile *pVehicle, CVector &finalPosition, float groundZ)
{
	finalPosition.z = groundZ + pVehicle->GetHeightAboveRoad();
	pVehicle->SetPosition(finalPosition);
}

static void
SetTrafficMultiplier(CPlayerInfo *pPlayer, const CZoneInfo &zone)
{
	pPlayer->m_nTrafficMultiplier = pPlayer->m_fRoadDensity * zone.carDensity;
}

static float
FindHeightBetweenNodes(CPathNode *pCurNode, CPathNode *pNextNode, float positionBetweenNodes)
{
	return positionBetweenNodes * pNextNode->GetZ() +
		(1.0f - positionBetweenNodes) * pCurNode->GetZ();
}

static void
SetUpCarOfClass(CAutomobile *pVehicle, int carClass, int carModel)
{
	switch (carClass) {
	case CCarCtrl::POOR:
	case CCarCtrl::RICH:
	case CCarCtrl::EXEC:
	case CCarCtrl::WORKER:
	case CCarCtrl::SPECIAL:
	case CCarCtrl::BIG:
	case CCarCtrl::TAXI:
	case CCarCtrl::MAFIA:
	case CCarCtrl::TRIAD:
	case CCarCtrl::DIABLO:
	case CCarCtrl::YAKUZA:
	case CCarCtrl::YARDIE:
	case CCarCtrl::COLOMB:
	case CCarCtrl::NINES:
	case CCarCtrl::GANG8:
	case CCarCtrl::GANG9:
	{
		SetUpCruisingCar(pVehicle, carClass);
		break;
	}
	case CCarCtrl::COPS:
		SetUpPoliceCar(pVehicle, carModel);
	default:
		break;
	}
}

void
CCarCtrl::GenerateOneRandomCar()
{
	static int32 unk = 0;
	CPlayerInfo* pPlayer = &CWorld::Players[CWorld::PlayerInFocus];
	CVector vecTargetPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	CVector2D vecPlayerSpeed = FindPlayerSpeed();
	CZoneInfo zone;
	CTheZones::GetZoneInfoForTimeOfDay(&vecTargetPos, &zone);
	SetTrafficMultiplier(pPlayer, zone);
	if (NumRandomCars >= pPlayer->m_nTrafficMultiplier * CarDensityMultiplier * CIniFile::CarNumberMultiplier)
		return;
	if (AreAllAllowedCarsInUse())
		return;
	CWanted* pWanted = pPlayer->m_pPed->m_pWanted;
	int carClass;
	int carModel;
	if (ShouldSpawnPoliceCar(pWanted)) {
		carClass = COPS;
		carModel = ChoosePoliceCarModel();
	}else{
		carModel = ChooseModel(&zone, &vecTargetPos, &carClass);
		if (IsCopChasingPlayer(carClass, pWanted))
			/* All cop spawns with wanted level are handled by condition above. */
			/* In particular it means that cop cars never spawn if player has wanted level of 1. */
			return;
	}
	CVector spawnPosition;
	int32 curNodeId, nextNodeId;
	float positionBetweenNodes;
	CVehicle* pPlayerVehicle = FindPlayerVehicle();
	SpawnArea area = ChooseSpawnArea(pPlayerVehicle);
	if (!ThePaths.NewGenerateCarCreationCoors({ vecTargetPos.x, vecTargetPos.y, area.frontX, area.frontY,
		area.preferredDistance, area.angleLimit, area.invertAngleLimitTest }, { &spawnPosition, &curNodeId, &nextNodeId,
		&positionBetweenNodes }, IsCopChasingPlayer(carClass, pWanted)))
		return;
	int16 colliding;
	CWorld::FindObjectsKindaColliding(spawnPosition, 10.0f, true, &colliding, 2, nil, false, true, true, false, false);
	if (colliding)
		/* If something is already present in spawn position, do not create vehicle*/
		return;
	if (!ThePaths.TestCoorsCloseness(vecTargetPos, false, spawnPosition))
		/* Testing if spawn position can reach target position via valid path. */
		return;
	CPathNode* pCurNode = &ThePaths.m_pathNodes[curNodeId];
	CPathNode* pNextNode = &ThePaths.m_pathNodes[nextNodeId];
	int16 connectionId = FindConnection(pCurNode, nextNodeId);
	CCarPathLink* pPathLink = &ThePaths.m_carPathLinks[connectionId];
	int16 lanesOnCurrentRoad = pPathLink->pathNodeIndex == nextNodeId ? pPathLink->numLeftLanes : pPathLink->numRightLanes;
	CVehicleModelInfo* pModelInfo = (CVehicleModelInfo*)CModelInfo::GetModelInfo(carModel);
	if (IsClosedToCar(lanesOnCurrentRoad, pModelInfo))
		/* Not spawning vehicle if road is one way and intended direction is opposide to that way. */
		/* Also not spawning bikes but they don't exist in final game. */
		return;
	CAutomobile* pVehicle = new CAutomobile(carModel, RANDOM_VEHICLE);
	SetFirstRouteNodes(pVehicle, curNodeId, nextNodeId);
	SetUpCarOfClass(pVehicle, carClass, carModel);
	TurnOnIceCreamMusic(pVehicle);
	pVehicle->AutoPilot.m_nNextPathNodeInfo = connectionId;
	pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane = CGeneral::GetRandomNumber() % lanesOnCurrentRoad;
	float distanceBetweenNodes = (pCurNode->GetPosition() - pNextNode->GetPosition()).Magnitude2D();
	positionBetweenNodes = FitCarBetweenNodes(pVehicle, distanceBetweenNodes, positionBetweenNodes);
	pVehicle->AutoPilot.m_nNextDirection = (curNodeId >= nextNodeId) ? 1 : -1;
	if (pCurNode->numLinks == 1){
		/* Do not create vehicle if there is nowhere to go. */
		delete pVehicle;
		return;
	}
	ChooseLinkToComeFrom(pVehicle, pCurNode, curNodeId);
	CVector2D vecBetweenNodes = pNextNode->GetPosition() - pCurNode->GetPosition();
	TurnCarTowardsNode(pVehicle, vecBetweenNodes, distanceBetweenNodes);

	float currentPathLinkForwardX = pVehicle->AutoPilot.m_nCurrentDirection * ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].GetDirX();
	float currentPathLinkForwardY = pVehicle->AutoPilot.m_nCurrentDirection * ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].GetDirY();
	float nextPathLinkForwardX = pVehicle->AutoPilot.m_nNextDirection * ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].GetDirX();
	float nextPathLinkForwardY = pVehicle->AutoPilot.m_nNextDirection * ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].GetDirY();

#ifdef FIX_BUGS
	CCarPathLink* pCurrentLink;
	CCarPathLink* pNextLink;
	CVector positionOnCurrentLinkIncludingLane;
	CVector positionOnNextLinkIncludingLane;
	float directionCurrentLinkX;
	float directionCurrentLinkY;
	float directionNextLinkX;
	float directionNextLinkY;
	if (positionBetweenNodes < 0.5f) {
		pCurrentLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo];
		pNextLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
		positionOnCurrentLinkIncludingLane = CVector(
			pCurrentLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardY,
			pCurrentLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardX,
			0.0f);
		positionOnNextLinkIncludingLane = CVector(
			pNextLink->GetX() + ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardY,
			pNextLink->GetY() - ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardX,
			0.0f);
		directionCurrentLinkX = pCurrentLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
		directionCurrentLinkY = pCurrentLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
		directionNextLinkX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
		directionNextLinkY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
		/* We want to make a path between two links that may not have the same forward directions a curve. */
		pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CCurves::CalcSpeedScaleFactor(
			&positionOnCurrentLinkIncludingLane,
			&positionOnNextLinkIncludingLane,
			directionCurrentLinkX, directionCurrentLinkY,
			directionNextLinkX, directionNextLinkY
		) * (1000.0f / pVehicle->AutoPilot.m_fMaxTrafficSpeed);
		pVehicle->AutoPilot.m_nTimeEnteredCurve = CTimer::GetTimeInMilliseconds() -
			(uint32)((0.5f + positionBetweenNodes) * pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve);
	}
	else {
		PickNextNodeRandomly(pVehicle);
		pVehicle->AutoPilot.m_nTimeEnteredCurve = CTimer::GetTimeInMilliseconds() -
			(uint32)((positionBetweenNodes - 0.5f) * pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve);

		pCurrentLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo];
		pNextLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
		positionOnCurrentLinkIncludingLane = CVector(
			pCurrentLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardY,
			pCurrentLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardX,
			0.0f);
		positionOnNextLinkIncludingLane = CVector(
			pNextLink->GetX() + ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardY,
			pNextLink->GetY() - ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardX,
			0.0f);
		directionCurrentLinkX = pCurrentLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
		directionCurrentLinkY = pCurrentLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
		directionNextLinkX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
		directionNextLinkY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	}
#else

	CCarPathLink* pCurrentLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo];
	CCarPathLink* pNextLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
	CVector positionOnCurrentLinkIncludingLane(
		pCurrentLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardY,
		pCurrentLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardX,
		0.0f);
	CVector positionOnNextLinkIncludingLane(
		pNextLink->GetX() + ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardY,
		pNextLink->GetY() - ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardX,
		0.0f);
	float directionCurrentLinkX = pCurrentLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionCurrentLinkY = pCurrentLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionNextLinkX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
	float directionNextLinkY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	/* We want to make a path between two links that may not have the same forward directions a curve. */
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CCurves::CalcSpeedScaleFactor(
		&positionOnCurrentLinkIncludingLane,
		&positionOnNextLinkIncludingLane,
		directionCurrentLinkX, directionCurrentLinkY,
		directionNextLinkX, directionNextLinkY
	) * (1000.0f / pVehicle->AutoPilot.m_fMaxTrafficSpeed);
	pVehicle->AutoPilot.m_nTimeEnteredCurve = CTimer::GetTimeInMilliseconds() -
		(0.5f + positionBetweenNodes) * pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve;
#endif
	CVector directionCurrentLink(directionCurrentLinkX, directionCurrentLinkY, 0.0f);
	CVector directionNextLink(directionNextLinkX, directionNextLinkY, 0.0f);
	CVector positionIncludingCurve;
	CVector directionIncludingCurve;
	CCurves::CalcCurvePoint(
		&positionOnCurrentLinkIncludingLane,
		&positionOnNextLinkIncludingLane,
		&directionCurrentLink,
		&directionNextLink,
		GetPositionAlongCurrentCurve(pVehicle),
		pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve,
		&positionIncludingCurve,
		&directionIncludingCurve
	);
	CVector vectorBetweenNodes = pCurNode->GetPosition() - pNextNode->GetPosition();
	CVector finalPosition = positionIncludingCurve + vectorBetweenNodes * 2.0f / vectorBetweenNodes.Magnitude();
	finalPosition.z = FindHeightBetweenNodes(pCurNode, pNextNode, positionBetweenNodes);
	float groundZ = FindGroundZForCar(finalPosition);
	if (IsGroundTooFar(groundZ, finalPosition)) {
		/* Failed to find ground or too far from expected position. */
		delete pVehicle;
		return;
	}
	PutCarOnGround(pVehicle, finalPosition, groundZ);
	pVehicle->SetMoveSpeed(directionIncludingCurve / GAME_SPEED_TO_CARAI_SPEED);
	CVector2D speedDifferenceWithTarget = (CVector2D)pVehicle->GetMoveSpeed() - vecPlayerSpeed;
	CVector2D distanceToTarget = positionIncludingCurve - vecTargetPos;
	switch (carClass) {
	case POOR:
	case RICH:
	case EXEC:
	case WORKER:
	case SPECIAL:
	case BIG:
	case TAXI:
	case MAFIA:
	case TRIAD:
	case DIABLO:
	case YAKUZA:
	case YARDIE:
	case COLOMB:
	case NINES:
	case GANG8:
	case GANG9:
		pVehicle->SetStatus(STATUS_SIMPLE);
		break;
	case COPS:
		SetPoliceCarOnDuty(pVehicle);
		break;
	default:
		break;
	}
	CVisibilityPlugins::SetClumpAlpha(pVehicle->GetClump(), 0);
	if (IsNewCarBadlyPlaced(pVehicle, vecTargetPos)){
		delete pVehicle;
		return;
	}
	CVehicleModelInfo* pVehicleModel = pVehicle->GetModelInfo();
	if (IsNearOtherObjects(pVehicle, area.testForCollision)){
		delete pVehicle;
		return;
	}
	if (IsMovingAway(speedDifferenceWithTarget, distanceToTarget)){
		delete pVehicle;
		return;
	}
	pVehicleModel->AvoidSameVehicleColour(&pVehicle->m_currentColour1, &pVehicle->m_currentColour2);
	AddCarToTraffic(pVehicle, carClass);
}
