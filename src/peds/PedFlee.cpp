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
HasToStay(CPed *ped)
{
	return !ped->IsPedInControl() || ped->bKindaStayInSamePlace;
}

void
CPed::SetFlee(CVector2D const &from, int time)
{
	if (CTimer::GetTimeInMilliseconds() < m_nPedStateTimer || HasToStay(this))
		return;

	if (m_nPedState != PED_FLEE_ENTITY) {
		SetStoredState();
		SetPedState(PED_FLEE_POS);
		SetMoveState(PEDMOVE_RUN);
		m_fleeFromPosX = from.x;
		m_fleeFromPosY = from.y;
	}

	bUsePedNodeSeek = true;
	m_pNextPathNode = nil;
	m_fleeTimer = CTimer::GetTimeInMilliseconds() + time;

	float angleToFace = CGeneral::GetRadianAngleBetweenPoints(
		GetPosition().x, GetPosition().y,
		from.x, from.y);

	m_fRotationDest = CGeneral::LimitRadianAngle(angleToFace);
	if (m_fRotationCur - PI > m_fRotationDest) {
		m_fRotationDest += 2 * PI;
	} else if (PI + m_fRotationCur < m_fRotationDest) {
		m_fRotationDest -= 2 * PI;
	}
}

void
CPed::SetFlee(CEntity *fleeFrom, int time)
{
	if (HasToStay(this) || !fleeFrom)
		return;

	SetStoredState();
	SetPedState(PED_FLEE_ENTITY);
	bUsePedNodeSeek = true;
	SetMoveState(PEDMOVE_RUN);
	m_fleeFrom = fleeFrom;
	m_fleeFrom->RegisterReference((CEntity **) &m_fleeFrom);

	if (time <= 0)
		m_fleeTimer = 0;
	else
		m_fleeTimer = CTimer::GetTimeInMilliseconds() + time;

	float angleToFace = CGeneral::GetRadianAngleBetweenPoints(
			GetPosition().x, GetPosition().y,
			fleeFrom->GetPosition().x, fleeFrom->GetPosition().y);

	m_fRotationDest = CGeneral::LimitRadianAngle(angleToFace);
	if (m_fRotationCur - PI > m_fRotationDest) {
		m_fRotationDest += 2 * PI;
	} else if (PI + m_fRotationCur < m_fRotationDest) {
		m_fRotationDest -= 2 * PI;
	}
}

void
CPed::ClearFlee(void)
{
	RestorePreviousState();
	bUsePedNodeSeek = false;
	m_chatTimer = 0;
	m_fleeTimer = 0;
}

static bool
IsNewFleeNode(CPed *ped, CPathNode *realLastNode, uint8 curDirectionShouldBe, uint8 nextDirection)
{
	return ped->m_pNextPathNode && ped->m_pNextPathNode != realLastNode && ped->m_pNextPathNode != ped->m_pLastPathNode && curDirectionShouldBe - nextDirection != 4;
}

static bool
IsTimeToUpdateFleePos(CPed *ped)
{
	return (ped->m_nPedState == PED_FLEE_ENTITY || ped->m_nPedState == PED_ON_FIRE) && ped->m_nPedStateTimer < CTimer::GetTimeInMilliseconds();
}

static void
SeekFleeNode(CPed *ped, CPathNode *&realLastNode)
{
	ped->m_vecSeekPos = ped->m_pNextPathNode->GetPosition();
	if (ped->m_nMoveState == PEDMOVE_RUN)
		ped->bIsRunning = true;

	eMoveState moveState = ped->m_nMoveState;
	if (ped->Seek()) {
		realLastNode = ped->m_pLastPathNode;
		ped->m_pLastPathNode = ped->m_pNextPathNode;
		ped->m_pNextPathNode = nil;
	}
	ped->bIsRunning = false;
	ped->SetMoveState(moveState);
}

static uint8
TurnBackAtFleeNode(CPed *ped, CPathNode *&realLastNode)
{
	uint8 curDirectionShouldBe = CGeneral::GetNodeHeadingFromVector(ped->GetPosition().x - CPed::ms_vec2DFleePosition.x, ped->GetPosition().y - CPed::ms_vec2DFleePosition.y);
	if (ped->m_nPathDir < curDirectionShouldBe)
		ped->m_nPathDir += 8;

	int dirDiff = ped->m_nPathDir - curDirectionShouldBe;
	if (dirDiff > 2 && dirDiff < 6) {
		realLastNode = nil;
		ped->m_pLastPathNode = ped->m_pNextPathNode;
		ped->m_pNextPathNode = nil;
	}
	return curDirectionShouldBe;
}

static void
FindFleeNode(CPed *ped, CPathNode *realLastNode, uint8 &curDirectionShouldBe)
{
	uint8 nextDirection = 0;
	if (curDirectionShouldBe == 9) {
		curDirectionShouldBe = CGeneral::GetNodeHeadingFromVector(ped->GetPosition().x - CPed::ms_vec2DFleePosition.x, ped->GetPosition().y - CPed::ms_vec2DFleePosition.y);
	}
	ThePaths.FindNextNodeWandering(PATH_PED, ped->GetPosition(), { &ped->m_pLastPathNode, &ped->m_pNextPathNode },
		{ curDirectionShouldBe,
		&nextDirection });

	if (curDirectionShouldBe < nextDirection)
		curDirectionShouldBe += 8;
	
	if (IsNewFleeNode(ped, realLastNode, curDirectionShouldBe, nextDirection)) {
		ped->m_nPathDir = nextDirection;
		ped->m_chatTimer = CTimer::GetTimeInMilliseconds() + 2000;
	} else {
		ped->bUsePedNodeSeek = false;
		ped->SetMoveState(PEDMOVE_RUN);
		ped->Flee();
	}
}

static void
FleeAlongNodes(CPed *ped)
{
	CPathNode *realLastNode = nil;
	uint8 curDirectionShouldBe = 9; // means not defined yet

	if (ped->m_nPedStateTimer < CTimer::GetTimeInMilliseconds()
		&& ped->m_collidingThingTimer < CTimer::GetTimeInMilliseconds()) {

		if (ped->m_pNextPathNode && CTimer::GetTimeInMilliseconds() > ped->m_chatTimer)  {

			curDirectionShouldBe = TurnBackAtFleeNode(ped, realLastNode);
		}

		if (ped->m_pNextPathNode) {
			SeekFleeNode(ped, realLastNode);
		}
	}

	if (!ped->m_pNextPathNode) {
		FindFleeNode(ped, realLastNode, curDirectionShouldBe);
	}
}

static void
TurnFromEdge(CPed *ped)
{
	//CVector forwardPos = GetPosition();
	CMatrix forwardMat(ped->GetMatrix());
	forwardMat.GetPosition() += Multiply3x3(forwardMat, CVector(0.0f, 4.0f, 0.0f));
	CVector forwardPos = forwardMat.GetPosition();

	CEntity *foundEnt;
	CColPoint foundCol;
	bool found = CWorld::ProcessVerticalLine(forwardPos, forwardMat.GetPosition().z - 100.0f, { &foundCol, &foundEnt, 1, 0, 0, 0, 1, 0 }, 0);

	if (!found || Abs(forwardPos.z - forwardMat.GetPosition().z) > 1.0f) {
		ped->m_fRotationDest += DEGTORAD(112.5f);
		ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 2000;
	}
}

static void
TurnTheShortWay(float &angle, float rotation)
{
	if (rotation - PI > angle)
		angle += TWOPI;
	else if (PI + rotation < angle)
		angle -= TWOPI;
}

static void
TurnFromCollidingThing(CPed *ped)
{
	double collidingThingPriorityMult = (double)(ped->m_collidingThingTimer - CTimer::GetTimeInMilliseconds()) * 2.0 / 2500;

	if (collidingThingPriorityMult <= 1.5) {

		double angleToFleeEntity = CGeneral::GetRadianAngleBetweenPoints(
			ped->GetPosition().x,
			ped->GetPosition().y,
			ped->m_collidingEntityWhileFleeing->GetPosition().x,
			ped->m_collidingEntityWhileFleeing->GetPosition().y);
		angleToFleeEntity = CGeneral::LimitRadianAngle(angleToFleeEntity);

		double angleToFleeCollidingThing = CGeneral::GetRadianAngleBetweenPoints(
			ped->m_vecDamageNormal.x,
			ped->m_vecDamageNormal.y,
			0.0f,
			0.0f);
		angleToFleeCollidingThing = CGeneral::LimitRadianAngle(angleToFleeCollidingThing);

		if (angleToFleeEntity - PI > angleToFleeCollidingThing)
			angleToFleeCollidingThing += TWOPI;
		else if (PI + angleToFleeEntity < angleToFleeCollidingThing)
			angleToFleeCollidingThing -= TWOPI;

		if (collidingThingPriorityMult <= 1.0f) {
			// Range [0.0, 1.0]

			float angleToFleeBoth = (angleToFleeCollidingThing + angleToFleeEntity) * 0.5f;

			TurnTheShortWay(angleToFleeBoth, ped->m_fRotationDest);
	
			ped->m_fRotationDest = (1.0f - collidingThingPriorityMult) * ped->m_fRotationDest + collidingThingPriorityMult * angleToFleeBoth;
		} else {
			// Range (1.0, 1.5]

			double adjustedMult = (collidingThingPriorityMult - 1.0f) * 2.0f;
			ped->m_fRotationDest = angleToFleeEntity * (1.0 - adjustedMult) + adjustedMult * angleToFleeCollidingThing;
		}
	} else {
		ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(
			ped->m_vecDamageNormal.x,
			ped->m_vecDamageNormal.y,
			0.0f,
			0.0f);
		ped->m_fRotationDest = CGeneral::LimitRadianAngle(ped->m_fRotationDest);
	}
}

static void
TurnAwayFromFleePos(CPed *ped)
{
	float angleToFleeFromPos = CGeneral::GetRadianAngleBetweenPoints(
		ped->GetPosition().x,
		ped->GetPosition().y,
		ped->ms_vec2DFleePosition.x,
		ped->ms_vec2DFleePosition.y);

	ped->m_fRotationDest = CGeneral::LimitRadianAngle(angleToFleeFromPos);

	TurnTheShortWay(ped->m_fRotationDest, ped->m_fRotationCur);
}

static bool
HasObjectiveToFlee(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE || ped->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS;
}

static bool
IsIdleOrWandering(CPed *ped)
{
	return ped->m_nPedState == PED_IDLE || ped->m_nPedState == PED_WANDER_PATH;
}

static void
StopFleeing(CPed *ped)
{
	eMoveState moveState = ped->m_nMoveState;
	ped->ClearFlee();

	if (HasObjectiveToFlee(ped))
		ped->RestorePreviousObjective();

	if (IsIdleOrWandering(ped) && CGeneral::GetRandomNumber() & 1) {
		ped->SetWaitState(moveState <= PEDMOVE_WALK ? WAITSTATE_CROSS_ROAD_LOOK : WAITSTATE_FINISH_FLEE, nil);
	}
}

static bool
HasFinishedFleeing(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() > ped->m_fleeTimer && ped->m_fleeTimer) {
		bool mayFinishFleeing = true;
		if (ped->m_nPedState == PED_FLEE_ENTITY) {
			if ((CVector2D(ped->GetPosition()) - ped->ms_vec2DFleePosition).MagnitudeSqr() < sq(30.0f))
				mayFinishFleeing = false;
		}

		if (mayFinishFleeing) {
			StopFleeing(ped);
			return true;
		}
		ped->m_fleeTimer = CTimer::GetTimeInMilliseconds() + 5000;
	}
	return false;
}

void
CPed::Flee(void)
{
	if (HasFinishedFleeing(this))
		return;

	if (bUsePedNodeSeek) {
		FleeAlongNodes(this);
		return;
	}

	if (IsTimeToUpdateFleePos(this)) {

		TurnAwayFromFleePos(this);
	}

	if (CTimer::GetTimeInMilliseconds() & 0x20) {
		TurnFromEdge(this);
	}

	if (CTimer::GetTimeInMilliseconds() >= m_collidingThingTimer)
		return;

	if (!m_collidingEntityWhileFleeing)
		return;

	TurnFromCollidingThing(this);

	m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);

	TurnTheShortWay(m_fRotationDest, m_fRotationCur);

}
