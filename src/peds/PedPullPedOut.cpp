#include "common.h"
#include "main.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Pad.h"
#include "CopPed.h"
#include "WaterLevel.h"
#include "Cranes.h"
#include "Automobile.h"
#include "DMAudio.h"
#include "PlayerPed.h"

static void
StopAnim(CAnimBlendAssociation *animAssoc)
{
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
}

static bool
HasMovementInput(CPad *pad)
{
	return pad->GetTarget()
	       || pad->NewState.LeftStickX
	       || pad->NewState.LeftStickY
	       || pad->NewState.DPadUp
	       || pad->NewState.DPadDown
	       || pad->NewState.DPadLeft
	       || pad->NewState.DPadRight;
}

static AnimationId
ChooseGetInAnimAfterPull(CPed *ped, bool isLow)
{
	AnimationId animToPlay;
	if (ped->m_vehDoor != CAR_DOOR_LF && ped->m_vehDoor != CAR_DOOR_LR) {
		if (isLow)
			animToPlay = ANIM_STD_CAR_GET_IN_LO_RHS;
		else
			animToPlay = ANIM_STD_CAR_GET_IN_RHS;
	} else if (isLow) {
		animToPlay = ANIM_STD_CAR_GET_IN_LO_LHS;
	} else {
		animToPlay = ANIM_STD_CAR_GET_IN_LHS;
	}
	return animToPlay;
}

static void
FindPadOfPlayer(CPed *ped, int &padNo)
{
	switch (ped->m_nPedType) {
		case PEDTYPE_PLAYER1:
			padNo = 0;
			break;
		case PEDTYPE_PLAYER2:
			padNo = 1;
			break;
		case PEDTYPE_PLAYER3:
			padNo = 2;
			break;
		case PEDTYPE_PLAYER4:
			padNo = 3;
			break;
	}
}

void
CPed::PedAnimPullPedOutCB(CAnimBlendAssociation* animAssoc, void* arg)
{
	CPed* ped = (CPed*)arg;

	CVehicle* veh = ped->m_pMyVehicle;
	StopAnim(animAssoc);

	if (!ped->EnteringCar()) {
		ped->QuitEnteringCar();
		return;
	}

	if (!ped->IsNotInWreckedVehicle())
		return;

#ifdef CANCELLABLE_CAR_ENTER
	if (ped->bCancelEnteringCar) {
		ped->QuitEnteringCar();
		ped->RestorePreviousObjective();
		ped->bCancelEnteringCar = false;
		return;
	}
#endif

	bool isLow = !!veh->bLowVehicle;

	int padNo;
	if (ped->IsPlayer()) {

		// BUG? This will cause crash if m_nPedType is bigger then 1, there are only 2 pads
		FindPadOfPlayer(ped, padNo);
		CPad *pad = CPad::GetPad(padNo);

		if (!pad->ArePlayerControlsDisabled()) {

			if (HasMovementInput(pad)) {
				ped->QuitEnteringCar();
				ped->RestorePreviousObjective();
				return;
			}
		}
	}

	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		AnimationId animToPlay;
		animToPlay = ChooseGetInAnimAfterPull(ped, isLow);
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, animToPlay);
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
	} else {
		ped->QuitEnteringCar();
	}
}
