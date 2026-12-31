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

static int8
Nop(CRunningScript *script, int32)
{
	return 0;
}

static int8
Wait(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->m_nWakeTime = CTimer::GetTimeInMilliseconds() + ScriptParams[0];
	script->m_bSkipWakeTime = false;
	return 1;
}

static int8
Goto(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->SetIP(ScriptParams[0] >= 0 ? ScriptParams[0] : SIZE_MAIN_SCRIPT - ScriptParams[0]);
	/* Known issue: GOTO to 0. It might have been "better" to use > instead of >= */
	/* simply because it never makes sense to jump to start of the script */
	/* but jumping to start of a custom mission is an issue for simple mission-like scripts */
	/* However, it's not an issue for actual mission scripts, because they follow a structure */
	/* and never start with a loop. */
	return 0;
}

static int8
ShakeCam(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CamShakeNoPos(&TheCamera, ScriptParams[0] / 1000.0f);
	return 0;
}

static int8
SetVarInt(CRunningScript *script, int32)
{
	SetIntVariable(script, VAR_GLOBAL);
	return 0;
}

static int8
SetVarFloat(CRunningScript *script, int32)
{
	return script->SetVarFloat();
}

static int8
SetLvarInt(CRunningScript *script, int32)
{
	SetIntVariable(script, VAR_LOCAL);
	return 0;
}

static int8
SetLvarFloat(CRunningScript *script, int32)
{
	return script->SetLvarFloat();
}

static int8
AddValToIntVar(CRunningScript *script, int32)
{
	return script->AddValToIntVar();
}

static int8
AddValToFloatVar(CRunningScript *script, int32)
{
	return script->AddValToFloatVar();
}

static int8
AddValToIntLvar(CRunningScript *script, int32)
{
	return script->AddValToIntLvar();
}

static int8
AddValToFloatLvar(CRunningScript *script, int32)
{
	return script->AddValToFloatLvar();
}

static int8
SubValFromIntVar(CRunningScript *script, int32)
{
	return script->SubValFromIntVar();
}

static int8
SubValFromFloatVar(CRunningScript *script, int32)
{
	return script->SubValFromFloatVar();
}

static int8
SubValFromIntLvar(CRunningScript *script, int32)
{
	return script->SubValFromIntLvar();
}

static int8
SubValFromFloatLvar(CRunningScript *script, int32)
{
	return script->SubValFromFloatLvar();
}

static int8
MultIntVarByVal(CRunningScript *script, int32)
{
	return script->MultIntVarByVal();
}

static int8
MultFloatVarByVal(CRunningScript *script, int32)
{
	return script->MultFloatVarByVal();
}

static int8
MultIntLvarByVal(CRunningScript *script, int32)
{
	return script->MultIntLvarByVal();
}

static int8
MultFloatLvarByVal(CRunningScript *script, int32)
{
	return script->MultFloatLvarByVal();
}

static int8
DivIntVarByVal(CRunningScript *script, int32)
{
	return script->DivIntVarByVal();
}

static int8
DivFloatVarByVal(CRunningScript *script, int32)
{
	return script->DivFloatVarByVal();
}

static int8
DivIntLvarByVal(CRunningScript *script, int32)
{
	return script->DivIntLvarByVal();
}

static int8
DivFloatLvarByVal(CRunningScript *script, int32)
{
	return script->DivFloatLvarByVal();
}

static int8
IsIntVarGreaterThanNumber(CRunningScript *script, int32)
{
	CompareIntVariableGreater(script, VAR_GLOBAL);
	return 0;
}

static int8
IsIntLvarGreaterThanNumber(CRunningScript *script, int32)
{
	CompareIntVariableGreater(script, VAR_LOCAL);
	return 0;
}

static int8
IsNumberGreaterThanIntVar(CRunningScript *script, int32)
{
	CompareNumberGreaterThanIntVariable(script, VAR_GLOBAL);
	return 0;
}

static int8
IsNumberGreaterThanIntLvar(CRunningScript *script, int32)
{
	CompareNumberGreaterThanIntVariable(script, VAR_LOCAL);
	return 0;
}

static int8
IsIntVarGreaterThanIntVar(CRunningScript *script, int32)
{
	return script->IsIntVarGreaterThanIntVar();
}

static int8
IsIntLvarGreaterThanIntVar(CRunningScript *script, int32)
{
	return script->IsIntLvarGreaterThanIntVar();
}

static int8
IsIntVarGreaterThanIntLvar(CRunningScript *script, int32)
{
	return script->IsIntVarGreaterThanIntLvar();
}

static int8
IsIntLvarGreaterThanIntLvar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*ptr1 > *ptr2);
	return 0;
}

static int8
IsFloatVarGreaterThanNumber(CRunningScript *script, int32)
{
	return script->IsFloatVarGreaterThanNumber();
}

static int8
IsFloatLvarGreaterThanNumber(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(*(float*)ptr > *(float*)&ScriptParams[0]);
	return 0;
}

static int8
IsNumberGreaterThanFloatVar(CRunningScript *script, int32)
{
	return script->IsNumberGreaterThanFloatVar();
}

static int8
IsNumberGreaterThanFloatLvar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*(float*)&ScriptParams[0] > *(float*)ptr);
	return 0;
}

static int8
IsFloatVarGreaterThanFloatVar(CRunningScript *script, int32)
{
	return script->IsFloatVarGreaterThanFloatVar();
}

static int8
IsFloatLvarGreaterThanFloatVar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	script->UpdateCompareFlag(*(float*)ptr1 > *(float*)ptr2);
	return 0;
}

static int8
IsFloatVarGreaterThanFloatLvar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*(float*)ptr1 > *(float*)ptr2);
	return 0;
}

static int8
IsFloatLvarGreaterThanFloatLvar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*(float*)ptr1 > *(float*)ptr2);
	return 0;
}

static int8
IsIntVarGreaterOrEqualToNumber(CRunningScript *script, int32)
{
	CompareIntVariableGreaterOrEqual(script, VAR_GLOBAL);
	return 0;
}

static int8
IsIntLvarGreaterOrEqualToNumber(CRunningScript *script, int32)
{
	CompareIntVariableGreaterOrEqual(script, VAR_LOCAL);
	return 0;
}

static int8
IsNumberGreaterOrEqualToIntVar(CRunningScript *script, int32)
{
	return script->IsNumberGreaterOrEqualToIntVar();
}

static int8
IsNumberGreaterOrEqualToIntLvar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(ScriptParams[0] >= *ptr);
	return 0;
}

static int8
IsIntVarGreaterOrEqualToIntVar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	script->UpdateCompareFlag(*ptr1 >= *ptr2);
	return 0;
}

static int8
IsIntLvarGreaterOrEqualToIntVar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	script->UpdateCompareFlag(*ptr1 >= *ptr2);
	return 0;
}

static int8
IsIntVarGreaterOrEqualToIntLvar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*ptr1 >= *ptr2);
	return 0;
}

static int8
IsIntLvarGreaterOrEqualToIntLvar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*ptr1 >= *ptr2);
	return 0;
}

static int8
IsFloatVarGreaterOrEqualToNumber(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(*(float*)ptr >= *(float*)&ScriptParams[0]);
	return 0;
}

static int8
IsFloatLvarGreaterOrEqualToNumber(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(*(float*)ptr >= *(float*)&ScriptParams[0]);
	return 0;
}

static int8
IsNumberGreaterOrEqualToFloatVar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	script->UpdateCompareFlag(*(float*)&ScriptParams[0] >= *(float*)ptr);
	return 0;
}

static int8
IsNumberGreaterOrEqualToFloatLvar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*(float*)&ScriptParams[0] >= *(float*)ptr);
	return 0;
}

static int8
IsFloatVarGreaterOrEqualToFloatVar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	script->UpdateCompareFlag(*(float*)ptr1 >= *(float*)ptr2);
	return 0;
}

static int8
IsFloatLvarGreaterOrEqualToFloatVar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	script->UpdateCompareFlag(*(float*)ptr1 >= *(float*)ptr2);
	return 0;
}

static int8
IsFloatVarGreaterOrEqualToFloatLvar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*(float*)ptr1 >= *(float*)ptr2);
	return 0;
}

static int8
IsFloatLvarGreaterOrEqualToFloatLvar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*(float*)ptr1 >= *(float*)ptr2);
	return 0;
}

static int8
IsIntVarEqualToNumber(CRunningScript *script, int32)
{
	return script->IsIntVarEqualToNumber();
}

static int8
IsIntLvarEqualToNumber(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(*ptr == ScriptParams[0]);
	return 0;
}

static int8
IsIntVarEqualToIntVar(CRunningScript *script, int32)
{
	return script->IsIntVarEqualToIntVar();
}

static int8
IsIntVarEqualToIntLvar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*ptr1 == *ptr2);
	return 0;
}

static int8
IsIntLvarEqualToIntLvar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*ptr1 == *ptr2);
	return 0;
}

static int8
IsFloatVarEqualToNumber(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(*(float*)ptr == *(float*)&ScriptParams[0]);
	return 0;
}

static int8
IsFloatLvarEqualToNumber(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(*(float*)ptr == *(float*)&ScriptParams[0]);
	return 0;
}

static int8
IsFloatVarEqualToFloatVar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	script->UpdateCompareFlag(*(float*)ptr1 == *(float*)ptr2);
	return 0;
}

static int8
IsFloatVarEqualToFloatLvar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*(float*)ptr1 == *(float*)ptr2);
	return 0;
}

static int8
IsFloatLvarEqualToFloatLvar(CRunningScript *script, int32)
{
	int32* ptr1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	int32* ptr2 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->UpdateCompareFlag(*(float*)ptr1 == *(float*)ptr2);
	return 0;
}

static int8
GotoIfTrue(CRunningScript *script, int32)
{
	return script->GotoIfTrue();
}

static int8
GotoIfFalse(CRunningScript *script, int32)
{
	return script->GotoIfFalse();
}

#ifdef MISSION_REPLAY
#if 0 // makeing autosave is pointless and is a bit buggy
static bool
IsAutosaveAllowed(CPlayerInfo *pPlayerInfo, CRunningScript *script)
{
	return pPlayerInfo->m_pPed->GetPedState() != PED_DEAD && pPlayerInfo->m_WBState == WBSTATE_PLAYING && !script->m_bDeatharrestExecuted;
}
#endif
#endif

static int8
TerminateThisScript(CRunningScript *script, int32)
{
	if (script->m_bMissionFlag)
		CTheScripts::bAlreadyRunningAMissionScript = false;
	script->RemoveScriptFromList(&CTheScripts::pActiveScripts);
	script->AddScriptToList(&CTheScripts::pIdleScripts);
#ifdef MISSION_REPLAY
	if (script->m_bMissionFlag) {
		CPlayerInfo* pPlayerInfo = &CWorld::Players[CWorld::PlayerInFocus];
#if 0 // makeing autosave is pointless and is a bit buggy
		if (IsAutosaveAllowed(pPlayerInfo, script))
			SaveGameForPause(SAVE_TYPE_QUICKSAVE);
#endif
		oldTargetX = oldTargetY = 0.0f;
		if (AllowMissionReplay == MISSION_RETRY_STAGE_WAIT_FOR_SCRIPT_TO_TERMINATE)
			AllowMissionReplay = MISSION_RETRY_STAGE_START_PROCESSING;
		// I am fairly sure they forgot to set return value here
	}
#endif
	return 1;
}

static int8
StartNewScript(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script_assert(ScriptParams[0] >= 0);
	CRunningScript* pNew = CTheScripts::StartNewScript(ScriptParams[0]);
	int8 type = CTheScripts::Read1ByteFromScript(&script->m_nIp);
	for (int i = 0; type != ARGUMENT_END; type = CTheScripts::Read1ByteFromScript(&script->m_nIp), i++) {
		PassArgumentToNewScript(script, type, pNew, i);
	}
	return 0;
}

static int8
Gosub(CRunningScript *script, int32)
{
	return script->Gosub();
}

static int8
Return(CRunningScript *script, int32)
{
	script_assert(script->m_nStackPointer > 0); /* No more SSU */
	script->SetIP(script->m_anStack[--script->m_nStackPointer]);
	return 0;
}

static int8
Line(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 6);
	/* Something must have been here */
	return 0;
}

static int8
CreatePlayer(CRunningScript *script, int32)
{
	return script->CreatePlayer();
}

static int8
GetPlayerCoordinates(CRunningScript *script, int32)
{
	return script->GetPlayerCoordinates();
}

static int8
SetPlayerCoordinates(CRunningScript *script, int32)
{
	return script->SetPlayerCoordinates();
}

static int8
IsPlayerInArea2d(CRunningScript *script, int32)
{
	return script->IsPlayerInArea2D();
}

static int8
IsPlayerInArea3d(CRunningScript *script, int32)
{
	return script->IsPlayerInArea3D();
}

static int8
AddIntVarToIntVar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*nScriptVar1 += *script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
AddIntLvarToIntVar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*nScriptVar1 += *script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
AddIntVarToIntLvar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*nScriptVar1 += *script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
AddIntLvarToIntLvar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*nScriptVar1 += *script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
AddFloatVarToFloatVar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*fScriptVar1 += *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
AddFloatLvarToFloatVar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*fScriptVar1 += *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
AddFloatVarToFloatLvar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*fScriptVar1 += *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
AddFloatLvarToFloatLvar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*fScriptVar1 += *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
SubIntVarFromIntVar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*nScriptVar1 -= *script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
SubIntLvarFromIntLvar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*nScriptVar1 -= *script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
SubFloatVarFromFloatVar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*fScriptVar1 -= *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
SubFloatLvarFromFloatLvar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*fScriptVar1 -= *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

struct CommandHandler
{
	int32 command;
	int8 (*run)(CRunningScript *script, int32 command);
};

static const CommandHandler Handlers[] = {
	{ COMMAND_NOP, Nop },
	{ COMMAND_WAIT, Wait },
	{ COMMAND_GOTO, Goto },
	{ COMMAND_SHAKE_CAM, ShakeCam },
	{ COMMAND_SET_VAR_INT, SetVarInt },
	{ COMMAND_SET_VAR_FLOAT, SetVarFloat },
	{ COMMAND_SET_LVAR_INT, SetLvarInt },
	{ COMMAND_SET_LVAR_FLOAT, SetLvarFloat },
	{ COMMAND_ADD_VAL_TO_INT_VAR, AddValToIntVar },
	{ COMMAND_ADD_VAL_TO_FLOAT_VAR, AddValToFloatVar },
	{ COMMAND_ADD_VAL_TO_INT_LVAR, AddValToIntLvar },
	{ COMMAND_ADD_VAL_TO_FLOAT_LVAR, AddValToFloatLvar },
	{ COMMAND_SUB_VAL_FROM_INT_VAR, SubValFromIntVar },
	{ COMMAND_SUB_VAL_FROM_FLOAT_VAR, SubValFromFloatVar },
	{ COMMAND_SUB_VAL_FROM_INT_LVAR, SubValFromIntLvar },
	{ COMMAND_SUB_VAL_FROM_FLOAT_LVAR, SubValFromFloatLvar },
	{ COMMAND_MULT_INT_VAR_BY_VAL, MultIntVarByVal },
	{ COMMAND_MULT_FLOAT_VAR_BY_VAL, MultFloatVarByVal },
	{ COMMAND_MULT_INT_LVAR_BY_VAL, MultIntLvarByVal },
	{ COMMAND_MULT_FLOAT_LVAR_BY_VAL, MultFloatLvarByVal },
	{ COMMAND_DIV_INT_VAR_BY_VAL, DivIntVarByVal },
	{ COMMAND_DIV_FLOAT_VAR_BY_VAL, DivFloatVarByVal },
	{ COMMAND_DIV_INT_LVAR_BY_VAL, DivIntLvarByVal },
	{ COMMAND_DIV_FLOAT_LVAR_BY_VAL, DivFloatLvarByVal },
	{ COMMAND_IS_INT_VAR_GREATER_THAN_NUMBER, IsIntVarGreaterThanNumber },
	{ COMMAND_IS_INT_LVAR_GREATER_THAN_NUMBER, IsIntLvarGreaterThanNumber },
	{ COMMAND_IS_NUMBER_GREATER_THAN_INT_VAR, IsNumberGreaterThanIntVar },
	{ COMMAND_IS_NUMBER_GREATER_THAN_INT_LVAR, IsNumberGreaterThanIntLvar },
	{ COMMAND_IS_INT_VAR_GREATER_THAN_INT_VAR, IsIntVarGreaterThanIntVar },
	{ COMMAND_IS_INT_LVAR_GREATER_THAN_INT_VAR, IsIntLvarGreaterThanIntVar },
	{ COMMAND_IS_INT_VAR_GREATER_THAN_INT_LVAR, IsIntVarGreaterThanIntLvar },
	{ COMMAND_IS_INT_LVAR_GREATER_THAN_INT_LVAR, IsIntLvarGreaterThanIntLvar },
	{ COMMAND_IS_FLOAT_VAR_GREATER_THAN_NUMBER, IsFloatVarGreaterThanNumber },
	{ COMMAND_IS_FLOAT_LVAR_GREATER_THAN_NUMBER, IsFloatLvarGreaterThanNumber },
	{ COMMAND_IS_NUMBER_GREATER_THAN_FLOAT_VAR, IsNumberGreaterThanFloatVar },
	{ COMMAND_IS_NUMBER_GREATER_THAN_FLOAT_LVAR, IsNumberGreaterThanFloatLvar },
	{ COMMAND_IS_FLOAT_VAR_GREATER_THAN_FLOAT_VAR, IsFloatVarGreaterThanFloatVar },
	{ COMMAND_IS_FLOAT_LVAR_GREATER_THAN_FLOAT_VAR, IsFloatLvarGreaterThanFloatVar },
	{ COMMAND_IS_FLOAT_VAR_GREATER_THAN_FLOAT_LVAR, IsFloatVarGreaterThanFloatLvar },
	{ COMMAND_IS_FLOAT_LVAR_GREATER_THAN_FLOAT_LVAR, IsFloatLvarGreaterThanFloatLvar },
	{ COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_NUMBER, IsIntVarGreaterOrEqualToNumber },
	{ COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_NUMBER, IsIntLvarGreaterOrEqualToNumber },
	{ COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_INT_VAR, IsNumberGreaterOrEqualToIntVar },
	{ COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_INT_LVAR, IsNumberGreaterOrEqualToIntLvar },
	{ COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_INT_VAR, IsIntVarGreaterOrEqualToIntVar },
	{ COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_INT_VAR, IsIntLvarGreaterOrEqualToIntVar },
	{ COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_INT_LVAR, IsIntVarGreaterOrEqualToIntLvar },
	{ COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_INT_LVAR, IsIntLvarGreaterOrEqualToIntLvar },
	{ COMMAND_IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_NUMBER, IsFloatVarGreaterOrEqualToNumber },
	{ COMMAND_IS_FLOAT_LVAR_GREATER_OR_EQUAL_TO_NUMBER, IsFloatLvarGreaterOrEqualToNumber },
	{ COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_FLOAT_VAR, IsNumberGreaterOrEqualToFloatVar },
	{ COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_FLOAT_LVAR, IsNumberGreaterOrEqualToFloatLvar },
	{ COMMAND_IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_FLOAT_VAR, IsFloatVarGreaterOrEqualToFloatVar },
	{ COMMAND_IS_FLOAT_LVAR_GREATER_OR_EQUAL_TO_FLOAT_VAR, IsFloatLvarGreaterOrEqualToFloatVar },
	{ COMMAND_IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_FLOAT_LVAR, IsFloatVarGreaterOrEqualToFloatLvar },
	{ COMMAND_IS_FLOAT_LVAR_GREATER_OR_EQUAL_TO_FLOAT_LVAR, IsFloatLvarGreaterOrEqualToFloatLvar },
	{ COMMAND_IS_INT_VAR_EQUAL_TO_NUMBER, IsIntVarEqualToNumber },
	{ COMMAND_IS_INT_LVAR_EQUAL_TO_NUMBER, IsIntLvarEqualToNumber },
	{ COMMAND_IS_INT_VAR_EQUAL_TO_INT_VAR, IsIntVarEqualToIntVar },
	{ COMMAND_IS_INT_VAR_EQUAL_TO_INT_LVAR, IsIntVarEqualToIntLvar },
	{ COMMAND_IS_INT_LVAR_EQUAL_TO_INT_LVAR, IsIntLvarEqualToIntLvar },
	/* Following commands are not implemented, and go to default case
	case COMMAND_IS_INT_VAR_NOT_EQUAL_TO_NUMBER:
	case COMMAND_IS_INT_LVAR_NOT_EQUAL_TO_NUMBER:
	case COMMAND_IS_INT_VAR_NOT_EQUAL_TO_INT_VAR:
	case COMMAND_IS_INT_LVAR_NOT_EQUAL_TO_INT_LVAR:
	case COMMAND_IS_INT_VAR_NOT_EQUAL_TO_INT_LVAR:
	*/
	{ COMMAND_IS_FLOAT_VAR_EQUAL_TO_NUMBER, IsFloatVarEqualToNumber },
	{ COMMAND_IS_FLOAT_LVAR_EQUAL_TO_NUMBER, IsFloatLvarEqualToNumber },
	{ COMMAND_IS_FLOAT_VAR_EQUAL_TO_FLOAT_VAR, IsFloatVarEqualToFloatVar },
	{ COMMAND_IS_FLOAT_VAR_EQUAL_TO_FLOAT_LVAR, IsFloatVarEqualToFloatLvar },
	{ COMMAND_IS_FLOAT_LVAR_EQUAL_TO_FLOAT_LVAR, IsFloatLvarEqualToFloatLvar },
	/* Following commands are not implemented, and go to default case
	case COMMAND_IS_FLOAT_VAR_NOT_EQUAL_TO_NUMBER:
	case COMMAND_IS_FLOAT_LVAR_NOT_EQUAL_TO_NUMBER:
	case COMMAND_IS_FLOAT_VAR_NOT_EQUAL_TO_FLOAT_VAR:
	case COMMAND_IS_FLOAT_LVAR_NOT_EQUAL_TO_FLOAT_LVAR:
	case COMMAND_IS_FLOAT_VAR_NOT_EQUAL_TO_FLOAT_LVAR:
	*/
	{ COMMAND_GOTO_IF_TRUE, GotoIfTrue },
	{ COMMAND_GOTO_IF_FALSE, GotoIfFalse },
	{ COMMAND_TERMINATE_THIS_SCRIPT, TerminateThisScript },
	{ COMMAND_START_NEW_SCRIPT, StartNewScript },
	{ COMMAND_GOSUB, Gosub },
	{ COMMAND_RETURN, Return },
	{ COMMAND_LINE, Line },
	{ COMMAND_CREATE_PLAYER, CreatePlayer },
	{ COMMAND_GET_PLAYER_COORDINATES, GetPlayerCoordinates },
	{ COMMAND_SET_PLAYER_COORDINATES, SetPlayerCoordinates },
	{ COMMAND_IS_PLAYER_IN_AREA_2D, IsPlayerInArea2d },
	{ COMMAND_IS_PLAYER_IN_AREA_3D, IsPlayerInArea3d },
	{ COMMAND_ADD_INT_VAR_TO_INT_VAR, AddIntVarToIntVar },
	{ COMMAND_ADD_INT_LVAR_TO_INT_VAR, AddIntLvarToIntVar },
	{ COMMAND_ADD_INT_VAR_TO_INT_LVAR, AddIntVarToIntLvar },
	{ COMMAND_ADD_INT_LVAR_TO_INT_LVAR, AddIntLvarToIntLvar },
	{ COMMAND_ADD_FLOAT_VAR_TO_FLOAT_VAR, AddFloatVarToFloatVar },
	{ COMMAND_ADD_FLOAT_LVAR_TO_FLOAT_VAR, AddFloatLvarToFloatVar },
	{ COMMAND_ADD_FLOAT_VAR_TO_FLOAT_LVAR, AddFloatVarToFloatLvar },
	{ COMMAND_ADD_FLOAT_LVAR_TO_FLOAT_LVAR, AddFloatLvarToFloatLvar },
	{ COMMAND_SUB_INT_VAR_FROM_INT_VAR, SubIntVarFromIntVar },
	{ COMMAND_SUB_INT_LVAR_FROM_INT_LVAR, SubIntLvarFromIntLvar },
	{ COMMAND_SUB_FLOAT_VAR_FROM_FLOAT_VAR, SubFloatVarFromFloatVar },
	{ COMMAND_SUB_FLOAT_LVAR_FROM_FLOAT_LVAR, SubFloatLvarFromFloatLvar },
};

static int8
RunCommand(CRunningScript *script, int32 command)
{
	for (const CommandHandler &handler : Handlers) {
		if (handler.command == command)
			return handler.run(script, command);
	}
	script_assert(0);
	return -1;
}

int8 CRunningScript::ProcessCommands0To99(int32 command)
{
	return RunCommand(this, command);
}
