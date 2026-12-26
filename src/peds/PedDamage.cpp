#include "common.h"
#include "main.h"
#include "RpAnimBlend.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendAssociation.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "Darkel.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "General.h"
#include "Object.h"
#include "Pad.h"
#include "Particle.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Stats.h"
#include "TempColModels.h"
#include "VisibilityPlugins.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "WaterLevel.h"
#include "World.h"

static void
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

static void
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

static void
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

static void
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

static void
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

static bool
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

static bool
CanHurtAnyPed(eWeaponType method)
{
	return method == WEAPONTYPE_DROWNING || method == WEAPONTYPE_EXPLOSION;
}

static bool
IsPlayerOrCar(CPlayerPed *player, CEntity *damagedBy)
{
	return damagedBy == player || damagedBy == FindPlayerVehicle();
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

static void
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

static float
CalcHealthImpact(CPed *ped, float damage)
{
	float healthImpact;
	if (ped->IsPlayer())
		healthImpact = damage * 0.33f;
	else
		healthImpact = damage * ped->m_pedStats->m_defendWeakness;
	return healthImpact;
}

static bool
IsUntouchable(CPed *ped, eWeaponType method)
{
	return !ped->bUsesCollision && method != WEAPONTYPE_DROWNING;
}

static bool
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
#endif

static bool
IsProtectedFrom(CPed *ped, CPlayerPed *player, CEntity *damagedBy, eWeaponType method)
{
	return ped->bOnlyDamagedByPlayer && !IsPlayerOrCar(player, damagedBy) &&
		!CanHurtAnyPed(method);
}

#ifdef VC_PED_PORTS
static void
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
#endif

#ifdef VC_PED_PORTS
static void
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

static bool
SurvivesDamage(CPed *ped, float healthImpact, bool willLinger)
{
	return ped->m_fHealth - healthImpact >= 1.0f && !willLinger;
}

static void
FindAnimOfShot(eWeaponType method, uint8 direction, AnimationId &dieAnim)
{
	if (method == WEAPONTYPE_SHOTGUN) {
		FindAnimOfHit(direction, dieAnim);
	} else
		dieAnim = ANIM_STD_KO_FRONT;
}

static void
DieOnFoot(CPed *ped, AnimationId dieAnim, float dieDelta, float dieSpeed)
{
	ped->m_fHealth = 0.0f;
	ped->SetDie(dieAnim, dieDelta, dieSpeed);
}

static void
ShieldWithArmour(CPed *ped, CPlayerPed *player, eWeaponType method, float &healthImpact)
{
	if (ped->m_fArmour != 0.0f && method != WEAPONTYPE_DROWNING) {
		LoseArmour(ped, player, healthImpact);
	}
}

static void
LeaveAirWhenDrowned(CPed *ped, eWeaponType method)
{
	if (method == WEAPONTYPE_DROWNING)
		ped->bIsInTheAir = false;
}

static void
RememberDamageToHealth(CPed *ped, CPlayerPed *player, eWeaponType method, float healthImpact)
{
	if (healthImpact != 0.0f) {
		RememberDamage(ped, player, method);
	}
}

#ifdef VC_PED_PORTS
static void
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
#endif

#ifdef VC_PED_PORTS
static bool
IsKilledByPlayer(CEntity *damagedBy)
{
	return damagedBy == FindPlayerPed() || damagedBy && damagedBy == FindPlayerVehicle();
}
#endif

static bool
AnnoysPlayer(CPed *ped, CPlayerPed *player)
{
	if (player == ped) {
		if (!player->m_bCanBeDamaged)
			return false;

		player->AnnoyPlayerPed(false);
	}	return true;
}

static void
TearApart(CPed *ped, float healthImpact, uint8 direction, bool &willLinger)
{
	if (IsTornApart(ped, healthImpact)) {

		int random = CGeneral::GetRandomNumber();
		RemoveSomeBodyParts(ped, direction, willLinger, random);
	}
}

#ifdef VC_PED_PORTS
static void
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

bool
CPed::InflictDamage(CEntity *damagedBy, eWeaponType method, float damage, ePedPieceTypes pedPiece, uint8 direction)
{
	CPlayerPed *player = FindPlayerPed();
	float dieDelta = 4.0f;
	float dieSpeed = 0.0f;
	AnimationId dieAnim = ANIM_STD_KO_FRONT;
	bool headShot = false;
	bool willLinger = false;
	int random;

	if (!AnnoysPlayer(this, player))
		return false;


	if (DyingOrDead())
		return false;

	if (IsUntouchable(this, method))
		return false;

	if (IsProtectedFrom(this, player, damagedBy, method))
		return false;

	float healthImpact;
	healthImpact = CalcHealthImpact(this, damage);

	bool detectDieAnim = IsNotDownYet(this, dieAnim, dieDelta, dieSpeed);
	if (detectDieAnim) {
		switch (method) {
			case WEAPONTYPE_UNARMED:
				if (bMeleeProof)
					return false;

				if (m_nPedState == PED_FALL) {
					if (IsPedHeadAbovePos(-0.3f)) {
						dieAnim = ANIM_STD_NUM;
					} else {
						if (RpAnimBlendClumpGetFirstAssociation(GetClump(), ASSOC_FRONTAL))
							dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
						else
							dieAnim = ANIM_STD_HIT_FLOOR;
						dieDelta = dieDelta * 2.0f;
						dieSpeed = 0.5f;
					}
				} else {
					FindAnimOfHit(direction, dieAnim);
				}
				break;
			case WEAPONTYPE_BASEBALLBAT:
				if (bMeleeProof)
					return false;

				if (m_nPedState == PED_FALL) {
					if (IsPedHeadAbovePos(-0.3f)) {
						dieAnim = ANIM_STD_NUM;
					} else {
					    if (RpAnimBlendClumpGetFirstAssociation(GetClump(), ASSOC_FRONTAL))
							dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
						else
							dieAnim = ANIM_STD_HIT_FLOOR;
						dieDelta = dieDelta * 2.0f;
						dieSpeed = 0.5f;
					}
				} else {
					FindAnimOfHit(direction, dieAnim);
				}
				break;
			case WEAPONTYPE_COLT45:
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_AK47:
			case WEAPONTYPE_M16:
			case WEAPONTYPE_SNIPERRIFLE:
				if (bBulletProof)
					return false;

				bool dontRemoveLimb;
				DecideWhetherLimbStays(this, method, dontRemoveLimb);

				if (dontRemoveLimb) {
					FindAnimOfShot(method, direction, dieAnim);

					willLinger = false;
				} else {
					switch (pedPiece) {
						case PEDPIECE_TORSO:
							willLinger = false;
							dieAnim = ANIM_STD_KO_FRONT;
							break;
						case PEDPIECE_MID:
							willLinger = false;
							dieAnim = ANIM_STD_KO_SHOT_STOMACH;
							break;
						case PEDPIECE_LEFTARM:
							dieAnim = ANIM_STD_KO_SHOT_ARM_L;
							willLinger = LoseLimb(this, PED_UPPERARML, direction);
							break;
						case PEDPIECE_RIGHTARM:
							dieAnim = ANIM_STD_KO_SHOT_ARM_R;
							willLinger = LoseLimb(this, PED_UPPERARMR, direction);
							break;
						case PEDPIECE_LEFTLEG:
							dieAnim = ANIM_STD_KO_SHOT_LEG_L;
							willLinger = LoseLimb(this, PED_UPPERLEGL, direction);
							break;
						case PEDPIECE_RIGHTLEG:
							dieAnim = ANIM_STD_KO_SHOT_LEG_R;
							willLinger = LoseLimb(this, PED_UPPERLEGR, direction);
							break;
						case PEDPIECE_HEAD:
							dieAnim = ANIM_STD_KO_SHOT_FACE;
							RemoveBodyPart(PED_HEAD, direction);
							headShot = true;
							willLinger = true;
							break;
						default:
							break;
					}
				}
				break;
			case WEAPONTYPE_ROCKETLAUNCHER:
			case WEAPONTYPE_GRENADE:
			case WEAPONTYPE_EXPLOSION:
				if (bExplosionProof)
					return false;

				TearApart(this, healthImpact, direction, willLinger);
				// fall through
			case WEAPONTYPE_MOLOTOV:
				if (bExplosionProof)
					return false;

				FindAnimOfHit(direction, dieAnim);
				break;
			case WEAPONTYPE_FLAMETHROWER:
				if (bFireProof)
					return false;

				dieAnim = ANIM_STD_KO_FRONT;
				break;
			case WEAPONTYPE_RAMMEDBYCAR:
			case WEAPONTYPE_RUNOVERBYCAR:
				if (bCollisionProof)
					return false;

				random = CGeneral::GetRandomNumber() & 3;
				FindAnimOfCarHit(this, pedPiece, random, dieAnim);
				if (damagedBy) {
					FlyFromCar(damagedBy, method, dieDelta, dieSpeed);
				}
				break;
			case WEAPONTYPE_DROWNING:
				dieAnim = ANIM_STD_DROWN;
				break;
			case WEAPONTYPE_FALL:
				if (bCollisionProof)
					return false;

				FindAnimOfHit(direction, dieAnim);
				break;
			default:
				break;
		}
	}

	ShieldWithArmour(this, player, method, healthImpact);

	RememberDamageToHealth(this, player, method, healthImpact);

	if (SurvivesDamage(this, healthImpact, willLinger)) {
		m_fHealth -= healthImpact;
		return false;
	}

	if (bInVehicle) {
		if (method != WEAPONTYPE_DROWNING) {
#ifdef VC_PED_PORTS
			if (m_pMyVehicle) {
				StopCarOfDeadDriver(this);
				LeaveCarOrDieInside(this, dieAnim, dieDelta, dieSpeed);
				TellPeopleInCar(this, damagedBy);

				RegisterKillInCar(this, damagedBy, method, headShot);
			}
#endif
			m_fHealth = 1.0f;
			return false;
		}
		DieInVehicle(this, player);
		return true;
	} else {
		DieOnFoot(this, dieAnim, dieDelta, dieSpeed);

		RegisterDeath(this, damagedBy, player, method, headShot);
		LeaveAirWhenDrowned(this, method);

		return true;
	}
}

uint8
CPed::DoesLOSBulletHitPed(CColPoint &colPoint)
{
#ifdef FIX_BUGS
	return 1;
#else
	uint8 retVal = 2;

	float headZ = GetNodePosition(PED_HEAD).z;

	if (m_nPedState == PED_FALL)
		retVal = 1;

	float colZ = colPoint.point.z;
	if (colZ < headZ)
		retVal = 1;

	if (headZ + 0.2f <= colZ)
		retVal = 0;

	return retVal;
#endif
}

bool
CPed::IsPedHeadAbovePos(float zOffset)
{
	return zOffset + GetPosition().z < GetNodePosition(PED_HEAD).z;
}
