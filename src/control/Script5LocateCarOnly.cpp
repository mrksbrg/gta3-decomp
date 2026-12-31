#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "BulletInfo.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5LocateJudge.h"

static bool
Is3DLocateCarCommand(int32 command)
{
	bool b3D;
	switch (command) {
	case COMMAND_LOCATE_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	return b3D;
}

static void
DecideByStoppedCar(CVehicle* pVehicle, bool& result, bool& decided)
{
	if (!CTheScripts::IsVehicleStopped(pVehicle)) {
		result = false;
		decided = true;
	}
}

static bool
IsWithinDistance2D(const CVector &pos, const CVector2D &centre, const CVector2D &distance)
{
	return centre.x - distance.x <= pos.x &&
		centre.x + distance.x >= pos.x &&
		centre.y - distance.y <= pos.y &&
		centre.y + distance.y >= pos.y;
}

static void
DecideByStopCommand(CVehicle *pVehicle, int32 command, bool &result, bool &decided)
{
	switch (command) {
	case COMMAND_LOCATE_STOPPED_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CAR_3D:
		DecideByStoppedCar(pVehicle, result, decided);
		break;
	default:
		break;
	}
}

static bool
IsWithinHeight(const CVector &pos, const float &Z, const float &dZ)
{
	return Z - dZ <= pos.z &&
		Z + dZ >= pos.z;
}

static void
CollectAreaParameters(CRunningScript *script, uint32 *pIp, bool b3D)
{
	script->CollectParameters(pIp, b3D ? 8 : 6);
}

struct AreaForCar
{
	float X;
	float Y;
	float dX;
	float dY;
};

static void
DrawDebugArea(bool b3D, const AreaForCar &area, const float &Z, const float &dZ)
{
	if (CTheScripts::DbgFlag) {
		if (b3D)
			CTheScripts::DrawDebugCube({ area.X - area.dX, area.Y - area.dY, Z - dZ, area.X + area.dX, area.Y + area.dY, Z + dZ });
		else
			CTheScripts::DrawDebugSquare(area.X - area.dX, area.Y - area.dY, area.X + area.dX, area.Y + area.dY);
	}
}

void CRunningScript::LocateCarCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug, decided = false;
	float X, Y, Z, dX, dY, dZ;
	b3D = Is3DLocateCarCommand(command);
	CollectAreaParameters(this, pIp, b3D);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CVector pos = pVehicle->GetPosition();
	DecideByStopCommand(pVehicle, command, result, decided);
	X = *(float*)&ScriptParams[1];
	Y = *(float*)&ScriptParams[2];
	if (b3D) {
		Z = *(float*)&ScriptParams[3];
		dX = *(float*)&ScriptParams[4];
		dY = *(float*)&ScriptParams[5];
		dZ = *(float*)&ScriptParams[6];
		debug = ScriptParams[7];
	}
	else {
		dX = *(float*)&ScriptParams[3];
		dY = *(float*)&ScriptParams[4];
		debug = ScriptParams[5];
	}
	if (!decided) {
		result = false;
		bool in_area;
		if (b3D) {
			in_area = IsWithinDistance2D(pos, CVector2D(X, Y), CVector2D(dX, dY)) &&
				IsWithinHeight(pos, Z, dZ);
		}
		else {
			in_area = IsWithinDistance2D(pos, CVector2D(X, Y), CVector2D(dX, dY));
		}
		result = in_area;
	}
	UpdateCompareFlag(result);
	if (debug)
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { X - dX, Y - dY, X + dX, Y + dY }, b3D ? Z : MAP_Z_LOW_LIMIT);
	DrawDebugArea(b3D, { X, Y, dX, dY }, Z, dZ);
}
