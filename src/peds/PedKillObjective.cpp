#include "common.h"

#include "main.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "ZoneCull.h"
#include "Pad.h"
#include "Pickups.h"
#include "PedRoutes.h"
#include "CopPed.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "Zones.h"
#include "Automobile.h"
#include "HandlingMgr.h"
#include "DMAudio.h"
#include "Wanted.h"
#include "PlayerPed.h"
#include "World.h"

static bool
ShouldLeavePlayerAlone(CPed *ped, CPlayerPed *player)
{
	return ped->m_nPedType == PEDTYPE_COP && player->m_pWanted->m_bIgnoredByCops
		|| player->m_pWanted->m_bIgnoredByEveryone
		|| ped->m_pedInObjective->bIsInWater
		|| ped->m_pedInObjective->m_nPedState == PED_ARRESTED;
}

static bool
ShouldFleeFromPlayersCops(CPed *ped)
{
	return ped->m_pedInObjective->IsPlayer() && ped->m_nPedType != PEDTYPE_COP
		&& ped->CharCreatedBy != MISSION_CHAR && FindPlayerPed()->m_pWanted->m_CurrentCops;
}

static bool
IsCarOfTargetOutOfReach(CPed *ped, CVehicle *vehOfTarget)
{
	return vehOfTarget->bIsInWater || vehOfTarget->GetStatus() == STATUS_PLAYER_DISABLED
		|| ped->m_pedInObjective->IsPlayer() && CPad::GetPad(0)->ArePlayerControlsDisabled();
}

static bool
CanShootAtCar(CPed *ped, CWeaponInfo *wepInfo, float wepRange, float distWithTargetSc)
{
	return ped->m_attackTimer < CTimer::GetTimeInMilliseconds() && wepInfo->m_eWeaponFire != WEAPON_FIRE_MELEE
		&& distWithTargetSc < wepRange && distWithTargetSc > 3.0f;
}

static bool
IsCopNextToPlayer(CPed *ped, float distWithTargetSc)
{
	return ped->m_nPedType == PEDTYPE_COP && distWithTargetSc < 1.5f && ped->m_pedInObjective->IsPlayer();
}

static bool
CanFollowTarget(CPed *ped, bool killPlayerInNoPoliceZone)
{
	return !ped->bKindaStayInSamePlace && !ped->bStopAndShoot && ped->m_nPedState != PED_ATTACK && !killPlayerInNoPoliceZone;
}

static bool
ShouldGetCloserToTarget(CPed *ped, float wepRange, float distWithTargetSc)
{
	return distWithTargetSc > wepRange
		|| ped->m_pedInObjective->m_getUpTimer > CTimer::GetTimeInMilliseconds()
		|| ped->m_pedInObjective->m_nPedState == PED_ARRESTED
		|| ped->m_pedInObjective->EnteringCar() && distWithTargetSc < 3.0f
		|| distWithTargetSc > ped->m_distanceToCountSeekDone && !ped->CanSeeEntity(ped->m_pedInObjective);
}

static bool
CanAttackTarget(CPed *ped, float wepRange, float distWithTargetSc)
{
	return ped->m_attackTimer < CTimer::GetTimeInMilliseconds()
		&& distWithTargetSc < wepRange && ped->m_pedInObjective->m_nPedState != PED_GETUP && ped->m_pedInObjective->m_nPedState != PED_DRAG_FROM_CAR;
}

static bool
CanStartSeekingTarget(CPed *ped, bool killPlayerInNoPoliceZone)
{
	return ped->m_nPedState != PED_SEEK_ENTITY && ped->m_nPedState != PED_SEEK_POS
		&& !ped->bStopAndShoot && !killPlayerInNoPoliceZone && !ped->bKindaStayInSamePlace;
}

static bool
IsTooCloseForGun(CWeaponInfo *wepInfo, float wepRange, float distWithTargetSc)
{
	return distWithTargetSc < 2.5f && wepRange > 5.0f
		&& wepInfo->m_eWeaponFire != WEAPON_FIRE_MELEE;
}

static bool
IsCopInGunfight(CPed *ped)
{
	return ped->m_nPedType == PEDTYPE_COP && !ped->m_pedInObjective->GetWeapon()->IsTypeMelee() && !ped->GetWeapon()->IsTypeMelee();
}

static bool
CanWalkToCar(CPed *ped, bool killPlayerInNoPoliceZone)
{
	return ped->m_nPedState != PED_ATTACK && !ped->bKindaStayInSamePlace && !killPlayerInNoPoliceZone;
}

static bool
NeedsGunForSpeedingPlayer(CPed *ped)
{
	return ped->m_pedInObjective->IsPlayer()
		&& FindPlayerPed()->m_bSpeedTimerFlag
		&& (ped->IsGangMember() || ped->m_nPedType == PEDTYPE_COP)
		&& ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED;
}

static bool
MustKeepLongDistance(CPed *ped)
{
	return ped->GetWeapon()->m_eWeaponType > WEAPONTYPE_COLT45
		|| ped->m_fleeFrom && ped->m_fleeFrom->IsObject();
}

static void
ChooseDistanceBehindObstacle(CPed *ped, float &maxDistToKeep)
{
	if (ped->bObstacleShowedUpDuringKillObjective) {
		if (ped->m_nPedType == PEDTYPE_COP) {
			if (MustKeepLongDistance(ped)) {
				maxDistToKeep = 6.0f;
			} else if (ped->m_fleeFrom && ped->m_fleeFrom->IsVehicle()) {
				maxDistToKeep = 4.0f;
			} else {
				maxDistToKeep = 2.0f;
			}
		} else {
			maxDistToKeep = 2.0f;
		}
	}
}

static void
SeekPedOverPathNodes(CPed *ped, CVector &bestCoords)
{
	ped->m_vecSeekPos = ped->m_pedInObjective->GetPosition();

	if (!ped->m_pNextPathNode)
		ped->FindBestCoordsFromNodes(ped->m_vecSeekPos, &bestCoords);

	if (ped->m_pNextPathNode)
		ped->m_vecSeekPos = ped->m_pNextPathNode->GetPosition();
}

static void
SetRangeOfUnarmedAttack(CPed *ped, float &wepRange)
{
	if (ped->m_nPedState == PED_FIGHT) {
		if (!ped->IsPlayer() && !(ped->m_pedStats->m_flags & STAT_CAN_KICK))
			wepRange = 2.0f;
	} else {
		wepRange = 1.3f;
	}
}

static void
FindDirectionToTarget(CPed *ped, const CVector &ourHead, CVector &target)
{
	if (ped->m_pedInObjective->IsPed())
		ped->m_pedInObjective->m_pedIK.GetComponentPosition(target, PED_MID);
	else
		target = ped->m_pedInObjective->GetPosition();

	target -= ourHead;
}

static float
GetDistanceToKeep(CPed *ped, float &wepRange)
{
	float maxDistToKeep;
	if (ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED) {
		maxDistToKeep = wepRange / 3.0f;
	} else {
		SetRangeOfUnarmedAttack(ped, wepRange);
		maxDistToKeep = wepRange;
	}
	if (ped->m_pedInObjective->m_getUpTimer > CTimer::GetTimeInMilliseconds() && maxDistToKeep < 2.5f) {
		maxDistToKeep = 2.5f;
	}
	return maxDistToKeep;
}

static void
ShootAtCarOfTarget(CPed *ped, CVehicle *vehOfTarget, CWeaponInfo *wepInfo, float distWithTargetSc)
{
	// I hope so
	CVector ourHead = ped->GetMatrix() * CVector(0.5f, 0.0f, 0.6f);
	CVector maxShotPos = vehOfTarget->GetPosition() - ourHead;
	maxShotPos *= wepInfo->m_fRange / maxShotPos.Magnitude();
	maxShotPos += ourHead;

	CColPoint foundCol;
	CEntity *foundEnt;

	CWorld::bIncludeDeadPeds = true;
	CWorld::ProcessLineOfSight(ourHead, maxShotPos, foundCol, foundEnt, true, true, true, true, false, true, false);
	CWorld::bIncludeDeadPeds = false;
	if (foundEnt == vehOfTarget) {
		ped->SetAttack(vehOfTarget);
		ped->SetWeaponLockOnTarget(vehOfTarget);
		ped->SetShootTimer(CGeneral::GetRandomNumberInRange(500, 2000));
		if (distWithTargetSc <= ped->m_distanceToCountSeekDone) {
			ped->SetAttackTimer(CGeneral::GetRandomNumberInRange(200, 500));
			ped->SetMoveState(PEDMOVE_STILL);
		} else {
			ped->SetAttackTimer(CGeneral::GetRandomNumberInRange(2000, 5000));
		}
	}
}

static void
GetCloserToTarget(CPed *ped, float maxDistToKeep)
{
	if (ped->bUsePedNodeSeek) {
		CVector bestCoords(0.0f, 0.0f, 0.0f);
		SeekPedOverPathNodes(ped, bestCoords);

		ped->SetSeek(ped->m_vecSeekPos, ped->m_distanceToCountSeekDone);
	} else {
		ped->SetSeek(ped->m_pedInObjective, maxDistToKeep);
	}
}

static void
TakeGunForSpeedingPlayer(CPed *ped)
{
	if (NeedsGunForSpeedingPlayer(ped)) {
		ped->GiveWeapon(WEAPONTYPE_COLT45, 1000);
		ped->SetCurrentWeapon(WEAPONTYPE_COLT45);
	}
}

static void
HitTarget(CPed *ped)
{
	ped->SetMoveState(PEDMOVE_STILL);
	ped->SetAttack(ped->m_pedInObjective);
	ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(
		ped->m_pedInObjective->GetPosition().x, ped->m_pedInObjective->GetPosition().y,
		ped->GetPosition().x, ped->GetPosition().y);
	ped->SetShootTimer(CGeneral::GetRandomNumberInRange(0.0f, 500.0f));
	ped->SetAttackTimer(CGeneral::GetRandomNumberInRange(0.0f, 1500.0f));
	ped->bObstacleShowedUpDuringKillObjective = false;
}

static CEntity *
FindEntityInLineOfFire(CPed *ped, CWeaponInfo *wepInfo)
{
	CVector target;
	CVector ourHead = ped->GetMatrix() * CVector(0.5f, 0.0f, 0.6f);
	FindDirectionToTarget(ped, ourHead, target);
	target *= wepInfo->m_fRange / target.Magnitude();
	target += ourHead;

	CColPoint foundCol;
	CEntity *foundEnt = nil;

	CWorld::bIncludeDeadPeds = true;
	CWorld::ProcessLineOfSight(ourHead, target, foundCol, foundEnt, true, true, true, true, false, true, false);
	CWorld::bIncludeDeadPeds = false;
	return foundEnt;
}

static void
ShootAtTarget(CPed *ped, float distWithTargetSc, float maxDistToKeep)
{
	ped->SetAttack(ped->m_pedInObjective);
	ped->SetWeaponLockOnTarget(ped->m_pedInObjective);
	ped->SetShootTimer(CGeneral::GetRandomNumberInRange(500.0f, 2000.0f));

	int time;
	if (distWithTargetSc <= maxDistToKeep)
		time = CGeneral::GetRandomNumberInRange(100.0f, 500.0f);
	else
		time = CGeneral::GetRandomNumberInRange(1500.0f, 3000.0f);

	ped->SetAttackTimer(time);
	ped->bObstacleShowedUpDuringKillObjective = false;
}

static void
StopToAim(CPed *ped)
{
	if (ped->m_nPedState != PED_AIM_GUN && !ped->bDuckAndCover) {
		ped->m_attackTimer = CTimer::GetTimeInMilliseconds();
		ped->SetIdle();
	}
}

static void
FollowTarget(CPed *ped, float maxDistToKeep, bool killPlayerInNoPoliceZone)
{
	if (CanStartSeekingTarget(ped, killPlayerInNoPoliceZone)) {
		ped->Say(SOUND_PED_ATTACK);
		ped->SetSeek(ped->m_pedInObjective, maxDistToKeep);
		ped->bIsRunning = true;
	}
}

static void
AimOrFollowTarget(CPed *ped, float distWithTargetSc, float maxDistToKeep, bool killPlayerInNoPoliceZone)
{
	if (distWithTargetSc <= maxDistToKeep) {
		ped->SetMoveState(PEDMOVE_STILL);
		ped->bIsPointingGunAt = true;
		StopToAim(ped);
	} else {
		FollowTarget(ped, maxDistToKeep, killPlayerInNoPoliceZone);
	}
}

static void
DuckDown(CPed *ped, CAnimBlendAssociation *duckAnim)
{
	if (!duckAnim || duckAnim->blendDelta < 0.0f) {
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_DOWN, 4.0f);
		ped->bIsDucking = true;
	}
}

static void
WaitForClearShot(CPed *ped, CEntity *foundEnt)
{
	if (foundEnt->IsPed()) {
		ped->SetAttackTimer(CGeneral::GetRandomNumberInRange(500.0f, 1000.0f));
		ped->bObstacleShowedUpDuringKillObjective = false;
	} else {
		if (foundEnt->IsObject()) {
			ped->SetAttackTimer(CGeneral::GetRandomNumberInRange(200.0f, 400.0f));
			ped->bObstacleShowedUpDuringKillObjective = true;
		} else if (foundEnt->IsVehicle()) {
			ped->SetAttackTimer(CGeneral::GetRandomNumberInRange(400.0f, 600.0f));
			ped->bObstacleShowedUpDuringKillObjective = true;
		} else {
			ped->SetAttackTimer(CGeneral::GetRandomNumberInRange(700.0f, 1200.0f));
			ped->bObstacleShowedUpDuringKillObjective = true;
		}
	}

	ped->m_fleeFrom = foundEnt;
	ped->m_fleeFrom->RegisterReference((CEntity**) &ped->m_fleeFrom);
}

static void
RunToCarOfTarget(CPed *ped, CVehicle *vehOfTarget)
{
	if (ped->m_nPedType == PEDTYPE_COP || vehOfTarget->bIsBus) {
		ped->GoToNearestDoor(vehOfTarget);
	} else {
		ped->m_vehDoor = 0;
		if (ped->m_pedInObjective == vehOfTarget->pDriver || vehOfTarget->bIsBus) {
			ped->m_vehDoor = CAR_DOOR_LF;
		} else if (ped->m_pedInObjective == vehOfTarget->pPassengers[0]) {
			ped->m_vehDoor = CAR_DOOR_RF;
		} else if (ped->m_pedInObjective == vehOfTarget->pPassengers[1]) {
			ped->m_vehDoor = CAR_DOOR_LR;
		} else if (ped->m_pedInObjective == vehOfTarget->pPassengers[2]) {
			ped->m_vehDoor = CAR_DOOR_RR;
		}
		// Unused
		// ped->GetPositionToOpenCarDoor(vehOfTarget, ped->m_vehDoor);
		ped->SetSeekCar(vehOfTarget, ped->m_vehDoor);
		ped->SetMoveState(PEDMOVE_RUN);
	}
}

static void
AimPastObstacle(CPed *ped, CEntity *foundEnt)
{
	if (foundEnt) {
		WaitForClearShot(ped, foundEnt);
	}
	ped->SetPointGunAt(ped->m_pedInObjective);
}

static void
CloseInOnTarget(CPed *ped, float wepRange, float distWithTargetSc, float &maxDistToKeep)
{
	if (ped->m_pedInObjective->EnteringCar())
		maxDistToKeep = 2.0f;

	GetCloserToTarget(ped, maxDistToKeep);
	ped->bCrouchWhenShooting = false;
	if (ped->m_pedInObjective->m_pCurrentPhysSurface && distWithTargetSc < 5.0f) {
		if (wepRange <= 5.0f) {
			TakeGunForSpeedingPlayer(ped);
		} else {
			ped->bStopAndShoot = true;
		}
		ped->SetMoveState(PEDMOVE_STILL);
		ped->SetMoveAnim();
		return;
	}
	ped->bStopAndShoot = false;
	ped->SetMoveAnim();
}

static bool
LeavesPlayerAlone(CPed *ped)
{
	if (ped->m_pedInObjective->IsPlayer()) {
		CPlayerPed *player = FindPlayerPed();
		if (ShouldLeavePlayerAlone(ped, player)) {

			if (ped->m_nPedState != PED_ARREST_PLAYER)
				ped->SetIdle();

			return true;
		}
	}
	return false;
}

static bool
ArrestsPlayer(CPed *ped, float distWithTargetSc)
{
	if (IsCopNextToPlayer(ped, distWithTargetSc)) {
		if (ped->m_pedInObjective->m_getUpTimer > CTimer::GetTimeInMilliseconds()
			|| ped->m_pedInObjective->m_nPedState == PED_DRAG_FROM_CAR) {

			((CCopPed*)ped)->SetArrestPlayer(ped->m_pedInObjective);
			return true;
		}
	}
	return false;
}

static void
ShootWhenLineIsClear(CPed *ped, CWeaponInfo *wepInfo, float distWithTargetSc, float maxDistToKeep)
{
	CEntity *foundEnt = FindEntityInLineOfFire(ped, wepInfo);
	if (foundEnt == ped->m_pedInObjective) {
		ShootAtTarget(ped, distWithTargetSc, maxDistToKeep);

	} else {
		AimPastObstacle(ped, foundEnt);
	}
}

static bool
DucksOrStaysDucked(CPed *ped)
{
	if (!ped->bIsDucking) {
		CAnimBlendAssociation* duckAnim = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_DUCK_DOWN);
		DuckDown(ped, duckAnim);
		return true;
	} else {
		CAnimBlendAssociation* duckAnim = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_DUCK_DOWN);
		if (!duckAnim || duckAnim->blendDelta < 0.0f) {
			ped->bIsDucking = false;
		} else {
			return true;
		}
	}
	return false;
}

static bool
DucksOnTheSpot(CPed *ped)
{
	// This is weird...
	if (ped->bNotAllowedToDuck && ped->bKindaStayInSamePlace) {
		if (DucksOrStaysDucked(ped))
			return true;
	}
	return false;
}

static void
HitTargetWithGun(CPed *ped)
{
	ped->SetAttack(ped->m_pedInObjective);
	if (ped->m_attackTimer < CTimer::GetTimeInMilliseconds()) {
		int time = CGeneral::GetRandomNumberInRange(500.0f, 1000.0f);
		ped->SetAttackTimer(time);
		ped->SetShootTimer(time - 500);
	}
	ped->SetMoveState(PEDMOVE_STILL);
}

static void
LookAtTarget(CPed *ped)
{
	if (ped->m_nMoveState == PEDMOVE_STILL && ped->IsPedInControl()) {
		ped->SetLookFlag(ped->m_pedInObjective, false);
		ped->TurnBody();
	}
}

static bool
StandsUpFromDucking(CPed *ped)
{
	CAnimBlendAssociation *duckAnim = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_DUCK_DOWN);
	if (duckAnim) {
		duckAnim->blendDelta = -2.0f;
		return true;
	}
	ped->bIsDucking = false;
	return false;
}

static bool
FindsBetterPlace(CPed *ped, float distWithTargetSc, float maxDistToKeep, bool killPlayerInNoPoliceZone)
{
	if (!ped->m_pedInObjective->m_pCurrentPhysSurface)
		ped->bStopAndShoot = false;

	if (ped->m_nPedState != PED_ATTACK && ped->m_nPedState != PED_FIGHT) {

		if (DucksOnTheSpot(ped))
			return true;
		ChooseDistanceBehindObstacle(ped, maxDistToKeep);
		AimOrFollowTarget(ped, distWithTargetSc, maxDistToKeep, killPlayerInNoPoliceZone);
	}
	return false;
}

static bool
CannotStartToKill(CPed *ped)
{
	if (ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT && ped->InVehicle()) {
		ped->SetObjective(OBJECTIVE_LEAVE_CAR, ped->m_pMyVehicle);
		return true;
	}
	if (!ped->m_pedInObjective || ped->m_pedInObjective->DyingOrDead()) {
		ped->ClearLookFlag();
		ped->bObjectiveCompleted = true;
		ped->SetMoveAnim();
		return true;
	}
	return false;
}

static bool
WaitsAfterLeavingCar(CPed *ped)
{
	if (ped->m_leaveCarTimer > CTimer::GetTimeInMilliseconds() && !ped->bKindaStayInSamePlace) {
		ped->SetMoveState(PEDMOVE_STILL);
		return true;
	}
	return false;
}

static bool
FleesFromPlayersCops(CPed *ped)
{
	if (ShouldFleeFromPlayersCops(ped)) {
		ped->SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
		return true;
	}
	return false;
}

static void
TurnToTarget(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() > ped->m_nPedStateTimer)
		ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(ped->m_pedInObjective->GetPosition().x, ped->m_pedInObjective->GetPosition().y, ped->GetPosition().x, ped->GetPosition().y);
}

// What decides how a ped attacks somebody in a car: the weapon, the distance and the zone
struct CarAttack
{
	CWeaponInfo *wepInfo;
	float wepRange;
	float distWithTargetSc;
	bool killPlayerInNoPoliceZone;
};

static void
AttackCarOfTarget(CPed *ped, CVehicle *vehOfTarget, const CarAttack &attack)
{
	if (CanShootAtCar(ped, attack.wepInfo, attack.wepRange, attack.distWithTargetSc)) {

		ShootAtCarOfTarget(ped, vehOfTarget, attack.wepInfo, attack.distWithTargetSc);
	} else if (CanWalkToCar(ped, attack.killPlayerInNoPoliceZone)) {
		if (vehOfTarget) {
			RunToCarOfTarget(ped, vehOfTarget);
		}
	}
}

// What decides how a ped attacks somebody on foot: the weapon, the distances and the zone
struct FootAttack
{
	CWeaponInfo *wepInfo;
	float wepRange;
	float distWithTargetSc;
	float maxDistToKeep;
	bool killPlayerInNoPoliceZone;
};

static bool
StandsUpToAttack(CPed *ped, const FootAttack &attack)
{
	if (ped->bIsDucking) {
		if (StandsUpFromDucking(ped))
			return true;
	} else if (attack.wepRange <= 5.0f) {
		HitTarget(ped);

	} else {
		ShootWhenLineIsClear(ped, attack.wepInfo, attack.distWithTargetSc, attack.maxDistToKeep);
	}
	return false;
}

static bool
AttackOrFindBetterPlace(CPed *ped, const FootAttack &attack)
{
	if (CanAttackTarget(ped, attack.wepRange, attack.distWithTargetSc)) {
		if (StandsUpToAttack(ped, { attack.wepInfo, attack.wepRange, attack.distWithTargetSc, attack.maxDistToKeep, attack.killPlayerInNoPoliceZone }))
			return true;
	} else {
		if (FindsBetterPlace(ped, attack.distWithTargetSc, attack.maxDistToKeep, attack.killPlayerInNoPoliceZone))
			return true;
	}
	return false;
}

static bool
IsDoneWithTarget(CPed *ped)
{
	if (ped->m_pedInObjective->m_fHealth <= 0.0f) {
		ped->bObjectiveCompleted = true;
		ped->bScriptObjectiveCompleted = true;
		ped->SetMoveAnim();
		return true;
	}
	return false;
}

// How far the weapon reaches, and how far away the target is
struct TargetDistances
{
	float wepRange;
	float distWithTargetSc;
};

static bool
GetsCloserToTarget(CPed *ped, bool killPlayerInNoPoliceZone, const TargetDistances &distances, float maxDistToKeep)
{
	if (CanFollowTarget(ped, killPlayerInNoPoliceZone)) {
		if (ShouldGetCloserToTarget(ped, distances.wepRange, distances.distWithTargetSc)) {

			CloseInOnTarget(ped, distances.wepRange, distances.distWithTargetSc, maxDistToKeep);
			return true;
		}
	}
	return false;
}

static bool
TakesCoverFromTarget(CPed *ped, bool killPlayerInNoPoliceZone)
{
	if (!ped->bNotAllowedToDuck || killPlayerInNoPoliceZone) {
		if (IsCopInGunfight(ped))
			ped->bNotAllowedToDuck = true;
	} else {
		if (!ped->m_pedInObjective->bInVehicle) {
			if (ped->m_pedInObjective->GetWeapon()->IsTypeMelee() || ped->GetWeapon()->IsTypeMelee()) {
				ped->bNotAllowedToDuck = false;
				ped->bCrouchWhenShooting = false;
			} else if (ped->DuckAndCover()) {
				return true;
			}
		} else {
			ped->bNotAllowedToDuck = false;
			ped->bCrouchWhenShooting = false;
		}
	}
	return false;
}

static void
AttackCarUnlessTaken(CPed *ped, CVehicle *vehOfTarget, const CarAttack &attack)
{
	if (ped->m_nPedState != PED_CARJACK) {
		if (ped->m_pedInObjective->m_nPedState != PED_ARRESTED) {
			AttackCarOfTarget(ped, vehOfTarget, { attack.wepInfo, attack.wepRange, attack.distWithTargetSc, attack.killPlayerInNoPoliceZone });
		}
	}
}

bool
CPed::KillOnFoot(const CVector &distWithTarget)
{
	bool killPlayerInNoPoliceZone = false;
	if (CannotStartToKill(this))
		return true;
	if (m_pedInObjective->IsPlayer() && CCullZones::NoPolice())
		killPlayerInNoPoliceZone = true;

	if (TakesCoverFromTarget(this, killPlayerInNoPoliceZone))
		return true;
	if (WaitsAfterLeavingCar(this))
		return true;
	if (LeavesPlayerAlone(this))
		return true;
	CWeaponInfo *wepInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	float wepRange = wepInfo->m_fRange;
	float maxDistToKeep;
	maxDistToKeep = GetDistanceToKeep(this, wepRange);
	if (FleesFromPlayersCops(this))
		return true;
	if (IsDoneWithTarget(this))
		return true;
	float distWithTargetSc = distWithTarget.Magnitude();
	if (m_pedInObjective->bInVehicle && m_pedInObjective->m_nPedState != PED_DRAG_FROM_CAR) {
		CVehicle *vehOfTarget = m_pedInObjective->m_pMyVehicle;
		if (IsCarOfTargetOutOfReach(this, vehOfTarget)) {
			SetIdle();
			return false;
		}
		SetLookFlag(vehOfTarget, false);
		AttackCarUnlessTaken(this, vehOfTarget, { wepInfo, wepRange, distWithTargetSc, killPlayerInNoPoliceZone });
		SetMoveAnim();
		return true;
	}
	LookAtTarget(this);
	if (ArrestsPlayer(this, distWithTargetSc))
		return false;
	if (GetsCloserToTarget(this, killPlayerInNoPoliceZone, { wepRange, distWithTargetSc }, maxDistToKeep))
		return true;
	if (AttackOrFindBetterPlace(this, { wepInfo, wepRange, distWithTargetSc, maxDistToKeep, killPlayerInNoPoliceZone }))
		return true;


	if (IsTooCloseForGun(wepInfo, wepRange, distWithTargetSc)) {

		HitTargetWithGun(this);
	}
	TurnToTarget(this);

	
	SetMoveAnim();

	return true;
}
