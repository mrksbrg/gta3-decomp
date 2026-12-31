#include "common.h"
#include "Camera.h"
#include "General.h"
#include "Heli.h"
#include "ModelIndices.h"
#include "Particle.h"
#include "Ped.h"
#include "Plane.h"
#include "ProjectileInfo.h"
#include "Projectile.h"
#include "Explosion.h"
#include "Weapon.h"
#include "World.h"

#ifdef SQUEEZE_PERFORMANCE
extern uint32 projectileInUse;
#endif

static void
PlaceThrownProjectile(CMatrix &matrix, float angle, const CVector &pos)
{
	matrix.SetTranslate(0.0f, 0.0f, 0.0f);
	matrix.RotateZ(angle);
	matrix.GetPosition() += pos;
}

static void
CreateProjectile(eWeaponType weapon, int i)
{
	switch (weapon)
	{
	case WEAPONTYPE_ROCKETLAUNCHER:
		CProjectileInfo::ms_apProjectile[i] = new CProjectile(MI_MISSILE);
		break;
	case WEAPONTYPE_FLAMETHROWER:
		break;
	case WEAPONTYPE_MOLOTOV:
		CProjectileInfo::ms_apProjectile[i] = new CProjectile(MI_MOLOTOV);
		break;
	case WEAPONTYPE_GRENADE:
		CProjectileInfo::ms_apProjectile[i] = new CProjectile(MI_GRENADE);
		break;
	default: break;
	}
}

static void
AimAlongCamera(CMatrix &matrix, const CVector &pos)
{
	matrix.GetForward() = TheCamera.Cams[TheCamera.ActiveCam].Front;
	matrix.GetUp() = TheCamera.Cams[TheCamera.ActiveCam].Up;
	matrix.GetRight() = CrossProduct(TheCamera.Cams[TheCamera.ActiveCam].Up, TheCamera.Cams[TheCamera.ActiveCam].Front);
	matrix.GetPosition() = pos;
}

static float
PlaceInFrontOfThrower(CMatrix &matrix, CPed *ped, const CVector &pos)
{
	float angle = Atan2(-ped->GetForward().x, ped->GetForward().y);
	PlaceThrownProjectile(matrix, angle, pos);
	return angle;
}

static float
GetMolotovScale(float speed)
{
	float scale = 0.22f * speed + 0.15f;
	if (scale < 0.2f)
		scale = 0.2f;
	return scale;
}

static float
GetGrenadeScale(float speed)
{
	float scale = 0.0f;
	if (speed != 0.0f)
		scale = 0.22f * speed + 0.15f;
	return scale;
}

static void
SetThrowVelocity(CVector &velocity, float scale, float angle, float lift)
{
	velocity.x = -1.0f * scale * Sin(angle);
	velocity.y = scale * Cos(angle);
	velocity.z = lift * scale;
}

static int
FindFreeProjectile()
{
	int i = 0;
#ifdef FIX_BUGS
	while (i < ARRAY_SIZE(gaProjectileInfo) && gaProjectileInfo[i].m_bInUse) i++;
#else
	// array overrun is UB
	while (gaProjectileInfo[i].m_bInUse && i < ARRAY_SIZE(gaProjectileInfo)) i++;
#endif
	return i;
}

static CVector
AimRocket(CMatrix &matrix, CPed *ped, const CVector &pos, float speed)
{
	CVector velocity;
	float vy = 1.25f;
	if (ped->IsPlayer()) {
		AimAlongCamera(matrix, pos);
	} else if (ped->m_pSeekTarget != nil) {
			float ry = CGeneral::GetRadianAngleBetweenPoints(1.0f, ped->m_pSeekTarget->GetPosition().z, 1.0f, pos.z);
			float rz = Atan2(-ped->GetForward().x, ped->GetForward().y);
			vy = 0.35f * speed + 0.15f;
			matrix.SetTranslate(0.0f, 1.0f, 1.0f);
			matrix.Rotate(0.0f, ry, rz);
			matrix.GetPosition() += pos;
	} else {
		matrix = ped->GetMatrix();
	}
	velocity = Multiply3x3(matrix, CVector(0.0f, vy, 0.0f));
	return velocity;
}

bool
CProjectileInfo::AddProjectile(CEntity *entity, eWeaponType weapon, CVector pos, float speed)
{
	int8 SpecialCollisionResponseCase = COLLRESPONSE_NONE;
	bool gravity = true;
	CMatrix matrix;
	float elasticity = 0.75f;
	CPed* ped = (CPed*)entity;
	int time;
	CVector velocity;

	switch (weapon)
	{
	case WEAPONTYPE_ROCKETLAUNCHER:
	{
		time = CTimer::GetTimeInMilliseconds() + 1400;
		velocity = AimRocket(matrix, ped, pos, speed);
		gravity = false;
		break;
	}
	case WEAPONTYPE_FLAMETHROWER:
		Error("Undefined projectile type, AddProjectile, ProjectileInfo.cpp");
		break;
	case WEAPONTYPE_MOLOTOV:
	{
		time = CTimer::GetTimeInMilliseconds() + 2000;
		float scale = GetMolotovScale(speed);
		float angle = PlaceInFrontOfThrower(matrix, ped, pos);
		SetThrowVelocity(velocity, scale, angle, 0.2f * speed + 0.4f);
		break;
	}
	case WEAPONTYPE_GRENADE:
	{
		time = CTimer::GetTimeInMilliseconds() + 2000;
		float scale = GetGrenadeScale(speed);
		float angle = PlaceInFrontOfThrower(matrix, ped, pos);
		SpecialCollisionResponseCase = COLLRESPONSE_UNKNOWN5;
		SetThrowVelocity(velocity, scale, angle, 0.4f * speed + 0.4f);
		elasticity = 0.5f;
		break;
	}
	default: break;
	}

	int i = FindFreeProjectile();
	if (i == ARRAY_SIZE(gaProjectileInfo))
		return false;

	CreateProjectile(weapon, i);

	if (ms_apProjectile[i] == nil)
		return false;

	gaProjectileInfo[i].m_eWeaponType = weapon;
	gaProjectileInfo[i].m_pSource = ped;
	ms_apProjectile[i]->GetMatrix() = matrix;
	ms_apProjectile[i]->SetMoveSpeed(velocity);
	ms_apProjectile[i]->bAffectedByGravity = gravity;

	gaProjectileInfo[i].m_nExplosionTime = time;
	ms_apProjectile[i]->m_fElasticity = elasticity;
	ms_apProjectile[i]->m_nSpecialCollisionResponseCases = SpecialCollisionResponseCase;

#ifdef SQUEEZE_PERFORMANCE
	projectileInUse++;
#endif

	gaProjectileInfo[i].m_bInUse = true;
	CWorld::Add(ms_apProjectile[i]);

	gaProjectileInfo[i].m_vecPos = ms_apProjectile[i]->GetPosition();
	return true;
}
