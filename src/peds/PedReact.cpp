#include "common.h"
#include "harness.h"
#include "main.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "Wanted.h"
#include "AnimBlendAssociation.h"
#include "DMAudio.h"
#include "General.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Camera.h"
#include "PedPlacement.h"
#include "ZoneCull.h"
#include "Pad.h"
#include "Pickups.h"
#include "Train.h"
#include "PedRoutes.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "WaterLevel.h"
#include "CarAI.h"
#include "Zones.h"
#include "Cranes.h"

static bool
IsWeaponToSelect(eWeaponType weaponType)
{
	return weaponType == WEAPONTYPE_BASEBALLBAT || weaponType == WEAPONTYPE_COLT45 || weaponType == WEAPONTYPE_UZI || weaponType == WEAPONTYPE_SHOTGUN ||
		weaponType == WEAPONTYPE_M16 || weaponType == WEAPONTYPE_SNIPERRIFLE || weaponType == WEAPONTYPE_ROCKETLAUNCHER;
}

// Only used while deciding which gun ped should switch to, if no ammo left.
bool
CPed::SelectGunIfArmed(void)
{
	for (int i = 0; i < m_maxWeaponTypeAllowed; i++) {
		if (GetWeapon(i).m_nAmmoTotal > 0) {
			eWeaponType weaponType = GetWeapon(i).m_eWeaponType;
			if (IsWeaponToSelect(weaponType)) {
				SetCurrentWeapon(i);
				return true;
			}
		}
	}
	SetCurrentWeapon(WEAPONTYPE_UNARMED);
	return false;
}

static bool
IsIndifferentToGuns(CPed *ped)
{
	return ped->IsPlayer() || !ped->IsPedInControl() || ped->CharCreatedBy == MISSION_CHAR;
}

static bool
WillCower(CPed *ped)
{
	return ped->m_pedStats->m_flags & STAT_GUN_PANIC
		&& (ped->m_nPedState != PED_ATTACK || ped->GetWeapon()->IsTypeMelee())
		&& ped->m_nPedState != PED_FLEE_ENTITY && ped->m_nPedState != PED_AIM_GUN;
}

static bool
HasHandsUp(CPed *ped)
{
	return ped->m_nWaitState == WAITSTATE_PLAYANIM_HANDSUP ||
	       ped->m_nWaitState == WAITSTATE_PLAYANIM_HANDSCOWER;
}

static bool
HasReactedOrIsTooFar(CPed *ped, CPed *pedWithGun)
{
	return HasHandsUp(ped) ||
		(ped->GetPosition() - pedWithGun->GetPosition()).MagnitudeSqr2D() > 225.0f;
}

static void
LookAtGunman(CPed *ped, CPed *pedWithGun)
{
	ped->m_pLookTarget = pedWithGun;
	ped->m_pLookTarget->RegisterReference((CEntity **) &ped->m_pLookTarget);
	ped->SetMoveState(PEDMOVE_NONE);
}

static void
FleeFromGunman(CPed *ped, CPed *pedWithGun)
{
	if (ped->m_nPedState == PED_FLEE_ENTITY) {
		ped->m_fleeFrom = pedWithGun;
		ped->m_fleeFrom->RegisterReference((CEntity **) &ped->m_fleeFrom);
	}
}

static void
StopAndLookAtGunman(CPed *ped, CPed *pedWithGun)
{
	LookAtGunman(ped, pedWithGun);
	FleeFromGunman(ped, pedWithGun);
}

static bool
IsNewThreatFromPlayer(CPed *ped, CPed *pedWithGun)
{
	return pedWithGun->IsPlayer() && ped->m_fleeFrom != pedWithGun;
}

static bool
CanReactToGun(CPed *ped, CPed *pedWithGun)
{
	return (ped->m_nPedState != PED_ATTACK || ped->GetWeapon()->IsTypeMelee())
		&& (ped->m_nPedState != PED_FLEE_ENTITY || IsNewThreatFromPlayer(ped, pedWithGun));
}

static bool
IsMedicOrFireman(CPed *ped)
{
	return ped->m_nPedType == PEDTYPE_EMERGENCY || ped->m_nPedType == PEDTYPE_FIREMAN;
}

static bool
DropsMoneyFor(CPed *ped, CPed *pedWithGun)
{
	return FindPlayerPed() == pedWithGun && ped->bRichFromMugging;
}

static bool
IsNotAimingYet(CPed *ped)
{
	return ped->m_nPedState != PED_AIM_GUN && ped->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT;
}

static void
DropMoney(CPed *ped, float pickupX, float pickupY, int moneyPerPickup)
{
	bool found = false;
	float groundZ = CWorld::FindGroundZFor3DCoord(pickupX, pickupY, ped->GetPosition().z, &found) + 0.5f;
	if (found) {
		CPickups::GenerateNewOne(CVector(pickupX, pickupY, groundZ), MI_MONEY, PICKUP_MONEY, moneyPerPickup + (CGeneral::GetRandomNumber() & 7));
	}
}

static void
WarnGangOrColleagues(CPed *ped, CPed *pedWithGun)
{
	if (ped->IsGangMember() || IsMedicOrFireman(ped)) {
		ped->RegisterThreatWithGangPeds(pedWithGun);
	}
}

static void
DropMoneyAround(CPed *ped, int money)
{
	int pickupCount = money / 40 + 1;
	int moneyPerPickup = money / pickupCount;

	for (int i = 0; i < pickupCount; i++) {
		float pickupX = 1.5f * Sin((CGeneral::GetRandomNumber() % 256)/256.0f * TWOPI) + ped->GetPosition().x;
		float pickupY = 1.5f * Cos((CGeneral::GetRandomNumber() % 256)/256.0f * TWOPI) + ped->GetPosition().y;
		DropMoney(ped, pickupX, pickupY, moneyPerPickup);
	}
}

static bool
PutsHandsUp(CPed *ped, CPed *pedWithGun)
{
	return ped->m_nPedType != PEDTYPE_COP
		&& CanReactToGun(ped, pedWithGun)
		&& IsNotAimingYet(ped);
}

static bool
IgnoresGun(CPed *ped, CPed *pedWithGun)
{
	if (HasReactedOrIsTooFar(ped, pedWithGun))
		return true;

	if (ped->m_leader) {
		if (FindPlayerPed() == ped->m_leader)
			return true;

		ped->ClearLeader();
	}
	return false;
}

static void
PutHandsUp(CPed *ped, CPed *pedWithGun, int &waitTime)
{
	waitTime = CGeneral::GetRandomNumberInRange(3000, 6000);
	ped->SetWaitState(WAITSTATE_PLAYANIM_HANDSUP, &waitTime);
	ped->Say(SOUND_PED_HANDS_UP);
	StopAndLookAtGunman(ped, pedWithGun);

	if (DropsMoneyFor(ped, pedWithGun)) {
		int money = CGeneral::GetRandomNumberInRange(100, 300);
		DropMoneyAround(ped, money);
		ped->bRichFromMugging = false;
	}
}

static bool
DucksAsCop(CPed *ped, CPed *pedWithGun)
{
	if (ped->m_nPedType == PEDTYPE_COP) {
		if (pedWithGun->IsPlayer()) {
			((CPlayerPed*)pedWithGun)->m_pWanted->SetWantedLevelNoDrop(2);
			if (ped->bCrouchWhenShooting || ped->bKindaStayInSamePlace) {
				ped->SetDuck(CGeneral::GetRandomNumberInRange(1000, 3000));
				return true;
			}
		}
	}
	return false;
}

void
CPed::ReactToPointGun(CEntity *entWithGun)
{
	CPed *pedWithGun = (CPed*)entWithGun;
	int waitTime;

	if (IsIndifferentToGuns(this))
		return;

	if (m_leader == pedWithGun)
		return;

	if (IgnoresGun(this, pedWithGun))
		return;
	if (WillCower(this)) {

		waitTime = CGeneral::GetRandomNumberInRange(3000, 6000);
		SetWaitState(WAITSTATE_PLAYANIM_HANDSCOWER, &waitTime);
		Say(SOUND_PED_HANDS_COWER);
		LookAtGunman(this, pedWithGun);

	} else if (m_nPedType != pedWithGun->m_nPedType) {
		WarnGangOrColleagues(this, pedWithGun);

		if (DucksAsCop(this, pedWithGun))
			return;

		if (PutsHandsUp(this, pedWithGun)) {
			PutHandsUp(this, pedWithGun, waitTime);
		}
	}
}

#ifdef VC_PED_PORTS
static bool
IsInCarBeingDriven(CPed *ped)
{
	return ped->m_nPedState == PED_DRIVING && ped->InVehicle()
	       && (ped->m_pMyVehicle->pDriver == ped || ped->m_pMyVehicle->pDriver && ped->m_pMyVehicle->pDriver->m_nPedState == PED_DRIVING && ped->m_pMyVehicle->pDriver->m_objective != OBJECTIVE_LEAVE_CAR_AND_DIE);
}
#endif

#ifdef VC_PED_PORTS
static bool
IsRandomCarCruising(CVehicle *veh)
{
	return veh->VehicleCreatedBy == RANDOM_VEHICLE
	       && (veh->GetStatus() == STATUS_SIMPLE || veh->GetStatus() == STATUS_PHYSICS)
	       && veh->AutoPilot.m_nCarMission == MISSION_CRUISE;
}
#endif

static bool
CanReactToAttacker(CPed *ourLeader, CEntity *attacker)
{
	return ourLeader != attacker && (!ourLeader || FindPlayerPed() != ourLeader)
	       && attacker->IsPed();
}

static bool
ShouldRegisterThreatWithGang(CPed *ped)
{
	return ped->IsGangMember() || ped->m_nPedType == PEDTYPE_EMERGENCY || ped->m_nPedType == PEDTYPE_FIREMAN;
}

static void
FleeFromAttacker(CPed *ped, CPed *attackerPed)
{
	ped->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, attackerPed);
	ped->SetMoveState(PEDMOVE_RUN);
	if (attackerPed->GetWeapon()->IsTypeMelee())
		ped->Say(SOUND_PED_FLEE_RUN);
}

static bool
IsAttackedByGunman(CPed *ped, CPed *attackerPed)
{
	return !attackerPed->GetWeapon()->IsTypeMelee() && ped->GetWeapon()->IsTypeMelee();
}

static void
FightOrFleeAttacker(CPed *ped, CEntity *attacker, CPed *attackerPed)
{
	if (IsAttackedByGunman(ped, attackerPed)) {
		ped->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, attacker);
		ped->SetMoveState(PEDMOVE_RUN);
	} else {
		ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, attacker);
		ped->SetObjectiveTimer(20000);
	}
}

static void
WarnGangOfAttacker(CPed *ped, CPed *attackerPed)
{
	if (ShouldRegisterThreatWithGang(ped)) {
		ped->RegisterThreatWithGangPeds(attackerPed);
	}
}

static void
FaceOrFleeAttacker(CPed *ped, CEntity *attacker, CPed *attackerPed)
{
	if (ped->m_pedStats->m_fear <= 100 - attackerPed->m_pedStats->m_temper) {
		if (ped->m_pedStats != attackerPed->m_pedStats) {
			WarnGangOfAttacker(ped, attackerPed);
			FightOrFleeAttacker(ped, attacker, attackerPed);
		}
	} else {
		FleeFromAttacker(ped, attackerPed);
	}
}

static bool
IsPlayerHitByPed(CPed *ped, CEntity *attacker)
{
	return ped->IsPlayer() && attacker->IsPed();
}

static void
AttackAsPlayer(CPed *ped, CEntity *attacker)
{
	ped->InformMyGangOfAttack(attacker);
	ped->SetLookFlag(attacker, true);
	ped->SetLookTimer(700);
}

static bool
CanRespond(CPed *ped)
{
	return ped->IsPedInControl() && (ped->CharCreatedBy != MISSION_CHAR || ped->bRespondsToThreats);
}

#ifdef VC_PED_PORTS
static void
DriveAwayFromAttacker(CPed *ped)
{
	if (IsRandomCarCruising(ped->m_pMyVehicle)) {

		CCarCtrl::SwitchVehicleToRealPhysics(ped->m_pMyVehicle);
		ped->m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * ped->m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity;
		ped->m_pMyVehicle->SetStatus(STATUS_PHYSICS);
	}
}
#endif

static bool
DucksInDanger(CPed *ped)
{
	return ped->bCrouchWhenShooting || ped->bKindaStayInSamePlace;
}

static bool
TakesCover(CPed *ped, CPed *attackerPed)
{
	if (ped->bNotAllowedToDuck) {
		if (!attackerPed->GetWeapon()->IsTypeMelee()) {
			ped->m_duckAndCoverTimer = CTimer::GetTimeInMilliseconds();
			return true;
		}
	} else if (DucksInDanger(ped)) {
		ped->SetDuck(CGeneral::GetRandomNumberInRange(1000, 3000));
		return true;
	}
	return false;
}

void
CPed::ReactToAttack(CEntity *attacker)
{
	if (IsPlayerHitByPed(this, attacker)) {
		AttackAsPlayer(this, attacker);
		return;
	}

#ifdef VC_PED_PORTS
	if (IsInCarBeingDriven(this)) {

		DriveAwayFromAttacker(this);
	} else
#endif
	if (CanRespond(this)) {
		CPed *ourLeader = m_leader;
		if (CanReactToAttacker(ourLeader, attacker)) {

			CPed *attackerPed = (CPed*)attacker; 
			if (TakesCover(this, attackerPed))
				return;

			FaceOrFleeAttacker(this, attacker, attackerPed);
		}
	}
}
