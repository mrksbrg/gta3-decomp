#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "CarGen.h"
#include "DMAudio.h"
#include "General.h"
#include "Pools.h"
#include "Radar.h"
#include "Shadows.h"
#include "World.h"
#include "Zones.h"

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static void
ReturnBlipOfNormalSize(int handle)
{
	CRadar::ChangeBlipScale(handle, 3);
	ScriptParams[0] = handle;
}

static cAudioScriptObject*
CreateAudioScriptObject(void)
{
	cAudioScriptObject* obj = new cAudioScriptObject();
	obj->Posn = *(CVector*)&ScriptParams[0];
	obj->AudioId = ScriptParams[3];
	return obj;
}

static void
TurnPedToHeading(CPed *pPed)
{
	pPed->m_fRotationDest = pPed->m_fRotationCur = DEGTORAD(*(float*)&ScriptParams[1]);
	pPed->SetHeading(DEGTORAD(*(float*)&ScriptParams[1]));
}

int8 CRunningScript::AddOneOffSound()
{
	CollectParameters(&m_nIp, 4);
	switch (ScriptParams[3]) {
	case SCRIPT_SOUND_EVIDENCE_PICKUP:
		DMAudio.PlayFrontEndSound(SOUND_EVIDENCE_PICKUP, 0);
		return 0;
	case SCRIPT_SOUND_UNLOAD_GOLD:
		DMAudio.PlayFrontEndSound(SOUND_UNLOAD_GOLD, 0);
		return 0;
	case SCRIPT_SOUND_PART_MISSION_COMPLETE:
		DMAudio.PlayFrontEndSound(SOUND_PART_MISSION_COMPLETE, 0);
		return 0;
	case SCRIPT_SOUND_RACE_START_3:
		DMAudio.PlayFrontEndSound(SOUND_RACE_START_3, 0);
		return 0;
	case SCRIPT_SOUND_RACE_START_2:
		DMAudio.PlayFrontEndSound(SOUND_RACE_START_2, 0);
		return 0;
	case SCRIPT_SOUND_RACE_START_1:
		DMAudio.PlayFrontEndSound(SOUND_RACE_START_1, 0);
		return 0;
	case SCRIPT_SOUND_RACE_START_GO:
		DMAudio.PlayFrontEndSound(SOUND_RACE_START_GO, 0);
		return 0;
	default:
		break;
	}
#ifdef FIX_BUGS
	/* BUG: if audio is not initialized, this object will not be freed. */
	if (!DMAudio.IsAudioInitialised())
		return 0;
#endif
	cAudioScriptObject* obj = CreateAudioScriptObject();
	obj->AudioEntity = AEHANDLE_NONE;
	DMAudio.CreateOneShotScriptObject(obj);
	return 0;
}

int8 CRunningScript::IsCarDeadInArea3D()
{
	CollectParameters(&m_nIp, 8);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	float x1 = *(float*)&ScriptParams[1];
	float y1 = *(float*)&ScriptParams[2];
	float z1 = *(float*)&ScriptParams[3];
	float x2 = *(float*)&ScriptParams[4];
	float y2 = *(float*)&ScriptParams[5];
	float z2 = *(float*)&ScriptParams[6];
	UpdateCompareFlag(pVehicle->GetStatus() == STATUS_WRECKED &&
		pVehicle->IsWithinArea(x1, y1, z1, x2, y2, z2));
	if (ScriptParams[7])
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { x1, y1, x2, y2 }, (z1 + z2) / 2);
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugCube(x1, y1, z1, x2, y2, z2);
	return 0;
}

int8 CRunningScript::IsCarDeadInArea2D()
{
	CollectParameters(&m_nIp, 6);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	float x1 = *(float*)&ScriptParams[1];
	float y1 = *(float*)&ScriptParams[2];
	float x2 = *(float*)&ScriptParams[3];
	float y2 = *(float*)&ScriptParams[4];
	UpdateCompareFlag(pVehicle->GetStatus() == STATUS_WRECKED &&
		pVehicle->IsWithinArea(x1, y1, x2, y2));
	if (ScriptParams[5])
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { x1, y1, x2, y2 }, MAP_Z_LOW_LIMIT);
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugSquare(x1, y1, x2, y2);
	return 0;
}

int8 CRunningScript::DrawShadow()
{
	CollectParameters(&m_nIp, 10);
	CVector pos = *(CVector*)&ScriptParams[1];
	float angle = *(float*)&ScriptParams[4];
	float length = *(float*)&ScriptParams[5];
	float x, y;
	if (angle != 0.0f){
		y = Cos(angle) * length;
		x = Sin(angle) * length;
	}else{
		y = length;
		x = 0.0f;
	}
	float frontX = -x;
	float frontY = y;
	float sideX = y;
	float sideY = x;
	/* Not very nicely named intermediate variables. */
	CShadows::StoreShadowToBeRendered(ScriptParams[0], &pos, frontX, frontY, sideX, sideY,
		ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9]);
	return 0;
}

int8 CRunningScript::SwitchCarGenerator()
{
	CollectParameters(&m_nIp, 2);
	CCarGenerator* pCarGen = &CTheCarGenerators::CarGeneratorArray[ScriptParams[0]];
	if (ScriptParams[1] == 0){
		pCarGen->SwitchOff();
	}else if (ScriptParams[1] <= 100){
		pCarGen->SwitchOn();
		pCarGen->SetUsesRemaining(ScriptParams[1]);
	}else{
		pCarGen->SwitchOn();
	}
	return 0;
}

int8 CRunningScript::IsCharInZone()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	char label[12];
	CTheScripts::ReadTextLabelFromScript(&m_nIp, label);
	int zone = CTheZones::FindZoneByLabelAndReturnIndex(label);
	if (zone != -1)
		m_nIp += KEY_LENGTH_IN_SCRIPT;
	CVector pos = pPed->bInVehicle ? pPed->m_pMyVehicle->GetPosition() : pPed->GetPosition();
	UpdateCompareFlag(CTheZones::PointLiesWithinZone(&pos, CTheZones::GetZone(zone)));
	return 0;
}

int8 CRunningScript::SetCharHeading()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	if (pPed->bInVehicle) {
		// Is script_assertion required?
		return 0;
	}
	TurnPedToHeading(pPed);
	return 0;
}

int8 CRunningScript::SetPlayerHeading()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	if (pPed->bInVehicle){
		// Is script_assertion required?
		return 0;
	}
	TurnPedToHeading(pPed);
	return 0;
}

int8 CRunningScript::RemoveSound()
{
	CollectParameters(&m_nIp, 1);
	cAudioScriptObject* obj = CPools::GetAudioScriptObjectPool()->GetAt(ScriptParams[0]);
	if (!obj){
		debug("REMOVE_SOUND - Sound doesn't exist\n");
		return 0;
	}
	DMAudio.DestroyLoopingScriptObject(obj->AudioEntity);
	delete obj;
	return 0;
}

int8 CRunningScript::IsCharTouchingObject()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	script_assert(pObject);
	CPhysical* pEntityToTest = pPed->bInVehicle ? (CPhysical*)pPed->m_pMyVehicle : pPed;
	UpdateCompareFlag(pEntityToTest->GetHasCollidedWith(pObject));
	return 0;
}

int8 CRunningScript::GetCharHeading()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	float angle = pPed->bInVehicle ? pPed->m_pMyVehicle->GetForward().Heading() : pPed->GetForward().Heading();
	*(float*)&ScriptParams[0] = CGeneral::LimitAngle(RADTODEG(angle));
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::IsPlayerTouchingObject()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	script_assert(pObject);
	CPhysical* pEntityToTest = pPed->bInVehicle ? (CPhysical*)pPed->m_pMyVehicle : pPed;
	UpdateCompareFlag(pEntityToTest->GetHasCollidedWith(pObject));
	return 0;
}

int8 CRunningScript::GetPlayerHeading()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	float angle = pPed->bInVehicle ? pPed->m_pMyVehicle->GetForward().Heading() : pPed->GetForward().Heading();
	*(float*)&ScriptParams[0] = CGeneral::LimitAngle(RADTODEG(angle));
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddBlipForObject()
{
	CollectParameters(&m_nIp, 1);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	// Useless call.
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	int handle = CRadar::SetEntityBlip(BLIP_OBJECT, ScriptParams[0], 6, BLIP_DISPLAY_BOTH);
	ReturnBlipOfNormalSize(handle);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddBlipForContactPoint()
{
	CollectParameters(&m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	// Useless call
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	int handle = CRadar::SetCoordBlip(BLIP_CONTACT_POINT, pos, 2, BLIP_DISPLAY_BOTH);
	ReturnBlipOfNormalSize(handle);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddBlipForCarOld()
{
	CollectParameters(&m_nIp, 3);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	// Useless call.
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	ScriptParams[0] = CRadar::SetEntityBlip(BLIP_CAR, ScriptParams[0], ScriptParams[1], (eBlipDisplay)ScriptParams[2]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddBlipForCharOld()
{
	CollectParameters(&m_nIp, 3);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	// Useless call.
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	ScriptParams[0] = CRadar::SetEntityBlip(BLIP_CHAR, ScriptParams[0], ScriptParams[1], (eBlipDisplay)ScriptParams[2]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddBlipForObjectOld()
{
	CollectParameters(&m_nIp, 3);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	// Useless call.
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	ScriptParams[0] = CRadar::SetEntityBlip(BLIP_OBJECT, ScriptParams[0], ScriptParams[1], (eBlipDisplay)ScriptParams[2]);
	StoreParameters(&m_nIp, 1);
	return 0;
}
