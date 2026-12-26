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
TurnCannonToFire(CAutomobile *car, CFire *fire)
{
	float targetAngle = CGeneral::GetATanOfXY(fire->m_vecPos.x-car->GetPosition().x, fire->m_vecPos.y-car->GetPosition().y);
	float fwdAngle = CGeneral::GetATanOfXY(car->GetForward().x, car->GetForward().y);
	float targetCannonAngle = fwdAngle - targetAngle;
	float angleDelta = CTimer::GetTimeStep()*0.01f;
	float cannonDelta = targetCannonAngle - car->m_fCarGunLR;
	while(cannonDelta < PI) cannonDelta += TWOPI;
	while(cannonDelta > PI) cannonDelta -= TWOPI;
	if(Abs(cannonDelta) < angleDelta)
		car->m_fCarGunLR = targetCannonAngle;
	else if(cannonDelta > 0.0f)
		car->m_fCarGunLR += angleDelta;
	else
		car->m_fCarGunLR -= angleDelta;
}

static void
ShootWaterWithPad(CAutomobile *car)
{
#ifdef FIX_BUGS
	if (!CPad::GetPad(0)->GetCarGunFired())
#else
	if (!CPad::GetPad(0)->GetWeapon())
#endif // FIX_BUGS
		return;
#ifdef FREE_CAM
	if (!CCamera::bFreeCam)
#endif 
	{
		car->m_fCarGunLR += CPad::GetPad(0)->GetCarGunLeftRight() * 0.00025f * CTimer::GetTimeStep();
		car->m_fCarGunUD += CPad::GetPad(0)->GetCarGunUpDown() * 0.0001f * CTimer::GetTimeStep();
	}
	car->m_fCarGunUD = Clamp(car->m_fCarGunUD, 0.05f, 0.3f);


	CVector cannonPos(0.0f, 1.5f, 1.9f);
	cannonPos = car->GetMatrix() * cannonPos;
	CVector cannonDir(
		Sin(car->m_fCarGunLR) * Cos(car->m_fCarGunUD),
		Cos(car->m_fCarGunLR) * Cos(car->m_fCarGunUD),
		Sin(car->m_fCarGunUD));
	cannonDir = Multiply3x3(car->GetMatrix(), cannonDir);
	cannonDir.z += (CGeneral::GetRandomNumber()&0xF)/1000.0f;
	CWaterCannons::UpdateOne((uintptr)car, &cannonPos, &cannonDir);
}

static void
ShootWaterAtFire(CAutomobile *car)
{
	CFire *fire = gFireManager.FindFurthestFire_NeverMindFireMen(car->GetPosition(), 10.0f, 35.0f);
	if(fire == nil)
		return;

	// Target cannon onto fire
	TurnCannonToFire(car, fire);

	// Go up and down a bit
	float upDown = Sin((float)(CTimer::GetTimeInMilliseconds() & 0xFFF)/0x1000 * TWOPI);
	car->m_fCarGunUD = 0.2f + 0.2f*upDown;

	// Spray water every once in a while
	if((CTimer::GetTimeInMilliseconds()>>10) & 3){
		CVector cannonPos(0.0f, 0.0f, 2.2f);	// different position than player's firetruck!
		cannonPos = car->GetMatrix() * cannonPos;
		CVector cannonDir(
			Sin(car->m_fCarGunLR) * Cos(car->m_fCarGunUD),
			Cos(car->m_fCarGunLR) * Cos(car->m_fCarGunUD),
			Sin(car->m_fCarGunUD));
		cannonDir = Multiply3x3(car->GetMatrix(), cannonDir);
		cannonDir.z += (CGeneral::GetRandomNumber()&0xF)/1000.0f;
		CWaterCannons::UpdateOne((uintptr)car, &cannonPos, &cannonDir);
	}
}

void
CAutomobile::FireTruckControl(void)
{
	if(this == FindPlayerVehicle()){
		ShootWaterWithPad(this);
	}else if(GetStatus() == STATUS_PHYSICS){
		ShootWaterAtFire(this);
	}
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
#ifdef FREE_CAM
	if(!CCamera::bFreeCam)
#endif
		m_fCarGunLR -= CPad::GetPad(0)->GetCarGunLeftRight() * 0.00015f * CTimer::GetTimeStep();

	if(m_fCarGunLR < 0.0f)
		m_fCarGunLR += TWOPI;
	if(m_fCarGunLR > TWOPI)
		m_fCarGunLR -= TWOPI;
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
		CWorld::ProcessLineOfSight(point1, point2, colpoint, entity, true, true, true, true, true, true, false);
		if(entity)
			point2 = colpoint.point - 0.04f*(colpoint.point - point1);

		CExplosion::AddExplosion(nil, FindPlayerPed(), EXPLOSION_TANK_GRENADE, point2, 0);

		// Add particles on the way to the explosion;
		float shotDist = (point2 - point1).Magnitude();
		int n = shotDist/4.0f;
		RwRGBA black = { 0, 0, 0, 0 };
		for(i = 0; i < n; i++){
			float f = (float)i/n;
			CParticle::AddParticle(PARTICLE_HELI_DUST,
				point1 + f*(point2 - point1),
				CVector(0.0f, 0.0f, 0.0f),
				nil, 0.1f, black);
		}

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
		CVector flashPos = point1;
		CVector nullDir(0.0f, 0.0f, 0.0f);
		int lifeSpan = 250;
		if(m_vecMoveSpeed.Magnitude() > 0.08f){
			lifeSpan = 125;
			flashPos.x += 5.0f*m_vecMoveSpeed.x;
			flashPos.y += 5.0f*m_vecMoveSpeed.y;
		}
		CParticle::AddParticle(PARTICLE_GUNFLASH, flashPos, nullDir, nil, 0.4f, black, 0, 0, 0, lifeSpan);
		flashPos += 0.3f*shotDir;
		CParticle::AddParticle(PARTICLE_GUNFLASH, flashPos, nullDir, nil, 0.2f, black, 0, 0, 0, lifeSpan);
		flashPos += 0.1f*shotDir;
		CParticle::AddParticle(PARTICLE_GUNFLASH, flashPos, nullDir, nil, 0.15f, black, 0, 0, 0, lifeSpan);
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

static void
StopAiming(CPed *driver, AnimationId animId)
{
	CAnimBlendAssociation *anim = RpAnimBlendClumpGetAssociation(driver->GetClump(), animId);
	if(anim)
		anim->blendDelta = -1000.0f;
}

static void
ShootFromWindow(CAutomobile *car, CWeapon *weapon, bool lookingLeft)
{
	if(CPad::GetPad(0)->GetCarGunFired() && CTimer::GetTimeInMilliseconds() > weapon->m_nTimer){
		weapon->FireFromCar(car, lookingLeft);
		weapon->m_nTimer = CTimer::GetTimeInMilliseconds() + 70;
	}
}

static void
HoldGunOut(CAutomobile *car, AnimationId animId)
{
	CAnimBlendAssociation *anim = RpAnimBlendClumpGetAssociation(car->pDriver->GetClump(), animId);
	if(anim == nil || anim->blendDelta < 0.0f)
		CAnimManager::AddAnimation(car->pDriver->GetClump(), ASSOCGRP_STD, animId);
	else
		anim->SetRun();
}

static void
FindSideLookedAtWithPad(bool &lookingLeft, bool &lookingRight)
{
	if(CPad::GetPad(0)->GetLookLeft())
		lookingLeft = true;
	if(CPad::GetPad(0)->GetLookRight())
		lookingRight = true;
}

static void
FindSideCameraLooksAt(bool &lookingLeft, bool &lookingRight)
{
	if(TheCamera.Cams[TheCamera.ActiveCam].LookingLeft)
		lookingLeft = true;
	if(TheCamera.Cams[TheCamera.ActiveCam].LookingRight)
		lookingRight = true;
}

static void
FindSideLookedAt(bool &lookingLeft, bool &lookingRight)
{
	if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN){
		FindSideLookedAtWithPad(lookingLeft, lookingRight);
	}else{
		FindSideCameraLooksAt(lookingLeft, lookingRight);
	}
}

static void
AimOutOfWindow(CAutomobile *car, bool lookingLeft)
{
	if(lookingLeft){
		StopAiming(car->pDriver, ANIM_STD_CAR_DRIVEBY_RIGHT);
		HoldGunOut(car, ANIM_STD_CAR_DRIVEBY_LEFT);
	}else if(car->pDriver->m_pMyVehicle->pPassengers[0] == nil || TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON){
		StopAiming(car->pDriver, ANIM_STD_CAR_DRIVEBY_LEFT);
		HoldGunOut(car, ANIM_STD_CAR_DRIVEBY_RIGHT);
	}
}

static void
MoveDoorsAfterDriveBy(CAutomobile *car, bool lookingLeft, bool lookingRight)
{
	// TODO: what is this?
	if(!lookingLeft && car->m_weaponDoorTimerLeft > 0.0f){
		car->m_weaponDoorTimerLeft = Max(car->m_weaponDoorTimerLeft - CTimer::GetTimeStep()*0.1f, 0.0f);
		car->ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_NUM, car->m_weaponDoorTimerLeft);
	}
	if(!lookingRight && car->m_weaponDoorTimerRight > 0.0f){
		car->m_weaponDoorTimerRight = Max(car->m_weaponDoorTimerRight - CTimer::GetTimeStep()*0.1f, 0.0f);
		car->ProcessOpenDoor(CAR_DOOR_RF, ANIM_STD_NUM, car->m_weaponDoorTimerRight);
	}
}

void
CAutomobile::DoDriveByShootings(void)
{
	CWeapon *weapon = pDriver->GetWeapon();
	if(weapon->m_eWeaponType != WEAPONTYPE_UZI)
		return;

	weapon->Update(pDriver->m_audioEntityId);

	bool lookingLeft = false;
	bool lookingRight = false;
	FindSideLookedAt(lookingLeft, lookingRight);


	if(lookingLeft || lookingRight){
		AimOutOfWindow(this, lookingLeft);


		ShootFromWindow(this, weapon, lookingLeft);
	}else{
		weapon->Reload();
		StopAiming(pDriver, ANIM_STD_CAR_DRIVEBY_LEFT);
		StopAiming(pDriver, ANIM_STD_CAR_DRIVEBY_RIGHT);
	}

	MoveDoorsAfterDriveBy(this, lookingLeft, lookingRight);
}
