#include "common.h"
#include "BulletInfo.h"
#include "AnimBlendAssociation.h"
#include "DMAudio.h"
#include "AudioScriptObject.h"
#include "RpAnimBlend.h"
#include "Entity.h"
#include "EventList.h"
#include "Fire.h"
#include "Glass.h"
#include "Particle.h"
#include "Ped.h"
#include "Object.h"
#include "Stats.h"
#include "Timer.h"
#include "Vehicle.h"
#include "Weapon.h"
#include "WeaponInfo.h"
#include "World.h"
#include "SurfaceTable.h"

#ifdef FIX_BUGS
#include "Collision.h"
#endif

extern bool bPlayerSniperBullet;
extern CVector PlayerSniperBulletStart;
extern CVector PlayerSniperBulletEnd;

struct BulletOnAxis
{
	float lowest;
	float highest;
	float min;
	float max;
};

static void
NarrowRange(float &minP, float &maxP, const BulletOnAxis &axis)
{
	if (axis.min < axis.lowest)
		minP = Min(minP, (axis.lowest - axis.min) / (axis.max - axis.min));
	if (axis.max > axis.highest)
		maxP = Max(maxP, (axis.max - axis.highest) / (axis.max - axis.min));
}

bool CBulletInfo::TestForSniperBullet(const SniperBulletArea &area)
{
	if (!bPlayerSniperBullet)
		return false;
#ifdef FIX_BUGS // original code is not going work anyway...
	CColLine line(PlayerSniperBulletStart, PlayerSniperBulletEnd);
	CColBox box;
	box.Set(CVector(area.x1, area.y1, area.z1), CVector(area.x2, area.y2, area.z2), SURFACE_DEFAULT, 0);
	return CCollision::TestLineBox(line, box);
#else
	float minP = 0.0f;
	float maxP = 1.0f;
	float minX = Min(PlayerSniperBulletStart.x, PlayerSniperBulletEnd.x);
	float maxX = Max(PlayerSniperBulletStart.x, PlayerSniperBulletEnd.x);
	if (minX < area.x2 || maxX > area.x1) {
		NarrowRange(minP, maxP, { area.x1, area.x2, minX, maxX });
	}
	else
		return false;
	float minY = Min(PlayerSniperBulletStart.y, PlayerSniperBulletEnd.y);
	float maxY = Max(PlayerSniperBulletStart.y, PlayerSniperBulletEnd.y);
	if (minY < area.y2 || maxY > area.y1) {
		if (minY < area.y1)
			minP = Min(minP, (area.y1 - minY) / (maxY - minY));
		if (maxY > area.y2)
			maxP = Max(maxP, (maxY - area.y2) / (maxY - minY));
	}
#ifdef FIX_BUGS
	else
		return false;
#endif
	float minZ = Min(PlayerSniperBulletStart.z, PlayerSniperBulletEnd.z);
	float maxZ = Max(PlayerSniperBulletStart.z, PlayerSniperBulletEnd.z);
	if (minZ < area.z2 || maxZ > area.z1) {
		if (minZ < area.z1)
			minP = Min(minP, (area.z1 - minZ) / (maxZ - minZ));
		if (maxZ > area.z2)
			maxP = Max(maxP, (maxZ - area.z2) / (maxZ - minZ));
	}
	else
		return false;
	return minP <= maxP;
#endif
}
