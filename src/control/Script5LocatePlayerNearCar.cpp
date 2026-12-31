#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "BulletInfo.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5LocateJudge.h"

static bool
Is3DLocatePlayerCarCommand(int32 command)
{
	bool b3D;
	switch (command) {
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	return b3D;
}

static void
DecidePlayerCarByVehicle(int32 command, CPlayerInfo *pPlayerInfo, bool &result)
{
	switch (command) {
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_2D:
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_3D:
		result = true;
		break;
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_2D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_3D:
		result = !pPlayerInfo->m_pPed->bInVehicle;
		break;
	case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_2D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_3D:
		result = pPlayerInfo->m_pPed->bInVehicle;
		break;
	default:
		script_assert(false);
		break;
	}
}

static void
ReadHeightAndDebug(bool b3D, float &dZ, bool &debug)
{
	if (b3D) {
		dZ = *(float*)&ScriptParams[4];
		debug = ScriptParams[5];
	}
	else {
		debug = ScriptParams[4];
	}
}

struct LocateRectangle
{
	float X;
	float Y;
	float dX;
	float dY;
};

static bool
IsWithinRectangle(const CVector &pos, const LocateRectangle &area)
{
	return area.X - area.dX <= pos.x &&
		area.X + area.dX >= pos.x &&
		area.Y - area.dY <= pos.y &&
		area.Y + area.dY >= pos.y;
}

static void
JudgeIfInArea(bool in_area, int32 command, CPlayerInfo *pPlayerInfo, bool &result)
{
	if (in_area)
		DecidePlayerCarByVehicle(command, pPlayerInfo, result);
}

static float
GetHeightToHighlight(bool b3D, const float &Z)
{
	return b3D ? Z : MAP_Z_LOW_LIMIT;
}

static int16
GetNumberOfParameters(bool b3D)
{
	return b3D ? 6 : 5;
}

void CRunningScript::LocatePlayerCarCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	b3D = Is3DLocatePlayerCarCommand(command);
	CollectParameters(pIp, GetNumberOfParameters(b3D));
	CPlayerInfo* pPlayerInfo = &CWorld::Players[ScriptParams[0]];
	CVehicle* pTarget = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	script_assert(pTarget);
	CVector pos = pPlayerInfo->GetPos();
	X = pTarget->GetPosition().x;
	Y = pTarget->GetPosition().y;
	Z = pTarget->GetPosition().z;
	dX = *(float*)&ScriptParams[2];
	dY = *(float*)&ScriptParams[3];
	ReadHeightAndDebug(b3D, dZ, debug);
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
	JudgeIfInArea(in_area, command, pPlayerInfo, result);
	UpdateCompareFlag(result);
	if (debug)
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { X - dX, Y - dY, X + dX, Y + dY }, GetHeightToHighlight(b3D, Z));
	if (!CTheScripts::DbgFlag)
		return;
	if (b3D)
		CTheScripts::DrawDebugCube({ X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ });
	else
		CTheScripts::DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
}
