#include "common.h"
#include "harness.h"
#include "main.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "Wanted.h"
#include "AnimBlendAssociation.h"
#include "DMAudio.h"
#include "General.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Camera.h"
#include "PedPlacement.h"
#include "ZoneCull.h"
#include "Pad.h"
#include "Pickups.h"
#include "Train.h"
#include "PedRoutes.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "WaterLevel.h"
#include "CarAI.h"
#include "Zones.h"
#include "Cranes.h"

static bool
CanBeUsedAsCover(CVehicle *veh)
{
	return veh->m_vecMoveSpeed.Magnitude() <= 0.02f
	       && !veh->bIsBus
	       && !veh->bIsVan
	       && !veh->bIsBig
	       && veh->m_numPedsUseItAsCover < 3;
}

static void
LookAtPedInObjective(CPed *ped)
{
	if (!ped->m_pLookTarget || ped->m_pLookTarget != ped->m_pedInObjective) {
		ped->m_pLookTarget = ped->m_pedInObjective;
		ped->m_pLookTarget->RegisterReference((CEntity **) &ped->m_pLookTarget);
	}
}

static CVehicle*
FindCarForCover(CPed *ped)
{
	CVehicle *foundVeh = nil;
	float maxDist = 225.0f;
	CVector pos = ped->GetPosition();
	int16 lastVehicle;
	CEntity *vehicles[8];
	CWorld::FindObjectsInRange(pos, { CHECK_NEARBY_THINGS_MAX_DIST, true, &lastVehicle, 6, vehicles }, { false, true, false, false, false });

	for (int i = 0; i < lastVehicle; i++) {
		CVehicle *veh = (CVehicle*) vehicles[i];
		if (CanBeUsedAsCover(veh)) {
			float dist = (ped->GetPosition() - veh->GetPosition()).MagnitudeSqr();
			if (dist < maxDist) {
				maxDist = dist;
				foundVeh = veh;
			}
		}
	}

	return foundVeh;
}

static CVector
ChooseCoverPosition(CPed *ped, CVehicle *foundVeh)
{
	// Unused.
	// CVector lfWheelPos, rfWheelPos;
	// foundVeh->GetComponentWorldPosition(CAR_WHEEL_RF, rfWheelPos);
	// foundVeh->GetComponentWorldPosition(CAR_WHEEL_LF, lfWheelPos);
	CVector rightSide, leftSide;

	// 3 persons can use the car as cover. Found the correct position for us.
	if (foundVeh->m_numPedsUseItAsCover == 2) {
		rightSide = CVector(1.5f, -0.5f, 0.0f);
		leftSide = CVector(-1.5f, -0.5f, 0.0f);
	} else if (foundVeh->m_numPedsUseItAsCover == 1) {
		rightSide = CVector(1.5f, 0.5f, 0.0f);
		leftSide = CVector(-1.5f, 0.5f, 0.0f);
	} else if (foundVeh->m_numPedsUseItAsCover == 0) {
		rightSide = CVector(1.5f, 0.0f, 0.0f);
		leftSide = CVector(-1.5f, 0.0f, 0.0f);
	}

	CMatrix vehMatrix(foundVeh->GetMatrix());
	CVector duckAtRightSide = Multiply3x3(vehMatrix, rightSide) + foundVeh->GetPosition();

	CVector duckAtLeftSide = Multiply3x3(vehMatrix, leftSide) + foundVeh->GetPosition();

	CVector distWithPedRightSide = ped->m_pedInObjective->GetPosition() - duckAtRightSide;
	CVector distWithPedLeftSide = ped->m_pedInObjective->GetPosition() - duckAtLeftSide;

	CVector duckPos;
	if (distWithPedRightSide.MagnitudeSqr() <= distWithPedLeftSide.MagnitudeSqr())
		duckPos = duckAtLeftSide;
	else
		duckPos = duckAtRightSide;

	return duckPos;
}

static bool
CanTakeCoverAt(CPed *ped, CVector &duckPos)
{
	return CWorld::TestSphereAgainstWorld(duckPos, 0.5f, nil, { true, true, true, false, false, false })
		&& CWorld::GetIsLineOfSightClear(ped->GetPosition(), duckPos, { 1, 0, 0, 1, 0, 0, 0 });
}

static bool
IsSeekingVehicle(CPed *ped)
{
	return ped->m_pSeekTarget && ped->m_pSeekTarget->IsVehicle();
}

static void
LeaveCover(CPed *ped)
{
	ped->bCrouchWhenShooting = false;
	ped->bKindaStayInSamePlace = false;
	ped->bIsDucking = false;
	ped->bDuckAndCover = false;
	ped->m_headingRate = 10.0f;
	ped->m_duckAndCoverTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(20000,30000);
	if (IsSeekingVehicle(ped))
		((CVehicle*)ped->m_pSeekTarget)->m_numPedsUseItAsCover--;
}

static void
StayInCover(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() <= ped->m_leaveCarTimer) {
		LookAtPedInObjective(ped);
		if (!ped->bIsAimingGun)
			ped->SetAimFlag(ped->m_pedInObjective);

	} else {
		LeaveCover(ped);
	}
}

static bool
GoToCover(CPed *ped)
{
	bool justDucked = false;
	CVehicle *foundVeh = FindCarForCover(ped);
	if (foundVeh) {
		CVector duckPos = ChooseCoverPosition(ped, foundVeh);

		if (CanTakeCoverAt(ped, duckPos)) {
			ped->SetSeek(duckPos, 1.0f);
			ped->m_headingRate = 15.0f;
			ped->bIsRunning = true;
			ped->bDuckAndCover = true;
			justDucked = true;
			ped->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 500;
			if (foundVeh->bIsLawEnforcer)
				ped->m_carInObjective = foundVeh;

			// BUG? Shouldn't we register the reference?
			ped->m_pSeekTarget = foundVeh;
			ped->ClearPointGunAt();
		} else {
			ped->m_duckAndCoverTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(10000, 15000);
			ped->bDuckAndCover = false;
		}
	} else {
		ped->bDuckAndCover = false;
	}
	return justDucked;
}

static void
StopInCover(CPed *ped)
{
	ped->bKindaStayInSamePlace = true;
	ped->bDuckAndCover = false;
	ped->m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
	if (IsSeekingVehicle(ped))
		((CVehicle*)ped->m_pSeekTarget)->m_numPedsUseItAsCover++;

	ped->SetIdle();
	ped->SetMoveState(PEDMOVE_STILL);
	ped->SetMoveAnim();
	LookAtPedInObjective(ped);
}

bool
CPed::DuckAndCover(void)
{
	if (!m_pedInObjective || CTimer::GetTimeInMilliseconds() <= m_duckAndCoverTimer)
		return false;

	if (bKindaStayInSamePlace){

		StayInCover(this);
		return false;
	}

	bool justDucked = false;
	bIsDucking = false;
	bCrouchWhenShooting = false;
	if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
		justDucked = GoToCover(this);
	}

	if (!justDucked && !bDuckAndCover)
		return false;
	
	if (!Seek())
		return true;

	StopInCover(this);

	m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(3000, 6000);
	return false;
}

static bool
IsAttackingOrAiming(CPed *ped)
{
	return ped->m_nPedState == PED_ATTACK || ped->m_nPedState == PED_AIM_GUN;
}

static bool
IsDuckAnimOver(CAnimBlendAssociation *duckAssoc)
{
	return !duckAssoc || duckAssoc->blendDelta < 0.0f;
}

void
CPed::SetDuck(uint32 time)
{
	if (bIsDucking || CTimer::GetTimeInMilliseconds() <= m_duckTimer)
		return;

	if (!bCrouchWhenShooting || !IsAttackingOrAiming(this)) {
		CAnimBlendAssociation *duckAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_DUCK_DOWN);
		if (IsDuckAnimOver(duckAssoc)) {
			CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_DOWN, 4.0f);
			bIsDucking = true;
			m_duckTimer = CTimer::GetTimeInMilliseconds() + time;
		}
		return;
	}

	CAnimBlendAssociation *duckAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_DUCK_LOW);
	if (IsDuckAnimOver(duckAssoc)) {
		CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_LOW, 4.0f);
		bIsDucking = true;
		m_duckTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

void
CPed::Duck(void)
{
	if (CTimer::GetTimeInMilliseconds() > m_duckTimer)
		ClearDuck();
}

static void
StandUpToShoot(CPed *ped)
{
	CAnimBlendAssociation *animAssoc;

	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RBLOCK_SHOOT);
	if (!animAssoc || animAssoc->blendDelta < 0.0f) {
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_RBLOCK_SHOOT, 4.0f);
	}
}

void
CPed::ClearDuck(void)
{
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_DUCK_DOWN);
	if (!animAssoc) {
		animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_DUCK_LOW);

		if (!animAssoc) {
			bIsDucking = false;
			return;
		}
	}

	if (!bCrouchWhenShooting)
		return;

	if (m_nPedState != PED_ATTACK && m_nPedState != PED_AIM_GUN)
		return;

	StandUpToShoot(this);
}
