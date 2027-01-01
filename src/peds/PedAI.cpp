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

bool
CPed::CanSeeEntity(CEntity *entity, float threshold)
{
	float neededAngle = CGeneral::GetRadianAngleBetweenPoints(
		entity->GetPosition().x,
		entity->GetPosition().y,
		GetPosition().x,
		GetPosition().y);

	if (neededAngle < 0.0f)
		neededAngle += TWOPI;
	else if (neededAngle > TWOPI)
		neededAngle -= TWOPI;

	float ourAngle = m_fRotationCur;
	if (ourAngle < 0.0f)
		ourAngle += TWOPI;
	else if (ourAngle > TWOPI)
		ourAngle -= TWOPI;

	float neededTurn = Abs(neededAngle - ourAngle);

	return neededTurn < threshold || TWOPI - threshold < neededTurn;
}

static bool
IsNewNode(CPathNode *testNode, CPathNode *closeNode, CPathNode *closeNode2)
{
	return testNode && testNode != closeNode && testNode != closeNode2;
}

static CPathNode*
GetSecondNodeOnWay(CPathNode *closeNode2, CPathNode *testNode)
{
	return closeNode2 ? closeNode2 : testNode;
}

struct SeekRange
{
	CVector2D closeDist;
	CVector2D farDist;
	CPathNode *closeNode;
	CPathNode *closeNode2;
};

static void
TakeNodeInRange(CPed *ped, CPathNode *testNode, const CVector2D &posDiff, SeekRange &range)
{
	float dist = posDiff.MagnitudeSqr();

	if (range.farDist.MagnitudeSqr() > dist) {

		if (range.closeDist.MagnitudeSqr() <= dist) {
			ped->m_pNextPathNode = range.closeNode;
			range.closeDist = posDiff;
		} else {
			ped->m_pNextPathNode = GetSecondNodeOnWay(range.closeNode2, testNode);
			range.farDist = posDiff;
		}
	}
}

// Some helper function which doesn't exist in og game.
inline void
SelectClosestNodeForSeek(CPed *ped, CPathNode *node, SeekRange range, int runCount = 3)
{
	for (int i = 0; i < node->numLinks; i++) {

		CPathNode *testNode = &ThePaths.m_pathNodes[ThePaths.ConnectedNode(i + node->firstLink)];

		if (!IsNewNode(testNode, range.closeNode, range.closeNode2))
			continue;

		CVector2D posDiff(ped->m_vecSeekPos - testNode->GetPosition());
		TakeNodeInRange(ped, testNode, posDiff, range);

		if (--runCount > 0)
			SelectClosestNodeForSeek(ped, testNode, { range.closeDist, range.farDist, range.closeNode, GetSecondNodeOnWay(range.closeNode2, testNode) }, runCount);
	}
}

bool
CPed::FindBestCoordsFromNodes(CVector unused, CVector *bestCoords)
{
	if (m_pNextPathNode || !bUsePedNodeSeek)
		return false;

	CVector ourPos = GetPosition();

	int closestNodeId = ThePaths.FindNodeClosestToCoors(GetPosition(), { 1, 999999.9f });

	CVector seekObjPos = m_vecSeekPos;
	seekObjPos.z += 1.0f;

	if (CWorld::GetIsLineOfSightClear(ourPos, seekObjPos, { true, false, false, true, false, false, false }))
		return false;

	m_pNextPathNode = nil;

	CVector2D seekPosDist (m_vecSeekPos - ourPos);

	CPathNode *closestNode = &ThePaths.m_pathNodes[closestNodeId];
	CVector2D closeDist(m_vecSeekPos - closestNode->GetPosition());

	SelectClosestNodeForSeek(this, closestNode, { closeDist, seekPosDist, closestNode, nil });

	// Above function decided that going to the next node is more logical than seeking the object.
	if (m_pNextPathNode) {

		CVector pathToNextNode = m_pNextPathNode->GetPosition() - ourPos;
		if (pathToNextNode.MagnitudeSqr2D() < seekPosDist.MagnitudeSqr()) {
			*bestCoords = m_pNextPathNode->GetPosition();
			return true;
		}
		m_pNextPathNode = nil;
	}

	return false;
}
