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
