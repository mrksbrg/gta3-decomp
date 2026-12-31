#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "BulletInfo.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5LocateJudge.h"

#if GTA_VERSION > GTA3_PS2_160
static bool
Is3DLocateCharObjectCommand(int32 command)
{
	bool b3D;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	return b3D;
}
#endif

#if GTA_VERSION > GTA3_PS2_160
static void
DecideCharObjectByVehicle(int32 command, CPed *pPed, bool &result)
{
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_2D:
	case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_3D:
		result = true;
		break;
	case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_3D:
		result = !pPed->bInVehicle;
		break;
	case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_3D:
		result = pPed->bInVehicle;
		break;
	default:
		script_assert(false);
		break;
	}
}
#endif

#if GTA_VERSION > GTA3_PS2_160
static bool
IsCharNearObject2D(const CVector &pos, float X, float Y, const CVector2D &distance)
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
		DecideCharObjectByVehicle(command, pPed, result);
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

void CRunningScript::LocateCharObjectCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	b3D = Is3DLocateCharObjectCommand(command);
	CollectParameters(pIp, GetNumberOfParameters(b3D));
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CObject* pTarget = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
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
		in_area = IsCharNearObject2D(pos, X, Y, CVector2D(dX, dY)) &&
			IsWithinHeight(pos, Z, dZ);
	}
	else {
		in_area = IsCharNearObject2D(pos, X, Y, CVector2D(dX, dY));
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
#endif
