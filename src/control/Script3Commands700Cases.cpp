#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "CarCtrl.h"
#include "Cranes.h"
#include "CutsceneMgr.h"
#include "General.h"
#include "Pools.h"
#include "Streaming.h"

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static void
ReadLowerCaseName(CRunningScript *self, char *name)
{
	strncpy(name, (const char*)&CTheScripts::ScriptSpace[self->m_nIp], KEY_LENGTH_IN_SCRIPT);
	for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
		name[i] = tolower(name[i]);
}

int8 CRunningScript::GetClosestCharNode()
{
	CollectParameters(&m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	CPathNode* pNode = &ThePaths.m_pathNodes[ThePaths.FindNodeClosestToCoors(pos, { 1, 999999.9f })];
	*(CVector*)&ScriptParams[0] = pNode->GetPosition();
	StoreParameters(&m_nIp, 3);
	return 0;
}

int8 CRunningScript::GosubFile()
{
	CollectParameters(&m_nIp, 2);
	script_assert(m_nStackPointer < MAX_STACK_DEPTH);
	m_anStack[m_nStackPointer++] = m_nIp;
	SetIP(ScriptParams[0]);
	// ScriptParams[1] == filename
	return 0;
}

int8 CRunningScript::GetGroundZFor3DCoord()
{
	CollectParameters(&m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	bool success;
	*(float*)&ScriptParams[0] = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &success);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::IsPlayerInTaxi()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	UpdateCompareFlag(pPed->bInVehicle && pPed->m_pMyVehicle->IsTaxi());
	return 0;
}

int8 CRunningScript::GetCarSpeed()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	*(float*)&ScriptParams[0] = pVehicle->GetSpeed().Magnitude() * GAME_SPEED_TO_METERS_PER_SECOND;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::LoadCutscene()
{
	char name[KEY_LENGTH_IN_SCRIPT];
	strncpy(name, (const char*)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
	m_nIp += KEY_LENGTH_IN_SCRIPT;
	CCutsceneMgr::LoadCutsceneData(name);
	return 0;
}

int8 CRunningScript::LoadSpecialModel()
{
	CollectParameters(&m_nIp, 1);
	char name[KEY_LENGTH_IN_SCRIPT];
	ReadLowerCaseName(this, name);
	CStreaming::RequestSpecialModel(ScriptParams[0], name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
	m_nIp += KEY_LENGTH_IN_SCRIPT;
	return 0;
}

int8 CRunningScript::CreateCutsceneHead()
{
	CollectParameters(&m_nIp, 2);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	CCutsceneHead* pCutHead = CCutsceneMgr::AddCutsceneHead(pObject, ScriptParams[1]);
	ScriptParams[0] = CPools::GetObjectPool()->GetIndex(pCutHead);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::SetCutsceneHeadAnim()
{
	CollectParameters(&m_nIp, 1);
	CObject* pCutHead = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pCutHead);
	char name[KEY_LENGTH_IN_SCRIPT];
	strncpy(name, (const char*)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
	m_nIp += KEY_LENGTH_IN_SCRIPT;
	CTimer::Stop();
	CCutsceneMgr::SetHeadAnim(name, pCutHead);
	CTimer::Update();
	return 0;
}

int8 CRunningScript::SetCharRunning()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bIsRunning = (ScriptParams[1] != 0);
	return 0;
}

int8 CRunningScript::CreateObjectForCutscene()
{
	CollectParameters(&m_nIp, 1);
	CCutsceneObject* pCutObj = CCutsceneMgr::CreateCutsceneObject(ScriptParams[0]);
	ScriptParams[0] = CPools::GetObjectPool()->GetIndex(pCutObj);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::SetAnimOfCutsceneObject()
{
	CollectParameters(&m_nIp, 1);
	char name[KEY_LENGTH_IN_SCRIPT];
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	strncpy(name, (const char*)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
	m_nIp += KEY_LENGTH_IN_SCRIPT;
	CCutsceneMgr::SetCutsceneAnim(name, pObject);
	return 0;
}
