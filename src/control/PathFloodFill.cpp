#include "common.h"
#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "PathFind.h"

/* String together connected nodes in a list by a flood fill algorithm */
static void
AddNodeToGroup(CPathFind *paths, int l, uint16 n, CPathNode *&node)
{
	if(paths->m_pathNodes[l].group == 0){
		paths->m_pathNodes[l].group = n;
		if(paths->m_pathNodes[l].group == 0)
			paths->m_pathNodes[l].group = INT8_MIN;
		paths->m_pathNodes[l].SetNext(node);
		node = &paths->m_pathNodes[l];
	}
}

static int
FindUnvisitedNode(CPathFind *paths, int start, int end)
{
	int i;

	for(i = start; paths->m_pathNodes[i].group && i < end; i++);
	return i;
}

static void
PrintSingleNode(CPathFind *paths, CPathNode *node, uint8 type)
{
	if(type == PATH_CAR)
		printf("Single car node: %f %f %f (%d)\n",
			node->GetX(), node->GetY(), node->GetZ(), paths->m_mapObjects[node->objectIndex]->GetModelIndex());
	else
		printf("Single ped node: %f %f %f\n",
			node->GetX(), node->GetY(), node->GetZ());
}

static void
AddNeighboursToGroup(CPathFind *paths, CPathNode *prev, uint16 n, CPathNode *&node)
{
	int i, l;

	for(i = 0; i < prev->numLinks; i++){
		l = paths->ConnectedNode(prev->firstLink + i);
		AddNodeToGroup(paths, l, n, node);
	}
}

static void
WarnOfSingleNode(CPathFind *paths, CPathNode *node, uint8 type)
{
	if(node->numLinks == 0){
		PrintSingleNode(paths, node, type);
	}
}

void
CPathFind::CountFloodFillGroups(uint8 type)
{
	int start, end;
	int i;
	uint16 n;
	CPathNode *node, *prev;

	switch(type){
	case PATH_CAR:
		start = 0;
		end = m_numCarPathNodes;
		break;
	case PATH_PED:
		start = m_numCarPathNodes;
		end = start + m_numPedPathNodes;
		break;
	}

	for(i = start; i < end; i++)
		m_pathNodes[i].group = 0;

	n = 0;
	for(;;){
		n++;
		if(n > 1500){
			i = FindUnvisitedNode(this, start, end);
			printf("NumNodes:%d Accounted for:%d\n", end - start, i - start);
		}

		// Look for unvisited node
		i = FindUnvisitedNode(this, start, end);
		if(i == end)
			break;

		node = &m_pathNodes[i];
		node->SetNext(nil);
		node->group = n;

		WarnOfSingleNode(this, node, type);

		while(node){
			prev = node;
			node = node->GetNext();
			AddNeighboursToGroup(this, prev, n, node);
		}
	}

	m_numGroups[type] = n-1;
	printf("GraphType:%d. FloodFill groups:%d\n", type, n);
}
