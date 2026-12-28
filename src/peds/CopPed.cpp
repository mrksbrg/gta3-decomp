#include "common.h"

#include "World.h"
#include "PlayerPed.h"
#include "CopPed.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "ModelIndices.h"
#include "Vehicle.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "ZoneCull.h"
#include "PathFind.h"
#include "RoadBlocks.h"
#include "CarCtrl.h"
#include "Renderer.h"
#include "Camera.h"

CCopPed::CCopPed(eCopType copType) : CPed(PEDTYPE_COP)
{
	m_nCopType = copType;
	switch (copType) {
	case COP_STREET:
		SetModelIndex(MI_COP);
		GiveWeapon(WEAPONTYPE_COLT45, 1000);
		m_currentWeapon = WEAPONTYPE_UNARMED;
		m_fArmour = 0.0f;
		m_wepSkills = 208; /* TODO: what is this? seems unused */
		m_wepAccuracy = 60;
		break;
	case COP_FBI:
		SetModelIndex(MI_FBI);
		GiveWeapon(WEAPONTYPE_COLT45, 1000);
		GiveWeapon(WEAPONTYPE_AK47, 1000);
		SetCurrentWeapon(WEAPONTYPE_AK47);
		m_fArmour = 100.0f;
		m_wepSkills = 176; /* TODO: what is this? seems unused */
		m_wepAccuracy = 76;
		break;
	case COP_SWAT:
		SetModelIndex(MI_SWAT);
		GiveWeapon(WEAPONTYPE_COLT45, 1000);
		GiveWeapon(WEAPONTYPE_UZI, 1000);
		SetCurrentWeapon(WEAPONTYPE_UZI);
		m_fArmour = 50.0f;
		m_wepSkills = 32; /* TODO: what is this? seems unused */
		m_wepAccuracy = 68;
		break;
	case COP_ARMY:
		SetModelIndex(MI_ARMY);
		GiveWeapon(WEAPONTYPE_COLT45, 1000);
		GiveWeapon(WEAPONTYPE_M16, 1000);
		GiveWeapon(WEAPONTYPE_GRENADE, 10);
		SetCurrentWeapon(WEAPONTYPE_M16);
		m_fArmour = 100.0f;
		m_wepSkills = 32; /* TODO: what is this? seems unused */
		m_wepAccuracy = 84;
		break;
	default:
		break;
	}
	m_bIsInPursuit = false;
	field_1350 = 1;
	m_bIsDisabledCop = false;
	m_fAbseilPos = 0.0f;
	m_attackTimer = 0;
	m_bBeatingSuspect = false;
	m_bStopAndShootDisabledZone = false;
	m_bZoneDisabled = false;
	field_1364 = -1;
	SetWeaponLockOnTarget(nil);

	// VC also initializes in here, but as nil
#ifdef FIX_BUGS
	m_nRoadblockNode = -1;
#endif
}

CCopPed::~CCopPed()
{
	ClearPursuit();
}

static bool
CanBeArrested(CPed *player)
{
	return player->m_nPedState != PED_DIE && player->m_nPedState != PED_DEAD && player->m_nPedState != PED_ARRESTED;
}

static void
SayArrest(CCopPed *cop)
{
	switch (cop->m_nCopType) {
		case COP_FBI:
			cop->Say(SOUND_PED_ARREST_FBI);
			break;
		case COP_SWAT:
			cop->Say(SOUND_PED_ARREST_SWAT);
			break;
		default:
			cop->Say(SOUND_PED_ARREST_COP);
			break;
	}
}

// Parameter should always be CPlayerPed, but it seems they considered making civilians arrestable at some point
void
CCopPed::SetArrestPlayer(CPed *player)
{
	if (!IsPedInControl() || !player)
		return;

	SayArrest(this);
	if (player->EnteringCar()) {
		if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer)
			return;

		// why?
		player->bGonnaKillTheCarJacker = true;

		// Genius
		FindPlayerPed()->m_bCanBeDamaged = false;
		((CPlayerPed*)player)->m_pArrestingCop = this;
		this->RegisterReference((CEntity**) &((CPlayerPed*)player)->m_pArrestingCop);

	} else if (CanBeArrested(player)) {
		player->m_nLastPedState = player->m_nPedState;
		player->SetPedState(PED_ARRESTED);

		FindPlayerPed()->m_bCanBeDamaged = false;
		((CPlayerPed*)player)->m_pArrestingCop = this;
		this->RegisterReference((CEntity**) &((CPlayerPed*)player)->m_pArrestingCop);
	}

	SetPedState(PED_ARREST_PLAYER);
	SetObjective(OBJECTIVE_NONE);
	m_prevObjective = OBJECTIVE_NONE;
	bIsPointingGunAt = false;
	m_pSeekTarget = player;
	m_pSeekTarget->RegisterReference((CEntity**) &m_pSeekTarget);
	SetCurrentWeapon(WEAPONTYPE_COLT45);
	if (player->InVehicle()) {
		player->m_pMyVehicle->m_nNumGettingIn = 0;
		player->m_pMyVehicle->m_nGettingInFlags = 0;
		player->m_pMyVehicle->bIsHandbrakeOn = true;
		player->m_pMyVehicle->SetStatus(STATUS_PLAYER_DISABLED);
	}
	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED)
		SetCurrentWeapon(WEAPONTYPE_COLT45);
}

static bool
HasSuspectGivenUp(CPed *suspect)
{
	return suspect && (suspect->m_nPedState == PED_ARRESTED || suspect->DyingOrDead() || suspect->EnteringCar());
}

static bool
IsInSameVehicle(CPed *suspect, CPed *cop)
{
	return suspect->bInVehicle && cop->m_pMyVehicle && suspect->m_pMyVehicle == cop->m_pMyVehicle;
}

static void
AimAtSuspect(CCopPed *cop, CPed *suspect)
{
	CAnimBlendAssociation *arrestAssoc = RpAnimBlendClumpGetAssociation(cop->GetClump(), ANIM_STD_ARREST);
	if (!arrestAssoc || arrestAssoc->blendDelta < 0.0f)
		CAnimManager::BlendAnimation(cop->GetClump(), ASSOCGRP_STD, ANIM_STD_ARREST, 4.0f);

	CVector suspMidPos;
	suspect->m_pedIK.GetComponentPosition(suspMidPos, PED_MID);
	cop->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(suspMidPos.x, suspMidPos.y,
		cop->GetPosition().x, cop->GetPosition().y);

	cop->m_fRotationCur = cop->m_fRotationDest;
	cop->SetOrientation(0.0f, 0.0f, cop->m_fRotationCur);
}

void
CCopPed::ArrestPlayer(void)
{
	m_pVehicleAnim = nil;
	CPed *suspect = (CPed*)m_pSeekTarget;
	if (suspect) {
		if (suspect->CanSetPedState())
			suspect->SetPedState(PED_ARRESTED);

		if (IsInSameVehicle(suspect, this)) {

			// BUG? I will never understand why they used LINE_UP_TO_CAR_2...
			LineUpPedWithCar(LINE_UP_TO_CAR_2);
		}

		if (HasSuspectGivenUp(suspect)) {

			AimAtSuspect(this, suspect);
		} else {
			ClearPursuit();
		}
	} else {
		ClearPursuit();
	}
}

static void
CheckForCarAlarm(CCopPed *cop, CVehicle *playerVeh)
{
	if (playerVeh->IsAlarmOn()) {
		if ((playerVeh->GetPosition() - cop->GetPosition()).MagnitudeSqr() < sq(20.0f))
			FindPlayerPed()->SetWantedLevelNoDrop(1);
	}
}

static bool
IsGettingIntoCar(CCopPed *cop)
{
	return (cop->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || cop->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER);
}

static bool
HasTakenPoliceCar(CCopPed *cop, CPlayerPed *player)
{
	return player->m_pMyVehicle
		#ifdef FIX_BUGS
		&& cop->m_pMyVehicle == player->m_pMyVehicle
		#endif
		&& player->m_pMyVehicle->bIsLawEnforcer;
}

static void
CheckForStolenPoliceCar(CCopPed *cop)
{
	CPlayerPed *player = FindPlayerPed();
	if (IsGettingIntoCar(cop)
		&& player->m_pWanted->GetWantedLevel() == 0) {

		if (HasTakenPoliceCar(cop, player))
			player->SetWantedLevelNoDrop(1);
	}
}

void
CCopPed::ScanForCrimes(void)
{
	CVehicle *playerVeh = FindPlayerVehicle();

	// Look for car alarms
	if (playerVeh && playerVeh->IsCar()) {
		CheckForCarAlarm(this, playerVeh);
	}

	// Look for stolen cop cars
	if (!m_bIsInPursuit) {
		CheckForStolenPoliceCar(this);
	}
}

