#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Cranes.h"
#include "General.h"
#include "Pools.h"
#include "Streaming.h"
#include "Wanted.h"

static bool
IsPlayerTouchingObjectOnFoot(CPed *pPed, CObject *pObject)
{
	bool isTouching = false;
	if (pPed->bInVehicle)
		isTouching = false;
	else if (pPed->GetHasCollidedWith(pObject))
		isTouching = true;
	return isTouching;
}

static bool
IsCharTouchingObjectOnFoot(CPed *pPed, CObject *pObject)
{
	bool isTouching = false;
	if (pPed->InVehicle())
		isTouching = false;
	else if (pPed->GetHasCollidedWith(pObject))
		isTouching = true;
	return isTouching;
}

static void
TurnPedIfOnFoot(CPed *pPed, CVehicle *pVehicle, float heading)
{
	if (heading > TWOPI)
		heading -= TWOPI;
	if (!pVehicle) {
		pPed->m_fRotationCur = heading;
		pPed->m_fRotationDest = heading;
		pPed->SetHeading(heading);
	}
}

int8 CRunningScript::SetCharHealth()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	if (ScriptParams[1]) {
		pPed->m_fHealth = ScriptParams[1];
	}
	else if (pPed->bInVehicle) {
		pPed->SetDead();
		if (!pPed->IsPlayer())
			pPed->FlagToDestroyWhenNextProcessed();
	}
	else {
		pPed->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
	}
	return 0;
}

int8 CRunningScript::SetCharObjRunToCoord()
{
	CollectParameters(&m_nIp, 3);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVector pos;
	pos.x = *(float*)&ScriptParams[1];
	pos.y = *(float*)&ScriptParams[2];
	pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_RUN_TO_AREA, pos);
	return 0;
}

int8 CRunningScript::SetCharObjGotoCoordOnFoot()
{
	CollectParameters(&m_nIp, 3);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVector target;
	target.x = *(float*)&ScriptParams[1];
	target.y = *(float*)&ScriptParams[2];
	target.z = CWorld::FindGroundZForCoord(target.x, target.y);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, target);
	return 0;
}

int8 CRunningScript::TurnPlayerToFaceChar()
{
	CollectParameters(&m_nIp, 2);
	CPed* pSourcePed = CWorld::Players[ScriptParams[0]].m_pPed;
	CPed* pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CVehicle* pVehicle = pSourcePed->bInVehicle ? pSourcePed->m_pMyVehicle : nil;
	CVector2D sourcePos = pSourcePed->bInVehicle ? pVehicle->GetPosition() : pSourcePed->GetPosition();
	CVector2D targetPos = pTargetPed->bInVehicle ? pTargetPed->m_pMyVehicle->GetPosition() : pTargetPed->GetPosition();
	float angle = CGeneral::GetATanOfXY(sourcePos.x - targetPos.x, sourcePos.y - targetPos.y) + HALFPI;
	TurnPedIfOnFoot(pSourcePed, pVehicle, angle);
	return 0;
}

int8 CRunningScript::TurnCharToFacePlayer()
{
	CollectParameters(&m_nIp, 2);
	CPed* pSourcePed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed* pTargetPed = CWorld::Players[ScriptParams[1]].m_pPed;
	CVehicle* pVehicle = pSourcePed->bInVehicle ? pSourcePed->m_pMyVehicle : nil;
	CVector2D sourcePos = pSourcePed->bInVehicle ? pVehicle->GetPosition() : pSourcePed->GetPosition();
	CVector2D targetPos = pTargetPed->bInVehicle ? pTargetPed->m_pMyVehicle->GetPosition() : pTargetPed->GetPosition();
	float angle = CGeneral::GetATanOfXY(sourcePos.x - targetPos.x, sourcePos.y - targetPos.y) + HALFPI;
	TurnPedIfOnFoot(pSourcePed, pVehicle, angle);
	return 0;
}

int8 CRunningScript::TurnCharToFaceChar()
{
	CollectParameters(&m_nIp, 2);
	CPed* pSourcePed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed* pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CVehicle* pVehicle = pSourcePed->bInVehicle ? pSourcePed->m_pMyVehicle : nil;
	CVector2D sourcePos = pSourcePed->bInVehicle ? pVehicle->GetPosition() : pSourcePed->GetPosition();
	CVector2D targetPos = pTargetPed->bInVehicle ? pTargetPed->m_pMyVehicle->GetPosition() : pTargetPed->GetPosition();
	float angle = CGeneral::GetATanOfXY(sourcePos.x - targetPos.x, sourcePos.y - targetPos.y) + HALFPI;
	TurnPedIfOnFoot(pSourcePed, pVehicle, angle);
	return 0;
}

int8 CRunningScript::StopPlayerLooking()
{
	CollectParameters(&m_nIp, 1);
	CPed* pSourcePed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pSourcePed);
	pSourcePed->ClearLookFlag();
	pSourcePed->bKeepTryingToLook = false;
	if (pSourcePed->GetPedState() == PED_LOOK_HEADING || pSourcePed->GetPedState() == PED_LOOK_ENTITY)
		pSourcePed->RestorePreviousState();
	return 0;
}

int8 CRunningScript::StopCharLooking()
{
	CollectParameters(&m_nIp, 1);
	CPed* pSourcePed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pSourcePed);
	pSourcePed->ClearLookFlag();
	pSourcePed->bKeepTryingToLook = false;
	if (pSourcePed->GetPedState() == PED_LOOK_HEADING || pSourcePed->GetPedState() == PED_LOOK_ENTITY)
		pSourcePed->RestorePreviousState();
	return 0;
}

int8 CRunningScript::PlayerLookAtCharAlways()
{
	CollectParameters(&m_nIp, 2);
	CPed* pSourcePed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pSourcePed);
	CPed* pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	script_assert(pTargetPed);
	pSourcePed->SetLookFlag(pTargetPed, true);
	pSourcePed->SetLookTimer(60000);
	return 0;
}

int8 CRunningScript::CharLookAtPlayerAlways()
{
	CollectParameters(&m_nIp, 2);
	CPed* pSourcePed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pSourcePed);
	CPed* pTargetPed = CWorld::Players[ScriptParams[1]].m_pPed;
	script_assert(pTargetPed);
	pSourcePed->SetLookFlag(pTargetPed, true);
	pSourcePed->SetLookTimer(60000);
	return 0;
}

int8 CRunningScript::CharLookAtCharAlways()
{
	CollectParameters(&m_nIp, 2);
	CPed* pSourcePed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pSourcePed);
	CPed* pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	script_assert(pTargetPed);
	pSourcePed->SetLookFlag(pTargetPed, true);
	pSourcePed->SetLookTimer(60000);
	return 0;
}

int8 CRunningScript::LoadSpecialCharacter()
{
	CollectParameters(&m_nIp, 1);
	char name[16];
	strncpy(name, (char*)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
	for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
		name[i] = tolower(name[i]);
	CStreaming::RequestSpecialChar(ScriptParams[0] - 1, name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
	m_nIp += KEY_LENGTH_IN_SCRIPT;
	return 0;
}

int8 CRunningScript::CheckPlayerTouchingObjectOnFoot()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	bool isTouching = IsPlayerTouchingObjectOnFoot(pPed, pObject);
	UpdateCompareFlag(isTouching);
	return 0;
}

int8 CRunningScript::CheckCharTouchingObjectOnFoot()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	bool isTouching = IsCharTouchingObjectOnFoot(pPed, pObject);
	UpdateCompareFlag(isTouching);
	return 0;
}

int8 CRunningScript::SetPoliceIgnorePlayer()
{
	CollectParameters(&m_nIp, 2);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	if (ScriptParams[1]) {
		pPed->m_pWanted->m_bIgnoredByCops = true;
		CWorld::StopAllLawEnforcersInTheirTracks();
	}
	else {
		pPed->m_pWanted->m_bIgnoredByCops = false;
	}
	return 0;
}

int8 CRunningScript::GetPlayerChar()
{
	CollectParameters(&m_nIp, 1);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::GetCharHealth()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	ScriptParams[0] = pPed->m_fHealth; // correct cast float to int
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::SetPlayerHealth()
{
	CollectParameters(&m_nIp, 2);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	pPed->m_fHealth = ScriptParams[1];
	return 0;
}
