#include "common.h"
#include "OneOf.h"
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
#include "PedInAir.h"

static bool
IsRunningAgainstWall(CPed *ped)
{
	return (ped->m_nStoredMoveState == PEDMOVE_RUN || ped->m_nStoredMoveState == PEDMOVE_SPRINT) && ped->m_vecDamageNormal.z < 0.3f;
}

static bool
IsFullyBlended(CAnimBlendAssociation *assoc)
{
	return assoc && assoc->blendAmount > 0.9f && assoc->IsRunning();
}

static void
HitWallWhileRunning(CPed *ped)
{
	if (IsRunningAgainstWall(ped)) {
		CAnimBlendAssociation *runAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RUN);
		if (!runAssoc)
			runAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RUNFAST);

		if (IsFullyBlended(runAssoc)) {
			ped->SetWaitState(WAITSTATE_HITWALL, nil);
		}
	}
}

static bool
IsPlayerBehindObstacle(CPed *ped, float neededTurn)
{
	return ped->m_pedInObjective->IsPlayer()
		&& (neededTurn < DEGTORAD(20.0f) || ped->m_panicCounter > 10);
}

static void
MeetObstacleOnWayToTarget(CPed *ped, CEntity *obstacle, float neededTurn)
{
	if (IsPlayerBehindObstacle(ped, neededTurn)) {
		if (ped->CanPedJumpThis(obstacle)) {
			ped->SetJump();
		} else if (ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT) {
			ped->SetWaitState(WAITSTATE_LOOK_ABOUT, nil);
		} else {
			ped->SetWaitState(WAITSTATE_PLAYANIM_TAXI, nil);
			ped->m_headingRate = 0.0f;
			ped->SetLookFlag(ped->m_pedInObjective, true);
			ped->SetLookTimer(3000);
			ped->Say(SOUND_PED_TAXI_CALL);
		}
	} else {
		ped->m_pLookTarget = ped->m_pedInObjective;
		ped->m_pLookTarget->RegisterReference((CEntity **) &ped->m_pLookTarget);
		ped->TurnBody();
	}
}

static void
FleeFromObstacle(CPed *ped, CEntity *obstacle)
{
	CVector2D fleePos = obstacle->GetPosition();
	uint32 oldFleeTimer = ped->m_fleeTimer;
	ped->SetFlee(fleePos, 5000);
	if (oldFleeTimer != ped->m_fleeTimer)
		ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 500;
}

static void
FleeAlongOtherPath(CPed *ped, CEntity *obstacle)
{
	ped->m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 2500;
	ped->m_collidingEntityWhileFleeing = obstacle;
	ped->m_collidingEntityWhileFleeing->RegisterReference((CEntity **) &ped->m_collidingEntityWhileFleeing);

	uint8 currentDir = Floor((PI + ped->m_fRotationCur) / DEGTORAD(45.0f));
	uint8 nextDir;
	ThePaths.FindNextNodeWandering(PATH_PED, ped->GetPosition(), { &ped->m_pLastPathNode, &ped->m_pNextPathNode }, { currentDir, &nextDir });
}

static void
StopShootingAtWall(CPed *ped, float &angleToFace)
{
	if (ped->m_pedInObjective) {
		float angleToLookCriminal = CGeneral::GetRadianAngleBetweenPoints(
			ped->m_pedInObjective->GetPosition().x,
			ped->m_pedInObjective->GetPosition().y,
			ped->GetPosition().x,
			ped->GetPosition().y);

		angleToLookCriminal = CGeneral::LimitRadianAngle(angleToLookCriminal);
		angleToFace = CGeneral::LimitRadianAngle(angleToFace);

		if (angleToLookCriminal < angleToFace)
			angleToLookCriminal += TWOPI;

		float neededTurnToCriminal = angleToLookCriminal - angleToFace;

		if (neededTurnToCriminal > DEGTORAD(150.0f) && neededTurnToCriminal < DEGTORAD(210.0f)) {
			((CCopPed*)ped)->m_bStopAndShootDisabledZone = true;
		}
	}
}

static float
TurnAwayFromDamage(CPed *ped)
{
	float angleToFace;
	float angleToFaceAwayDamage = CGeneral::GetRadianAngleBetweenPoints(
		ped->m_vecDamageNormal.x,
		ped->m_vecDamageNormal.y,
		0.0f,
		0.0f);

	if (angleToFaceAwayDamage < ped->m_fRotationCur)
		angleToFaceAwayDamage += TWOPI;

	float neededTurn = angleToFaceAwayDamage - ped->m_fRotationCur;

	if (neededTurn <= PI) {
		angleToFace = 0.5f * neededTurn + ped->m_fRotationCur;
		ped->m_fRotationCur += DEGTORAD(ped->m_pedStats->m_headingChangeRate) * 2.0f;
	} else {
		angleToFace = ped->m_fRotationCur - (TWOPI - neededTurn) * 0.5f;
		ped->m_fRotationCur -= DEGTORAD(ped->m_pedStats->m_headingChangeRate) * 2.0f;
	}

	ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 200;
	if (ped->m_nPedType == PEDTYPE_COP) {
		StopShootingAtWall(ped, angleToFace);
	}

	return angleToFace;
}

static float
GetAngleToPathNode(CPed *ped, CVector posToHead, int closestNodeId)
{
	float angleToFace;
	if (ped->m_nPedState == PED_WANDER_PATH) {
		ped->m_pNextPathNode = &ThePaths.m_pathNodes[closestNodeId];
		angleToFace = CGeneral::GetRadianAngleBetweenPoints(
			ped->m_pNextPathNode->GetX(), ped->m_pNextPathNode->GetY(),
			ped->GetPosition().x, ped->GetPosition().y);
	} else {
		if (ThePaths.m_pathNodes[closestNodeId].GetX() == 0.0f
			|| ThePaths.m_pathNodes[closestNodeId].GetY() == 0.0f) {
			posToHead = (3.0f * ped->m_vecDamageNormal) + ped->GetPosition();
			posToHead.x += (CGeneral::GetRandomNumber() % 512) / 250.0f - 1.0f;
			posToHead.y += (CGeneral::GetRandomNumber() % 512) / 250.0f - 1.0f;
		} else {
			posToHead.x = ThePaths.m_pathNodes[closestNodeId].GetX();
			posToHead.y = ThePaths.m_pathNodes[closestNodeId].GetY();
		}
		angleToFace = CGeneral::GetRadianAngleBetweenPoints(
			posToHead.x, posToHead.y,
			ped->GetPosition().x, ped->GetPosition().y);

		if (ped->m_nPedState != PED_FOLLOW_PATH)
			ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 500;
	}

	return angleToFace;
}

static void
TurnAlongWall(CPed *ped, float angleToFace, float oldDestRot)
{
	ped->m_fRotationDest = CGeneral::LimitRadianAngle(angleToFace);

	if (ped->m_fRotationCur - PI > ped->m_fRotationDest) {
		ped->m_fRotationDest += TWOPI;
	} else if (PI + ped->m_fRotationCur < ped->m_fRotationDest) {
		ped->m_fRotationDest -= TWOPI;
	}

	if (oldDestRot == ped->m_fRotationDest && CTimer::GetTimeInMilliseconds() > ped->m_nPedStateTimer) {
		ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 200;
		ped->m_fRotationDest += HALFPI;
	}
}

static bool
FindWayAlongObstacle(CPed *ped, float oldDestRot)
{
	CVector posToHead = ped->m_vecDamageNormal * 4.0f;
	posToHead.z = 0.0f;
	posToHead += ped->GetPosition();
	int closestNodeId = ThePaths.FindNodeClosestToCoors(posToHead, { PATH_PED, 999999.9f }, false, false);
	float angleToFace;

	if (ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || ped->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
		angleToFace = TurnAwayFromDamage(ped);
	} else if (ped->m_nPedState != PED_SEEK_POS && ped->m_nPedState != PED_SEEK_CAR) {
		angleToFace = GetAngleToPathNode(ped, posToHead, closestNodeId);
	} else {
		angleToFace = CGeneral::GetRadianAngleBetweenPoints(
			ThePaths.m_pathNodes[closestNodeId].GetX(),
			ThePaths.m_pathNodes[closestNodeId].GetY(),
			ped->GetPosition().x,
			ped->GetPosition().y);

		CVector2D distToNode = ThePaths.m_pathNodes[closestNodeId].GetPosition() - ped->GetPosition();
		CVector2D distToSeekPos = ped->m_vecSeekPos - ped->GetPosition();

		if (DotProduct2D(distToNode, distToSeekPos) < 0.0f) {
			ped->m_fRotationCur = ped->m_fRotationDest;
			return true;
		}
	}
	TurnAlongWall(ped, angleToFace, oldDestRot);
	return false;
}

static bool
CanWalkAroundObstacle(CEntity *obstacle, CColModel *collidingCol)
{
	return obstacle->IsObject() && ((CObject*)obstacle)->m_nSpecialCollisionResponseCases != COLLRESPONSE_FENCEPART
		|| collidingCol->boundingBox.max.x < 3.0f
		&& collidingCol->boundingBox.max.y < 3.0f;
}

static bool
IsFleeingIntoObstacle(CPed *ped, float neededTurn)
{
	return ped->m_nPedState == PED_FLEE_ENTITY && (neededTurn < DEGTORAD(25.0f) || ped->m_panicCounter > 10);
}

static bool
IsHittingWallHeadOn(CPed *ped, float neededTurn)
{
	return ped->m_nPedType != PEDTYPE_COP && neededTurn < DEGTORAD(15.0f) && ped->m_nWaitState == WAITSTATE_FALSE;
}

static bool
GoOnAfterCollision(CPed *ped, CEntity *obstacle, float neededTurn, float oldDestRot)
{
	if (IsHittingWallHeadOn(ped, neededTurn)) {
		HitWallWhileRunning(ped);
	}
	if (ped->m_nPedState == PED_FLEE_POS) {
		FleeFromObstacle(ped, obstacle);
		return false;
	}
	if (IsFleeingIntoObstacle(ped, neededTurn)) {
		FleeAlongOtherPath(ped, obstacle);
		return false;
	}
	return neededTurn < DEGTORAD(60.0f) && FindWayAlongObstacle(ped, oldDestRot);
}

static bool
IsWalkingToSomebody(CPed *ped)
{
	return ped->m_pedInObjective &&
		(ped->m_objective == OBJECTIVE_GOTO_CHAR_ON_FOOT || ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT);
}

static float
GetTurnFromDamage(CPed *ped)
{
	float angleToFaceWhenHit = CGeneral::GetRadianAngleBetweenPoints(
		ped->GetPosition().x,
		ped->GetPosition().y,
		ped->m_vecDamageNormal.x + ped->GetPosition().x,
		ped->m_vecDamageNormal.y + ped->GetPosition().y);

	float neededTurn = Abs(ped->m_fRotationCur - angleToFaceWhenHit);

	if (neededTurn > PI)
		neededTurn = TWOPI - neededTurn;
	return neededTurn;
}

void
CPed::CollideWithObject(CEntity *collidingEnt)
{
	CBaseModelInfo *collidingModel = CModelInfo::GetModelInfo(collidingEnt->GetModelIndex());
	CColModel *collidingCol = collidingModel->GetColModel();
	if (CanWalkAroundObstacle(collidingEnt, collidingCol) && !IsPlayer()) {
		SetDirectionToWalkAroundObject(collidingEnt);
		return;
	}
	if (IsPlayer()) {
		bHitSomethingLastFrame = true;
		return;
	}

	float neededTurn = GetTurnFromDamage(this);

	float oldDestRot = CGeneral::LimitRadianAngle(m_fRotationDest);

	if (IsWalkingToSomebody(this)) {

		MeetObstacleOnWayToTarget(this, collidingEnt, neededTurn);
	} else if (GoOnAfterCollision(this, collidingEnt, neededTurn, oldDestRot)) {
		return;
	}

	if (m_nPedState != PED_WANDER_PATH && m_nPedState != PED_FLEE_ENTITY)
		m_pNextPathNode = nil;

	bHitSomethingLastFrame = true;
}

static void
ShakeFistIfUnarmed(CPed *ped)
{
	eWeaponType weaponType = ped->GetWeapon()->m_eWeaponType;
	if (IsOneOf(weaponType, WEAPONTYPE_UNARMED, WEAPONTYPE_BASEBALLBAT, WEAPONTYPE_COLT45, WEAPONTYPE_UZI)) {
		ped->bShakeFist = true;
	}
}

#ifndef VC_PED_PORTS
static void
WalkAroundSlowCar(CPed *ped, CVehicle *veh)
{
	if (veh->GetStatus() != STATUS_PLAYER || ped->CharCreatedBy == MISSION_CHAR) {

		ped->SetDirectionToWalkAroundObject(veh);

	} else if (CTimer::GetTimeInMilliseconds() >= CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer
		|| ped->m_nPedStateTimer >= CTimer::GetTimeInMilliseconds()) {

		ped->SetDirectionToWalkAroundObject(veh);
		CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer = ped->m_nPedStateTimer;

	} else if (ped->m_fleeFrom != veh) {
		ped->SetFlee(veh, 4000);
		ped->bUsePedNodeSeek = false;
		ped->SetMoveState(PEDMOVE_WALK);
	}
}
#endif

#ifndef VC_PED_PORTS
static void
KnockDownByCar(CPed *ped, CVehicle *veh, float speedTowardsPed)
{
	ped->bIsStanding = false;
	CVector2D collidingEntMoveDir = -veh->m_vecMoveSpeed;
	int dir = ped->GetLocalDirection(collidingEntMoveDir);
	ped->SetFall(1000, (AnimationId)(dir + ANIM_STD_HIGHIMPACT_FRONT), false);
	CPed *driver = veh->pDriver;

	float damage;
	if (driver && driver->IsPlayer()) {
		damage = speedTowardsPed * 1000.0f;
	} else if (veh->GetModelIndex() == MI_TRAIN) {
		damage = 50.0f;
	} else {
		damage = 20.0f;
	}

	ped->InflictDamage(veh, WEAPONTYPE_RAMMEDBYCAR, damage, { PEDPIECE_TORSO, (uint8)dir });
	ped->Say(SOUND_PED_DAMAGE);
}
#endif

static void
StepAwayFromRightSide(CPed *ped, CVehicle *veh, const CVector &vehDist)
{
	if (DotProduct(veh->GetRight(), ped->GetForward()) < 0.0f
		&& DotProduct(vehDist, veh->m_vecMoveSpeed) > 0.0f) {
		ped->SetEvasiveStep(veh, 1);
	}
}

static void
StepAwayFromLeftSide(CPed *ped, CVehicle *veh, const CVector &vehDist)
{
	if (DotProduct(veh->GetRight(), ped->GetForward()) > 0.0f
		&& DotProduct(vehDist, veh->m_vecMoveSpeed) > 0.0f) {
		ped->SetEvasiveStep(veh, 1);
	}
}

#ifndef VC_PED_PORTS
static float
GetSpeedOnRightSide(CPed *ped, CVehicle *veh, const CVector &vehDist, float vehSpeedSqr)
{
	float vehRightVecAndSpeedDotProd = DotProduct(veh->GetRight(), veh->m_vecMoveSpeed);

	// vehRightVecAndSpeedDotProd < 0.1f = Vehicle being overturned or spinning to it's right?
	if (vehSpeedSqr > 1.0f / 100.0f && vehRightVecAndSpeedDotProd < 0.1f) {

		// Car's right faces towards us and isn't coming directly to us
		StepAwayFromRightSide(ped, veh, vehDist);
	}
	return vehRightVecAndSpeedDotProd;
}

static float
GetSpeedOnLeftSide(CPed *ped, CVehicle *veh, const CVector &vehDist, float vehSpeedSqr)
{
	float vehRightVecAndSpeedDotProd = DotProduct(-1.0f * veh->GetRight(), veh->m_vecMoveSpeed);

	if (vehSpeedSqr > 1.0f / 100.0f && vehRightVecAndSpeedDotProd < 0.1f) {
		StepAwayFromLeftSide(ped, veh, vehDist);
	}
	return vehRightVecAndSpeedDotProd;
}

static float
GetSpeedTowardsPed(CPed *ped, CVehicle *veh, CColModel *collidingCol, float vehSpeedSqr)
{
	CVector colMinVec = collidingCol->boundingBox.min;
	CVector colMaxVec = collidingCol->boundingBox.max;

	CVector vehColCenterDist = veh->GetMatrix() * ((colMinVec + colMaxVec) * 0.5f) - ped->GetPosition();

	// TLVC = To look vehicle center

	float angleToVehFront = veh->GetForward().Heading();
	float angleDiffFromLookingFrontTLVC = angleToVehFront - vehColCenterDist.Heading();
	angleDiffFromLookingFrontTLVC = CGeneral::LimitRadianAngle(angleDiffFromLookingFrontTLVC);

	// I don't know why do we use that
	float vehTopRightHeading = Atan2(colMaxVec.x - colMinVec.x, colMaxVec.y - colMinVec.y);

	CVector vehDist = ped->GetPosition() - veh->GetPosition();
	vehDist.Normalise();

	float vehRightVecAndSpeedDotProd;

	if (Abs(angleDiffFromLookingFrontTLVC) >= vehTopRightHeading && Abs(angleDiffFromLookingFrontTLVC) < PI - vehTopRightHeading) {
		if (angleDiffFromLookingFrontTLVC <= 0.0f) {
			vehRightVecAndSpeedDotProd = GetSpeedOnRightSide(ped, veh, vehDist, vehSpeedSqr);
		} else {
			vehRightVecAndSpeedDotProd = GetSpeedOnLeftSide(ped, veh, vehDist, vehSpeedSqr);
		}
	} else {
		vehRightVecAndSpeedDotProd = DotProduct(vehDist, veh->m_vecMoveSpeed);
	}
	return vehRightVecAndSpeedDotProd;
}

static void
HitPlayerWithCar(CPed *ped, CVehicle *veh, float vehSpeedSqr)
{
	CColModel *collidingCol = CModelInfo::GetColModel(veh->GetModelIndex());
	float vehRightVecAndSpeedDotProd = GetSpeedTowardsPed(ped, veh, collidingCol, vehSpeedSqr);

	if (vehRightVecAndSpeedDotProd <= 0.1f) {
		if (ped->m_nPedState != PED_FIGHT) {
			ped->SetLookFlag(veh, true);
			ped->SetLookTimer(700);
		}
	} else {
		KnockDownByCar(ped, veh, vehRightVecAndSpeedDotProd);
	}
}
#endif

#ifdef VC_PED_PORTS
static void
GetOutOfWayOfCar(CPed *ped, CVehicle *veh)
{
	if (veh->GetStatus() != STATUS_PLAYER || ped->CharCreatedBy == MISSION_CHAR) {

		// VC calls SetDirectionToWalkAroundVehicle instead if ped is in PED_SEEK_CAR.
		ped->SetDirectionToWalkAroundObject(veh);
		CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer = ped->m_nPedStateTimer;
	} else {
		if (CTimer::GetTimeInMilliseconds() >= CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer
			|| ped->m_nPedStateTimer >= CTimer::GetTimeInMilliseconds()) {

			// VC calls SetDirectionToWalkAroundVehicle instead if ped is in PED_SEEK_CAR.
			ped->SetDirectionToWalkAroundObject(veh);
			CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer = ped->m_nPedStateTimer;

		} else if (ped->m_fleeFrom != veh) {
			ped->SetFlee(veh, 4000);
			ped->bUsePedNodeSeek = false;
			ped->SetMoveState(PEDMOVE_WALK);
		}
	}
}
#endif

#ifdef VC_PED_PORTS
static float
GetImpulseOfCar(CPed *ped)
{
	float adjustedImpulse = ped->m_fDamageImpulse;
	if (!ped->IsPlayer())
		return adjustedImpulse;
	if (!ped->bIsStanding)
		return adjustedImpulse;

	float forwardVecAndDamageDirDotProd = DotProduct(ped->m_vecAnimMoveDelta.y * ped->GetForward(), ped->m_vecDamageNormal);
	if (forwardVecAndDamageDirDotProd < 0.0f) {
		adjustedImpulse = forwardVecAndDamageDirDotProd * ped->m_fMass + ped->m_fDamageImpulse;
		if (adjustedImpulse < 0.0f)
			adjustedImpulse = 0.0f;
	}
	return adjustedImpulse;
}
#endif

#ifdef VC_PED_PORTS
static void
ThrowDownByCar(CPed *ped, CVehicle *veh)
{
	ped->bIsStanding = false;
	CVector2D collidingEntMoveDir = -veh->m_vecMoveSpeed;
	int dir = ped->GetLocalDirection(collidingEntMoveDir);
	ped->SetFall(1000, (AnimationId)(dir + ANIM_STD_HIGHIMPACT_FRONT), false);

	float damage;
	if (veh->m_modelIndex == MI_TRAIN) {
		damage = 50.0f;
	} else {
		damage = 20.0f;
	}

	ped->InflictDamage(veh, WEAPONTYPE_RAMMEDBYCAR, damage, { PEDPIECE_TORSO, (uint8)dir });
	ped->Say(SOUND_PED_DAMAGE);
}
#endif

#ifndef VC_PED_PORTS
static bool
IsHeldUpByCar(CPed *ped)
{
	return !ped->IsPedInControl()
		|| ped->IsPlayer()
		&& !IsOneOf(ped->m_objective, OBJECTIVE_GOTO_AREA_ON_FOOT, OBJECTIVE_ENTER_CAR_AS_DRIVER, OBJECTIVE_RUN_TO_AREA);
}

static bool
IsAnnoyedByDriver(CPed *ped, CVehicle *veh)
{
	return ped->IsPedInControl()
		&& ((CPlayerPed*)ped)->m_fMoveSpeed == 0.0f
		&& !ped->bIsLooking
		&& CTimer::GetTimeInMilliseconds() > ped->m_lookTimer
		&& veh->pDriver;
}

static void
LookAtCarInTheWay(CPed *ped, CVehicle *veh)
{
	if (IsAnnoyedByDriver(ped, veh)) {

		((CPlayerPed*)ped)->AnnoyPlayerPed(false);
		ped->SetLookFlag(veh, true);
		ped->SetLookTimer(1300);

		ShakeFistIfUnarmed(ped);
	} else {
		ped->SetLookFlag(veh, true);
		ped->SetLookTimer(500);
	}
}

static void
ReactToStandingCar(CPed *ped, CVehicle *veh)
{
	if (IsHeldUpByCar(ped)) {

		if (ped->IsPlayer() && !ped->bIsInTheAir) {

			LookAtCarInTheWay(ped, veh);
		}

	} else if (!ped->bVehEnterDoorIsBlocked) {
		WalkAroundSlowCar(ped, veh);
	}
}
#endif

#ifdef VC_PED_PORTS
static bool
CanGetOutOfWay(CPed *ped)
{
	return ped->IsPedInControl()
		&& (!ped->IsPlayer()
		|| ped->m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT
		|| ped->m_objective == OBJECTIVE_RUN_TO_AREA
		|| ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER);
}
#endif

#ifdef VC_PED_PORTS
static void
JumpWhenTurned(CPed *ped, CVehicle *veh)
{
	float angleLeftToCompleteTurn = Abs(ped->m_fRotationCur - ped->m_fRotationDest);
	if (angleLeftToCompleteTurn < 0.01f && ped->CanPedJumpThis(veh)) {
		ped->SetJump();
	}
}

static void
LeaveSlowCar(CPed *ped, CVehicle *veh)
{
	if (veh != ped->m_pCurrentPhysSurface || ped->IsPlayer()) {
		if (!ped->bVehEnterDoorIsBlocked) {
			GetOutOfWayOfCar(ped, veh);
		}
	} else {
		JumpWhenTurned(ped, veh);
	}
}
#endif

#ifdef VC_PED_PORTS
static float
GetCarSpeedOnRightSide(CPed *ped, CVehicle *veh, const CVector &vehDist, float vehSpeedSqr)
{
	float vehRightVecAndSpeedDotProd = DotProduct(veh->GetRight(), veh->m_vecMoveSpeed);

	// vehRightVecAndSpeedDotProd < 0.1f = Vehicle being overturned or spinning to it's right?
	if (vehSpeedSqr > 1.0f / 100.0f && vehRightVecAndSpeedDotProd < 0.1f) {

		// Car's right faces towards us and isn't coming directly to us
		StepAwayFromRightSide(ped, veh, vehDist);
	}
	return vehRightVecAndSpeedDotProd;
}
#endif

#ifdef VC_PED_PORTS
static float
GetCarSpeedOnLeftSide(CPed *ped, CVehicle *veh, const CVector &vehDist, float vehSpeedSqr)
{
	float vehRightVecAndSpeedDotProd = DotProduct(-1.0f * veh->GetRight(), veh->m_vecMoveSpeed);

	if (vehSpeedSqr > 1.0f / 100.0f && vehRightVecAndSpeedDotProd < 0.1f) {
		StepAwayFromLeftSide(ped, veh, vehDist);
	}
	return vehRightVecAndSpeedDotProd;
}
#endif

#ifdef VC_PED_PORTS
static float
GetCarSpeedTowardsPed(CPed *ped, CVehicle *veh, CColModel *collidingCol, float vehSpeedSqr)
{
	CVector colMinVec = collidingCol->boundingBox.min;
	CVector colMaxVec = collidingCol->boundingBox.max;

	CVector vehColCenterDist = veh->GetMatrix() * ((colMinVec + colMaxVec) * 0.5f) - ped->GetPosition();

	// TLVC = To look vehicle center

	float angleToVehFront = veh->GetForward().Heading();
	float angleDiffFromLookingFrontTLVC = angleToVehFront - vehColCenterDist.Heading();
	angleDiffFromLookingFrontTLVC = CGeneral::LimitRadianAngle(angleDiffFromLookingFrontTLVC);

	// I don't know why do we use that
	float vehTopRightHeading = Atan2(colMaxVec.x - colMinVec.x, colMaxVec.y - colMinVec.y);

	CVector vehDist = ped->GetPosition() - veh->GetPosition();
	vehDist.Normalise();

	float vehRightVecAndSpeedDotProd;

	if (Abs(angleDiffFromLookingFrontTLVC) >= vehTopRightHeading && Abs(angleDiffFromLookingFrontTLVC) < PI - vehTopRightHeading) {
		if (angleDiffFromLookingFrontTLVC <= 0.0f) {
			vehRightVecAndSpeedDotProd = GetCarSpeedOnRightSide(ped, veh, vehDist, vehSpeedSqr);
		} else {
			vehRightVecAndSpeedDotProd = GetCarSpeedOnLeftSide(ped, veh, vehDist, vehSpeedSqr);
		}
	} else {
		vehRightVecAndSpeedDotProd = DotProduct(vehDist, veh->m_vecMoveSpeed);
	}
	return vehRightVecAndSpeedDotProd;
}
#endif

#ifdef VC_PED_PORTS
static bool
SufferFromImpulse(CPed *ped, float adjustedImpulse)
{
	bool playerSufferSound = false;

	if (adjustedImpulse > 20.0f)
		adjustedImpulse = 20.0f;

	if (adjustedImpulse > 5.0f) {
		if (adjustedImpulse <= 13.0f)
			playerSufferSound = true;
		else
			ped->Say(SOUND_PED_DAMAGE);
	}
	return playerSufferSound;
}
#endif

#ifdef VC_PED_PORTS
static bool
HasToWaitForCar(CPed *ped, CVehicle *veh)
{
	return ped->IsPedInControl() && ((CPlayerPed*)ped)->m_fMoveSpeed == 0.0f
		&& !ped->bIsLooking && CTimer::GetTimeInMilliseconds() > ped->m_lookTimer && veh->pDriver;
}

static void
LookAtCarAhead(CPed *ped, CVehicle *veh)
{
	if (HasToWaitForCar(ped, veh)) {

		((CPlayerPed*)ped)->AnnoyPlayerPed(false);
		ped->SetLookFlag(veh, true);
		ped->SetLookTimer(1300);

		ShakeFistIfUnarmed(ped);
	} else {
		ped->SetLookFlag(veh, true);
		ped->SetLookTimer(500);
	}
}
#endif

#ifdef VC_PED_PORTS
static void
FaceHittingCar(CPed *ped, CVehicle *collidingVeh, float collidingVehSpeedSqr)
{
	CColModel* collidingCol = CModelInfo::GetModelInfo(collidingVeh->m_modelIndex)->GetColModel();
	float vehRightVecAndSpeedDotProd = GetCarSpeedTowardsPed(ped, collidingVeh, collidingCol, collidingVehSpeedSqr);

	if (vehRightVecAndSpeedDotProd <= 0.1f) {
		if (ped->m_nPedState != PED_FIGHT) {
			ped->SetLookFlag(collidingVeh, true);
			ped->SetLookTimer(700);
		}
	} else {
		ThrowDownByCar(ped, collidingVeh);
	}
}
#endif

#ifdef VC_PED_PORTS
static void
MeetSlowCar(CPed *ped, CVehicle *collidingVeh)
{
	if (CanGetOutOfWay(ped)) {

		LeaveSlowCar(ped, collidingVeh);
	} else if (ped->IsPlayer() && !ped->bIsInTheAir) {

		LookAtCarAhead(ped, collidingVeh);
	}
}
#endif

#ifdef VC_PED_PORTS
static void
HitPedWithFastCar(CPed *ped, CVehicle *collidingVeh, float collidingVehSpeedSqr, bool &playerSufferSound)
{
	float adjustedImpulse = GetImpulseOfCar(ped);
	if (ped->m_fMass / 20.0f < adjustedImpulse)
		DMAudio.PlayOneShot(collidingVeh->m_audioEntityId, SOUND_CAR_PED_COLLISION, adjustedImpulse);

	if (ped->IsPlayer()) {
		playerSufferSound = SufferFromImpulse(ped, adjustedImpulse);

		FaceHittingCar(ped, collidingVeh, collidingVehSpeedSqr);
	} else {
		ped->KillPedWithCar(collidingVeh, ped->m_fDamageImpulse);
	}
}
#endif

void
CPed::CollideWithVehicle(CEntity *collidingEnt)
{
	CVehicle* collidingVeh = ((CVehicle*)collidingEnt);
	float collidingVehSpeedSqr = collidingVeh->m_vecMoveSpeed.MagnitudeSqr();

	if (collidingVeh == m_pMyVehicle)
		bCollidedWithMyVehicle = true;
#ifdef VC_PED_PORTS
	float oldHealth = m_fHealth;
	bool playerSufferSound = false;

	if (collidingVehSpeedSqr <= 1.0f / 400.0f) {
		MeetSlowCar(this, collidingVeh);
	} else {
		HitPedWithFastCar(this, collidingVeh, collidingVehSpeedSqr, playerSufferSound);
		
		/* VC specific
		if (m_pCollidingEntity != collidingEnt)
			bPushedAlongByCar = true;
		*/
	}
	if (m_fHealth < oldHealth && playerSufferSound)
		Say(SOUND_PED_HIT);
#else
	if (collidingVehSpeedSqr <= 1.0f / 400.0f) {
		ReactToStandingCar(this, collidingVeh);
	} else {
		DMAudio.PlayOneShot(collidingVeh->m_audioEntityId, SOUND_CAR_PED_COLLISION, m_fDamageImpulse);
		if (IsPlayer()) {
			HitPlayerWithCar(this, collidingVeh, collidingVehSpeedSqr);
		} else {
			KillPedWithCar(collidingVeh, m_fDamageImpulse);
		}
	}
#endif
}

void
CPed::BumpIntoPed(CEntity *collidingEnt)
{
	CollideWithPed((CPed*)collidingEnt);
	if (!((CPed*)collidingEnt)->IsPlayer())
		return;

	CPlayerPed *player = ((CPlayerPed*)collidingEnt);
	Say(SOUND_PED_CHAT);
	if (m_nMoveState <= PEDMOVE_STILL || !player->IsPedInControl())
		return;
	if (player->m_fMoveSpeed >= 1.0f)
		return;
	if (player->bIsLooking)
		return;

	if (CTimer::GetTimeInMilliseconds() > player->m_lookTimer) {
		player->AnnoyPlayerPed(false);
		player->SetLookFlag(this, true);
		player->SetLookTimer(1300);
		ShakeFistIfUnarmed(player);
	}
}
