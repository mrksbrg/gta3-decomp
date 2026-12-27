#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Replay.h"

int8 CRunningScript::SetPlayerCoordinates()
{
	CollectParameters(&m_nIp, 4);
	CVector pos = *(CVector*)&ScriptParams[1];
	int index = ScriptParams[0];
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	CPlayerPed* ped = CWorld::Players[index].m_pPed;
	if (!ped->bInVehicle) {
		pos.z += ped->GetDistanceFromCentreOfMassToBaseOfModel();
		ped->Teleport(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, ped);
		return 0;
	}
	pos.z += ped->m_pMyVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
	if (ped->m_pMyVehicle->IsBoat())
		ped->m_pMyVehicle->Teleport(pos);
	else
		ped->m_pMyVehicle->Teleport(pos);
	/* I'll keep this condition here but obviously it is absolutely pointless */
	/* It's clearly present in disassembly so it had to be in original code */
	CTheScripts::ClearSpaceForMissionEntity(pos, ped->m_pMyVehicle);
	return 0;
}

int8 CRunningScript::IsPlayerInArea3D()
{
	CollectParameters(&m_nIp, 8);
	CPlayerPed* ped = CWorld::Players[ScriptParams[0]].m_pPed;
	float x1 = *(float*)&ScriptParams[1];
	float y1 = *(float*)&ScriptParams[2];
	float z1 = *(float*)&ScriptParams[3];
	float x2 = *(float*)&ScriptParams[4];
	float y2 = *(float*)&ScriptParams[5];
	float z2 = *(float*)&ScriptParams[6];
	if (ped->bInVehicle)
		UpdateCompareFlag(ped->m_pMyVehicle->IsWithinArea(x1, y1, z1, x2, y2, z2));
	else
		UpdateCompareFlag(ped->IsWithinArea(x1, y1, z1, x2, y2, z2));
	if (ScriptParams[7])
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { x1, y1, x2, y2 }, (z1 + z2) / 2);
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugCube(x1, y1, z1, x2, y2, z2);
	return 0;
}

int8 CRunningScript::IsPlayerInArea2D()
{
	CollectParameters(&m_nIp, 6);
	CPlayerPed* ped = CWorld::Players[ScriptParams[0]].m_pPed;
	float x1 = *(float*)&ScriptParams[1];
	float y1 = *(float*)&ScriptParams[2];
	float x2 = *(float*)&ScriptParams[3];
	float y2 = *(float*)&ScriptParams[4];
	if (!ped->bInVehicle)
		UpdateCompareFlag(ped->IsWithinArea(x1, y1, x2, y2));
	else
		UpdateCompareFlag(ped->m_pMyVehicle->IsWithinArea(x1, y1, x2, y2));
	if (ScriptParams[5])
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { x1, y1, x2, y2 }, MAP_Z_LOW_LIMIT);
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugSquare(x1, y1, x2, y2);
	return 0;
}

int8 CRunningScript::GotoIfTrue()
{
	CollectParameters(&m_nIp, 1);
	if (m_bCondResult)
		SetIP(ScriptParams[0] >= 0 ? ScriptParams[0] : SIZE_MAIN_SCRIPT - ScriptParams[0]);
	/* Check COMMAND_GOTO note. */
	return 0;
}

int8 CRunningScript::GotoIfFalse()
{
	CollectParameters(&m_nIp, 1);
	if (!m_bCondResult)
		SetIP(ScriptParams[0] >= 0 ? ScriptParams[0] : SIZE_MAIN_SCRIPT - ScriptParams[0]);
	/* Check COMMAND_GOTO note. */
	return 0;
}

int8 CRunningScript::Gosub()
{
	CollectParameters(&m_nIp, 1);
	script_assert(m_nStackPointer < MAX_STACK_DEPTH);
	m_anStack[m_nStackPointer++] = m_nIp;
	SetIP(ScriptParams[0] >= 0 ? ScriptParams[0] : SIZE_MAIN_SCRIPT - ScriptParams[0]);
	return 0;
}

int8 CRunningScript::SetLvarFloat()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
	CollectParameters(&m_nIp, 1);
	*(float*)ptr = *(float*)&ScriptParams[0];
	return 0;
}

int8 CRunningScript::AddValToIntLvar()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
	CollectParameters(&m_nIp, 1);
	*ptr += ScriptParams[0];
	return 0;
}

int8 CRunningScript::AddValToFloatLvar()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
	CollectParameters(&m_nIp, 1);
	*(float*)ptr += *(float*)&ScriptParams[0];
	return 0;
}

int8 CRunningScript::SubValFromIntVar()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CollectParameters(&m_nIp, 1);
	*ptr -= ScriptParams[0];
	return 0;
}

int8 CRunningScript::SubValFromIntLvar()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
	CollectParameters(&m_nIp, 1);
	*ptr -= ScriptParams[0];
	return 0;
}

int8 CRunningScript::SubValFromFloatLvar()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
	CollectParameters(&m_nIp, 1);
	*(float*)ptr -= *(float*)&ScriptParams[0];
	return 0;
}

int8 CRunningScript::MultIntLvarByVal()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
	CollectParameters(&m_nIp, 1);
	*ptr *= ScriptParams[0];
	return 0;
}

int8 CRunningScript::MultFloatLvarByVal()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
	CollectParameters(&m_nIp, 1);
	*(float*)ptr *= *(float*)&ScriptParams[0];
	return 0;
}

int8 CRunningScript::DivIntLvarByVal()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
	CollectParameters(&m_nIp, 1);
	*ptr /= ScriptParams[0];
	return 0;
}

int8 CRunningScript::DivFloatLvarByVal()
{
	int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
	CollectParameters(&m_nIp, 1);
	*(float*)ptr /= *(float*)&ScriptParams[0];
	return 0;
}

int8 CRunningScript::IsIntLvarGreaterThanIntVar()
{
	int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
	int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	UpdateCompareFlag(*ptr1 > *ptr2);
	return 0;
}

int8 CRunningScript::IsIntVarGreaterThanIntLvar()
{
	int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
	UpdateCompareFlag(*ptr1 > *ptr2);
	return 0;
}
