#include "common.h"

#include "CarCtrl.h"

#include "CutsceneMgr.h"
#include "General.h"
#include "Ped.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Vehicle.h"
#include "World.h"

#define VEHICLE_HEIGHT_DIFF_TO_CONSIDER_WEAVING 4.0f
#define PED_HEIGHT_DIFF_TO_CONSIDER_WEAVING 4.0f
#define OBJECT_HEIGHT_DIFF_TO_CONSIDER_WEAVING 8.0f
#define WIDTH_COEF_TO_WEAVE_SAFELY 1.2f
#define OBJECT_WIDTH_TO_WEAVE 0.3f
#define PED_WIDTH_TO_WEAVE 0.8f

static float
FindAngleSize(float angle)
{
	float limitedAngle = CCarCtrl::LimitRadianAngle(angle);
	return ABS(limitedAngle);
}

// An angle for passing on the left, and one for passing on the right
struct AngleToEachSide
{
	float left;
	float right;
};

static bool
AreBothTooFar(const AngleToEachSide &angleDiff)
{
	return angleDiff.left > HALFPI && angleDiff.right > HALFPI;
}

// The angle to where a car wants to go, and the one that it points to
struct WantedAngle
{
	float toTarget;
	float forward;
};

static float
ChooseWeavingAngle(const WantedAngle &angle, float angleToWeaveLeft, float angleToWeaveRight)
{
	float angleDiffFromActualToTarget = CCarCtrl::LimitRadianAngle(angle.forward - angle.toTarget);
	float angleToBisectActualToTarget = CCarCtrl::LimitRadianAngle(angle.toTarget + angleDiffFromActualToTarget / 2);
	float angleDiffLeft = FindAngleSize(angleToWeaveLeft - angleToBisectActualToTarget);
	float angleDiffRight = FindAngleSize(angleToWeaveRight - angleToBisectActualToTarget);
	if (AreBothTooFar({ angleDiffLeft, angleDiffRight }))
		return angleToBisectActualToTarget;
	if (ABS(angleDiffLeft - angleDiffRight) < 0.08f)
		return angleToWeaveRight;
	return angleDiffLeft < angleDiffRight ? angleToWeaveLeft : angleToWeaveRight;
}

float CCarCtrl::FindAngleToWeaveThroughTraffic(CVehicle* pVehicle, CPhysical* pTarget, float angleToTarget, float angleForward)
{
	float distanceToTest = Min(2.0f, pVehicle->GetMoveSpeed().Magnitude2D() * 2.5f + 1.0f) * 12.0f;
	float left = pVehicle->GetPosition().x - distanceToTest;
	float right = pVehicle->GetPosition().x + distanceToTest;
	float top = pVehicle->GetPosition().y - distanceToTest;
	float bottom = pVehicle->GetPosition().y + distanceToTest;
	int xstart = Max(0, CWorld::GetSectorIndexX(left));
	int xend = Min(NUMSECTORS_X - 1, CWorld::GetSectorIndexX(right));
	int ystart = Max(0, CWorld::GetSectorIndexY(top));
	int yend = Min(NUMSECTORS_Y - 1, CWorld::GetSectorIndexY(bottom));
	assert(xstart <= xend);
	assert(ystart <= yend);

	float angleToWeaveLeft = angleToTarget;
	float angleToWeaveRight = angleToTarget;

	CWorld::AdvanceCurrentScanCode();

	float angleToWeaveLeftLastIteration = -9999.9f;
	float angleToWeaveRightLastIteration = -9999.9f;

	while (angleToWeaveLeft != angleToWeaveLeftLastIteration ||
		   angleToWeaveRight != angleToWeaveRightLastIteration){
		angleToWeaveLeftLastIteration = angleToWeaveLeft;
		angleToWeaveRightLastIteration = angleToWeaveRight;
		for (int y = ystart; y <= yend; y++) {
			for (int x = xstart; x <= xend; x++) {
				CSector* s = CWorld::GetSector(x, y);
				WeaveThroughCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES], pVehicle,
					{ pTarget, left, top, right, bottom }, { &angleToWeaveLeft, &angleToWeaveRight });
				WeaveThroughCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP], pVehicle,
					{ pTarget, left, top, right, bottom }, { &angleToWeaveLeft, &angleToWeaveRight });
				WeaveThroughPedsSectorList(s->m_lists[ENTITYLIST_PEDS], pVehicle,
					{ pTarget, left, top, right, bottom }, { &angleToWeaveLeft, &angleToWeaveRight });
				WeaveThroughPedsSectorList(s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle,
					{ pTarget, left, top, right, bottom }, { &angleToWeaveLeft, &angleToWeaveRight });
				WeaveThroughObjectsSectorList(s->m_lists[ENTITYLIST_OBJECTS], pVehicle,
					{ left, top, right, bottom }, { &angleToWeaveLeft, &angleToWeaveRight });
				WeaveThroughObjectsSectorList(s->m_lists[ENTITYLIST_OBJECTS_OVERLAP], pVehicle,
					{ left, top, right, bottom }, { &angleToWeaveLeft, &angleToWeaveRight });
			}
		}
	}
	return ChooseWeavingAngle({ angleToTarget, angleForward }, angleToWeaveLeft, angleToWeaveRight);
}

static float
WrapAngleBelow(float angle)
{
	while (angle < -PI)
		angle += TWOPI;
	return angle;
}

static void
TurnRightWeaveAngle(float angle, float* pAngleToWeaveRight)
{
	*pAngleToWeaveRight = angle;
	while (*pAngleToWeaveRight > PI)
		*pAngleToWeaveRight -= TWOPI;
}

static void
WidenWeaveAngles(float angleToObstacle, float lengthToEvade, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	float diffToLeftAngle = FindAngleSize(angleToObstacle - *pAngleToWeaveLeft);
	float angleToWeave = lengthToEvade / 2;
	if (diffToLeftAngle < angleToWeave)
		*pAngleToWeaveLeft = WrapAngleBelow(angleToObstacle - angleToWeave);
	float diffToRightAngle = FindAngleSize(angleToObstacle - *pAngleToWeaveRight);
	if (diffToRightAngle < angleToWeave){
		TurnRightWeaveAngle(angleToObstacle + angleToWeave, pAngleToWeaveRight);
	}
}

static bool
IsRammedPlayer(CVehicle* pVehicle, CEntity* pOtherEntity)
{
	return pVehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE && pOtherEntity == FindPlayerVehicle();
}

static bool
IsRammedCar(CVehicle* pVehicle, CEntity* pOtherEntity)
{
	return pVehicle->AutoPilot.m_nCarMission == MISSION_RAMCAR_CLOSE && pOtherEntity == pVehicle->AutoPilot.m_pTargetCar;
}

void CCarCtrl::WeaveForOtherCar(CEntity* pOtherEntity, CVehicle* pVehicle, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	if (IsRammedPlayer(pVehicle, pOtherEntity))
		return;
	if (IsRammedCar(pVehicle, pOtherEntity))
		return;
	CVehicle* pOtherCar = (CVehicle*)pOtherEntity;
	CVector2D vecDiff = pOtherCar->GetPosition() - pVehicle->GetPosition();
	float angleBetweenVehicles = CGeneral::GetATanOfXY(vecDiff.x, vecDiff.y);
	float distance = vecDiff.Magnitude();
	if (distance < 1.0f)
		return;
	if (DotProduct2D(pVehicle->GetMoveSpeed() - pOtherCar->GetMoveSpeed(), vecDiff) * 110.0f -
	  pOtherCar->GetModelInfo()->GetColModel()->boundingSphere.radius -
	  pVehicle->GetModelInfo()->GetColModel()->boundingSphere.radius < distance)
		return;
	CVector2D forward = pVehicle->GetForward();
	forward.NormaliseSafe();
	float forwardAngle = CGeneral::GetATanOfXY(forward.x, forward.y);
	float angleDiff = angleBetweenVehicles - forwardAngle;
	float lenProjection = ABS(pOtherCar->GetColModel()->boundingBox.max.y * Sin(angleDiff));
	float widthProjection = ABS(pOtherCar->GetColModel()->boundingBox.max.x * Cos(angleDiff));
	float lengthToEvade = (2 * (lenProjection + widthProjection) + WIDTH_COEF_TO_WEAVE_SAFELY * 2 * pVehicle->GetColModel()->boundingBox.max.x) / distance;
	WidenWeaveAngles(angleBetweenVehicles, lengthToEvade, pAngleToWeaveLeft, pAngleToWeaveRight);
}

static bool
IsRammedPlayerPed(CVehicle* pVehicle, CEntity* pOtherEntity)
{
	return pVehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE && pOtherEntity == FindPlayerPed();
}

void CCarCtrl::WeaveForPed(CEntity* pOtherEntity, CVehicle* pVehicle, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	if (IsRammedPlayerPed(pVehicle, pOtherEntity))
		return;
	CPed* pPed = (CPed*)pOtherEntity;
	CVector2D vecDiff = pPed->GetPosition() - pVehicle->GetPosition();
	float angleBetweenVehicleAndPed = CGeneral::GetATanOfXY(vecDiff.x, vecDiff.y);
	float distance = vecDiff.Magnitude();
	float lengthToEvade = (WIDTH_COEF_TO_WEAVE_SAFELY * 2 * pVehicle->GetColModel()->boundingBox.max.x + PED_WIDTH_TO_WEAVE) / distance;
	WidenWeaveAngles(angleBetweenVehicleAndPed, lengthToEvade, pAngleToWeaveLeft, pAngleToWeaveRight);
}

static bool
IsStreetLamp(CEntity* pEntity)
{
	return pEntity->GetModelIndex() == MI_STREETLAMP1 || pEntity->GetModelIndex() == MI_STREETLAMP2;
}

void CCarCtrl::WeaveForObject(CEntity* pOtherEntity, CVehicle* pVehicle, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	float rightCoef;
	float forwardCoef;
	if (pOtherEntity->GetModelIndex() == MI_TRAFFICLIGHTS){
		rightCoef = 2.957f;
		forwardCoef = 0.147f;
	}else if (pOtherEntity->GetModelIndex() == MI_SINGLESTREETLIGHTS1){
		rightCoef = 0.744f;
		forwardCoef = 0.0f;
	}else if (pOtherEntity->GetModelIndex() == MI_SINGLESTREETLIGHTS2){
		rightCoef = 0.043f;
		forwardCoef = 0.0f;
	}else if (pOtherEntity->GetModelIndex() == MI_SINGLESTREETLIGHTS3){
		rightCoef = 1.143f;
		forwardCoef = 0.145f;
	}else if (pOtherEntity->GetModelIndex() == MI_DOUBLESTREETLIGHTS){
		rightCoef = 0.0f;
		forwardCoef = -0.048f;
	}else if (IsTreeModel(pOtherEntity->GetModelIndex())){
		rightCoef = 0.0f;
		forwardCoef = 0.0f;
	}else if (IsStreetLamp(pOtherEntity)){
		rightCoef = 0.0f;
		forwardCoef = 0.0f;
	}else
		return;
	CObject* pObject = (CObject*)pOtherEntity;
	CVector2D vecDiff = pObject->GetPosition() +
		rightCoef * pObject->GetRight() +
		forwardCoef * pObject->GetForward() -
		pVehicle->GetPosition();
	float angleBetweenVehicleAndObject = CGeneral::GetATanOfXY(vecDiff.x, vecDiff.y);
	float distance = vecDiff.Magnitude();
	float lengthToEvade = (WIDTH_COEF_TO_WEAVE_SAFELY * 2 * pVehicle->GetColModel()->boundingBox.max.x + OBJECT_WIDTH_TO_WEAVE) / distance;
	WidenWeaveAngles(angleBetweenVehicleAndObject, lengthToEvade, pAngleToWeaveLeft, pAngleToWeaveRight);
}
