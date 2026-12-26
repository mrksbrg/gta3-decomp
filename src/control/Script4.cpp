#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "AnimBlendAssociation.h"
#include "BulletInfo.h"
#include "CarAI.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "Cranes.h"
#include "DMAudio.h"
#include "Darkel.h"
#include "Explosion.h"
#include "Fire.h"
#include "Frontend.h"
#include "Garages.h"
#include "General.h"
#include "Heli.h"
#include "Hud.h"
#include "Messages.h"
#include "ParticleObject.h"
#include "PedRoutes.h"
#include "Phones.h"
#include "Pickups.h"
#include "Plane.h"
#include "Pools.h"
#include "Population.h"
#include "Radar.h"
#include "Record.h"
#include "RpAnimBlend.h"
#include "Rubbish.h"
#include "SpecialFX.h"
#include "Stats.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "User.h"
#include "WaterLevel.h"
#include "World.h"
#include "Zones.h"
#include "Wanted.h"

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
RequestSpecialModelForPed(CRunningScript *runningScript)
{
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	char name[KEY_LENGTH_IN_SCRIPT];
	CTheScripts::ReadTextLabelFromScript(&runningScript->m_nIp, name);
	for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
		name[i] = tolower(name[i]);
	int mi = pPed->GetModelIndex();
	pPed->DeleteRwObject();
	if (pPed->IsPlayer())
		mi = 0;
	CStreaming::RequestSpecialModel(mi, name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
	runningScript->m_nIp += KEY_LENGTH_IN_SCRIPT;
	CWorld::Remove(pPed);
}

static void
SwapBoundsIfReversed(float &inf, float &sup, int32 infParam, int32 supParam)
{
	if (inf > sup) {
		inf = *(float*)&ScriptParams[infParam];
		sup = *(float*)&ScriptParams[supParam];
	}
}

static void
TurnIntoMissionCar(CVehicle* pVehicle)
{
	pVehicle->VehicleCreatedBy = MISSION_VEHICLE;
	++CCarCtrl::NumMissionCars;
	--CCarCtrl::NumRandomCars;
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

int8 CRunningScript::ProcessCommands800To899(int32 command)
{
	CMatrix tmp_matrix;
	switch (command) {
	case COMMAND_IS_CHAR_IN_PLAYERS_GROUP:
		return IsCharInPlayersGroup();
	case COMMAND_EXPLODE_CHAR_HEAD:
		return ExplodeCharHead();
	case COMMAND_EXPLODE_PLAYER_HEAD:
		return ExplodePlayerHead();
	case COMMAND_ANCHOR_BOAT:
	{
		CollectParameters(&m_nIp, 2);
		CBoat* pBoat = (CBoat*)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		script_assert(pBoat && pBoat->m_vehType == VEHICLE_TYPE_BOAT);
		pBoat->m_bIsAnchored = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_ZONE_GROUP:
	{
		char zone[KEY_LENGTH_IN_SCRIPT];
		CTheScripts::ReadTextLabelFromScript(&m_nIp, zone);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(&m_nIp, 2);
		int zone_id = CTheZones::FindZoneByLabelAndReturnIndex(zone);
		if (zone_id < 0) {
			printf("Couldn't find zone - %s\n", zone);
			return 0;
		}
		CTheZones::SetPedGroup(zone_id, ScriptParams[0], ScriptParams[1]);
		return 0;
	}
	case COMMAND_START_CAR_FIRE:
		return StartCarFire();
	case COMMAND_START_CHAR_FIRE:
		return StartCharFire();
	case COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_AREA:
		return GetRandomCarOfTypeInArea();
	case COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_ZONE:
	{
		char zone[KEY_LENGTH_IN_SCRIPT];
		CTheScripts::ReadTextLabelFromScript(&m_nIp, zone);
		int zone_id = CTheZones::FindZoneByLabelAndReturnIndex(zone);
		if (zone_id != -1)
			m_nIp += KEY_LENGTH_IN_SCRIPT;
		CZone* pZone = CTheZones::GetZone(zone_id);
		CollectParameters(&m_nIp, 1);
		int handle = -1;
		uint32 i = CPools::GetVehiclePool()->GetSize();
		while (i--) {
			CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
			if (!pVehicle)
				continue;
			if (ScriptParams[0] != pVehicle->GetModelIndex() && ScriptParams[0] >= 0)
				continue;
			if (pVehicle->VehicleCreatedBy != RANDOM_VEHICLE)
				continue;
			if (!CTheZones::PointLiesWithinZone(&pVehicle->GetPosition(), pZone))
				continue;
			handle = CPools::GetVehiclePool()->GetIndex(pVehicle);
			TurnIntoMissionCar(pVehicle);
			if (m_bIsMissionScript)
				CTheScripts::MissionCleanUp.AddEntityToList(handle, CLEANUP_CAR);
		}
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_HAS_RESPRAY_HAPPENED:
	{
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CGarages::HasResprayHappened(ScriptParams[0]));
		return 0;
	}
	case COMMAND_SET_CAMERA_ZOOM:
		return SetCameraZoom();
	case COMMAND_CREATE_PICKUP_WITH_AMMO:
		return CreatePickupWithAmmo();
	case COMMAND_SET_CAR_RAM_CAR:
		return SetCarRamCar();
	case COMMAND_SET_CAR_BLOCK_CAR:
		return SetCarBlockCar();
	case COMMAND_SET_CHAR_OBJ_CATCH_TRAIN:
	{
		CollectParameters(&m_nIp, 1);
		CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		script_assert(pPed);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_CATCH_TRAIN);
		return 0;
	}
#ifdef GTA_SCRIPT_COLLECTIVE
	case COMMAND_SET_COLL_OBJ_CATCH_TRAIN:
		CollectParameters(&m_nIp, 1);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_CATCH_TRAIN);
		return 0;
#endif
	case COMMAND_SET_PLAYER_NEVER_GETS_TIRED:
	{
		CollectParameters(&m_nIp, 2);
		CPlayerInfo* pPlayer = &CWorld::Players[ScriptParams[0]];
		pPlayer->m_bInfiniteSprint = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_PLAYER_FAST_RELOAD:
	{
		CollectParameters(&m_nIp, 2);
		CPlayerInfo* pPlayer = &CWorld::Players[ScriptParams[0]];
		pPlayer->m_bFastReload = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_CHAR_BLEEDING:
	{
		CollectParameters(&m_nIp, 2);
		CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		script_assert(pPed);
		pPed->bPedIsBleeding = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_CAR_FUNNY_SUSPENSION:
	{
		CollectParameters(&m_nIp, 2);
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		script_assert(pVehicle);
		// no action
		return 0;
	}
	case COMMAND_SET_CAR_BIG_WHEELS:
		return SetCarBigWheels();
	case COMMAND_SET_FREE_RESPRAYS:
		CollectParameters(&m_nIp, 1);
		CGarages::SetFreeResprays(ScriptParams[0] != 0);
		return 0;
	case COMMAND_SET_PLAYER_VISIBLE:
	{
		CollectParameters(&m_nIp, 2);
		CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		pPed->bIsVisible = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_CHAR_VISIBLE:
	{
		CollectParameters(&m_nIp, 2);
		CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		script_assert(pPed);
		pPed->bIsVisible = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_CAR_VISIBLE:
	{
		CollectParameters(&m_nIp, 2);
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		script_assert(pVehicle);
		pVehicle->bIsVisible = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_IS_AREA_OCCUPIED:
		return IsAreaOccupied();
	case COMMAND_START_DRUG_RUN:
		CPlane::CreateIncomingCesna();
		return 0;
	case COMMAND_HAS_DRUG_RUN_BEEN_COMPLETED:
		UpdateCompareFlag(CPlane::HasCesnaLanded());
		return 0;
	case COMMAND_HAS_DRUG_PLANE_BEEN_SHOT_DOWN:
		UpdateCompareFlag(CPlane::HasCesnaBeenDestroyed());
		return 0;
	case COMMAND_SAVE_PLAYER_FROM_FIRES:
		CollectParameters(&m_nIp, 1);
		gFireManager.ExtinguishPoint(CWorld::Players[ScriptParams[0]].GetPos(), 3.0f);
		return 0;
	case COMMAND_DISPLAY_TEXT:
		return DisplayText();
	case COMMAND_SET_TEXT_SCALE:
	{
		CollectParameters(&m_nIp, 2);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fScaleX = *(float*)&ScriptParams[0];
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fScaleY = *(float*)&ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_TEXT_COLOUR:
	{
		CollectParameters(&m_nIp, 4);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_sColor =
			CRGBA(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
		return 0;
	}
	case COMMAND_SET_TEXT_JUSTIFY:
	{
		CollectParameters(&m_nIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bJustify = (ScriptParams[0] != 0);
		return 0;
	}
	case COMMAND_SET_TEXT_CENTRE:
	{
		CollectParameters(&m_nIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bCentered = (ScriptParams[0] != 0);
		return 0;
	}
	case COMMAND_SET_TEXT_WRAPX:
	{
		CollectParameters(&m_nIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fWrapX = *(float*)&ScriptParams[0];
		return 0;
	}
	case COMMAND_SET_TEXT_CENTRE_SIZE:
	{
		CollectParameters(&m_nIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fCenterSize = *(float*)&ScriptParams[0];
		return 0;
	}
	case COMMAND_SET_TEXT_BACKGROUND:
	{
		CollectParameters(&m_nIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bBackground = (ScriptParams[0] != 0);
		return 0;
	}
	case COMMAND_SET_TEXT_BACKGROUND_COLOUR:
	{
		CollectParameters(&m_nIp, 4);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_sBackgroundColor =
			CRGBA(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
		return 0;
	}
	case COMMAND_SET_TEXT_BACKGROUND_ONLY_TEXT:
	{
		CollectParameters(&m_nIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bBackgroundOnly = (ScriptParams[0] != 0);
		return 0;
	}
	case COMMAND_SET_TEXT_PROPORTIONAL:
	{
		CollectParameters(&m_nIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bTextProportional = (ScriptParams[0] != 0);
		return 0;
	}
	case COMMAND_SET_TEXT_FONT:
	{
		CollectParameters(&m_nIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_nFont = ScriptParams[0];
		return 0;
	}
	case COMMAND_INDUSTRIAL_PASSED:
		CStats::IndustrialPassed = true;
		DMAudio.PlayRadioAnnouncement(STREAMED_SOUND_ANNOUNCE_COMMERCIAL_OPEN);
		return 0;
	case COMMAND_COMMERCIAL_PASSED:
		CStats::CommercialPassed = true;
		DMAudio.PlayRadioAnnouncement(STREAMED_SOUND_ANNOUNCE_SUBURBAN_OPEN);
		return 0;
	case COMMAND_SUBURBAN_PASSED:
		CStats::SuburbanPassed = true;
		return 0;
	case COMMAND_ROTATE_OBJECT:
		return RotateObject(tmp_matrix);
	case COMMAND_SLIDE_OBJECT:
		return SlideObject(tmp_matrix);
	case COMMAND_REMOVE_CHAR_ELEGANTLY:
		return RemoveCharElegantly();
	case COMMAND_SET_CHAR_STAY_IN_SAME_PLACE:
	{
		CollectParameters(&m_nIp, 2);
		CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		script_assert(pPed);
		pPed->bKindaStayInSamePlace = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_IS_NASTY_GAME:
		UpdateCompareFlag(CGame::nastyGame);
		return 0;
	case COMMAND_UNDRESS_CHAR:
	{
		CollectParameters(&m_nIp, 1);
		RequestSpecialModelForPed(this);
		return 0;
	}
	case COMMAND_DRESS_CHAR:
		return DressChar();
	case COMMAND_START_CHASE_SCENE:
		CollectParameters(&m_nIp, 1);
		CTimer::Suspend();
		CStreaming::DeleteAllRwObjects();
		CRecordDataForChase::StartChaseScene(*(float*)&ScriptParams[0]);
		CTimer::Resume();
		return 0;
	case COMMAND_STOP_CHASE_SCENE:
		CRecordDataForChase::CleanUpChaseScene();
		return 0;
	case COMMAND_IS_EXPLOSION_IN_AREA:
		return IsExplosionInArea();
	case COMMAND_IS_EXPLOSION_IN_ZONE:
		return IsExplosionInZone();
	case COMMAND_START_DRUG_DROP_OFF:
		CPlane::CreateDropOffCesna();
		return 0;
	case COMMAND_HAS_DROP_OFF_PLANE_BEEN_SHOT_DOWN:
		UpdateCompareFlag(CPlane::HasDropOffCesnaBeenShotDown());
		return 0;
	case COMMAND_FIND_DROP_OFF_PLANE_COORDINATES:
	{
		CVector pos = CPlane::FindDropOffCesnaCoordinates();
		*(CVector*)&ScriptParams[0] = pos;
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_CREATE_FLOATING_PACKAGE:
		return CreateFloatingPackage();
	case COMMAND_PLACE_OBJECT_RELATIVE_TO_CAR:
		return PlaceObjectRelativeToCar();
	case COMMAND_MAKE_OBJECT_TARGETTABLE:
		return MakeScriptObjectTargettable();
	case COMMAND_ADD_ARMOUR_TO_PLAYER:
	{
		CollectParameters(&m_nIp, 2);
		CPlayerPed* pPlayerPed = CWorld::Players[ScriptParams[0]].m_pPed;
		script_assert(pPlayerPed);
		pPlayerPed->m_fArmour = Clamp(pPlayerPed->m_fArmour + ScriptParams[1], 0.0f, 100.0f);
		return 0;
	}
	case COMMAND_ADD_ARMOUR_TO_CHAR:
	{
		CollectParameters(&m_nIp, 2);
		CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		script_assert(pPed);
		pPed->m_fArmour = Clamp(pPed->m_fArmour + ScriptParams[1], 0.0f, 100.0f);
		return 0;
	}
	case COMMAND_OPEN_GARAGE:
	{
		CollectParameters(&m_nIp, 1);
		CGarages::OpenGarage(ScriptParams[0]);
		return 0;
	}
	case COMMAND_CLOSE_GARAGE:
	{
		CollectParameters(&m_nIp, 1);
		CGarages::CloseGarage(ScriptParams[0]);
		return 0;
	}
	case COMMAND_WARP_CHAR_FROM_CAR_TO_COORD:
		return WarpCharFromCarToCoord();
	case COMMAND_SET_VISIBILITY_OF_CLOSEST_OBJECT_OF_TYPE:
		return SetVisibilityOfClosestObjectOfType();
	case COMMAND_HAS_CHAR_SPOTTED_CHAR:
		return HasCharSpottedChar();
	case COMMAND_SET_CHAR_OBJ_HAIL_TAXI:
	{
		CollectParameters(&m_nIp, 1);
		CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		script_assert(pPed);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_HAIL_TAXI);
		return 0;
	}
	case COMMAND_HAS_OBJECT_BEEN_DAMAGED:
	{
		CollectParameters(&m_nIp, 1);
		CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		script_assert(pObject);
		UpdateCompareFlag(pObject->bRenderDamaged || !pObject->bIsVisible);
		return 0;
	}
	case COMMAND_START_KILL_FRENZY_HEADSHOT:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(&m_nIp);
		CollectParameters(&m_nIp, 8);
		CDarkel::StartFrenzy((eWeaponType)ScriptParams[0], ScriptParams[1], ScriptParams[2],
			ScriptParams[3], text, ScriptParams[4], ScriptParams[5],
			ScriptParams[6], ScriptParams[7] != 0, true);
		return 0;
	}
	case COMMAND_ACTIVATE_MILITARY_CRANE:
		return ActivateMilitaryCrane();
	case COMMAND_WARP_PLAYER_INTO_CAR:
		return WarpPlayerIntoCar();
	case COMMAND_WARP_CHAR_INTO_CAR:
		return WarpCharIntoCar();
	//case COMMAND_SWITCH_CAR_RADIO:
	//case COMMAND_SET_AUDIO_STREAM:
	case COMMAND_PRINT_WITH_2_NUMBERS_BIG:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(&m_nIp);
		CollectParameters(&m_nIp, 4);
		CMessages::AddBigMessageWithNumber(text, ScriptParams[2], ScriptParams[3] - 1, ScriptParams[0], ScriptParams[1], -1, -1, -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_3_NUMBERS_BIG:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(&m_nIp);
		CollectParameters(&m_nIp, 5);
		CMessages::AddBigMessageWithNumber(text, ScriptParams[3], ScriptParams[4] - 1, ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_4_NUMBERS_BIG:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(&m_nIp);
		CollectParameters(&m_nIp, 6);
		CMessages::AddBigMessageWithNumber(text, ScriptParams[4], ScriptParams[5] - 1, ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_5_NUMBERS_BIG:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(&m_nIp);
		CollectParameters(&m_nIp, 7);
		CMessages::AddBigMessageWithNumber(text, ScriptParams[5], ScriptParams[6] - 1, ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_6_NUMBERS_BIG:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(&m_nIp);
		CollectParameters(&m_nIp, 8);
		CMessages::AddBigMessageWithNumber(text, ScriptParams[6], ScriptParams[7] - 1, ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5]);
		return 0;
	}
	case COMMAND_SET_CHAR_WAIT_STATE:
	{
		CollectParameters(&m_nIp, 3);
		CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		script_assert(pPed);
		pPed->SetWaitState((eWaitState)ScriptParams[1], ScriptParams[2] >= 0 ? &ScriptParams[2] : nil);
		return 0;
	}
	case COMMAND_SET_CAMERA_BEHIND_PLAYER:
		TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
		return 0;
	case COMMAND_SET_MOTION_BLUR:
		CollectParameters(&m_nIp, 1);
		TheCamera.SetMotionBlur(0, 0, 0, 0, ScriptParams[0]);
		return 0;
	case COMMAND_PRINT_STRING_IN_STRING:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(&m_nIp);
		wchar* string = CTheScripts::GetTextByKeyFromScript(&m_nIp);
		CollectParameters(&m_nIp, 2);
		CMessages::AddMessageWithString(text, ScriptParams[0], ScriptParams[1], string);
		return 0;
	}
	case COMMAND_CREATE_RANDOM_CHAR:
		return CreateRandomChar();
	case COMMAND_SET_CHAR_OBJ_STEAL_ANY_CAR:
		return SetCharObjStealAnyCar();
	case COMMAND_SET_2_REPEATED_PHONE_MESSAGES:
	{
		CollectParameters(&m_nIp, 1);
		wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
		wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
		gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], text1, text2, nil, nil, nil, nil);
		return 0;
	}
	case COMMAND_SET_2_PHONE_MESSAGES:
	{
		CollectParameters(&m_nIp, 1);
		wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
		wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
		gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], text1, text2, nil, nil, nil, nil);
		return 0;
	}
	case COMMAND_SET_3_REPEATED_PHONE_MESSAGES:
		return Set3RepeatedPhoneMessages();
	case COMMAND_SET_3_PHONE_MESSAGES:
		return Set3PhoneMessages();
	case COMMAND_SET_4_REPEATED_PHONE_MESSAGES:
		return Set4RepeatedPhoneMessages();
	case COMMAND_SET_4_PHONE_MESSAGES:
		return Set4PhoneMessages();
	case COMMAND_IS_SNIPER_BULLET_IN_AREA:
		return IsSniperBulletInArea();
	case COMMAND_GIVE_PLAYER_DETONATOR:
		CGarages::GivePlayerDetonator();
		return 0;
#ifdef GTA_SCRIPT_COLLECTIVE
	case COMMAND_SET_COLL_OBJ_STEAL_ANY_CAR:
		CollectParameters(&m_nIp, 1);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_STEAL_ANY_CAR);
		return 0;
#endif
	case COMMAND_SET_OBJECT_VELOCITY:
	{
		CollectParameters(&m_nIp, 4);
		CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		script_assert(pObject);
		pObject->SetMoveSpeed(*(CVector*)&ScriptParams[1] * METERS_PER_SECOND_TO_GAME_SPEED);
		return 0;
	}
	case COMMAND_SET_OBJECT_COLLISION:
	{
		CollectParameters(&m_nIp, 2);
		CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		script_assert(pObject);
		pObject->bUsesCollision = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_IS_ICECREAM_JINGLE_ON:
		return IsIcecreamJingleOn();
	default:
		script_assert(0);
	}
	return -1;
}
