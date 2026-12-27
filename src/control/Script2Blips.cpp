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

static void
AddOldBlipForEntity(CRunningScript *script, uint32 ip, eBlipType type)
{
	// Useless call.
	CRadar::GetActualBlipArrayIndex(script->CollectNextParameterWithoutIncreasingPC(ip));
	ScriptParams[0] = CRadar::SetEntityBlip(type, ScriptParams[0], ScriptParams[1], (eBlipDisplay)ScriptParams[2]);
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
	AddOldBlipForEntity(this, m_nIp, BLIP_CAR);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddBlipForCharOld()
{
	CollectParameters(&m_nIp, 3);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	AddOldBlipForEntity(this, m_nIp, BLIP_CHAR);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddBlipForObjectOld()
{
	CollectParameters(&m_nIp, 3);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	AddOldBlipForEntity(this, m_nIp, BLIP_OBJECT);
	StoreParameters(&m_nIp, 1);
	return 0;
}
