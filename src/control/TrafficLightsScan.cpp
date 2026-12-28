#include "common.h"

#include "Camera.h"
#include "Clock.h"
#include "Coronas.h"
#include "General.h"
#include "PathFind.h"
#include "PointLights.h"
#include "Shadows.h"
#include "SpecialFX.h"
#include "Timecycle.h"
#include "Timer.h"
#include "TrafficLights.h"
#include "Vehicle.h"
#include "Weather.h"
#include "World.h"

// TODO: figure out the meaning of this
enum { SOME_FLAG = 0x80 };

static void
StoreNodeOfLink(int j, int &n1, int &n2)
{
	if(n1 == -1)
		n1 = j;
	else
		n2 = j;
}

static void
FindNodesOfLink(int i, int &n1, int &n2)
{
	int j, l;

	for(j = 0; j < ThePaths.m_numPathNodes; j++)
		for(l = 0; l < ThePaths.m_pathNodes[j].numLinks; l++)
			if(ThePaths.m_carPathConnections[ThePaths.m_pathNodes[j].firstLink + l] == i){
				StoreNodeOfLink(j, n1, n2);
			}
}

static void
MarkLightDirection(int i)
{
	int n1 = -1;
	int n2 = -1;
	FindNodesOfLink(i, n1, n2);
	// What's going on here?
	if(ThePaths.m_pathNodes[n1].numLinks <= ThePaths.m_pathNodes[n2].numLinks)
		n1 = n2;
	if(ThePaths.m_carPathLinks[i].pathNodeIndex != n1)
		ThePaths.m_carPathLinks[i].trafficLightType |= SOME_FLAG;
}

static void
MarkCrossingsOfNode(int i, CEntity *light, float dist1)
{
	int j, k, l;
	float dist2;
	for(l = 0; l < ThePaths.m_pathNodes[i].numLinks; l++){
		j = ThePaths.m_pathNodes[i].firstLink + l;
		if(ThePaths.ConnectionCrossesRoad(j)){
			k = ThePaths.ConnectedNode(j);
			dist2 = Abs(ThePaths.m_pathNodes[k].GetX() - light->GetPosition().x) +
				Abs(ThePaths.m_pathNodes[k].GetY() - light->GetPosition().y);
			if(dist1 < 15.0f || dist2 < 15.0f)
				ThePaths.ConnectionSetTrafficLight(j);
		}
	}
}

static void
MarkPedCrossing(int i, CEntity *light)
{
	float dist1;
	dist1 = Abs(ThePaths.m_pathNodes[i].GetX() - light->GetPosition().x) +
		Abs(ThePaths.m_pathNodes[i].GetY() - light->GetPosition().y);
	if(dist1 < 50.0f){
		MarkCrossingsOfNode(i, light, dist1);
	}
}

struct CLightOffset
{
	float dotX;
	float dotY;
};

static bool
IsNextToLight(const CLightOffset &offset)
{
	return offset.dotX < 0.0f && offset.dotX > -15.0f && offset.dotY < 3.0f;
}

static void
MarkCrossingsAtLight(CEntity *light)
{
	int i;
	for(i = ThePaths.m_numCarPathNodes; i < ThePaths.m_numPathNodes; i++){
		MarkPedCrossing(i, light);
	}
}

static void
SetLightTypeOfLinks(CEntity *light)
{
	int i;
	for(i = 0; i < ThePaths.m_numCarPathLinks; i++){
		CVector2D dist = ThePaths.m_carPathLinks[i].GetPosition() - light->GetPosition();
		float dotY = Abs(DotProduct2D(dist, light->GetForward()));	// forward is direction of car light
		float dotX = DotProduct2D(dist, light->GetRight());	// towards base of light
		// it has to be on the correct side of the node and also not very far away
		if(!IsNextToLight({ dotX, dotY }))
			continue;
		float dz = ThePaths.m_pathNodes[ThePaths.m_carPathLinks[i].pathNodeIndex].GetZ() -
			light->GetPosition().z;
		if(!(dz < 15.0f))
			continue;
		ThePaths.m_carPathLinks[i].trafficLightType = CTrafficLights::FindTrafficLightType(light);
		// Find two neighbour nodes of this one
		MarkLightDirection(i);
	}
}

static void
ScanForLightsInSector(CPtrList &list)
{
	CPtrNode *node;

	for(node = list.first; node; node = node->next){
		CEntity *light = (CEntity*)node->item;
		if(light->GetModelIndex() != MI_TRAFFICLIGHTS)
			continue;

		// Check cars
		SetLightTypeOfLinks(light);

		// Check peds
		MarkCrossingsAtLight(light);
	}
}

void
CTrafficLights::ScanForLightsOnMap(void)
{
	int x, y;

	for(x = 0; x < NUMSECTORS_X; x++)
	for(y = 0; y < NUMSECTORS_Y; y++){
		CPtrList &list = CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES];
		ScanForLightsInSector(list);
	}
}
