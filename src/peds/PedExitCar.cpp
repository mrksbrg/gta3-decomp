#include "common.h"

#include "main.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "PedPlacement.h"
#include "Pad.h"
#include "WaterLevel.h"
#include "Automobile.h"
#include "World.h"

static void
StopAnim(CAnimBlendAssociation *animAssoc)
{
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
}

static bool
ShouldLineUpAtEnd(AnimationId exitAnim, float animTime)
{
	return exitAnim == ANIM_STD_CAR_CLOSE_RHS || exitAnim == ANIM_STD_CAR_CLOSE_LHS || animTime > 0.3f;
}

static void
LineUpWhileExiting(CPed *ped, AnimationId exitAnim, float animTime)
{
	// Car is upside down
	if (ped->m_pMyVehicle->GetUp().z > -0.8f) {
		if (ShouldLineUpAtEnd(exitAnim, animTime))
			ped->LineUpPedWithCar(LINE_UP_TO_CAR_END);
		else
			ped->LineUpPedWithCar((ped->m_pMyVehicle->GetModelIndex() == MI_DODO ? LINE_UP_TO_CAR_END : LINE_UP_TO_CAR_START));
	} else {
		ped->LineUpPedWithCar(LINE_UP_TO_CAR_END);
	}
}

static bool
ShouldKnockOver(CPed *foundPed, float animTime)
{
	return foundPed && animTime > 0.4f && foundPed->IsPedInControl();
}

void
CPed::ExitCar(void)
{
	if (!m_pVehicleAnim)
		return;

	AnimationId exitAnim = (AnimationId) m_pVehicleAnim->animId;
	float animTime = m_pVehicleAnim->currentTime;

	m_pMyVehicle->ProcessOpenDoor(m_vehDoor, exitAnim, animTime);

	if (m_pSeekTarget) {
		LineUpWhileExiting(this, exitAnim, animTime);
	}

	// If there is someone in front of the door, make him fall while we exit.
	if (m_nPedState == PED_EXIT_CAR) {
		CPed *foundPed = nil;
		for (int i = 0; i < m_numNearPeds; i++) {
			if ((m_nearPeds[i]->GetPosition() - GetPosition()).MagnitudeSqr2D() < 0.04f) {
				foundPed = m_nearPeds[i];
				break;
			}
		}
		if (ShouldKnockOver(foundPed, animTime))
			foundPed->SetFall(1000, ANIM_STD_HIGHIMPACT_FRONT, 1);
	}
}

static void
StopRightAndDrivebyAnims(CPed *ped)
{
	CAnimBlendAssociation *animAssoc;

	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVE_LEFT);
	StopAnim(animAssoc);
	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVE_RIGHT);
	StopAnim(animAssoc);
	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVEBY_LEFT);
	StopAnim(animAssoc);
	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT);
	StopAnim(animAssoc);
}

void
CPed::RemoveInCarAnims(void)
{
	if (!IsPlayer())
		return;

	CAnimBlendAssociation *animAssoc;

	if (m_pMyVehicle && m_pMyVehicle->bLowVehicle) {
		animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_DRIVE_LEFT_LO);
		StopAnim(animAssoc);
		animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_DRIVE_RIGHT_LO);
		StopAnim(animAssoc);
		animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_DRIVEBY_LEFT);
		StopAnim(animAssoc);
		animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT);
		StopAnim(animAssoc);
	} else {
		StopRightAndDrivebyAnims(this);
	}

#ifdef VC_PED_PORTS
	animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_BOAT_DRIVE);
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
#endif

	animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_LOOKBEHIND);
	StopAnim(animAssoc);
}
