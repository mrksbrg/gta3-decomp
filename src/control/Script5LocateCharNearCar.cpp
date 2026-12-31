#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "BulletInfo.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5LocateJudge.h"

static bool
Is3DLocateCharCarCommand(int32 command)
{
	bool b3D;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	return b3D;
}

static void
DecideCharCarByVehicle(int32 command, CPed *pPed, bool &result)
{
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_2D:
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_3D:
		result = true;
		break;
	case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_3D:
		result = !pPed->bInVehicle;
		break;
	case COMMAND_LOCATE_CHAR_IN_CAR_CAR_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CAR_3D:
		result = pPed->bInVehicle;
		break;
	default:
		script_assert(false);
		break;
	}
}

static bool
IsCharNearCar2D(const CVector &pos, float X, float Y, const CVector2D &distance)
{
	return X - distance.x <= pos.x &&
		X + distance.x >= pos.x &&
		Y - distance.y <= pos.y &&
		Y + distance.y >= pos.y;
}

static bool
IsWithinHeight(const CVector &pos, const float &Z, const float &dZ)
{
	return Z - dZ <= pos.z &&
		Z + dZ >= pos.z;
}

static CVector
GetPositionOfPed(CPed *pPed)
{
	return pPed->bInVehicle ? pPed->m_pMyVehicle->GetPosition() : pPed->GetPosition();
}

static void
JudgeIfInArea(bool in_area, int32 command, CPed *pPed, bool &result)
{
	if (in_area)
		DecideCharCarByVehicle(command, pPed, result);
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

void CRunningScript::LocateCharCarCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	b3D = Is3DLocateCharCarCommand(command);
	CollectParameters(pIp, GetNumberOfParameters(b3D));
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVehicle* pTarget = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	script_assert(pTarget);
	CVector pos = GetPositionOfPed(pPed);
	X = pTarget->GetPosition().x;
	Y = pTarget->GetPosition().y;
	Z = pTarget->GetPosition().z;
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
		in_area = IsCharNearCar2D(pos, X, Y, CVector2D(dX, dY)) &&
			IsWithinHeight(pos, Z, dZ);
	}
	else {
		in_area = IsCharNearCar2D(pos, X, Y, CVector2D(dX, dY));
	}
	JudgeIfInArea(in_area, command, pPed, result);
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
