#include "common.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "CarCtrl.h"
#include "Darkel.h"
#include "General.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Stats.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "World.h"
#include "PedInjury.h"

void
DecideWhetherLimbStays(CPed *ped, eWeaponType method, bool &dontRemoveLimb)
{
	if (ped->IsPlayer() || ped->bNoCriticalHits)
		dontRemoveLimb = true;
	else {
		switch (method) {
			case WEAPONTYPE_SNIPERRIFLE:
				dontRemoveLimb = false;
				break;
			case WEAPONTYPE_M16:
				dontRemoveLimb = false;
				break;
			case WEAPONTYPE_SHOTGUN:
				dontRemoveLimb = CGeneral::GetRandomNumber() & 7;
				break;
			default:
				dontRemoveLimb = CGeneral::GetRandomNumber() & 15;
				break;
		}
	}
}

static void
RemoveSomeBodyParts(CPed *ped, uint8 direction, bool &willLinger, int random)
{
	if (random & 1)
		ped->RemoveBodyPart(PED_UPPERARML, direction);
	if (random & 2)
		ped->RemoveBodyPart(PED_UPPERLEGR, direction);
	if (random & 4)
		ped->RemoveBodyPart(PED_HEAD, direction);
	if (random & 8)
		ped->RemoveBodyPart(PED_UPPERARMR, direction);
	if (random & 0x10)
		ped->RemoveBodyPart(PED_UPPERLEGL, direction);
	if (ped->bBodyPartJustCameOff)
		willLinger = true;
}

static void
TakeDamageFromArmour(CPed *ped, float &healthImpact)
{
	if (healthImpact < ped->m_fArmour) {
		ped->m_fArmour = ped->m_fArmour - healthImpact;
		healthImpact = 0.0f;
	} else {
		healthImpact = healthImpact - ped->m_fArmour;
		ped->m_fArmour = 0.0f;
	}
}

void
FindAnimOfHit(uint8 direction, AnimationId &dieAnim)
{
	switch (direction) {
		case 0:
			dieAnim = ANIM_STD_HIGHIMPACT_FRONT;
			break;
		case 1:
			dieAnim = ANIM_STD_HIGHIMPACT_LEFT;
			break;
		case 2:
			dieAnim = ANIM_STD_HIGHIMPACT_BACK;
			break;
		case 3:
			dieAnim = ANIM_STD_HIGHIMPACT_RIGHT;
			break;
		default:
			break;
	}
}

void
FlyFromCar(CEntity *damagedBy, eWeaponType method, float &dieDelta, float &dieSpeed)
{
	CVehicle *vehicle = (CVehicle*)damagedBy;
	if (method == WEAPONTYPE_RAMMEDBYCAR) {
		float vehSpeed = vehicle->m_vecMoveSpeed.Magnitude();
		dieDelta = 8.0f * vehSpeed + 4.0f;
	} else {
		float vehSpeed = vehicle->m_vecMoveSpeed.Magnitude();
		dieDelta = 12.0f * vehSpeed + 4.0f;
		dieSpeed = 16.0f * vehSpeed + 1.0f;
	}
}

static bool
IsNotHitFromLeft(ePedPieceTypes pedPiece, int random)
{
	return (pedPiece != PEDPIECE_LEFTARM || random <= 1)
		&& (pedPiece != PEDPIECE_MID || random != 1);
}

static bool
IsHitFromRight(ePedPieceTypes pedPiece, int random)
{
	return pedPiece == PEDPIECE_RIGHTARM && random > 1
		|| pedPiece == PEDPIECE_MID && random == 2;
}

static bool
IsNotHitFromRight(ePedPieceTypes pedPiece, int random)
{
	return (pedPiece != PEDPIECE_RIGHTARM || random <= 1)
		&& (pedPiece != PEDPIECE_MID || random != 2);
}

static void
FindAnimOfHitFromFront(ePedPieceTypes pedPiece, int random, AnimationId &dieAnim)
{
	if (IsNotHitFromLeft(pedPiece, random)) {
		if (IsHitFromRight(pedPiece, random))
	
			dieAnim = ANIM_STD_HIGHIMPACT_RIGHT;
		else
			dieAnim = ANIM_STD_HIGHIMPACT_FRONT;
	} else
		dieAnim = ANIM_STD_HIGHIMPACT_LEFT;
}

static void
FindAnimOfHitFromBack(ePedPieceTypes pedPiece, int random, AnimationId &dieAnim)
{
	if (IsNotHitFromLeft(pedPiece, random)) {
		if (IsNotHitFromRight(pedPiece, random)) {
			dieAnim = ANIM_STD_HIGHIMPACT_BACK;
		} else {
			dieAnim = ANIM_STD_SPINFORWARD_RIGHT;
		}
	} else
		dieAnim = ANIM_STD_SPINFORWARD_LEFT;
}

void
FindAnimOfCarHit(CPed *ped, ePedPieceTypes pedPiece, int random, AnimationId &dieAnim)
{
	switch (random) {
		case 0:
			FindAnimOfHitFromFront(pedPiece, random, dieAnim);

			break;
		case 1:
			if (ped->m_nPedState == PED_DIVE_AWAY)
				dieAnim = ANIM_STD_SPINFORWARD_LEFT;
			else
				dieAnim = ANIM_STD_HIGHIMPACT_LEFT;
			break;
		case 2:
			FindAnimOfHitFromBack(pedPiece, random, dieAnim);
			break;
		case 3:
			if (ped->m_nPedState == PED_DIVE_AWAY)
				dieAnim = ANIM_STD_SPINFORWARD_RIGHT;
			else
				dieAnim = ANIM_STD_HIGHIMPACT_RIGHT;
			break;
		default:
			break;
	}
}

void
DieInVehicle(CPed *ped, CPlayerPed *player)
{
	ped->m_fHealth = 0.0f;
	if (player == ped)
		ped->m_pMyVehicle->SetStatus(STATUS_PLAYER_DISABLED);

	ped->SetDie(ANIM_STD_NUM, 4.0f, 0.0f);
}

static void
LoseArmour(CPed *ped, CPlayerPed *player, float &healthImpact)
{
	if (player == ped)
		CWorld::Players[CWorld::PlayerInFocus].m_nTimeLastArmourLoss = CTimer::GetTimeInMilliseconds();

	TakeDamageFromArmour(ped, healthImpact);
}

bool
IsNotDownYet(CPed *ped, AnimationId &dieAnim, float &dieDelta, float &dieSpeed)
{
	bool detectDieAnim = true;
	if (ped->m_nPedState == PED_FALL || ped->m_nPedState == PED_GETUP) {
		if (!ped->IsPedHeadAbovePos(-0.3f)) {
			if (RpAnimBlendClumpGetFirstAssociation(ped->GetClump(), ASSOC_FRONTAL))
				dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
			else
				dieAnim = ANIM_STD_HIT_FLOOR;
			dieDelta *= 2.0f;
			dieSpeed = 0.5f;
			detectDieAnim = false;
		} else if (ped->m_nPedState == PED_FALL) {
			dieAnim = ANIM_STD_NUM;
			detectDieAnim = false;
		}
	}
	return detectDieAnim;
}

static void
RememberDamage(CPed *ped, CPlayerPed *player, eWeaponType method)
{
	if (player == ped)
		CWorld::Players[CWorld::PlayerInFocus].m_nTimeLastHealthLoss = CTimer::GetTimeInMilliseconds();

	ped->m_lastWepDam = method;
}

static bool
IsKillByPlayer(CPlayerPed *player, CEntity *damagedBy)
{
	return damagedBy == player || damagedBy && damagedBy == FindPlayerVehicle();
}

void
RegisterDeath(CPed *ped, CEntity *damagedBy, CPlayerPed *player, eWeaponType method, bool headShot)
{
	if (IsKillByPlayer(player, damagedBy)) {

		// There are PlayerInfo stuff here in VC
		CDarkel::RegisterKillByPlayer(ped, method, headShot);
		ped->m_threatEntity = player;
	} else {
		CDarkel::RegisterKillNotByPlayer(ped, method);
	}
}

static bool
IsTornApart(CPed *ped, float healthImpact)
{
	return CGame::nastyGame && !ped->IsPlayer() && !ped->bInVehicle &&
		1.0f + healthImpact > ped->m_fArmour + ped->m_fHealth;
}

float
CalcHealthImpact(CPed *ped, float damage)
{
	float healthImpact;
	if (ped->IsPlayer())
		healthImpact = damage * 0.33f;
	else
		healthImpact = damage * ped->m_pedStats->m_defendWeakness;
	return healthImpact;
}

bool
IsUntouchable(CPed *ped, eWeaponType method)
{
	return !ped->bUsesCollision && method != WEAPONTYPE_DROWNING;
}

bool
LoseLimb(CPed *ped, PedNode limb, uint8 direction)
{
	ped->RemoveBodyPart(limb, direction);
	return true;
}

#ifdef VC_PED_PORTS
static bool
IsSomebodyElse(CPed *ped, CPed *witness)
{
	return witness && witness != ped;
}

static void
TellWitness(CPed *ped, CPed *witness, CEntity *damagedBy)
{
	if (IsSomebodyElse(ped, witness) && damagedBy)
		witness->ReactToAttack(damagedBy);
}

void
StopCarOfDeadDriver(CPed *ped)
{
	if (ped->m_pMyVehicle->IsCar() && ped->m_pMyVehicle->pDriver == ped) {
		if (ped->m_pMyVehicle->GetStatus() == STATUS_SIMPLE) {
			ped->m_pMyVehicle->SetStatus(STATUS_PHYSICS);
			CCarCtrl::SwitchVehicleToRealPhysics(ped->m_pMyVehicle);
		}
		ped->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
		ped->m_pMyVehicle->AutoPilot.m_nTempAction = TEMPACT_HANDBRAKESTRAIGHT;
		ped->m_pMyVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
	}
}

void
TellPeopleInCar(CPed *ped, CEntity *damagedBy)
{
	for (int i = 0; i < ARRAY_SIZE(ped->m_pMyVehicle->pPassengers); i++) {
		CPed* passenger = ped->m_pMyVehicle->pPassengers[i];
		TellWitness(ped, passenger, damagedBy);
	}

	CPed *driverOfVeh = ped->m_pMyVehicle->pDriver;
	TellWitness(ped, driverOfVeh, damagedBy);
}
#endif

bool
SurvivesDamage(CPed *ped, float healthImpact, bool willLinger)
{
	return ped->m_fHealth - healthImpact >= 1.0f && !willLinger;
}

void
FindAnimOfShot(eWeaponType method, uint8 direction, AnimationId &dieAnim)
{
	if (method == WEAPONTYPE_SHOTGUN) {
		FindAnimOfHit(direction, dieAnim);
	} else
		dieAnim = ANIM_STD_KO_FRONT;
}

void
DieOnFoot(CPed *ped, AnimationId dieAnim, float dieDelta, float dieSpeed)
{
	ped->m_fHealth = 0.0f;
	ped->SetDie(dieAnim, dieDelta, dieSpeed);
}

void
ShieldWithArmour(CPed *ped, CPlayerPed *player, eWeaponType method, float &healthImpact)
{
	if (ped->m_fArmour != 0.0f && method != WEAPONTYPE_DROWNING) {
		LoseArmour(ped, player, healthImpact);
	}
}

void
LeaveAirWhenDrowned(CPed *ped, eWeaponType method)
{
	if (method == WEAPONTYPE_DROWNING)
		ped->bIsInTheAir = false;
}

void
RememberDamageToHealth(CPed *ped, CPlayerPed *player, eWeaponType method, float healthImpact)
{
	if (healthImpact != 0.0f) {
		RememberDamage(ped, player, method);
	}
}

#ifdef VC_PED_PORTS
void
LeaveCarOrDieInside(CPed *ped, AnimationId dieAnim, float dieDelta, float dieSpeed)
{
	if (ped->m_pMyVehicle->CanPedExitCar()) {
		ped->SetObjective(OBJECTIVE_LEAVE_CAR_AND_DIE, ped->m_pMyVehicle);
	} else {
		ped->m_fHealth = 0.0f;
		if (ped->m_pMyVehicle && ped->m_pMyVehicle->pDriver == ped) {
			ped->SetRadioStation();
			ped->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
		}
		ped->SetDie(dieAnim, dieDelta, dieSpeed);
		/*
		if (damagedBy == FindPlayerPed() && damagedBy != ped) {
			// PlayerInfo stuff
		}
		*/
	}
}

static bool
IsKilledByPlayer(CEntity *damagedBy)
{
	return damagedBy == FindPlayerPed() || damagedBy && damagedBy == FindPlayerVehicle();
}
#endif

bool
AnnoysPlayer(CPed *ped, CPlayerPed *player)
{
	if (player == ped) {
		if (!player->m_bCanBeDamaged)
			return false;

		player->AnnoyPlayerPed(false);
	}	return true;
}

void
TearApart(CPed *ped, float healthImpact, uint8 direction, bool &willLinger)
{
	if (IsTornApart(ped, healthImpact)) {

		int random = CGeneral::GetRandomNumber();
		RemoveSomeBodyParts(ped, direction, willLinger, random);
	}
}

#ifdef VC_PED_PORTS
void
RegisterKillInCar(CPed *ped, CEntity *damagedBy, eWeaponType method, bool headShot)
{
	if (IsKilledByPlayer(damagedBy)) {
		CDarkel::RegisterKillByPlayer(ped, method, headShot);
		ped->m_threatEntity = FindPlayerPed();
	} else {
		CDarkel::RegisterKillNotByPlayer(ped, method);
	}
}
#endif

void
FindAnimOfHitOnFloor(CPed *ped, AnimationId &dieAnim)
{
	if (RpAnimBlendClumpGetFirstAssociation(ped->GetClump(), ASSOC_FRONTAL))
		dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
	else
		dieAnim = ANIM_STD_HIT_FLOOR;
}
