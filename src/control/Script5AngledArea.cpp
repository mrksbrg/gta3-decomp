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
WrapToOneTurn(float &initAngle)
{
	while (initAngle < 0.0f)
		initAngle += TWOPI;
	while (initAngle > TWOPI)
		initAngle -= TWOPI;
}

static void
SwapHeightsIfReversed(float &infZ, float &supZ)
{
	if (infZ > supZ) {
		infZ = *(float*)&ScriptParams[6];
		supZ = *(float*)&ScriptParams[3];
	}
}

struct AngledAreaPlace
{
	float X;
	float Y;
	float z;
	float side1X;
	float side1Y;
	float side1Length;
	float side2X;
	float side2Y;
	float side2Length;
};

static bool
IsInsideAngledArea(bool b3D, const AngledAreaPlace &place, const float &infZ, const float &supZ)
{
	float positionAlongSide1 = place.X * place.side1X / place.side1Length + place.Y * place.side1Y / place.side1Length;
	bool in_area = false;
	if (positionAlongSide1 >= 0.0f && positionAlongSide1 <= place.side1Length) {
		float positionAlongSide2 = place.X * place.side2X / place.side2Length + place.Y * place.side2Y / place.side2Length;
		if (positionAlongSide2 >= 0.0f && positionAlongSide2 <= place.side2Length) {
			in_area = !b3D || place.z >= infZ && place.z <= supZ;
		}
	}
	return in_area;
}

static void
CollectAreaParameters(CRunningScript *script, uint32 *pIp, bool b3D)
{
	script->CollectParameters(pIp, b3D ? 9 : 7);
}

void CRunningScript::PlayerInAngledAreaCheckCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug, decided = false;
	float infX, infY, infZ, supX, supY, supZ, side2length;
	CheckIfPlayerInAngledAreaIs3D(command, b3D);
	CollectAreaParameters(this, pIp, b3D);
	CPlayerInfo* pPlayerInfo = &CWorld::Players[ScriptParams[0]];
	RequirePlayerInAngledAreaToStop(command, pPlayerInfo, result, decided);
	infX = *(float*)&ScriptParams[1];
	infY = *(float*)&ScriptParams[2];
	if (b3D) {
		infZ = *(float*)&ScriptParams[3];
		supX = *(float*)&ScriptParams[4];
		supY = *(float*)&ScriptParams[5];
		supZ = *(float*)&ScriptParams[6];
		SwapHeightsIfReversed(infZ, supZ);
		side2length = *(float*)&ScriptParams[7];
		debug = ScriptParams[8];
	}
	else {
		supX = *(float*)&ScriptParams[3];
		supY = *(float*)&ScriptParams[4];
		side2length = *(float*)&ScriptParams[5];
		debug = ScriptParams[6];
	}
	float initAngle = CGeneral::GetRadianAngleBetweenPoints(infX, infY, supX, supY) + HALFPI;
	WrapToOneTurn(initAngle);
	// it looks like the idea is to use a rectangle using the diagonal of the rectangle as
	// the side of new rectangle, with "length" being the length of second side
	float rotatedSupX = supX + side2length * Sin(initAngle);
	float rotatedSupY = supY - side2length * Cos(initAngle);
	float rotatedInfX = infX + side2length * Sin(initAngle);
	float rotatedInfY = infY - side2length * Cos(initAngle);
	float side1X = supX - infX;
	float side1Y = supY - infY;
	float side1Length = CVector2D(side1X, side1Y).Magnitude();
	float side2X = rotatedInfX - infX;
	float side2Y = rotatedInfY - infY;
	float side2Length = CVector2D(side2X, side2Y).Magnitude(); // == side2length?
	if (!decided) {
		CVector pos = pPlayerInfo->GetPos();
		result = false;
		float X = pos.x - infX;
		float Y = pos.y - infY;
		bool in_area = IsInsideAngledArea(b3D, { X, Y, pos.z, side1X, side1Y, side1Length, side2X, side2Y, side2Length }, infZ, supZ);

		if (in_area) {
			JudgePlayerInAngledAreaCommand(command, pPlayerInfo, result);
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		CTheScripts::HighlightImportantAngledArea((uintptr)this + m_nIp, { infX, infY, supX, supY,
			rotatedSupX, rotatedSupY, rotatedInfX, rotatedInfY }, b3D ? (infZ + supZ) / 2 : MAP_Z_LOW_LIMIT);
	if (!CTheScripts::DbgFlag)
		return;
	if (b3D)
		CTheScripts::DrawDebugAngledCube({ infX, infY, infZ, supX, supY, supZ,
			rotatedSupX, rotatedSupY, rotatedInfX, rotatedInfY });
	else
		CTheScripts::DrawDebugAngledSquare({ infX, infY, supX, supY,
			rotatedSupX, rotatedSupY, rotatedInfX, rotatedInfY });
}
