#include "common.h"
#include "RwHelper.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Fire.h"
#include "DMAudio.h"
#include "Pad.h"
#include "Camera.h"
#include "WeaponEffects.h"
#include "ModelIndices.h"
#include "World.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "Pools.h"
#include "Darkel.h"
#include "CarCtrl.h"
#include "SaveBuf.h"

bool
CPlayerPed::DoesTargetHaveToBeBroken(CVector target, CWeapon *weaponUsed)
{
	CVector distVec = target - GetPosition();

	if (distVec.Magnitude() > CWeaponInfo::GetWeaponInfo(weaponUsed->m_eWeaponType)->m_fRange)
		return true;

	if (weaponUsed->m_eWeaponType != WEAPONTYPE_SHOTGUN && weaponUsed->m_eWeaponType != WEAPONTYPE_AK47)
		return false;

	distVec.Normalise();

	if (DotProduct(distVec,GetForward()) < 0.4f)
		return true;

	return false;
}

static void
KeepIfCloser(CEntity *candidate, float closeness, const TargetSearch &search)
{
	if (closeness > *search.lastCloseness) {
		*search.targetPtr = candidate;
		*search.lastCloseness = closeness;
	}
}

void
CPlayerPed::EvaluateNeighbouringTarget(CEntity *candidate, const TargetSearch &search, bool lookToLeft)
{
	CVector distVec = candidate->GetPosition() - GetPosition();
	if (distVec.Magnitude2D() <= search.distLimit) {
		if (!DoesTargetHaveToBeBroken(candidate->GetPosition(), GetWeapon())) {
#ifdef VC_PED_PORTS
			float angleBetweenUs = CGeneral::GetATanOfXY(candidate->GetPosition().x - TheCamera.GetPosition().x,
															candidate->GetPosition().y - TheCamera.GetPosition().y);
#else
			float angleBetweenUs = CGeneral::GetATanOfXY(distVec.x, distVec.y);
#endif
			angleBetweenUs = CGeneral::LimitAngle(angleBetweenUs - search.angleOffset);
			float closeness;
			if (lookToLeft) {
				closeness = angleBetweenUs > 0.0f ? -Abs(angleBetweenUs) : -100000.0f;
			} else {
				closeness = angleBetweenUs > 0.0f ? -100000.0f : -Abs(angleBetweenUs);
			}

			KeepIfCloser(candidate, closeness, search);
		}
	}
}

void
CPlayerPed::EvaluateTarget(CEntity *candidate, const TargetSearch &search, bool priority)
{
	CVector distVec = candidate->GetPosition() - GetPosition();
	float dist = distVec.Magnitude2D();
	if (dist <= search.distLimit) {
		if (!DoesTargetHaveToBeBroken(candidate->GetPosition(), GetWeapon())) {
			float angleBetweenUs = CGeneral::GetATanOfXY(distVec.x, distVec.y);
			angleBetweenUs = CGeneral::LimitAngle(angleBetweenUs - search.angleOffset);

			float closeness = -dist - 5.0f * Abs(angleBetweenUs);
			if (priority) {
				closeness += 5.0f;
			}

			KeepIfCloser(candidate, closeness, search);
		}
	}
}

static bool
CanBeTarget(CPlayerPed *player, CPed *pedToCheck)
{
	return !pedToCheck->DyingOrDead() && !pedToCheck->bInVehicle && pedToCheck->m_leader != FindPlayerPed() && player->OurPedCanSeeThisOne(pedToCheck);
}

static void
EvaluatePeds(CPlayerPed *player, const TargetSearch &search)
{
	for (int h = CPools::GetPedPool()->GetSize() - 1; h >= 0; h--) {
		CPed *pedToCheck = CPools::GetPedPool()->GetSlot(h);
		if (!pedToCheck)
			continue;

		if (pedToCheck != FindPlayerPed() && CanBeTarget(player, pedToCheck)) {

			player->EvaluateTarget(pedToCheck, search, player->IsThisPedAttackingPlayer(pedToCheck));
		}
	}
}

static bool
KeepTargetInRange(CPlayerPed *player, float weaponRange)
{
	CVector distVec = player->m_pPointGunAt->GetPosition() - player->GetPosition();
	if (distVec.Magnitude2D() > weaponRange) {
		player->SetWeaponLockOnTarget(nil);
		return false;
	} else {
		return true;
	}
}

static void
EvaluateObjects(CPlayerPed *player, const TargetSearch &search)
{
	for (int i = 0; i < ARRAY_SIZE(player->m_nTargettableObjects); i++) {
		CObject *obj = CPools::GetObjectPool()->GetAt(player->m_nTargettableObjects[i]);
		if (obj)
			player->EvaluateTarget(obj, search, false);
	}
}

bool
CPlayerPed::FindWeaponLockOnTarget(void)
{
	CEntity *nextTarget = nil;
	float weaponRange = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_fRange;

	if (m_pPointGunAt)
		return KeepTargetInRange(this, weaponRange);

	// nextTarget = nil; // duplicate
	float lastCloseness = -10000.0f;
	float referenceBeta = CGeneral::GetATanOfXY(GetForward().x, GetForward().y);
	EvaluatePeds(this, { &nextTarget, &lastCloseness, weaponRange, referenceBeta });
	EvaluateObjects(this, { &nextTarget, &lastCloseness, weaponRange, referenceBeta });
	if (!nextTarget)
		return false;

	SetWeaponLockOnTarget(nextTarget);
#ifdef VC_PED_PORTS
	bDontAllowWeaponChange = true;
#endif
	SetPointGunAt(nextTarget);
	return true;
}
