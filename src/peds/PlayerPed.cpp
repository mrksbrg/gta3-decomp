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

#define PAD_MOVE_TO_GAME_WORLD_MOVE 60.0f

#ifdef VC_PED_PORTS
bool CPlayerPed::bDontAllowWeaponChange;
#endif

const uint32 CPlayerPed::nSaveStructSize =
#ifdef COMPATIBLE_SAVES
	1520;
#else
	sizeof(CPlayerPed);
#endif

CPlayerPed::~CPlayerPed()
{
	delete m_pWanted;
}

CPlayerPed::CPlayerPed(void) : CPed(PEDTYPE_PLAYER1)
{
	m_fMoveSpeed = 0.0f;
	SetModelIndex(MI_PLAYER);
#ifdef FIX_BUGS
	m_fCurrentStamina = m_fMaxStamina = 150.0f;
#endif
	SetInitialState();

	m_pWanted = new CWanted();
	m_pWanted->Initialise();
	m_pArrestingCop = nil;
	m_currentWeapon = WEAPONTYPE_UNARMED;
	m_nSelectedWepSlot = WEAPONTYPE_UNARMED;
	m_nSpeedTimer = 0;
	m_bSpeedTimerFlag = false;
	SetWeaponLockOnTarget(nil);
	SetPedState(PED_IDLE);
#ifndef FIX_BUGS
	m_fCurrentStamina = m_fMaxStamina = 150.0f;
#endif
	m_fStaminaProgress = 0.0f;
	m_nEvadeAmount = 0;
	field_1367 = 0;
	m_nHitAnimDelayTimer = 0;
	m_fAttackButtonCounter = 0.0f;
	m_bHaveTargetSelected = false;
	m_bHasLockOnTarget = false;
	m_bCanBeDamaged = true;
	m_fWalkAngle = 0.0f;
	m_fFPSMoveHeading = 0.0f;
	m_nTargettableObjects[0] = m_nTargettableObjects[1] = m_nTargettableObjects[2] = m_nTargettableObjects[3] = -1;
	field_1413 = 0;
	for (int i = 0; i < 6; i++) {
		m_vecSafePos[i] = CVector(0.0f, 0.0f, 0.0f);
		m_pPedAtSafePos[i] = nil;
	}
}

void CPlayerPed::ClearWeaponTarget()
{
	if (m_nPedType == PEDTYPE_PLAYER1) {
		SetWeaponLockOnTarget(nil);
		TheCamera.ClearPlayerWeaponMode();
		CWeaponEffects::ClearCrossHair();
	}
 	ClearPointGunAt();
}

void
CPlayerPed::SetWantedLevel(int32 level)
{
	m_pWanted->SetWantedLevel(level);
}

void
CPlayerPed::SetWantedLevelNoDrop(int32 level)
{
	m_pWanted->SetWantedLevelNoDrop(level);
}

void
CPlayerPed::MakeObjectTargettable(int32 handle)
{
	for (int i = 0; i < ARRAY_SIZE(m_nTargettableObjects); i++) {
		if (
#ifdef FIX_BUGS
			m_nTargettableObjects[i] == -1 ||
#endif
			CPools::GetObjectPool()->GetAt(m_nTargettableObjects[i]) == nil) {
			m_nTargettableObjects[i] = handle;
			return;
		}
	}
}

// I don't know the actual purpose of parameter
void
CPlayerPed::AnnoyPlayerPed(bool annoyedByPassingEntity)
{
	if (m_pedStats->m_temper < 52) {
		m_pedStats->m_temper++;
	} else if (annoyedByPassingEntity && m_pedStats->m_temper < 55) {
		m_pedStats->m_temper++;
	} else if (annoyedByPassingEntity) {
		m_pedStats->m_temper = 46;
	}
}

static bool
HasAdrenaline(CPlayerPed *player)
{
	return player->m_bAdrenalineActive && player->m_nAdrenalineTime != 0;
}

void
CPlayerPed::ClearAdrenaline(void)
{
	if (HasAdrenaline(this)) {
		m_nAdrenalineTime = 0;
		CTimer::SetTimeScale(1.0f);
	}
}

CPlayerInfo *
CPlayerPed::GetPlayerInfoForThisPlayerPed()
{
	if (CWorld::Players[0].m_pPed == this)
		return &CWorld::Players[0];

	return nil;
}

void
CPlayerPed::SetupPlayerPed(int32 index)
{
	CPlayerPed *player = new CPlayerPed();
	CWorld::Players[index].m_pPed = player;
#ifdef FIX_BUGS
	player->RegisterReference((CEntity**)&CWorld::Players[index].m_pPed);
#endif

	player->SetOrientation(0.0f, 0.0f, 0.0f);

	CWorld::Add(player);
	player->m_wepAccuracy = 100;
}

void
CPlayerPed::DeactivatePlayerPed(int32 index)
{
	CWorld::Remove(CWorld::Players[index].m_pPed);
}

void
CPlayerPed::ReactivatePlayerPed(int32 index)
{
	CWorld::Add(CWorld::Players[index].m_pPed);
}

static void
FinishWeaponAnim(CAnimBlendAssociation *weaponAnim)
{
	if (weaponAnim) {
		weaponAnim->SetRun();
		weaponAnim->flags |= ASSOC_FADEOUTWHENDONE;
	}
}

void
CPlayerPed::MakeChangesForNewWeapon(int8 weapon)
{
	if (m_nPedState == PED_SNIPER_MODE) {
		RestorePreviousState();
		TheCamera.ClearPlayerWeaponMode();
	}
	SetCurrentWeapon(weapon);

	GetWeapon()->m_nAmmoInClip = Min(GetWeapon()->m_nAmmoTotal, CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nAmountofAmmunition);

	if (!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM))
		ClearWeaponTarget();

	CAnimBlendAssociation *weaponAnim = RpAnimBlendClumpGetAssociation(GetClump(), CWeaponInfo::GetWeaponInfo(WEAPONTYPE_SNIPERRIFLE)->m_AnimToPlay);
	FinishWeaponAnim(weaponAnim);
	TheCamera.ClearPlayerWeaponMode();
}

void
CPlayerPed::SetInitialState(void)
{
	m_bAdrenalineActive = false;
	m_nAdrenalineTime = 0;
	CTimer::SetTimeScale(1.0f);
	m_pSeekTarget = nil;
	m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
	m_fleeFromPosX = 0.0f;
	m_fleeFromPosY = 0.0f;
	m_fleeFrom = nil;
	m_fleeTimer = 0;
	m_objective = OBJECTIVE_NONE;
	m_prevObjective = OBJECTIVE_NONE;
	bUsesCollision = true;
	ClearAimFlag();
	ClearLookFlag();
	bIsPointingGunAt = false;
	bRenderPedInCar = true;
	if (m_pFire)
		m_pFire->Extinguish();
	RpAnimBlendClumpRemoveAllAssociations(GetClump());
	SetPedState(PED_IDLE);
	SetMoveState(PEDMOVE_STILL);
	m_nLastPedState = PED_NONE;
	m_animGroup = ASSOCGRP_PLAYER;
	m_fMoveSpeed = 0.0f;
	m_nSelectedWepSlot = WEAPONTYPE_UNARMED;
	m_nEvadeAmount = 0;
	m_pEvadingFrom = nil;
	bIsPedDieAnimPlaying = false;
	SetRealMoveAnim();
	m_bCanBeDamaged = true;
	m_pedStats->m_temper = 50;
	m_fWalkAngle = 0.0f;
}

void
CPlayerPed::DoStuffToGoOnFire(void)
{
	if (m_nPedState == PED_SNIPER_MODE)
		TheCamera.ClearPlayerWeaponMode();
}

bool
CPlayerPed::IsThisPedAttackingPlayer(CPed *suspect)
{
	if (suspect->m_pPointGunAt == this)
		return true;

	switch (suspect->m_objective) {
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
			if (suspect->m_pedInObjective == this)
				return true;

			break;
		default:
			break;
	}
	return false;
}

static void
SendPedAway(CPlayerPed *player, CPed *nearPed)
{
	if (nearPed->m_objective == OBJECTIVE_NONE) {
		nearPed->SetFindPathAndFlee(player, 5000, true);
	} else {
		if (nearPed->EnteringCar())
			nearPed->QuitEnteringCar();

		nearPed->ClearObjective();
	}
}

static bool
IsRandomAndAlive(CPed *ped)
{
	return ped->CharCreatedBy == RANDOM_CHAR && !ped->DyingOrDead();
}

static void
MakePedLeaveArea(CPlayerPed *player, CPed *nearPed)
{
	if (IsRandomAndAlive(nearPed)) {
		if (nearPed->GetIsOnScreen()) {
			SendPedAway(player, nearPed);
		} else {
			nearPed->FlagToDestroyWhenNextProcessed();
		}
	}
}

static void
DriveAwayFromPlayer(CVehicle *veh, const CVector &playerPos)
{
	if (DotProduct2D(playerPos - veh->GetPosition(), veh->GetForward()) > 0.0f)
		veh->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
	else
		veh->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;

	veh->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
}

static bool
IsNotOfPlayer(CVehicle *veh)
{
	return veh->GetStatus() != STATUS_PLAYER && veh->GetStatus() != STATUS_PLAYER_DISABLED;
}

static void
MakeVehicleLeaveArea(CVehicle *veh, const CVector &playerPos)
{
	if (veh->VehicleCreatedBy != MISSION_VEHICLE) {
		if (IsNotOfPlayer(veh)) {
			if ((veh->GetPosition() - playerPos).MagnitudeSqr() > 25.0f) {
				veh->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				veh->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 5000;
			} else {
				DriveAwayFromPlayer(veh, playerPos);
			}
			CCarCtrl::PossiblyRemoveVehicle(veh);
		}
	}
}

void
CPlayerPed::KeepAreaAroundPlayerClear(void)
{
	BuildPedLists();
	for (int i = 0; i < m_numNearPeds; ++i) {
		CPed *nearPed = m_nearPeds[i];
		MakePedLeaveArea(this, nearPed);
	}
	CVector playerPos = (InVehicle() ? m_pMyVehicle->GetPosition() : GetPosition());

	CVector pos = GetPosition();
	int16 lastVehicle;
	CEntity *vehicles[8];
	CWorld::FindObjectsInRange(pos, CHECK_NEARBY_THINGS_MAX_DIST, true, &lastVehicle, 6, vehicles, false, true, false, false, false);

	for (int i = 0; i < lastVehicle; i++) {
		CVehicle *veh = (CVehicle*)vehicles[i];
		MakeVehicleLeaveArea(veh, playerPos);
	}
}

static bool
HasNoSmallGun(CPlayerPed *player)
{
	return player->GetWeapon()->m_eWeaponType != WEAPONTYPE_COLT45 && player->GetWeapon()->m_eWeaponType != WEAPONTYPE_UZI;
}

static void
ChooseAnimGroupOfWeapon(CPlayerPed *player, AssocGroupId &groupToSet)
{
	if (player->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT) {
		groupToSet = ASSOCGRP_PLAYERBBBAT;
	} else if (HasNoSmallGun(player)) {
		if (!player->GetWeapon()->IsType2Handed()) {
			groupToSet = ASSOCGRP_PLAYER;
		} else {
			groupToSet = ASSOCGRP_PLAYER2ARMED;
		}
	} else {
		groupToSet = ASSOCGRP_PLAYER1ARMED;
	}
}

void
CPlayerPed::ProcessAnimGroups(void)
{
	AssocGroupId groupToSet;

#ifdef PC_PLAYER_CONTROLS
	if ((m_fWalkAngle <= -DEGTORAD(50.0f) || m_fWalkAngle >= DEGTORAD(50.0f))
		&& TheCamera.Cams[TheCamera.ActiveCam].Using3rdPersonMouseCam()
		&& CanStrafeOrMouseControl()) {

		if (m_fWalkAngle >= -DEGTORAD(130.0f) && m_fWalkAngle <= DEGTORAD(130.0f)) {
			if (m_fWalkAngle > 0.0f) {
				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER)
					groupToSet = ASSOCGRP_ROCKETLEFT;
				else
					groupToSet = ASSOCGRP_PLAYERLEFT;
			} else {
				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER)
					groupToSet = ASSOCGRP_ROCKETRIGHT;
				else
					groupToSet = ASSOCGRP_PLAYERRIGHT;
			}
		} else {
			if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER)
				groupToSet = ASSOCGRP_ROCKETBACK;
			else
				groupToSet = ASSOCGRP_PLAYERBACK;
		}
	} else
#endif
	{
		if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER) {
			groupToSet = ASSOCGRP_PLAYERROCKET;
		} else {
			ChooseAnimGroupOfWeapon(this, groupToSet);
		}
	}

	if (m_animGroup != groupToSet) {
		m_animGroup = groupToSet;
		ReApplyMoveAnims();
	}
}

static bool
IsBetween(float angle, float minAngle, float maxAngle)
{
	return angle > minAngle && angle < maxAngle;
}

static void
LookWhereCameraLooks(CPlayerPed *player)
{
	player->m_lookTimer = 0;
	float camAngle = CGeneral::LimitRadianAngle(TheCamera.Cams[TheCamera.ActiveCam].Front.Heading());
	float angleBetweenPlayerAndCam = Abs(camAngle - player->m_fRotationCur);
	if (player->m_nPedState != PED_ATTACK && IsBetween(angleBetweenPlayerAndCam, DEGTORAD(30.0f), DEGTORAD(330.0f))) {

		if (IsBetween(angleBetweenPlayerAndCam, DEGTORAD(150.0f), DEGTORAD(210.0f))) {
			float rightTurnAngle = CGeneral::LimitRadianAngle(player->m_fRotationCur - DEGTORAD(150.0f));
			float leftTurnAngle = CGeneral::LimitRadianAngle(DEGTORAD(150.0f) + player->m_fRotationCur);
			if (player->m_fLookDirection == 999999.0f)
				camAngle = rightTurnAngle;
			else if (Abs(rightTurnAngle - player->m_fLookDirection) < Abs(leftTurnAngle - player->m_fLookDirection))
				camAngle = rightTurnAngle;
			else
				camAngle = leftTurnAngle;
		}
		player->SetLookFlag(camAngle, true);
		player->SetLookTimer(CTimer::GetTimeStepInMilliseconds() * 5.0f);
	} else {
		player->ClearLookFlag();
	}
}

static void
SetSpeedOfMoveState(CPlayerPed *player)
{
	switch (player->m_nMoveState) {
		case PEDMOVE_WALK:
			player->m_fMoveSpeed = 1.0f;
			break;
		case PEDMOVE_RUN:
			player->m_fMoveSpeed = 1.8f;
			break;
		case PEDMOVE_SPRINT:
			player->m_fMoveSpeed = 2.5f;
			break;
		default:
			player->m_fMoveSpeed = 0.0f;
			break;
	}
}

static bool
IsStandingOnBoat(CPlayerPed *player)
{
	return player->m_pCurrentPhysSurface && player->m_pCurrentPhysSurface->IsVehicle() && ((CVehicle*)player->m_pCurrentPhysSurface)->IsBoat();
}

static bool
IsBoat(CVehicle *veh)
{
	return veh && veh->IsBoat();
}

static void
LookForBoatNearby(CPlayerPed *player)
{
	if (IsStandingOnBoat(player)) {
		player->bTryingToReachDryLand = true;
	} else if (!(((uint8)CTimer::GetFrameCounter() + player->m_randomSeed) & 0xF)) {
		CVehicle *nearVeh = (CVehicle*)CWorld::TestSphereAgainstWorld(player->GetPosition(), 7.0f, nil,
								false, true, false, false, false, false);
		if (IsBoat(nearVeh))
			player->bTryingToReachDryLand = true;
		else
			player->bTryingToReachDryLand = false;
	}
}

static void
CheckHowLongPlayerStandsStill(CPlayerPed *player)
{
	if (player->m_vecMoveSpeed.Magnitude2D() < 0.1f) {
		if (player->m_nSpeedTimer) {
			if (CTimer::GetTimeInMilliseconds() > player->m_nSpeedTimer)
				player->m_bSpeedTimerFlag = true;
		} else {
			player->m_nSpeedTimer = CTimer::GetTimeInMilliseconds() + 500;
		}
	} else {
		player->m_nSpeedTimer = 0;
		player->m_bSpeedTimerFlag = false;
	}
}

static bool
FiresOutsideScope(CPlayerPed *player, CPad *padUsed)
{
	return padUsed && padUsed->WeaponJustDown() && player->m_nPedState != PED_SNIPER_MODE;
}

static void
PlaySoundOfWeaponWithoutZoom(CPlayerPed *player, CPad *padUsed)
{
	if (FiresOutsideScope(player, padUsed)) {

		// ...Really?
		eWeaponType playerWeapon = FindPlayerPed()->GetWeapon()->m_eWeaponType;
		if (playerWeapon == WEAPONTYPE_SNIPERRIFLE) {
			DMAudio.PlayFrontEndSound(SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, 0);
		} else if (playerWeapon == WEAPONTYPE_ROCKETLAUNCHER) {
			DMAudio.PlayFrontEndSound(SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM, 0);
		}
	}
}

static void
ControlFirstPersonWeapon(CPlayerPed *player, CPad *padUsed)
{
	if (FindPlayerPed()->GetWeapon()->m_eWeaponType == WEAPONTYPE_M16) {
		if (padUsed)
			player->PlayerControlM16(padUsed);

	} else if (padUsed) {
		player->PlayerControlSniper(padUsed);
	}
}

static bool
GivesUpGettingIn(CPad *padUsed)
{
	return padUsed->GetTarget() || padUsed->GetLeftStickXJustDown() || padUsed->GetLeftStickYJustDown() ||
		padUsed->GetDPadUpJustDown() || padUsed->GetDPadDownJustDown() || padUsed->GetDPadLeftJustDown() ||
		padUsed->GetDPadRightJustDown();
}

static bool
IsDrivingAway(CPad *padUsed)
{
	return padUsed && (padUsed->GetAccelerate() != 0.0f || padUsed->GetSteeringLeftRight() != 0.0f || padUsed->GetBrake() != 0.0f);
}

static bool
IsDoorBusy(CPlayerPed *player, CAnimBlendAssociation *rollDoorAssoc)
{
	return player->m_pMyVehicle->m_nGettingOutFlags & CAR_DOOR_FLAG_LF || rollDoorAssoc;
}

static bool
WantsToEnterCar(CPlayerPed *player)
{
	return player->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER || player->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER;
}

static void
StopGettingInOnRequest(CPlayerPed *player, CPad *padUsed)
{
	if (padUsed && !padUsed->ArePlayerControlsDisabled()) {
		if (GivesUpGettingIn(padUsed)) {

			player->RestorePreviousState();
			if (WantsToEnterCar(player)) {
				player->RestorePreviousObjective();
			}
		}
	}
}

static bool
WasLookingBehind()
{
	return TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED
		&& TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking == LOOKING_BEHIND;
}

static bool
IsLookingWhileSprinting(CPlayerPed *player)
{
	return player->m_nMoveState == PEDMOVE_SPRINT && player->bIsLooking;
}

static void
LookBehindOrStopLooking(CPlayerPed *player, CPad *padUsed)
{
	if (padUsed) {
		if (WasLookingBehind()) {

			LookWhereCameraLooks(player);
		}
	}
	if (IsLookingWhileSprinting(player)) {
		player->ClearLookFlag();
		player->SetLookTimer(250);
	}
}

static bool
CannotGetCloser(CPlayerPed *player)
{
	return player->bVehEnterDoorIsBlocked || player->bKindaStayInSamePlace;
}

static void
SetSpeedToVehicle(CPlayerPed *player)
{
	if (CannotGetCloser(player)) {
		player->m_fMoveSpeed = 0.0f;
	} else {
		player->m_fMoveSpeed = Min(2.0f, 2.0f * (player->m_vecSeekPos - player->GetPosition()).Magnitude2D());
	}
}

static void
UpdateWeapon(CPlayerPed *player, CPad *padUsed)
{
	if (padUsed && player->IsPedShootable()) {
		player->ProcessWeaponSwitch(padUsed);
		player->GetWeapon()->Update(player->m_audioEntityId);
	}
}

static bool
IsNotRunning(CPlayerPed *player)
{
	return player->m_nMoveState != PEDMOVE_RUN && player->m_nMoveState != PEDMOVE_SPRINT;
}

static void
RestoreEnergy(CPlayerPed *player)
{
	if (IsNotRunning(player))
		player->RestoreSprintEnergy(1.0f);
	else if (player->m_nMoveState == PEDMOVE_RUN)
		player->RestoreSprintEnergy(0.3f);
}

static void
WalkToSeekPos(CPlayerPed *player)
{
	SetSpeedOfMoveState(player);
	player->SetRealMoveAnim();
	if (player->Seek()) {
		player->RestorePreviousState();
		player->SetMoveState(PEDMOVE_STILL);
	}
}

static void
UpdateEvading(CPlayerPed *player)
{
	if (player->m_nEvadeAmount != 0)
		--player->m_nEvadeAmount;

	if (player->m_nEvadeAmount == 0)
		player->m_pEvadingFrom = nil;
}

static void
StandStillOrLand(CPlayerPed *player, CPad *padUsed)
{
	if (player->m_objective == OBJECTIVE_NONE)
		player->m_nMoveState = PEDMOVE_STILL;
	if (player->bIsLanding)
		player->RunningLand(padUsed);
}

static void
WalkToVehicle(CPlayerPed *player, CPad *padUsed)
{
	SetSpeedToVehicle(player);
	StopGettingInOnRequest(player, padUsed);
	if (padUsed && padUsed->GetSprint())
		player->m_nMoveState = PEDMOVE_SPRINT;
	player->SetRealMoveAnim();
}

static void
UseWeaponIfInControl(CPlayerPed *player, CPad *padUsed)
{
	if (player->IsPedInControl() && padUsed)
		player->ProcessPlayerWeapon(padUsed);
}

static bool
WasPulledOutOfCar(CPlayerPed *player)
{
	return player->m_nLastPedState == PED_DRAG_FROM_CAR && player->m_pVehicleAnim;
}

static void
BeDraggedWhenArrested(CPlayerPed *player)
{
	if (WasPulledOutOfCar(player))
		player->BeingDraggedFromCar();
}

static void
MoveRollingDoor(CPlayerPed *player, CAnimBlendAssociation *rollDoorAssoc)
{
	if (rollDoorAssoc)
		player->m_pMyVehicle->ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, rollDoorAssoc->currentTime);
}

static bool
IsStayingInCar(CPlayerPed *player)
{
	return player->m_nPedState == PED_DRIVING && player->m_objective != OBJECTIVE_LEAVE_CAR;
}

static bool
IsDriverDoorOpen(CPlayerPed *player)
{
	return player->m_pMyVehicle->IsCar() && ((CAutomobile*)player->m_pMyVehicle)->Damage.GetDoorStatus(DOOR_FRONT_LEFT) == DOOR_STATUS_SWINGING;
}

void
CPlayerPed::ProcessControl(void)
{
	UpdateEvading(this);

	LookForBoatNearby(this);
	CPed::ProcessControl();
	if (bWasPostponed)
		return;

	CPad *padUsed = CPad::GetPad(0);
	m_pWanted->Update();
	CEntity::PruneReferences();

	RestoreEnergy(this);

	if (m_nPedState == PED_DEAD) {
		ClearWeaponTarget();
		return;
	}
	if (m_nPedState == PED_DIE) {
		ClearWeaponTarget();
		if (CTimer::GetTimeInMilliseconds() > m_bloodyFootprintCountOrDeathTime + 4000)
			SetDead();
		return;
	}
	if (IsStayingInCar(this)) {
		if (IsDriverDoorOpen(this)) {
			CAnimBlendAssociation *rollDoorAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS);

			if (IsDoorBusy(this, rollDoorAssoc) || (rollDoorAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS))) {
				MoveRollingDoor(this, rollDoorAssoc);

			} else {
				// These comparisons are wrong, they return uint16
				if (IsDrivingAway(padUsed)) {
					MoveRollingDoor(this, rollDoorAssoc);

				} else {
					m_pMyVehicle->m_nGettingOutFlags |= CAR_DOOR_FLAG_LF;
					if (m_pMyVehicle->bLowVehicle)
						rollDoorAssoc = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS);
					else
						rollDoorAssoc = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS);

					rollDoorAssoc->SetFinishCallback(PedAnimDoorCloseRollingCB, this);
				}
			}
		}
		return;
	}
	StandStillOrLand(this, padUsed);
	PlaySoundOfWeaponWithoutZoom(this, padUsed);

	switch (m_nPedState) {
		case PED_NONE:
		case PED_IDLE:
		case PED_FLEE_POS:
		case PED_FLEE_ENTITY:
		case PED_ATTACK:
		case PED_FIGHT:
		case PED_AIM_GUN:
			if (!RpAnimBlendClumpGetFirstAssociation(GetClump(), ASSOC_BLOCK)) {
				if (TheCamera.Cams[0].Using3rdPersonMouseCam()
#ifdef FREE_CAM
					&& !CCamera::bFreeCam
#endif
					) {
					if (padUsed)
						PlayerControl1stPersonRunAround(padUsed);

				} else if (m_nPedState == PED_FIGHT) {
					if (padUsed)
						PlayerControlFighter(padUsed);

				} else if (padUsed) {
					PlayerControlZelda(padUsed);
				}
			}
			UseWeaponIfInControl(this, padUsed);
			break;
		case PED_SEEK_ENTITY:
			m_vecSeekPos = m_pSeekTarget->GetPosition();

			// fall through
		case PED_SEEK_POS:
			WalkToSeekPos(this);
			break;
		case PED_SNIPER_MODE:
			ControlFirstPersonWeapon(this, padUsed);
			break;
		case PED_SEEK_CAR:
		case PED_SEEK_IN_BOAT:
			WalkToVehicle(this, padUsed);
			break;
		case PED_JUMP:
			if (padUsed)
				PlayerControlZelda(padUsed);
			if (bIsLanding)
				break;

			// This has been added later it seems
			return;
		case PED_FALL:
		case PED_GETUP:
		case PED_ENTER_TRAIN:
		case PED_EXIT_TRAIN:
		case PED_CARJACK:
		case PED_DRAG_FROM_CAR:
		case PED_ENTER_CAR:
		case PED_STEAL_CAR:
		case PED_EXIT_CAR:
			ClearWeaponTarget();
			break;
		case PED_ARRESTED:
			BeDraggedWhenArrested(this);
			break;
		default:
			break;
	}
	UpdateWeapon(this, padUsed);
	ProcessAnimGroups();
	LookBehindOrStopLooking(this, padUsed);

	CheckHowLongPlayerStandsStill(this);

#ifdef VC_PED_PORTS
	if (bDontAllowWeaponChange && FindPlayerPed() == this) {
		if (!CPad::GetPad(0)->GetTarget())
			bDontAllowWeaponChange = false;
	}
#endif

#ifdef PED_SKIN
	if (!bIsVisible && IsClumpSkinned(GetClump()))
		UpdateRpHAnim();
#endif
}

#ifdef COMPATIBLE_SAVES
#define CopyFromBuf(buf, data) memcpy(&data, buf, sizeof(data)); SkipSaveBuf(buf, sizeof(data));
#define CopyToBuf(buf, data) memcpy(buf, &data, sizeof(data)); SkipSaveBuf(buf, sizeof(data));
void
CPlayerPed::Save(uint8*& buf)
{
	CPed::Save(buf);
	ZeroSaveBuf(buf, 16);
	CopyToBuf(buf, m_fMaxStamina);
	ZeroSaveBuf(buf, 28);
	CopyToBuf(buf, m_nTargettableObjects[0]);
	CopyToBuf(buf, m_nTargettableObjects[1]);
	CopyToBuf(buf, m_nTargettableObjects[2]);
	CopyToBuf(buf, m_nTargettableObjects[3]);
	ZeroSaveBuf(buf, 116);
}

void
CPlayerPed::Load(uint8*& buf)
{
	CPed::Load(buf);
	SkipSaveBuf(buf, 16);
	CopyFromBuf(buf, m_fMaxStamina);
	SkipSaveBuf(buf, 28);
	CopyFromBuf(buf, m_nTargettableObjects[0]);
	CopyFromBuf(buf, m_nTargettableObjects[1]);
	CopyFromBuf(buf, m_nTargettableObjects[2]);
	CopyFromBuf(buf, m_nTargettableObjects[3]);
	SkipSaveBuf(buf, 116);
}
#undef CopyFromBuf
#undef CopyToBuf
#endif
