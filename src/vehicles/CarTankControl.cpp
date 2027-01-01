#include "common.h"
#include "main.h"
#include "General.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Fire.h"
#include "Explosion.h"
#include "Particle.h"
#include "WaterCannon.h"
#include "World.h"
#include "AnimManager.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "PlayerPed.h"
#include "Automobile.h"
#include "HandlingMgr.h"

static void
KeepAngleInFullTurn(float &angle)
{
	if(angle < 0.0f)
		angle += TWOPI;
	if(angle > TWOPI)
		angle -= TWOPI;
}

static void
AddTrailOfTankShot(const CVector &point1, const CVector &point2, int n, const RwRGBA &black)
{
	int i;

	for(i = 0; i < n; i++){
		float f = (float)i/n;
		CParticle::AddParticle(PARTICLE_HELI_DUST,
			point1 + f*(point2 - point1),
			CVector(0.0f, 0.0f, 0.0f),
			nil, 0.1f, black);
	}
}

static void
AddFlashesOfTankShot(CAutomobile *car, const CVector &point1, const CVector &shotDir, const RwRGBA &black)
{
	CVector flashPos = point1;
	CVector nullDir(0.0f, 0.0f, 0.0f);
	int lifeSpan = 250;
	if(car->m_vecMoveSpeed.Magnitude() > 0.08f){
		lifeSpan = 125;
		flashPos.x += 5.0f*car->m_vecMoveSpeed.x;
		flashPos.y += 5.0f*car->m_vecMoveSpeed.y;
	}
	CParticle::AddParticle(PARTICLE_GUNFLASH, flashPos, nullDir, nil, 0.4f, black, 0, 0, 0, lifeSpan);
	flashPos += 0.3f*shotDir;
	CParticle::AddParticle(PARTICLE_GUNFLASH, flashPos, nullDir, nil, 0.2f, black, 0, 0, 0, lifeSpan);
	flashPos += 0.1f*shotDir;
	CParticle::AddParticle(PARTICLE_GUNFLASH, flashPos, nullDir, nil, 0.15f, black, 0, 0, 0, lifeSpan);
}

static void
TurnTurret(float &angle)
{
#ifdef FREE_CAM
	if(!CCamera::bFreeCam)
#endif
		angle -= CPad::GetPad(0)->GetCarGunLeftRight() * 0.00015f * CTimer::GetTimeStep();
}

static void
StopShotAtHit(CEntity *entity, const CColPoint &colpoint, const CVector &point1, CVector &point2)
{
	if(entity)
		point2 = colpoint.point - 0.04f*(colpoint.point - point1);
}

void
CAutomobile::TankControl(void)
{
	int i;

	// These coords are 1 unit higher then they should be relative to model center
	CVector turrentBase(0.0f, -1.394f, 2.296f);
	CVector gunEnd(0.0f, 1.813f, 2.979f);
	CVector baseToEnd = gunEnd - turrentBase;

	if(this != FindPlayerVehicle())
		return;
	if(CWorld::Players[CWorld::PlayerInFocus].m_WBState != WBSTATE_PLAYING)
		return;

	// Rotate turret
	float prevAngle = m_fCarGunLR;
	TurnTurret(m_fCarGunLR);

	KeepAngleInFullTurn(m_fCarGunLR);
	if(m_fCarGunLR != prevAngle)
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_TANK_TURRET_ROTATE, Abs(m_fCarGunLR - prevAngle));

	// Shoot
	if(CPad::GetPad(0)->CarGunJustDown() &&
	   CTimer::GetTimeInMilliseconds() > CWorld::Players[CWorld::PlayerInFocus].m_nTimeTankShotGun + 800){
		CWorld::Players[CWorld::PlayerInFocus].m_nTimeTankShotGun = CTimer::GetTimeInMilliseconds();

		// more like -sin(angle), cos(angle), i.e. rotated (0,1,0)
		CVector turretDir = CVector(Sin(-m_fCarGunLR), Cos(-m_fCarGunLR), 0.0f);
		turretDir = Multiply3x3(GetMatrix(), turretDir);

		float c = Cos(m_fCarGunLR);
		float s = Sin(m_fCarGunLR);
		CVector rotatedEnd(
			c*baseToEnd.x - s*baseToEnd.y,
			s*baseToEnd.x + c*baseToEnd.y,
			baseToEnd.z - 1.0f);	// correct offset here
		rotatedEnd += turrentBase;

		CVector point1 = GetMatrix() * rotatedEnd;
		CVector point2 = point1 + 60.0f*turretDir;
		m_vecMoveSpeed -= 0.06f*turretDir;
		m_vecMoveSpeed.z += 0.05f;

		CWeapon::DoTankDoomAiming(FindPlayerVehicle(), FindPlayerPed(), &point1, &point2);
		CColPoint colpoint;
		CEntity *entity = nil;
		CWorld::ProcessLineOfSight(point1, point2, { &colpoint, &entity, true, true, true, true, true, true }, false);
		StopShotAtHit(entity, colpoint, point1, point2);

		CExplosion::AddExplosion({ nil, FindPlayerPed() }, EXPLOSION_TANK_GRENADE, point2, 0);

		// Add particles on the way to the explosion;
		float shotDist = (point2 - point1).Magnitude();
		int n = shotDist/4.0f;
		RwRGBA black = { 0, 0, 0, 0 };
		AddTrailOfTankShot(point1, point2, n, black);

		// More particles
		CVector shotDir = point2 - point1;
		shotDir.Normalise();
		for(i = 0; i < 15; i++){
			float f = i/15.0f;
			CParticle::AddParticle(PARTICLE_GUNSMOKE2, point1,
				shotDir*CGeneral::GetRandomNumberInRange(0.3f, 1.0f)*f,
				nil, CGeneral::GetRandomNumberInRange(0.5f, 1.5f)*f, black);
		}

		// And some gun flashes near the gun
		AddFlashesOfTankShot(this, point1, shotDir, black);
	}

	// Actually update turret node
	if(m_aCarNodes[CAR_WINDSCREEN]){
		CMatrix mat;
		CVector pos;

		mat.Attach(RwFrameGetMatrix(m_aCarNodes[CAR_WINDSCREEN]));
		pos = mat.GetPosition();
		mat.SetRotateZ(m_fCarGunLR);
		mat.Translate(pos);
		mat.UpdateRW();
	}
}
