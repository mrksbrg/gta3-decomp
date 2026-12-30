#include "common.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "DMAudio.h"
#include "General.h"
#include "PlayerPed.h"
#include "PedFightHitRunning.h"
#include "PedFightHitByGun.h"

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

void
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
