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
#include "PedInjury.h"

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

static bool
IsProtectedFrom(CPed *ped, CPlayerPed *player, CEntity *damagedBy, eWeaponType method)
{
	return ped->bOnlyDamagedByPlayer && !IsPlayerOrCar(player, damagedBy) &&
		!CanHurtAnyPed(method);
}

struct Injury
{
	float dieDelta;
	float dieSpeed;
	AnimationId dieAnim;
	bool headShot;
	bool willLinger;
};

static void
InjureOnFloor(CPed *ped, Injury &injury)
{
	if (ped->IsPedHeadAbovePos(-0.3f)) {
		injury.dieAnim = ANIM_STD_NUM;
	} else {
		FindAnimOfHitOnFloor(ped, injury.dieAnim);
		injury.dieDelta = injury.dieDelta * 2.0f;
		injury.dieSpeed = 0.5f;
	}
}

static void
InjureByMelee(CPed *ped, uint8 direction, Injury &injury)
{
	if (ped->m_nPedState == PED_FALL) {
		InjureOnFloor(ped, injury);
	} else {
		FindAnimOfHit(direction, injury.dieAnim);
	}
}

struct LimbShot
{
	ePedPieceTypes pedPiece;
	AnimationId dieAnim;
	PedNode limb;
};

static const LimbShot aLimbShots[] = {
	{ PEDPIECE_LEFTARM, ANIM_STD_KO_SHOT_ARM_L, PED_UPPERARML },
	{ PEDPIECE_RIGHTARM, ANIM_STD_KO_SHOT_ARM_R, PED_UPPERARMR },
	{ PEDPIECE_LEFTLEG, ANIM_STD_KO_SHOT_LEG_L, PED_UPPERLEGL },
	{ PEDPIECE_RIGHTLEG, ANIM_STD_KO_SHOT_LEG_R, PED_UPPERLEGR },
};

static void
ShootHeadOff(CPed *ped, uint8 direction, Injury &injury)
{
	injury.dieAnim = ANIM_STD_KO_SHOT_FACE;
	ped->RemoveBodyPart(PED_HEAD, direction);
	injury.headShot = true;
	injury.willLinger = true;
}

static void
ShootLimbOff(CPed *ped, const LimbShot &shot, uint8 direction, Injury &injury)
{
	injury.dieAnim = shot.dieAnim;
	injury.willLinger = LoseLimb(ped, shot.limb, direction);
}

static void
InjureBodyPart(CPed *ped, ePedPieceTypes pedPiece, uint8 direction, Injury &injury)
{
	for (const LimbShot &shot : aLimbShots)
		if (shot.pedPiece == pedPiece) {
			ShootLimbOff(ped, shot, direction, injury);
			return;
		}

	switch (pedPiece) {
		case PEDPIECE_TORSO:
			injury.willLinger = false;
			injury.dieAnim = ANIM_STD_KO_FRONT;
			break;
		case PEDPIECE_MID:
			injury.willLinger = false;
			injury.dieAnim = ANIM_STD_KO_SHOT_STOMACH;
			break;
		case PEDPIECE_HEAD:
			ShootHeadOff(ped, direction, injury);
			break;
		default:
			break;
	}
}

static void
LeaveOrDieInCar(CPed *ped, CEntity *damagedBy, eWeaponType method, Injury &injury)
{
#ifdef VC_PED_PORTS
	if (ped->m_pMyVehicle) {
		StopCarOfDeadDriver(ped);
		LeaveCarOrDieInside(ped, injury.dieAnim, injury.dieDelta, injury.dieSpeed);
		TellPeopleInCar(ped, damagedBy);

		RegisterKillInCar(ped, damagedBy, method, injury.headShot);
	}
#endif
}

struct PedBlow
{
	CEntity *damagedBy;
	eWeaponType method;
	ePedPieceTypes pedPiece;
	uint8 direction;
};

static bool
InjureByShot(CPed *ped, const PedBlow &blow, Injury &injury)
{
	if (ped->bBulletProof)
		return false;

	bool dontRemoveLimb;
	DecideWhetherLimbStays(ped, blow.method, dontRemoveLimb);

	if (dontRemoveLimb) {
		FindAnimOfShot(blow.method, blow.direction, injury.dieAnim);

		injury.willLinger = false;
	} else {
		InjureBodyPart(ped, blow.pedPiece, blow.direction, injury);
	}

	return true;
}

static void
InjureByCar(CPed *ped, const PedBlow &blow, Injury &injury)
{
	int random;

	random = CGeneral::GetRandomNumber() & 3;
	FindAnimOfCarHit(ped, blow.pedPiece, random, injury.dieAnim);
	if (blow.damagedBy) {
		FlyFromCar(blow.damagedBy, blow.method, injury.dieDelta, injury.dieSpeed);
	}
}

static bool
InjureByAccident(CPed *ped, const PedBlow &blow, Injury &injury)
{
	switch (blow.method) {
		case WEAPONTYPE_RAMMEDBYCAR:
		case WEAPONTYPE_RUNOVERBYCAR:
			if (ped->bCollisionProof)
				return false;

			InjureByCar(ped, blow, injury);
			break;
		case WEAPONTYPE_DROWNING:
			injury.dieAnim = ANIM_STD_DROWN;
			break;
		case WEAPONTYPE_FALL:
			if (ped->bCollisionProof)
				return false;

			FindAnimOfHit(blow.direction, injury.dieAnim);
			break;
		default:
			break;
	}

	return true;
}

static bool
InjureByGun(CPed *ped, const PedBlow &blow, Injury &injury)
{
	switch (blow.method) {
		case WEAPONTYPE_COLT45:
		case WEAPONTYPE_UZI:
		case WEAPONTYPE_SHOTGUN:
		case WEAPONTYPE_AK47:
		case WEAPONTYPE_M16:
		case WEAPONTYPE_SNIPERRIFLE:
			return InjureByShot(ped, blow, injury);
		default:
			return InjureByAccident(ped, blow, injury);
	}

	return true;
}

static bool
InjureByExplosion(CPed *ped, const PedBlow &blow, float healthImpact, Injury &injury)
{
	switch (blow.method) {
		case WEAPONTYPE_ROCKETLAUNCHER:
		case WEAPONTYPE_GRENADE:
		case WEAPONTYPE_EXPLOSION:
			if (ped->bExplosionProof)
				return false;

			TearApart(ped, healthImpact, blow.direction, injury.willLinger);
			// fall through
		case WEAPONTYPE_MOLOTOV:
			if (ped->bExplosionProof)
				return false;

			FindAnimOfHit(blow.direction, injury.dieAnim);
			break;
		default:
			return InjureByGun(ped, blow, injury);
	}

	return true;
}

static bool
InjureUnlessProof(CPed *ped, const PedBlow &blow, float healthImpact, Injury &injury)
{
	switch (blow.method) {
		case WEAPONTYPE_UNARMED:
			if (ped->bMeleeProof)
				return false;

			InjureByMelee(ped, blow.direction, injury);
			break;
		case WEAPONTYPE_BASEBALLBAT:
			if (ped->bMeleeProof)
				return false;

			InjureByMelee(ped, blow.direction, injury);
			break;
		case WEAPONTYPE_FLAMETHROWER:
			if (ped->bFireProof)
				return false;

			injury.dieAnim = ANIM_STD_KO_FRONT;
			break;
		default:
			return InjureByExplosion(ped, blow, healthImpact, injury);
	}

	return true;
}

static bool
CanBeInjured(CPed *ped, CPlayerPed *player, CEntity *damagedBy, eWeaponType method)
{
	if (!AnnoysPlayer(ped, player))
		return false;

	if (ped->DyingOrDead())
		return false;

	if (IsUntouchable(ped, method))
		return false;

	if (IsProtectedFrom(ped, player, damagedBy, method))
		return false;

	return true;
}

bool
CPed::InflictDamage(CEntity *damagedBy, eWeaponType method, float damage, ePedPieceTypes pedPiece, uint8 direction)
{
	CPlayerPed *player = FindPlayerPed();
	Injury injury = { 4.0f, 0.0f, ANIM_STD_KO_FRONT, false, false };

	if (!CanBeInjured(this, player, damagedBy, method))
		return false;

	float healthImpact;
	healthImpact = CalcHealthImpact(this, damage);

	bool detectDieAnim = IsNotDownYet(this, injury.dieAnim, injury.dieDelta, injury.dieSpeed);
	if (detectDieAnim) {
		if (!InjureUnlessProof(this, { damagedBy, method, pedPiece, direction }, healthImpact, injury))
			return false;
	}

	ShieldWithArmour(this, player, method, healthImpact);

	RememberDamageToHealth(this, player, method, healthImpact);

	if (SurvivesDamage(this, healthImpact, injury.willLinger)) {
		m_fHealth -= healthImpact;
		return false;
	}

	if (bInVehicle) {
		if (method != WEAPONTYPE_DROWNING) {
			LeaveOrDieInCar(this, damagedBy, method, injury);
			m_fHealth = 1.0f;
			return false;
		}
		DieInVehicle(this, player);
		return true;
	}
	DieOnFoot(this, injury.dieAnim, injury.dieDelta, injury.dieSpeed);

	RegisterDeath(this, { damagedBy, player, method, injury.headShot });
	LeaveAirWhenDrowned(this, method);

	return true;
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
