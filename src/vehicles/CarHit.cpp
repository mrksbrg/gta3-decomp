#include "common.h"
#include "main.h"
#include "General.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "VisibilityPlugins.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Darkel.h"
#include "Fire.h"
#include "Explosion.h"
#include "Particle.h"
#include "World.h"
#include "HandlingMgr.h"
#include "Record.h"
#include "CarCtrl.h"
#include "Ped.h"
#include "Object.h"
#include "Automobile.h"
#include "PlayerPed.h"
#include "CarBodywork.h"

static bool
IsPoliceCarRammedByPlayer(CAutomobile *car)
{
	return car->bIsLawEnforcer &&
	       FindPlayerVehicle() && FindPlayerVehicle() == car->m_pDamageEntity &&
	       car->GetStatus() != STATUS_ABANDONED &&
	       FindPlayerVehicle()->m_vecMoveSpeed.Magnitude() >= car->m_vecMoveSpeed.Magnitude() &&
	       FindPlayerVehicle()->m_vecMoveSpeed.Magnitude() > 0.1f;
}

static void
UpdateBFInjectionEngineStatus(CAutomobile *car)
{
	if(car->GetModelIndex() == MI_BFINJECT){
		if(car->m_fHealth < 400.0f)
			car->Damage.SetEngineStatus(200);
		else if(car->m_fHealth < 600.0f)
			car->Damage.SetEngineStatus(100);
	}
}

static void
UpdateEngineStatusFromHealth(CAutomobile *car)
{
	if(car->m_fHealth < 250.0f){
		// Car is on fire
		if(car->Damage.GetEngineStatus() < ENGINE_STATUS_ON_FIRE){
			// Set engine on fire and remember who did this
			car->Damage.SetEngineStatus(ENGINE_STATUS_ON_FIRE);
			car->m_fFireBlowUpTimer = 0.0f;
			car->m_pSetOnFireEntity = car->m_pDamageEntity;
			if(car->m_pSetOnFireEntity)
				car->m_pSetOnFireEntity->RegisterReference(&car->m_pSetOnFireEntity);
		}
	}else{
		UpdateBFInjectionEngineStatus(car);
	}
}

static void
ReduceHealthOfOtherCar(CAutomobile *car, float damage)
{
	if(damage > 35.0f && car->pDriver)
		car->pDriver->Say(SOUND_PED_ANNOYED_DRIVER);
	car->m_fHealth -= car->bTakeLessDamage ? damage/12.0f : damage/4.0f;
}

static void
ReduceHealthByCollision(CAutomobile *car, float damage)
{
	if(damage > 0.0f){
		int oldHealth = car->m_fHealth;
		if(car == FindPlayerVehicle()){
			car->m_fHealth -= car->bTakeLessDamage ? damage/6.0f : damage/2.0f;
		}else{
			ReduceHealthOfOtherCar(car, damage);
		}
		if(car->m_fHealth <= 0.0f && oldHealth > 0)
			car->m_fHealth = 1.0f;
	}
}

static bool
IsProtectedFromUpsideDownDamage(CAutomobile *car)
{
	return car->bNotDamagedUpsideDown || car->GetStatus() == STATUS_PLAYER_REMOTE || car->bIsInWater;
}

static bool
IsSecuricarHitByPlayer(CAutomobile *car)
{
	return car->GetModelIndex() == MI_SECURICA && car->m_pDamageEntity && car->m_pDamageEntity->GetStatus() == STATUS_PLAYER;
}

static bool
IsOtherCarUpsideDown(CAutomobile *car)
{
	return car->GetUp().z < 0.0f && car != FindPlayerVehicle();
}

static bool
IsDamagedByImpulse(CAutomobile *car, float impulse)
{
	return impulse > 25.0f && car->GetStatus() != STATUS_WRECKED;
}

static bool
IsPlayerHitHard(CAutomobile *car, float impulse)
{
	return car->GetStatus() == STATUS_PLAYER && impulse > 50.0f;
}

static bool
IsNotHitByPlayer(CAutomobile *car)
{
	return car->m_pDamageEntity != FindPlayerPed() &&
		   car->m_pDamageEntity != FindPlayerVehicle();
}

static bool
IsStandingOnBuilding(CAutomobile *car)
{
	return car->m_pDamageEntity->IsBuilding() &&
		   DotProduct(car->m_vecDamageNormal, car->GetUp()) > 0.6f;
}

static void
ShakePadByImpulse(CAutomobile *car, float impulse)
{
	uint8 freq = Min(0.4f*impulse*2000.0f/car->m_fMass + 100.0f, 250.0f);
	CPad::GetPad(0)->StartShake(40000/freq, freq);
}

static void
ReactToHitByPlayer(CAutomobile *car, float impulse)
{
	if(IsPoliceCarRammedByPlayer(car))
		FindPlayerPed()->SetWantedLevelNoDrop(1);

	if(IsPlayerHitHard(car, impulse)){
		ShakePadByImpulse(car, impulse);
	}
}

static void
LoseHealthInCollision(CAutomobile *car, float impulse, float damageMultiplier)
{
	float damage = (impulse-25.0f)*car->pHandling->fCollisionDamageMultiplier*0.6f*damageMultiplier;

	if(IsSecuricarHitByPlayer(car))
		damage *= 7.0f;

	ReduceHealthByCollision(car, damage);
}

static bool
IsUnharmedByCollision(CAutomobile *car)
{
	if(car->bCollisionProof)
		return true;

	if(car->m_pDamageEntity){
		if(IsStandingOnBuilding(car))
			return true;
	}
	return false;
}

static bool
IsSparedFromCollision(CAutomobile *car)
{
	if(car->bOnlyDamagedByPlayer){
		if(IsNotHitByPlayer(car))
			return true;
	}

	if(IsUnharmedByCollision(car))
		return true;
	return false;
}

static bool
SufferUnderFlippedCar(CAutomobile *car)
{
	if(IsOtherCarUpsideDown(car)){
		if(IsProtectedFromUpsideDownDamage(car))
			return false;
		car->m_fHealth -= 4.0f*CTimer::GetTimeStep();
	}
	return true;
}

void
CAutomobile::VehicleDamage(float impulse, uint16 damagedPiece)
{
	float damageMultiplier = 0.2f;

	if(impulse == 0.0f){
		impulse = m_fDamageImpulse;
		damagedPiece = m_nDamagePieceType;
		damageMultiplier = 1.0f;
	}

	if(!bCanBeDamaged)
		return;

	// damage flipped over car
	if(!SufferUnderFlippedCar(this))
		return;

	if(IsDamagedByImpulse(this, impulse)){
		ReactToHitByPlayer(this, impulse);

		if(IsSparedFromCollision(this))
			return;

		int oldLightStatus[4];
		StoreLightStatus(this, oldLightStatus);

		DamageBodywork(this, damagedPiece, impulse);

		LoseHealthInCollision(this, impulse, damageMultiplier);

		// play sound if a light broke
		PlaySoundIfLightBroke(this, oldLightStatus);
	}

	UpdateEngineStatusFromHealth(this);
}
