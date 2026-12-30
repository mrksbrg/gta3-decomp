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

// "Wander range" state is unused in game, and you can't use it without SetWanderRange anyway
void
CPed::WanderRange(void)
{
	bool arrived = Seek();
	if (arrived) {
		Idle();
		if ((m_randomSeed + 3 * CTimer::GetFrameCounter()) % 1000 > 997) {
			CVector2D newCoords2D = m_wanderRangeBounds->GetRandomPointInRange();
			SetSeek(CVector(newCoords2D.x, newCoords2D.y, GetPosition().z), 2.5f);
		}
	}
}

bool
CPed::SetWanderPath(int8 pathStateDest)
{
	uint8 nextPathState;

	if (!IsPedInControl()) {
		m_nPathDir = pathStateDest;
		bStartWanderPathOnFoot = true;
		return false;
	}
	if (bKindaStayInSamePlace) {
		SetIdle();
		return false;
	}

	m_nPathDir = pathStateDest;
	if (pathStateDest == 0)
		pathStateDest = CGeneral::GetRandomNumberInRange(1, 7);

	ThePaths.FindNextNodeWandering(PATH_PED, GetPosition(), { &m_pLastPathNode, &m_pNextPathNode },
		{ (uint8)m_nPathDir, &nextPathState });

	// Circular loop until we find a node for current m_nPathDir
	while (!m_pNextPathNode) {
		m_nPathDir = (m_nPathDir+1) % 8;

		// We're at where we started and couldn't find any node
		if (m_nPathDir == pathStateDest) {
			ClearAll();
			SetIdle();
			return false;
		}
		ThePaths.FindNextNodeWandering(PATH_PED, GetPosition(), { &m_pLastPathNode, &m_pNextPathNode },
			{ (uint8)m_nPathDir, &nextPathState });
	}

	// We did it, save next path state and return true
	m_nPathDir = nextPathState;
	SetPedState(PED_WANDER_PATH);
	SetMoveState(PEDMOVE_WALK);
	bIsRunning = false;
	return true;
}

static uint8
GetOppositeDirection(uint8 dir)
{
	if (dir <= 3)
		dir += 4;
	else
		dir -= 4;
	return dir;
}

static void
StartWalking(CPed *ped)
{
	if (ped->m_nWaitState == WAITSTATE_FALSE) {
		if (ped->m_nMoveState == PEDMOVE_STILL || ped->m_nMoveState == PEDMOVE_NONE)
			ped->SetMoveState(PEDMOVE_WALK);
	}
}

static void
TurnLeftAtPathNode(CPed *ped)
{
	ped->m_nPathDir -= 2;
	if (ped->m_nPathDir < 0)
		ped->m_nPathDir += 8;
}

static void
TurnAtPathNode(CPed *ped, uint8 randVal)
{
	if (randVal <= 90) {
		if (randVal > 80) {
			ped->m_nPathDir += 2;
			ped->m_nPathDir %= 8;
		}
	} else {
		TurnLeftAtPathNode(ped);
	}
}

static void
WaitAtPathNode(CPed *ped, CPathNode *previousLastNode)
{
	if (ped->m_pLastPathNode == ped->m_pNextPathNode) {
		ped->m_pNextPathNode = previousLastNode;
		ped->SetWaitState(WAITSTATE_DOUBLEBACK, nil);
		ped->Say(SOUND_PED_WAIT_DOUBLEBACK);
	} else if (ThePaths.TestForPedTrafficLight(ped->m_pLastPathNode, ped->m_pNextPathNode)) {
		ped->SetWaitState(WAITSTATE_TRAFFIC_LIGHTS, nil);
	} else if (ThePaths.TestCrossesRoad(ped->m_pLastPathNode, ped->m_pNextPathNode)) {
		ped->SetWaitState(WAITSTATE_CROSS_ROAD, nil);
	} else if (ped->m_pNextPathNode == previousLastNode) {
		ped->SetWaitState(WAITSTATE_DOUBLEBACK, nil);
		ped->Say(SOUND_PED_WAIT_DOUBLEBACK);
	}
}

// Where a wandering ped goes next, and what is left if there is nothing better; 9 is no direction
struct WanderChoice
{
	CPathNode *nodeWeWouldntPrefer;
	uint8 dirToSet;
	uint8 dirWeWouldntPrefer2;
};

static void
TryDirection(CPed *ped, uint8 dirWeWouldntPrefer, WanderChoice &choice)
{
	ThePaths.FindNextNodeWandering(PATH_PED, ped->GetPosition(), { &ped->m_pLastPathNode, &ped->m_pNextPathNode },
		{ (uint8)ped->m_nPathDir, &choice.dirToSet });
	if (ped->m_pNextPathNode && choice.dirToSet == dirWeWouldntPrefer) {
		choice.nodeWeWouldntPrefer = ped->m_pNextPathNode;
		choice.dirWeWouldntPrefer2 = choice.dirToSet;
		ped->m_pNextPathNode = nil;
	}
}

void
CPed::WanderPath(void)
{
	if (!m_pNextPathNode) {
		printf("THIS SHOULDN@T HAPPEN TOO OFTEN\n");
		SetIdle();
		return;
	}
	StartWalking(this);
	m_vecSeekPos = m_pNextPathNode->GetPosition();
	m_vecSeekPos.z += 1.0f;

	// Only returns true when ped is stuck(not stopped) I think, then we should assign new direction or wait state to him.
	if (!Seek())
		return;

  	CPathNode *previousLastNode = m_pLastPathNode;
	uint8 randVal = (m_randomSeed + 3 * CTimer::GetFrameCounter()) % 100;

	// We don't prefer 180-degree turns in normal situations
	uint8 dirWeWouldntPrefer = GetOppositeDirection(m_nPathDir);

	WanderChoice choice = { nil, 9, 9 };
	TurnAtPathNode(this, randVal);

	m_pLastPathNode = m_pNextPathNode;
	ThePaths.FindNextNodeWandering(PATH_PED, GetPosition(), { &m_pLastPathNode, &m_pNextPathNode },
		{ (uint8)m_nPathDir, &choice.dirToSet });

	uint8 tryCount = 0;

	// NB: SetWanderPath checks for m_nPathDir == dirToStartWith, this one checks for tryCount > 7
	while (!m_pNextPathNode) {
		tryCount++;
		m_nPathDir = (m_nPathDir + 1) % 8;

		// We're at where we started and couldn't find any node
		if (tryCount > 7) {
			if (!choice.nodeWeWouldntPrefer) {
				ClearAll();
				SetIdle();
				// Probably this text carried over here after copy-pasting this loop from early version of SetWanderPath.
				Error("Can't find valid path node, SetWanderPath, Ped.cpp");
				return;
			}
			m_pNextPathNode = choice.nodeWeWouldntPrefer;
			choice.dirToSet = choice.dirWeWouldntPrefer2;
		} else {
			TryDirection(this, dirWeWouldntPrefer, choice);
		}
	}

	m_nPathDir = choice.dirToSet;
	WaitAtPathNode(this, previousLastNode);
}

bool
CPed::SeekFollowingPath(CVector *unused)
{
	return m_nCurPathNode <= m_nPathNodes && m_nPathNodes;
}

bool
CPed::SetFollowPath(CVector dest)
{
	if (m_nPedState == PED_FOLLOW_PATH)
		return false;

	if (FindPlayerPed() != this)
		return false;

	if ((dest - GetPosition()).Magnitude() <= 2.0f)
		return false;

	CVector pointPoses[7];
	int16 pointsFound;
	CPedPath::CalcPedRoute({ 0, GetPosition(), dest, 7 }, pointPoses, &pointsFound);
	for(int i = 0; i < pointsFound; i++) {
		m_stPathNodeStates[i].x = pointPoses[i].x;
		m_stPathNodeStates[i].y = pointPoses[i].y;
	}

	m_nCurPathNode = 0;
	m_nPathNodes = pointsFound;
	if (m_nPathNodes < 1)
		return false;

	SetStoredState();
	SetPedState(PED_FOLLOW_PATH);
	SetMoveState(PEDMOVE_WALK);
	return true;
}

void
CPed::FollowPath(void)
{
	m_vecSeekPos.x = m_stPathNodeStates[m_nCurPathNode].x;
	m_vecSeekPos.y = m_stPathNodeStates[m_nCurPathNode].y;
	m_vecSeekPos.z = GetPosition().z;
	
	// Mysterious code
/*	int v4 = 0;
	int maxNodeIndex = m_nPathNodes - 1;
	if (maxNodeIndex > 0) {
		if (maxNodeIndex > 8)  {
			while (v4 < maxNodeIndex - 8)
				v4 += 8;
		}

		while (v4 < maxNodeIndex)
			v4++;

	}
*/
	if (Seek()) {
		m_nCurPathNode++;
		if (m_nCurPathNode == m_nPathNodes)
			RestorePreviousState();
	}
}
