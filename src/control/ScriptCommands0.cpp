#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Camera.h"
#ifdef MISSION_REPLAY
#include "GenericGameStorage.h"
#endif
#include "Replay.h"
#include "Streaming.h"

extern float oldTargetX;
extern float oldTargetY;

static void
SetIntVariable(CRunningScript *script, uint32 type)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, type);
	script->CollectParameters(&script->m_nIp, 1);
	*ptr = ScriptParams[0];
}

static void
CompareIntVariableGreater(CRunningScript *script, uint32 type)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, type);
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(*ptr > ScriptParams[0]);
}

static void
CompareNumberGreaterThanIntVariable(CRunningScript *script, uint32 type)
{
	script->CollectParameters(&script->m_nIp, 1);
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, type);
	script->UpdateCompareFlag(ScriptParams[0] > *ptr);
}

static void
CompareIntVariableGreaterOrEqual(CRunningScript *script, uint32 type)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, type);
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(*ptr >= ScriptParams[0]);
}

static void
PassArgumentToNewScript(CRunningScript *script, int8 type, CRunningScript *pNew, int i)
{
	float tmp;
	switch (type) {
	case ARGUMENT_INT32:
		pNew->m_anLocalVariables[i] = CTheScripts::Read4BytesFromScript(&script->m_nIp);
		break;
	case ARGUMENT_GLOBALVAR:
		pNew->m_anLocalVariables[i] = *(int32*)&CTheScripts::ScriptSpace[(uint16)CTheScripts::Read2BytesFromScript(&script->m_nIp)];
		break;
	case ARGUMENT_LOCALVAR:
		pNew->m_anLocalVariables[i] = script->m_anLocalVariables[CTheScripts::Read2BytesFromScript(&script->m_nIp)];
		break;
	case ARGUMENT_INT8:
		pNew->m_anLocalVariables[i] = CTheScripts::Read1ByteFromScript(&script->m_nIp);
		break;
	case ARGUMENT_INT16:
		pNew->m_anLocalVariables[i] = CTheScripts::Read2BytesFromScript(&script->m_nIp);
		break;
	case ARGUMENT_FLOAT:
		tmp = CTheScripts::ReadFloatFromScript(&script->m_nIp);
		pNew->m_anLocalVariables[i] = *(int32*)&tmp;
		break;
	default:
		break;
	}
}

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

int8 CRunningScript::ProcessCommands0To99(int32 command)
{
	float *fScriptVar1;
	int *nScriptVar1;
	switch (command) {
	case COMMAND_NOP:
		return 0;
	case COMMAND_WAIT:
		CollectParameters(&m_nIp, 1);
		m_nWakeTime = CTimer::GetTimeInMilliseconds() + ScriptParams[0];
		m_bSkipWakeTime = false;
		return 1;
	case COMMAND_GOTO:
		CollectParameters(&m_nIp, 1);
		SetIP(ScriptParams[0] >= 0 ? ScriptParams[0] : SIZE_MAIN_SCRIPT - ScriptParams[0]);
		/* Known issue: GOTO to 0. It might have been "better" to use > instead of >= */
		/* simply because it never makes sense to jump to start of the script */
		/* but jumping to start of a custom mission is an issue for simple mission-like scripts */
		/* However, it's not an issue for actual mission scripts, because they follow a structure */
		/* and never start with a loop. */
		return 0;
	case COMMAND_SHAKE_CAM:
		CollectParameters(&m_nIp, 1);
		CamShakeNoPos(&TheCamera, ScriptParams[0] / 1000.0f);
		return 0;
	case COMMAND_SET_VAR_INT:
	{
		SetIntVariable(this, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_SET_VAR_FLOAT:
		return SetVarFloat();
	case COMMAND_SET_LVAR_INT:
	{
		SetIntVariable(this, VAR_LOCAL);
		return 0;
	}
	case COMMAND_SET_LVAR_FLOAT:
		return SetLvarFloat();
	case COMMAND_ADD_VAL_TO_INT_VAR:
		return AddValToIntVar();
	case COMMAND_ADD_VAL_TO_FLOAT_VAR:
		return AddValToFloatVar();
	case COMMAND_ADD_VAL_TO_INT_LVAR:
		return AddValToIntLvar();
	case COMMAND_ADD_VAL_TO_FLOAT_LVAR:
		return AddValToFloatLvar();
	case COMMAND_SUB_VAL_FROM_INT_VAR:
		return SubValFromIntVar();
	case COMMAND_SUB_VAL_FROM_FLOAT_VAR:
		return SubValFromFloatVar();
	case COMMAND_SUB_VAL_FROM_INT_LVAR:
		return SubValFromIntLvar();
	case COMMAND_SUB_VAL_FROM_FLOAT_LVAR:
		return SubValFromFloatLvar();
	case COMMAND_MULT_INT_VAR_BY_VAL:
		return MultIntVarByVal();
	case COMMAND_MULT_FLOAT_VAR_BY_VAL:
		return MultFloatVarByVal();
	case COMMAND_MULT_INT_LVAR_BY_VAL:
		return MultIntLvarByVal();
	case COMMAND_MULT_FLOAT_LVAR_BY_VAL:
		return MultFloatLvarByVal();
	case COMMAND_DIV_INT_VAR_BY_VAL:
		return DivIntVarByVal();
	case COMMAND_DIV_FLOAT_VAR_BY_VAL:
		return DivFloatVarByVal();
	case COMMAND_DIV_INT_LVAR_BY_VAL:
		return DivIntLvarByVal();
	case COMMAND_DIV_FLOAT_LVAR_BY_VAL:
		return DivFloatLvarByVal();
	case COMMAND_IS_INT_VAR_GREATER_THAN_NUMBER:
	{
		CompareIntVariableGreater(this, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_THAN_NUMBER:
	{
		CompareIntVariableGreater(this, VAR_LOCAL);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_THAN_INT_VAR:
	{
		CompareNumberGreaterThanIntVariable(this, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_THAN_INT_LVAR:
	{
		CompareNumberGreaterThanIntVariable(this, VAR_LOCAL);
		return 0;
	}
	case COMMAND_IS_INT_VAR_GREATER_THAN_INT_VAR:
		return IsIntVarGreaterThanIntVar();
	case COMMAND_IS_INT_LVAR_GREATER_THAN_INT_VAR:
		return IsIntLvarGreaterThanIntVar();
	case COMMAND_IS_INT_VAR_GREATER_THAN_INT_LVAR:
		return IsIntVarGreaterThanIntLvar();
	case COMMAND_IS_INT_LVAR_GREATER_THAN_INT_LVAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*ptr1 > *ptr2);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_GREATER_THAN_NUMBER:
		return IsFloatVarGreaterThanNumber();
	case COMMAND_IS_FLOAT_LVAR_GREATER_THAN_NUMBER:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*(float*)ptr > *(float*)&ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_THAN_FLOAT_VAR:
		return IsNumberGreaterThanFloatVar();
	case COMMAND_IS_NUMBER_GREATER_THAN_FLOAT_LVAR:
	{
		CollectParameters(&m_nIp, 1);
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*(float*)&ScriptParams[0] > *(float*)ptr);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_GREATER_THAN_FLOAT_VAR:
		return IsFloatVarGreaterThanFloatVar();
	case COMMAND_IS_FLOAT_LVAR_GREATER_THAN_FLOAT_VAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(*(float*)ptr1 > *(float*)ptr2);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_GREATER_THAN_FLOAT_LVAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*(float*)ptr1 > *(float*)ptr2);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_GREATER_THAN_FLOAT_LVAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*(float*)ptr1 > *(float*)ptr2);
		return 0;
	}
	case COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_NUMBER:
	{
		CompareIntVariableGreaterOrEqual(this, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_NUMBER:
	{
		CompareIntVariableGreaterOrEqual(this, VAR_LOCAL);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_INT_VAR:
		return IsNumberGreaterOrEqualToIntVar();
	case COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_INT_LVAR:
	{
		CollectParameters(&m_nIp, 1);
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(ScriptParams[0] >= *ptr);
		return 0;
	}
	case COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_INT_VAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(*ptr1 >= *ptr2);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_INT_VAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(*ptr1 >= *ptr2);
		return 0;
	}
	case COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_INT_LVAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*ptr1 >= *ptr2);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_INT_LVAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*ptr1 >= *ptr2);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_NUMBER:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*(float*)ptr >= *(float*)&ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_GREATER_OR_EQUAL_TO_NUMBER:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*(float*)ptr >= *(float*)&ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_FLOAT_VAR:
	{
		CollectParameters(&m_nIp, 1);
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(*(float*)&ScriptParams[0] >= *(float*)ptr);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_FLOAT_LVAR:
	{
		CollectParameters(&m_nIp, 1);
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*(float*)&ScriptParams[0] >= *(float*)ptr);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_FLOAT_VAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(*(float*)ptr1 >= *(float*)ptr2);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_GREATER_OR_EQUAL_TO_FLOAT_VAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(*(float*)ptr1 >= *(float*)ptr2);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_FLOAT_LVAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*(float*)ptr1 >= *(float*)ptr2);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_GREATER_OR_EQUAL_TO_FLOAT_LVAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*(float*)ptr1 >= *(float*)ptr2);
		return 0;
	}
	case COMMAND_IS_INT_VAR_EQUAL_TO_NUMBER:
		return IsIntVarEqualToNumber();
	case COMMAND_IS_INT_LVAR_EQUAL_TO_NUMBER:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr == ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_INT_VAR_EQUAL_TO_INT_VAR:
		return IsIntVarEqualToIntVar();
	case COMMAND_IS_INT_VAR_EQUAL_TO_INT_LVAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*ptr1 == *ptr2);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_EQUAL_TO_INT_LVAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*ptr1 == *ptr2);
		return 0;
	}
	/* Following commands are not implemented, and go to default case
	case COMMAND_IS_INT_VAR_NOT_EQUAL_TO_NUMBER:
	case COMMAND_IS_INT_LVAR_NOT_EQUAL_TO_NUMBER:
	case COMMAND_IS_INT_VAR_NOT_EQUAL_TO_INT_VAR:
	case COMMAND_IS_INT_LVAR_NOT_EQUAL_TO_INT_LVAR:
	case COMMAND_IS_INT_VAR_NOT_EQUAL_TO_INT_LVAR:
	*/
	case COMMAND_IS_FLOAT_VAR_EQUAL_TO_NUMBER:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*(float*)ptr == *(float*)&ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_EQUAL_TO_NUMBER:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*(float*)ptr == *(float*)&ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_EQUAL_TO_FLOAT_VAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(*(float*)ptr1 == *(float*)ptr2);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_EQUAL_TO_FLOAT_LVAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*(float*)ptr1 == *(float*)ptr2);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_EQUAL_TO_FLOAT_LVAR:
	{
		int32* ptr1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32* ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*(float*)ptr1 == *(float*)ptr2);
		return 0;
	}
	/* Following commands are not implemented, and go to default case
	case COMMAND_IS_FLOAT_VAR_NOT_EQUAL_TO_NUMBER:
	case COMMAND_IS_FLOAT_LVAR_NOT_EQUAL_TO_NUMBER:
	case COMMAND_IS_FLOAT_VAR_NOT_EQUAL_TO_FLOAT_VAR:
	case COMMAND_IS_FLOAT_LVAR_NOT_EQUAL_TO_FLOAT_LVAR:
	case COMMAND_IS_FLOAT_VAR_NOT_EQUAL_TO_FLOAT_LVAR:
	*/
	case COMMAND_GOTO_IF_TRUE:
		return GotoIfTrue();
	case COMMAND_GOTO_IF_FALSE:
		return GotoIfFalse();
	case COMMAND_TERMINATE_THIS_SCRIPT:
		if (m_bMissionFlag)
			CTheScripts::bAlreadyRunningAMissionScript = false;
		RemoveScriptFromList(&CTheScripts::pActiveScripts);
		AddScriptToList(&CTheScripts::pIdleScripts);
#ifdef MISSION_REPLAY
		if (m_bMissionFlag) {
			CPlayerInfo* pPlayerInfo = &CWorld::Players[CWorld::PlayerInFocus];
#if 0 // makeing autosave is pointless and is a bit buggy
			if (pPlayerInfo->m_pPed->GetPedState() != PED_DEAD && pPlayerInfo->m_WBState == WBSTATE_PLAYING && !m_bDeatharrestExecuted)
				SaveGameForPause(SAVE_TYPE_QUICKSAVE);
#endif
			oldTargetX = oldTargetY = 0.0f;
			if (AllowMissionReplay == MISSION_RETRY_STAGE_WAIT_FOR_SCRIPT_TO_TERMINATE)
				AllowMissionReplay = MISSION_RETRY_STAGE_START_PROCESSING;
			// I am fairly sure they forgot to set return value here
		}
#endif
		return 1;
	case COMMAND_START_NEW_SCRIPT:
	{
		CollectParameters(&m_nIp, 1);
		script_assert(ScriptParams[0] >= 0);
		CRunningScript* pNew = CTheScripts::StartNewScript(ScriptParams[0]);
		int8 type = CTheScripts::Read1ByteFromScript(&m_nIp);
		for (int i = 0; type != ARGUMENT_END; type = CTheScripts::Read1ByteFromScript(&m_nIp), i++) {
			PassArgumentToNewScript(this, type, pNew, i);
		}
		return 0;
	}
	case COMMAND_GOSUB:
		return Gosub();
	case COMMAND_RETURN:
		script_assert(m_nStackPointer > 0); /* No more SSU */
		SetIP(m_anStack[--m_nStackPointer]);
		return 0;
	case COMMAND_LINE:
		CollectParameters(&m_nIp, 6);
		/* Something must have been here */
		return 0;
	case COMMAND_CREATE_PLAYER:
		return CreatePlayer();
	case COMMAND_GET_PLAYER_COORDINATES:
		return GetPlayerCoordinates();
	case COMMAND_SET_PLAYER_COORDINATES:
		return SetPlayerCoordinates();
	case COMMAND_IS_PLAYER_IN_AREA_2D:
		return IsPlayerInArea2D();
	case COMMAND_IS_PLAYER_IN_AREA_3D:
		return IsPlayerInArea3D();
	case COMMAND_ADD_INT_VAR_TO_INT_VAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*nScriptVar1 += *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_ADD_INT_LVAR_TO_INT_VAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*nScriptVar1 += *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_ADD_INT_VAR_TO_INT_LVAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*nScriptVar1 += *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_ADD_INT_LVAR_TO_INT_LVAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*nScriptVar1 += *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_ADD_FLOAT_VAR_TO_FLOAT_VAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*fScriptVar1 += *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_ADD_FLOAT_LVAR_TO_FLOAT_VAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*fScriptVar1 += *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_ADD_FLOAT_VAR_TO_FLOAT_LVAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*fScriptVar1 += *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_ADD_FLOAT_LVAR_TO_FLOAT_LVAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*fScriptVar1 += *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_SUB_INT_VAR_FROM_INT_VAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*nScriptVar1 -= *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_SUB_INT_LVAR_FROM_INT_LVAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*nScriptVar1 -= *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_SUB_FLOAT_VAR_FROM_FLOAT_VAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*fScriptVar1 -= *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_SUB_FLOAT_LVAR_FROM_FLOAT_LVAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*fScriptVar1 -= *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	default:
		script_assert(0);
		break;
	}
	return -1;
}
