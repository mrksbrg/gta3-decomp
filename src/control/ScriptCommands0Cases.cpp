#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Replay.h"
#include "Streaming.h"

static void
LoadPlayerModel()
{
	if (!CStreaming::HasModelLoaded(MI_PLAYER)) {
		CStreaming::RequestSpecialModel(MI_PLAYER, "player", STREAMFLAGS_DONT_REMOVE | STREAMFLAGS_DEPENDENCY);
		CStreaming::LoadAllRequestedModels(false);
	}
}

int8 CRunningScript::CreatePlayer()
{
	CollectParameters(&m_nIp, 4);
	int32 index = ScriptParams[0];
	script_assert(index < 1); /* Constant? Also no more double player glitch */
	printf("&&&&&&&&&&&&&Creating player: %d\n", index);
	LoadPlayerModel();
	CPlayerPed::SetupPlayerPed(index);
	CWorld::Players[index].m_pPed->CharCreatedBy = MISSION_CHAR;
	CPlayerPed::DeactivatePlayerPed(index);
	CVector pos = *(CVector*)&ScriptParams[1];
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	pos.z += CWorld::Players[index].m_pPed->GetDistanceFromCentreOfMassToBaseOfModel();
	CWorld::Players[index].m_pPed->SetPosition(pos);
	CTheScripts::ClearSpaceForMissionEntity(pos, CWorld::Players[index].m_pPed);
	CPlayerPed::ReactivatePlayerPed(index);
	ScriptParams[0] = index;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::GetPlayerCoordinates()
{
	CVector pos;
	CollectParameters(&m_nIp, 1);
	if (CWorld::Players[ScriptParams[0]].m_pPed->bInVehicle)
		pos = CWorld::Players[ScriptParams[0]].m_pPed->m_pMyVehicle->GetPosition();
	else
		pos = CWorld::Players[ScriptParams[0]].m_pPed->GetPosition();
	*(CVector*)&ScriptParams[0] = pos;
	StoreParameters(&m_nIp, 3);
	return 0;
}

int8 CRunningScript::SetVarFloat()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CollectParameters(&m_nIp, 1);
	*(float*)ptr = *(float*)&ScriptParams[0];
	return 0;
}

int8 CRunningScript::AddValToIntVar()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CollectParameters(&m_nIp, 1);
	*ptr += ScriptParams[0];
	return 0;
}

int8 CRunningScript::AddValToFloatVar()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CollectParameters(&m_nIp, 1);
	*(float*)ptr += *(float*)&ScriptParams[0];
	return 0;
}

int8 CRunningScript::SubValFromFloatVar()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CollectParameters(&m_nIp, 1);
	*(float*)ptr -= *(float*)&ScriptParams[0];
	return 0;
}

int8 CRunningScript::MultIntVarByVal()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CollectParameters(&m_nIp, 1);
	*ptr *= ScriptParams[0];
	return 0;
}

int8 CRunningScript::MultFloatVarByVal()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CollectParameters(&m_nIp, 1);
	*(float*)ptr *= *(float*)&ScriptParams[0];
	return 0;
}

int8 CRunningScript::DivIntVarByVal()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CollectParameters(&m_nIp, 1);
	*ptr /= ScriptParams[0];
	return 0;
}

int8 CRunningScript::DivFloatVarByVal()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CollectParameters(&m_nIp, 1);
	*(float*)ptr /= *(float*)&ScriptParams[0];
	return 0;
}

int8 CRunningScript::IsIntVarGreaterThanIntVar()
{
	int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	UpdateCompareFlag(*ptr1 > *ptr2);
	return 0;
}

int8 CRunningScript::IsFloatVarGreaterThanNumber()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(*(float*)ptr > *(float*)&ScriptParams[0]);
	return 0;
}

int8 CRunningScript::IsNumberGreaterThanFloatVar()
{
	CollectParameters(&m_nIp, 1);
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	UpdateCompareFlag(*(float*)&ScriptParams[0] > *(float*)ptr);
	return 0;
}

int8 CRunningScript::IsFloatVarGreaterThanFloatVar()
{
	int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	UpdateCompareFlag(*(float*)ptr1 > *(float*)ptr2);
	return 0;
}

int8 CRunningScript::IsNumberGreaterOrEqualToIntVar()
{
	CollectParameters(&m_nIp, 1);
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	UpdateCompareFlag(ScriptParams[0] >= *ptr);
	return 0;
}

int8 CRunningScript::IsIntVarEqualToNumber()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(*ptr == ScriptParams[0]);
	return 0;
}

int8 CRunningScript::IsIntVarEqualToIntVar()
{
	int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	UpdateCompareFlag(*ptr1 == *ptr2);
	return 0;
}
