#include "common.h"

#include "CarCtrl.h"

#include "Camera.h"
#include "Cranes.h"
#include "Garages.h"
#include "ModelIndices.h"
#include "PlayerInfo.h"
#include "Pools.h"
#include "Renderer.h"
#include "RoadBlocks.h"
#include "Timer.h"
#include "TrafficLights.h"
#include "VisibilityPlugins.h"
#include "Vehicle.h"
#include "World.h"

#define DISTANCE_TO_SPAWN_ROADBLOCK_PEDS 51.0f

static void
GenerateRoadBlockCopsIfNear(CVehicle* pVehicle)
{
	if ((pVehicle->GetPosition() - FindPlayerCentreOfWorld(CWorld::PlayerInFocus)).Magnitude2D() < DISTANCE_TO_SPAWN_ROADBLOCK_PEDS) {
		CRoadBlocks::GenerateRoadBlockCopsForCar(pVehicle, pVehicle->m_nRoadblockType, pVehicle->m_nRoadblockNode);
		pVehicle->bCreateRoadBlockPeds = false;
	}
}

void
CCarCtrl::RemoveDistantCars()
{
	for (int i = CPools::GetVehiclePool()->GetSize()-1; i >= 0; i--) {
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (!pVehicle)
			continue;
		PossiblyRemoveVehicle(pVehicle);
		if (pVehicle->bCreateRoadBlockPeds)
			GenerateRoadBlockCopsIfNear(pVehicle);
	}
}

static bool
IsDrivingCalmly(CVehicle* pVehicle)
{
	return pVehicle->GetStatus() == STATUS_SIMPLE || pVehicle->GetStatus() == STATUS_PHYSICS && pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS;
}

static bool
IsUnneededCar(CVehicle* pVehicle)
{
	return !CCarCtrl::IsThisVehicleInteresting(pVehicle) && !pVehicle->bIsLocked && pVehicle->CanBeDeleted();
}

static bool
IsStuckCarRemovable(CVehicle* pVehicle, const CVector& vecPlayerPos)
{
	return IsDrivingCalmly(pVehicle) &&
		CTimer::GetTimeInMilliseconds() - pVehicle->AutoPilot.m_nTimeToStartMission > 5000 &&
		!pVehicle->GetIsOnScreen() &&
		(pVehicle->GetPosition() - vecPlayerPos).Magnitude2D() > 25.0f &&
		IsUnneededCar(pVehicle) &&
		!CTrafficLights::ShouldCarStopForLight(pVehicle, true) &&
		!CTrafficLights::ShouldCarStopForBridge(pVehicle) &&
		!CGarages::IsPointWithinHideOutGarage(pVehicle->GetPosition());
}

static bool
IsCarRemovable(CVehicle* pVehicle)
{
	return !CCarCtrl::IsThisVehicleInteresting(pVehicle) && !pVehicle->bIsLocked &&
		pVehicle->CanBeDeleted() && !CCranes::IsThisCarBeingTargettedByAnyCrane(pVehicle);
}

static bool
IsCarVisible(CVehicle* pVehicle)
{
	return pVehicle->GetIsOnScreen() && CRenderer::IsEntityCullZoneVisible(pVehicle);
}

static bool
IsWreckOldAndOutOfSight(CVehicle* pVehicle)
{
	return CTimer::GetTimeInMilliseconds() > pVehicle->m_nTimeOfDeath + 60000 &&
		!IsCarVisible(pVehicle);
}

static void
DeleteCar(CVehicle* pVehicle)
{
	CWorld::Remove(pVehicle);
	delete pVehicle;
}

static void
FadeOutOrDelete(CVehicle* pVehicle)
{
	if (IsCarVisible(pVehicle)) {
		pVehicle->bFadeOut = true;
	}else{
		DeleteCar(pVehicle);
	}
}

static void
LengthenForExtendedRange(CVehicle* pVehicle, float& threshold)
{
	if (pVehicle->bExtendedRange)
		threshold *= 1.5f;
}

#ifndef EXTENDED_OFFSCREEN_DESPAWN_RANGE
static bool
IsCameraLookingAside(void)
{
	return TheCamera.Cams[TheCamera.ActiveCam].LookingLeft ||
		TheCamera.Cams[TheCamera.ActiveCam].LookingRight ||
		TheCamera.Cams[TheCamera.ActiveCam].LookingBehind ||
		TheCamera.GetLookDirection() == 0;
}
#endif

static float
FindDistanceToRemoveCar(CVehicle* pVehicle)
{
	float threshold = 50.0f;
#ifndef EXTENDED_OFFSCREEN_DESPAWN_RANGE
	if (pVehicle->GetIsOnScreen() ||
		IsCameraLookingAside() ||
		pVehicle->VehicleCreatedBy == PARKED_VEHICLE ||
		pVehicle->GetModelIndex() == MI_AMBULAN ||
		pVehicle->GetModelIndex() == MI_FIRETRUCK ||
		pVehicle->bIsLawEnforcer ||
		pVehicle->bIsCarParkVehicle
		)
#endif
	{
		threshold = 130.0f * TheCamera.GenerationDistMultiplier;
	}
	LengthenForExtendedRange(pVehicle, threshold);
	return threshold;
}

static bool
IsWreckRemovable(CVehicle* pVehicle, const CVector& vecPlayerPos)
{
	return pVehicle->GetStatus() == STATUS_WRECKED &&
		pVehicle->m_nTimeOfDeath != 0 &&
		IsWreckOldAndOutOfSight(pVehicle) &&
		(pVehicle->GetPosition() - vecPlayerPos).MagnitudeSqr() > SQR(7.5f) &&
		!CGarages::IsPointWithinHideOutGarage(pVehicle->GetPosition());
}

static bool
HasFadedOut(CVehicle* pVehicle)
{
	return pVehicle->bFadeOut && CVisibilityPlugins::GetClumpAlpha(pVehicle->GetClump()) == 0;
}

static bool
IsTooFarFromPlayer(CVehicle* pVehicle, float distanceToPlayer, float threshold)
{
	return distanceToPlayer > threshold && !CGarages::IsPointWithinHideOutGarage(pVehicle->GetPosition());
}

void
CCarCtrl::PossiblyRemoveVehicle(CVehicle* pVehicle)
{
#ifdef FIX_BUGS
	if (pVehicle->bIsLocked)
		return;
#endif
	CVector vecPlayerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	/* BUG: this variable is initialized only in if-block below but can be used outside of it. */
	if (IsCarRemovable(pVehicle)){
		if (HasFadedOut(pVehicle)){
			DeleteCar(pVehicle);
			return;
		}
		float distanceToPlayer = (pVehicle->GetPosition() - vecPlayerPos).Magnitude2D();
		float threshold = FindDistanceToRemoveCar(pVehicle);
		if (IsTooFarFromPlayer(pVehicle, distanceToPlayer, threshold)){
			FadeOutOrDelete(pVehicle);
			return;
		}
	}
	if (IsStuckCarRemovable(pVehicle, vecPlayerPos)){
		DeleteCar(pVehicle);
		return;
	}
	if (!IsWreckRemovable(pVehicle, vecPlayerPos))
		return;
	DeleteCar(pVehicle);
}
