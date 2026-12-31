#include "common.h"

#include "CarCtrl.h"

#include "Curves.h"
#include "General.h"
#include "PathFind.h"
#include "PlayerInfo.h"
#include "Vehicle.h"

#define PATH_DIRECTION_NONE 0
#define PATH_DIRECTION_STRAIGHT 1
#define PATH_DIRECTION_RIGHT 2
#define PATH_DIRECTION_LEFT 4

#define ATTEMPTS_TO_FIND_NEXT_NODE 15

bool CCarCtrl::PickNextNodeAccordingStrategy(CVehicle* pVehicle)
{
	switch (pVehicle->AutoPilot.m_nCarMission){
	case MISSION_RAMPLAYER_FARAWAY:
	case MISSION_BLOCKPLAYER_FARAWAY:
		PickNextNodeToChaseCar(pVehicle,
			FindPlayerCoors().x,
			FindPlayerCoors().y,
#ifdef FIX_PATHFIND_BUG
			FindPlayerCoors().z,
#endif
			FindPlayerVehicle());
		return false;
	case MISSION_GOTOCOORDS:
	case MISSION_GOTOCOORDS_ACCURATE:
		return PickNextNodeToFollowPath(pVehicle);
	case MISSION_RAMCAR_FARAWAY:
	case MISSION_BLOCKCAR_FARAWAY:
		PickNextNodeToChaseCar(pVehicle,
			pVehicle->AutoPilot.m_pTargetCar->GetPosition().x,
			pVehicle->AutoPilot.m_pTargetCar->GetPosition().y,
#ifdef FIX_PATHFIND_BUG
			pVehicle->AutoPilot.m_pTargetCar->GetPosition().z,
#endif
			pVehicle->AutoPilot.m_pTargetCar);
		return false;
	default:
		PickNextNodeRandomly(pVehicle);
		return false;
	}
}

static bool
IsNodeUsableForCar(CPathNode* pNextPathNode, CPathNode* pPrevPathNode, CVehicle* pVehicle, bool goingAgainstOneWayRoad)
{
	return (!pNextPathNode->bDeadEnd || pPrevPathNode->bDeadEnd) &&
		(!pNextPathNode->bDisabled || pPrevPathNode->bDisabled) &&
		(!pNextPathNode->bBetweenLevels || pPrevPathNode->bBetweenLevels || !pVehicle->AutoPilot.m_bStayInCurrentLevel) &&
		!goingAgainstOneWayRoad;
}

static bool
IsNodeOpenForCar(CPathNode* pNextPathNode, CPathNode* pPrevPathNode, CVehicle* pVehicle, bool goingAgainstOneWayRoad)
{
	return (!pNextPathNode->bDisabled || pPrevPathNode->bDisabled) &&
		(!pNextPathNode->bBetweenLevels || pPrevPathNode->bBetweenLevels || !pVehicle->AutoPilot.m_bStayInCurrentLevel) &&
		!goingAgainstOneWayRoad;
}

static bool
IsNodeEnabledForCar(CPathNode* pNextPathNode, CPathNode* pPrevPathNode, CVehicle* pVehicle)
{
	return (!pNextPathNode->bDisabled || pPrevPathNode->bDisabled) &&
		(!pNextPathNode->bBetweenLevels || pPrevPathNode->bBetweenLevels || !pVehicle->AutoPilot.m_bStayInCurrentLevel);
}

static void
AdvanceRouteNode(CVehicle* pVehicle)
{
	pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_nNextRouteNode;
}

static bool
IsAgainstOneWayRoad(CCarPathLink* pNextLink, int32 curNode)
{
	return pNextLink->pathNodeIndex == curNode ? pNextLink->numRightLanes == 0 : pNextLink->numLeftLanes == 0;
}

static CCarPathLink*
GetConnectedCarLink(CPathNode* pPathNode, int32 link)
{
	return &ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[link + pPathNode->firstLink]];
}

static void
PickFirstOpenNode(CVehicle* pVehicle, int32 prevNode, int32 curNode, int16& nextLink)
{
	CPathNode* pPrevPathNode = &ThePaths.m_pathNodes[prevNode];
	CPathNode* pCurPathNode = &ThePaths.m_pathNodes[curNode];
	/* If we failed again, remove no U-turn limitation and remove randomness */
	for (nextLink = 0; nextLink < pCurPathNode->numLinks; nextLink++) {
		pVehicle->AutoPilot.m_nNextRouteNode = ThePaths.ConnectedNode(nextLink + pCurPathNode->firstLink);
		CCarPathLink* pNextLink = GetConnectedCarLink(pCurPathNode, nextLink);
		bool goingAgainstOneWayRoad = IsAgainstOneWayRoad(pNextLink, curNode);
		if (!goingAgainstOneWayRoad) {
			CPathNode* pNextPathNode = &ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode];
			if (IsNodeEnabledForCar(pNextPathNode, pPrevPathNode, pVehicle))
				/* Nice way to exit loop but this will fail because this is used for indexing! */
				nextLink = 1000;
		}
	}
	if (nextLink < 999)
		/* If everything else failed, turn vehicle around */
		pVehicle->AutoPilot.m_nNextRouteNode = prevNode;
}

static bool
IsStraightAllowed(uint8 lanesOnCurrentPath, uint8 allowedDirections)
{
	return lanesOnCurrentPath < 3 || allowedDirections == PATH_DIRECTION_NONE;
}

static uint8
FindAllowedDirections(uint8 nextLane, uint8 lanesOnCurrentPath)
{
	uint8 allowedDirections = PATH_DIRECTION_NONE;
	if (nextLane == 0)
		/* We are always allowed to turn left from  leftmost lane */
		allowedDirections |= PATH_DIRECTION_LEFT;
	if (nextLane == lanesOnCurrentPath - 1)
		/* We are always allowed to turn right from rightmost lane */
		allowedDirections |= PATH_DIRECTION_RIGHT;
	if (IsStraightAllowed(lanesOnCurrentPath, allowedDirections))
		/* We are always allowed to go straight on one/two-laned road */
		/* or if we are in one of middle lanes of the road */
		allowedDirections |= PATH_DIRECTION_STRAIGHT;
	return allowedDirections;
}

static int8
SetNextDirectionAndCountLanes(CVehicle* pVehicle, CCarPathLink* pNextLink, int32 curNode)
{
	if (curNode >= pVehicle->AutoPilot.m_nNextRouteNode){
		pVehicle->AutoPilot.m_nNextDirection = 1;
		return pNextLink->numLeftLanes;
	}
	pVehicle->AutoPilot.m_nNextDirection = -1;
	return pNextLink->numRightLanes;
}

static void
SwitchToRandomLane(CVehicle* pVehicle)
{
	if (CGeneral::GetRandomTrueFalse())
		pVehicle->AutoPilot.m_nNextLane += 1;
	else
		pVehicle->AutoPilot.m_nNextLane -= 1;
}

static void
LimitNextLane(CVehicle* pVehicle, int8 lanesOnNextNode)
{
	pVehicle->AutoPilot.m_nNextLane = Min(lanesOnNextNode - 1, pVehicle->AutoPilot.m_nNextLane);
	pVehicle->AutoPilot.m_nNextLane = Max(0, pVehicle->AutoPilot.m_nNextLane);
}

static void
ChooseNextLane(CVehicle* pVehicle, int8 lanesOnNextNode, CPathNode* pCurPathNode, CPathNode* pNextPathNode)
{
	if (lanesOnNextNode >= 0){
		if ((CGeneral::GetRandomNumber() & 0x600) == 0){
			/* 25% chance vehicle will try to switch lane */
			CVector2D dist = pNextPathNode->GetPosition() - pCurPathNode->GetPosition();
			if (dist.MagnitudeSqr() >= SQR(14.0f)){
				SwitchToRandomLane(pVehicle);
			}
		}
		LimitNextLane(pVehicle, lanesOnNextNode);
	}else{
		pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane;
	}
	if (pVehicle->AutoPilot.m_bStayInFastLane)
		pVehicle->AutoPilot.m_nNextLane = 0;
}

static void
AdvanceToNextLink(CVehicle* pVehicle)
{
	pVehicle->AutoPilot.m_nTimeEnteredCurve += pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve;
	pVehicle->AutoPilot.m_nPreviousPathNodeInfo = pVehicle->AutoPilot.m_nCurrentPathNodeInfo;
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = pVehicle->AutoPilot.m_nNextPathNodeInfo;
	pVehicle->AutoPilot.m_nPreviousDirection = pVehicle->AutoPilot.m_nCurrentDirection;
	pVehicle->AutoPilot.m_nCurrentDirection = pVehicle->AutoPilot.m_nNextDirection;
	pVehicle->AutoPilot.m_nCurrentLane = pVehicle->AutoPilot.m_nNextLane;
}

static bool
HasPickedOtherNode(int attempt, CVehicle *pVehicle, int32 prevNode)
{
	return attempt != 0 && pVehicle->AutoPilot.m_nNextRouteNode != prevNode;
}

static int
PickRandomOpenNode(CVehicle* pVehicle, int32 prevNode, int32 curNode, int16& nextLink)
{
	CPathNode* pPrevPathNode = &ThePaths.m_pathNodes[prevNode];
	CPathNode* pCurPathNode = &ThePaths.m_pathNodes[curNode];
	bool goingAgainstOneWayRoad;
	int attempt;
	/* If we failed 15 times, then remove dead end and current lane limitations */
	for (attempt = 0; attempt < ATTEMPTS_TO_FIND_NEXT_NODE; attempt++) {
		if (HasPickedOtherNode(attempt, pVehicle, prevNode) &&
		  IsNodeOpenForCar(&ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode], pPrevPathNode, pVehicle, goingAgainstOneWayRoad))
			break;
		nextLink = CGeneral::GetRandomNumber() % pCurPathNode->numLinks;
		pVehicle->AutoPilot.m_nNextRouteNode = ThePaths.ConnectedNode(nextLink + pCurPathNode->firstLink);
		CCarPathLink* pNextLink = GetConnectedCarLink(pCurPathNode, nextLink);
		goingAgainstOneWayRoad = IsAgainstOneWayRoad(pNextLink, curNode);
	}
	return attempt;
}

static void
SetTimeToSpendOnCurve(CVehicle* pVehicle, CCarPathLink* pCurLink, CCarPathLink* pNextLink)
{
	float currentPathLinkForwardX = pVehicle->AutoPilot.m_nCurrentDirection * pCurLink->GetDirX();
	float nextPathLinkForwardX = pVehicle->AutoPilot.m_nNextDirection * pNextLink->GetDirX();
#ifdef FIX_BUGS
	float currentPathLinkForwardY = pVehicle->AutoPilot.m_nCurrentDirection * pCurLink->GetDirY();
	float nextPathLinkForwardY = pVehicle->AutoPilot.m_nNextDirection * pNextLink->GetDirY();
#endif
	CVector positionOnCurrentLinkIncludingLane(
		pCurLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurLink->OneWayLaneOffset()) * LANE_WIDTH)
#ifdef FIX_BUGS
		* currentPathLinkForwardY
#endif
		,pCurLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardX,
		0.0f);
	CVector positionOnNextLinkIncludingLane(
		pNextLink->GetX() + ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH)
#ifdef FIX_BUGS
		* nextPathLinkForwardY
#endif
		,pNextLink->GetY() - ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardX,
		0.0f);
	float directionCurrentLinkX = pCurLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionCurrentLinkY = pCurLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionNextLinkX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
	float directionNextLinkY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	/* We want to make a path between two links that may not have the same forward directions a curve. */
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CCurves::CalcSpeedScaleFactor(
		&positionOnCurrentLinkIncludingLane,
		&positionOnNextLinkIncludingLane,
		CVector2D(directionCurrentLinkX, directionCurrentLinkY),
		CVector2D(directionNextLinkX, directionNextLinkY)
	) * (1000.0f / pVehicle->AutoPilot.m_fMaxTrafficSpeed);
	if (pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve < 10)
		/* Oh hey there Obbe */
		printf("fout\n");
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = Max(10, pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve);
}

static bool
IsPickedNodeUsable(CVehicle* pVehicle, int32 prevNode, bool goingAgainstOneWayRoad)
{
	return pVehicle->AutoPilot.m_nNextRouteNode != prevNode &&
		IsNodeUsableForCar(&ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode], &ThePaths.m_pathNodes[prevNode], pVehicle, goingAgainstOneWayRoad);
}

static void
PickOpenNode(CVehicle* pVehicle, int32 prevNode, int32 curNode, int16& nextLink)
{
	int attempt = PickRandomOpenNode(pVehicle, prevNode, curNode, nextLink);
	if (attempt >= ATTEMPTS_TO_FIND_NEXT_NODE)
		PickFirstOpenNode(pVehicle, prevNode, curNode, nextLink);
}

static void
SwitchToRealPhysicsToTurnAround(CVehicle* pVehicle, int32 prevNode)
{
	if (prevNode == pVehicle->AutoPilot.m_nNextRouteNode){
		/* We can no longer shift vehicle without physics if we have to turn it around. */
		pVehicle->SetStatus(STATUS_PHYSICS);
		CCarCtrl::SwitchVehicleToRealPhysics(pVehicle);
	}
}

static bool
IsPickedDirectionAllowed(int attempt, const uint8 &direction, uint8 allowedDirections)
{
	return attempt != 0 && (direction & allowedDirections);
}

void CCarCtrl::PickNextNodeRandomly(CVehicle* pVehicle)
{
	int32 prevNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	int32 curNode = pVehicle->AutoPilot.m_nNextRouteNode;
	uint8 totalLinks = ThePaths.m_pathNodes[curNode].numLinks;
	CCarPathLink* pCurLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
#ifdef FIX_BUGS
	uint8 lanesOnCurrentPath = pCurLink->pathNodeIndex == curNode ?
		pCurLink->numLeftLanes : pCurLink->numRightLanes;
#else
	uint8 lanesOnCurrentPath = pCurLink->pathNodeIndex == curNode ?
		pCurLink->numRightLanes : pCurLink->numLeftLanes;
#endif
	uint8 allowedDirections = FindAllowedDirections(pVehicle->AutoPilot.m_nNextLane, lanesOnCurrentPath);
	int attempt;
	AdvanceRouteNode(pVehicle);
	CPathNode* pCurPathNode = &ThePaths.m_pathNodes[curNode];
	int16 nextLink;
	CCarPathLink* pNextLink;
	CPathNode* pNextPathNode;
	bool goingAgainstOneWayRoad;
	uint8 direction;
	for(attempt = 0; attempt < ATTEMPTS_TO_FIND_NEXT_NODE; attempt++){
		if (IsPickedDirectionAllowed(attempt, direction, allowedDirections) && IsPickedNodeUsable(pVehicle, prevNode, goingAgainstOneWayRoad))
			break;
		nextLink = CGeneral::GetRandomNumber() % totalLinks;
		pVehicle->AutoPilot.m_nNextRouteNode = ThePaths.ConnectedNode(nextLink + pCurPathNode->firstLink);
		direction = FindPathDirection(prevNode, curNode, pVehicle->AutoPilot.m_nNextRouteNode);
		pNextLink = GetConnectedCarLink(pCurPathNode, nextLink);
		goingAgainstOneWayRoad = IsAgainstOneWayRoad(pNextLink, curNode);
	}
	if (attempt >= ATTEMPTS_TO_FIND_NEXT_NODE)
		PickOpenNode(pVehicle, prevNode, curNode, nextLink);
	pNextPathNode = &ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode];
	pNextLink = GetConnectedCarLink(pCurPathNode, nextLink);
	SwitchToRealPhysicsToTurnAround(pVehicle, prevNode);
	AdvanceToNextLink(pVehicle);
	pVehicle->AutoPilot.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[nextLink + pCurPathNode->firstLink];
	int8 lanesOnNextNode = SetNextDirectionAndCountLanes(pVehicle, pNextLink, curNode);
	ChooseNextLane(pVehicle, lanesOnNextNode, pCurPathNode, pNextPathNode);
	SetTimeToSpendOnCurve(pVehicle, pCurLink, pNextLink);
}

uint8 CCarCtrl::FindPathDirection(int32 prevNode, int32 curNode, int32 nextNode)
{
	CVector2D prevToCur = ThePaths.m_pathNodes[curNode].GetPosition() - ThePaths.m_pathNodes[prevNode].GetPosition();
	CVector2D curToNext = ThePaths.m_pathNodes[nextNode].GetPosition() - ThePaths.m_pathNodes[curNode].GetPosition();
	float distPrevToCur = prevToCur.Magnitude();
	if (distPrevToCur == 0.0f)
		return PATH_DIRECTION_NONE;
	/* We are trying to determine angle between prevToCur and curToNext. */
	/* To find it, we consider a to be an angle between y axis and prevToCur */
	/* and b to be an angle between x axis and curToNext */
	/* Then the angle we are looking for is (pi/2 + a + b). */
	float sin_a = prevToCur.x / distPrevToCur;
	float cos_a = prevToCur.y / distPrevToCur;
	float distCurToNext = curToNext.Magnitude();
	if (distCurToNext == 0.0f)
		return PATH_DIRECTION_NONE;
	float sin_b = curToNext.y / distCurToNext;
	float cos_b = curToNext.x / distCurToNext;
	/* sin(a) * sin(b) - cos(a) * cos(b) = -cos(a+b) = sin(pi/2+a+b) */
	float sin_direction = sin_a * sin_b - cos_a * cos_b;
	if (sin_direction > 0.77f) /* Roughly between -50 and -130 degrees */
		return PATH_DIRECTION_LEFT;
	if (sin_direction < -0.77f) /* Roughly between 50 and 130 degrees */
		return PATH_DIRECTION_RIGHT;
	return PATH_DIRECTION_STRAIGHT;
}

static bool
IsNotChasingFromFarAway(CVehicle* pVehicle)
{
	return pVehicle->AutoPilot.m_nCarMission != MISSION_RAMPLAYER_FARAWAY &&
		pVehicle->AutoPilot.m_nCarMission != MISSION_BLOCKPLAYER_FARAWAY &&
		pVehicle->AutoPilot.m_nCarMission != MISSION_RAMCAR_FARAWAY &&
		pVehicle->AutoPilot.m_nCarMission != MISSION_BLOCKCAR_FARAWAY;
}

static int
FindClosestNodeOnRoad(CVehicle* pTarget)
{
	CTreadable* pCurrentMapObject = (CTreadable*)pTarget->m_pCurGroundEntity;
	int closestNode = -1;
	float minDist = 100000.0f;
	for (int i = 0; i < 12; i++){
		int node = pCurrentMapObject->m_nodeIndices[0][i];
		if (node < 0)
			break;
		float dist = (ThePaths.m_pathNodes[node].GetPosition() - pTarget->GetPosition()).Magnitude();
		if (dist < minDist){
			minDist = dist;
			closestNode = node;
		}
	}
	return closestNode;
}

static void
SetTimeToSpendOnNextCurve(CVehicle* pVehicle, CCarPathLink* pCurLink, CCarPathLink* pNextLink)
{
	float currentPathLinkForwardX = pVehicle->AutoPilot.m_nCurrentDirection * pCurLink->GetDirX();
	float currentPathLinkForwardY = pVehicle->AutoPilot.m_nCurrentDirection * pCurLink->GetDirY();
	float nextPathLinkForwardX = pVehicle->AutoPilot.m_nNextDirection * pNextLink->GetDirX();
	float nextPathLinkForwardY = pVehicle->AutoPilot.m_nNextDirection * pNextLink->GetDirY();
	CVector positionOnCurrentLinkIncludingLane(
		pCurLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardY,
		pCurLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardX,
		0.0f);
	CVector positionOnNextLinkIncludingLane(
		pNextLink->GetX() + ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardY,
		pNextLink->GetY() - ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardX,
		0.0f);
	float directionCurrentLinkX = pCurLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionCurrentLinkY = pCurLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionNextLinkX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
	float directionNextLinkY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	/* We want to make a path between two links that may not have the same forward directions a curve. */
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CCurves::CalcSpeedScaleFactor(
		&positionOnCurrentLinkIncludingLane,
		&positionOnNextLinkIncludingLane,
		CVector2D(directionCurrentLinkX, directionCurrentLinkY),
		CVector2D(directionNextLinkX, directionNextLinkY)
	) * (1000.0f / pVehicle->AutoPilot.m_fMaxTrafficSpeed);
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = Max(10, pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve);
}

static bool
IsOnTreadableWithNodes(CVehicle *pTarget)
{
	return pTarget && pTarget->m_pCurGroundEntity &&
		pTarget->m_pCurGroundEntity->IsBuilding() &&
		((CBuilding*)pTarget->m_pCurGroundEntity)->GetIsATreadable() &&
		((CTreadable*)pTarget->m_pCurGroundEntity)->m_nodeIndices[0][0] >= 0;
}

static void
SwitchLaneByChance(CVehicle *pVehicle)
{
	/* 25% chance vehicle will try to switch lane */
	/* No lane switching if following car from far away */
	/* ...although it's always one of those. */
	if ((CGeneral::GetRandomNumber() & 0x600) == 0 &&
	  IsNotChasingFromFarAway(pVehicle)){
		SwitchToRandomLane(pVehicle);
	}
}

static int
FindLinkBetweenNodes(CPathNode *pCurNode, int node)
{
	int nextLink = 0;
	for (int i = pCurNode->firstLink; ThePaths.ConnectedNode(i) != node; i++, nextLink++)
		;
	return nextLink;
}

static float
FindAngleChangeToNode(CPathNode* pCurNode, int node, float currentAngle)
{
	CPathNode* pTestNode = &ThePaths.m_pathNodes[node];
	float angle = CGeneral::GetATanOfXY(pTestNode->GetX() - pCurNode->GetX(), pTestNode->GetY() - pCurNode->GetY());
	angle = CCarCtrl::LimitRadianAngle(angle - currentAngle);
	return ABS(angle);
}

static int
FindNodeWithLowestAngleChange(CPathNode* pCurNode, int prevNode, float currentAngle, int& nextLink)
{
	int newNextNode;

	nextLink = 0;
	float lowestAngleChange = 10.0f;
	int numLinks = pCurNode->numLinks;
	newNextNode = 0;
	for (int i = 0; i < numLinks; i++){
		int conNode = ThePaths.ConnectedNode(i + pCurNode->firstLink);
		if (conNode == prevNode && i > 1)
			continue;
		float angle = FindAngleChangeToNode(pCurNode, conNode, currentAngle);
		if (angle < lowestAngleChange){
			lowestAngleChange = angle;
			newNextNode = conNode;
			nextLink = i;
		}
	}
	return newNextNode;
}

#ifdef FIX_PATHFIND_BUG
void CCarCtrl::PickNextNodeToChaseCar(CVehicle* pVehicle, float targetX, float targetY, float targetZ, CVehicle* pTarget)
#else
void CCarCtrl::PickNextNodeToChaseCar(CVehicle* pVehicle, float targetX, float targetY, CVehicle* pTarget)
#endif
{
	int prevNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	int curNode = pVehicle->AutoPilot.m_nNextRouteNode;
	CPathNode* pPrevNode = &ThePaths.m_pathNodes[prevNode];
	CPathNode* pCurNode = &ThePaths.m_pathNodes[curNode];
	CPathNode* pTargetNode;
	int16 numNodes;
	float distanceToTargetNode;
	if (IsOnTreadableWithNodes(pTarget)){
		int closestNode = FindClosestNodeOnRoad(pTarget);
		ThePaths.DoPathSearch({ 0, pCurNode->GetPosition(), curNode,
#ifdef FIX_PATHFIND_BUG
			CVector(targetX, targetY, targetZ),
#else
			CVector(targetX, targetY, 0.0f),
#endif
			&pTargetNode, &numNodes, 1 }, pVehicle, { &distanceToTargetNode, 999999.9f, closestNode });
	}else
	{

		ThePaths.DoPathSearch({ 0, pCurNode->GetPosition(), curNode,
#ifdef FIX_PATHFIND_BUG
			CVector(targetX, targetY, targetZ),
#else
			CVector(targetX, targetY, 0.0f),
#endif
			&pTargetNode, &numNodes, 1 }, pVehicle, { &distanceToTargetNode, 999999.9f, -1 });
	}

	int newNextNode;
	int nextLink;
	if (numNodes != 1 || pTargetNode == pCurNode){
		float currentAngle = CGeneral::GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y);
		newNextNode = FindNodeWithLowestAngleChange(pCurNode, prevNode, currentAngle, nextLink);
	}else{
		newNextNode = pTargetNode - ThePaths.m_pathNodes;
		nextLink = FindLinkBetweenNodes(pCurNode, newNextNode);
	}
	CPathNode* pNextPathNode = &ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode];
	CCarPathLink* pNextLink = GetConnectedCarLink(pCurNode, nextLink);
	CCarPathLink* pCurLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
	AdvanceRouteNode(pVehicle);
	pVehicle->AutoPilot.m_nNextRouteNode = newNextNode;
	AdvanceToNextLink(pVehicle);
	pVehicle->AutoPilot.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink];
	int8 lanesOnNextNode = SetNextDirectionAndCountLanes(pVehicle, pNextLink, curNode);
	if (lanesOnNextNode >= 0) {
		CVector2D dist = pNextPathNode->GetPosition() - pCurNode->GetPosition();
		if (dist.MagnitudeSqr() >= SQR(7.0f)){
			SwitchLaneByChance(pVehicle);
		}
		LimitNextLane(pVehicle, lanesOnNextNode);
	}
	else {
		pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane;
	}
	if (pVehicle->AutoPilot.m_bStayInFastLane)
		pVehicle->AutoPilot.m_nNextLane = 0;
	SetTimeToSpendOnNextCurve(pVehicle, pCurLink, pNextLink);
}

static int
FindLinkToNode(CPathNode *pCurNode, CVehicle *pVehicle)
{
	int nextLink = 0;
	for (int i = pCurNode->firstLink; ThePaths.ConnectedNode(i) != pVehicle->AutoPilot.m_nNextRouteNode; i++, nextLink++)
		;
	return nextLink;
}

static bool
FailsToFindRoute(CVehicle* pVehicle, int curNode)
{
	if (pVehicle->AutoPilot.m_nPathFindNodesCount == 0){
		ThePaths.DoPathSearch({ 0, pVehicle->GetPosition(), curNode,
			pVehicle->AutoPilot.m_vecDestinationCoors, pVehicle->AutoPilot.m_aPathFindNodesInfo,
			&pVehicle->AutoPilot.m_nPathFindNodesCount, NUM_PATH_NODES_IN_AUTOPILOT },
			pVehicle, { nil, 999999.9f, -1 });
		if (pVehicle->AutoPilot.m_nPathFindNodesCount < 1)
			return true;
	}
	return false;
}

bool CCarCtrl::PickNextNodeToFollowPath(CVehicle* pVehicle)
{
	int curNode = pVehicle->AutoPilot.m_nNextRouteNode;
	CPathNode* pCurNode = &ThePaths.m_pathNodes[curNode];
	if (FailsToFindRoute(pVehicle, curNode))
		return true;
	CPathNode* pNextPathNode = &ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode];
	CCarPathLink* pCurLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
	AdvanceRouteNode(pVehicle);
	pVehicle->AutoPilot.m_nNextRouteNode = pVehicle->AutoPilot.m_aPathFindNodesInfo[0] - ThePaths.m_pathNodes;
	pVehicle->AutoPilot.RemoveOnePathNode();
	AdvanceToNextLink(pVehicle);
	int nextLink = FindLinkToNode(pCurNode, pVehicle);
	CCarPathLink* pNextLink = GetConnectedCarLink(pCurNode, nextLink);
	pVehicle->AutoPilot.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink];
	int8 lanesOnNextNode = SetNextDirectionAndCountLanes(pVehicle, pNextLink, curNode);
	float currentPathLinkForwardX = pVehicle->AutoPilot.m_nCurrentDirection * pCurLink->GetDirX();
	float currentPathLinkForwardY = pVehicle->AutoPilot.m_nCurrentDirection * pCurLink->GetDirY();
	float nextPathLinkForwardX = pVehicle->AutoPilot.m_nNextDirection * pNextLink->GetDirX();
	float nextPathLinkForwardY = pVehicle->AutoPilot.m_nNextDirection * pNextLink->GetDirY();
	if (lanesOnNextNode >= 0) {
		CVector2D dist = pNextPathNode->GetPosition() - pCurNode->GetPosition();
		if (dist.MagnitudeSqr() >= SQR(7.0f) && (CGeneral::GetRandomNumber() & 0x600) == 0) {
			if (CGeneral::GetRandomTrueFalse())
				pVehicle->AutoPilot.m_nNextLane += 1;
			else
				pVehicle->AutoPilot.m_nNextLane -= 1;
		}
		LimitNextLane(pVehicle, lanesOnNextNode);
	}
	else {
		pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane;
	}
	if (pVehicle->AutoPilot.m_bStayInFastLane)
		pVehicle->AutoPilot.m_nNextLane = 0;
	CVector positionOnCurrentLinkIncludingLane(
		pCurLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardY,
		pCurLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardX,
		0.0f);
	CVector positionOnNextLinkIncludingLane(
		pNextLink->GetX() + ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardY,
		pNextLink->GetY() - ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardX,
		0.0f);
	float directionCurrentLinkX = pCurLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionCurrentLinkY = pCurLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionNextLinkX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
	float directionNextLinkY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	/* We want to make a path between two links that may not have the same forward directions a curve. */
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CCurves::CalcSpeedScaleFactor(
		&positionOnCurrentLinkIncludingLane,
		&positionOnNextLinkIncludingLane,
		CVector2D(directionCurrentLinkX, directionCurrentLinkY),
		CVector2D(directionNextLinkX, directionNextLinkY)
	) * (1000.0f / pVehicle->AutoPilot.m_fMaxTrafficSpeed);
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = Max(10, pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve);
	return false;
}

static bool
HasNoDirection(const CVector2D& forward)
{
	return forward.x == 0.0f && forward.y == 0.0f;
}

static int
FindClosestConnectedNode(CPathNode* pNode)
{
	int prevNodeId = -1;
	float minDistance = 999999.9f;
	for (int i = 0; i < pNode->numLinks; i++){
		int candidateId = ThePaths.ConnectedNode(i + pNode->firstLink);
		CPathNode* pCandidateNode = &ThePaths.m_pathNodes[candidateId];
		float distance = (pCandidateNode->GetPosition() - pNode->GetPosition()).Magnitude2D();
		if (distance < minDistance){
			minDistance = distance;
			prevNodeId = candidateId;
		}
	}
	return prevNodeId;
}

void CCarCtrl::JoinCarWithRoadSystem(CVehicle* pVehicle)
{
	pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_nNextRouteNode = 0;
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = pVehicle->AutoPilot.m_nPreviousPathNodeInfo = pVehicle->AutoPilot.m_nNextPathNodeInfo = 0;
	int nodeId = ThePaths.FindNodeClosestToCoorsFavourDirection(pVehicle->GetPosition(), 0, pVehicle->GetForward().x, pVehicle->GetForward().y);
	CPathNode* pNode = &ThePaths.m_pathNodes[nodeId];
	int prevNodeId = FindClosestConnectedNode(pNode);
	if (prevNodeId < 0)
		return;
	CVector2D forward = pVehicle->GetForward();
	CPathNode* pPrevNode = &ThePaths.m_pathNodes[prevNodeId];
	if (HasNoDirection(forward))
		forward.x = 1.0f;
	if (DotProduct2D(pNode->GetPosition() - pPrevNode->GetPosition(), forward) < 0.0f){
		int tmp;
		tmp = prevNodeId;
		prevNodeId = nodeId;
		nodeId = tmp;
	}
	pVehicle->AutoPilot.m_nPrevRouteNode = 0;
	pVehicle->AutoPilot.m_nCurrentRouteNode = prevNodeId;
	pVehicle->AutoPilot.m_nNextRouteNode = nodeId;
	pVehicle->AutoPilot.m_nPathFindNodesCount = 0;
	FindLinksToGoWithTheseNodes(pVehicle);
	pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane = 0;
}

bool CCarCtrl::JoinCarWithRoadSystemGotoCoors(CVehicle* pVehicle, CVector vecTarget, bool isProperNow)
{
	pVehicle->AutoPilot.m_vecDestinationCoors = vecTarget;
	ThePaths.DoPathSearch({ 0, pVehicle->GetPosition(), -1, vecTarget, pVehicle->AutoPilot.m_aPathFindNodesInfo,
		&pVehicle->AutoPilot.m_nPathFindNodesCount, NUM_PATH_NODES_IN_AUTOPILOT }, pVehicle, { nil, 999999.9f, -1 });
	ThePaths.RemoveBadStartNode(pVehicle->GetPosition(),
		pVehicle->AutoPilot.m_aPathFindNodesInfo, &pVehicle->AutoPilot.m_nPathFindNodesCount);
	if (pVehicle->AutoPilot.m_nPathFindNodesCount < 2){
		pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_nNextRouteNode = 0;
		return true;
	}
	pVehicle->AutoPilot.m_nPrevRouteNode = 0;
	pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_aPathFindNodesInfo[0] - ThePaths.m_pathNodes;
	pVehicle->AutoPilot.RemoveOnePathNode();
	pVehicle->AutoPilot.m_nNextRouteNode = pVehicle->AutoPilot.m_aPathFindNodesInfo[0] - ThePaths.m_pathNodes;
	pVehicle->AutoPilot.RemoveOnePathNode();
	FindLinksToGoWithTheseNodes(pVehicle);
	pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane = 0;
	return false;
}

static int
PickRandomLinkToComeFrom(CPathNode* pCurNode, int nextConnection, int& curConnection)
{
	if (pCurNode->numLinks == 1) {
		curConnection = ThePaths.m_carPathConnections[pCurNode->firstLink];
		return 0;
	}

	int curLink;
	curConnection = nextConnection;
	while (curConnection == nextConnection){
		curLink = CGeneral::GetRandomNumber() % pCurNode->numLinks;
		curConnection = ThePaths.m_carPathConnections[curLink + pCurNode->firstLink];
	}
	return curLink;
}

void CCarCtrl::FindLinksToGoWithTheseNodes(CVehicle* pVehicle)
{
	int nextLink;
	CPathNode* pCurNode = &ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode];
	for (nextLink = 0; nextLink < 12; nextLink++)
		if (ThePaths.ConnectedNode(nextLink + pCurNode->firstLink) == pVehicle->AutoPilot.m_nNextRouteNode)
			break;
	pVehicle->AutoPilot.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink];
	pVehicle->AutoPilot.m_nNextDirection = (pVehicle->AutoPilot.m_nCurrentRouteNode >= pVehicle->AutoPilot.m_nNextRouteNode) ? 1 : -1;
	int curConnection;
	int curLink = PickRandomLinkToComeFrom(pCurNode, pVehicle->AutoPilot.m_nNextPathNodeInfo, curConnection);
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = curConnection;
	pVehicle->AutoPilot.m_nCurrentDirection = (ThePaths.ConnectedNode(curLink + pCurNode->firstLink) >= pVehicle->AutoPilot.m_nCurrentRouteNode) ? 1 : -1;
}
