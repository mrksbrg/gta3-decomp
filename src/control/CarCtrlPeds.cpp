#include "common.h"

#include "CarCtrl.h"

#include "General.h"
#include "ModelIndices.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Timer.h"
#include "Vehicle.h"
#include "World.h"

#define SAFE_DISTANCE_TO_PED 3.0f

static bool
ShouldPlayerPedNoticeCar(CPlayerPed* pPlayerPed, float dotDirection, float frontSafe)
{
	return pPlayerPed->IsPlayer() && dotDirection < frontSafe &&
		pPlayerPed->IsPedInControl() &&
		pPlayerPed->m_fMoveSpeed < 1.0f && !pPlayerPed->bIsLooking &&
		CTimer::GetTimeInMilliseconds() > pPlayerPed->m_lookTimer;
}

static bool
CanPlayerPedShakeFist(CPlayerPed* pPlayerPed)
{
	return pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
		pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT ||
		pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_COLT45 ||
		pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_UZI;
}

static void
AnnoyPlayerPedInFrontOfCar(CPed* pPed, CVehicle* pVehicle, float dotDirection, float frontSafe)
{
	CPlayerPed* pPlayerPed = (CPlayerPed*)pPed;
	if (ShouldPlayerPedNoticeCar(pPlayerPed, dotDirection, frontSafe)) {
		pPlayerPed->AnnoyPlayerPed(false);
		pPlayerPed->SetLookFlag(pVehicle, true);
		pPlayerPed->SetLookTimer(1500);
		if (CanPlayerPedShakeFist(pPlayerPed)) {
			pPlayerPed->bShakeFist = true;
		}
	}
}

static void
StepOrDiveAway(CPed* pPed, CVehicle* pVehicle, bool isStepEnough)
{
	if (isStepEnough)
		pPed->SetEvasiveStep(pVehicle, 0);
	else
		pPed->SetEvasiveDive(pVehicle, 0);
}

// How near a car is to a ped who gets out of its way
struct CEvadedCar
{
	float dotVelocity;
	float distanceUntilHit;
	float sideLength;
	float sidewaysDistance;
};

static void
MakePedEvadeCar(CPed* pPed, CVehicle* pVehicle, const CEvadedCar& car)
{
	if (pVehicle->GetModelIndex() == MI_RCBANDIT){
		if (car.dotVelocity * GAME_SPEED_TO_METERS_PER_SECOND / 2 > car.distanceUntilHit)
			pPed->SetEvasiveStep(pVehicle, 0);
	}
	else if (car.dotVelocity > 0.3f) {
		StepOrDiveAway(pPed, pVehicle, car.sideLength + 0.1f < car.sidewaysDistance);
	}
	else if (car.dotVelocity > 0.1f) {
		StepOrDiveAway(pPed, pVehicle, car.sideLength - 0.5f < car.sidewaysDistance);
	}
}

static bool
DoesPedNoticeCar(CVehicle* pVehicle, float visibilityAngle)
{
	return visibilityAngle < HALFPI || pVehicle->m_nCarHornTimer;
}

static void
MakePedFleeFromCar(CPed* pPed, CVehicle* pVehicle)
{
	float angleCarToPed = CGeneral::GetRadianAngleBetweenPoints(
		pVehicle->GetPosition().x, pVehicle->GetPosition().y,
		pPed->GetPosition().x, pPed->GetPosition().y
	);
	angleCarToPed = CGeneral::LimitRadianAngle(angleCarToPed);
	pPed->m_headingRate = CGeneral::LimitRadianAngle(pPed->m_headingRate);
	float visibilityAngle = ABS(angleCarToPed - pPed->m_headingRate);
	if (visibilityAngle > PI)
		visibilityAngle = TWOPI - visibilityAngle;
	if (DoesPedNoticeCar(pVehicle, visibilityAngle)){
		/* if ped sees the danger or if car horn is on */
		pPed->SetFlee(pVehicle, 2000);
		pPed->bUsePedNodeSeek = false;
		pPed->SetMoveState(PEDMOVE_RUN);
	}
}

static bool
MayPedFleeFromCar(CPed* pPed, CVehicle* pVehicle)
{
	return pVehicle->GetStatus() == STATUS_PLAYER &&
		pPed->GetPedState() != PED_FLEE_ENTITY &&
		pPed->CharCreatedBy == RANDOM_CHAR;
}

static bool
IsPedEvading(CPed* pPed)
{
	return pPed->GetPedState() == PED_STEP_AWAY || pPed->GetPedState() == PED_DIVE_AWAY;
}

// How a car comes near a ped
struct CCarNearPed
{
	float dotDirection;
	float dotVelocity;
	float distanceUntilHit;
	float movementTowardsPedPerSecond;
	float sideLength;
	float sidewaysDistance;
	float frontSafe;
};

static void
MakePedReactToCar(CPed* pPed, CVehicle* pVehicle, const CCarNearPed& car)
{
	if (IsPedEvading(pPed))
		return;
	if (car.distanceUntilHit < car.movementTowardsPedPerSecond){
		/* Very close. Time to evade. */
		MakePedEvadeCar(pPed, pVehicle, { car.dotVelocity, car.distanceUntilHit, car.sideLength, car.sidewaysDistance });
	}else if (MayPedFleeFromCar(pPed, pVehicle)){
		/* Relatively safe but annoying. */
		MakePedFleeFromCar(pPed, pVehicle);
	}else{
		AnnoyPlayerPedInFrontOfCar(pPed, pVehicle, car.dotDirection, car.frontSafe);
	}
}

static bool
DoesDriverBrakeForOthers(CVehicle* pVehicle)
{
	return pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS ||
		pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_SLOW_DOWN_FOR_CARS;
}

static void
BrakeForPedAhead(CVehicle* pVehicle, float distanceUntilHit, float* pSpeed, float curSpeed)
{
	if (distanceUntilHit < 10.0f){
		if (DoesDriverBrakeForOthers(pVehicle)){
			*pSpeed = Min(*pSpeed, ABS(distanceUntilHit - 1.0f) * 0.1f * curSpeed);
			pVehicle->AutoPilot.m_bSlowedDownBecauseOfPeds = true;
			if (distanceUntilHit < 2.0f){
				pVehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 3000;
			}
		}
	}
}

static bool
IsOutsideArea(const CVector& position, const CVector2D& inf, const CVector2D& sup)
{
	return position.x < inf.x || position.x > sup.x ||
		position.y < inf.y || position.y > sup.y;
}

static bool
IsScannedOrWithoutCollision(CPed* pPed)
{
	return pPed->m_scanCode == CWorld::GetCurrentScanCode() || !pPed->bUsesCollision;
}

static float
FindSideLength(CVehicle* pVehicle)
{
	float sideLength = pVehicle->GetModelInfo()->GetColModel()->boundingBox.max.x;
	if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE)
		sideLength *= 1.6f;
	return sideLength;
}

struct CLookForPeds
{
	float x_inf;
	float y_inf;
	float x_sup;
	float y_sup;
	float frontOffset;
	float frontSafe;
	float curSpeed;
};

static void
SlowCarDownForPed(CPed *pPed, CVehicle *pVehicle, const CLookForPeds &look, float *pSpeed)
{
	if (IsScannedOrWithoutCollision(pPed))
		return;
	pPed->m_scanCode = CWorld::GetCurrentScanCode();
	CVector vecPedPos = pPed->GetPosition();
	if (IsOutsideArea(vecPedPos, CVector2D(look.x_inf, look.y_inf), CVector2D(look.x_sup, look.y_sup)) || ABS(vecPedPos.z - pVehicle->GetPosition().z) >= 4.0f)
		return;
	CVector vecToPed = vecPedPos - pVehicle->GetPosition();
	float dotDirection = DotProduct(pVehicle->GetForward(), vecToPed);
	float dotVelocity = DotProduct(pVehicle->GetForward(), pVehicle->GetMoveSpeed());
	if (dotDirection <= look.frontOffset) /* If already run him over, don't care */
		return;
	float distanceUntilHit = dotDirection - look.frontOffset;
	float movementTowardsPedPerSecond = GAME_SPEED_TO_METERS_PER_SECOND * dotVelocity;
	if (4 * movementTowardsPedPerSecond <= distanceUntilHit)
		/* If car isn't projected to hit a ped in 4 seconds, don't care */
		return;
	float sidewaysDistance = ABS(DotProduct(pVehicle->GetRight(), vecToPed));
	float sideLength = FindSideLength(pVehicle);
	if (sideLength + 0.5f < sidewaysDistance)
		/* If car is far enough taking side into account, don't care */
		return;
	if (pPed->IsPed()){ /* ...how can it not be? */
		MakePedReactToCar(pPed, pVehicle, { dotDirection, dotVelocity, distanceUntilHit, movementTowardsPedPerSecond, sideLength, sidewaysDistance, look.frontSafe });
	}
	/* Ped stuff done. Now vehicle stuff. */
	BrakeForPedAhead(pVehicle, distanceUntilHit, pSpeed, look.curSpeed);
}

void CCarCtrl::SlowCarDownForPedsSectorList(CPtrList& lst, CVehicle* pVehicle, float x_inf, float y_inf, float x_sup, float y_sup, float* pSpeed, float curSpeed)
{
	float frontOffset = pVehicle->GetModelInfo()->GetColModel()->boundingBox.max.y;
	float frontSafe = frontOffset + SAFE_DISTANCE_TO_PED;
	for (CPtrNode* pNode = lst.first; pNode != nil; pNode = pNode->next){
		CPed* pPed = (CPed*)pNode->item;
		SlowCarDownForPed(pPed, pVehicle, { x_inf, y_inf, x_sup, y_sup, frontOffset, frontSafe, curSpeed }, pSpeed);
	}
}
