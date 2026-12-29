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
#include "PedKillTactics.h"

static bool
IsNotReadyToKill(CPed *ped)
{
	if (WaitsAfterLeavingCar(ped))
		return true;
	if (LeavesPlayerAlone(ped))
		return true;
	return false;
}

static bool
GivesUpTarget(CPed *ped)
{
	if (FleesFromPlayersCops(ped))
		return true;
	if (IsDoneWithTarget(ped))
		return true;
	return false;
}

static bool
KillInCar(CPed *ped, const CarAttack &attack)
{
	CVehicle *vehOfTarget = ped->m_pedInObjective->m_pMyVehicle;
	if (IsCarOfTargetOutOfReach(ped, vehOfTarget)) {
		ped->SetIdle();
		return false;
	}
	ped->SetLookFlag(vehOfTarget, false);
	AttackCarUnlessTaken(ped, vehOfTarget, attack);
	ped->SetMoveAnim();
	return true;
}

static bool
IsTargetSafeInCar(CPed *ped)
{
	return ped->m_pedInObjective->bInVehicle && ped->m_pedInObjective->m_nPedState != PED_DRAG_FROM_CAR;
}

static void
LookForNoPoliceZone(CPed *ped, bool &killPlayerInNoPoliceZone)
{
	if (ped->m_pedInObjective->IsPlayer() && CCullZones::NoPolice())
		killPlayerInNoPoliceZone = true;
}

static bool
IsKeptFromKilling(CPed *ped, bool killPlayerInNoPoliceZone)
{
	return TakesCoverFromTarget(ped, killPlayerInNoPoliceZone) || IsNotReadyToKill(ped);
}

static void
FaceOrHitTarget(CPed *ped, CWeaponInfo *wepInfo, float wepRange, float distWithTargetSc)
{
	if (IsTooCloseForGun(wepInfo, wepRange, distWithTargetSc)) {
		HitTargetWithGun(ped);
	}
	TurnToTarget(ped);
}

bool
CPed::KillOnFoot(const CVector &distWithTarget)
{
	bool killPlayerInNoPoliceZone = false;
	if (CannotStartToKill(this))
		return true;
	LookForNoPoliceZone(this, killPlayerInNoPoliceZone);

	if (IsKeptFromKilling(this, killPlayerInNoPoliceZone))
		return true;
	CWeaponInfo *wepInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	float wepRange = wepInfo->m_fRange;
	float maxDistToKeep;
	maxDistToKeep = GetDistanceToKeep(this, wepRange);
	if (GivesUpTarget(this))
		return true;
	float distWithTargetSc = distWithTarget.Magnitude();
	if (IsTargetSafeInCar(this)) {
		return KillInCar(this, { wepInfo, wepRange, distWithTargetSc, killPlayerInNoPoliceZone });
	}
	LookAtTarget(this);
	if (ArrestsPlayer(this, distWithTargetSc))
		return false;
	if (GetsCloserToTarget(this, killPlayerInNoPoliceZone, { wepRange, distWithTargetSc }, maxDistToKeep))
		return true;
	if (AttackOrFindBetterPlace(this, { wepInfo, wepRange, distWithTargetSc, maxDistToKeep, killPlayerInNoPoliceZone }))
		return true;


	FaceOrHitTarget(this, wepInfo, wepRange, distWithTargetSc);

	
	SetMoveAnim();

	return true;
}
