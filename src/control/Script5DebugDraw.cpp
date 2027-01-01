#include "common.h"

#include "Script.h"
#include "Lines.h"
#include "World.h"
#include "main.h"

uint32 DbgLineColour = 0x0000FFFF; // r = 0, g = 0, b = 255, a = 255

void CTheScripts::DrawDebugSquare(float infX, float infY, float supX, float supY)
{
	CColPoint tmpCP;
	CEntity* tmpEP;
	CVector p1, p2, p3, p4;
	p1 = CVector(infX, infY, -1000.0f);
	CWorld::ProcessVerticalLine(p1, 1000.0f, { &tmpCP, &tmpEP, true, false, false, false, true, false }, nil);
	p1.z = 2.0f + tmpCP.point.z;
	p2 = CVector(supX, supY, -1000.0f);
	CWorld::ProcessVerticalLine(p2, 1000.0f, { &tmpCP, &tmpEP, true, false, false, false, true, false }, nil);
	p2.z = 2.0f + tmpCP.point.z;
	p3 = CVector(infX, supY, -1000.0f);
	CWorld::ProcessVerticalLine(p3, 1000.0f, { &tmpCP, &tmpEP, true, false, false, false, true, false }, nil);
	p3.z = 2.0f + tmpCP.point.z;
	p4 = CVector(supX, infY, -1000.0f);
	CWorld::ProcessVerticalLine(p4, 1000.0f, { &tmpCP, &tmpEP, true, false, false, false, true, false }, nil);
	p4.z = 2.0f + tmpCP.point.z;
	CTheScripts::ScriptDebugLine3D({ p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ p2.x, p2.y, p2.z, p3.x, p3.y, p3.z, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ p3.x, p3.y, p3.z, p4.x, p4.y, p4.z, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ p4.x, p4.y, p4.z, p1.x, p1.y, p1.z, DbgLineColour, DbgLineColour });
}

void CTheScripts::DrawDebugAngledSquare(const CDebugAngledSquare &square)
{
	CColPoint tmpCP;
	CEntity* tmpEP;
	CVector p1, p2, p3, p4;
	p1 = CVector(square.infX, square.infY, -1000.0f);
	CWorld::ProcessVerticalLine(p1, 1000.0f, { &tmpCP, &tmpEP, true, false, false, false, true, false }, nil);
	p1.z = 2.0f + tmpCP.point.z;
	p2 = CVector(square.supX, square.supY, -1000.0f);
	CWorld::ProcessVerticalLine(p2, 1000.0f, { &tmpCP, &tmpEP, true, false, false, false, true, false }, nil);
	p2.z = 2.0f + tmpCP.point.z;
	p3 = CVector(square.rotSupX, square.rotSupY, -1000.0f);
	CWorld::ProcessVerticalLine(p3, 1000.0f, { &tmpCP, &tmpEP, true, false, false, false, true, false }, nil);
	p3.z = 2.0f + tmpCP.point.z;
	p4 = CVector(square.rotInfX, square.rotInfY, -1000.0f);
	CWorld::ProcessVerticalLine(p4, 1000.0f, { &tmpCP, &tmpEP, true, false, false, false, true, false }, nil);
	p4.z = 2.0f + tmpCP.point.z;
	CTheScripts::ScriptDebugLine3D({ p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ p2.x, p2.y, p2.z, p3.x, p3.y, p3.z, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ p3.x, p3.y, p3.z, p4.x, p4.y, p4.z, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ p4.x, p4.y, p4.z, p1.x, p1.y, p1.z, DbgLineColour, DbgLineColour });
}

void CTheScripts::DrawDebugCube(const CDebugCube &cube)
{
	CTheScripts::ScriptDebugLine3D({ cube.infX, cube.infY, cube.infZ, cube.supX, cube.infY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.supX, cube.infY, cube.infZ, cube.supX, cube.supY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.supX, cube.supY, cube.infZ, cube.infX, cube.supY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.infX, cube.supY, cube.infZ, cube.infX, cube.infY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.infX, cube.infY, cube.supZ, cube.supX, cube.infY, cube.supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.supX, cube.infY, cube.supZ, cube.supX, cube.supY, cube.supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.supX, cube.supY, cube.supZ, cube.infX, cube.supY, cube.supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.infX, cube.supY, cube.supZ, cube.infX, cube.infY, cube.supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.infX, cube.infY, cube.supZ, cube.infX, cube.infY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.supX, cube.infY, cube.supZ, cube.supX, cube.infY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.supX, cube.supY, cube.supZ, cube.supX, cube.supY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.infX, cube.supY, cube.supZ, cube.infX, cube.supY, cube.infZ, DbgLineColour, DbgLineColour });
}

void CTheScripts::DrawDebugAngledCube(const CDebugAngledCube &cube)
{
	CTheScripts::ScriptDebugLine3D({ cube.infX, cube.infY, cube.infZ, cube.supX, cube.infY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.supX, cube.infY, cube.infZ, cube.rotSupX, cube.rotSupY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.rotSupX, cube.rotSupY, cube.infZ, cube.rotInfX, cube.rotInfY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.rotInfX, cube.rotInfY, cube.infZ, cube.infX, cube.infY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.infX, cube.infY, cube.supZ, cube.supX, cube.infY, cube.supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.supX, cube.infY, cube.supZ, cube.rotSupX, cube.rotSupY, cube.supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.rotSupX, cube.rotSupY, cube.rotInfX, cube.rotInfY, cube.supY, cube.supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.rotInfX, cube.rotInfY, cube.supZ, cube.infX, cube.infY, cube.supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.infX, cube.infY, cube.supZ, cube.infX, cube.infY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.supX, cube.infY, cube.supZ, cube.supX, cube.infY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.rotSupX, cube.rotSupY, cube.supZ, cube.rotSupX, cube.rotSupY, cube.infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ cube.rotInfX, cube.rotInfY, cube.supZ, cube.rotInfX, cube.rotInfY, cube.infZ, DbgLineColour, DbgLineColour });
}
