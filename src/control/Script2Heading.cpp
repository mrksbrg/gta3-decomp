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
TurnPedToHeading(CPed *pPed)
{
	pPed->m_fRotationDest = pPed->m_fRotationCur = DEGTORAD(*(float*)&ScriptParams[1]);
	pPed->SetHeading(DEGTORAD(*(float*)&ScriptParams[1]));
}

static void
ReturnHeadingOfPed(CPed *pPed)
{
	float angle = pPed->bInVehicle ? pPed->m_pMyVehicle->GetForward().Heading() : pPed->GetForward().Heading();
	*(float*)&ScriptParams[0] = CGeneral::LimitAngle(RADTODEG(angle));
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

int8 CRunningScript::GetCharHeading()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	ReturnHeadingOfPed(pPed);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::GetPlayerHeading()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	ReturnHeadingOfPed(pPed);
	StoreParameters(&m_nIp, 1);
	return 0;
}
