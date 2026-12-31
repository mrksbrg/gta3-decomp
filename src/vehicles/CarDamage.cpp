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
		CExplosion::AddExplosion({ car, culprit }, EXPLOSION_CAR_QUICK, car->GetPosition(), 0);
	else
		CExplosion::AddExplosion({ car, culprit }, EXPLOSION_CAR, car->GetPosition(), 0);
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
SetModelOfPart(CObject *obj, uint32 type)
{
	switch(type){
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
SetFlyingComponentModel(CObject *obj, int32 component, uint32 type)
{
	if(component == CAR_WINDSCREEN){
		obj->SetModelIndexNoCreate(MI_CAR_BONNET);
	}else
		SetModelOfPart(obj, type);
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

static bool
IsSwingingBoot(eDoors door, int status)
{
	return door == DOOR_BOOT && status == DOOR_STATUS_SWINGING;
}

static void
SpawnFlyingDoor(CAutomobile *car, int32 component, eDoors door)
{
	if(door == DOOR_BONNET)
		car->SpawnFlyingComponent(component, COMPGROUP_BONNET);
	else if(door == DOOR_BOOT)
		car->SpawnFlyingComponent(component, COMPGROUP_BOOT);
	else
		car->SpawnFlyingComponent(component, COMPGROUP_DOOR);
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

	if(IsSwingingBoot(door, status) && pHandling->Flags & HANDLING_NOSWING_BOOT){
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
			SpawnFlyingDoor(this, component, door);
		}
		// hide both
		SetComponentVisibility(m_aCarNodes[component], ATOMIC_FLAG_NONE);
		break;
	}
}
