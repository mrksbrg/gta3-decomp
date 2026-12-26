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

extern FightMove tFightMoves[NUM_FIGHTMOVES];

static void
StopWaiting(CPed *ped)
{
	if (ped->m_nWaitState != WAITSTATE_FALSE) {
		ped->m_nWaitState = WAITSTATE_FALSE;
		ped->RestoreHeadingRate();
	}
}

static bool
IsRunningWhenHit(CPed *ped)
{
	return (ped->IsPlayer() && ped->m_nPedState != PED_FIGHT && ((CPlayerPed*)ped)->m_fMoveSpeed > 1.0f)
		|| (!ped->IsPlayer() && ped->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE);
}

static AnimationId
FindHitByGunAnim(uint8 direction)
{
	AnimationId shotAnim;
	switch (direction) {
		case 1:
			shotAnim = ANIM_STD_HITBYGUN_LEFT;
			break;
		case 2:
			shotAnim = ANIM_STD_HITBYGUN_BACK;
			break;
		case 3:
			shotAnim = ANIM_STD_HITBYGUN_RIGHT;
			break;
		default:
			shotAnim = ANIM_STD_HITBYGUN_FRONT;
			break;
	}
	return shotAnim;
}

static void
ReactToHit(CPed *ped, uint8 direction, uint8 unk, PedFightMoves frontMove)
{
	switch (direction) {
		case 1:
			ped->m_curFightMove = FIGHTMOVE_HITLEFT;
			break;
		case 2:
			ped->m_curFightMove = FIGHTMOVE_HITBACK;
			break;
		case 3:
			ped->m_curFightMove = FIGHTMOVE_HITRIGHT;
			break;
		default:
			if (unk <= 5)
				ped->m_curFightMove = frontMove;
			else
				ped->m_curFightMove = FIGHTMOVE_HITBIGSTEP;
			break;
	}
}

static void
ShowHitByGun(CPed *ped, uint8 direction)
{
	AnimationId shotAnim = FindHitByGunAnim(direction);
	CAnimBlendAssociation *shotAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), shotAnim);
	if (!shotAssoc || shotAssoc->blendDelta < 0.0f)
		shotAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, shotAnim, 8.0f);

	shotAssoc->SetCurrentTime(0.0f);
	shotAssoc->SetRun();
	shotAssoc->flags |= ASSOC_FADEOUTWHENDONE;
}

static void
StayDownWhenHit(CPed *ped)
{
	if (ped->m_nPedState == PED_GETUP && !ped->IsPedHeadAbovePos(0.0f))
		ped->m_curFightMove = FIGHTMOVE_HITONFLOOR;
}

static void
ShowHitInFight(CPed *ped)
{
	CAnimBlendAssociation *moveAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, tFightMoves[ped->m_curFightMove].animId, 8.0f);
	moveAssoc->SetCurrentTime(0.0f);
	moveAssoc->SetFinishCallback(CPed::FinishFightMoveCB, ped);
	if (ped->IsPlayer())
		moveAssoc->speed = 1.3f;

	ped->m_takeAStepAfterAttack = false;
	ped->m_fightButtonPressure = 0;
}

static void
BleedFromHead(CPed *ped, const CVector &headPos)
{
	for(int i = 0; i < 4; ++i) {
		CVector bloodDir(0.0f, 0.0f, 0.1f);
		CVector bloodPos = headPos - 0.2f * ped->GetForward();
		CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, bloodDir, nil, 0.0f, 0, 0, 0, 0);
	}
}

static void
TwitchOnFloor(CAnimBlendAssociation *floorHitAssoc)
{
	if (floorHitAssoc) {
		floorHitAssoc->SetCurrentTime(0.0f);
		floorHitAssoc->SetRun();
		floorHitAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
	}
}

static void
FlinchOnFloor(CAnimBlendAssociation *floorHitAssoc)
{
	if (floorHitAssoc) {
		floorHitAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		floorHitAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
}

static void
EndWalkStart(CAnimBlendAssociation *walkStartAssoc)
{
	if (walkStartAssoc) {
		walkStartAssoc->flags |= ASSOC_DELETEFADEDOUT;
		walkStartAssoc->blendDelta = -1000.0f;
	}
}

static void
EndWalkStop(CPed *ped, CAnimBlendAssociation *walkStopAssoc)
{
	if (walkStopAssoc) {
		walkStopAssoc->flags |= ASSOC_DELETEFADEDOUT;
		walkStopAssoc->blendDelta = -1000.0f;
		ped->RestoreHeadingRate();
	}
}

static void
StartFightWhenHit(CPed *ped)
{
	if (ped->m_nPedState != PED_AIM_GUN && ped->m_nPedState != PED_ATTACK)
		ped->SetStoredState();

	StopWaiting(ped);
	ped->SetPedState(PED_FIGHT);
	ped->m_fightButtonPressure = 0;
	RpAnimBlendClumpRemoveAssociations(ped->GetClump(), ASSOC_REPEAT);
	CAnimBlendAssociation *walkStartAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_STARTWALK);
	EndWalkStart(walkStartAssoc);
	CAnimBlendAssociation *walkStopAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RUNSTOP1);
	if (!walkStopAssoc)
		walkStopAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RUNSTOP2);
	EndWalkStop(ped, walkStopAssoc);
	ped->SetMoveState(PEDMOVE_NONE);
	ped->m_nStoredMoveState = PEDMOVE_NONE;
	CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_FIGHT_IDLE)->blendAmount = 1.0f;
	CAnimBlendAssociation *moveAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, tFightMoves[ped->m_curFightMove].animId, 8.0f);
	moveAssoc->SetFinishCallback(CPed::FinishFightMoveCB, ped);
	ped->m_fightState = FIGHTSTATE_NO_MOVE;
	ped->m_takeAStepAfterAttack = false;
	ped->bIsAttacking = true;
}

static void
ShowHitMove(CPed *ped)
{
	if (ped->m_nPedState == PED_FIGHT) {
		ShowHitInFight(ped);
	} else if (ped->IsPlayer() && ped->m_currentWeapon != WEAPONTYPE_UNARMED) {
		CAnimBlendAssociation *moveAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, tFightMoves[ped->m_curFightMove].animId, 4.0f);
		moveAssoc->SetCurrentTime(0.0f);
		moveAssoc->speed = 1.3f;
	} else {
		StartFightWhenHit(ped);
	}
}

#ifndef VC_PED_PORTS
static void
FallWhileRunning(CPed *ped, uint8 direction)
{
	switch (direction) {
		case 1:
			ped->SetFall(500, ANIM_STD_HIGHIMPACT_LEFT, false);
			break;
		case 2:
			ped->SetFall(500, ANIM_STD_HIGHIMPACT_BACK, false);
			break;
		case 3:
			ped->SetFall(500, ANIM_STD_HIGHIMPACT_RIGHT, false);
			break;
		default:
			ped->SetFall(500, ANIM_STD_KO_SHOT_STOMACH, false);
			break;
	}
}
#endif

static void
HitDeadPed(CPed *ped, uint8 hitLevel)
{
	if (CGame::nastyGame) {
		if (hitLevel == HITLEVEL_GROUND) {
			CAnimBlendAssociation *floorHitAssoc;
			if (RpAnimBlendClumpGetFirstAssociation(ped->GetClump(), ASSOC_FRONTAL)) {
				floorHitAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f);
			} else {
				floorHitAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, tFightMoves[FIGHTMOVE_HITONFLOOR].animId, 8.0f);
			}
			TwitchOnFloor(floorHitAssoc);
		}
		if (CGame::nastyGame) {
			CVector headPos = ped->GetNodePosition(PED_HEAD);
			BleedFromHead(ped, headPos);
		}
	}
}

static void
HitFallenPed(CPed *ped, uint8 hitLevel)
{
	if (hitLevel == HITLEVEL_GROUND && !ped->IsPedHeadAbovePos(-0.3f)) {
		CAnimBlendAssociation *floorHitAssoc = RpAnimBlendClumpGetFirstAssociation(ped->GetClump(), ASSOC_FRONTAL) ?
			CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f) :
			CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR, 8.0f);
		FlinchOnFloor(floorHitAssoc);
	}
}

#ifdef VC_PED_PORTS
static void
FlinchWhileRunning(CPed *ped, AnimationId hitAnim)
{
	CAnimBlendAssociation *hitAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), hitAnim);
	if (!hitAssoc || hitAssoc->blendDelta < 0.0f)
		hitAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, hitAnim, 8.0f);

	hitAssoc->SetCurrentTime(0.0f);
	hitAssoc->SetRun();
	hitAssoc->flags |= ASSOC_FADEOUTWHENDONE;
}
#endif

#ifdef VC_PED_PORTS
static void
ChooseFrontalAnim(uint8 hitLevel, bool &fall, AnimationId &hitAnim)
{
	if (hitLevel == HITLEVEL_LOW) {
		hitAnim = ANIM_STD_KO_SHOT_STOMACH;
	} else if (CGeneral::GetRandomNumber() & 1) {
		fall = false;
		hitAnim = ANIM_STD_HIT_WALK;
	} else if (CGeneral::GetRandomNumber() & 1) {
		fall = false;
		hitAnim = ANIM_STD_HIT_HEAD;
	} else {
		hitAnim = ANIM_STD_KO_SHOT_FACE;
	}
}
#endif

#ifdef VC_PED_PORTS
static void
ChooseAnimOfRunningPed(uint8 direction, uint8 hitLevel, bool &fall, AnimationId &hitAnim)
{
	switch (direction) {
		case 1:
			hitAnim = ANIM_STD_HIGHIMPACT_LEFT;
			break;
		case 2:
			if (CGeneral::GetRandomNumber() & 1) {
				fall = false;
				hitAnim = ANIM_STD_HIT_BACK;
			} else	{
				hitAnim = ANIM_STD_HIGHIMPACT_BACK;
			}
			break;
		case 3:
			hitAnim = ANIM_STD_HIGHIMPACT_RIGHT;
			break;
		default:
			ChooseFrontalAnim(hitLevel, fall, hitAnim);
			break;
	}
}
#endif

#ifdef VC_PED_PORTS
static void
FallOrFlinchWhileRunning(CPed *ped, uint8 direction, uint8 hitLevel)
{
	bool fall = true;
	AnimationId hitAnim;
	ChooseAnimOfRunningPed(direction, hitLevel, fall, hitAnim);
	if (fall) {
		ped->SetFall(500, hitAnim, false);
	} else {
		FlinchWhileRunning(ped, hitAnim);
	}
}
#endif

static void
HitRunningPed(CPed *ped, uint8 direction, uint8 hitLevel)
{
#ifndef VC_PED_PORTS
	if (hitLevel != HITLEVEL_HIGH && hitLevel != HITLEVEL_LOW || (ped->IsPlayer() || CGeneral::GetRandomNumber() & 3) && CGeneral::GetRandomNumber() & 7) {
		if (ped->IsPlayer() || CGeneral::GetRandomNumber() & 3) {
#else
	if (hitLevel != HITLEVEL_HIGH && hitLevel != HITLEVEL_LOW || (ped->IsPlayer() || CGeneral::GetRandomNumber() & 1) && CGeneral::GetRandomNumber() & 7) {
		if (ped->IsPlayer() || CGeneral::GetRandomNumber() & 1) {
#endif
			ShowHitByGun(ped, direction);
		} else {
			int time = CGeneral::GetRandomNumberInRange(1000, 3000);
			ped->SetWaitState(WAITSTATE_PLAYANIM_DUCK, &time);
		}
	} else {
#ifndef VC_PED_PORTS
		FallWhileRunning(ped, direction);
#else
		FallOrFlinchWhileRunning(ped, direction, hitLevel);
#endif
	}
	ped->Say(SOUND_PED_DEFEND);
}

static bool
FallsWhenHitLow(CPed *ped, uint8 direction)
{
#ifndef VC_PED_PORTS
	if (direction == 2) {
		ped->SetFall(1000, ANIM_STD_HIGHIMPACT_BACK, false);
		return true;
	}
#else
	if (direction == 2 && (!ped->IsPlayer() || ((CGeneral::GetRandomNumber() & 1) && ped->m_fHealth < 30.0f))) {
		ped->SetFall(1000, ANIM_STD_HIGHIMPACT_BACK, false);
		return true;
	} else if (direction != 2 && !ped->IsPlayer() && (CGeneral::GetRandomNumber() & 1) && ped->m_fHealth < 30.0f) {
		ped->SetFall(1000, ANIM_STD_KO_SHOT_STOMACH, false);
		return true;
	}
#endif
	return false;
}

static void
HitStandingPed(CPed *ped, uint8 direction, uint8 hitLevel, uint8 unk)
{
	ped->Say(SOUND_PED_DEFEND);
	switch (hitLevel) {
		case HITLEVEL_GROUND:
			ped->m_curFightMove = FIGHTMOVE_HITONFLOOR;
			break;
		case HITLEVEL_LOW:
			if (FallsWhenHitLow(ped, direction))
				return;
			ped->m_curFightMove = FIGHTMOVE_HITBODY;
			break;
		case HITLEVEL_HIGH:
			ReactToHit(ped, direction, unk, FIGHTMOVE_HITHEAD);
			break;
		default:
			ReactToHit(ped, direction, unk, FIGHTMOVE_HITCHEST);
			break;
	}
	StayDownWhenHit(ped);

	ShowHitMove(ped);
}

void
CPed::StartFightDefend(uint8 direction, uint8 hitLevel, uint8 unk)
{
	if (m_nPedState == PED_DEAD) {
		HitDeadPed(this, hitLevel);
	} else if (m_nPedState == PED_FALL) {
		HitFallenPed(this, hitLevel);
	} else if (IsPedInControl()) {
		if (IsRunningWhenHit(this)) {
			HitRunningPed(this, direction, hitLevel);
		} else {
			HitStandingPed(this, direction, hitLevel, unk);
		}
	}
}

void
CPed::EndFight(uint8 endType)
{
	if (m_nPedState != PED_FIGHT)
		return;

	m_curFightMove = FIGHTMOVE_NULL;
	RestorePreviousState();
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_FIGHT_IDLE);
	if (animAssoc)
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;

	switch (endType) {
		case ENDFIGHT_NORMAL:
			CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 8.0f);
			CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_FIGHT_2IDLE, 8.0f);
			break;
		case ENDFIGHT_WITH_A_STEP:
			CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 1.0f);
			CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_STARTWALK, 8.0f);
			break;
		case ENDFIGHT_FAST:
			CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 8.0f);
			CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_FIGHT_2IDLE, 8.0f)->speed = 2.0f;
			break;
		default:
			break;
	}
	m_nWaitTimer = 0;
}

void
CPed::FinishFightMoveCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	if (tFightMoves[ped->m_curFightMove].animId == animAssoc->animId) {
		ped->m_fightState = FIGHTSTATE_MOVE_FINISHED;
		animAssoc->blendDelta = -1000.0f;
	}
}
