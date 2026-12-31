#include "common.h"
#include "Script.h"
#include "BulletInfo.h"
#include "Cranes.h"
#include "Explosion.h"
#include "Zones.h"

static void
SwapBoundsIfReversed(float &inf, float &sup, int32 infParam, int32 supParam)
{
	if (inf > sup) {
		inf = *(float*)&ScriptParams[infParam];
		sup = *(float*)&ScriptParams[supParam];
	}
}

int8 CRunningScript::IsAreaOccupied()
{
	CollectParameters(&m_nIp, 11);
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float infZ = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	float supZ = *(float*)&ScriptParams[5];
	SwapBoundsIfReversed(infX, supX, 3, 0);
	SwapBoundsIfReversed(infY, supY, 4, 1);
	SwapBoundsIfReversed(infZ, supZ, 5, 2);
	int16 total;
	CWorld::FindObjectsIntersectingCube(CVector(infX, infY, infZ),
		CVector(supX, supY, supZ),
		{ &total, 2, nil },
		{ !!ScriptParams[6], !!ScriptParams[7], !!ScriptParams[8], !!ScriptParams[9], !!ScriptParams[10] });
	UpdateCompareFlag(total > 0);
	return 0;
}

int8 CRunningScript::IsExplosionInArea()
{
	CollectParameters(&m_nIp, 7);
	float infX = *(float*)&ScriptParams[1];
	float infY = *(float*)&ScriptParams[2];
	float infZ = *(float*)&ScriptParams[3];
	float supX = *(float*)&ScriptParams[4];
	float supY = *(float*)&ScriptParams[5];
	float supZ = *(float*)&ScriptParams[6];
	SwapBoundsIfReversed(infX, supX, 4, 1);
	SwapBoundsIfReversed(infY, supY, 5, 2);
	SwapBoundsIfReversed(infZ, supZ, 6, 3);
	UpdateCompareFlag(CExplosion::TestForExplosionInArea((eExplosionType)ScriptParams[0],
		{ infX, supX, infY, supY, infZ, supZ }));
	return 0;
}

int8 CRunningScript::IsExplosionInZone()
{
	CollectParameters(&m_nIp, 1);
	char zone[KEY_LENGTH_IN_SCRIPT];
	CTheScripts::ReadTextLabelFromScript(&m_nIp, zone);
	int zone_id = CTheZones::FindZoneByLabelAndReturnIndex(zone);
	if (zone_id != -1)
		m_nIp += KEY_LENGTH_IN_SCRIPT;
	CZone* pZone = CTheZones::GetZone(zone_id);
	UpdateCompareFlag(CExplosion::TestForExplosionInArea((eExplosionType)ScriptParams[0],
		{ pZone->minx, pZone->maxx, pZone->miny, pZone->maxy, pZone->minz, pZone->maxz }));
	return 0;
}

int8 CRunningScript::IsSniperBulletInArea()
{
	CollectParameters(&m_nIp, 6);
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float infZ = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	float supZ = *(float*)&ScriptParams[5];
	SwapBoundsIfReversed(infX, supX, 3, 0);
	SwapBoundsIfReversed(infY, supY, 4, 1);
	SwapBoundsIfReversed(infZ, supZ, 5, 2);
	UpdateCompareFlag(CBulletInfo::TestForSniperBullet({ infX, supX, infY, supY, infZ, supZ }));
	return 0;
}
