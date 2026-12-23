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

// defined in CarUpdate.cpp
extern CVector vecDAMAGE_ENGINE_POS_SMALL;
extern CVector vecDAMAGE_ENGINE_POS_BIG;

RwObject *GetCurrentAtomicObjectCB(RwObject *object, void *data);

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
ReactToHitByPlayer(CAutomobile *car, float impulse)
{
	if(IsPoliceCarRammedByPlayer(car))
		FindPlayerPed()->SetWantedLevelNoDrop(1);

	if(IsPlayerHitHard(car, impulse)){
		uint8 freq = Min(0.4f*impulse*2000.0f/car->m_fMass + 100.0f, 250.0f);
		CPad::GetPad(0)->StartShake(40000/freq, freq);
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

void
CAutomobile::VehicleDamage(float impulse, uint16 damagedPiece)
{
	float damageMultiplier = 0.2f;
	bool doubleMoney = false;

	if(impulse == 0.0f){
		impulse = m_fDamageImpulse;
		damagedPiece = m_nDamagePieceType;
		damageMultiplier = 1.0f;
	}

	CVector pos(0.0f, 0.0f, 0.0f);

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

		if(bOnlyDamagedByPlayer){
			if(IsNotHitByPlayer(this))
				return;
		}

		if(bCollisionProof)
			return;

		if(m_pDamageEntity){
			if(IsStandingOnBuilding(this))
				return;
		}

		int oldLightStatus[4];
		StoreLightStatus(this, oldLightStatus);

		if(IsUprightOrMoving(this)){
			float impulseMult = bMoreResistantToDamage ? 0.5f : 4.0f;

			switch(damagedPiece){
			case CAR_PIECE_BUMP_FRONT:
				GetComponentWorldPosition(CAR_BUMP_FRONT, pos);
				dmgDrawCarCollidingParticles(pos, impulse);
				DamageFrontBumper(this, impulse, impulseMult, doubleMoney);
				if(IsBonnetExposed(this)){
			case CAR_PIECE_BONNET:
					GetComponentWorldPosition(CAR_BONNET, pos);
					dmgDrawCarCollidingParticles(pos, impulse);
					if(GetModelIndex() != MI_DODO)
					DamageBonnet(this, impulse, impulseMult, doubleMoney);
				}
				break;

			case CAR_PIECE_BUMP_REAR:
				GetComponentWorldPosition(CAR_BUMP_REAR, pos);
				dmgDrawCarCollidingParticles(pos, impulse);
				DamageRearBumper(this, impulse, impulseMult, doubleMoney);
				if(IsBootExposed(this)){
			case CAR_PIECE_BOOT:
					GetComponentWorldPosition(CAR_BOOT, pos);
					dmgDrawCarCollidingParticles(pos, impulse);
					if(Damage.ApplyDamage(COMPONENT_DOOR_BOOT, impulse*impulseMult, pHandling->fCollisionDamageMultiplier)){
						SetDoorDamage(CAR_BOOT, DOOR_BOOT);
						doubleMoney = true;
					}
				}
				break;

			case CAR_PIECE_DOOR_LF:
				GetComponentWorldPosition(CAR_DOOR_LF, pos);
				dmgDrawCarCollidingParticles(pos, impulse);
				if(AreDoorsUnlocked(this) &&
				   Damage.ApplyDamage(COMPONENT_DOOR_FRONT_LEFT, impulse*impulseMult, pHandling->fCollisionDamageMultiplier)){
					SetDoorDamage(CAR_DOOR_LF, DOOR_FRONT_LEFT);
					doubleMoney = true;
				}
				break;
			case CAR_PIECE_DOOR_RF:
				GetComponentWorldPosition(CAR_DOOR_RF, pos);
				dmgDrawCarCollidingParticles(pos, impulse);
				if(AreDoorsUnlocked(this) &&
				   Damage.ApplyDamage(COMPONENT_DOOR_FRONT_RIGHT, impulse*impulseMult, pHandling->fCollisionDamageMultiplier)){
					SetDoorDamage(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
					doubleMoney = true;
				}
				break;
			case CAR_PIECE_DOOR_LR:
				GetComponentWorldPosition(CAR_DOOR_LR, pos);
				dmgDrawCarCollidingParticles(pos, impulse);
				if(AreDoorsUnlocked(this) &&
				   Damage.ApplyDamage(COMPONENT_DOOR_REAR_LEFT, impulse*impulseMult, pHandling->fCollisionDamageMultiplier)){
					SetDoorDamage(CAR_DOOR_LR, DOOR_REAR_LEFT);
					doubleMoney = true;
				}
				break;
			case CAR_PIECE_DOOR_RR:
				GetComponentWorldPosition(CAR_DOOR_RR, pos);
				dmgDrawCarCollidingParticles(pos, impulse);
				if(AreDoorsUnlocked(this) &&
				   Damage.ApplyDamage(COMPONENT_DOOR_REAR_RIGHT, impulse*impulseMult, pHandling->fCollisionDamageMultiplier)){
					SetDoorDamage(CAR_DOOR_RR, DOOR_REAR_RIGHT);
					doubleMoney = true;
				}
				break;

			case CAR_PIECE_WING_LF:
				doubleMoney = DamageWing(this, { CAR_WING_LF, COMPONENT_PANEL_FRONT_LEFT, VEHPANEL_FRONT_LEFT }, impulse, impulseMult);
				break;
			case CAR_PIECE_WING_RF:
				doubleMoney = DamageWing(this, { CAR_WING_RF, COMPONENT_PANEL_FRONT_RIGHT, VEHPANEL_FRONT_RIGHT }, impulse, impulseMult);
				break;
			case CAR_PIECE_WING_LR:
				GetComponentWorldPosition(CAR_WING_LR, pos);
				dmgDrawCarCollidingParticles(pos, impulse);
				if(Damage.ApplyDamage(COMPONENT_PANEL_REAR_LEFT, impulse*impulseMult, pHandling->fCollisionDamageMultiplier)){
					SetPanelDamage(CAR_WING_LR, VEHPANEL_REAR_LEFT);
					doubleMoney = true;
				}
				break;
			case CAR_PIECE_WING_RR:
				GetComponentWorldPosition(CAR_WING_RR, pos);
				dmgDrawCarCollidingParticles(pos, impulse);
				if(Damage.ApplyDamage(COMPONENT_PANEL_REAR_RIGHT, impulse*impulseMult, pHandling->fCollisionDamageMultiplier)){
					SetPanelDamage(CAR_WING_RR, VEHPANEL_REAR_RIGHT);
					doubleMoney = true;
				}
				break;

			case CAR_PIECE_WHEEL_LF:
			case CAR_PIECE_WHEEL_LR:
			case CAR_PIECE_WHEEL_RF:
			case CAR_PIECE_WHEEL_RR:
				break;

			case CAR_PIECE_WINDSCREEN:
				if(Damage.ApplyDamage(COMPONENT_PANEL_WINDSCREEN, impulse*impulseMult, pHandling->fCollisionDamageMultiplier)){
					uint8 oldStatus = Damage.GetPanelStatus(VEHPANEL_WINDSCREEN);
					SetPanelDamage(CAR_WINDSCREEN, VEHPANEL_WINDSCREEN);
					PlayCrackOfWindscreen(this, oldStatus, doubleMoney);
				}
				break;
			}

			if(IsDamagedByPlayersCar(this, impulse)){
				RewardPlayerForDamage(this, doubleMoney, impulse);
			}
		}

		LoseHealthInCollision(this, impulse, damageMultiplier);

		// play sound if a light broke
		PlaySoundIfLightBroke(this, oldLightStatus);
	}

	UpdateEngineStatusFromHealth(this);
}

void
CAutomobile::dmgDrawCarCollidingParticles(const CVector &pos, float amount)
{
	int i, n;

	if(!GetIsOnScreen())
		return;

	// FindPlayerSpeed() unused

	n = (int)amount/20;

	for(i = 0; i < ((n+4)&0x1F); i++)
		CParticle::AddParticle(PARTICLE_SPARK_SMALL, pos,
			CVector(CGeneral::GetRandomNumberInRange(-0.1f, 0.1f),
			        CGeneral::GetRandomNumberInRange(-0.1f, 0.1f),
			        0.006f));

	for(i = 0; i < n+2; i++)
		CParticle::AddParticle(PARTICLE_CARCOLLISION_DUST,
			CVector(CGeneral::GetRandomNumberInRange(-1.2f, 1.2f) + pos.x,
			        CGeneral::GetRandomNumberInRange(-1.2f, 1.2f) + pos.y,
			        pos.z),
			CVector(0.0f, 0.0f, 0.0f), nil, 0.5f);

	n = (int)amount/50 + 1;
	for(i = 0; i < n; i++)
		CParticle::AddParticle(PARTICLE_CAR_DEBRIS, pos,
			CVector(CGeneral::GetRandomNumberInRange(-0.25f, 0.25f),
			        CGeneral::GetRandomNumberInRange(-0.25f, 0.25f),
			        CGeneral::GetRandomNumberInRange(0.1f, 0.25f)),
			nil,
			CGeneral::GetRandomNumberInRange(0.02f, 0.08f),
			CVehicleModelInfo::ms_vehicleColourTable[m_currentColour1],
			CGeneral::GetRandomNumberInRange(-40, 40),
			0,
			CGeneral::GetRandomNumberInRange(0, 4));
}

static void
MoveDamagePosToBonnet(CAutomobile *car, CVector &damagePos)
{
	switch(car->Damage.GetDoorStatus(DOOR_BONNET)){
	case DOOR_STATUS_OK:
	case DOOR_STATUS_SMASHED:
		// Bonnet is still there, smoke comes out at the edge
		damagePos += vecDAMAGE_ENGINE_POS_SMALL;
		break;
	case DOOR_STATUS_SWINGING:
	case DOOR_STATUS_MISSING:
		// Bonnet is gone, smoke comes out at the engine
		damagePos += vecDAMAGE_ENGINE_POS_BIG;
		break;
	}
}

static bool
IsSeenFromInside(CAutomobile *car)
{
	return car == FindPlayerVehicle() && TheCamera.GetLookingForwardFirstPerson();
}

static void
AddLightSteam(float fwdSpeed, CVector &direction, const CVector &damagePos)
{
	if(fwdSpeed < 90.0f){
		direction.z += 0.05f;
		CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, direction, nil, 0.1f);
	}
}

static void
AddSteamAndSmoke(float fwdSpeed, const CVector &direction, const CVector &damagePos)
{
	if(fwdSpeed < 90.0f){
		CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, direction, nil, 0.0f);
		CParticle::AddParticle(PARTICLE_ENGINE_SMOKE, damagePos, 0.3f*direction, nil, 0.0f);
	}
}

static void
AddEngineSteam(float fwdSpeed, const CVector &direction, const CVector &damagePos)
{
	if(fwdSpeed < 90.0f)
		CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, direction, nil, 0.0f);
}

static void
MoveDamagePosToEngine(CAutomobile *car, CVector &damagePos)
{
	MoveDamagePosToBonnet(car, damagePos);

	if(car->GetModelIndex() == MI_BFINJECT)
		damagePos = CVector(0.3f, -1.5f, -0.1f);
}

void
CAutomobile::AddDamagedVehicleParticles(void)
{
	if(IsSeenFromInside(this))
		return;

	uint8 engineStatus = Damage.GetEngineStatus();
	if(engineStatus < ENGINE_STATUS_STEAM1)
		return;

	float fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward()) * 180.0f;
	CVector direction = 0.5f*m_vecMoveSpeed;
	CVector damagePos = ((CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex()))->m_positions[CAR_POS_HEADLIGHTS];

	MoveDamagePosToEngine(this, damagePos);

	damagePos = GetMatrix()*damagePos;
	damagePos.z += 0.15f;

	if(engineStatus < ENGINE_STATUS_STEAM2){
		AddLightSteam(fwdSpeed, direction, damagePos);
	}else if(engineStatus < ENGINE_STATUS_SMOKE){
		AddEngineSteam(fwdSpeed, direction, damagePos);
	}else if(engineStatus < ENGINE_STATUS_ON_FIRE){
		AddSteamAndSmoke(fwdSpeed, direction, damagePos);
	}else if(m_fHealth > 250.0f){
		if(fwdSpeed < 90.0f)
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, damagePos, 0.2f*direction, nil, 0.0f);
	}
}

static void
KillOccupantInExplosion(CPed *occupant)
{
	if(occupant){
		CDarkel::RegisterKillByPlayer(occupant, WEAPONTYPE_EXPLOSION);
		if(occupant->GetPedState() == PED_DRIVING){
			occupant->SetDead();
			if(!occupant->IsPlayer())
				occupant->FlagToDestroyWhenNextProcessed();
		}else
			occupant->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
	}
}

static void
EndDuty(CAutomobile *car)
{
	if(car->bIsAmbulanceOnDuty){
		car->bIsAmbulanceOnDuty = false;
		CCarCtrl::NumAmbulancesOnDuty--;
	}
	if(car->bIsFireTruckOnDuty){
		car->bIsFireTruckOnDuty = false;
		CCarCtrl::NumFiretrucksOnDuty--;
	}
}

static void
AddExplosionOfCar(CAutomobile *car, CEntity *culprit)
{
	if(car->GetModelIndex() == MI_RCBANDIT)
		CExplosion::AddExplosion(car, culprit, EXPLOSION_CAR_QUICK, car->GetPosition(), 0);
	else
		CExplosion::AddExplosion(car, culprit, EXPLOSION_CAR, car->GetPosition(), 0);
}

void
CAutomobile::BlowUpCar(CEntity *culprit)
{
	int i;
	RpAtomic *atomic;

	if(!bCanBeDamaged)
		return;

	// explosion pushes vehicle up
	m_vecMoveSpeed.z += 0.13f;
	SetStatus(STATUS_WRECKED);
	bRenderScorched = true;
	m_nTimeOfDeath = CTimer::GetTimeInMilliseconds();
	Damage.FuckCarCompletely();

	if(GetModelIndex() != MI_RCBANDIT){
		SetBumperDamage(CAR_BUMP_FRONT, VEHBUMPER_FRONT);
		SetBumperDamage(CAR_BUMP_REAR, VEHBUMPER_REAR);
		SetDoorDamage(CAR_BONNET, DOOR_BONNET);
		SetDoorDamage(CAR_BOOT, DOOR_BOOT);
		SetDoorDamage(CAR_DOOR_LF, DOOR_FRONT_LEFT);
		SetDoorDamage(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
		SetDoorDamage(CAR_DOOR_LR, DOOR_REAR_LEFT);
		SetDoorDamage(CAR_DOOR_RR, DOOR_REAR_RIGHT);
		SpawnFlyingComponent(CAR_WHEEL_LF, COMPGROUP_WHEEL);
		atomic = nil;
		RwFrameForAllObjects(m_aCarNodes[CAR_WHEEL_LF], GetCurrentAtomicObjectCB, &atomic);
		if(atomic)
			RpAtomicSetFlags(atomic, 0);
	}

	m_fHealth = 0.0f;
	m_nBombTimer = 0;
	m_bombType = CARBOMB_NONE;

	TheCamera.CamShake(0.7f, GetPosition().x, GetPosition().y, GetPosition().z);

	// kill driver and passengers
	KillOccupantInExplosion(pDriver);
	for(i = 0; i < m_nNumMaxPassengers; i++)
		KillOccupantInExplosion(pPassengers[i]);

	bEngineOn = false;
	bLightsOn = false;
	m_bSirenOrAlarm = false;
	bTaxiLight = false;
	EndDuty(this);
	ChangeLawEnforcerState(false);

	gFireManager.StartFire(this, culprit, 0.8f, true);
	CDarkel::RegisterCarBlownUpByPlayer(this);
	AddExplosionOfCar(this, culprit);
}

float fBurstForceMult = 0.03f;

// this isn't used in III yet
static void
SwitchToRealPhysics(CAutomobile *car)
{
	if(car->GetStatus() == STATUS_SIMPLE){
		car->SetStatus(STATUS_PHYSICS);
		CCarCtrl::SwitchVehicleToRealPhysics(car);
	}
}

void
CAutomobile::BurstTyre(uint8 wheel)
{
	switch(wheel){
	case CAR_PIECE_WHEEL_LF: wheel = CARWHEEL_FRONT_LEFT; break;
	case CAR_PIECE_WHEEL_RF: wheel = CARWHEEL_FRONT_RIGHT; break;
	case CAR_PIECE_WHEEL_LR: wheel = CARWHEEL_REAR_LEFT; break;
	case CAR_PIECE_WHEEL_RR: wheel = CARWHEEL_REAR_RIGHT; break;
	}

	int status = Damage.GetWheelStatus(wheel);
	if(status == WHEEL_STATUS_OK){
		Damage.SetWheelStatus(wheel, WHEEL_STATUS_BURST);

		SwitchToRealPhysics(this);

		ApplyMoveForce(GetRight() * m_fMass * CGeneral::GetRandomNumberInRange(-fBurstForceMult, fBurstForceMult));
		ApplyTurnForce(GetRight() * m_fTurnMass * CGeneral::GetRandomNumberInRange(-fBurstForceMult, fBurstForceMult), GetForward());
	}
}

static bool
IsCarCrushableByTank(CEntity *ent)
{
	return ent &&
	       ent->IsVehicle() &&
	       ent->GetModelIndex() != MI_RHINO &&
	       !ent->bRenderScorched;
}

void
CAutomobile::BlowUpCarsInPath(void)
{
	int i;

	if(m_vecMoveSpeed.Magnitude() > 0.1f)
		for(i = 0; i < m_nCollisionRecords; i++)
			if(IsCarCrushableByTank(m_aCollisionRecords[i]))
				((CVehicle*)m_aCollisionRecords[i])->BlowUpCar(this);
}

static void
RemoveDoorsOfDoorlessCar(CAutomobile *car)
{
	if(car->pHandling->Flags & HANDLING_NO_DOORS){
		car->Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_MISSING);
		car->Damage.SetDoorStatus(DOOR_FRONT_RIGHT, DOOR_STATUS_MISSING);
		car->Damage.SetDoorStatus(DOOR_REAR_LEFT, DOOR_STATUS_MISSING);
		car->Damage.SetDoorStatus(DOOR_REAR_RIGHT, DOOR_STATUS_MISSING);
	}
}

static void
StraightenComponents(CAutomobile *car)
{
	int component;

	for(component = CAR_BUMP_FRONT; component < NUM_CAR_NODES; component++){
		if(car->m_aCarNodes[component]){
			CMatrix mat(RwFrameGetMatrix(car->m_aCarNodes[component]));
			mat.SetTranslate(mat.GetPosition());
			mat.UpdateRW();
		}
	}
}

void
CAutomobile::Fix(void)
{
	Damage.ResetDamageStatus();

	RemoveDoorsOfDoorlessCar(this);

	bIsDamaged = false;
	RpClumpForAllAtomics((RpClump*)m_rwObject, CVehicleModelInfo::HideAllComponentsAtomicCB, (void*)ATOMIC_FLAG_DAM);

	StraightenComponents(this);
}

static void
SetupFrontWingDamage(CAutomobile *car)
{
	if(car->m_aCarNodes[CAR_WING_LF])
		car->SetPanelDamage(CAR_WING_LF, VEHPANEL_FRONT_LEFT);
	if(car->m_aCarNodes[CAR_WING_RF])
		car->SetPanelDamage(CAR_WING_RF, VEHPANEL_FRONT_RIGHT);
}

static void
SetupRearWingDamage(CAutomobile *car)
{
	if(car->m_aCarNodes[CAR_WING_LR])
		car->SetPanelDamage(CAR_WING_LR, VEHPANEL_REAR_LEFT);
	if(car->m_aCarNodes[CAR_WING_RR])
		car->SetPanelDamage(CAR_WING_RR, VEHPANEL_REAR_RIGHT);
}

static void
SetupFrontDoorDamage(CAutomobile *car)
{
	if(car->m_aCarNodes[CAR_DOOR_LF])
		car->SetDoorDamage(CAR_DOOR_LF, DOOR_FRONT_LEFT);
	if(car->m_aCarNodes[CAR_DOOR_RF])
		car->SetDoorDamage(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
}

void
CAutomobile::SetupDamageAfterLoad(void)
{
	if(m_aCarNodes[CAR_BUMP_FRONT])
		SetBumperDamage(CAR_BUMP_FRONT, VEHBUMPER_FRONT);
	if(m_aCarNodes[CAR_BONNET])
		SetDoorDamage(CAR_BONNET, DOOR_BONNET);
	if(m_aCarNodes[CAR_BUMP_REAR])
		SetBumperDamage(CAR_BUMP_REAR, VEHBUMPER_REAR);
	if(m_aCarNodes[CAR_BOOT])
		SetDoorDamage(CAR_BOOT, DOOR_BOOT);
	SetupFrontDoorDamage(this);
	if(m_aCarNodes[CAR_DOOR_LR])
		SetDoorDamage(CAR_DOOR_LR, DOOR_REAR_LEFT);
	if(m_aCarNodes[CAR_DOOR_RR])
		SetDoorDamage(CAR_DOOR_RR, DOOR_REAR_RIGHT);
	SetupFrontWingDamage(this);
	SetupRearWingDamage(this);
}

RwObject*
GetCurrentAtomicObjectCB(RwObject *object, void *data)
{
	RpAtomic *atomic = (RpAtomic*)object;
	assert(RwObjectGetType(object) == rpATOMIC);
	if(RpAtomicGetFlags(atomic) & rpATOMICRENDER)
		*(RpAtomic**)data = atomic;
	return object;
}

static bool
IsUpwardFlyingComponent(int32 component)
{
	return component == COMPGROUP_BONNET || component == COMPGROUP_BOOT || component == CAR_WINDSCREEN;
}

static CColPoint aTempPedColPts[MAX_COLLISION_POINTS];

static void
SetFlyingComponentModel(CObject *obj, int32 component, uint32 type)
{
	if(component == CAR_WINDSCREEN){
		obj->SetModelIndexNoCreate(MI_CAR_BONNET);
	}else switch(type){
	case COMPGROUP_BUMPER:
		obj->SetModelIndexNoCreate(MI_CAR_BUMPER);
		break;
	case COMPGROUP_WHEEL:
		obj->SetModelIndexNoCreate(MI_CAR_WHEEL);
		break;
	case COMPGROUP_DOOR:
		obj->SetModelIndexNoCreate(MI_CAR_DOOR);
		obj->SetCenterOfMass(0.0f, -0.5f, 0.0f);
		break;
	case COMPGROUP_BONNET:
		obj->SetModelIndexNoCreate(MI_CAR_BONNET);
		obj->SetCenterOfMass(0.0f, 0.4f, 0.0f);
		break;
	case COMPGROUP_BOOT:
		obj->SetModelIndexNoCreate(MI_CAR_BOOT);
		obj->SetCenterOfMass(0.0f, -0.3f, 0.0f);
		break;
	case COMPGROUP_PANEL:
	default:
		obj->SetModelIndexNoCreate(MI_CAR_PANEL);
		break;
	}
}

static void
SetFlyingComponentLifeTime(CObject *obj)
{
	if(CObject::nNoTempObjects > 20)
		obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000/5.0f;
	else if(CObject::nNoTempObjects > 10)
		obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000/2.0f;
	else
		obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000;
}

static void
SetFlyingComponentUpSpeed(CAutomobile *car, CObject *obj, int32 component)
{
	if(obj->m_vecMoveSpeed.z > 0.0f){
		obj->m_vecMoveSpeed.z *= 1.5f;
	}else if(car->GetUp().z > 0.0f &&
	         IsUpwardFlyingComponent(component)){
		obj->m_vecMoveSpeed.z *= -1.5f;
		obj->m_vecMoveSpeed.z += 0.04f;
	}else{
		obj->m_vecMoveSpeed.z *= 0.25f;
	}
}

static void
PushComponentAway(CAutomobile *car, CObject *obj, int32 component)
{
	// push component away from car
	CVector dist = obj->GetPosition() - car->GetPosition();
	dist.Normalise();
	if(IsUpwardFlyingComponent(component)){
		// push these up some
		dist += car->GetUp();
		if(car->GetUp().z > 0.0f){
			// simulate fast upward movement if going fast
			float speed = CVector2D(car->m_vecMoveSpeed).Magnitude();
			obj->GetMatrix().Translate(car->GetUp()*speed);
		}
	}
	obj->ApplyMoveForce(dist);
}

static void
SpinFlyingWheel(CObject *obj, uint32 type)
{
	if(type == COMPGROUP_WHEEL){
		obj->m_fTurnMass = 5.0f;
		obj->m_vecTurnSpeed.x = 0.5f;
		obj->m_fAirResistance = 0.99f;
	}
}

static void
MarkOverlapWithCar(CAutomobile *car, CObject *obj)
{
	if(CCollision::ProcessColModels(obj->GetMatrix(), *obj->GetColModel(),
			car->GetMatrix(), *car->GetColModel(),
			aTempPedColPts, nil, nil) > 0)
		obj->m_pCollidingEntity = car;
}

static void
InitFlyingComponent(CAutomobile *car, CObject *obj)
{
	obj->m_fMass = 10.0f;
	obj->m_fTurnMass = 25.0f;
	obj->m_fAirResistance = 0.97f;
	obj->m_fElasticity = 0.1f;
	obj->m_fBuoyancy = obj->m_fMass*GRAVITY/0.75f;
	obj->ObjectCreatedBy = TEMP_OBJECT;
	obj->SetIsStatic(false);
	obj->bIsPickup = false;
	obj->bUseVehicleColours = true;
	obj->m_colour1 = car->m_currentColour1;
	obj->m_colour2 = car->m_currentColour2;
}

CObject*
CAutomobile::SpawnFlyingComponent(int32 component, uint32 type)
{
	RpAtomic *atomic;
	RwFrame *frame;
	RwMatrix *matrix;
	CObject *obj;

	if(CObject::nNoTempObjects >= NUMTEMPOBJECTS)
		return nil;

	atomic = nil;
	RwFrameForAllObjects(m_aCarNodes[component], GetCurrentAtomicObjectCB, &atomic);
	if(atomic == nil)
		return nil;

	obj = new CObject();
	if(obj == nil)
		return nil;

	SetFlyingComponentModel(obj, component, type);

	// object needs base model
	obj->RefModelInfo(GetModelIndex());

	// create new atomic
	matrix = RwFrameGetLTM(m_aCarNodes[component]);
	frame = RwFrameCreate();
	atomic = RpAtomicClone(atomic);
	*RwFrameGetMatrix(frame) = *matrix;
	RpAtomicSetFrame(atomic, frame);
	CVisibilityPlugins::SetAtomicRenderCallback(atomic, nil);
	obj->AttachToRwObject((RwObject*)atomic);

	// init object
	InitFlyingComponent(this, obj);

	// life time - the more objects the are, the shorter this one will live
	CObject::nNoTempObjects++;
	SetFlyingComponentLifeTime(obj);

	obj->m_vecMoveSpeed = m_vecMoveSpeed;
	SetFlyingComponentUpSpeed(this, obj, component);
	obj->m_vecMoveSpeed.x *= 0.75f;
	obj->m_vecMoveSpeed.y *= 0.75f;

	obj->m_vecTurnSpeed = m_vecTurnSpeed*2.0f;

	PushComponentAway(this, obj, component);

	SpinFlyingWheel(obj, type);

	MarkOverlapWithCar(this, obj);

	if(bRenderScorched)
		obj->bRenderScorched = true;

	CWorld::Add(obj);

	return obj;
}

CObject*
CAutomobile::RemoveBonnetInPedCollision(void)
{
	CObject *obj;

	if(Damage.GetDoorStatus(DOOR_BONNET) == DOOR_STATUS_SWINGING &&
	   Doors[DOOR_BONNET].RetAngleWhenOpen()*0.4f < Doors[DOOR_BONNET].m_fAngle){
#ifdef FIX_BUGS
		obj = SpawnFlyingComponent(CAR_BONNET, COMPGROUP_BONNET);
#else
		obj = SpawnFlyingComponent(CAR_BONNET, COMPGROUP_DOOR);
#endif
		// make both doors invisible on car
		SetComponentVisibility(m_aCarNodes[CAR_BONNET], ATOMIC_FLAG_NONE);
		Damage.SetDoorStatus(DOOR_BONNET, DOOR_STATUS_MISSING);
		return obj;
	}
	return nil;
}

void
CAutomobile::SetPanelDamage(int32 component, ePanels panel, bool noFlyingComponents)
{
	int status = Damage.GetPanelStatus(panel);
	if(m_aCarNodes[component] == nil)
		return;
	if(status == PANEL_STATUS_SMASHED1){
		// show damaged part
		SetComponentVisibility(m_aCarNodes[component], ATOMIC_FLAG_DAM);
	}else if(status == PANEL_STATUS_MISSING){
		if(!noFlyingComponents)
			SpawnFlyingComponent(component, COMPGROUP_PANEL);
		// hide both
		SetComponentVisibility(m_aCarNodes[component], ATOMIC_FLAG_NONE);
	}
}

void
CAutomobile::SetBumperDamage(int32 component, ePanels panel, bool noFlyingComponents)
{
	int status = Damage.GetPanelStatus(panel);
	if(m_aCarNodes[component] == nil){
		printf("Trying to damage component %d of %s\n",
			component, CModelInfo::GetModelInfo(GetModelIndex())->GetModelName());
		return;
	}
	if(status == PANEL_STATUS_SMASHED1){
		// show damaged part
		SetComponentVisibility(m_aCarNodes[component], ATOMIC_FLAG_DAM);
	}else if(status == PANEL_STATUS_MISSING){
		if(!noFlyingComponents)
			SpawnFlyingComponent(component, COMPGROUP_BUMPER);
		// hide both
		SetComponentVisibility(m_aCarNodes[component], ATOMIC_FLAG_NONE);
	}
}

void
CAutomobile::SetDoorDamage(int32 component, eDoors door, bool noFlyingComponents)
{
	int status = Damage.GetDoorStatus(door);
	if(m_aCarNodes[component] == nil){
		printf("Trying to damage component %d of %s\n",
			component, CModelInfo::GetModelInfo(GetModelIndex())->GetModelName());
		return;
	}

	if(door == DOOR_BOOT && status == DOOR_STATUS_SWINGING && pHandling->Flags & HANDLING_NOSWING_BOOT){
		Damage.SetDoorStatus(DOOR_BOOT, DOOR_STATUS_MISSING);
		status = DOOR_STATUS_MISSING;
	}

	switch(status){
	case DOOR_STATUS_SMASHED:
		// show damaged part
		SetComponentVisibility(m_aCarNodes[component], ATOMIC_FLAG_DAM);
		break;
	case DOOR_STATUS_SWINGING:
		// turn off angle cull for swinging doors
		RwFrameForAllObjects(m_aCarNodes[component], CVehicleModelInfo::SetAtomicFlagCB, (void*)ATOMIC_FLAG_NOCULL);
		break;
	case DOOR_STATUS_MISSING:
		if(!noFlyingComponents){
			if(door == DOOR_BONNET)
				SpawnFlyingComponent(component, COMPGROUP_BONNET);
			else if(door == DOOR_BOOT)
				SpawnFlyingComponent(component, COMPGROUP_BOOT);
			else
				SpawnFlyingComponent(component, COMPGROUP_DOOR);
		}
		// hide both
		SetComponentVisibility(m_aCarNodes[component], ATOMIC_FLAG_NONE);
		break;
	}
}
