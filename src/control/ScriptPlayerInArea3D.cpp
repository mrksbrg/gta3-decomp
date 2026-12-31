#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Replay.h"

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
		UpdateCompareFlag(ped->m_pMyVehicle->IsWithinArea({ x1, y1, z1, x2, y2, z2 }));
	else
		UpdateCompareFlag(ped->IsWithinArea({ x1, y1, z1, x2, y2, z2 }));
	if (ScriptParams[7])
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { x1, y1, x2, y2 }, (z1 + z2) / 2);
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugCube({ x1, y1, z1, x2, y2, z2 });
	return 0;
}
