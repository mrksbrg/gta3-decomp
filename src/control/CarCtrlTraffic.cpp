#include "common.h"

#include "CarCtrl.h"

#include "PlayerInfo.h"
#include "Timer.h"
#include "Vehicle.h"
#include "World.h"

#define DISTANCE_TO_SCAN_FOR_DANGER 11.0f

static bool
DoesDriverIgnoreTraffic(CVehicle* pVehicle)
{
	return pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS ||
		pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_PLOUGH_THROUGH;
}

static bool
DoesDriverStopForCars(CVehicle* pVehicle)
{
	return pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS;
}

float
CCarCtrl::FindMaximumSpeedForThisCarInTraffic(CVehicle* pVehicle)
{
	if (DoesDriverIgnoreTraffic(pVehicle))
		return pVehicle->AutoPilot.m_nCruiseSpeed;
	float left = pVehicle->GetPosition().x - DISTANCE_TO_SCAN_FOR_DANGER;
	float right = pVehicle->GetPosition().x + DISTANCE_TO_SCAN_FOR_DANGER;
	float top = pVehicle->GetPosition().y - DISTANCE_TO_SCAN_FOR_DANGER;
	float bottom = pVehicle->GetPosition().y + DISTANCE_TO_SCAN_FOR_DANGER;
	int xstart = Max(0, CWorld::GetSectorIndexX(left));
	int xend = Min(NUMSECTORS_X - 1, CWorld::GetSectorIndexX(right));
	int ystart = Max(0, CWorld::GetSectorIndexY(top));
	int yend = Min(NUMSECTORS_Y - 1, CWorld::GetSectorIndexY(bottom));
	assert(xstart <= xend);
	assert(ystart <= yend);

	float maxSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;

	CWorld::AdvanceCurrentScanCode();

	for (int y = ystart; y <= yend; y++){
		for (int x = xstart; x <= xend; x++){
			CSector* s = CWorld::GetSector(x, y);
			SlowCarDownForCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES], { pVehicle, &maxSpeed }, { left, top, right, bottom }, pVehicle->AutoPilot.m_nCruiseSpeed);
			SlowCarDownForCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP], { pVehicle, &maxSpeed }, { left, top, right, bottom }, pVehicle->AutoPilot.m_nCruiseSpeed);
			SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS], pVehicle, left, top, right, bottom, &maxSpeed, pVehicle->AutoPilot.m_nCruiseSpeed);
			SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, left, top, right, bottom, &maxSpeed, pVehicle->AutoPilot.m_nCruiseSpeed);
		}
	}
	pVehicle->bWarnedPeds = true;
	if (DoesDriverStopForCars(pVehicle))
		return maxSpeed;
	return (maxSpeed + pVehicle->AutoPilot.m_nCruiseSpeed) / 2;
}

void
CCarCtrl::ScanForPedDanger(CVehicle* pVehicle)
{
	bool storedSlowDownFlag = pVehicle->AutoPilot.m_bSlowedDownBecauseOfPeds;
	float left = pVehicle->GetPosition().x - DISTANCE_TO_SCAN_FOR_DANGER;
	float right = pVehicle->GetPosition().x + DISTANCE_TO_SCAN_FOR_DANGER;
	float top = pVehicle->GetPosition().y - DISTANCE_TO_SCAN_FOR_DANGER;
	float bottom = pVehicle->GetPosition().y + DISTANCE_TO_SCAN_FOR_DANGER;
	int xstart = Max(0, CWorld::GetSectorIndexX(left));
	int xend = Min(NUMSECTORS_X - 1, CWorld::GetSectorIndexX(right));
	int ystart = Max(0, CWorld::GetSectorIndexY(top));
	int yend = Min(NUMSECTORS_Y - 1, CWorld::GetSectorIndexY(bottom));
	assert(xstart <= xend);
	assert(ystart <= yend);

	float maxSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;

	CWorld::AdvanceCurrentScanCode();

	for (int y = ystart; y <= yend; y++) {
		for (int x = xstart; x <= xend; x++) {
			CSector* s = CWorld::GetSector(x, y);
			SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS], pVehicle, left, top, right, bottom, &maxSpeed, pVehicle->AutoPilot.m_nCruiseSpeed);
			SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, left, top, right, bottom, &maxSpeed, pVehicle->AutoPilot.m_nCruiseSpeed);
		}
	}
	pVehicle->bWarnedPeds = true;
	pVehicle->AutoPilot.m_bSlowedDownBecauseOfPeds = storedSlowDownFlag;
}

static bool
IsOutsideArea(const CVector& position, const SearchArea &area)
{
	return position.x < area.x_inf || position.x > area.x_sup ||
		position.y < area.y_inf || position.y > area.y_sup;
}

static bool
IsScannedOrWithoutCollision(CEntity* pEntity)
{
	return pEntity->m_scanCode == CWorld::GetCurrentScanCode() || !pEntity->bUsesCollision;
}

static bool
IsNoOtherCarToCheck(CVehicle* pVehicle, CVehicle* pTestVehicle)
{
	return pVehicle == pTestVehicle || IsScannedOrWithoutCollision(pTestVehicle);
}

void CCarCtrl::SlowCarDownForCarsSectorList(CPtrList& lst, const SlowingCar &car, const SearchArea &area, float curSpeed)
{
	for (CPtrNode* pNode = lst.first; pNode != nil; pNode = pNode->next){
		CVehicle* pTestVehicle = (CVehicle*)pNode->item;
		if (IsNoOtherCarToCheck(car.pVehicle, pTestVehicle))
			continue;
		pTestVehicle->m_scanCode = CWorld::GetCurrentScanCode();
		CVector boundCenter = pTestVehicle->GetBoundCentre();
		if (IsOutsideArea(boundCenter, area))
			continue;
		if (Abs(boundCenter.z - car.pVehicle->GetPosition().z) < 5.0f)
			SlowCarDownForOtherCar(pTestVehicle, car.pVehicle, car.pSpeed, curSpeed);
	}
}

static bool
HaveCarsBlockedEachOther(CEntity* pOtherEntity, CVehicle* pOtherVehicle, CVehicle* pVehicle, float minProximity)
{
	return minProximity >= 0.0f && minProximity < 0.5f && pOtherEntity->IsVehicle() &&
		CTimer::GetTimeInMilliseconds() - pVehicle->AutoPilot.m_nTimeToStartMission > 15000 &&
		CTimer::GetTimeInMilliseconds() - pOtherVehicle->AutoPilot.m_nTimeToStartMission > 15000;
}

static bool
MustGiveWayToOncomingCar(CEntity *pOtherEntity, CVehicle *pVehicle, CVehicle *pOtherVehicle)
{
	return pOtherEntity != FindPlayerVehicle() &&
		DotProduct2D(pVehicle->GetForward(), pOtherVehicle->GetForward()) < -0.5f &&
		pVehicle < pOtherVehicle;
}

static void
StartAvoidingCars(CVehicle* pVehicle)
{
	pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 1000;
}

static void
MakeCarPhysical(CVehicle* pVehicle)
{
	if (pVehicle->GetStatus() == STATUS_SIMPLE){
		pVehicle->SetStatus(STATUS_PHYSICS);
		CCarCtrl::SwitchVehicleToRealPhysics(pVehicle);
	}
}

void CCarCtrl::SlowCarDownForOtherCar(CEntity* pOtherEntity, CVehicle* pVehicle, float* pSpeed, float curSpeed)
{
	CVector forwardA = pVehicle->GetForward();
	((CVector2D)forwardA).NormaliseSafe();
	if (DotProduct2D(pOtherEntity->GetPosition() - pVehicle->GetPosition(), forwardA) < 0.0f)
		return;
	CVector forwardB = pOtherEntity->GetForward();
	((CVector2D)forwardB).NormaliseSafe();
	forwardA.z = forwardB.z = 0.0f;
	CVehicle* pOtherVehicle = (CVehicle*)pOtherEntity;
	/* why is the argument CEntity if it's always CVehicle anyway and is casted? */
	float speedOtherX = GAME_SPEED_TO_CARAI_SPEED * pOtherVehicle->GetMoveSpeed().x;
	float speedOtherY = GAME_SPEED_TO_CARAI_SPEED * pOtherVehicle->GetMoveSpeed().y;
	float projectionX = speedOtherX - forwardA.x * curSpeed;
	float projectionY = speedOtherY - forwardA.y * curSpeed;
	float proximityA = TestCollisionBetween2MovingRects(pOtherVehicle, pVehicle, projectionX, projectionY, &forwardA, &forwardB, 0);
	float proximityB = TestCollisionBetween2MovingRects(pVehicle, pOtherVehicle, -projectionX, -projectionY, &forwardB, &forwardA, 1);
	float minProximity = Min(proximityA, proximityB);
	if (minProximity >= 0.0f && minProximity < 1.0f){
		minProximity = Max(0.0f, (minProximity - 0.2f) * 1.25f);
		pVehicle->AutoPilot.m_bSlowedDownBecauseOfCars = true;
		*pSpeed = Min(*pSpeed, minProximity * curSpeed);
	}
	if (HaveCarsBlockedEachOther(pOtherEntity, pOtherVehicle, pVehicle, minProximity)){
		/* If cars are standing for 15 seconds, annoy one of them and make avoid cars. */
		if (MustGiveWayToOncomingCar(pOtherEntity, pVehicle, pOtherVehicle)){ /* that comparasion though... */
			*pSpeed = Max(curSpeed / 5, *pSpeed);
			MakeCarPhysical(pVehicle);
			StartAvoidingCars(pVehicle);
		}
	}
}

static float
FindProximityOfBackEdge(float proximityToEdge, float projection, float fullSize, float& fullProximity)
{
	float baseProximity;
	if (proximityToEdge < 1.0f) {
		baseProximity = proximityToEdge;
		fullProximity = Min(1.0f, proximityToEdge + fullSize / projection);
	}
	else {
		baseProximity = 1.0f;
	}
	return baseProximity;
}

struct AxisOffset
{
	float distance;
	float projection;
};

static float
FindProximityFromFront(const AxisOffset &offset, float front, float fullSize, float& fullProximity)
{
	float baseProximity;
	if (offset.projection < 0.0f) {
		float proximityToEdge = -(offset.distance - front) / offset.projection;
		if (proximityToEdge < 1.0f) {
			baseProximity = proximityToEdge;
			fullProximity = Min(1.0f, proximityToEdge - fullSize / offset.projection);
		}
		else {
			baseProximity = 1.0f;
		}
	}
	else {
		baseProximity = 1.0f;
		fullProximity = 1.0f;
	}
	return baseProximity;
}

struct RectExtent
{
	float front;
	float back;
	float fullSize;
};

static float
FindProximityAlongAxis(const AxisOffset &offset, const RectExtent &extent, float& fullProximity)
{
	float baseProximity = 0.0f;
	fullProximity = 1.0f;
	if (offset.distance > extent.front) {
		baseProximity = FindProximityFromFront({ offset.distance, offset.projection }, extent.front, extent.fullSize, fullProximity);
	}
	else if (offset.distance < -extent.back) {
		if (offset.projection > 0.0f) {
			float proximityToEdge = -(offset.distance + extent.back) / offset.projection;
			baseProximity = FindProximityOfBackEdge(proximityToEdge, offset.projection, extent.fullSize, fullProximity);
		}
		else {
			baseProximity = 1.0f;
			fullProximity = 1.0f;
		}
	}
	else if (offset.projection > 0.0f) {
		fullProximity = (extent.front - offset.distance) / offset.projection;
	}
	else if (offset.projection < 0.0f) {
		fullProximity = -(extent.back + offset.distance) / offset.projection;
	}
	return baseProximity;
}

static float
FindProximityOfCorner(float testedOffsetX, float testedOffsetY, float projectionX, float projectionY, CVector* pForwardA, float widthB, float fullWidthB, float lenB, float backLenB, float fullLenB, float proximity)
{
	/* Testing width collision */
	float fullWidthProximity;
	float widthDistance = testedOffsetX * pForwardA->y - testedOffsetY * pForwardA->x;
	float widthProjection = projectionX * pForwardA->y - projectionY * pForwardA->x;
	float baseWidthProximity = FindProximityAlongAxis({ widthDistance, widthProjection }, { widthB, widthB, fullWidthB }, fullWidthProximity);
	/* Testing length collision */
	float fullLengthProximity;
	float lenDistance = testedOffsetX * pForwardA->x + testedOffsetY * pForwardA->y;
	float lenProjection = projectionX * pForwardA->x + projectionY * pForwardA->y;
	float baseLengthProximity = FindProximityAlongAxis({ lenDistance, lenProjection }, { lenB, backLenB, fullLenB }, fullLengthProximity);
	float baseProximity = Max(baseWidthProximity, baseLengthProximity);
	if (baseProximity < fullWidthProximity && baseProximity < fullLengthProximity)
		proximity = Min(proximity, baseProximity);
	return proximity;
}

float CCarCtrl::TestCollisionBetween2MovingRects(CVehicle* pVehicleA, CVehicle* pVehicleB, float projectionX, float projectionY, CVector* pForwardA, CVector* pForwardB, uint8 id)
{
	CVector2D vecBToA = pVehicleA->GetPosition() - pVehicleB->GetPosition();
	float lenB = pVehicleB->GetModelInfo()->GetColModel()->boundingBox.max.y;
	float widthB = pVehicleB->GetModelInfo()->GetColModel()->boundingBox.max.x;
	float backLenB = -pVehicleB->GetModelInfo()->GetColModel()->boundingBox.min.y;
	float lenA = pVehicleA->GetModelInfo()->GetColModel()->boundingBox.max.y;
	float widthA = pVehicleA->GetModelInfo()->GetColModel()->boundingBox.max.x;
	float backLenA = -pVehicleA->GetModelInfo()->GetColModel()->boundingBox.min.y;
	float proximity = 1.0f;
	float fullWidthB = 2.0f * widthB;
	float fullLenB = lenB + backLenB;
	for (int i = 0; i < 4; i++){
		float testedOffsetX;
		float testedOffsetY;
		switch (i) {
		case 0: /* Front right corner */
			testedOffsetX = vecBToA.x + widthA * pForwardB->y + lenA * pForwardB->x;
			testedOffsetY = vecBToA.y + lenA * pForwardB->y - widthA * pForwardB->x;
			break;
		case 1: /* Front left corner */
			testedOffsetX = vecBToA.x + -widthA * pForwardB->x + lenA * pForwardB->x;
			testedOffsetY = vecBToA.y + lenA * pForwardB->y + widthA * pForwardB->x;
			break;
		case 2: /* Rear right corner */
			testedOffsetX = vecBToA.x + widthA * pForwardB->y - backLenA * pForwardB->x;
			testedOffsetY = vecBToA.y - backLenA * pForwardB->y - widthA * pForwardB->x;
			break;
		case 3: /* Rear left corner */
			testedOffsetX = vecBToA.x - widthA * pForwardB->y - backLenA * pForwardB->x;
			testedOffsetY = vecBToA.y - backLenA * pForwardB->y + widthA * pForwardB->x;
			break;
		default:
			break;
		}
		proximity = FindProximityOfCorner(testedOffsetX, testedOffsetY, projectionX, projectionY, pForwardA, widthB, fullWidthB, lenB, backLenB, fullLenB, proximity);
	}
	return proximity;
}
