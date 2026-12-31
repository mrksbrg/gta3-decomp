#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "General.h"
#include "Pools.h"
#include "Shadows.h"
#include "World.h"
#include "main.h"
#include "Script5AreaChecks.h"

static void
SwapIfReversed(float &inf, float &sup)
{
	if (inf > sup) {
		float tmp = inf;
		inf = sup;
		sup = tmp;
	}
}

static bool
IsWithinArea2D(const CVector &pos, const CVector2D &inf, const CVector2D &sup)
{
	return inf.x <= pos.x &&
		sup.x >= pos.x &&
		inf.y <= pos.y &&
		sup.y >= pos.y;
}

static void
SwapHeightsIfReversed(float &infZ, float &supZ)
{
	if (infZ > supZ) {
		infZ = *(float*)&ScriptParams[6];
		supZ = *(float*)&ScriptParams[3];
	}
}

static bool
IsWithinHeight(const CVector &pos, const float &infZ, const float &supZ)
{
	return infZ <= pos.z &&
		supZ >= pos.z;
}

static CVector
GetPositionOfPed(CPed *pPed)
{
	return pPed->bInVehicle ? pPed->m_pMyVehicle->GetPosition() : pPed->GetPosition();
}

static void
CollectAreaParameters(CRunningScript *script, uint32 *pIp, bool b3D)
{
	script->CollectParameters(pIp, b3D ? 8 : 6);
}

struct CheckedCharArea
{
	float infX;
	float infY;
	float supX;
	float supY;
};

static void
DrawDebugArea(bool b3D, const CheckedCharArea &area, const float &infZ, const float &supZ)
{
	if (!CTheScripts::DbgFlag)
		return;
	if (b3D)
		CTheScripts::DrawDebugCube({ area.infX, area.infY, infZ, area.supX, area.supY, supZ });
	else
		CTheScripts::DrawDebugSquare(area.infX, area.infY, area.supX, area.supY);
}

void CRunningScript::CharInAreaCheckCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug, decided = false;
	float infX, infY, infZ, supX, supY, supZ;
	CheckIfCharInAreaIs3D(command, b3D);
	CollectAreaParameters(this, pIp, b3D);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVector pos = GetPositionOfPed(pPed);
	RequireCharToStop(command, pPed, result, decided);
	infX = *(float*)&ScriptParams[1];
	infY = *(float*)&ScriptParams[2];
	if (b3D) {
		infZ = *(float*)&ScriptParams[3];
		supX = *(float*)&ScriptParams[4];
		supY = *(float*)&ScriptParams[5];
		supZ = *(float*)&ScriptParams[6];
		SwapHeightsIfReversed(infZ, supZ);
		debug = ScriptParams[7];
	}
	else {
		supX = *(float*)&ScriptParams[3];
		supY = *(float*)&ScriptParams[4];
		debug = ScriptParams[5];
	}
	SwapIfReversed(infX, supX);
	SwapIfReversed(infY, supY);
	if (!decided) {
		result = false;
		bool in_area;
		if (b3D) {
			in_area = IsWithinArea2D(pos, CVector2D(infX, infY), CVector2D(supX, supY)) &&
				IsWithinHeight(pos, infZ, supZ);
		}
		else {
			in_area = IsWithinArea2D(pos, CVector2D(infX, infY), CVector2D(supX, supY));
		}
		if (in_area) {
			JudgeCharInAreaCommand(command, pPed, result);
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { infX, infY, supX, supY }, b3D ? (infZ + supZ) / 2 : MAP_Z_LOW_LIMIT);
	DrawDebugArea(b3D, { infX, infY, supX, supY }, infZ, supZ);
}
