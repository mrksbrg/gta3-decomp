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

static bool
CannotBeHurt(CPed *ped, CPlayerPed *player, CEntity *damagedBy, eWeaponType method)
{
	if (!AnnoysPlayer(ped, player))
		return true;


	if (ped->DyingOrDead())
		return true;

	if (IsUntouchable(ped, method))
		return true;

	if (IsProtectedFrom(ped, player, damagedBy, method))
		return true;
	return false;
}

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

	if (CannotBeHurt(this, player, damagedBy, method))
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
						FindAnimOfHitOnFloor(this, dieAnim);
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
						FindAnimOfHitOnFloor(this, dieAnim);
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

		RegisterDeath(this, { damagedBy, player, method, headShot });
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
