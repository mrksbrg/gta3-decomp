#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "AnimBlendAssociation.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "General.h"
#include "Heli.h"
#include "Hud.h"
#include "ParticleObject.h"
#include "Phones.h"
#include "Pools.h"
#include "RpAnimBlend.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "World.h"
#include "Zones.h"

static CEntity *
FindClosestEntity(float radius, int16 total, CEntity **apEntities, const CVector &pos)
{
	CEntity* pClosestEntity = nil;
	float min_dist = 2.0f * radius;
	for (int i = 0; i < total; i++) {
		float dist = (apEntities[i]->GetPosition() - pos).Magnitude();
		if (dist < min_dist) {
			min_dist = dist;
			pClosestEntity = apEntities[i];
		}
	}
	return pClosestEntity;
}

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static void
SwapIfReversed(float &inf, float &sup)
{
	if (inf > sup) {
		float tmp = inf;
		inf = sup;
		sup = tmp;
	}
}

static bool
IsHelpTextSkippedWithMouse(uint32 ip)
{
	return CCamera::m_bUseMouse3rdPerson && (
		strcmp((char*)&CTheScripts::ScriptSpace[ip], "HELP15") == 0 ||
		strcmp((char*)&CTheScripts::ScriptSpace[ip], "GUN_2A") == 0 ||
		strcmp((char*)&CTheScripts::ScriptSpace[ip], "GUN_3A") == 0 ||
		strcmp((char*)&CTheScripts::ScriptSpace[ip], "GUN_4A") == 0);
}

int8 CRunningScript::CreateRandomCarForCarPark()
{
	CollectParameters(&m_nIp, 4);
	if (CCarCtrl::NumRandomCars >= 30)
		return 0;
	int attempts;
	int model = -1;
	int index = CGeneral::GetRandomNumberInRange(0, 50);
	for (attempts = 0; attempts < 50; attempts++) {
		if (model != -1)
			break;
		model = CStreaming::ms_vehiclesLoaded[index];
		if (model == -1)
			continue;
		// desperatly want to believe this was inlined :|
		CBaseModelInfo* pInfo = CModelInfo::GetModelInfo(model);
		script_assert(pInfo->GetModelType() == MITYPE_VEHICLE);
		CVehicleModelInfo* pVehicleInfo = (CVehicleModelInfo*)pInfo;
		if (pVehicleInfo->m_vehicleType == VEHICLE_TYPE_CAR) {
			switch (model) {
			case MI_LANDSTAL:
			case MI_LINERUN:
			case MI_FIRETRUCK:
			case MI_TRASH:
			case MI_STRETCH:
			case MI_MULE:
			case MI_AMBULAN:
			case MI_FBICAR:
			case MI_MRWHOOP:
			case MI_BFINJECT:
			case MI_CORPSE:
			case MI_POLICE:
			case MI_ENFORCER:
			case MI_SECURICA:
			case MI_PREDATOR:
			case MI_BUS:
			case MI_RHINO:
			case MI_BARRACKS:
			case MI_TRAIN:
			case MI_CHOPPER:
			case MI_DODO:
			case MI_COACH:
			case MI_RCBANDIT:
			case MI_BELLYUP:
			case MI_MRWONGS:
			case MI_MAFIA:
			case MI_YARDIE:
			case MI_YAKUZA:
			case MI_DIABLOS:
			case MI_COLUMB:
			case MI_HOODS:
			case MI_AIRTRAIN:
			case MI_DEADDODO:
			case MI_SPEEDER:
			case MI_REEFER:
			case MI_PANLANT:
			case MI_FLATBED:
			case MI_YANKEE:
			case MI_ESCAPE:
			case MI_BORGNINE:
			case MI_TOYZ:
			case MI_GHOST:
			case MI_MIAMI_RCBARON:
			case MI_MIAMI_RCRAIDER:
				model = -1;
				break;
			case MI_IDAHO:
			case MI_STINGER:
			case MI_PEREN:
			case MI_SENTINEL:
			case MI_PATRIOT:
			case MI_MANANA:
			case MI_INFERNUS:
			case MI_BLISTA:
			case MI_PONY:
			case MI_CHEETAH:
			case MI_MOONBEAM:
			case MI_ESPERANT:
			case MI_TAXI:
			case MI_KURUMA:
			case MI_BOBCAT:
			case MI_BANSHEE:
			case MI_CABBIE:
			case MI_STALLION:
			case MI_RUMPO:
			case 151:
			case 152:
			case 153:
				break;
			default:
				printf("CREATE_RANDOM_CAR_FOR_CAR_PARK - Unknown car model %d\n", CStreaming::ms_vehiclesLoaded[index]);
				model = -1;
				break;
			}
		}
		else
			model = -1;
		if (++index >= 50)
			index = 0;
	}
	if (model == -1)
		return 0;
	CVehicle* car;
	if (!CModelInfo::IsBikeModel(model))
		car = new CAutomobile(model, RANDOM_VEHICLE);
	CVector pos = *(CVector*)&ScriptParams[0];
	pos.z += car->GetDistanceFromCentreOfMassToBaseOfModel();
	car->SetPosition(pos);
	car->SetHeading(DEGTORAD(*(float*)&ScriptParams[3]));
	CTheScripts::ClearSpaceForMissionEntity(pos, car);
	car->SetStatus(STATUS_ABANDONED);
	car->bIsLocked = false;
	car->bIsCarParkVehicle = true;
	CCarCtrl::JoinCarWithRoadSystem(car);
	car->AutoPilot.m_nCarMission = MISSION_NONE;
	car->AutoPilot.m_nTempAction = TEMPACT_NONE;
	car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
	car->AutoPilot.m_nCruiseSpeed = car->AutoPilot.m_fMaxTrafficSpeed = 9.0f;
	car->AutoPilot.m_nCurrentLane = car->AutoPilot.m_nNextLane = 0;
	car->bEngineOn = false;
	car->m_nZoneLevel = CTheZones::GetLevelFromPosition(&pos);
	CWorld::Add(car);
	return 0;
}

int8 CRunningScript::SwapNearestBuildingModel()
{
	CollectParameters(&m_nIp, 6);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	float radius = *(float*)&ScriptParams[3];
	int mi1 = ScriptParams[4] >= 0 ? ScriptParams[4] : CTheScripts::UsedObjectArray[-ScriptParams[4]].index;
	int mi2 = ScriptParams[5] >= 0 ? ScriptParams[5] : CTheScripts::UsedObjectArray[-ScriptParams[5]].index;
	int16 total;
	CEntity* apEntities[16];
	CWorld::FindObjectsOfTypeInRange(mi1, pos, radius, true, &total, 16, apEntities, true, false, false, false, false);
	if (total == 0)
		CWorld::FindObjectsOfTypeInRangeSectorList(mi1, CWorld::GetBigBuildingList(LEVEL_GENERIC), pos, radius, true, &total, 16, apEntities);
	if (total == 0)
		CWorld::FindObjectsOfTypeInRangeSectorList(mi1, CWorld::GetBigBuildingList(CTheZones::FindZoneForPoint(pos)), pos, radius, true, &total, 16, apEntities);
	CEntity *pClosestEntity = FindClosestEntity(radius, total, apEntities, pos);
	if (!pClosestEntity) {
		printf("Failed to find building\n");
		return 0;
	}
	CBuilding* pReplacedBuilding = ((CBuilding*)pClosestEntity);
	pReplacedBuilding->ReplaceWithNewModel(mi2);
	CTheScripts::AddToBuildingSwapArray(pReplacedBuilding, mi1, mi2);
	return 0;
}

int8 CRunningScript::RemoveParticleEffectsInArea()
{
	CollectParameters(&m_nIp, 6);
	float x1 = *(float*)&ScriptParams[0];
	float y1 = *(float*)&ScriptParams[1];
	float z1 = *(float*)&ScriptParams[2];
	float x2 = *(float*)&ScriptParams[3];
	float y2 = *(float*)&ScriptParams[4];
	float z2 = *(float*)&ScriptParams[5];
	CParticleObject* tmp = CParticleObject::pCloseListHead;
	while (tmp) {
		CParticleObject* next = tmp->m_pNext;
		if (tmp->IsWithinArea(x1, y1, z1, x2, y2, z2))
			tmp->RemoveObject();
		tmp = next;
	}
	tmp = CParticleObject::pFarListHead;
	while (tmp) {
		CParticleObject* next = tmp->m_pNext;
		if (tmp->IsWithinArea(x1, y1, z1, x2, y2, z2))
			tmp->RemoveObject();
		tmp = next;
	}
	return 0;
}

int8 CRunningScript::SetObjectDynamic()
{
	CollectParameters(&m_nIp, 2);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	if (ScriptParams[1]) {
		if (pObject->bIsStatic) {
			pObject->SetIsStatic(false);
			pObject->AddToMovingList();
		}
	}
	else {
		if (!pObject->bIsStatic) {
			pObject->SetIsStatic(true);
			pObject->RemoveFromMovingList();
		}
	}
	return 0;
}

int8 CRunningScript::AddMovingParticleEffect()
{
	CollectParameters(&m_nIp, 12);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	float size = Max(0.0f, *(float*)&ScriptParams[7]);
	eParticleObjectType type = (eParticleObjectType)ScriptParams[0];
	RwRGBA color;
	if (type == POBJECT_SMOKE_TRAIL){
		color.alpha = -1;
		color.red = ScriptParams[8];
		color.green = ScriptParams[9];
		color.blue = ScriptParams[10];
	}else{
		color.alpha = color.red = color.blue = color.green = 0;
	}
	CVector target = *(CVector*)&ScriptParams[4];
	CParticleObject::AddObject(type, pos, target, size, ScriptParams[11], color, 1);
	return 0;
}

int8 CRunningScript::TurnCarToFaceCoord()
{
	CollectParameters(&m_nIp, 3);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	const CVector& pos = pVehicle->GetPosition();
	float heading = CGeneral::GetATanOfXY(pos.x - *(float*)&ScriptParams[1], pos.y - *(float*)&ScriptParams[2]) + HALFPI;
	if (heading > TWOPI)
		heading -= TWOPI;
	pVehicle->SetHeading(heading);
	return 0;
}

int8 CRunningScript::SetCharAnimSpeed()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CAnimBlendAssociation* pAssoc = RpAnimBlendClumpGetFirstAssociation(pPed->GetClump());
	if (pAssoc)
		pAssoc->speed = *(float*)&ScriptParams[1];
	return 0;
}

int8 CRunningScript::StoreCarCharIsInNoSave()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVehicle* pVehicle = pPed->bInVehicle ? pPed->m_pMyVehicle : nil;
	ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pVehicle);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::StoreCarPlayerIsInNoSave()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	CVehicle* pVehicle = pPed->bInVehicle ? pPed->m_pMyVehicle : nil;
	ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pVehicle);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::PrintHelp()
{
	if (IsHelpTextSkippedWithMouse(m_nIp)) {
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		return 0;
	}
	wchar* text = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	CHud::SetHelpMessage(text, false);
	return 0;
}

int8 CRunningScript::IsPointObscuredByAMissionEntity()
{
	CollectParameters(&m_nIp, 6);
	float infX = *(float*)&ScriptParams[0] - *(float*)&ScriptParams[3];
	float supX = *(float*)&ScriptParams[0] + *(float*)&ScriptParams[3];
	float infY = *(float*)&ScriptParams[1] - *(float*)&ScriptParams[4];
	float supY = *(float*)&ScriptParams[1] + *(float*)&ScriptParams[4];
	float infZ = *(float*)&ScriptParams[2] - *(float*)&ScriptParams[5];
	float supZ = *(float*)&ScriptParams[2] + *(float*)&ScriptParams[5];
	SwapIfReversed(infX, supX);
	SwapIfReversed(infY, supY);
	SwapIfReversed(infZ, supZ);
	int16 total;
	CWorld::FindMissionEntitiesIntersectingCube(CVector(infX, infY, infZ), CVector(supX, supY, supZ), &total, 2, nil, true, true, true);
	UpdateCompareFlag(total > 0);
	return 0;
}

int8 CRunningScript::RemoveTextureDictionary()
{
	for (int i = 0; i < ARRAY_SIZE(CTheScripts::ScriptSprites); i++)
		CTheScripts::ScriptSprites[i].Delete();
	CTxdStore::RemoveTxd(CTxdStore::FindTxdSlot("script"));
	return 0;
}

int8 CRunningScript::GrabCatalinaHeli()
{
	CHeli* pHeli = CHeli::FindPointerToCatalinasHeli();
	ScriptParams[0] = pHeli ? CPools::GetVehiclePool()->GetIndex(pHeli) : -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::Set6RepeatedPhoneMessages()
{
	CollectParameters(&m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text3 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text4 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text5 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text6 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], text1, text2, text3, text4, text5, text6);
	return 0;
}

int8 CRunningScript::Set6PhoneMessages()
{
	CollectParameters(&m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text3 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text4 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text5 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text6 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], text1, text2, text3, text4, text5, text6);
	return 0;
}

int8 CRunningScript::Set5RepeatedPhoneMessages()
{
	CollectParameters(&m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text3 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text4 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text5 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], text1, text2, text3, text4, text5, nil);
	return 0;
}

int8 CRunningScript::Set5PhoneMessages()
{
	CollectParameters(&m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text3 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text4 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text5 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], text1, text2, text3, text4, text5, nil);
	return 0;
}

int8 CRunningScript::DrawSprite()
{
	CollectParameters(&m_nIp, 9);
	CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].m_bIsUsed = true;
	CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].m_nTextureId = ScriptParams[0] - 1;
	CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].m_sRect = CRect(
		*(float*)&ScriptParams[1], *(float*)&ScriptParams[2], *(float*)&ScriptParams[1] + *(float*)&ScriptParams[3], *(float*)&ScriptParams[2] + *(float*)&ScriptParams[4]);
	CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].m_sColor = CRGBA(ScriptParams[5], ScriptParams[6], ScriptParams[7], ScriptParams[8]);
	CTheScripts::NumberOfIntroRectanglesThisFrame++;
	return 0;
}
