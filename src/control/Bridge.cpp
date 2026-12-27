#include "common.h"

#include "Bridge.h"
#include "Pools.h"
#include "ModelIndices.h"
#include "PathFind.h"
#include "Stats.h"

CEntity *CBridge::pLiftRoad;
CEntity *CBridge::pLiftPart;
CEntity *CBridge::pWeight;

int CBridge::State;
int CBridge::OldState;

float CBridge::DefaultZLiftPart;
float CBridge::DefaultZLiftRoad;
float CBridge::DefaultZLiftWeight;

float CBridge::OldLift;

uint32 CBridge::TimeOfBridgeBecomingOperational;

void CBridge::Init()
{
	FindBridgeEntities();
	OldLift = -1.0f;
	if (pLiftPart && pWeight)
	{
		DefaultZLiftPart   = pLiftPart->GetPosition().z;
		DefaultZLiftWeight = pWeight->GetPosition().z;

		if (pLiftRoad)
			DefaultZLiftRoad = pLiftRoad->GetPosition().z;

		ThePaths.SetLinksBridgeLights({ -330.0, -230.0, -700.0, -588.0 }, true);
	}
}

static float SetStateAndGetLiftHeight(uint16 timeElapsed)
{
	float liftHeight;

	if (timeElapsed < 10000)
	{
		CBridge::State = STATE_LIFT_PART_MOVING_DOWN;
		liftHeight = 25.0f - timeElapsed / 10000.0f * 25.0f;
	}
	else if (timeElapsed < 40000)
	{
		liftHeight = 0.0f;
		CBridge::State = STATE_LIFT_PART_IS_DOWN;
	}
	else if (timeElapsed < 50000)
	{
		liftHeight = 0.0f;
		CBridge::State = STATE_LIFT_PART_ABOUT_TO_MOVE_UP;
	}
	else if (timeElapsed < 60000)
	{
		CBridge::State = STATE_LIFT_PART_MOVING_UP;
		liftHeight = (timeElapsed - 50000) / 10000.0f * 25.0f;
	}
	else
	{
		liftHeight = 25.0f;
		CBridge::State = STATE_LIFT_PART_IS_UP;
	}
	return liftHeight;
}

static float RunBridgeCycle()
{
	if (CBridge::TimeOfBridgeBecomingOperational == 0)
		CBridge::TimeOfBridgeBecomingOperational = CTimer::GetTimeInMilliseconds();

	// Time remaining for bridge to become operational
	// uint16, so after about a minute it overflows to 0 and the cycle repeats
	uint16 timeElapsed = CTimer::GetTimeInMilliseconds() - CBridge::TimeOfBridgeBecomingOperational;

	// Calculate lift part height and bridge state
	return SetStateAndGetLiftHeight(timeElapsed);
}

static void SwitchLinkLights()
{
	if (CBridge::State == STATE_LIFT_PART_ABOUT_TO_MOVE_UP && CBridge::OldState == STATE_LIFT_PART_IS_DOWN)
		ThePaths.SetLinksBridgeLights({ -330.0, -230.0, -700.0, -588.0 }, true);
	else if (CBridge::State == STATE_LIFT_PART_IS_DOWN && CBridge::OldState == STATE_LIFT_PART_MOVING_DOWN)
		ThePaths.SetLinksBridgeLights({ -330.0, -230.0, -700.0, -588.0 }, false);
}

static void MoveBridge(float liftHeight)
{
	CBridge::pLiftPart->GetMatrix().GetPosition().z = CBridge::DefaultZLiftPart + liftHeight;
	CBridge::pLiftPart->GetMatrix().UpdateRW();
	CBridge::pLiftPart->UpdateRwFrame();
	if (CBridge::pLiftRoad)
	{
		CBridge::pLiftRoad->GetMatrix().GetPosition().z = CBridge::DefaultZLiftRoad + liftHeight;
		CBridge::pLiftRoad->GetMatrix().UpdateRW();
		CBridge::pLiftRoad->UpdateRwFrame();
	}
	CBridge::pWeight->GetMatrix().GetPosition().z = CBridge::DefaultZLiftWeight - liftHeight;
	CBridge::pWeight->GetMatrix().UpdateRW();
	CBridge::pWeight->UpdateRwFrame();

	CBridge::OldLift = liftHeight;
}

void CBridge::Update()
{
	if (!pLiftPart || !pWeight)
		return;

	OldState = State;

	float liftHeight;

	// Set bridge height and state
	if (CStats::CommercialPassed)
	{
		liftHeight = RunBridgeCycle();
	}
	else
	{
		liftHeight = 25.0f;
		TimeOfBridgeBecomingOperational = 0;
		State = STATE_BRIDGE_LOCKED;
	}

	// Move bridge part
	if (liftHeight != OldLift)
	{
		MoveBridge(liftHeight);
	}

	SwitchLinkLights();
}

bool CBridge::ShouldLightsBeFlashing()
{
	return State != STATE_LIFT_PART_IS_DOWN;
}

void CBridge::FindBridgeEntities()
{
	pWeight   = nil;
	pLiftRoad = nil;
	pLiftPart = nil;

	for (int i = CPools::GetBuildingPool()->GetSize()-1; i >= 0; i--) {
		CBuilding* entry = CPools::GetBuildingPool()->GetSlot(i);
		if (entry)
		{
			if (entry->GetModelIndex() == MI_BRIDGELIFT)
				pLiftPart = entry;
			else if (entry->GetModelIndex() == MI_BRIDGEROADSEGMENT)
				pLiftRoad = entry;
			else if (entry->GetModelIndex() == MI_BRIDGEWEIGHT)
				pWeight = entry;
		}
	}
}

bool CBridge::ThisIsABridgeObjectMovingUp(int index)
{
	if (index != MI_BRIDGEROADSEGMENT && index != MI_BRIDGELIFT)
		return false;

	return State == STATE_LIFT_PART_ABOUT_TO_MOVE_UP || State == STATE_LIFT_PART_MOVING_UP;
}
