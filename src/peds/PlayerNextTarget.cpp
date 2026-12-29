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

static bool
CanBeTarget(CPlayerPed *player, CPed *pedToCheck)
{
	return !pedToCheck->DyingOrDead() && !pedToCheck->bInVehicle && pedToCheck->m_leader != FindPlayerPed() && player->OurPedCanSeeThisOne(pedToCheck);
}

static bool
IsOtherTarget(CPlayerPed *player, CPed *pedToCheck, CEntity *previousTarget)
{
	return pedToCheck && pedToCheck != FindPlayerPed() && pedToCheck != previousTarget && CanBeTarget(player, pedToCheck);
}

static void
EvaluateNeighbouringObjects(CPlayerPed *player, const TargetSearch &search, bool lookToLeft)
{
	for (int i = 0; i < ARRAY_SIZE(player->m_nTargettableObjects); i++) {
		CObject *obj = CPools::GetObjectPool()->GetAt(player->m_nTargettableObjects[i]);
		if (obj)
			player->EvaluateNeighbouringTarget(obj, search, lookToLeft);
	}
}

bool
CPlayerPed::FindNextWeaponLockOnTarget(CEntity *previousTarget, bool lookToLeft)
{
	CEntity *nextTarget = nil;
	float weaponRange = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_fRange;
	// nextTarget = nil; // duplicate
	float lastCloseness = -10000.0f;
	// CGeneral::GetATanOfXY(GetForward().x, GetForward().y); // unused
#ifdef VC_PED_PORTS
	CVector distVec = previousTarget->GetPosition() - TheCamera.GetPosition();
#else
	CVector distVec = previousTarget->GetPosition() - GetPosition();
#endif
	float referenceBeta = CGeneral::GetATanOfXY(distVec.x, distVec.y);

	for (int h = CPools::GetPedPool()->GetSize() - 1; h >= 0; h--) {
		CPed *pedToCheck = CPools::GetPedPool()->GetSlot(h);
		if (IsOtherTarget(this, pedToCheck, previousTarget)) {
			EvaluateNeighbouringTarget(pedToCheck, { &nextTarget, &lastCloseness,
				weaponRange, referenceBeta }, lookToLeft);
		}
	}
	EvaluateNeighbouringObjects(this, { &nextTarget, &lastCloseness, weaponRange, referenceBeta }, lookToLeft);
	if (!nextTarget)
		return false;

	SetWeaponLockOnTarget(nextTarget);
#ifdef VC_PED_PORTS
	bDontAllowWeaponChange = true;
#endif
	SetPointGunAt(nextTarget);
	return true;
}
