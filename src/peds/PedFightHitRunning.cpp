#include "common.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "DMAudio.h"
#include "General.h"
#include "PlayerPed.h"
#include "PedFightHitRunning.h"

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
StaggerOrDuck(CPed *ped, uint8 direction)
{
#ifndef VC_PED_PORTS
	if (ped->IsPlayer() || CGeneral::GetRandomNumber() & 3) {
#else
	if (ped->IsPlayer() || CGeneral::GetRandomNumber() & 1) {
#endif
		ShowHitByGun(ped, direction);
	} else {
		int time = CGeneral::GetRandomNumberInRange(1000, 3000);
		ped->SetWaitState(WAITSTATE_PLAYANIM_DUCK, &time);
	}
}

static bool
IsLuckyToStayUp(CPed *ped)
{
#ifndef VC_PED_PORTS
	return (ped->IsPlayer() || CGeneral::GetRandomNumber() & 3) && CGeneral::GetRandomNumber() & 7;
#else
	return (ped->IsPlayer() || CGeneral::GetRandomNumber() & 1) && CGeneral::GetRandomNumber() & 7;
#endif
}

void
HitRunningPed(CPed *ped, uint8 direction, uint8 hitLevel)
{
#ifndef VC_PED_PORTS
	if (hitLevel != HITLEVEL_HIGH && hitLevel != HITLEVEL_LOW || IsLuckyToStayUp(ped)) {
#else
	if (hitLevel != HITLEVEL_HIGH && hitLevel != HITLEVEL_LOW || IsLuckyToStayUp(ped)) {
#endif
		StaggerOrDuck(ped, direction);
	} else {
#ifndef VC_PED_PORTS
		FallWhileRunning(ped, direction);
#else
		FallOrFlinchWhileRunning(ped, direction, hitLevel);
#endif
	}
	ped->Say(SOUND_PED_DEFEND);
}
