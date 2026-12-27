#include "common.h"
#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "PathFind.h"

extern bool gbShowPedPaths;
extern bool gbShowCarPaths;
extern bool gbShowCarPathsLinks;

static void
DrawCarPathLink(CPathFind *paths, const CVector &n1, const CVector &pn1, int i)
{
	CLines::RenderLineWithClipping({ n1.x, n1.y, n1.z },
		{ n1.x, n1.y, n1.z + 1.0f },
		0xFFFFFFFF, 0xFFFFFFFF);
	CLines::RenderLineWithClipping({ n1.x, n1.y, n1.z + 0.5f },
		{ n1.x+paths->m_carPathLinks[i].GetDirX(), n1.y+paths->m_carPathLinks[i].GetDirY(), n1.z + 0.5f },
		0xFFFFFFFF, 0xFFFFFFFF);

	// Draw connection to car path node
	CLines::RenderLineWithClipping({ n1.x, n1.y, n1.z },
		{ pn1.x, pn1.y, pn1.z },
		0xFF0000FF, 0xFFFFFFFF);

	// traffic light type
	uint32 col = 0xFF;
	if((paths->m_carPathLinks[i].trafficLightType&0x7F) == 1)
		col += 0xFF000000;
	if((paths->m_carPathLinks[i].trafficLightType&0x7F) == 2)
		col += 0x00FF0000;
	if(paths->m_carPathLinks[i].trafficLightType & 0x80)
		col += 0x0000FF00;
	CLines::RenderLineWithClipping({ n1.x+0.2f, n1.y, n1.z },
		{ n1.x+0.2f, n1.y, n1.z + 1.0f },
		col, col);
}

static void
AddConnectionColour(CPathFind *paths, uint32 &col, int i, int j)
{
	if(paths->ConnectionCrossesRoad(paths->m_pathNodes[i].firstLink + j))
		col += 0x00FF0000;
	if(paths->ConnectionHasTrafficLight(paths->m_pathNodes[i].firstLink + j))
		col += 0xFF000000;
}

static void
DisplayCarPaths(CPathFind *paths, const CVector &pos, float maxDist)
{
	int i, j, k;

	for(i = 0; i < paths->m_numCarPathNodes; i++){
		if((paths->m_pathNodes[i].GetPosition() - pos).MagnitudeSqr() > SQR(maxDist))
			continue;

		CVector n1 = paths->m_pathNodes[i].GetPosition();
		n1.z += 0.3f;

		// Draw node itself
		CLines::RenderLineWithClipping({ n1.x, n1.y, n1.z },
			{ n1.x, n1.y, n1.z + 1.0f },
			0xFFFFFFFF, 0xFFFFFFFF);

		for(j = 0; j < paths->m_pathNodes[i].numLinks; j++){
			k = paths->ConnectedNode(paths->m_pathNodes[i].firstLink + j);
			CVector n2 = paths->m_pathNodes[k].GetPosition();
			n2.z += 0.3f;
			// Draw links to neighbours
			CLines::RenderLineWithClipping({ n1.x, n1.y, n1.z },
				{ n2.x, n2.y, n2.z },
				0xFFFFFFFF, 0xFFFFFFFF);
		}
	}
}

static void
DisplayCarPathLinks(CPathFind *paths, const CVector &pos, float maxDist)
{
	int i, j, k;

	for(i = 0; i < paths->m_numCarPathLinks; i++){
		CVector2D n1_2d = paths->m_carPathLinks[i].GetPosition();
		if((n1_2d - pos).MagnitudeSqr() > SQR(maxDist))
			continue;

		int ni = paths->m_carPathLinks[i].pathNodeIndex;
		CVector pn1 = paths->m_pathNodes[ni].GetPosition();
		pn1.z += 0.3f;
		CVector n1(n1_2d.x, n1_2d.y, pn1.z);
		n1.z += 0.3f;

		// Draw car node itself
		DrawCarPathLink(paths, n1, pn1, i);

		for(j = 0; j < paths->m_pathNodes[ni].numLinks; j++){
			k = paths->m_carPathConnections[paths->m_pathNodes[ni].firstLink + j];
			CVector2D n2_2d = paths->m_carPathLinks[k].GetPosition();
			int nk = paths->m_carPathLinks[k].pathNodeIndex;
			CVector pn2 = paths->m_pathNodes[nk].GetPosition();
			pn2.z += 0.3f;
			CVector n2(n2_2d.x, n2_2d.y, pn2.z);
			n2.z += 0.3f;

			// Draw links to neighbours
			CLines::RenderLineWithClipping({ n1.x, n1.y, n1.z },
				{ n2.x, n2.y, n2.z },
				0xFF00FFFF, 0xFF00FFFF);
		}
	}
}

static void
DisplayPedPaths(CPathFind *paths, const CVector &pos, float maxDist)
{
	int i, j, k;

	for(i = paths->m_numCarPathNodes; i < paths->m_numPathNodes; i++){
		if((paths->m_pathNodes[i].GetPosition() - pos).MagnitudeSqr() > SQR(maxDist))
			continue;

		CVector n1 = paths->m_pathNodes[i].GetPosition();
		n1.z += 0.3f;

		// Draw node itself
		CLines::RenderLineWithClipping({ n1.x, n1.y, n1.z },
			{ n1.x, n1.y, n1.z + 1.0f },
			0xFFFFFFFF, 0xFFFFFFFF);

		for(j = 0; j < paths->m_pathNodes[i].numLinks; j++){
			k = paths->ConnectedNode(paths->m_pathNodes[i].firstLink + j);
			CVector n2 = paths->m_pathNodes[k].GetPosition();
			n2.z += 0.3f;
			// Draw links to neighbours
			CLines::RenderLineWithClipping({ n1.x, n1.y, n1.z },
				{ n2.x, n2.y, n2.z },
				0xFFFFFFFF, 0xFFFFFFFF);

			// Draw connection flags
			CVector mid = (n1+n2)/2.0f;
			uint32 col = 0xFF;
			AddConnectionColour(paths, col, i, j);
			CLines::RenderLineWithClipping({ mid.x, mid.y, mid.z },
				{ mid.x, mid.y, mid.z + 1.0f },
				col, col);
		}
	}
}

void
CPathFind::DisplayPathData(void)
{
	// Not the function from mobile but my own!

	// Draw 50 units around camera
	CVector pos = TheCamera.GetPosition();
	const float maxDist = 50.0f;

	// Render car path nodes
	if(gbShowCarPaths)
		DisplayCarPaths(this, pos, maxDist);

	// Render car path nodes
	if(gbShowCarPathsLinks)
		DisplayCarPathLinks(this, pos, maxDist);

	// Render ped path nodes
	if(gbShowPedPaths)
		DisplayPedPaths(this, pos, maxDist);
}
