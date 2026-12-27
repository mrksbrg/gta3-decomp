#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Cranes.h"
#include "Darkel.h"
#include "Garages.h"
#include "ParticleObject.h"
#include "Pools.h"
#include "Radar.h"

static void
ReturnSpriteBlip(int id, int32 sprite)
{
	CRadar::SetBlipSprite(id, sprite);
	ScriptParams[0] = id;
}

int8 CRunningScript::AddSpriteBlipForCar()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	int id = CRadar::SetEntityBlip(BLIP_CAR, ScriptParams[0], 0, BLIP_DISPLAY_BOTH);
	ReturnSpriteBlip(id, ScriptParams[1]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddSpriteBlipForChar()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	int id = CRadar::SetEntityBlip(BLIP_CHAR, ScriptParams[0], 1, BLIP_DISPLAY_BOTH);
	ReturnSpriteBlip(id, ScriptParams[1]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddSpriteBlipForObject()
{
	CollectParameters(&m_nIp, 2);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	int id = CRadar::SetEntityBlip(BLIP_OBJECT, ScriptParams[0], 6, BLIP_DISPLAY_BOTH);
	ReturnSpriteBlip(id, ScriptParams[1]);
	StoreParameters(&m_nIp, 1);
	return 0;
}
