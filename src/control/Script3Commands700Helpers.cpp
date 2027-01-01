#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Boat.h"
#include "CarCtrl.h"
#include "Cranes.h"
#include "CutsceneMgr.h"
#include "Fire.h"
#include "General.h"
#include "Garages.h"
#include "Messages.h"
#include "Pickups.h"
#include "Population.h"
#include "Pools.h"
#include "ProjectileInfo.h"
#include "Stats.h"
#include "Streaming.h"
#include "WaterLevel.h"
#include "Zones.h"
#include "Wanted.h"
#include "Script3Commands700Helpers.h"

void
CheckForProjectileInArea(CRunningScript *script)
{
	script->CollectParameters(&script->m_nIp, 6);
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float infZ = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	float supZ = *(float*)&ScriptParams[5];
	if (infX > supX) {
		infX = *(float*)&ScriptParams[3];
		supX = *(float*)&ScriptParams[0];
	}
	if (infY > supY) {
		infY = *(float*)&ScriptParams[4];
		supY = *(float*)&ScriptParams[1];
	}
	if (infZ > supZ) {
		infZ = *(float*)&ScriptParams[5];
		supZ = *(float*)&ScriptParams[2];
	}
	script->UpdateCompareFlag(CProjectileInfo::IsProjectileInRange({ infX, supX, infY, supY, infZ, supZ }, false));
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugCube({ infX, infY, infZ, supX, supY, supZ });
}

void
CheckCarDamagedByWeapon(CRunningScript *script)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (!pVehicle)
		printf("HAS_CAR_BEEN_DAMAGED_BY_WEAPON - Vehicle doesn't exist\n");
	script->UpdateCompareFlag(pVehicle && pVehicle->m_nLastWeaponDamage == ScriptParams[1]);
}

void
CheckShootingInArea(CRunningScript *script, CPed *pPed)
{
	float x1 = *(float*)&ScriptParams[1];
	float y1 = *(float*)&ScriptParams[2];
	float x2 = *(float*)&ScriptParams[3];
	float y2 = *(float*)&ScriptParams[4];
	script->UpdateCompareFlag(pPed->bIsShooting && pPed->IsWithinArea(x1, y1, x2, y2));
	if (ScriptParams[5])
		CTheScripts::HighlightImportantArea((uintptr)script + script->m_nIp, { x1, y1, x2, y2 }, MAP_Z_LOW_LIMIT);
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugSquare(x1, y1, x2, y2);
}

bool
IsEntityOnScreen(CEntity *pEntity)
{
	return TheCamera.IsSphereVisible(pEntity->GetBoundCentre(), pEntity->GetBoundRadius());
}

void
CheckCharDamagedByWeapon(CRunningScript *script)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (!pPed)
		printf("HAS_CHAR_BEEN_DAMAGED_BY_WEAPON - Character doesn't exist\n");
	script->UpdateCompareFlag(pPed && pPed->m_lastWepDam == ScriptParams[1]);
}

void
RegisterMissionPassed(CRunningScript *script)
{
	char name[KEY_LENGTH_IN_SCRIPT];
	strncpy(name, (const char*)&CTheScripts::ScriptSpace[script->m_nIp], KEY_LENGTH_IN_SCRIPT);
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	strncpy(CStats::LastMissionPassedName, name, KEY_LENGTH_IN_SCRIPT);
	++CStats::MissionsPassed;
	CStats::CheckPointReachedSuccessfully();
}
