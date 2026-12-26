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
IsVictimOutOfReach(CPed *ped)
{
	return ped->m_pedInObjective->IsPlayer() || ped->m_pedInObjective->bInVehicle || ped->m_pedInObjective->m_fHealth <= 0.0f;
}

static bool
IsVictimFleeing(CPed *ped)
{
	return ped->m_pedInObjective->m_nPedState == PED_FLEE_ENTITY && ped->m_fleeFrom == ped
		|| ped->m_pedInObjective->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE && ped->m_pedInObjective->m_pedInObjective == ped;
}

static bool
IsReloadAlmostDone(CAnimBlendAssociation *reloadAssoc)
{
	return reloadAssoc &&
		(!reloadAssoc->IsRunning() || reloadAssoc->currentTime / reloadAssoc->hierarchy->totalLength > 0.8f);
}

static void
FleeFromVictim(CPed *ped, CPed *victim)
{
	if (victim->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT
		|| victim->m_pedInObjective != ped) {
		ped->SetFindPathAndFlee(victim, 15000, true);
		ped->m_nLastPedState = PED_WANDER_PATH;
	} else {
		ped->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, victim);
		ped->SetMoveState(PEDMOVE_SPRINT);
		ped->m_nLastPedState = PED_WANDER_PATH;
	}
}

static void
PutGunAway(CPed *ped)
{
	eWeaponType weaponType = ped->GetWeapon()->m_eWeaponType;
	if (weaponType != WEAPONTYPE_UNARMED && weaponType != WEAPONTYPE_BASEBALLBAT)
		ped->SetCurrentWeapon(WEAPONTYPE_UNARMED);
}

static void
RobVictim(CPed *ped, const CVector &distWithTarget)
{
	CAnimBlendAssociation *punchAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_PARTIAL_PUNCH, 8.0f);
	punchAssoc->flags |= ASSOC_DELETEFADEDOUT;
	punchAssoc->flags |= ASSOC_FADEOUTWHENDONE;
	CVector2D offset(distWithTarget.x, distWithTarget.y);
	int dir = ped->m_pedInObjective->GetLocalDirection(offset);
	ped->m_pedInObjective->StartFightDefend(dir, HITLEVEL_HIGH, 5);
	ped->m_pedInObjective->ReactToAttack(ped);
	ped->m_pedInObjective->Say(SOUND_PED_ROBBED);
	ped->Say(SOUND_PED_MUGGING);
	ped->bRichFromMugging = true;

	// VC FIX: ClearObjective() clears m_pedInObjective in VC (also same with VC_PED_PORTS), so get it before call
	CPed *victim = ped->m_pedInObjective;
	ped->ClearObjective();
	FleeFromVictim(ped, victim);
}

static void
ThreatenVictim(CPed *ped)
{
	PutGunAway(ped);

	CAnimBlendAssociation *newReloadAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_AK_RELOAD, 8.0f);
	newReloadAssoc->flags |= ASSOC_DELETEFADEDOUT;
	newReloadAssoc->flags |= ASSOC_FADEOUTWHENDONE;
}

static void
WalkToVictim(CPed *ped)
{
	ped->SetSeek(ped->m_pedInObjective, 1.0f);
	CAnimBlendAssociation *walkAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_WALK);

	if (walkAssoc)
		walkAssoc->speed = 1.3f;
}

static void
ThreatenOrRobVictim(CPed *ped, const CVector &distWithTarget)
{
	CAnimBlendAssociation *reloadAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_AK_RELOAD);
	ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(
		ped->m_pedInObjective->GetPosition().x, ped->m_pedInObjective->GetPosition().y,
		ped->GetPosition().x, ped->GetPosition().y);

	if (reloadAssoc || !ped->m_pedInObjective->IsPedShootable()) {
		if (IsReloadAlmostDone(reloadAssoc)) {
			RobVictim(ped, distWithTarget);
		}
	} else {
		ThreatenVictim(ped);
	}
}

static void
ApproachVictim(CPed *ped, const CVector &distWithTarget)
{
	float distWithTargetScSqr = distWithTarget.MagnitudeSqr();
	if (distWithTargetScSqr <= sq(10.0f)) {
		if (distWithTargetScSqr <= sq(1.4f)) {
			ThreatenOrRobVictim(ped, distWithTarget);
		} else {
			WalkToVictim(ped);
		}
	} else {
		ped->ClearObjective();
		ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
	}
}

bool
CPed::MugVictim(const CVector &distWithTarget)
{
	if (m_pedInObjective) {
		if (IsVictimOutOfReach(this)) {
			ClearObjective();
			return false;
		}
		if (m_pedInObjective->m_nMoveState > PEDMOVE_WALK) {
			ClearObjective();
			return false;
		}
		if (m_pedInObjective->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT && m_pedInObjective->m_pedInObjective == this) {
			SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, m_pedInObjective);
			SetMoveState(PEDMOVE_SPRINT);
			return false;
		}
		if (IsVictimFleeing(this)) {
			ClearObjective();
			SetFindPathAndFlee(m_pedInObjective, 15000, true);
			return false;
		}
		ApproachVictim(this, distWithTarget);
	} else {
#ifdef VC_PED_PORTS
		m_objective = OBJECTIVE_NONE;
#endif
		ClearObjective();
	}

	return true;
}
