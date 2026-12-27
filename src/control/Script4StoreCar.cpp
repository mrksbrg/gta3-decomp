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
