#include "common.h"
#include "Cranes.h"
#include "Camera.h"
#include "DMAudio.h"
#include "Garages.h"
#include "General.h"
#include "Entity.h"
#include "ModelIndices.h"
#include "Replay.h"
#include "Object.h"
#include "World.h"
#include "SaveBuf.h"

#define CRANE_MOVEMENT_PROCESSING_RADIUS (150.0f)
#define DISTANCE_FROM_PLAYER_TO_REMOVE_VEHICLE (5.0f)
#define DISTANCE_FROM_HOOK_TO_VEHICLE_TO_COLLECT (0.5f)
#define CAR_REWARD_MILITARY_CRANE (1500)
#define CAR_MOVING_SPEED_THRESHOLD (0.01f)
#define CRANE_SLOWDOWN_MULTIPLIER (0.3f)
#define OSCILLATION_SPEED (0.002f)
#define CAR_ROTATION_SPEED (0.0035f)
#define CRANE_MOVEMENT_SPEED (0.001f)
#define HOOK_ANGLE_MOVEMENT_SPEED (0.004f)
#define HOOK_OFFSET_MOVEMENT_SPEED (0.1f)
#define HOOK_HEIGHT_MOVEMENT_SPEED (0.06f)
#define MESSAGE_SHOW_DURATION (4000)

extern uint32 TimerForCamInterpolation;

static void
GrabVehicle(CCrane *crane)
{
	crane->m_nCraneState = CCrane::GOING_TOWARDS_TARGET_ONLY_HEIGHT;
	crane->m_vecHookVelocity *= 0.4f;
	crane->m_pVehiclePickedUp->bLightsOn = false;
	crane->m_pVehiclePickedUp->bUsesCollision = false;
	if (crane->m_bIsCrusher)
		crane->m_pVehiclePickedUp->bCollisionProof = true;
	DMAudio.PlayOneShot(crane->m_nAudioEntity, SOUND_CRANE_PICKUP, 0.0f);
}

static void
ReachForVehicle(CCrane *crane)
{
	float fAngle, fOffset, fHeight;
	crane->FindParametersForTarget(
		{ crane->m_pVehiclePickedUp->GetPosition().x,
		crane->m_pVehiclePickedUp->GetPosition().y,
		crane->m_pVehiclePickedUp->GetPosition().z + crane->m_pVehiclePickedUp->GetColModel()->boundingBox.max.z },
		{ &fAngle, &fOffset, &fHeight });
	if (crane->GoTowardsTarget({ fAngle, fOffset, fHeight })) {
		CVector distance = crane->m_pVehiclePickedUp->GetPosition() - crane->m_vecHookCurPos;
		distance.z += crane->m_pVehiclePickedUp->GetColModel()->boundingBox.max.z;
		if (distance.MagnitudeSqr() < SQR(DISTANCE_FROM_HOOK_TO_VEHICLE_TO_COLLECT)) {
			GrabVehicle(crane);
		}
	}
}

static void
RewardForVehicle()
{
	if (!CCranes::HaveAllCarsBeenCollectedByMilitaryCrane()) {
		CWorld::Players[CWorld::PlayerInFocus].m_nMoney += CAR_REWARD_MILITARY_CRANE;
		CGarages::TriggerMessage("GA_10", CAR_REWARD_MILITARY_CRANE, MESSAGE_SHOW_DURATION, -1);
	}
}

static void
DeliverVehicle(CCrane *crane)
{
	crane->m_pVehiclePickedUp->bUsesCollision = true;
	crane->m_pVehiclePickedUp->m_nStaticFrames = 0;
	++crane->m_nVehiclesCollected;
	if (crane->m_bIsMilitaryCrane) {
		CCranes::RegisterCarForMilitaryCrane(crane->m_pVehiclePickedUp->GetModelIndex());
		RewardForVehicle();
		CWorld::Remove(crane->m_pVehiclePickedUp);
		delete crane->m_pVehiclePickedUp;
	}
}

static void
CarryVehicle(CCrane *crane, const CVector &vecHook)
{
	crane->m_pVehiclePickedUp->SetPosition(crane->m_vecHookCurPos.x, crane->m_vecHookCurPos.y, crane->m_vecHookCurPos.z - crane->m_pVehiclePickedUp->GetColModel()->boundingBox.max.z);
	crane->m_pVehiclePickedUp->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	CVector up(vecHook.x - crane->m_vecHookCurPos.x, vecHook.y - crane->m_vecHookCurPos.y, 20.0f);
	up.Normalise();
	crane->m_pVehiclePickedUp->GetRight() = CrossProduct(crane->m_pVehiclePickedUp->GetForward(), up);
	crane->m_pVehiclePickedUp->GetForward() = CrossProduct(up, crane->m_pVehiclePickedUp->GetRight());
	crane->m_pVehiclePickedUp->GetUp() = up;
}

static void
TurnHookForwards(CCrane *crane, float angle)
{
	crane->m_fHookAngle += angle;
	if (crane->m_fHookAngle > TWOPI)
		crane->m_fHookAngle -= TWOPI;
}

static void
KeepHookAnglePositive(CCrane *crane)
{
	if (crane->m_fHookAngle < 0.0f)
		crane->m_fHookAngle += TWOPI;
}

static void
SwingHook(CCrane *crane)
{
	int16 rnd = (crane->m_pCraneEntity->m_randomSeed + (CTimer::GetTimeInMilliseconds() >> 11)) & 0xF;
	// 16 options, lasting 2048 ms each
	// a bit awkward: why there are 4 periods for -= and 6 for +=? is it a bug?
	if (rnd < 4) {
		crane->m_fHookAngle -= OSCILLATION_SPEED * CTimer::GetTimeStep();
		KeepHookAnglePositive(crane);
	}
	else if (rnd > 5 && rnd < 12) {
		TurnHookForwards(crane, OSCILLATION_SPEED * CTimer::GetTimeStep());
	}
}

static void
TurnCraneEntity(CCrane *crane)
{
	float fCos = Cos(crane->m_fHookAngle);
	float fSin = Sin(crane->m_fHookAngle);
	crane->m_pCraneEntity->GetRight().x = fCos;
	crane->m_pCraneEntity->GetForward().y = fCos;
	crane->m_pCraneEntity->GetRight().y = fSin;
	crane->m_pCraneEntity->GetForward().x = -fSin;
	crane->m_pCraneEntity->GetMatrix().UpdateRW();
	crane->m_pCraneEntity->UpdateRwFrame();
}

static void
MoveHook(CCrane *crane, const CVector &vecHook)
{
	crane->m_vecHookCurPos.z = vecHook.z;
	switch (crane->m_nCraneState) {
	case CCrane::LIFTING_TARGET:
	case CCrane::GOING_TOWARDS_TARGET_ONLY_HEIGHT:
	case CCrane::ROTATING_TARGET:
		if (crane->m_pVehiclePickedUp) {
			CarryVehicle(crane, vecHook);
		}
		break;
	default:
		break;
	}
}

static bool
LeavesVehicleBehind(CCrane *crane, float fDistanceFromPlayer)
{
	return fDistanceFromPlayer > DISTANCE_FROM_PLAYER_TO_REMOVE_VEHICLE || !crane->m_bWasMilitaryCrane;
}

static void
DropWhenPlayerIsFarAway(CCrane *crane, float fDistanceFromPlayer)
{
	if (LeavesVehicleBehind(crane, fDistanceFromPlayer)) {
		crane->m_nCraneState = CCrane::DROPPING_TARGET;
		if (crane->m_pVehiclePickedUp) {
			DeliverVehicle(crane);
		}
		crane->m_pVehiclePickedUp = nil;
	}
}

static bool
CarriesNoFreeVehicle(CCrane *crane)
{
	return !crane->m_pVehiclePickedUp || crane->m_pVehiclePickedUp->pDriver;
}

static void
LetGoOfDrivenVehicle(CCrane *crane)
{
	if (CarriesNoFreeVehicle(crane)) {
		crane->m_pVehiclePickedUp = nil;
		crane->m_nCraneState = CCrane::IDLE;
	}
}

static void
BringCarToDropoff(CCrane *crane)
{
	bool bRotateFinished = crane->RotateCarriedCarProperly();
	bool bMovementFinished = crane->GoTowardsTarget({ crane->m_fDropoffAngle, crane->m_fDropoffDistance, crane->m_fDropoffHeight }, 0.3f);
	if (bMovementFinished && bRotateFinished) {
		float fDistanceFromPlayer = crane->m_pVehiclePickedUp ? ((CVector2D)FindPlayerCoors() - (CVector2D)crane->m_pVehiclePickedUp->GetPosition()).Magnitude() : 0.0f;
		DropWhenPlayerIsFarAway(crane, fDistanceFromPlayer);
	}
}

static bool
HasLeftPickupArea(CCrane *crane)
{
	return crane->m_pVehiclePickedUp->GetPosition().x < crane->m_fPickupX1 ||
		crane->m_pVehiclePickedUp->GetPosition().x > crane->m_fPickupX2 ||
		crane->m_pVehiclePickedUp->GetPosition().y < crane->m_fPickupY1 ||
		crane->m_pVehiclePickedUp->GetPosition().y > crane->m_fPickupY2;
}

static void
SwingHookTowards(CCrane *crane, const CVector &vecHook)
{
	crane->m_vecHookVelocity += ((CVector2D)vecHook - (CVector2D)crane->m_vecHookCurPos) * CTimer::GetTimeStep() * CRANE_MOVEMENT_SPEED;
	crane->m_vecHookVelocity *= Pow(0.98f, CTimer::GetTimeStep());
	crane->m_vecHookCurPos.x += crane->m_vecHookVelocity.x * CTimer::GetTimeStep();
	crane->m_vecHookCurPos.y += crane->m_vecHookVelocity.y * CTimer::GetTimeStep();
}

static void
FinishDropoff(CCrane *crane)
{
	crane->m_nCraneState = CCrane::IDLE;
	crane->m_nTimeForNextCheck = CTimer::GetTimeInMilliseconds() + 10000;
}

static void
SwingAndMoveHook(CCrane *crane)
{
	CVector vecHook;
	crane->CalcHookCoordinates({ &vecHook.x, &vecHook.y, &vecHook.z });
	SwingHookTowards(crane, vecHook);
	MoveHook(crane, vecHook);
}

static bool
HasLostCar(CCrane *crane)
{
	return HasLeftPickupArea(crane) ||
		crane->m_pVehiclePickedUp->pDriver ||
		Abs(crane->m_pVehiclePickedUp->GetMoveSpeed().x) > CAR_MOVING_SPEED_THRESHOLD ||
		Abs(crane->m_pVehiclePickedUp->GetMoveSpeed().y) > CAR_MOVING_SPEED_THRESHOLD ||
		Abs(crane->m_pVehiclePickedUp->GetMoveSpeed().z) > CAR_MOVING_SPEED_THRESHOLD ||
		(FindPlayerPed()->GetPedState() == PED_ENTER_CAR
#ifdef FIX_BUGS
		|| FindPlayerPed()->GetPedState() == PED_CARJACK
#endif
		) && FindPlayerPed()->m_pSeekTarget == crane->m_pVehiclePickedUp;
}

static bool
IsReadyToLookForCar(CCrane *crane)
{
	return crane->GoTowardsTarget({ crane->m_fPickupAngle, crane->m_fPickupDistance, crane->GetHeightToPickup() }) &&
		CTimer::GetTimeInMilliseconds() > crane->m_nTimeForNextCheck;
}

static bool
IsInUseNearCamera(CCrane *crane)
{
	return (crane->m_nCraneStatus == CCrane::ACTIVATED || crane->m_nCraneStatus == CCrane::DEACTIVATED) &&
		Abs(TheCamera.GetGameCamPosition().x - crane->m_pCraneEntity->GetPosition().x) < CRANE_MOVEMENT_PROCESSING_RADIUS &&
		Abs(TheCamera.GetGameCamPosition().y - crane->m_pCraneEntity->GetPosition().y) < CRANE_MOVEMENT_PROCESSING_RADIUS;
}

static bool
MustUpdate(CCrane *crane)
{
	return IsInUseNearCamera(crane) || crane->m_nCraneState != CCrane::IDLE;
}

static void
LookForCarToPickUp(CCrane *crane)
{
	CWorld::AdvanceCurrentScanCode();
#ifdef FIX_BUGS
	int xstart = Max(0, CWorld::GetSectorIndexX(crane->m_fPickupX1));
	int xend = Min(NUMSECTORS_X - 1, CWorld::GetSectorIndexX(crane->m_fPickupX2));
	int ystart = Max(0, CWorld::GetSectorIndexY(crane->m_fPickupY1));
	int yend = Min(NUMSECTORS_Y - 1, CWorld::GetSectorIndexY(crane->m_fPickupY2));
#else
	int xstart = CWorld::GetSectorIndexX(crane->m_fPickupX1);
	int xend = CWorld::GetSectorIndexX(crane->m_fPickupX2);
	int ystart = CWorld::GetSectorIndexY(crane->m_fPickupY1);
	int yend = CWorld::GetSectorIndexY(crane->m_fPickupY1);
#endif
	assert(xstart <= xend);
	assert(ystart <= yend);
	for (int i = xstart; i <= xend; i++) {
		for (int j = ystart; j <= yend; j++) {
			crane->FindCarInSectorList(&CWorld::GetSector(i, j)->m_lists[ENTITYLIST_VEHICLES]);
			crane->FindCarInSectorList(&CWorld::GetSector(i, j)->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
		}
	}
}

static void
ReachForCarOrGiveUp(CCrane *crane)
{
	if (crane->m_pVehiclePickedUp){
		if (HasLostCar(crane)) {
			crane->m_pVehiclePickedUp = nil;
			crane->m_nCraneState = CCrane::IDLE;
		}
		else {
			ReachForVehicle(crane);
		}
	}
	else
		crane->m_nCraneState = CCrane::IDLE;
}

static void
LiftCar(CCrane *crane)
{
	crane->RotateCarriedCarProperly();
	if (crane->GoTowardsTarget({ crane->m_fDropoffAngle, crane->m_fDropoffDistance, crane->GetHeightToDropoff() }, CRANE_SLOWDOWN_MULTIPLIER))
		crane->m_nCraneState = CCrane::ROTATING_TARGET;
	LetGoOfDrivenVehicle(crane);
}

static void
LiftCarStraightUp(CCrane *crane)
{
	crane->RotateCarriedCarProperly();
	if (crane->GoTowardsHeightTarget(crane->GetHeightToPickupHeight(), CRANE_SLOWDOWN_MULTIPLIER))
		crane->m_nCraneState = CCrane::LIFTING_TARGET;
	TimerForCamInterpolation = CTimer::GetTimeInMilliseconds();
	LetGoOfDrivenVehicle(crane);
}

static void
LookForCarWhenReady(CCrane *crane)
{
	if (IsReadyToLookForCar(crane)) {
		LookForCarToPickUp(crane);
	}
}

static void
DropCar(CCrane *crane)
{
	if (crane->GoTowardsTarget({ crane->m_fDropoffAngle, crane->m_fDropoffDistance, crane->GetHeightToDropoffHeight() }, CRANE_SLOWDOWN_MULTIPLIER)) {
		FinishDropoff(crane);
	}
}

static void
ProcessState(CCrane *crane)
{
	switch (crane->m_nCraneState) {
	case CCrane::IDLE:
		LookForCarWhenReady(crane);
		break;
	case CCrane::GOING_TOWARDS_TARGET:
		ReachForCarOrGiveUp(crane);
		break;
	case CCrane::LIFTING_TARGET:
		LiftCar(crane);
		break;
	case CCrane::GOING_TOWARDS_TARGET_ONLY_HEIGHT:
		LiftCarStraightUp(crane);
		break;
	case CCrane::ROTATING_TARGET:
	{
		BringCarToDropoff(crane);
		break;
	}
	case CCrane::DROPPING_TARGET:
		DropCar(crane);
		break;
	default:
		break;
	}
}

void CCrane::Update(void)
{
	if (CReplay::IsPlayingBack())
		return;
	if (MustUpdate(this)) {
		ProcessState(this);
		SwingAndMoveHook(this);
	}
	else {
		SwingHook(this);
		CalcHookCoordinates({ &m_vecHookCurPos.x, &m_vecHookCurPos.y, &m_vecHookCurPos.z });
		m_vecHookVelocity.x = m_vecHookVelocity.y = 0.0f;
	}
	TurnCraneEntity(this);
	SetHookMatrix();
}
