#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "BulletInfo.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5LocateJudge.h"
#include "ValueTable.h"

static const ValueRow<int32, bool> CommandsIn3D[] = {
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_3D, true },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_3D, true },
	{ COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_3D, true },
};

static bool
Is3DLocatePlayerCharCommand(int32 command)
{
	return FindValue<int32, bool>(CommandsIn3D, command, false);
}

static void
DecidePlayerCharByVehicle(int32 command, CPlayerInfo *pPlayerInfo, bool &result)
{
	switch (command) {
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_2D:
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_3D:
		result = true;
		break;
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_2D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_3D:
		result = !pPlayerInfo->m_pPed->bInVehicle;
		break;
	case COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_2D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_3D:
		result = pPlayerInfo->m_pPed->bInVehicle;
		break;
	default:
		script_assert(false);
		break;
	}
}

struct AreaNearChar
{
	float X;
	float Y;
	float dX;
	float dY;
};

static bool
IsWithinRectangle(const CVector &pos, const AreaNearChar &area)
{
	return area.X - area.dX <= pos.x &&
		area.X + area.dX >= pos.x &&
		area.Y - area.dY <= pos.y &&
		area.Y + area.dY >= pos.y;
}

static float
GetHeightToHighlight(bool b3D, const float &Z)
{
	return b3D ? Z : MAP_Z_LOW_LIMIT;
}

static void
CollectAreaParameters(CRunningScript *script, uint32 *pIp, bool b3D)
{
	script->CollectParameters(pIp, b3D ? 6 : 5);
}

static void
DrawDebugArea(bool b3D, const AreaNearChar &area, const float &Z, const float &dZ)
{
	if (!CTheScripts::DbgFlag)
		return;
	if (b3D)
		CTheScripts::DrawDebugCube({ area.X - area.dX, area.Y - area.dY, Z - dZ, area.X + area.dX, area.Y + area.dY, Z + dZ });
	else
		CTheScripts::DrawDebugSquare(area.X - area.dX, area.Y - area.dY, area.X + area.dX, area.Y + area.dY);
}

void CRunningScript::LocatePlayerCharCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	b3D = Is3DLocatePlayerCharCommand(command);
	CollectAreaParameters(this, pIp, b3D);
	CPlayerInfo* pPlayerInfo = &CWorld::Players[ScriptParams[0]];
	CPed* pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	script_assert(pTarget);
	CVector pos = pPlayerInfo->GetPos();
	if (pTarget->bInVehicle) {
		X = pTarget->m_pMyVehicle->GetPosition().x;
		Y = pTarget->m_pMyVehicle->GetPosition().y;
		Z = pTarget->m_pMyVehicle->GetPosition().z;
	} else {
		X = pTarget->GetPosition().x;
		Y = pTarget->GetPosition().y;
		Z = pTarget->GetPosition().z;
	}
	dX = *(float*)&ScriptParams[2];
	dY = *(float*)&ScriptParams[3];
	if (b3D) {
		dZ = *(float*)&ScriptParams[4];
		debug = ScriptParams[5];
	}
	else {
		debug = ScriptParams[4];
	}
	result = false;
	bool in_area;
	if (b3D) {
		in_area = IsWithinRectangle(pos, { X, Y, dX, dY }) &&
			Z - dZ <= pos.z &&
			Z + dZ >= pos.z;
	}
	else {
		in_area = IsWithinRectangle(pos, { X, Y, dX, dY });
	}
	if (in_area) {
		DecidePlayerCharByVehicle(command, pPlayerInfo, result);
	}
	UpdateCompareFlag(result);
	if (debug)
#ifdef FIX_BUGS
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { X - dX, Y - dY, X + dX, Y + dY }, GetHeightToHighlight(b3D, Z));
#else
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { X - dX, Y - dY, X + dX, Y + dX }, GetHeightToHighlight(b3D, Z));
#endif
	DrawDebugArea(b3D, { X, Y, dX, dY }, Z, dZ);
}
