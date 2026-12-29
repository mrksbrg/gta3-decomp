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

uint16 CPed::nThreatReactionRangeMultiplier = 1;
uint16 CPed::nEnterCarRangeMultiplier = 1;

bool CPed::bNastyLimbsCheat;
bool CPed::bPedCheat2;
bool CPed::bPedCheat3;
CVector2D CPed::ms_vec2DFleePosition;

void *CPed::operator new(size_t sz) throw() { return CPools::GetPedPool()->New();  }
void *CPed::operator new(size_t sz, int handle) throw() { return CPools::GetPedPool()->New(handle); }
void CPed::operator delete(void *p, size_t sz) throw() { CPools::GetPedPool()->Delete((CPed*)p); }
void CPed::operator delete(void *p, int handle) throw() { CPools::GetPedPool()->Delete((CPed*)p); }

#ifdef DEBUGMENU
bool CPed::bPopHeadsOnHeadshot = false;
#endif

static void
InitWeapons(CPed *ped)
{
	for(int i = 0; i < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; i++) {
		CWeapon &weapon = ped->GetWeapon(i);
		weapon.m_eWeaponType = WEAPONTYPE_UNARMED;
		weapon.m_eWeaponState = WEAPONSTATE_READY;
		weapon.m_nAmmoInClip = 0;
		weapon.m_nAmmoTotal = 0;
		weapon.m_nTimer = 0;
	}
}
static void
InitMoreFlags(CPed *ped)
{
	ped->bWanderPathAfterExitingCar = false;
	ped->bIsLeader = false;
	ped->bDontDragMeOutCar = false;
	ped->m_ped_flagF8 = false;
	ped->bWillBeQuickJacked = false;
	ped->bCancelEnteringCar = false;
	ped->bObstacleShowedUpDuringKillObjective = false;
	ped->bDuckAndCover = false;

	ped->bStillOnValidPoly = false;
	ped->bAllowMedicsToReviveMe = true;
	ped->bResetWalkAnims = false;
	ped->bStartWanderPathOnFoot = false;
	ped->bOnBoat = false;
	ped->bBusJacked = false;
	ped->bGonnaKillTheCarJacker = false;
	ped->bFadeOut = false;

	ped->bKnockedUpIntoAir = false;
	ped->bHitSteepSlope = false;
	ped->bCullExtraFarAway = false;
	ped->bClearObjective = false;
	ped->bTryingToReachDryLand = false;
	ped->bCollidedWithMyVehicle = false;
	ped->bRichFromMugging = false;
	ped->bChrisCriminal = false;

	ped->bShakeFist = false;
	ped->bNoCriticalHits = false;
	ped->bVehExitWillBeInstant = false;
	ped->bHasAlreadyBeenRecorded = false;
	ped->bFallenDown = false;
#ifdef KANGAROO_CHEAT
	ped->m_ped_flagI80 = false;
#endif
#ifdef VC_PED_PORTS
	ped->bSomeVCflag1 = false;
#endif
}

static void
InitFlags(CPed *ped)
{
	ped->bIsStanding = false;
	ped->bWasStanding = false;
	ped->bIsAttacking = false;
	ped->bIsPointingGunAt = false;
	ped->bIsLooking = false;
	ped->bKeepTryingToLook = false;
	ped->bIsRestoringLook = false;
	ped->bIsAimingGun = false;

	ped->bIsRestoringGun = false;
	ped->bCanPointGunAtTarget = false;
	ped->bIsTalking = false;
	ped->bIsInTheAir = false;
	ped->bIsLanding = false;
	ped->bIsRunning = false;
	ped->bHitSomethingLastFrame = false;
	ped->bVehEnterDoorIsBlocked = false;

	ped->bCanPedEnterSeekedCar = false;
	ped->bRespondsToThreats = true;
	ped->bRenderPedInCar = true;
	ped->bChangedSeat = false;
	ped->bUpdateAnimHeading = false;
	ped->bBodyPartJustCameOff = false;
	ped->bIsShooting = false;
	ped->bFindNewNodeAfterStateRestore = false;

	ped->bGonnaInvestigateEvent = false;
	ped->bPedIsBleeding = false;
	ped->bStopAndShoot = false;
	ped->bIsPedDieAnimPlaying = false;
	ped->bUsePedNodeSeek = false;
	ped->bObjectiveCompleted = false;
	ped->bScriptObjectiveCompleted = false;

	ped->bKindaStayInSamePlace = false;
	ped->bBeingChasedByPolice = false;
	ped->bNotAllowedToDuck = false;
	ped->bCrouchWhenShooting = false;
	ped->bIsDucking = false;
	ped->bGetUpAnimStarted = false;
	ped->bDoBloodyFootprints = false;
	ped->bFleeAfterExitingCar = false;

	InitMoreFlags(ped);
}

static void
InitTimers(CPed *ped)
{
	ped->m_collidingThingTimer = 0;
	ped->m_nPedStateTimer = 0;
	ped->m_actionX = 0.0f;
	ped->m_actionY = 0.0f;
	ped->m_phoneTalkTimer = 0;
	ped->m_stateUnused = 0;
	ped->m_leaveCarTimer = 0;
	ped->m_getUpTimer = 0;
	ped->m_attackTimer = 0;
	ped->m_timerUnused = 0;
	ped->m_lookTimer = 0;
	ped->m_chatTimer = 0;
	ped->m_shootTimer = 0;
	ped->m_carJackTimer = 0;
	ped->m_duckAndCoverTimer = 0;
}

static void
InitMovementAndSeek(CPed *ped)
{
	ped->m_moved = CVector2D(0.0f, 0.0f);
	ped->m_fRotationCur = 0.0f;
	ped->m_headingRate = 15.0f;
	ped->m_fRotationDest = 0.0f;
	ped->m_vehDoor = CAR_DOOR_LF;
	ped->m_walkAroundType = 0;
	ped->m_pCurrentPhysSurface = nil;
	ped->m_vecOffsetFromPhysSurface = CVector(0.0f, 0.0f, 0.0f);
	ped->m_pSeekTarget = nil;
	ped->m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
	ped->m_wepSkills = 0;
	ped->m_distanceToCountSeekDone = 1.0f;
	ped->bRunningToPhone = false;
	ped->m_phoneId = -1;
	ped->m_lastAccident = 0;
	ped->m_fleeFrom = nil;
	ped->m_fleeFromPosX = 0;
	ped->m_fleeFromPosY = 0;
	ped->m_fleeTimer = 0;
	ped->m_vecSeekPosEx = CVector(0.0f, 0.0f, 0.0f);
	ped->m_distanceToCountSeekDoneEx = 0.0f;
}

static void
InitStatesAndRoute(CPed *ped)
{
	ped->m_nWaitState = WAITSTATE_FALSE;
	ped->m_nWaitTimer = 0;
	ped->m_pCollidingEntity = nil;
	ped->m_nPedState = PED_IDLE;
	ped->m_nLastPedState = PED_NONE;
	ped->m_nMoveState = PEDMOVE_STILL;
#ifdef FIX_BUGS
	ped->m_nPrevMoveState = PEDMOVE_NONE;
#endif
	ped->m_nStoredMoveState = PEDMOVE_NONE;
	ped->m_pFire = nil;
	ped->m_pPointGunAt = nil;
	ped->m_pLookTarget = nil;
	ped->m_fLookDirection = 0.0f;
	ped->m_pCurSurface = nil;
	ped->m_wanderRangeBounds = nil;
	ped->m_nPathNodes = 0;
	ped->m_nCurPathNode = 0;
	ped->m_nPathDir = 0;
	ped->m_pLastPathNode = nil;
	ped->m_pNextPathNode = nil;
	ped->m_routeLastPoint = -1;
	ped->m_routeStartPoint = 0;
	ped->m_routePointsPassed = 0;
	ped->m_routeType = 0;
	ped->m_bodyPartBleeding = -1;
}

static void
InitSounds(CPed *ped)
{
	ped->m_lastSoundStart = 0;
	ped->m_soundStart = 0;
	ped->m_lastQueuedSound = SOUND_NO_SOUND;
	ped->m_queuedSound = SOUND_NO_SOUND;
}


CPed::CPed(uint32 pedType) : m_pedIK(this)
{
	m_type = ENTITY_TYPE_PED;
	bPedPhysics = true;
	bUseCollisionRecords = true;

	m_vecAnimMoveDelta.x = 0.0f;
	m_vecAnimMoveDelta.y = 0.0f;
	m_fHealth = 100.0f;
	m_fArmour = 0.0f;
	m_nPedType = pedType;
	InitSounds(this);
	m_objective = OBJECTIVE_NONE;
	m_prevObjective = OBJECTIVE_NONE;
#ifdef FIX_BUGS
	m_objectiveTimer = 0;
#endif
	CharCreatedBy = RANDOM_CHAR;
	m_leader = nil;
	m_pedInObjective = nil;
	m_carInObjective = nil;
	bInVehicle = false;
	m_pMyVehicle = nil;
	m_pVehicleAnim = nil;
	m_vecOffsetSeek.x = 0.0f;
	m_vecOffsetSeek.y = 0.0f;
	m_vecOffsetSeek.z = 0.0f;
	m_pedFormation = FORMATION_UNDEFINED;
	InitTimers(this);
	InitMovementAndSeek(this);
	InitStatesAndRoute(this);

	m_fMass = 70.0f;
	m_fTurnMass = 100.0f;
	m_fAirResistance = 0.4f / m_fMass;
	m_fElasticity = 0.05f;

	InitFlags(this);

	if (CGeneral::GetRandomNumber() & 3)
		bHasACamera = false;
	else
		bHasACamera = true;

	m_audioEntityId = DMAudio.CreateEntity(AUDIOTYPE_PHYSICAL, this);
	DMAudio.SetEntityStatus(m_audioEntityId, TRUE);
	m_fearFlags = CPedType::GetThreats(m_nPedType);
	m_threatEntity = nil;
	m_eventOrThreat = CVector2D(0.0f, 0.0f);
	m_pEventEntity = nil;
	m_fAngleToEvent = 0.0f;
	m_numNearPeds = 0;

	for (int i = 0; i < ARRAY_SIZE(m_nearPeds); i++) {
		m_nearPeds[i] = nil;
		if (i < ARRAY_SIZE(m_pPathNodesStates)) {
			m_pPathNodesStates[i] = nil;
		}
	}
	m_maxWeaponTypeAllowed = WEAPONTYPE_UNARMED;
	m_currentWeapon = WEAPONTYPE_UNARMED;
	m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;

	InitWeapons(this);

	m_curFightMove = FIGHTMOVE_NULL;
	GiveWeapon(WEAPONTYPE_UNARMED, 0);
	m_wepAccuracy = 60;
	m_lastWepDam = -1;
	m_collPoly.valid = false;
	m_fCollisionSpeed = 0.0f;
	m_wepModelID = -1;
#ifdef PED_SKIN
	m_pWeaponModel = nil;
#endif
	CPopulation::UpdatePedCount((ePedType)m_nPedType, false);
}

static void
LeaveVehicleWhenDeleted(CPed *ped)
{
	uint8 door_flag = GetCarDoorFlag(ped->m_vehDoor);
	if (ped->m_pMyVehicle->pDriver == ped)
		ped->m_pMyVehicle->pDriver = nil;
	else {
		// FIX: Passenger counter now decreasing after removing ourself from vehicle.
		ped->m_pMyVehicle->RemovePassenger(ped);
	}
	if (ped->m_nPedState == PED_EXIT_CAR || ped->m_nPedState == PED_DRAG_FROM_CAR)
		ped->m_pMyVehicle->m_nGettingOutFlags &= ~door_flag;
	ped->bInVehicle = false;
	ped->m_pMyVehicle = nil;
}

#ifdef FIX_BUGS
static void
RemoveFromNearPeds(CPed *nearPed, CPed *ped)
{
	for(int j = 0; j < nearPed->m_numNearPeds;) {
		assert(j == ARRAY_SIZE(ped->m_nearPeds) - 1 || nearPed->m_nearPeds[j] || !nearPed->m_nearPeds[j+1]); // ensure nil comes after nil

		if (nearPed->m_nearPeds[j] == ped) {
			for (int k = j; k < ARRAY_SIZE(ped->m_nearPeds) - 1; k++) {
				nearPed->m_nearPeds[k] = nearPed->m_nearPeds[k + 1];
				nearPed->m_nearPeds[k + 1] = nil;
			}
			nearPed->m_nearPeds[ARRAY_SIZE(ped->m_nearPeds) - 1] = nil;
			nearPed->m_numNearPeds--;
		} else
			j++;
	}
}
#endif

CPed::~CPed(void)
{
	CWorld::Remove(this);
	CRadar::ClearBlipForEntity(BLIP_CHAR, CPools::GetPedPool()->GetIndex(this));
	if (InVehicle()){
		LeaveVehicleWhenDeleted(this);
	} else if (EnteringCar()) {
		QuitEnteringCar();
	}
	if (m_pFire)
		m_pFire->Extinguish();
	CPopulation::UpdatePedCount((ePedType)m_nPedType, true);
	DMAudio.DestroyEntity(m_audioEntityId);

	// Because of the nature of ped lists in GTA, it can sometimes be outdated.
	// Remove ourself from nearPeds list of the Peds in our nearPeds list.
#ifdef FIX_BUGS
	for(int i = 0; i < m_numNearPeds; i++) {
		CPed *nearPed = m_nearPeds[i];
		assert(nearPed != nil);
		if (!nearPed->IsPointerValid())
			continue;

		RemoveFromNearPeds(nearPed, this);
	}
#endif
}

void
CPed::Initialise(void)
{
	debug("Initialising CPed...\n");
	CPedType::Initialise();
	LoadFightData();
	SetAnimOffsetForEnterOrExitVehicle();
	debug("CPed ready\n");
}

void
CPed::SetModelIndex(uint32 mi)
{
	CEntity::SetModelIndex(mi);
	RpAnimBlendClumpInit(GetClump());
	RpAnimBlendClumpFillFrameArray(GetClump(), m_pFrames);
	CPedModelInfo *modelInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	SetPedStats(modelInfo->m_pedStatType);
	m_headingRate = m_pedStats->m_headingChangeRate;
	m_animGroup = (AssocGroupId) modelInfo->m_animGroup;
	CAnimManager::AddAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE);

	(*RPANIMBLENDCLUMPDATA(m_rwObject))->velocity2d = &m_vecAnimMoveDelta;

#ifdef PED_SKIN
	if(modelInfo->GetHitColModel() == nil)
		modelInfo->CreateHitColModelSkinned(GetClump());
#endif
}

void
CPed::SetPedStats(ePedStats pedStat)
{
	m_pedStats = CPedStats::ms_apPedStats[pedStat];
}

void
CPed::SetMoveState(eMoveState state)
{
	m_nMoveState = state;
}

void
CPed::SetStoredState(void)
{
	if (m_nLastPedState != PED_NONE || !CanPedReturnToState())
		return;

	if (m_nPedState == PED_WANDER_PATH) {
		bFindNewNodeAfterStateRestore = true;
		if (m_nMoveState == PEDMOVE_NONE || m_nMoveState == PEDMOVE_STILL)
			m_nMoveState = PEDMOVE_WALK;
	}
#ifdef VC_PED_PORTS
	if (m_nPedState != PED_IDLE)
#endif
	{
		m_nLastPedState = m_nPedState;
		if (m_nMoveState >= m_nPrevMoveState)
			m_nPrevMoveState = m_nMoveState;
	}
}

static bool
CanStartWandering(CPed *ped)
{
	return !ped->IsPlayer() && ped->CharCreatedBy != MISSION_CHAR && ped->m_objective == OBJECTIVE_NONE;
}

static bool
IsNearNextPathNode(CPed *ped)
{
	if (ped->bFindNewNodeAfterStateRestore) {
		if (ped->m_pNextPathNode) {
			CVector diff = ped->m_pNextPathNode->GetPosition() - ped->GetPosition();
			if (diff.MagnitudeSqr() < sq(7.0f)) {
				return true;
			}
		}
	}
	return false;
}

static void
ReturnToLastState(CPed *ped)
{
	switch (ped->m_nLastPedState) {
		case PED_IDLE:
			ped->SetIdle();
			break;
		case PED_WANDER_PATH:
			ped->SetPedState(PED_WANDER_PATH);
			ped->bIsRunning = false;
			if (IsNearNextPathNode(ped)) {
				ped->SetMoveState(PEDMOVE_WALK);
				break;
			}
			ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
			break;
		default:
			ped->SetPedState(ped->m_nLastPedState);
			ped->SetMoveState((eMoveState) ped->m_nPrevMoveState);
			break;
	}
}

static bool
IsAboutToGetUp(CPed *ped)
{
	return ped->m_nPedState == PED_GETUP && !ped->bGetUpAnimStarted;
}

void
CPed::RestorePreviousState(void)
{
	if(!CanSetPedState() || m_nPedState == PED_FALL)
		return;

	if (IsAboutToGetUp(this))
		return;

	if (InVehicle()) {
		SetPedState(PED_DRIVING);
		m_nLastPedState = PED_NONE;
	} else {
		if (m_nLastPedState == PED_NONE) {
			if (CanStartWandering(this) && SetWanderPath(CGeneral::GetRandomNumber() & 7) != 0)
				return;
			SetIdle();
			return;
		}

		ReturnToLastState(this);
		m_nLastPedState = PED_NONE;
	}
}

void
CPed::ClearAll(void)
{
	if (!IsPedInControl() && m_nPedState != PED_DEAD)
		return;

	SetPedState(PED_NONE);
	SetMoveState(PEDMOVE_NONE);
	m_pSeekTarget = nil;
	m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
	m_fleeFromPosX = 0.0f;
	m_fleeFromPosY = 0.0f;
	m_fleeFrom = nil;
	m_fleeTimer = 0;
	bUsesCollision = true;
#ifdef VC_PED_PORTS
	ClearPointGunAt();
#else
	ClearAimFlag();
	ClearLookFlag();
#endif
	bIsPointingGunAt = false;
	bRenderPedInCar = true;
	bKnockedUpIntoAir = false;
	m_pCollidingEntity = nil;
}

bool
CPed::IsPedInControl(void)
{
	return m_nPedState <= PED_STATES_NO_AI
		&& !bIsInTheAir && !bIsLanding
		&& m_fHealth > 0.0f;
}

bool
CPed::IsPedShootable(void)
{
	return m_nPedState <= PED_STATES_NO_ST;
}

bool
CPed::CanPedReturnToState(void)
{
	return m_nPedState <= PED_STATES_NO_AI && m_nPedState != PED_AIM_GUN && m_nPedState != PED_ATTACK &&
		m_nPedState != PED_FIGHT && m_nPedState != PED_STEP_AWAY && m_nPedState != PED_SNIPER_MODE && m_nPedState != PED_LOOK_ENTITY;
}

bool
CPed::CanSetPedState(void)
{
	return !DyingOrDead() && m_nPedState != PED_ARRESTED && !EnteringCar() && m_nPedState != PED_STEAL_CAR;
}

static bool
IsIdleOrFleeing(CPed *ped)
{
	return ped->m_nPedState == PED_NONE || ped->m_nPedState == PED_IDLE || ped->m_nPedState == PED_FLEE_POS || ped->m_nPedState == PED_FLEE_ENTITY;
}

bool
CPed::CanStrafeOrMouseControl(void)
{
#ifdef FREE_CAM
	if (CCamera::bFreeCam)
		return false;
#endif
	return IsIdleOrFleeing(this) ||
		m_nPedState == PED_ATTACK || m_nPedState == PED_FIGHT || m_nPedState == PED_AIM_GUN || m_nPedState == PED_JUMP;
}

bool
CPed::CanBeDeleted(void)
{
	if (bInVehicle)
		return false;

	switch (CharCreatedBy) {
		case RANDOM_CHAR:
			return true;
		case MISSION_CHAR:
			return false;
		default:
			return true;
	}
}

static bool
CanBecomeIdle(CPed *ped)
{
	return ped->m_nPedState != PED_IDLE && ped->m_nPedState != PED_MUG && ped->m_nPedState != PED_FLEE_ENTITY;
}

void
CPed::SetIdle(void)
{
	if (CanBecomeIdle(this)) {
#ifdef VC_PED_PORTS
		if (m_nPedState == PED_AIM_GUN)
			ClearPointGunAt();

		m_nLastPedState = PED_NONE;
#endif
		SetPedState(PED_IDLE);
		SetMoveState(PEDMOVE_STILL);
	}
	if (m_nWaitState == WAITSTATE_FALSE) {
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(2000, 4000);
	}
}

static bool
HasBigGun(CPed *ped)
{
	eWeaponType curWeapon = ped->GetWeapon()->m_eWeaponType;
	return ped->GetWeapon()->IsType2Handed() && curWeapon != WEAPONTYPE_SHOTGUN || curWeapon == WEAPONTYPE_BASEBALLBAT;
}

static bool
IsHoldingGun(eWeaponType weapon)
{
	return weapon != WEAPONTYPE_UNARMED && weapon != WEAPONTYPE_MOLOTOV && weapon != WEAPONTYPE_GRENADE;
}

static bool
IsVehicleBeingLeftAtDoor(CVehicle *veh, uint32 door)
{
	return veh && veh->m_nGettingOutFlags && door;
}

static bool
IsArmedIdleWanted(CPed *ped, CAnimBlendAssociation *armedIdleAssoc, eWeaponType curWeapon)
{
	return !armedIdleAssoc ||
		CTimer::GetTimeInMilliseconds() <= ped->m_nWaitTimer && IsHoldingGun(curWeapon);
}

static void
StopArmedIdle(CPed *ped, CAnimBlendAssociation *armedIdleAssoc)
{
	if (armedIdleAssoc) {
		armedIdleAssoc->blendDelta = -8.0f;
		armedIdleAssoc->flags |= ASSOC_DELETEFADEDOUT;
		ped->m_nWaitTimer = 0;
	}
	if (!ped->IsPlayer())
		ped->SetMoveState(PEDMOVE_STILL);
}

static bool
IsNotReadyForArmedIdle(CPed *ped, CAnimBlendAssociation *unarmedIdleAssoc)
{
	return !HasBigGun(ped)
		|| !unarmedIdleAssoc || unarmedIdleAssoc->blendAmount <= 0.95f || ped->m_nWaitState != WAITSTATE_FALSE || CTimer::GetTimeInMilliseconds() <= ped->m_nWaitTimer;
}

static bool
IsLeavingCarAtDoor(CPed *ped, CVehicle *veh)
{
	return IsVehicleBeingLeftAtDoor(veh, ped->m_vehDoor) && (veh->m_nGettingOutFlags & GetCarDoorFlag(ped->m_vehDoor))
		&& ped->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT;
}

static bool
ChangeArmedIdle(CPed *ped, CAnimBlendAssociation *armedIdleAssoc, CAnimBlendAssociation *unarmedIdleAssoc)
{
	int waitTime;

	if (ped->m_nMoveState == PEDMOVE_STILL) {

		eWeaponType curWeapon = ped->GetWeapon()->m_eWeaponType;
		if (IsArmedIdleWanted(ped, armedIdleAssoc, curWeapon)) {

			if (IsNotReadyForArmedIdle(ped, unarmedIdleAssoc)) {

				ped->m_moved = CVector2D(0.0f, 0.0f);
				return true;
			}
			CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_BIGGUN, 3.0f);
			waitTime = CGeneral::GetRandomNumberInRange(4000, 7500);
		} else {
			armedIdleAssoc->blendDelta = -2.0f;
			armedIdleAssoc->flags |= ASSOC_DELETEFADEDOUT;
			waitTime = CGeneral::GetRandomNumberInRange(3000, 8500);
		}
		ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + waitTime;
	} else {
		StopArmedIdle(ped, armedIdleAssoc);
	}
	return false;
}

void
CPed::Idle(void)
{
	CVehicle *veh = m_pMyVehicle;
	if (IsLeavingCarAtDoor(this, veh)) {

		CVector doorPos = GetPositionToOpenCarDoor(veh, m_vehDoor);
		CVector doorDist = GetPosition() - doorPos;

		if (doorDist.MagnitudeSqr() < sq(0.5f)) {
			SetMoveState(PEDMOVE_WALK);
			return;
		}
	}

	CAnimBlendAssociation *armedIdleAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_IDLE_BIGGUN);
	CAnimBlendAssociation *unarmedIdleAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_IDLE);
	if (ChangeArmedIdle(this, armedIdleAssoc, unarmedIdleAssoc))
		return;
	m_moved = CVector2D(0.0f, 0.0f);
}

void
CPed::ClearPause(void)
{
	RestorePreviousState();
}

void
CPed::Pause(void)
{
	m_moved = CVector2D(0.0f, 0.0f);
	if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer)
		ClearPause();
}

void
CPed::Mug(void)
{
	if (m_pSeekTarget && m_pSeekTarget->IsPed()) {

		if (CTimer::GetTimeInMilliseconds() <= m_attackTimer - 2000) {
			if ((m_pSeekTarget->GetPosition() - GetPosition()).Magnitude() > 3.0f)
				m_wepSkills = 50;

			Say(SOUND_PED_MUGGING);
			((CPed*)m_pSeekTarget)->Say(SOUND_PED_ROBBED);
		} else {
			SetWanderPath(CGeneral::GetRandomNumber() & 7);
			SetFlee(m_pSeekTarget, 20000);
		}

	} else {
		SetIdle();
	}
}

void
CPed::SetLookTimer(int time)
{
	if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
		m_lookTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

void
CPed::SetAttackTimer(uint32 time)
{
	if (CTimer::GetTimeInMilliseconds() > m_attackTimer)
		m_attackTimer = Max(m_shootTimer, CTimer::GetTimeInMilliseconds()) + time;
}

void
CPed::SetShootTimer(uint32 time)
{
	if (CTimer::GetTimeInMilliseconds() > m_shootTimer) {
		m_shootTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

void
CPed::ClearLook(void)
{
	RestorePreviousState();
	ClearLookFlag();
}

void
CPed::Look(void)
{
	// UNUSED: This is a perfectly empty function.
}

bool
CPed::TurnBody(void)
{
	bool turnDone = true;

	if (m_pLookTarget)
		m_fLookDirection = CGeneral::GetRadianAngleBetweenPoints(
					m_pLookTarget->GetPosition().x,
					m_pLookTarget->GetPosition().y,
					GetPosition().x,
					GetPosition().y);

	float limitedLookDir = CGeneral::LimitRadianAngle(m_fLookDirection);
	float currentRot = m_fRotationCur;

	if (currentRot - PI > limitedLookDir)
		limitedLookDir += 2 * PI;
	else if (PI + currentRot < limitedLookDir)
		limitedLookDir -= 2 * PI;

	float neededTurn = currentRot - limitedLookDir;
	m_fRotationDest = limitedLookDir;

	if (Abs(neededTurn) > 0.05f) {
		turnDone = false;
		currentRot -= neededTurn * 0.2f;
	}

	m_fRotationCur = currentRot;
	m_fLookDirection = limitedLookDir;
	return turnDone;
}

void
CPed::Teleport(CVector pos)
{
	CWorld::Remove(this);
	SetPosition(pos);
	bIsStanding = false;
	m_nPedStateTimer = 0;
	m_actionX = 0.0f;
	m_actionY = 0.0f;
	m_pDamageEntity = nil;
	CWorld::Add(this);
}

bool
CPed::IsPlayer(void) const
{
	return m_nPedType == PEDTYPE_PLAYER1 || m_nPedType == PEDTYPE_PLAYER2 ||
		m_nPedType == PEDTYPE_PLAYER3 || m_nPedType == PEDTYPE_PLAYER4;
}

bool
CPed::IsGangMember(void) const
{
	return m_nPedType >= PEDTYPE_GANG1 && m_nPedType <= PEDTYPE_GANG9;
}

void
CPed::FlagToDestroyWhenNextProcessed(void)
{
	bRemoveFromWorld = true;
	if (!InVehicle())
		return;
	if (m_pMyVehicle->pDriver == this){
		m_pMyVehicle->pDriver = nil;
		if (IsPlayer() && m_pMyVehicle->GetStatus() != STATUS_WRECKED)
			m_pMyVehicle->SetStatus(STATUS_ABANDONED);
	}else{
		m_pMyVehicle->RemovePassenger(this);
	}
	bInVehicle = false;
	m_pMyVehicle = nil;

	if (CharCreatedBy == MISSION_CHAR)
		SetPedState(PED_DEAD);
	else
		SetPedState(PED_NONE);
	m_pVehicleAnim = nil;
}

static bool
IsUnableToSolicit(CPed *ped)
{
	return ped->m_nPedState == PED_SOLICIT || !ped->IsPedInControl() || !ped->m_carInObjective;
}

static bool
HasTimeToSolicit(CPed *ped)
{
	return ped->CharCreatedBy != MISSION_CHAR && ped->m_carInObjective->m_nNumGettingIn == 0
		&& CTimer::GetTimeInMilliseconds() < ped->m_objectiveTimer;
}

static void
TurnToSolicit(CPed *ped, uint32 time)
{
	if (ped->m_vehDoor == CAR_DOOR_LF) {
		ped->m_fRotationDest = ped->m_carInObjective->GetForward().Heading() - HALFPI;
	} else {
		ped->m_fRotationDest = ped->m_carInObjective->GetForward().Heading() + HALFPI;
	}

	if (Abs(ped->m_fRotationDest - ped->m_fRotationCur) < HALFPI) {
		ped->m_chatTimer = CTimer::GetTimeInMilliseconds() + time;

		if(!ped->m_carInObjective->bIsVan && !ped->m_carInObjective->bIsBus)
			ped->m_pVehicleAnim = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_HOOKERTALK, 4.0f);

		ped->SetPedState(PED_SOLICIT);
	}
}

void
CPed::SetSolicit(uint32 time)
{
	if (IsUnableToSolicit(this))
		return;

	if (HasTimeToSolicit(this)) {
		TurnToSolicit(this, time);
	}
}

static void
TurnToDoor(CPed *ped, const CVector &doorPos)
{
	// Game uses GetAngleBetweenPoints and converts it to radian
	ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(
		doorPos.x, doorPos.y,
		ped->GetPosition().x, ped->GetPosition().y);

	if (ped->m_fRotationDest < 0.0f) {
		ped->m_fRotationDest = ped->m_fRotationDest + TWOPI;
	} else if (ped->m_fRotationDest > TWOPI) {
		ped->m_fRotationDest = ped->m_fRotationDest - TWOPI;
	}
}

void
CPed::Solicit(void)
{
	if (m_chatTimer >= CTimer::GetTimeInMilliseconds() && m_carInObjective) {
		CVector doorPos = GetPositionToOpenCarDoor(m_carInObjective, m_vehDoor, 0.0f);
		SetMoveState(PEDMOVE_STILL);

		TurnToDoor(this, doorPos);

		if ((GetPosition() - doorPos).MagnitudeSqr() <= 1.0f)
			return;
		CAnimBlendAssociation *talkAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_HOOKERTALK);
		if (talkAssoc) {
			talkAssoc->blendDelta = -1000.0f;
			talkAssoc->flags |= ASSOC_DELETEFADEDOUT;
		}
		RestorePreviousState();
		RestorePreviousObjective();
		SetObjectiveTimer(10000);
	} else if (!m_carInObjective) {
		RestorePreviousState();
		RestorePreviousObjective();
		SetObjectiveTimer(10000);
	} else if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney <= 100) {
		m_carInObjective = nil;
	} else {
		m_pVehicleAnim = nil;
		SetLeader(m_carInObjective->pDriver);
	}
}

void
CPed::SetBuyIceCream(void)
{
	if (m_nPedState == PED_BUY_ICECREAM || !IsPedInControl())
		return;

	if (!m_carInObjective)
		return;

#ifdef FIX_ICECREAM

	// Simulating BuyIceCream
	CPed* driver = m_carInObjective->pDriver;
	if (driver) {
		SetPedState(PED_BUY_ICECREAM);
		bFindNewNodeAfterStateRestore = true;
		SetObjectiveTimer(8000);
		SetChat(driver, 8000);
		driver->SetChat(this, 8000);
		return;
	}
#endif

	// Side of the Ice Cream van
	m_fRotationDest = m_carInObjective->GetForward().Heading() - HALFPI;

	if (Abs(m_fRotationDest - m_fRotationCur) < HALFPI) {
		m_chatTimer = CTimer::GetTimeInMilliseconds() + 3000;
		SetPedState(PED_BUY_ICECREAM);
	}
}

void
CPed::SetLeader(CEntity *leader)
{
	m_leader = (CPed*)leader;

	if(m_leader)
		m_leader->RegisterReference((CEntity **)&m_leader);
}

#ifdef COMPATIBLE_SAVES
#define CopyFromBuf(buf, data) memcpy(&data, buf, sizeof(data)); SkipSaveBuf(buf, sizeof(data));
#define CopyToBuf(buf, data) memcpy(buf, &data, sizeof(data)); SkipSaveBuf(buf, sizeof(data));
void
CPed::Save(uint8*& buf)
{
	ZeroSaveBuf(buf, 52);
	CopyToBuf(buf, GetPosition().x);
	CopyToBuf(buf, GetPosition().y);
	CopyToBuf(buf, GetPosition().z);
	ZeroSaveBuf(buf, 288);
	CopyToBuf(buf, CharCreatedBy);
	ZeroSaveBuf(buf, 351);
	CopyToBuf(buf, m_fHealth);
	CopyToBuf(buf, m_fArmour);
	ZeroSaveBuf(buf, 148);
	for (int i = 0; i < 13; i++) // has to be hardcoded
		m_weapons[i].Save(buf);
	ZeroSaveBuf(buf, 5);
	CopyToBuf(buf, m_maxWeaponTypeAllowed);
	ZeroSaveBuf(buf, 162);
}

void
CPed::Load(uint8*& buf)
{
	SkipSaveBuf(buf, 52);
	CopyFromBuf(buf, GetMatrix().GetPosition().x);
	CopyFromBuf(buf, GetMatrix().GetPosition().y);
	CopyFromBuf(buf, GetMatrix().GetPosition().z);
	SkipSaveBuf(buf, 288);
	CopyFromBuf(buf, CharCreatedBy);
	SkipSaveBuf(buf, 351);
	CopyFromBuf(buf, m_fHealth);
	CopyFromBuf(buf, m_fArmour);
	SkipSaveBuf(buf, 148);
	for (int i = 0; i < 13; i++) // has to be hardcoded
		m_weapons[i].Load(buf);
	SkipSaveBuf(buf, 5);
	CopyFromBuf(buf, m_maxWeaponTypeAllowed);
	SkipSaveBuf(buf, 162);
}
#undef CopyFromBuf
#undef CopyToBuf
#endif
