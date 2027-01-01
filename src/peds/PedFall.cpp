#include "common.h"

#include "main.h"
#include "Pools.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Bones.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Fire.h"
#include "DMAudio.h"
#include "General.h"
#include "VisibilityPlugins.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Radar.h"
#include "PedPlacement.h"
#include "Shadows.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "Population.h"
#include "Pad.h"
#include "Phones.h"
#include "TrafficLights.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "WaterLevel.h"
#include "Timecycle.h"
#include "ParticleObject.h"
#include "Floater.h"
#include "Range2D.h"
#include "Wanted.h"
#include "SaveBuf.h"

static CColPoint aTempPedColPts[MAX_COLLISION_POINTS];

static bool
IsUnableToFall(CPed *ped, uint8 evenIfNotInControl)
{
	return !ped->IsPedInControl() && (!evenIfNotInControl || ped->DyingOrDead());
}

void
CPed::SetFall(int extraTime, AnimationId animId, uint8 evenIfNotInControl)
{
	if (IsUnableToFall(this, evenIfNotInControl))
		return;

	ClearLookFlag();
	ClearAimFlag();
	SetStoredState();
	SetPedState(PED_FALL);
	CAnimBlendAssociation *fallAssoc = RpAnimBlendClumpGetAssociation(GetClump(), animId);
	
	if (fallAssoc) {
		fallAssoc->SetCurrentTime(0.0f);
		fallAssoc->blendAmount = 0.0f;
		fallAssoc->blendDelta = 8.0f;
		fallAssoc->SetRun();
	} else {
		fallAssoc = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, animId, 8.0f);
	}

	if (extraTime == -1) {
		m_getUpTimer = UINT32_MAX;
	} else if (fallAssoc) {
		if (IsPlayer()) {
			m_getUpTimer = 1000.0f * fallAssoc->hierarchy->totalLength
				+ CTimer::GetTimeInMilliseconds()
				+ 500.0f;
		} else {
			m_getUpTimer = 1000.0f * fallAssoc->hierarchy->totalLength
				+ CTimer::GetTimeInMilliseconds()
				+ extraTime
				+ ((m_randomSeed + CTimer::GetFrameCounter()) % 1000);
		}
	} else {
		m_getUpTimer = extraTime
			+ CTimer::GetTimeInMilliseconds()
			+ 1000
			+ ((m_randomSeed + CTimer::GetFrameCounter()) % 1000);
	}
	bFallenDown = true;
}

void
CPed::ClearFall(void)
{
	SetGetUp();
}

static bool
MayGetUp(CPed *ped)
{
	return ped->m_getUpTimer != UINT32_MAX && CTimer::GetTimeInMilliseconds() > ped->m_getUpTimer
#ifdef VC_PED_PORTS
		&& ped->bIsStanding
#endif
		;
}

void
CPed::Fall(void)
{
	if (MayGetUp(this))
		ClearFall();

	// VC plays animations ANIM_STD_FALL_ONBACK and ANIM_STD_FALL_ONFRONT in here, which doesn't exist in III.
}

bool
CPed::CheckIfInTheAir(void)
{
	if (bInVehicle)
		return false;

	CVector pos = GetPosition();
	CColPoint foundColPoint;
	CEntity *foundEntity;

	float startZ = pos.z - 1.54f;
	bool foundGround = CWorld::ProcessVerticalLine(pos, startZ, { &foundColPoint, &foundEntity, true, true, false, true, false, false }, nil);
	if (!foundGround && m_nPedState != PED_JUMP)
	{
		pos.z -= FEET_OFFSET;
		if (CWorld::TestSphereAgainstWorld(pos, 0.15f, this, { true, false, false, false, false, false }))
			foundGround = true;
	}
	return !foundGround;
}

void
CPed::SetInTheAir(void)
{
	if (bIsInTheAir)
		return;

	bIsInTheAir = true;
	CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_FALL_GLIDE, 4.0f);

	if (m_nPedState == PED_ATTACK) {
		ClearAttack();
		ClearPointGunAt();
	} else if (m_nPedState == PED_FIGHT) {
		EndFight(ENDFIGHT_FAST);
	}

}

static void
StartFalling(CPed *ped)
{
	if (!RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_FALL)) {
		if (ped->m_vecMoveSpeed.z < -0.1f)
			CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_FALL, 4.0f);
	}
}

void
CPed::InTheAir(void)
{
	CColPoint foundCol;
	CEntity *foundEnt;

	CVector ourPos = GetPosition();
	CVector bitBelow = GetPosition();
	bitBelow.z -= 4.04f;

	if (!(m_vecMoveSpeed.z < 0.0f && !bIsPedDieAnimPlaying))
		return;
	if (DyingOrDead())
		return;

	if (CWorld::ProcessLineOfSight(ourPos, bitBelow, { &foundCol, &foundEnt, true, true, false, true, false, false }, false)) {
		if (GetPosition().z - foundCol.point.z < 1.3f
#ifdef VC_PED_PORTS
			|| bIsStanding
#endif
			)
			SetLanding();
	} else {
		StartFalling(this);
	}
}

void
CPed::SetLanding(void)
{
	if (DyingOrDead())
		return;

	CAnimBlendAssociation *fallAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_FALL);
	CAnimBlendAssociation *landAssoc;

	RpAnimBlendClumpSetBlendDeltas(GetClump(), ASSOC_PARTIAL, -1000.0f);
	if (fallAssoc) {
		landAssoc = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_FALL_COLLAPSE);
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_FALL_COLLAPSE, 1.0f);

		if (IsPlayer())
			Say(SOUND_PED_LAND);

	} else {
		landAssoc = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_FALL_LAND);
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_FALL_LAND, 1.0f);
	}

	landAssoc->SetFinishCallback(PedLandCB, this);
	bIsInTheAir = false;
	bIsLanding = true;
}

static bool
IsVehicleInTheWay(CPed *ped, CVehicle *veh, CVehicle *collidingVeh)
{
	return veh && veh->m_vehType != VEHICLE_TYPE_BIKE ||
			collidingVeh && collidingVeh->IsVehicle() && collidingVeh->m_vehType != VEHICLE_TYPE_BIKE
			&& ((uint8)(CTimer::GetFrameCounter() + ped->m_randomSeed + 5) % 8 ||
		         CCollision::ProcessColModels(ped->GetMatrix(), *ped->GetColModel(), collidingVeh->GetMatrix(), *collidingVeh->GetColModel(),
					aTempPedColPts, nil, nil) > 0);
}

static void
HurtUnderCar(CPed *ped)
{
	if (ped->IsPlayer())
		ped->InflictDamage(nil, WEAPONTYPE_RUNOVERBYCAR, CTimer::GetTimeStep(), { PEDPIECE_TORSO, 0 });
	else {
		if (!CPad::GetPad(0)->ArePlayerControlsDisabled())
			return;

		ped->InflictDamage(nil, WEAPONTYPE_RUNOVERBYCAR, 1000.0f, { PEDPIECE_TORSO, 0 });
	}
}

static void
PlayGetUpAnim(CPed *ped)
{
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RUNFAST);
	if (animAssoc) {
		if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RUN)) {
			CAnimManager::BlendAnimation(ped->GetClump(), ped->m_animGroup, ANIM_STD_RUN, 8.0f);
		} else {
			CAnimManager::BlendAnimation(ped->GetClump(), ped->m_animGroup, ANIM_STD_IDLE, 8.0f);
		}
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}

	if (RpAnimBlendClumpGetFirstAssociation(ped->GetClump(), ASSOC_FRONTAL))
		animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_GET_UP_FRONT, 1000.0f);
	else
		animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);

	animAssoc->SetFinishCallback(ped->CPed::PedGetupCB,ped);
}

static void
TurnToAnimHeading(CPed *ped)
{
	if (ped->bUpdateAnimHeading) {
		ped->m_fRotationCur = CGeneral::LimitRadianAngle(ped->m_fRotationCur);
		ped->m_fRotationCur -= HALFPI;
		ped->bUpdateAnimHeading = false;
	}
}

void
CPed::SetGetUp(void)
{
	if (m_nPedState == PED_GETUP && bGetUpAnimStarted)
		return;

	if (!CanSetPedState())
		return;

	if (m_fHealth >= 1.0f || IsPedHeadAbovePos(-0.3f)) {
		TurnToAnimHeading(this);
		if (m_nPedState != PED_GETUP) {
			SetStoredState();
			SetPedState(PED_GETUP);
		}

		CVehicle *collidingVeh = (CVehicle*)m_pCollidingEntity;
		CVehicle *veh = (CVehicle*)CPedPlacement::IsPositionClearOfCars(&GetPosition());
		if (IsVehicleInTheWay(this, veh, collidingVeh)) {

			bGetUpAnimStarted = false;
			HurtUnderCar(this);
			return;
		}
		bGetUpAnimStarted = true;
		m_pCollidingEntity = nil;
		bKnockedUpIntoAir = false;
		PlayGetUpAnim(this);
	} else {
		m_fHealth = 0.0f;
		SetDie(ANIM_STD_NUM, 4.0f, 0.0f);
	}
}

static void
EndVehicleAnim(CPed *ped)
{
	if (ped->m_pVehicleAnim)
		ped->m_pVehicleAnim->blendDelta = -1000.0f;
}

static void
LeaveCarWhenDying(CPed *ped)
{
	if (ped->m_nPedState == PED_DRIVING) {
		if (!ped->IsPlayer())
			ped->FlagToDestroyWhenNextProcessed();
	} else if (ped->bInVehicle) {
		EndVehicleAnim(ped);
	} else if (ped->EnteringCar()) {
		ped->QuitEnteringCar();
	}
}

static void
PlayDieAnim(CPed *ped, AnimationId animId, float delta, float speed)
{
	CAnimBlendAssociation *dieAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, animId, delta);
	if (speed > 0.0f)
		dieAssoc->speed = speed;

	dieAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
	if (dieAssoc->IsRunning()) {
		dieAssoc->SetFinishCallback(ped->CPed::FinishDieAnimCB, ped);
		ped->bIsPedDieAnimPlaying = true;
	}
}

static bool
IsOnTheGround(CPed *ped)
{
	return ped->m_nPedState == PED_FALL || ped->m_nPedState == PED_GETUP;
}

static bool
WasEnteringCar(CPed *ped)
{
	return ped->m_nLastPedState == PED_ENTER_CAR || ped->m_nLastPedState == PED_CARJACK;
}

void
CPed::SetDie(AnimationId animId, float delta, float speed)
{
	CPlayerPed *player = FindPlayerPed();
	if (player == this) {
		if (!player->m_bCanBeDamaged)
			return;
	}

	m_threatEntity = nil;
	if (DyingOrDead())
		return;

	if (IsOnTheGround(this))
		delta *=  0.5f;

	SetStoredState();
	ClearAll();
	m_fHealth = 0.0f;
	LeaveCarWhenDying(this);

	SetPedState(PED_DIE);
	if (animId == ANIM_STD_NUM) {
		bIsPedDieAnimPlaying = false;
	} else {
		PlayDieAnim(this, animId, delta, speed);
	}

	Say(SOUND_PED_DEATH);
	if (WasEnteringCar(this))
		QuitEnteringCar();
	if (!bInVehicle)
		StopNonPartialAnims();

	m_bloodyFootprintCountOrDeathTime = CTimer::GetTimeInMilliseconds();
}

void
CPed::FinishDieAnimCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	if (ped->bIsPedDieAnimPlaying)
		ped->bIsPedDieAnimPlaying = false;
}

void
CPed::SetDead(void)
{
	bUsesCollision = false;

	m_fHealth = 0.0f;
	if (m_nPedState == PED_DRIVING)
		bIsVisible = false;

	SetPedState(PED_DEAD);
	m_pVehicleAnim = nil;
	m_pCollidingEntity = nil;

	CWeaponInfo *weapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	RemoveWeaponModel(weapon->m_nModelId);

	m_currentWeapon = WEAPONTYPE_UNARMED;
	CEventList::RegisterEvent(EVENT_INJURED_PED, EVENT_ENTITY_PED, this, nil, 250);
	if (this != FindPlayerPed()) {
		CreateDeadPedWeaponPickups();
		CreateDeadPedMoney();
	}

	m_bloodyFootprintCountOrDeathTime = CTimer::GetTimeInMilliseconds();
	m_deadBleeding = false;
	bDoBloodyFootprints = false;
	bVehExitWillBeInstant = false;
	CEventList::RegisterEvent(EVENT_DEAD_PED, EVENT_ENTITY_PED, this, nil, 1000);
}

void
CPed::Die(void)
{
	// UNUSED: This is a perfectly empty function.
}
