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

static bool
IsPoliceCarRammedByPlayer(CAutomobile *car)
{
	return car->bIsLawEnforcer &&
	       FindPlayerVehicle() && FindPlayerVehicle() == car->m_pDamageEntity &&
	       car->GetStatus() != STATUS_ABANDONED &&
	       FindPlayerVehicle()->m_vecMoveSpeed.Magnitude() >= car->m_vecMoveSpeed.Magnitude() &&
	       FindPlayerVehicle()->m_vecMoveSpeed.Magnitude() > 0.1f;
}

static bool
AreDoorsUnlocked(CAutomobile *car)
{
	return car->m_nDoorLock == CARLOCK_NOT_USED || car->m_nDoorLock == CARLOCK_UNLOCKED;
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

static void
PlaySoundIfLightBroke(CAutomobile *car, int *oldLightStatus)
{
	int i;

	for(i = 0; i < 4; i++)
		if(oldLightStatus[i] != 1 && car->Damage.GetLightStatus((eLights)i) == 1){
			DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_LIGHT_BREAK, i);	// BUG? i?
			break;
		}
}

static bool
IsProtectedFromUpsideDownDamage(CAutomobile *car)
{
	return car->bNotDamagedUpsideDown || car->GetStatus() == STATUS_PLAYER_REMOTE || car->bIsInWater;
}

static bool
IsDamagedByPlayersCar(CAutomobile *car, float impulse)
{
	return car->m_pDamageEntity && car->m_pDamageEntity == FindPlayerVehicle() && impulse > 10.0f;
}

static bool
IsSecuricarHitByPlayer(CAutomobile *car)
{
	return car->GetModelIndex() == MI_SECURICA && car->m_pDamageEntity && car->m_pDamageEntity->GetStatus() == STATUS_PLAYER;
}

static void
RewardPlayerForDamage(CAutomobile *car, bool doubleMoney, float impulse)
{
	int money = (doubleMoney ? 2 : 1) * impulse*car->pHandling->nMonetaryValue/1000000.0f;
	money = Min(money, 40);
	if(money > 2){
		sprintf(gString, "$%d", money);
		CWorld::Players[CWorld::PlayerInFocus].m_nMoney += money;
	}
}

static bool
IsOtherCarUpsideDown(CAutomobile *car)
{
	return car->GetUp().z < 0.0f && car != FindPlayerVehicle();
}

static bool
IsUprightOrMoving(CAutomobile *car)
{
	return car->GetUp().z > 0.0f || car->m_vecMoveSpeed.MagnitudeSqr() > 0.1f;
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
IsBootExposed(CAutomobile *car)
{
	return car->m_aCarNodes[CAR_BOOT] && car->Damage.GetPanelStatus(VEHBUMPER_REAR) == PANEL_STATUS_MISSING;
}

static bool
IsNotHitByPlayer(CAutomobile *car)
{
	return car->m_pDamageEntity != FindPlayerPed() &&
		   car->m_pDamageEntity != FindPlayerVehicle();
}

static bool
IsBonnetExposed(CAutomobile *car)
{
	return car->m_aCarNodes[CAR_BONNET] && car->Damage.GetPanelStatus(VEHBUMPER_FRONT) == PANEL_STATUS_MISSING;
}

static bool
IsStandingOnBuilding(CAutomobile *car)
{
	return car->m_pDamageEntity->IsBuilding() &&
		   DotProduct(car->m_vecDamageNormal, car->GetUp()) > 0.6f;
}

struct CDamagedWing
{
	int32 node;
	tComponent component;
	ePanels panel;
};

static bool
DamageWing(CAutomobile *car, const CDamagedWing &piece, float impulse, float impulseMult)
{
	CVector pos(0.0f, 0.0f, 0.0f);

	car->GetComponentWorldPosition(piece.node, pos);
	car->dmgDrawCarCollidingParticles(pos, impulse);
	if(car->Damage.ApplyDamage(piece.component, impulse*impulseMult, car->pHandling->fCollisionDamageMultiplier)){
		car->SetPanelDamage(piece.node, piece.panel);
		return true;
	}
	return false;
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

static void
DamageFrontBumper(CAutomobile *car, float impulse, float impulseMult, bool &doubleMoney)
{
	if(car->Damage.ApplyDamage(COMPONENT_BUMPER_FRONT, impulse*impulseMult, car->pHandling->fCollisionDamageMultiplier)){
		car->SetBumperDamage(CAR_BUMP_FRONT, VEHBUMPER_FRONT);
		doubleMoney = true;
	}
}

static void
DamageBonnet(CAutomobile *car, float impulse, float impulseMult, bool &doubleMoney)
{
	if(car->Damage.ApplyDamage(COMPONENT_DOOR_BONNET, impulse*impulseMult, car->pHandling->fCollisionDamageMultiplier)){
		car->SetDoorDamage(CAR_BONNET, DOOR_BONNET);
		doubleMoney = true;
	}
}

static void
DamageRearBumper(CAutomobile *car, float impulse, float impulseMult, bool &doubleMoney)
{
	if(car->Damage.ApplyDamage(COMPONENT_BUMPER_REAR, impulse*impulseMult, car->pHandling->fCollisionDamageMultiplier)){
		car->SetBumperDamage(CAR_BUMP_REAR, VEHBUMPER_REAR);
		doubleMoney = true;
	}
}

static void
PlayCrackOfWindscreen(CAutomobile *car, uint8 oldStatus, bool &doubleMoney)
{
	if(oldStatus != car->Damage.GetPanelStatus(VEHPANEL_WINDSCREEN)){
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_WINDSHIELD_CRACK, 0.0f);
		doubleMoney = true;
	}
}

static void
StoreLightStatus(CAutomobile *car, int *oldLightStatus)
{
	int i;

	for(i = 0; i < 4; i++)
		oldLightStatus[i] = car->Damage.GetLightStatus((eLights)i);
}

static void
DamageBoot(CAutomobile *car, float impulse, float impulseMult, bool &doubleMoney)
{
	if(car->Damage.ApplyDamage(COMPONENT_DOOR_BOOT, impulse*impulseMult, car->pHandling->fCollisionDamageMultiplier)){
		car->SetDoorDamage(CAR_BOOT, DOOR_BOOT);
		doubleMoney = true;
	}
}

static void
DamageWindscreen(CAutomobile *car, float impulse, float impulseMult, bool &doubleMoney)
{
	if(car->Damage.ApplyDamage(COMPONENT_PANEL_WINDSCREEN, impulse*impulseMult, car->pHandling->fCollisionDamageMultiplier)){
		uint8 oldStatus = car->Damage.GetPanelStatus(VEHPANEL_WINDSCREEN);
		car->SetPanelDamage(CAR_WINDSCREEN, VEHPANEL_WINDSCREEN);
		PlayCrackOfWindscreen(car, oldStatus, doubleMoney);
	}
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

struct CDamagedDoor
{
	int32 node;
	tComponent component;
	eDoors door;
};

static void
DamageDoor(CAutomobile *car, const CDamagedDoor &piece, float impulse, bool &doubleMoney)
{
	if(AreDoorsUnlocked(car) &&
	   car->Damage.ApplyDamage(piece.component, impulse, car->pHandling->fCollisionDamageMultiplier)){
		car->SetDoorDamage(piece.node, piece.door);
		doubleMoney = true;
	}
}

static void
DamageHitPiece(CAutomobile *car, uint16 damagedPiece, float impulse, bool &doubleMoney)
{
	CVector pos(0.0f, 0.0f, 0.0f);

	float impulseMult = car->bMoreResistantToDamage ? 0.5f : 4.0f;

	switch(damagedPiece){
	case CAR_PIECE_BUMP_FRONT:
		car->GetComponentWorldPosition(CAR_BUMP_FRONT, pos);
		car->dmgDrawCarCollidingParticles(pos, impulse);
		DamageFrontBumper(car, impulse, impulseMult, doubleMoney);
		if(IsBonnetExposed(car)){
	case CAR_PIECE_BONNET:
			car->GetComponentWorldPosition(CAR_BONNET, pos);
			car->dmgDrawCarCollidingParticles(pos, impulse);
			if(car->GetModelIndex() != MI_DODO)
			DamageBonnet(car, impulse, impulseMult, doubleMoney);
		}
		break;

	case CAR_PIECE_BUMP_REAR:
		car->GetComponentWorldPosition(CAR_BUMP_REAR, pos);
		car->dmgDrawCarCollidingParticles(pos, impulse);
		DamageRearBumper(car, impulse, impulseMult, doubleMoney);
		if(IsBootExposed(car)){
	case CAR_PIECE_BOOT:
			car->GetComponentWorldPosition(CAR_BOOT, pos);
			car->dmgDrawCarCollidingParticles(pos, impulse);
			DamageBoot(car, impulse, impulseMult, doubleMoney);
		}
		break;

	case CAR_PIECE_DOOR_LF:
		car->GetComponentWorldPosition(CAR_DOOR_LF, pos);
		car->dmgDrawCarCollidingParticles(pos, impulse);
		DamageDoor(car, { CAR_DOOR_LF, COMPONENT_DOOR_FRONT_LEFT, DOOR_FRONT_LEFT }, impulse*impulseMult, doubleMoney);
		break;
	case CAR_PIECE_DOOR_RF:
		car->GetComponentWorldPosition(CAR_DOOR_RF, pos);
		car->dmgDrawCarCollidingParticles(pos, impulse);
		DamageDoor(car, { CAR_DOOR_RF, COMPONENT_DOOR_FRONT_RIGHT, DOOR_FRONT_RIGHT }, impulse*impulseMult, doubleMoney);
		break;
	case CAR_PIECE_DOOR_LR:
		car->GetComponentWorldPosition(CAR_DOOR_LR, pos);
		car->dmgDrawCarCollidingParticles(pos, impulse);
		DamageDoor(car, { CAR_DOOR_LR, COMPONENT_DOOR_REAR_LEFT, DOOR_REAR_LEFT }, impulse*impulseMult, doubleMoney);
		break;
	case CAR_PIECE_DOOR_RR:
		car->GetComponentWorldPosition(CAR_DOOR_RR, pos);
		car->dmgDrawCarCollidingParticles(pos, impulse);
		DamageDoor(car, { CAR_DOOR_RR, COMPONENT_DOOR_REAR_RIGHT, DOOR_REAR_RIGHT }, impulse*impulseMult, doubleMoney);
		break;

	case CAR_PIECE_WING_LF:
		doubleMoney = DamageWing(car, { CAR_WING_LF, COMPONENT_PANEL_FRONT_LEFT, VEHPANEL_FRONT_LEFT }, impulse, impulseMult);
		break;
	case CAR_PIECE_WING_RF:
		doubleMoney = DamageWing(car, { CAR_WING_RF, COMPONENT_PANEL_FRONT_RIGHT, VEHPANEL_FRONT_RIGHT }, impulse, impulseMult);
		break;
	case CAR_PIECE_WING_LR:
		doubleMoney = DamageWing(car, { CAR_WING_LR, COMPONENT_PANEL_REAR_LEFT, VEHPANEL_REAR_LEFT }, impulse, impulseMult);
		break;
	case CAR_PIECE_WING_RR:
		doubleMoney = DamageWing(car, { CAR_WING_RR, COMPONENT_PANEL_REAR_RIGHT, VEHPANEL_REAR_RIGHT }, impulse, impulseMult);
		break;

	case CAR_PIECE_WHEEL_LF:
	case CAR_PIECE_WHEEL_LR:
	case CAR_PIECE_WHEEL_RF:
	case CAR_PIECE_WHEEL_RR:
		break;

	case CAR_PIECE_WINDSCREEN:
		DamageWindscreen(car, impulse, impulseMult, doubleMoney);
		break;
	}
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

static void
DamageBodywork(CAutomobile *car, uint16 damagedPiece, float impulse)
{
	bool doubleMoney = false;

	if(IsUprightOrMoving(car)){
		DamageHitPiece(car, damagedPiece, impulse, doubleMoney);

		if(IsDamagedByPlayersCar(car, impulse)){
			RewardPlayerForDamage(car, doubleMoney, impulse);
		}
	}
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
	if(IsOtherCarUpsideDown(this)){
		if(IsProtectedFromUpsideDownDamage(this))
			return;
		m_fHealth -= 4.0f*CTimer::GetTimeStep();
	}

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
