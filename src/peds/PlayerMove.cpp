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
DoesSprintCostEnergy(CPlayerPed *player)
{
	return player->m_fCurrentStamina > -150.0f && !CWorld::Players[CWorld::PlayerInFocus].m_bInfiniteSprint
		&& !player->m_bAdrenalineActive;
}

void
CPlayerPed::UseSprintEnergy(void)
{
	if (DoesSprintCostEnergy(this)) {
		m_fCurrentStamina = m_fCurrentStamina - CTimer::GetTimeStep();
		m_fStaminaProgress = m_fStaminaProgress + CTimer::GetTimeStep();
	}

	if (m_fStaminaProgress >= 500.0f) {
		m_fStaminaProgress = 0;
		if (m_fMaxStamina < 1000.0f)
			m_fMaxStamina += 10.0f;
	}
}

void
CPlayerPed::ReApplyMoveAnims(void)
{
	static AnimationId moveAnims[] = { ANIM_STD_WALK, ANIM_STD_RUN, ANIM_STD_RUNFAST, ANIM_STD_IDLE, ANIM_STD_STARTWALK };

	for(int i = 0; i < ARRAY_SIZE(moveAnims); i++) {
		CAnimBlendAssociation *curMoveAssoc = RpAnimBlendClumpGetAssociation(GetClump(), moveAnims[i]);
		if (curMoveAssoc) {
			if (CGeneral::faststrcmp(CAnimManager::GetAnimAssociation(m_animGroup, moveAnims[i])->hierarchy->name, curMoveAssoc->hierarchy->name)) {
				CAnimBlendAssociation *newMoveAssoc = CAnimManager::AddAnimation(GetClump(), m_animGroup, moveAnims[i]);
				newMoveAssoc->blendDelta = curMoveAssoc->blendDelta;
				newMoveAssoc->blendAmount = curMoveAssoc->blendAmount;
				curMoveAssoc->blendDelta = -1000.0f;
				curMoveAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
	}
}

static void
FadeOutRunStop(CAnimBlendAssociation *runStopAssoc)
{
	runStopAssoc->flags |= ASSOC_DELETEFADEDOUT;
	runStopAssoc->blendAmount = 1.0f;
	runStopAssoc->blendDelta = -8.0f;
}

// The animations of a moving ped, which all play at one speed
struct SpeedAnims
{
	CAnimBlendAssociation *walkStart;
	CAnimBlendAssociation *walk;
	CAnimBlendAssociation *run;
	CAnimBlendAssociation *sprint;
};

static void
SetMoveAnimSpeeds(const SpeedAnims &anims, float speed)
{
	if (anims.walkStart)
		anims.walkStart->speed = speed;
	if (anims.walk)
		anims.walk->speed = speed;
	if (anims.run)
		anims.run->speed = speed;
	if (anims.sprint)
		anims.sprint->speed = speed;
}

static void
RestartMoveAnims(CAnimBlendAssociation *curWalkAssoc, CAnimBlendAssociation *curRunAssoc, CAnimBlendAssociation *curSprintAssoc)
{
	if (curWalkAssoc)
		curWalkAssoc->SetCurrentTime(0.0f);
	if (curRunAssoc)
		curRunAssoc->SetCurrentTime(0.0f);
	if (curSprintAssoc)
		curSprintAssoc->SetCurrentTime(0.0f);
}

static void
BlendWalkAndRun(CPlayerPed *player, CAnimBlendAssociation *curWalkAssoc, CAnimBlendAssociation *curRunAssoc)
{
	if (player->m_fMoveSpeed < 1.0f) {
		curWalkAssoc->blendAmount = 1.0f;
		curRunAssoc->blendAmount = 0.0f;
		player->m_nMoveState = PEDMOVE_WALK;
	} else if (player->m_fMoveSpeed < 2.0f) {
		curWalkAssoc->blendAmount = 2.0f - player->m_fMoveSpeed;
		curRunAssoc->blendAmount = player->m_fMoveSpeed - 1.0f;
		player->m_nMoveState = PEDMOVE_RUN;
	} else {
		curWalkAssoc->blendAmount = 0.0f;
		curRunAssoc->blendAmount = 1.0f;
		player->m_nMoveState = PEDMOVE_RUN;
	}
}

static AnimationId
GetRunStopAnim(CAnimBlendAssociation *curSprintAssoc)
{
	AnimationId runStopAnim;

	if (curSprintAssoc->currentTime / curSprintAssoc->hierarchy->totalLength < 0.5) // double
		runStopAnim = ANIM_STD_RUNSTOP1;
	else
		runStopAnim = ANIM_STD_RUNSTOP2;

	return runStopAnim;
}

static void
FadeOutRunStops(CAnimBlendAssociation *curRunStopAssoc, CAnimBlendAssociation *curRunStopRAssoc)
{
	if (curRunStopAssoc) {
		FadeOutRunStop(curRunStopAssoc);
	} else if (curRunStopRAssoc) {
		FadeOutRunStop(curRunStopRAssoc);
	}
}

static bool
IsNoLongerSprinting(CAnimBlendAssociation *curSprintAssoc)
{
	return !curSprintAssoc || curSprintAssoc->blendDelta < 0.0f;
}

static bool
IsTooTiredToSprint(CPlayerPed *player, CAnimBlendAssociation *curSprintAssoc)
{
	return player->m_fCurrentStamina < 0.0f && (player->m_fCurrentStamina <= -150.0f || IsNoLongerSprinting(curSprintAssoc));
}

static void
StopSprintWhenTired(CPlayerPed *player, CAnimBlendAssociation *curSprintAssoc, CAnimBlendAssociation *curWalkStartAssoc)
{
	if (player->m_nMoveState == PEDMOVE_SPRINT) {
		if (IsTooTiredToSprint(player, curSprintAssoc))
			player->m_nMoveState = PEDMOVE_STILL;

		if (curWalkStartAssoc)
			player->m_nMoveState = PEDMOVE_STILL;
	}
}

static void
DeleteRunStops(CPlayerPed *player, CAnimBlendAssociation *curRunStopAssoc, CAnimBlendAssociation *curRunStopRAssoc)
{
	if (curRunStopAssoc) {
		delete curRunStopAssoc;
		player->RestoreHeadingRate();
	}
	if (curRunStopRAssoc) {
		delete curRunStopRAssoc;
		player->RestoreHeadingRate();
	}
}

static void
EndWalkStart(CAnimBlendAssociation *curWalkAssoc, CAnimBlendAssociation *curRunAssoc, CAnimBlendAssociation *&curWalkStartAssoc)
{
	if (curWalkStartAssoc && !(curWalkStartAssoc->IsRunning())) {
		delete curWalkStartAssoc;
		curWalkStartAssoc = nil;
		curWalkAssoc->SetRun();
		curRunAssoc->SetRun();
	}
}

static void
FindOtherIdleAnim(CPlayerPed *player, CAnimBlendAssociation *&curIdleAssoc)
{
	if (!curIdleAssoc)
		curIdleAssoc = RpAnimBlendClumpGetAssociation(player->GetClump(), ANIM_STD_IDLE_TIRED);
	if (!curIdleAssoc)
		curIdleAssoc = RpAnimBlendClumpGetAssociation(player->GetClump(), ANIM_STD_FIGHT_IDLE);
}

static void
RestartWalkAndRun(CAnimBlendAssociation *curWalkAssoc, CAnimBlendAssociation *curRunAssoc)
{
	if (curWalkAssoc)
		curWalkAssoc->SetCurrentTime(0.0f);
	if (curRunAssoc)
		curRunAssoc->SetCurrentTime(0.0f);
}

static void
StopWalkAndRun(CAnimBlendAssociation *curWalkAssoc, CAnimBlendAssociation *curRunAssoc)
{
	curWalkAssoc->flags &= ~ASSOC_RUNNING;
	curRunAssoc->flags &= ~ASSOC_RUNNING;
	curWalkAssoc->blendAmount = 0.0f;
	curRunAssoc->blendAmount = 0.0f;
}

static void
BlendRunIntoSprint(CAnimBlendAssociation *curRunAssoc, CAnimBlendAssociation *curSprintAssoc)
{
	if (curSprintAssoc->blendDelta < 0.0f) {
		curSprintAssoc->blendDelta = 2.0f;
		curRunAssoc->blendDelta = -2.0f;
	}
}

static bool
IsStoppingRun(CAnimBlendAssociation *curRunStopAssoc, CAnimBlendAssociation *curRunStopRAssoc)
{
	return curRunStopAssoc && curRunStopAssoc->blendDelta >= 0.0f || curRunStopRAssoc && curRunStopRAssoc->blendDelta >= 0.0f;
}

static bool
HasToCatchBreath(CPlayerPed *player, CAnimBlendAssociation *curIdleAssoc)
{
	return player->m_fCurrentStamina < 0.0f && curIdleAssoc->animId != ANIM_STD_IDLE_TIRED
		&& !CWorld::TestSphereAgainstWorld(player->GetPosition(), 0.5f, nil, { true, false, false, false, false, false });
}

static bool
IsNotSprinting(CPlayerPed *player)
{
	return player->m_nMoveState != PEDMOVE_SPRINT || player->m_fMoveSpeed < 0.4f;
}

static bool
IsStillSprinting(CAnimBlendAssociation *curSprintAssoc)
{
	return curSprintAssoc->blendDelta >= 0.0f || curSprintAssoc->blendAmount >= 0.8f;
}

static void
StopSprinting(CPlayerPed *player, CAnimBlendAssociation *curWalkAssoc, CAnimBlendAssociation *curRunAssoc, CAnimBlendAssociation *curSprintAssoc)
{
	if (curSprintAssoc->blendAmount == 0.0f) {
		curSprintAssoc->blendDelta = -1000.0f;
		curSprintAssoc->flags |= ASSOC_DELETEFADEDOUT;

	} else if (IsStillSprinting(curSprintAssoc)) {
		if (player->m_fMoveSpeed < 0.4f) {
			AnimationId runStopAnim;
			runStopAnim = GetRunStopAnim(curSprintAssoc);
			CAnimBlendAssociation* newRunStopAssoc = CAnimManager::AddAnimation(player->GetClump(), ASSOCGRP_STD, runStopAnim);
			newRunStopAssoc->blendAmount = 1.0f;
			newRunStopAssoc->SetDeleteCallback(player->RestoreHeadingRateCB, player);
			player->m_headingRate = 0.0f;
			curSprintAssoc->flags |= ASSOC_DELETEFADEDOUT;
			curSprintAssoc->blendDelta = -1000.0f;
			curWalkAssoc->flags &= ~ASSOC_RUNNING;
			curWalkAssoc->blendAmount = 0.0f;
			curWalkAssoc->blendDelta = 0.0f;
			curRunAssoc->flags &= ~ASSOC_RUNNING;
			curRunAssoc->blendAmount = 0.0f;
			curRunAssoc->blendDelta = 0.0f;

		} else if (curSprintAssoc->blendDelta >= 0.0f) {
			// Stop sprinting when tired
			curSprintAssoc->flags |= ASSOC_DELETEFADEDOUT;
			curSprintAssoc->blendDelta = -1.0f;
			curRunAssoc->blendDelta = 1.0f;
		}
	} else if (player->m_fMoveSpeed < 1.0f) {
		curSprintAssoc->blendDelta = -8.0f;
		curRunAssoc->blendDelta = 8.0f;
	}
}

static bool
HasStopped(CPlayerPed *player, CAnimBlendAssociation *curSprintAssoc)
{
	return player->m_fMoveSpeed == 0.0f && !curSprintAssoc;
}

static void
FadeInIdle(CAnimBlendAssociation *curIdleAssoc)
{
	curIdleAssoc->blendAmount = 0.0f;
	curIdleAssoc->blendDelta = 8.0f;
}

static void
DeleteIdleAnims(CPlayerPed *player, CAnimBlendAssociation *curIdleAssoc, CAnimBlendAssociation *curSprintAssoc)
{
	delete curIdleAssoc;
	delete RpAnimBlendClumpGetAssociation(player->GetClump(), ANIM_STD_IDLE_TIRED);
	delete RpAnimBlendClumpGetAssociation(player->GetClump(), ANIM_STD_FIGHT_IDLE);
	delete curSprintAssoc;
}

static CAnimBlendAssociation*
StartRunFromSprint(CPlayerPed *player, CAnimBlendAssociation *curWalkAssoc, CAnimBlendAssociation *curRunAssoc)
{
	CAnimBlendAssociation *curSprintAssoc;

	curWalkAssoc->blendAmount = 0.0f;
	curRunAssoc->blendAmount = 1.0f;
	curSprintAssoc = CAnimManager::BlendAnimation(player->GetClump(), player->m_animGroup, ANIM_STD_RUNFAST, 2.0f);
	return curSprintAssoc;
}

static bool
IsRunStopPlaying(CAnimBlendAssociation *curRunStopAssoc, CAnimBlendAssociation *curRunStopRAssoc)
{
	return (curRunStopAssoc && curRunStopAssoc->IsRunning()) || (curRunStopRAssoc && curRunStopRAssoc->IsRunning());
}

// The animations of the player that adrenaline makes faster
struct AdrenalineAnims
{
	CAnimBlendAssociation *curWalkStartAssoc;
	CAnimBlendAssociation *curWalkAssoc;
	CAnimBlendAssociation *curRunAssoc;
	CAnimBlendAssociation *curSprintAssoc;
};

static void
ProcessAdrenaline(CPlayerPed *player, const AdrenalineAnims &anims)
{
	if (player->m_bAdrenalineActive) {
		if (CTimer::GetTimeInMilliseconds() > player->m_nAdrenalineTime) {
			player->m_bAdrenalineActive = false;
			CTimer::SetTimeScale(1.0f);
			SetMoveAnimSpeeds({ anims.curWalkStartAssoc, anims.curWalkAssoc, anims.curRunAssoc, anims.curSprintAssoc }, 1.0f);
		} else {
			CTimer::SetTimeScale(1.0f / 3);
			SetMoveAnimSpeeds({ anims.curWalkStartAssoc, anims.curWalkAssoc, anims.curRunAssoc, anims.curSprintAssoc }, 2.0f);
		}
	}
}

static bool
HasRecovered(CPlayerPed *player, CAnimBlendAssociation *curIdleAssoc)
{
	return player->m_fCurrentStamina > 0.0f && curIdleAssoc->animId == ANIM_STD_IDLE_TIRED;
}

static void
SprintOrStartSprint(CPlayerPed *player, CAnimBlendAssociation *curWalkAssoc, CAnimBlendAssociation *curRunAssoc, CAnimBlendAssociation *&curSprintAssoc)
{
	if (curSprintAssoc) {
		// We have anim, do it
		BlendRunIntoSprint(curRunAssoc, curSprintAssoc);
	} else {
		// Transition between run-sprint
		curSprintAssoc = StartRunFromSprint(player, curWalkAssoc, curRunAssoc);
	}
}

static void
StartWalking(CPlayerPed *player, CAnimBlendAssociation *&curWalkStartAssoc)
{
	if (curWalkStartAssoc) {
		curWalkStartAssoc->blendAmount = 1.0f;
		curWalkStartAssoc->blendDelta = 0.0f;
	} else {
		curWalkStartAssoc = CAnimManager::AddAnimation(player->GetClump(), player->m_animGroup, ANIM_STD_STARTWALK);
	}
}

static void
AddMissingMoveAnim(CPlayerPed *player, CAnimBlendAssociation *&moveAssoc, AnimationId anim)
{
	if (!moveAssoc) {
		moveAssoc = CAnimManager::AddAnimation(player->GetClump(), player->m_animGroup, anim);
		moveAssoc->blendAmount = 0.0f;
	}
}

static bool
IsOutOfBreath(CPlayerPed *player)
{
	return player->m_fCurrentStamina < 0.0f && !CWorld::TestSphereAgainstWorld(player->GetPosition(), 0.5f,
		nil, { true, false, false, false, false, false });
}

static void
RestartAnimsAfterReset(CPlayerPed *player, CAnimBlendAssociation *curWalkAssoc, CAnimBlendAssociation *curRunAssoc, CAnimBlendAssociation *curSprintAssoc)
{
	if (player->bResetWalkAnims) {
		RestartMoveAnims(curWalkAssoc, curRunAssoc, curSprintAssoc);
		player->bResetWalkAnims = false;
	}
}

// The animations of a player who starts to walk, walks and runs
struct WalkRunAnims
{
	CAnimBlendAssociation *curWalkAssoc;
	CAnimBlendAssociation *curRunAssoc;
	CAnimBlendAssociation *curWalkStartAssoc;
};

static void
BlendMoveAnims(CPlayerPed *player, const WalkRunAnims &anims, CAnimBlendAssociation *&curSprintAssoc)
{
	if (curSprintAssoc && IsNotSprinting(player)) {
		// Stop sprinting in various conditions
		StopSprinting(player, anims.curWalkAssoc, anims.curRunAssoc, curSprintAssoc);

	} else if (anims.curWalkStartAssoc) {
		// Walk start and walk/run shouldn't run at the same time
		StopWalkAndRun(anims.curWalkAssoc, anims.curRunAssoc);

	} else if (player->m_nMoveState == PEDMOVE_SPRINT) {
		SprintOrStartSprint(player, anims.curWalkAssoc, anims.curRunAssoc, curSprintAssoc);
		player->UseSprintEnergy();
	} else {
		BlendWalkAndRun(player, anims.curWalkAssoc, anims.curRunAssoc);
	}
}

static void
StartIdling(CPlayerPed *player, CAnimBlendAssociation *&curIdleAssoc)
{
	if (!curIdleAssoc) {
		if (player->m_fCurrentStamina < 0.0f && !CWorld::TestSphereAgainstWorld(player->GetPosition(), 0.5f,
				nil, { true, false, false, false, false, false })) {
			curIdleAssoc = CAnimManager::BlendAnimation(player->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 4.0f);
			
		} else {
			curIdleAssoc = CAnimManager::BlendAnimation(player->GetClump(), player->m_animGroup, ANIM_STD_IDLE, 4.0f);
		}

		player->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(2500, 4000);
	}
}

static void
StandIdle(CPlayerPed *player, CAnimBlendAssociation *curIdleAssoc)
{
	StartIdling(player, curIdleAssoc);

	if (HasRecovered(player, curIdleAssoc)) {
		CAnimManager::BlendAnimation(player->GetClump(), player->m_animGroup, ANIM_STD_IDLE, 4.0f);

	} else if (player->m_nPedState != PED_FIGHT) {
		if (HasToCatchBreath(player, curIdleAssoc)) {
			CAnimManager::BlendAnimation(player->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 4.0f);

		} else if (curIdleAssoc->animId != ANIM_STD_IDLE) {
			CAnimManager::BlendAnimation(player->GetClump(), player->m_animGroup, ANIM_STD_IDLE, 4.0f);
		}
	}
	player->m_nMoveState = PEDMOVE_STILL;
}

static void
IdleAfterRun(CPlayerPed *player, CAnimBlendAssociation *&curIdleAssoc)
{
	if (!curIdleAssoc) {
		if (IsOutOfBreath(player)) {
			curIdleAssoc = CAnimManager::BlendAnimation(player->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 8.0f);

		} else {
			curIdleAssoc = CAnimManager::BlendAnimation(player->GetClump(), player->m_animGroup, ANIM_STD_IDLE, 8.0f);
		}
		player->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(2500, 4000);
	}
}

// The animations that change when an idle player starts to walk
struct IdleMoveAnims
{
	CAnimBlendAssociation *curIdleAssoc;
	CAnimBlendAssociation *curWalkAssoc;
	CAnimBlendAssociation *curRunAssoc;
};

static void
LeaveIdling(CPlayerPed *player, const IdleMoveAnims &anims, CAnimBlendAssociation *&curWalkStartAssoc, CAnimBlendAssociation *&curSprintAssoc)
{
	if (anims.curIdleAssoc) {
		StartWalking(player, curWalkStartAssoc);
		RestartWalkAndRun(anims.curWalkAssoc, anims.curRunAssoc);

		DeleteIdleAnims(player, anims.curIdleAssoc, curSprintAssoc);

		curSprintAssoc = nil;
		player->m_nMoveState = PEDMOVE_WALK;
	}
}

void
CPlayerPed::SetRealMoveAnim(void)
{
	CAnimBlendAssociation *curWalkAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_WALK);
	CAnimBlendAssociation *curRunAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_RUN);
	CAnimBlendAssociation *curSprintAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_RUNFAST);
	CAnimBlendAssociation *curWalkStartAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_STARTWALK);
	CAnimBlendAssociation *curIdleAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_IDLE);
	CAnimBlendAssociation *curRunStopAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_RUNSTOP1);
	CAnimBlendAssociation *curRunStopRAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_RUNSTOP2);
	RestartAnimsAfterReset(this, curWalkAssoc, curRunAssoc, curSprintAssoc);

	FindOtherIdleAnim(this, curIdleAssoc);

	if (!IsRunStopPlaying(curRunStopAssoc, curRunStopRAssoc)) {

		if (IsStoppingRun(curRunStopAssoc, curRunStopRAssoc)) {
			FadeOutRunStops(curRunStopAssoc, curRunStopRAssoc);
			
			RestoreHeadingRate();
			IdleAfterRun(this, curIdleAssoc);
			FadeInIdle(curIdleAssoc);

		} else if (HasStopped(this, curSprintAssoc)) {
			StandIdle(this, curIdleAssoc);

		} else {
			LeaveIdling(this, { curIdleAssoc, curWalkAssoc, curRunAssoc }, curWalkStartAssoc, curSprintAssoc);
			DeleteRunStops(this, curRunStopAssoc, curRunStopRAssoc);
			AddMissingMoveAnim(this, curWalkAssoc, ANIM_STD_WALK);
			AddMissingMoveAnim(this, curRunAssoc, ANIM_STD_RUN);
			EndWalkStart(curWalkAssoc, curRunAssoc, curWalkStartAssoc);
			StopSprintWhenTired(this, curSprintAssoc, curWalkStartAssoc);

			BlendMoveAnims(this, { curWalkAssoc, curRunAssoc, curWalkStartAssoc }, curSprintAssoc);
		}
	}
	ProcessAdrenaline(this, { curWalkStartAssoc, curWalkAssoc, curRunAssoc, curSprintAssoc });
}

void
CPlayerPed::RestoreSprintEnergy(float restoreSpeed)
{
	if (m_fCurrentStamina < m_fMaxStamina)
		m_fCurrentStamina += restoreSpeed * CTimer::GetTimeStep() * 0.5f;
}

static bool
KeepsRunning(CPlayerPed *player, CPad *padUsed)
{
	return player->m_fMoveSpeed > 1.5f
		&& padUsed && (padUsed->GetPedWalkLeftRight() != 0.0f || padUsed->GetPedWalkUpDown() != 0.0f);
}

static bool
HasJustLanded(CAnimBlendAssociation *landAssoc)
{
	return landAssoc && landAssoc->currentTime == 0.0f;
}

// Cancels landing anim while running & jumping? I think
void
CPlayerPed::RunningLand(CPad *padUsed)
{
	CAnimBlendAssociation *landAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_FALL_LAND);
	if (HasJustLanded(landAssoc) && KeepsRunning(this, padUsed)) {

		landAssoc->blendDelta = -1000.0f;
		landAssoc->flags |= ASSOC_DELETEFADEDOUT;

		CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_JUMP_LAND)->SetFinishCallback(FinishJumpCB, this);

		if (m_nPedState == PED_JUMP)
			RestorePreviousState();
	}
}
