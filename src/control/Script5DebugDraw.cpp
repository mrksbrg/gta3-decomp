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
	CWorld::ProcessVerticalLine(p1, 1000.0f, tmpCP, tmpEP, true, false, false, false, true, false, nil);
	p1.z = 2.0f + tmpCP.point.z;
	p2 = CVector(supX, supY, -1000.0f);
	CWorld::ProcessVerticalLine(p2, 1000.0f, tmpCP, tmpEP, true, false, false, false, true, false, nil);
	p2.z = 2.0f + tmpCP.point.z;
	p3 = CVector(infX, supY, -1000.0f);
	CWorld::ProcessVerticalLine(p3, 1000.0f, tmpCP, tmpEP, true, false, false, false, true, false, nil);
	p3.z = 2.0f + tmpCP.point.z;
	p4 = CVector(supX, infY, -1000.0f);
	CWorld::ProcessVerticalLine(p4, 1000.0f, tmpCP, tmpEP, true, false, false, false, true, false, nil);
	p4.z = 2.0f + tmpCP.point.z;
	CTheScripts::ScriptDebugLine3D({ p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ p2.x, p2.y, p2.z, p3.x, p3.y, p3.z, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ p3.x, p3.y, p3.z, p4.x, p4.y, p4.z, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ p4.x, p4.y, p4.z, p1.x, p1.y, p1.z, DbgLineColour, DbgLineColour });
}

void CTheScripts::DrawDebugAngledSquare(float infX, float infY, float supX, float supY, float rotSupX, float rotSupY, float rotInfX, float rotInfY)
{
	CColPoint tmpCP;
	CEntity* tmpEP;
	CVector p1, p2, p3, p4;
	p1 = CVector(infX, infY, -1000.0f);
	CWorld::ProcessVerticalLine(p1, 1000.0f, tmpCP, tmpEP, true, false, false, false, true, false, nil);
	p1.z = 2.0f + tmpCP.point.z;
	p2 = CVector(supX, supY, -1000.0f);
	CWorld::ProcessVerticalLine(p2, 1000.0f, tmpCP, tmpEP, true, false, false, false, true, false, nil);
	p2.z = 2.0f + tmpCP.point.z;
	p3 = CVector(rotSupX, rotSupY, -1000.0f);
	CWorld::ProcessVerticalLine(p3, 1000.0f, tmpCP, tmpEP, true, false, false, false, true, false, nil);
	p3.z = 2.0f + tmpCP.point.z;
	p4 = CVector(rotInfX, rotInfY, -1000.0f);
	CWorld::ProcessVerticalLine(p4, 1000.0f, tmpCP, tmpEP, true, false, false, false, true, false, nil);
	p4.z = 2.0f + tmpCP.point.z;
	CTheScripts::ScriptDebugLine3D({ p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ p2.x, p2.y, p2.z, p3.x, p3.y, p3.z, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ p3.x, p3.y, p3.z, p4.x, p4.y, p4.z, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ p4.x, p4.y, p4.z, p1.x, p1.y, p1.z, DbgLineColour, DbgLineColour });
}

void CTheScripts::DrawDebugCube(float infX, float infY, float infZ, float supX, float supY, float supZ)
{
	CTheScripts::ScriptDebugLine3D({ infX, infY, infZ, supX, infY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ supX, infY, infZ, supX, supY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ supX, supY, infZ, infX, supY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ infX, supY, infZ, infX, infY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ infX, infY, supZ, supX, infY, supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ supX, infY, supZ, supX, supY, supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ supX, supY, supZ, infX, supY, supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ infX, supY, supZ, infX, infY, supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ infX, infY, supZ, infX, infY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ supX, infY, supZ, supX, infY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ supX, supY, supZ, supX, supY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ infX, supY, supZ, infX, supY, infZ, DbgLineColour, DbgLineColour });
}

void CTheScripts::DrawDebugAngledCube(float infX, float infY, float infZ, float supX, float supY, float supZ, float rotSupX, float rotSupY, float rotInfX, float rotInfY)
{
	CTheScripts::ScriptDebugLine3D({ infX, infY, infZ, supX, infY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ supX, infY, infZ, rotSupX, rotSupY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ rotSupX, rotSupY, infZ, rotInfX, rotInfY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ rotInfX, rotInfY, infZ, infX, infY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ infX, infY, supZ, supX, infY, supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ supX, infY, supZ, rotSupX, rotSupY, supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ rotSupX, rotSupY, rotInfX, rotInfY, supY, supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ rotInfX, rotInfY, supZ, infX, infY, supZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ infX, infY, supZ, infX, infY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ supX, infY, supZ, supX, infY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ rotSupX, rotSupY, supZ, rotSupX, rotSupY, infZ, DbgLineColour, DbgLineColour });
	CTheScripts::ScriptDebugLine3D({ rotInfX, rotInfY, supZ, rotInfX, rotInfY, infZ, DbgLineColour, DbgLineColour });
}
