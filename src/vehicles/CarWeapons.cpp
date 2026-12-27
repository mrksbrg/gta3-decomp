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
