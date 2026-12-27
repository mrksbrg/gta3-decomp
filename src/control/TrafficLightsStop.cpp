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

static bool
IsLightOnRoute(int node, int type, int32 routeNode)
{
	return (type & SOME_FLAG || ThePaths.m_carPathLinks[node].pathNodeIndex == routeNode) &&
	   (!(type & SOME_FLAG) || ThePaths.m_carPathLinks[node].pathNodeIndex != routeNode);
}

static bool
IsStopNeeded(int type, bool alwaysStop)
{
	return alwaysStop ||
	   (type&~SOME_FLAG) == 1 && CTrafficLights::LightForCars1() != CAR_LIGHTS_GREEN ||
	   (type&~SOME_FLAG) == 2 && CTrafficLights::LightForCars2() != CAR_LIGHTS_GREEN;
}

static bool
IsJustBeforeLight(float dist, int8 direction, float range)
{
	if(direction == -1)
		return dist > 0.0f && dist < range;
	return dist < 0.0f && dist > -range;
}

static bool
MustStopForLightAt(int node, int32 routeNode, bool alwaysStop)
{
	int type = ThePaths.m_carPathLinks[node].trafficLightType;
	return type && IsLightOnRoute(node, type, routeNode) && IsStopNeeded(type, alwaysStop);
}

bool
CTrafficLights::ShouldCarStopForLight(CVehicle *vehicle, bool alwaysStop)
{
	int node;

	node = vehicle->AutoPilot.m_nNextPathNodeInfo;
	if(MustStopForLightAt(node, vehicle->AutoPilot.m_nNextRouteNode, alwaysStop)){
		float dist = DotProduct2D(CVector2D(vehicle->GetPosition()) - ThePaths.m_carPathLinks[node].GetPosition(),
				ThePaths.m_carPathLinks[node].GetDirection());
		if(IsJustBeforeLight(dist, vehicle->AutoPilot.m_nNextDirection, 8.0f))
			return true;
	}

	node = vehicle->AutoPilot.m_nCurrentPathNodeInfo;
	if(MustStopForLightAt(node, vehicle->AutoPilot.m_nCurrentRouteNode, alwaysStop)){
		float dist = DotProduct2D(CVector2D(vehicle->GetPosition()) - ThePaths.m_carPathLinks[node].GetPosition(),
				ThePaths.m_carPathLinks[node].GetDirection());
		if(IsJustBeforeLight(dist, vehicle->AutoPilot.m_nCurrentDirection, 8.0f))
			return true;
	}

	if(vehicle->GetStatus() == STATUS_PHYSICS){
		node = vehicle->AutoPilot.m_nPreviousPathNodeInfo;
		if(MustStopForLightAt(node, vehicle->AutoPilot.m_nPrevRouteNode, alwaysStop)){
			float dist = DotProduct2D(CVector2D(vehicle->GetPosition()) - ThePaths.m_carPathLinks[node].GetPosition(),
					ThePaths.m_carPathLinks[node].GetDirection());
			if(IsJustBeforeLight(dist, vehicle->AutoPilot.m_nPreviousDirection, 6.0f))
				return true;
		}
	}

	return false;
}

bool
CTrafficLights::ShouldCarStopForBridge(CVehicle *vehicle)
{
	return ThePaths.m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].bBridgeLights &&
		!ThePaths.m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].bBridgeLights;
}
