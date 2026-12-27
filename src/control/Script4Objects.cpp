#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "BulletInfo.h"
#include "Cranes.h"
#include "Explosion.h"
#include "Garages.h"
#include "Messages.h"
#include "Phones.h"
#include "Pickups.h"
#include "Pools.h"
#include "Zones.h"

static void
SetClosestEntityVisibility(float range, int16 total, CEntity **apEntities, const CVector &pos)
{
	CEntity* pClosestEntity = nil;
	float min_dist = 2.0f * range;
	for (int i = 0; i < total; i++) {
		float dist = (apEntities[i]->GetPosition() - pos).Magnitude();
		if (dist < min_dist) {
			min_dist = dist;
			pClosestEntity = apEntities[i];
		}
	}
	if (pClosestEntity) {
		pClosestEntity->bIsVisible = (ScriptParams[5] != 0);
		CTheScripts::AddToInvisibilitySwapArray(pClosestEntity, ScriptParams[5] != 0);
	}
}

static void
SwapBoundsIfReversed(float &inf, float &sup, int32 infParam, int32 supParam)
{
	if (inf > sup) {
		inf = *(float*)&ScriptParams[infParam];
		sup = *(float*)&ScriptParams[supParam];
	}
}

int8 CRunningScript::CreatePickupWithAmmo()
{
	CollectParameters(&m_nIp, 6);
	int16 model = ScriptParams[0];
	if (model < 0)
		model = CTheScripts::UsedObjectArray[-model].index;
	CVector pos = *(CVector*)&ScriptParams[3];
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
	CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	ScriptParams[0] = CPickups::GenerateNewOne(pos, model, ScriptParams[1], ScriptParams[2]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

static void
NoteObstacleInPath(CMatrix &tmp_matrix, CObject* pObject, const CVector &newPosition, bool &obstacleInPath)
{
	if (ScriptParams[7]) {
		tmp_matrix = pObject->GetMatrix();
		tmp_matrix.GetPosition() = newPosition;
		CColModel* pColModel = pObject->GetColModel();
		CVector cp1 = tmp_matrix * pColModel->boundingBox.min;
		CVector cp2 = tmp_matrix * CVector(pColModel->boundingBox.max.x, pColModel->boundingBox.min.y, pColModel->boundingBox.min.z);
		CVector cp3 = tmp_matrix * CVector(pColModel->boundingBox.min.x, pColModel->boundingBox.max.y, pColModel->boundingBox.min.z);
		CVector cp4 = tmp_matrix * CVector(pColModel->boundingBox.min.x, pColModel->boundingBox.min.y, pColModel->boundingBox.max.z);
		int16 collisions;
		CWorld::FindObjectsIntersectingAngledCollisionBox(pColModel->boundingBox, tmp_matrix, newPosition,
			Min(cp1.x, Min(cp2.x, Min(cp3.x, cp4.x))),
			Min(cp1.y, Min(cp2.y, Min(cp3.y, cp4.y))),
			Max(cp1.x, Max(cp2.x, Max(cp3.x, cp4.x))),
			Max(cp1.y, Max(cp2.y, Max(cp3.y, cp4.y))),
			&collisions, 2, nil, false, true, true, false, false);
		if (collisions > 0)
			obstacleInPath = true;
	}
}

int8 CRunningScript::SlideObject(CMatrix &tmp_matrix)
{
	CollectParameters(&m_nIp, 8);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	CVector pos = pObject->GetPosition();
	CVector posTarget = *(CVector*)&ScriptParams[1];
#ifdef FIX_BUGS
	CVector slideBy = *(CVector*)&ScriptParams[4] * CTimer::GetTimeStepFix();
#else
	CVector slideBy = *(CVector*)&ScriptParams[4];
#endif
	if (posTarget == pos) { // using direct comparasion here is fine
		UpdateCompareFlag(true);
		return 0;
	}
	CVector posDiff = pos - posTarget;
	CVector newPosition;
	if (posDiff.x < 0)
		newPosition.x = -posDiff.x < slideBy.x ? posTarget.x : pos.x + slideBy.x;
	else
		newPosition.x = posDiff.x < slideBy.x ? posTarget.x : pos.x - slideBy.x;
	if (posDiff.y < 0)
		newPosition.y = -posDiff.y < slideBy.y ? posTarget.y : pos.y + slideBy.y;
	else
		newPosition.y = posDiff.y < slideBy.y ? posTarget.y : pos.y - slideBy.y;
	if (posDiff.z < 0)
		newPosition.z = -posDiff.z < slideBy.z ? posTarget.z : pos.z + slideBy.z;
	else
		newPosition.z = posDiff.z < slideBy.z ? posTarget.z : pos.z - slideBy.z;
	bool obstacleInPath = false;
	NoteObstacleInPath(tmp_matrix, pObject, newPosition, obstacleInPath);
	if (obstacleInPath) {
		UpdateCompareFlag(true);
		return 0;
	}
	pObject->Teleport(newPosition);
	UpdateCompareFlag(newPosition == posTarget); // using direct comparasion here is fine
	return 0;
}

int8 CRunningScript::RotateObject(CMatrix &tmp_matrix)
{
	CollectParameters(&m_nIp, 4);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	float heading = LimitAngleOnCircle(
		RADTODEG(Atan2(-pObject->GetForward().x, pObject->GetForward().y)));
	float headingTarget = *(float*)&ScriptParams[1];
#ifdef FIX_BUGS
	float rotateBy = *(float*)&ScriptParams[2] * CTimer::GetTimeStepFix();
#else
	float rotateBy = *(float*)&ScriptParams[2];
#endif
	if (headingTarget == heading) { // using direct comparasion here is fine
		UpdateCompareFlag(true);
		return 0;
	}
	float angleClockwise = LimitAngleOnCircle(headingTarget - heading);
	float angleCounterclockwise = LimitAngleOnCircle(heading - headingTarget);
	float newHeading;
	if (angleClockwise < angleCounterclockwise)
		newHeading = rotateBy < angleClockwise ? heading + rotateBy : headingTarget;
	else
		newHeading = rotateBy < angleCounterclockwise ? heading - rotateBy : headingTarget;
	bool obstacleInPath = false;
	if (ScriptParams[3]) {
		CVector pos = pObject->GetPosition();
		tmp_matrix.SetRotateZ(DEGTORAD(newHeading));
		tmp_matrix.GetPosition() += pos;
		CColModel* pColModel = pObject->GetColModel();
		CVector cp1 = tmp_matrix * pColModel->boundingBox.min;
		CVector cp2 = tmp_matrix * CVector(pColModel->boundingBox.max.x, pColModel->boundingBox.min.y, pColModel->boundingBox.min.z);
		CVector cp3 = tmp_matrix * CVector(pColModel->boundingBox.min.x, pColModel->boundingBox.max.y, pColModel->boundingBox.min.z);
		CVector cp4 = tmp_matrix * CVector(pColModel->boundingBox.min.x, pColModel->boundingBox.min.y, pColModel->boundingBox.max.z);
		int16 collisions;
		CWorld::FindObjectsIntersectingAngledCollisionBox(pColModel->boundingBox, tmp_matrix, pos,
			Min(cp1.x, Min(cp2.x, Min(cp3.x, cp4.x))),
			Min(cp1.y, Min(cp2.y, Min(cp3.y, cp4.y))),
			Max(cp1.x, Max(cp2.x, Max(cp3.x, cp4.x))),
			Max(cp1.y, Max(cp2.y, Max(cp3.y, cp4.y))),
			&collisions, 2, nil, false, true, true, false, false);
		if (collisions > 0)
			obstacleInPath = true;
	}
	if (obstacleInPath) {
		UpdateCompareFlag(true);
		return 0;
	}
	pObject->SetHeading(DEGTORAD(newHeading));
	pObject->GetMatrix().UpdateRW();
	pObject->UpdateRwFrame();
	UpdateCompareFlag(newHeading == headingTarget); // using direct comparasion here is fine
	return 0;
}

int8 CRunningScript::SetVisibilityOfClosestObjectOfType()
{
	CollectParameters(&m_nIp, 6);
	CVector pos = *(CVector*)&ScriptParams[0];
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	float range = *(float*)&ScriptParams[3];
	int mi = ScriptParams[4] < 0 ? CTheScripts::UsedObjectArray[-ScriptParams[4]].index : ScriptParams[4];
	int16 total;
	CEntity* apEntities[16];
	CWorld::FindObjectsOfTypeInRange(mi, pos, range, true, &total, 16, apEntities, true, false, false, true, true);
	if (total == 0)
		CWorld::FindObjectsOfTypeInRangeSectorList(mi, CWorld::GetBigBuildingList(LEVEL_GENERIC), pos, range, true, &total, 16, apEntities);
	if (total == 0)
		CWorld::FindObjectsOfTypeInRangeSectorList(mi, CWorld::GetBigBuildingList(CTheZones::FindZoneForPoint(pos)), pos, range, true, &total, 16, apEntities);
	SetClosestEntityVisibility(range, total, apEntities, pos);
	return 0;
}

int8 CRunningScript::IsAreaOccupied()
{
	CollectParameters(&m_nIp, 11);
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float infZ = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	float supZ = *(float*)&ScriptParams[5];
	SwapBoundsIfReversed(infX, supX, 3, 0);
	SwapBoundsIfReversed(infY, supY, 4, 1);
	SwapBoundsIfReversed(infZ, supZ, 5, 2);
	int16 total;
	CWorld::FindObjectsIntersectingCube(CVector(infX, infY, infZ), CVector(supX, supY, supZ), &total, 2, nil,
		!!ScriptParams[6], !!ScriptParams[7], !!ScriptParams[8], !!ScriptParams[9], !!ScriptParams[10]);
	UpdateCompareFlag(total > 0);
	return 0;
}

int8 CRunningScript::IsExplosionInArea()
{
	CollectParameters(&m_nIp, 7);
	float infX = *(float*)&ScriptParams[1];
	float infY = *(float*)&ScriptParams[2];
	float infZ = *(float*)&ScriptParams[3];
	float supX = *(float*)&ScriptParams[4];
	float supY = *(float*)&ScriptParams[5];
	float supZ = *(float*)&ScriptParams[6];
	SwapBoundsIfReversed(infX, supX, 4, 1);
	SwapBoundsIfReversed(infY, supY, 5, 2);
	SwapBoundsIfReversed(infZ, supZ, 6, 3);
	UpdateCompareFlag(CExplosion::TestForExplosionInArea((eExplosionType)ScriptParams[0],
		{ infX, supX, infY, supY, infZ, supZ }));
	return 0;
}

int8 CRunningScript::IsExplosionInZone()
{
	CollectParameters(&m_nIp, 1);
	char zone[KEY_LENGTH_IN_SCRIPT];
	CTheScripts::ReadTextLabelFromScript(&m_nIp, zone);
	int zone_id = CTheZones::FindZoneByLabelAndReturnIndex(zone);
	if (zone_id != -1)
		m_nIp += KEY_LENGTH_IN_SCRIPT;
	CZone* pZone = CTheZones::GetZone(zone_id);
	UpdateCompareFlag(CExplosion::TestForExplosionInArea((eExplosionType)ScriptParams[0],
		{ pZone->minx, pZone->maxx, pZone->miny, pZone->maxy, pZone->minz, pZone->maxz }));
	return 0;
}

int8 CRunningScript::IsSniperBulletInArea()
{
	CollectParameters(&m_nIp, 6);
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float infZ = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	float supZ = *(float*)&ScriptParams[5];
	SwapBoundsIfReversed(infX, supX, 3, 0);
	SwapBoundsIfReversed(infY, supY, 4, 1);
	SwapBoundsIfReversed(infZ, supZ, 5, 2);
	UpdateCompareFlag(CBulletInfo::TestForSniperBullet(infX, supX, infY, supY, infZ, supZ));
	return 0;
}

int8 CRunningScript::ActivateMilitaryCrane()
{
	CollectParameters(&m_nIp, 10);
	float infX = *(float*)&ScriptParams[2];
	float infY = *(float*)&ScriptParams[3];
	float supX = *(float*)&ScriptParams[4];
	float supY = *(float*)&ScriptParams[5];
	SwapBoundsIfReversed(infX, supX, 4, 2);
	SwapBoundsIfReversed(infY, supY, 5, 3);
	CCranes::ActivateCrane(infX, supX, infY, supY,
		*(float*)&ScriptParams[6], *(float*)&ScriptParams[7], *(float*)&ScriptParams[8],
		DEGTORAD(*(float*)&ScriptParams[9]), false, true,
		*(float*)&ScriptParams[0], *(float*)&ScriptParams[1]);
	return 0;
}

int8 CRunningScript::DisplayText()
{
	CollectParameters(&m_nIp, 2);
	wchar* text = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtX = *(float*)&ScriptParams[0];
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtY = *(float*)&ScriptParams[1];
	uint16 len = CMessages::GetWideStringLength(text);
	for (uint16 i = 0; i < len; i++)
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_Text[i] = text[i];
	for (uint16 i = len; i < SCRIPT_TEXT_MAX_LENGTH; i++)
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_Text[i] = 0;
	++CTheScripts::NumberOfIntroTextLinesThisFrame;
	return 0;
}

int8 CRunningScript::PlaceObjectRelativeToCar()
{
	CollectParameters(&m_nIp, 5);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	script_assert(pVehicle);
	CVector offset = *(CVector*)&ScriptParams[2];
	CPhysical::PlacePhysicalRelativeToOtherPhysical(pVehicle, pObject, offset);
	return 0;
}

int8 CRunningScript::MakeScriptObjectTargettable()
{
	CollectParameters(&m_nIp, 1);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	CPlayerPed* pPlayerPed = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	script_assert(pPlayerPed);
	pPlayerPed->MakeObjectTargettable(ScriptParams[0]);
	return 0;
}

int8 CRunningScript::CreateFloatingPackage()
{
	CollectParameters(&m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
	ScriptParams[0] = CPickups::GenerateNewOne(pos, MI_FLOATPACKAGE1, PICKUP_FLOATINGPACKAGE, 0);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::SetCameraZoom()
{
	CollectParameters(&m_nIp, 1);
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED)
		TheCamera.SetZoomValueFollowPedScript(ScriptParams[0]);
	else if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING)
		TheCamera.SetZoomValueCamStringScript(ScriptParams[0]);
	return 0;
}

int8 CRunningScript::Set4RepeatedPhoneMessages()
{
	CollectParameters(&m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text3 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text4 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], text1, text2, text3, text4, nil, nil);
	return 0;
}

int8 CRunningScript::Set4PhoneMessages()
{
	CollectParameters(&m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text3 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text4 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], text1, text2, text3, text4, nil, nil);
	return 0;
}

int8 CRunningScript::Set3RepeatedPhoneMessages()
{
	CollectParameters(&m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text3 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], text1, text2, text3, nil, nil, nil);
	return 0;
}

int8 CRunningScript::Set3PhoneMessages()
{
	CollectParameters(&m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text3 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], text1, text2, text3, nil, nil, nil);
	return 0;
}
