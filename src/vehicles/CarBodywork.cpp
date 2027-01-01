#include "common.h"
#include "DMAudio.h"
#include "World.h"
#include "HandlingMgr.h"
#include "Record.h"
#include "Automobile.h"
#include "CarBodywork.h"

static bool
AreDoorsUnlocked(CAutomobile *car)
{
	return car->m_nDoorLock == CARLOCK_NOT_USED || car->m_nDoorLock == CARLOCK_UNLOCKED;
}

void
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
IsDamagedByPlayersCar(CAutomobile *car, float impulse)
{
	return car->m_pDamageEntity && car->m_pDamageEntity == FindPlayerVehicle() && impulse > 10.0f;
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
IsUprightOrMoving(CAutomobile *car)
{
	return car->GetUp().z > 0.0f || car->m_vecMoveSpeed.MagnitudeSqr() > 0.1f;
}

static bool
IsBootExposed(CAutomobile *car)
{
	return car->m_aCarNodes[CAR_BOOT] && car->Damage.GetPanelStatus(VEHBUMPER_REAR) == PANEL_STATUS_MISSING;
}

static bool
IsBonnetExposed(CAutomobile *car)
{
	return car->m_aCarNodes[CAR_BONNET] && car->Damage.GetPanelStatus(VEHBUMPER_FRONT) == PANEL_STATUS_MISSING;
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

void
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
ShowDebrisOfPiece(CAutomobile *car, int32 node, CVector &pos, float impulse)
{
	car->GetComponentWorldPosition(node, pos);
	car->dmgDrawCarCollidingParticles(pos, impulse);
}

static float
GetImpulseMult(CAutomobile *car)
{
	return car->bMoreResistantToDamage ? 0.5f : 4.0f;
}

static void
DamageBonnetUnlessDodo(CAutomobile *car, float impulse, float impulseMult, bool &doubleMoney)
{
	if(car->GetModelIndex() != MI_DODO)
		DamageBonnet(car, impulse, impulseMult, doubleMoney);
}

static void
DamageDoorPiece(CAutomobile *car, uint16 damagedPiece, CVector &pos, float impulse, float impulseMult, bool &doubleMoney)
{
	switch(damagedPiece){
	case CAR_PIECE_DOOR_LF:
		ShowDebrisOfPiece(car, CAR_DOOR_LF, pos, impulse);
		DamageDoor(car, { CAR_DOOR_LF, COMPONENT_DOOR_FRONT_LEFT, DOOR_FRONT_LEFT }, impulse*impulseMult, doubleMoney);
		break;
	case CAR_PIECE_DOOR_RF:
		ShowDebrisOfPiece(car, CAR_DOOR_RF, pos, impulse);
		DamageDoor(car, { CAR_DOOR_RF, COMPONENT_DOOR_FRONT_RIGHT, DOOR_FRONT_RIGHT }, impulse*impulseMult, doubleMoney);
		break;
	case CAR_PIECE_DOOR_LR:
		ShowDebrisOfPiece(car, CAR_DOOR_LR, pos, impulse);
		DamageDoor(car, { CAR_DOOR_LR, COMPONENT_DOOR_REAR_LEFT, DOOR_REAR_LEFT }, impulse*impulseMult, doubleMoney);
		break;
	case CAR_PIECE_DOOR_RR:
		ShowDebrisOfPiece(car, CAR_DOOR_RR, pos, impulse);
		DamageDoor(car, { CAR_DOOR_RR, COMPONENT_DOOR_REAR_RIGHT, DOOR_REAR_RIGHT }, impulse*impulseMult, doubleMoney);
		break;
	}
}

static void
DamageWingPiece(CAutomobile *car, uint16 damagedPiece, CVector &pos, float impulse, float impulseMult, bool &doubleMoney)
{
	switch(damagedPiece){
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
	default:
		DamageDoorPiece(car, damagedPiece, pos, impulse, impulseMult, doubleMoney);
		break;
	}
}

static void
DamageWindscreenOrWheel(CAutomobile *car, uint16 damagedPiece, CVector &pos, float impulse, float impulseMult, bool &doubleMoney)
{
	switch(damagedPiece){
	case CAR_PIECE_WHEEL_LF:
	case CAR_PIECE_WHEEL_LR:
	case CAR_PIECE_WHEEL_RF:
	case CAR_PIECE_WHEEL_RR:
		break;

	case CAR_PIECE_WINDSCREEN:
		DamageWindscreen(car, impulse, impulseMult, doubleMoney);
		break;
	default:
		DamageWingPiece(car, damagedPiece, pos, impulse, impulseMult, doubleMoney);
		break;
	}
}

static void
DamageHitPiece(CAutomobile *car, uint16 damagedPiece, float impulse, bool &doubleMoney)
{
	CVector pos(0.0f, 0.0f, 0.0f);

	float impulseMult = GetImpulseMult(car);

	switch(damagedPiece){
	case CAR_PIECE_BUMP_FRONT:
		ShowDebrisOfPiece(car, CAR_BUMP_FRONT, pos, impulse);
		DamageFrontBumper(car, impulse, impulseMult, doubleMoney);
		if(IsBonnetExposed(car)){
	case CAR_PIECE_BONNET:
			ShowDebrisOfPiece(car, CAR_BONNET, pos, impulse);
			DamageBonnetUnlessDodo(car, impulse, impulseMult, doubleMoney);
		}
		break;

	case CAR_PIECE_BUMP_REAR:
		ShowDebrisOfPiece(car, CAR_BUMP_REAR, pos, impulse);
		DamageRearBumper(car, impulse, impulseMult, doubleMoney);
		if(IsBootExposed(car)){
	case CAR_PIECE_BOOT:
			ShowDebrisOfPiece(car, CAR_BOOT, pos, impulse);
			DamageBoot(car, impulse, impulseMult, doubleMoney);
		}
		break;

	default:
		DamageWindscreenOrWheel(car, damagedPiece, pos, impulse, impulseMult, doubleMoney);
		break;
	}
}

void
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
