#include "common.h"
#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "PathFind.h"

#define MIN_PED_ROUTE_DISTANCE 23.8f

static void
AddBlockadesOfSector(CSector *pSector, CPedPathNode (*pathNodes)[40], CVector &vecSectorStartPos)
{
	CPedPath::AddBlockadeSectorList(pSector->m_lists[ENTITYLIST_VEHICLES], pathNodes, &vecSectorStartPos);
	CPedPath::AddBlockadeSectorList(pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], pathNodes, &vecSectorStartPos);
	CPedPath::AddBlockadeSectorList(pSector->m_lists[ENTITYLIST_OBJECTS], pathNodes, &vecSectorStartPos);
	CPedPath::AddBlockadeSectorList(pSector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], pathNodes, &vecSectorStartPos);
}

static void
AddBlockades(CPedPathNode (*pathNodes)[40], CVector &vecSectorStartPos, const CVector2D &vecSectorEndPos)
{
	const int32 nStartX = Max(CWorld::GetSectorIndexX(vecSectorStartPos.x), 0);
	const int32 nStartY = Max(CWorld::GetSectorIndexY(vecSectorStartPos.y), 0);
	const int32 nEndX = Min(CWorld::GetSectorIndexX(vecSectorEndPos.x), NUMSECTORS_X - 1);
	const int32 nEndY = Min(CWorld::GetSectorIndexY(vecSectorEndPos.y), NUMSECTORS_Y - 1);
	for (int32 y = nStartY; y <= nEndY; y++) {
		for (int32 x = nStartX; x <= nEndX; x++) {
			CSector *pSector = CWorld::GetSector(x, y);
			AddBlockadesOfSector(pSector, pathNodes, vecSectorStartPos);
		}
	}
}

static bool
IsTooFarForPedRoute(const CVector &vecDistance)
{
	return Abs(vecDistance.x) > MIN_PED_ROUTE_DISTANCE || Abs(vecDistance.y) > MIN_PED_ROUTE_DISTANCE || Abs(vecDistance.z) > MIN_PED_ROUTE_DISTANCE;
}

static bool
HasNodeAboveRight(const uint8 nodeIdX, const uint8 nodeIdY)
{
	return nodeIdX < 39 && nodeIdY < 39;
}

static bool
HasNodeAboveLeft(const uint8 nodeIdX, const uint8 nodeIdY)
{
	return nodeIdX > 0 && nodeIdY < 39;
}

static void
ClearPathNodes(CPedPathNode *pathNodesList)
{
	for (int32 i = 0; i < 416; i++) {
		pathNodesList[i].prev = nil;
		pathNodesList[i].next = nil;
	}
}

static bool
HasReachedStart(CPedPathNode *pPreviousNode, CPedPathNode *pStartPathNode)
{
	return pPreviousNode && pPreviousNode == pStartPathNode;
}

static void
StartPathList(CPedPathNode *pEndPathNode, CPedPathNode *pathNodesList)
{
	pEndPathNode->bBlockade = false;
	pEndPathNode->id = 0;
	pEndPathNode->prev = nil;
	pEndPathNode->next = pathNodesList;
	pathNodesList[0].prev = pEndPathNode;
}

static void
AddNodesOfColumn(CPedPathNode (*pathNodes)[40], CPedPathNode *pathNodesList, const int32 column, const uint8 nodeIdY, int32 pathNodeIndex)
{
	CPedPath::AddNodeToPathList(&pathNodes[column][nodeIdY], pathNodeIndex + 5, pathNodesList);
	if (nodeIdY > 0)
		CPedPath::AddNodeToPathList(&pathNodes[column][nodeIdY - 1], pathNodeIndex + 7, pathNodesList);
	if (nodeIdY < 39)
		CPedPath::AddNodeToPathList(&pathNodes[column][nodeIdY + 1], pathNodeIndex + 7, pathNodesList);
}

static void
AddNodesAround(CPedPathNode (*pathNodes)[40], CPedPathNode *pathNodesList, CPedPathNode *pNode, int32 pathNodeIndex)
{
	const uint8 nodeIdX = pNode->nodeIdX;
	const uint8 nodeIdY = pNode->nodeIdY;
	if (nodeIdX > 0) {
		AddNodesOfColumn(pathNodes, pathNodesList, nodeIdX - 1, nodeIdY, pathNodeIndex);
	}
	if (nodeIdX < 39) {
		AddNodesOfColumn(pathNodes, pathNodesList, nodeIdX + 1, nodeIdY, pathNodeIndex);
	}
	if (nodeIdY > 0)
		CPedPath::AddNodeToPathList(&pathNodes[nodeIdX][nodeIdY - 1], pathNodeIndex + 5, pathNodesList);
	if (nodeIdY < 39)
		CPedPath::AddNodeToPathList(&pathNodes[nodeIdX][nodeIdY + 1], pathNodeIndex + 5, pathNodesList);
}

static void
ResetNodes(CPedPathNode (*pathNodes)[40])
{
	for (int32 x = 0; x < 40; x++) {
		for (int32 y = 0; y < 40; y++) {
			pathNodes[x][y].bBlockade = false;
			pathNodes[x][y].id = INT16_MAX;
			pathNodes[x][y].nodeIdX = x;
			pathNodes[x][y].nodeIdY = y;
		}
	}
}

static bool
HasNodeBelowRight(const uint8 nodeIdX, const uint8 nodeIdY)
{
	return nodeIdX < 39 && nodeIdY > 0;
}

static bool
HasNodeBelowLeft(const uint8 nodeIdX, const uint8 nodeIdY)
{
	return nodeIdX > 0 && nodeIdY > 0;
}

static void
SetRoutePoint(CVector &point, const CVector &vecSectorStartPos, CPedPathNode *pPathNode)
{
	point = vecSectorStartPos;
	point.x += pPathNode->nodeIdX * 0.7f;
	point.y += pPathNode->nodeIdY * 0.7f;
}

static int32
SearchStart(CPedPathNode (*pathNodes)[40], CPedPathNode *pathNodesList, CPedPathNode *pStartPathNode)
{
	int32 pathNodeIndex = 0;
	CPedPathNode *pPreviousNode = nil;
	for (; pathNodeIndex < 414; pathNodeIndex++)
	{
		pPreviousNode = pathNodesList[pathNodeIndex].prev;
		while (pPreviousNode && pPreviousNode != pStartPathNode) {
			AddNodesAround(pathNodes, pathNodesList, pPreviousNode, pathNodeIndex);
			pPreviousNode = pPreviousNode->prev;
			if (!pPreviousNode)
				break;
		}

		if (HasReachedStart(pPreviousNode, pStartPathNode))
			break;
	}
	return pathNodeIndex;
}

static bool
IsReachedFromBelowLeft(CPedPathNode pathNodes[][40], uint8 nodeIdX, uint8 nodeIdY, CPedPathNode *pPathNode)
{
	return HasNodeBelowLeft(nodeIdX, nodeIdY) && pathNodes[nodeIdX - 1][nodeIdY - 1].id + 7 == pPathNode->id;
}

static void
FindDiagonalNode(CPedPathNode pathNodes[][40], uint8 nodeIdX, uint8 nodeIdY, CPedPathNode *&pPathNode)
{
	if (IsReachedFromBelowLeft(pathNodes, nodeIdX, nodeIdY, pPathNode))
		pPathNode = &pathNodes[nodeIdX - 1][nodeIdY - 1];
	else if (HasNodeAboveLeft(nodeIdX, nodeIdY) && pathNodes[nodeIdX - 1][nodeIdY + 1].id + 7 == pPathNode->id)
		pPathNode = &pathNodes[nodeIdX - 1][nodeIdY + 1];
	else if (HasNodeBelowRight(nodeIdX, nodeIdY) && pathNodes[nodeIdX + 1][nodeIdY - 1].id + 7 == pPathNode->id)
		pPathNode = &pathNodes[nodeIdX + 1][nodeIdY - 1];
	else if (HasNodeAboveRight(nodeIdX, nodeIdY) && pathNodes[nodeIdX + 1][nodeIdY + 1].id + 7 == pPathNode->id)
		pPathNode = &pathNodes[nodeIdX + 1][nodeIdY + 1];
}

static void
FindNodeInOtherRow(CPedPathNode pathNodes[][40], uint8 nodeIdX, uint8 nodeIdY, CPedPathNode *&pPathNode)
{
	if (nodeIdY > 0 && pathNodes[nodeIdX][nodeIdY - 1].id + 5 == pPathNode->id) 
		pPathNode = &pathNodes[nodeIdX][nodeIdY - 1];
	else if (nodeIdY > 39 && pathNodes[nodeIdX][nodeIdY + 1].id + 5 == pPathNode->id) 
		pPathNode = &pathNodes[nodeIdX][nodeIdY + 1];
	else
		FindDiagonalNode(pathNodes, nodeIdX, nodeIdY, pPathNode);
}

static void
FindNextNode(CPedPathNode pathNodes[][40], CPedPathNode *&pPathNode)
{
	const uint8 nodeIdX = pPathNode->nodeIdX;
	const uint8 nodeIdY = pPathNode->nodeIdY;
	if (nodeIdX > 0 && pathNodes[nodeIdX - 1][nodeIdY].id + 5 == pPathNode->id) 
		pPathNode = &pathNodes[nodeIdX - 1][nodeIdY];
	else if (nodeIdX > 39 && pathNodes[nodeIdX + 1][nodeIdY].id + 5 == pPathNode->id)
		pPathNode = &pathNodes[nodeIdX + 1][nodeIdY];
	else
		FindNodeInOtherRow(pathNodes, nodeIdX, nodeIdY, pPathNode);
}

bool 
CPedPath::CalcPedRoute(const PedRoute &route, CVector *pointPoses, int16 *pointsFound)
{
	*pointsFound = 0;
	CVector vecDistance = route.destination - route.position;
	if (IsTooFarForPedRoute(vecDistance))
		return false;
	CVector vecPos = (route.position + route.destination) * 0.5f;
	CVector vecSectorStartPos (vecPos.x - 14.0f, vecPos.y - 14.0f, vecPos.z);
	CVector2D vecSectorEndPos (vecPos.x + 28.0f, vecPos.x + 28.0f);
	const int16 nodeStartX = (route.position.x - vecSectorStartPos.x) / 0.7f;
	const int16 nodeStartY = (route.position.y - vecSectorStartPos.y) / 0.7f;
	const int16 nodeEndX = (route.destination.x - vecSectorStartPos.x) / 0.7f;
	const int16 nodeEndY = (route.destination.y - vecSectorStartPos.y) / 0.7f;
	if (nodeStartX == nodeEndX && nodeStartY == nodeEndY)
		return false;
	CPedPathNode pathNodes[40][40]; 
	CPedPathNode pathNodesList[416];
	ResetNodes(pathNodes);
	CWorld::AdvanceCurrentScanCode();
	if (route.pathType != ROUTE_NO_BLOCKADE) {
		AddBlockades(pathNodes, vecSectorStartPos, vecSectorEndPos);
	}
	ClearPathNodes(pathNodesList);
	CPedPathNode *pStartPathNode = &pathNodes[nodeStartX][nodeStartY];
	CPedPathNode *pEndPathNode = &pathNodes[nodeEndX][nodeEndY];
	StartPathList(pEndPathNode, pathNodesList);
	int32 pathNodeIndex = SearchStart(pathNodes, pathNodesList, pStartPathNode);
	if (pathNodeIndex == 414)
		return false;
	CPedPathNode *pPathNode = pStartPathNode;
	for (*pointsFound = 0; pPathNode != pEndPathNode && *pointsFound < route.maxPoints; ++ *pointsFound) {
		FindNextNode(pathNodes, pPathNode);
		SetRoutePoint(pointPoses[*pointsFound], vecSectorStartPos, pPathNode);
	}
	return true;
}


void 
CPedPath::AddNodeToPathList(CPedPathNode *pNodeToAdd, int16 id, CPedPathNode *pNodeList) 
{
	if (!pNodeToAdd->bBlockade && id < pNodeToAdd->id) {
		if (pNodeToAdd->id != INT16_MAX)
			RemoveNodeFromList(pNodeToAdd);
		AddNodeToList(pNodeToAdd, id, pNodeList);
	}
}

void 
CPedPath::RemoveNodeFromList(CPedPathNode *pNode)
{
	pNode->next->prev = pNode->prev;
	if (pNode->prev)
		pNode->prev->next = pNode->next;
}

void 
CPedPath::AddNodeToList(CPedPathNode *pNode, int16 index, CPedPathNode *pList)
{
	pNode->prev = pList[index].prev;
	pNode->next = &pList[index];
	if (pList[index].prev)
		pList[index].prev->next = pNode;
	pList[index].prev = pNode;
	pNode->id = index;
}

static bool
IsNewObstacle(CEntity *pEntity)
{
	return pEntity->m_scanCode != CWorld::GetCurrentScanCode() && pEntity->bUsesCollision;
}

void
CPedPath::AddBlockadeSectorList(CPtrList& list, CPedPathNode(*pathNodes)[40], CVector *pPosition)
{
	CPtrNode* listNode = list.first;
	while (listNode) {
		CEntity* pEntity = (CEntity*)listNode->item;
		if (IsNewObstacle(pEntity)) {
			pEntity->m_scanCode = CWorld::GetCurrentScanCode();
			AddBlockade(pEntity, pathNodes, pPosition);
		}
		listNode = listNode->next;
	}
}

static bool
MayReachArea(CVector *pPosition, const float fBoundRadius, const CVector &vecBoundCentre)
{
	return vecBoundCentre.x + fBoundRadius >= pPosition->x && 
		vecBoundCentre.y + fBoundRadius >= pPosition->y &&
		vecBoundCentre.x - fBoundRadius <= pPosition->x + 28.0f;
}

static bool
IsWithinLength(const float fBoundMinY, const float fBoundMaxY, float fDotProduct)
{
	return fBoundMaxY > fDotProduct && fBoundMinY < fDotProduct;
}

// How far the thing reaches that stands in the way
struct BlockedBox
{
	float fBoundMinY;
	float fBoundMaxY;
	float fBoundMaxX;
};

static void
BlockNodeUnderEntity(CEntity *pEntity, const CVector2D &point, const BlockedBox &box, CPedPathNode &node)
{
	if (!(box.fBoundMaxX > Abs(DotProduct2D(point, pEntity->GetMatrix().GetRight()))))
		return;

	float fDotProduct = DotProduct2D(point, pEntity->GetMatrix().GetForward());
	if (IsWithinLength(box.fBoundMinY, box.fBoundMaxY, fDotProduct))
		node.bBlockade = true;
}

void 
CPedPath::AddBlockade(CEntity *pEntity, CPedPathNode(*pathNodes)[40], CVector *pPosition)
{
	const CColBox& boundingBox = pEntity->GetColModel()->boundingBox;
	const float fBoundMaxY = boundingBox.max.y + 0.3f;
	const float fBoundMinY = boundingBox.min.y - 0.3f;
	const float fBoundMaxX = boundingBox.max.x + 0.3f;
	const float fDistanceX = pPosition->x - pEntity->GetMatrix().GetPosition().x;
	const float fDistanceY = pPosition->y - pEntity->GetMatrix().GetPosition().y;
	const float fBoundRadius = pEntity->GetBoundRadius();
	CVector vecBoundCentre = pEntity->GetBoundCentre();
	if (!(MayReachArea(pPosition, fBoundRadius, vecBoundCentre) && vecBoundCentre.y - fBoundRadius <= pPosition->y + 28.0f))
		return;

	for (int16 x = 0; x < 40; x++) {
		const float pointX = x * 0.7f + fDistanceX;
		for (int16 y = 0; y < 40; y++) {
			if (pathNodes[x][y].bBlockade)
				continue;

			const float pointY = y * 0.7f + fDistanceY;
			CVector2D point(pointX, pointY);
			BlockNodeUnderEntity(pEntity, point, { fBoundMinY, fBoundMaxY, fBoundMaxX }, pathNodes[x][y]);
		}
	}
}
