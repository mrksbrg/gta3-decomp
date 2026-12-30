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

static bool
IsHoldingLongGun(CPed *ped)
{
	return ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_M16
		|| ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_AK47
		|| ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE
		|| ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER
		|| ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_SHOTGUN;
}

static bool
IsSeekingPos(CPed *ped, const CVector &pos)
{
	return ped->m_nPedState == PED_SEEK_POS && ped->m_vecSeekPos.x == pos.x && ped->m_vecSeekPos.y == pos.y;
}

void
CPed::SetSeek(CVector pos, float distanceToCountDone)
{
	if (!IsPedInControl()
		|| IsSeekingPos(this, pos))
		return;

	if (IsHoldingLongGun(this)) {
		ClearPointGunAt();
	}

	if (m_nPedState != PED_SEEK_POS)
		SetStoredState();

	SetPedState(PED_SEEK_POS);
	m_distanceToCountSeekDone = distanceToCountDone;
	m_vecSeekPos = pos;
}

void
CPed::SetSeek(CEntity *seeking, float distanceToCountDone)
{
	if (!IsPedInControl())
		return;

	if (m_nPedState == PED_SEEK_ENTITY && m_pSeekTarget == seeking)
		return;

	if (!seeking)
		return;

	if (m_nPedState != PED_SEEK_ENTITY)
		SetStoredState();

	SetPedState(PED_SEEK_ENTITY);
	m_distanceToCountSeekDone = distanceToCountDone;
	m_pSeekTarget = seeking;
	m_pSeekTarget->RegisterReference((CEntity **) &m_pSeekTarget);
	SetMoveState(PEDMOVE_STILL);
}

void
CPed::ClearSeek(void)
{
	SetIdle();
	bRunningToPhone = false;
}

static bool
CanChangeMoveState(CPed *ped, eMoveState nextMove)
{
	return ((ped->m_nPedState == PED_FLEE_POS || ped->m_nPedState == PED_FLEE_ENTITY) && ped->m_nMoveState < nextMove)
			|| (ped->m_nPedState != PED_FLEE_POS && ped->m_nPedState != PED_FLEE_ENTITY && ped->m_objective != OBJECTIVE_GOTO_CHAR_ON_FOOT && ped->m_nWaitState == WAITSTATE_FALSE);
}

static bool
IsSeekingOnFoot(CPed *ped)
{
	return ped->m_nPedState != PED_EXIT_TRAIN && ped->m_nPedState != PED_ENTER_TRAIN && ped->m_nPedState != PED_SEEK_IN_BOAT &&
			ped->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER && ped->m_objective != OBJECTIVE_SOLICIT_VEHICLE && !ped->bDuckAndCover;
}

static bool
IsSeekingInAHurry(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || ped->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS || ped->m_objective == OBJECTIVE_RUN_TO_AREA || ped->bIsRunning;
}

static bool
ShouldStandStill(CPed *ped)
{
	return (ped->m_objective != OBJECTIVE_FOLLOW_CHAR_IN_FORMATION || ped->m_pedInObjective->m_nMoveState == PEDMOVE_STILL) && ped->m_nMoveState != PEDMOVE_STILL;
}

static bool
IsGoingToArea(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT || ped->m_objective == OBJECTIVE_RUN_TO_AREA || ped->m_objective == OBJECTIVE_GOTO_AREA_ANY_MEANS;
}

static float
GetDistanceForObstacle(CEntity *obstacle)
{
	if (!obstacle->IsVehicle() || ((CVehicle*)obstacle)->m_vehType == VEHICLE_TYPE_CAR) {
		return 2.5f;
	} else {
		CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(obstacle->GetModelIndex());
		float yLength = vehModel->GetColModel()->boundingBox.max.y
						- vehModel->GetColModel()->boundingBox.min.y;
		return yLength * 0.55f;
	}
}

static void
TakePaceOfPartner(CPed *ped, eMoveState &nextMove)
{
	if (ped->m_pedInObjective->m_nMoveState != PEDMOVE_STILL)
		nextMove = ped->m_pedInObjective->m_nMoveState;
}

static eMoveState
GetPaceToSeekAlone(CPed *ped)
{
	eMoveState nextMove;
	if (IsSeekingInAHurry(ped))
		nextMove = PEDMOVE_RUN;
	else
		nextMove = PEDMOVE_WALK;
	return nextMove;
}

static eMoveState
GetPaceToSeek(CPed *ped, float seekPosDist)
{
	eMoveState nextMove = PEDMOVE_NONE;
	if (seekPosDist < 2.0f || ped->m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT) {

		if (ped->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION) {

			TakePaceOfPartner(ped, nextMove);
		} else
			nextMove = PEDMOVE_WALK;

	} else if (ped->m_objective != OBJECTIVE_FOLLOW_CHAR_IN_FORMATION) {

		nextMove = GetPaceToSeekAlone(ped);

	} else if (seekPosDist <= 2.0f) {

		TakePaceOfPartner(ped, nextMove);

	} else {
		nextMove = PEDMOVE_RUN;
	}
	return nextMove;
}

static void
SlowDownToTurn(CPed *ped, float neededTurn, float seekPosDist, eMoveState &nextMove)
{
	if (!(neededTurn > HALFPI))
		return;

	if (seekPosDist >= 1.0f) {
		if (seekPosDist < 2.0f) {
			if (ped->bIsRunning)
				nextMove = PEDMOVE_RUN;
			else
				nextMove = PEDMOVE_WALK;
		}
	} else {
		nextMove = PEDMOVE_STILL;
	}
}

static float
GetTurnToDest(CPed *ped)
{
	float neededTurn = Abs(ped->m_fRotationDest - ped->m_fRotationCur);

	if (neededTurn > PI)
		neededTurn = TWOPI - neededTurn;

	return neededTurn;
}

static void
SeekPosAroundObstacle(CPed *ped, float seekPosDist, eMoveState &nextMove)
{
	ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(
		ped->m_actionX, ped->m_actionY,
		ped->GetPosition().x, ped->GetPosition().y);

	float neededTurn = GetTurnToDest(ped);

	SlowDownToTurn(ped, neededTurn, seekPosDist, nextMove);

	CVector2D moveDist(ped->GetPosition().x - ped->m_actionX, ped->GetPosition().y - ped->m_actionY);
	if (moveDist.Magnitude() < 0.5f) {
		ped->m_nPedStateTimer = 0;
		ped->m_actionX = 0;
		ped->m_actionY = 0;
	}
}

static void
HeadForSeekPos(CPed *ped, float seekPosDist, eMoveState &nextMove)
{
	ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(
		ped->m_vecSeekPos.x, ped->m_vecSeekPos.y,
		ped->GetPosition().x, ped->GetPosition().y);

	float neededTurn = GetTurnToDest(ped);

	if (neededTurn > HALFPI) {
		if (seekPosDist >= 1.0 && neededTurn <= DEGTORAD(135.0f)) {
			if (seekPosDist < 2.0f)
				nextMove = PEDMOVE_WALK;
		} else {
			nextMove = PEDMOVE_STILL;
		}
	}
}

static void
FinishSeek(CPed *ped)
{
	if (ShouldStandStill(ped)) {
		ped->m_nPedStateTimer = 0;
		ped->m_actionX = 0;
		ped->m_actionY = 0;
	}

	if (IsGoingToArea(ped)) {
		if (ped->m_pNextPathNode)
			ped->m_pNextPathNode = nil;
		else
			ped->bScriptObjectiveCompleted = true;

		ped->bUsePedNodeSeek = true;
	}
}

static bool
IsTimeToLookForWay(CPed *ped)
{
	return (!ped->m_pedInObjective || !ped->m_pedInObjective->bInVehicle)
		&& !((CTimer::GetFrameCounter() + (ped->m_randomSeed % 256) + 17) & 7);
}

static void
LookForWay(CPed *ped, float &distanceToCountItDone)
{
	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		return;
	if (!IsSeekingOnFoot(ped))
		return;
	if (!IsTimeToLookForWay(ped))
		return;

	CEntity *obstacle = CWorld::TestSphereAgainstWorld(ped->m_vecSeekPos, 0.4f, nil,
						{ false, true, false, false, false, false });

	if (obstacle) {
		distanceToCountItDone = GetDistanceForObstacle(obstacle);
	}
}

static bool
IsSeekingPedInCar(CPed *ped)
{
	return ped->m_nPedState == PED_SEEK_ENTITY && ped->m_pSeekTarget->IsPed() && ((CPed*)ped->m_pSeekTarget)->bInVehicle;
}

static void
TurnToSeekPos(CPed *ped, float seekPosDist, eMoveState &nextMove)
{
	if (CTimer::GetTimeInMilliseconds() <= ped->m_nPedStateTimer) {

		if (ped->m_actionX != 0.0f && ped->m_actionY != 0.0f) {

			SeekPosAroundObstacle(ped, seekPosDist, nextMove);
		}
	} else {
		HeadForSeekPos(ped, seekPosDist, nextMove);
	}
}

static void
KeepSeeking(CPed *ped, float seekPosDist, eMoveState &nextMove)
{
	if (ped->bIsRunning)
		nextMove = PEDMOVE_RUN;

	TurnToSeekPos(ped, seekPosDist, nextMove);

	if (CanChangeMoveState(ped, nextMove)) {

		ped->SetMoveState(nextMove);
	}
	
	ped->SetMoveAnim();
}

bool
CPed::Seek(void)
{
	float distanceToCountItDone = m_distanceToCountSeekDone;
	eMoveState nextMove = PEDMOVE_NONE;

	LookForWay(this, distanceToCountItDone);

	if (!m_pSeekTarget && m_nPedState == PED_SEEK_ENTITY)
		ClearSeek();

	float seekPosDist = (m_vecSeekPos - GetPosition()).Magnitude2D();
	nextMove = GetPaceToSeek(this, seekPosDist);

	if (IsSeekingPedInCar(this))
		distanceToCountItDone += 2.0f;

	if (seekPosDist >= distanceToCountItDone) {
		KeepSeeking(this, seekPosDist, nextMove);
		return false;
	}

	FinishSeek(this);

	if (SeekFollowingPath(nil))
		m_nCurPathNode++;

	return true;
}
