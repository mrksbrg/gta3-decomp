#include "common.h"
#include "main.h"
#include "Pools.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Bones.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Fire.h"
#include "DMAudio.h"
#include "General.h"
#include "VisibilityPlugins.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Radar.h"
#include "PedPlacement.h"
#include "Shadows.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "Population.h"
#include "Pad.h"
#include "Phones.h"
#include "TrafficLights.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "WaterLevel.h"
#include "Timecycle.h"
#include "ParticleObject.h"
#include "Floater.h"
#include "Range2D.h"
#include "Wanted.h"
#include "SaveBuf.h"
#include "PedInAir.h"

static bool
IsSeenInFirstPerson(int16 camMode)
{
	return camMode == CCam::MODE_SNIPER
		|| camMode == CCam::MODE_ROCKETLAUNCHER
		|| camMode == CCam::MODE_M16_1STPERSON
		|| camMode == CCam::MODE_1STPERSON
		|| camMode == CCam::MODE_HELICANNON_1STPERSON;
}

#ifdef CANCELLABLE_CAR_ENTER
static bool
IsPullingOutPed(int vehAnim)
{
	return vehAnim == ANIM_STD_CAR_PULL_OUT_PED_LHS || vehAnim == ANIM_STD_CAR_PULL_OUT_PED_LO_LHS || vehAnim == ANIM_STD_CAR_PULL_OUT_PED_LO_RHS || vehAnim == ANIM_STD_CAR_PULL_OUT_PED_RHS;
}
#endif

#ifdef CANCELLABLE_CAR_ENTER
static bool
IsOpeningCarDoor(int vehAnim)
{
	return vehAnim == ANIM_STD_CAR_OPEN_DOOR_LHS || vehAnim == ANIM_STD_CAR_OPEN_DOOR_RHS || vehAnim == ANIM_STD_COACH_OPEN_LHS || vehAnim == ANIM_STD_COACH_OPEN_RHS ||
		vehAnim == ANIM_STD_VAN_OPEN_DOOR_REAR_LHS || vehAnim == ANIM_STD_VAN_OPEN_DOOR_REAR_RHS;
}
#endif

#ifdef CANCELLABLE_CAR_ENTER
static void
CheckForCancel(CPed *ped, int vehAnim, bool &cancelJack)
{
	if (IsOpeningCarDoor(vehAnim)) {

		if (!ped->m_pMyVehicle->pDriver) {
			cancelJack = false;
			ped->bCancelEnteringCar = true;
		} else
			cancelJack = true;
	} else if (vehAnim == ANIM_STD_QUICKJACK && ped->m_pVehicleAnim->GetTimeLeft() > 0.75f) {
		cancelJack = true;
	} else if (IsPullingOutPed(vehAnim)) {
		ped->bCancelEnteringCar = true;
		cancelJack = false;
	}
}
#endif

#ifdef CANCELLABLE_CAR_ENTER
static bool
IsAtEndOfQuickJack(CPed *ped, int vehAnim)
{
	return vehAnim == ANIM_STD_QUICKJACK && ped->m_pVehicleAnim->GetTimeLeft() > 0.75f && ped->m_pVehicleAnim->GetTimeLeft() < 0.78f;
}

static bool
IsWalkingWithPad(int16 padWalkX, int16 padWalkY)
{
	return Abs(padWalkX) > 0.0f || Abs(padWalkY) > 0.0f;
}

static void
CancelCarJack(CPed *ped, CPad *pad, bool &cancelJack)
{
	int vehAnim = ped->m_pVehicleAnim->animId;

	int16 padWalkX = pad->GetPedWalkLeftRight();
	int16 padWalkY = pad->GetPedWalkUpDown();
	if (IsWalkingWithPad(padWalkX, padWalkY)) {
		CheckForCancel(ped, vehAnim, cancelJack);
	}
	if (cancelJack && IsAtEndOfQuickJack(ped, vehAnim)) {
		cancelJack = false;
		ped->QuitEnteringCar();
		ped->RestorePreviousObjective();
	}
	if (cancelJack && (IsPullingOutPed(vehAnim))) {
		cancelJack = false;
		ped->bCancelEnteringCar = true;
	}
}
#endif

static void
LeaveBloodTrail(CPed *ped)
{
	if (!(CTimer::GetFrameCounter() & 3)) {
		CVector cameraDist = ped->GetPosition() - TheCamera.GetPosition();
		if (cameraDist.MagnitudeSqr() < sq(50.0f)) {

			float length = (CGeneral::GetRandomNumber() & 127) * 0.0015f + 0.15f;
			float bloodOffsetX = ((CGeneral::GetRandomNumber() & 127) - 64) * 0.007f;
			float bloodOffsetY = ((CGeneral::GetRandomNumber() & 127) - 64) * 0.007f;
			CVector bloodPos(
				bloodOffsetX,
				bloodOffsetY,
				1.0f);
			bloodPos += ped->GetPosition();

			CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos, length, 0.0f,
				0.0f, -length, 255, 255, 0, 0, 4.0f, (CGeneral::GetRandomNumber() & 4095) + 2000, 1.0f);
		}
	}
}

static void
StartWanderingOnFoot(CPed *ped)
{
	if (ped->IsPedInControl()) {
		ped->ClearAll();
		ped->SetWanderPath(ped->m_nPathDir);
		ped->bStartWanderPathOnFoot = false;
	} else if (ped->m_nPedState == PED_DRIVING) {
		ped->bWanderPathAfterExitingCar = true;
		ped->SetObjective(OBJECTIVE_LEAVE_CAR, ped->m_pMyVehicle);
	}
}

static void
StopIdleBigGunAnim(CPed *ped)
{
	CAnimBlendAssociation *idleAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE_BIGGUN);
	if(idleAssoc) {
		idleAssoc->blendDelta = -8.0f;
		idleAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
}

static void
LookAtDeadPed(CPed *player, CPed *deadPed)
{
	if (!player->bIsLooking && player->m_nPedState != PED_ATTACK) {
		int16 camMode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
		if (!IsSeenInFirstPerson(camMode)
			&& !TheCamera.Cams[TheCamera.ActiveCam].GetWeaponFirstPersonOn()) {

			player->SetLookFlag(deadPed, true);
			player->SetLookTimer(500);
		}
	}
}

static void
StepIntoBlood(CPed *ped, CPed *deadPed)
{
	ped->m_bloodyFootprintCountOrDeathTime = 200;
	ped->bDoBloodyFootprints = true;
	if (ped->IsPlayer()) {
		LookAtDeadPed(ped, deadPed);
	}
}

static void
SpreadBloodToNearPeds(CPed *ped, float bloodPoolSize)
{
	for (int i = 0; i < ped->m_numNearPeds; ++i) {
		CPed *nearPed = ped->m_nearPeds[i];
		if (!nearPed->DyingOrDead()) {
			CVector dist = nearPed->GetPosition() - ped->GetPosition();
			if (dist.MagnitudeSqr() < sq(bloodPoolSize)) {
				StepIntoBlood(nearPed, ped);
			}
		}
	}
}

static float
GetBloodPoolSize(uint32 timeSinceDeath)
{
	float timeDependentDist;
	if (timeSinceDeath >= 2000) {
		if (timeSinceDeath <= 7000)
			timeDependentDist = (timeSinceDeath - 2000) / 5000.0f * 0.75f;
		else
			timeDependentDist = 0.75f;
	} else {
		timeDependentDist = 0.0f;
	}
	return timeDependentDist;
}

static void
DrawBloodPool(CPed *ped, uint32 timeSinceDeath)
{
	CVector bloodPos = ped->GetPosition();
	if (timeSinceDeath - 2000 >= 5000) {
		if (!ped->m_deadBleeding) {
			CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos,
				0.75f, 0.0f, 0.0f, -0.75f, 255, 255, 0, 0, 4.0f, 40000, 1.0f);
			ped->m_deadBleeding = true;
		}
	} else {
		CShadows::StoreStaticShadow(
			(uintptr)ped + 17, SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos,
			(timeSinceDeath - 2000) / 5000.0f * 0.75f, 0.0f,
			0.0f, (timeSinceDeath - 2000) / 5000.0f * -0.75f,
			255, 255, 0, 0, 4.0f, 1.0f, 40.0f, false, 0.0f);
	}
}

static bool
HasMoveToMake(CPed *ped)
{
	return ped->m_nStoredMoveState == PEDMOVE_WALK || ped->m_nStoredMoveState == PEDMOVE_RUN || ped->m_nStoredMoveState == PEDMOVE_SPRINT;
}

static bool
IsMovingOrNotTrying(CPed *ped)
{
	return !ped->IsPedInControl() || ped->m_nWaitState != WAITSTATE_FALSE || 0.01f * CTimer::GetTimeStep() <= ped->m_fDistanceTravelled
		|| !HasMoveToMake(ped);
}

static void
UpdatePanicCounter(CPed *ped)
{
	if (IsMovingOrNotTrying(ped))
		ped->m_panicCounter = 0;
	else if (ped->m_panicCounter < 50)
		++ped->m_panicCounter;
}

static void
UpdateTimerWithoutCollision(CPed *ped)
{
	if (ped->m_nPedStateTimer <= 500 && ped->bIsInTheAir) {
		if (ped->m_nPedStateTimer)
			ped->m_nPedStateTimer--;
	} else if (ped->m_nPedStateTimer < 1001) {
		ped->m_nPedStateTimer = 0;
	}
}

#ifdef CAR_AIRBREAK
static void
FlySidewaysOrUp(CPed *ped, CPad *pad)
{
	int16 lr = pad->GetSteeringLeftRight();
	if (lr < 0) {
		//m_pMyVehicle->ApplyTurnForce(20.0f * -GetRight(), GetForward());
		ped->m_pMyVehicle->ApplyMoveForce(-ped->GetRight() * 30.0f);
	} else if (lr > 0) {
		ped->m_pMyVehicle->ApplyMoveForce(ped->GetRight() * 30.0f);
	} else {
		ped->m_pMyVehicle->ApplyMoveForce(0.0f, 0.0f, 50.0f);
	}
}

static void
FlyWithCar(CPed *ped, CPad *pad)
{
	if (!pad->ArePlayerControlsDisabled()) {
		if (pad->GetHorn()) {
			float c = Cos(ped->m_fRotationCur);
			float s = Sin(ped->m_fRotationCur);
			ped->m_pMyVehicle->GetRight() = CVector(1.0f, 0.0f, 0.0f);
			ped->m_pMyVehicle->GetForward() = CVector(0.0f, 1.0f, 0.0f);
			ped->m_pMyVehicle->GetUp() = CVector(0.0f, 0.0f, 1.0f);
			if (pad->GetAccelerate()) {
				ped->m_pMyVehicle->ApplyMoveForce(ped->GetForward() * 30.0f);
			} else if (pad->GetBrake()) {
				ped->m_pMyVehicle->ApplyMoveForce(-ped->GetForward() * 30.0f);
			} else {
				FlySidewaysOrUp(ped, pad);
			}
		}
	}
}
#endif

static bool
IsLookingLeftInCar(void)
{
	return TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON
		&& TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking == LOOKING_LEFT;
}

static void
HoldHandsUp(CPed *ped)
{
	if (ped->m_pedStats->m_temper <= 50) {
		if (!RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_HANDSCOWER)) {
			CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_HANDSCOWER);
			ped->Say(SOUND_PED_HANDS_COWER);
		}
	} else if (!RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_HANDSUP)) {
		CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_HANDSUP);
		ped->Say(SOUND_PED_HANDS_UP);
	}
}

static bool
IsPassengerOrInBoat(CPed *ped)
{
	return ped->m_pMyVehicle->pDriver != ped || ped->m_pMyVehicle->IsBoat();
}

static bool
HasNoSteeringAnim(CPed *ped)
{
	return ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE || !ped->m_pMyVehicle->pDriver->IsPlayer();
}

static void
SteerToRightSide(CPed *ped, float steerAngle, CAnimBlendAssociation *lDriveAssoc, CAnimBlendAssociation *rDriveAssoc)
{
	if (lDriveAssoc)
		lDriveAssoc->blendAmount = 0.0f;

	if (rDriveAssoc)
		rDriveAssoc->blendAmount = Clamp(steerAngle * -100.0f / 61.0f, 0.0f, 1.0f);
	else if (ped->m_pMyVehicle->bLowVehicle)
		CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_RIGHT_LO);
	else
		CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_RIGHT);
}

static void
SteerToLeftSide(CPed *ped, float steerAngle, CAnimBlendAssociation *lDriveAssoc, CAnimBlendAssociation *rDriveAssoc)
{
	if (rDriveAssoc)
		rDriveAssoc->blendAmount = 0.0f;

	if (lDriveAssoc)
		lDriveAssoc->blendAmount = Clamp(steerAngle * 100.0f / 61.0f, 0.0f, 1.0f);
	else if (ped->m_pMyVehicle->bLowVehicle)
		CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_LEFT_LO);
	else
		CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_LEFT);
}

static void
TurnSteeringWheel(CPed *ped, float steerAngle, CAnimBlendAssociation *lDriveAssoc, CAnimBlendAssociation *rDriveAssoc)
{
	if (steerAngle <= 0.0f) {
		SteerToRightSide(ped, steerAngle, lDriveAssoc, rDriveAssoc);

	} else {
		SteerToLeftSide(ped, steerAngle, lDriveAssoc, rDriveAssoc);
	}
}

static CAnimBlendAssociation *
GetDriveByAnim(CPed *ped)
{
	CAnimBlendAssociation *driveByAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVEBY_LEFT);

	if (!driveByAssoc)
		driveByAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT);
	return driveByAssoc;
}

static bool
CanLookBehindInCar(CAnimBlendAssociation *lbAssoc)
{
	return !IsLookingLeftInCar() && (!lbAssoc || lbAssoc->blendAmount < 1.0f);
}

static void
LookBehindInCar(CPed *ped, CAnimBlendAssociation *lbAssoc)
{
	if (CanLookBehindInCar(lbAssoc)) {
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_LOOKBEHIND, 4.0f);
	}
}

static bool
HasToLookAhead(CPed *ped, CAnimBlendAssociation *driveByAssoc)
{
	return ped->m_pMyVehicle->bLowVehicle || ped->m_pMyVehicle->m_fGasPedal >= 0.0f || driveByAssoc;
}

static bool
HasNotSatDown(CAnimBlendAssociation *sitAssoc)
{
	return !sitAssoc || sitAssoc->blendAmount < 1.0f;
}

static void
HoldSteeringWheelStraight(CAnimBlendAssociation *lDriveAssoc, CAnimBlendAssociation *rDriveAssoc)
{
	if (lDriveAssoc)
		lDriveAssoc->blendAmount = 0.0f;
	if (rDriveAssoc)
		rDriveAssoc->blendAmount = 0.0f;
}

static void
StopLookingBehind(CAnimBlendAssociation *lbAssoc)
{
	if (lbAssoc &&
		IsLookingLeftInCar()) {
		lbAssoc->blendDelta = -1000.0f;
	}
}

// The animations of a driver, and how far the wheels are turned
struct DriverAnims
{
	float steerAngle;
	CAnimBlendAssociation *lDriveAssoc;
	CAnimBlendAssociation *rDriveAssoc;
	CAnimBlendAssociation *lbAssoc;
};

static void
SteerInCar(CPed *ped, CAnimBlendAssociation *driveByAssoc, const DriverAnims &anims)
{
	if (anims.steerAngle == 0.0f || driveByAssoc) {
		HoldSteeringWheelStraight(anims.lDriveAssoc, anims.rDriveAssoc);
	} else {
		TurnSteeringWheel(ped, anims.steerAngle, anims.lDriveAssoc, anims.rDriveAssoc);
	}

	if (anims.lbAssoc)
		anims.lbAssoc->blendDelta = -4.0f;
}

// returns true when the ped has not sat down yet
static bool
FindDriveAnims(CPed *ped, CAnimBlendAssociation *&lDriveAssoc, CAnimBlendAssociation *&rDriveAssoc)
{
	CAnimBlendAssociation *sitAssoc;

	sitAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT);

	if (HasNotSatDown(sitAssoc)) {
		return true;
	}

	lDriveAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVE_LEFT);
	rDriveAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVE_RIGHT);
	return false;
}

// returns true when the ped is to be removed
static bool
DriveInCar(CPed *ped)
{
	if (!ped->m_pMyVehicle) {
		ped->bInVehicle = false;
		ped->FlagToDestroyWhenNextProcessed();
		return true;
	}

	if (IsPassengerOrInBoat(ped)) {
		ped->LookForSexyPeds();
		ped->LookForSexyCars();
		return false;
	}

	if (HasNoSteeringAnim(ped)) {
		return false;
	}

	CPad* pad = CPad::GetPad(0);

#ifdef CAR_AIRBREAK
	FlyWithCar(ped, pad);
#endif
	float steerAngle = ped->m_pMyVehicle->m_fSteerAngle;
	CAnimBlendAssociation *lDriveAssoc;
	CAnimBlendAssociation *rDriveAssoc;
	CAnimBlendAssociation *lbAssoc;
	CAnimBlendAssociation *sitAssoc;
	if (ped->m_pMyVehicle->bLowVehicle) {
		sitAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_LO);

		if (HasNotSatDown(sitAssoc)) {
			return false;
		}

		lDriveAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVE_LEFT_LO);
		lbAssoc = nil;
		rDriveAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVE_RIGHT_LO);
	} else if (FindDriveAnims(ped, lDriveAssoc, rDriveAssoc)) {
		return false;
	} else {
		lbAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_LOOKBEHIND);

		StopLookingBehind(lbAssoc);
	}

	CAnimBlendAssociation *driveByAssoc = GetDriveByAnim(ped);

	if (HasToLookAhead(ped, driveByAssoc)) {
		SteerInCar(ped, driveByAssoc, { steerAngle, lDriveAssoc, rDriveAssoc, lbAssoc });
	} else {

		LookBehindInCar(ped, lbAssoc);
	}
	return false;
}

static bool
SufferHarm(CPed *ped)
{
	switch (ped->m_nPedState) {
		case PED_ON_FIRE:
			ped->BurnAndFlee();
			break;
		case PED_FALL:
			ped->Fall();
			break;
		case PED_GETUP:
			ped->SetGetUp();
			break;
		case PED_DIE:
			ped->Die();
			break;
		default: break;
	}
	return false;
}

static bool
TravelInVehicle(CPed *ped)
{
	switch (ped->m_nPedState) {
		case PED_ENTER_CAR:
		case PED_CARJACK:
			break;
		case PED_ENTER_TRAIN:
			ped->EnterTrain();
			break;
		case PED_EXIT_TRAIN:
			ped->ExitTrain();
			break;
		case PED_DRIVING:
			return DriveInCar(ped);
		default:
			return SufferHarm(ped);
	}
	return false;
}

static bool
GetAwayOrFight(CPed *ped)
{
	switch (ped->m_nPedState) {
		case PED_FLEE_POS:
			CPed::ms_vec2DFleePosition.x = ped->m_fleeFromPosX;
			CPed::ms_vec2DFleePosition.y = ped->m_fleeFromPosY;
			ped->Flee();
			break;
		case PED_FLEE_ENTITY:
			ped->FleeFromEntity();
			break;
		case PED_ATTACK:
			ped->Attack();
			break;
		case PED_FIGHT:
			ped->Fight();
			break;
		case PED_AIM_GUN:
			ped->AimAtEntity();
			break;
		case PED_HANDS_UP:
			HoldHandsUp(ped);
			break;
		default:
			return TravelInVehicle(ped);
	}
	return false;
}

static bool
WalkToGoal(CPed *ped)
{
	switch (ped->m_nPedState) {
		case PED_WANDER_RANGE:
			ped->WanderRange();
			ped->CheckAroundForPossibleCollisions();
			break;
		case PED_WANDER_PATH:
			ped->WanderPath();
			break;
		case PED_FOLLOW_PATH:
			ped->FollowPath();
			break;
		case PED_SEEK_CAR:
			ped->SeekCar();
			break;
		case PED_SEEK_IN_BOAT:
			ped->SeekBoatPosition();
			break;
		default:
			return GetAwayOrFight(ped);
	}
	return false;
}

static bool
ActInState(CPed *ped)
{
	switch (ped->m_nPedState) {
		case PED_IDLE:
			ped->Idle();
			break;
		case PED_LOOK_ENTITY:
		case PED_LOOK_HEADING:
			ped->Look();
			break;
		case PED_PAUSE:
			ped->Pause();
			break;
		case PED_CHAT:
			ped->Chat();
			break;
		case PED_INVESTIGATE:
			ped->InvestigateEvent();
			break;
		default:
			return WalkToGoal(ped);
	}
	return false;
}

static void
CollideWith(CPed *ped, CEntity *collidingEnt)
{
	switch (collidingEnt->GetType())
	{
	case ENTITY_TYPE_BUILDING:
	case ENTITY_TYPE_OBJECT:
		ped->CollideWithObject(collidingEnt);
		break;
	case ENTITY_TYPE_VEHICLE:
		ped->CollideWithVehicle(collidingEnt);
		break;
	case ENTITY_TYPE_PED:
		ped->BumpIntoPed(collidingEnt);
		break;
	default:
		break;
	}
}

static bool
CanBePushed(CPed *ped)
{
	return !ped->bIsInTheAir && ped->m_nPedState != PED_JUMP
#ifdef VC_PED_PORTS
		&& ped->m_fDamageImpulse > 0.0f
#endif
		;
}

static void
PushOutOfCollision(CPed *ped)
{
	CVector forceDir;
	if (CanBePushed(ped)) {

		forceDir = ped->m_vecDamageNormal;
		forceDir.z = 0.0f;
		if (!ped->bIsStanding) {
			forceDir *= 4.0f;
		} else {
			forceDir *= 0.5f;
		}

		ped->ApplyMoveForce(forceDir);
	}
}

static bool
IsFallingOrInTheAir(CPed *ped)
{
	return (ped->bIsInTheAir && !ped->DyingOrDead())
#ifdef VC_PED_PORTS
		|| (!ped->bIsStanding && !ped->bWasStanding && ped->m_nPedState == PED_FALL)
#endif
		;
}

static void
GoOnInTheAir(CPed *ped)
{
	if (IsFallingOrInTheAir(ped)) {
		ProcessInTheAir(ped);
	} else if (ped->m_nPedStateTimer < 1001) {
		ped->m_nPedStateTimer = 0;
	}
}

#ifdef CANCELLABLE_CAR_ENTER
static void
UpdateCancelCarEntry(CPed *ped)
{
	static bool cancelJack = false;
	if (ped->IsPlayer()) {
		if (ped->EnteringCar() && ped->m_pVehicleAnim) {
			CPad *pad = CPad::GetPad(0);

			if (!pad->ArePlayerControlsDisabled()) {
				CancelCarJack(ped, pad, cancelJack);
			}
		} else
			cancelJack = false;
	}
}
#endif

static void
UpdateGunAndHead(CPed *ped)
{
	if (!ped->bIsAimingGun) {
		if (ped->bIsRestoringGun)
			ped->RestoreGunPosition();
	} else {
		ped->AimGun();
	}

	if (ped->bIsLooking) {
		ped->MoveHeadToLook();
	} else if (ped->bIsRestoringLook) {
		ped->RestoreHeadPosition();
	}
}

static void
TurnAfterAnim(CPed *ped)
{
	if (ped->bUpdateAnimHeading) {
		if (ped->m_nPedState != PED_GETUP && ped->m_nPedState != PED_FALL) {
			ped->m_fRotationCur -= HALFPI;
			ped->m_fRotationDest = ped->m_fRotationCur;
			ped->bUpdateAnimHeading = false;
		}
	}
}

static void
SpreadBloodOfDeadPed(CPed *ped)
{
	uint32 remainingBloodyFpTime = CTimer::GetTimeInMilliseconds() - ped->m_bloodyFootprintCountOrDeathTime;
	float timeDependentDist;
	timeDependentDist = GetBloodPoolSize(remainingBloodyFpTime);

	SpreadBloodToNearPeds(ped, timeDependentDist);

	if (remainingBloodyFpTime > 2000) {
		DrawBloodPool(ped, remainingBloodyFpTime);
	}
}

static bool
LeavesBloodWhenDead(CPed *ped)
{
#ifndef VC_PED_PORTS
	return CGame::nastyGame;
#else
	return CGame::nastyGame && !ped->bIsInWater;
#endif
}

static void
UpdateDeadPed(CPed *ped)
{
	ped->DeadPedMakesTyresBloody();
	if (LeavesBloodWhenDead(ped)) {
		SpreadBloodOfDeadPed(ped);
	}
	if (ped->ServiceTalkingWhenDead())
		ped->ServiceTalking();

#ifdef VC_PED_PORTS
	if (ped->bIsInWater) {
		ped->bIsStanding = false;
		ped->bWasStanding = false;
		ped->CPhysical::ProcessControl();
	}
#endif
}

static int
GetAlphaOfAppearingPed(int alpha)
{
	if (alpha < 255) {
		alpha += 16;
		if (alpha > 255)
			alpha = 255;
	}
	return alpha;
}

static void
FadeInOrOut(CPed *ped)
{
	int alpha = CVisibilityPlugins::GetClumpAlpha(ped->GetClump());
	if (!ped->bFadeOut) {
		alpha = GetAlphaOfAppearingPed(alpha);
	} else {
		alpha -= 8;
		if (alpha < 0)
			alpha = 0;
	}

	CVisibilityPlugins::SetClumpAlpha(ped->GetClump(), alpha);
}

static bool
PostponeOnRestingSurface(CPed *ped)
{
	if (ped->bIsStanding) {
		if (!CWorld::bForceProcessControl) {
			if (ped->m_pCurrentPhysSurface && ped->m_pCurrentPhysSurface->bIsInSafePosition) {
				ped->bWasPostponed = true;
				return true;
			}
		}
	}
	return false;
}

#ifdef VC_PED_PORTS
static bool
IsMovingOnGround(CPed *ped)
{
	return ped->m_vecMoveSpeed.x != 0.0f || ped->m_vecMoveSpeed.y != 0.0f || ped->m_vecMoveSpeed.z != 0.0f
		|| (ped->m_nMoveState != PEDMOVE_NONE && ped->m_nMoveState != PEDMOVE_STILL)
		|| ped->m_vecAnimMoveDelta.x != 0.0f || ped->m_vecAnimMoveDelta.y != 0.0f;
}
#endif

#ifdef VC_PED_PORTS
static bool
NeedsPhysics(CPed *ped)
{
	return ped->IsPlayer() || !ped->bIsStanding || IsMovingOnGround(ped)
		|| ped->m_nPedState == PED_JUMP
		|| ped->bIsInTheAir
		|| ped->m_pCurrentPhysSurface;
}
#endif

static void
ProcessPhysics(CPed *ped)
{
#ifdef VC_PED_PORTS
	if (NeedsPhysics(ped)) {

		ped->CPhysical::ProcessControl();
	} else {
		ped->bHasContacted = false;
		ped->bIsInSafePosition = false;
		ped->bWasPostponed = false;
		ped->bHasHitWall = false;
		ped->m_nCollisionRecords = 0;
		ped->bHasCollided = false;
		ped->m_nDamagePieceType = 0;
		ped->m_fDamageImpulse = 0.0f;
		ped->m_pDamageEntity = nil;
		ped->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
		ped->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
	}
#else
	ped->CPhysical::ProcessControl();
#endif
}

static void
ReactToCollision(CPed *ped, CEntity *collidingEnt)
{
	if (ped->m_panicCounter == 50 && ped->IsPedInControl()) {
		ped->SetWaitState(WAITSTATE_STUCK, nil);
		// Leftover
		/*
		if (ped->m_nPedType < PEDTYPE_COP) {

		} else {

		}
		*/
#ifndef VC_PED_PORTS
	} else {
#else
	} else if (collidingEnt) {
#endif
		CollideWith(ped, collidingEnt);
	}
	PushOutOfCollision(ped);
	GoOnInTheAir(ped);
}

static bool
HasLostGround(CPed *ped)
{
	return ped->IsPedInControl() && !ped->bIsStanding && !ped->m_pDamageEntity && ped->CheckIfInTheAir();
}

static void
StartFallIfInTheAir(CPed *ped)
{
	if (HasLostGround(ped)) {
		ped->SetInTheAir();
#ifdef VC_PED_PORTS
		ped->bSomeVCflag1 = false;
#endif
	}
#ifdef VC_PED_PORTS
	if (ped->bSomeVCflag1) {
		CVector posToCheck = ped->GetPosition();
		posToCheck.z += 0.9f;
		if (!CWorld::TestSphereAgainstWorld(posToCheck, 0.2f, ped, { true, true, false, true, false, false }))
			ped->bSomeVCflag1 = false;
	}
#endif
}

static void
MoveLivingPed(CPed *ped)
{
	if (ped->m_nPedState != PED_DEAD) {
		ped->CalculateNewVelocity();
		ped->CalculateNewOrientation();
	}
	ped->UpdatePosition();
	ped->PlayFootSteps();
	StartFallIfInTheAir(ped);
}

static void
Bleed(CPed *ped)
{
	if (ped->bPedIsBleeding) {
		if (CGame::nastyGame) {
			LeaveBloodTrail(ped);
		}
	}
}

static bool
UpdateLivingPed(CPed *ped)
{
	MoveLivingPed(ped);
	ped->ProcessObjective();
	UpdateGunAndHead(ped);

	if (ped->bIsInTheAir)
		ped->InTheAir();

	TurnAfterAnim(ped);

	if (ped->m_nWaitState != WAITSTATE_FALSE)
		ped->Wait();

	if (ped->m_nPedState != PED_IDLE) {
		StopIdleBigGunAnim(ped);
	}

#ifdef CANCELLABLE_CAR_ENTER
	UpdateCancelCarEntry(ped);
#endif

	if (ActInState(ped))
		return true;
	ped->SetMoveAnim();
	Bleed(ped);
	ped->ServiceTalking();
	if (ped->bInVehicle && !ped->m_pMyVehicle)
		ped->bInVehicle = false;
#ifndef VC_PED_PORTS
	ped->m_pCurrentPhysSurface = nil;
#endif
	return false;
}

static bool
HasToDie(CPed *ped)
{
	return ped->m_fHealth <= 1.0f && ped->m_nPedState <= PED_STATES_NO_AI && !ped->bIsInTheAir && !ped->bIsLanding;
}

static bool
HasComeToRest(CPed *ped)
{
	return ped->bIsStanding && (!ped->m_pCurrentPhysSurface || ped->IsPlayer())
		|| ped->bIsInWater || !ped->bUsesCollision;
}

static void
UpdateDyingPed(CPed *ped)
{
	if (HasComeToRest(ped)) {
		ped->SetDead();
	}
	ped->m_pCurrentPhysSurface = nil;
}

static void
UpdateLivingOrDyingPed(CPed *ped)
{
	if (ped->m_nPedState != PED_DIE || ped->bIsPedDieAnimPlaying) {
		if (UpdateLivingPed(ped))
			return;
	} else {
		UpdateDyingPed(ped);
	}
}

static void
SlowDownInTheAir(CPed *ped)
{
	if (!ped->bIsStanding && ped->m_vecMoveSpeed.z > 0.25f) {
		float airResistance = Pow(0.95f, CTimer::GetTimeStep());

		ped->m_vecMoveSpeed *= airResistance;
	}
}

static bool
IsOnOtherIsland(CPed *ped)
{
	return ped->m_nZoneLevel > LEVEL_GENERIC && ped->m_nZoneLevel != CCollision::ms_collisionInMemory;
}

#ifdef VC_PED_PORTS
static bool
IsNoStuckPlayer(CPed *ped)
{
	return !ped->IsPlayer() || !ped->bIsStuck;
}
#endif

static bool
HasNoCollision(CPed *ped, CEntity *collidingEnt)
{
#ifndef VC_PED_PORTS
	return !ped->bUsesCollision || ped->m_fDamageImpulse <= 0.0f || ped->m_nPedState == PED_DIE || !collidingEnt;
#else
	return !ped->bUsesCollision || ((!collidingEnt || ped->m_fDamageImpulse <= 0.0f) && IsNoStuckPlayer(ped)) || ped->m_nPedState == PED_DIE;
#endif
}

static void
CheckForCollision(CPed *ped)
{
	CEntity *collidingEnt = ped->m_pDamageEntity;
	if (HasNoCollision(ped, collidingEnt)) {
		ped->bHitSomethingLastFrame = false;
		UpdateTimerWithoutCollision(ped);
	} else {
		ReactToCollision(ped, collidingEnt);
	}
}

void
CPed::ProcessControl(void)
{

	if (IsOnOtherIsland(this))
		return;

	FadeInOrOut(this);
	bIsShooting = false;
	BuildPedLists();
	bIsInWater = false;
	ProcessBuoyancy();

	if (m_nPedState == PED_ARRESTED)
		return;

	if (m_nPedState == PED_DEAD) {
		UpdateDeadPed(this);
		return;
	}

	bWasStanding = false;
	if (PostponeOnRestingSurface(this))
		return;

	UpdatePanicCounter(this);

	if (HasToDie(this))
		SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);

	bCollidedWithMyVehicle = false;

	CheckForCollision(this);

	if (bIsDucking)
		Duck();

	if (bStartWanderPathOnFoot) {
		StartWanderingOnFoot(this);
	}

	SlowDownInTheAir(this);
	ProcessPhysics(this);
	UpdateLivingOrDyingPed(this);
}
