#include "common.h"

#include "World.h"
#include "Timer.h"
#include "ModelIndices.h"
#include "Treadable.h"
#include "Vehicle.h"
#include "Ped.h"
#include "Object.h"
#include "Glass.h"
#include "ParticleObject.h"
#include "Particle.h"
#include "SurfaceTable.h"
#include "PathFind.h"
#include "CarCtrl.h"
#include "DMAudio.h"
#include "Automobile.h"
#include "Physical.h"
#include "Bike.h"
static void
ClearCollisionRecords(CPhysical *physical)
{
	int i;

	physical->m_nCollisionRecords = 0;
	for(i = 0; i < 6; i++)
		physical->m_aCollisionRecords[i] = nil;
}


CPhysical::CPhysical(void)
{
#ifdef FIX_BUGS
	m_nLastTimeCollided = 0;
#endif

	m_fForceMultiplier = 1.0f;
	m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
	m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
	m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
	m_vecMoveSpeedAvg = CVector(0.0f, 0.0f, 0.0f);
	m_vecTurnSpeedAvg = CVector(0.0f, 0.0f, 0.0f);

	m_movingListNode = nil;
	m_nStaticFrames = 0;

	ClearCollisionRecords(this);

	m_bIsVehicleBeingShifted = false;

	m_nDamagePieceType = 0;
	m_fDamageImpulse = 0.0f;
	m_pDamageEntity = nil;
	m_vecDamageNormal = CVector(0.0f, 0.0f, 0.0f);

	bUsesCollision = true;
	m_audioEntityId = -5;
	m_phys_unused1 = 100.0f;
	m_vecCentreOfMass = CVector(0.0f, 0.0f, 0.0f);
	m_phys_unused2 = 0;

	bIsHeavy = false;
	bAffectedByGravity = true;
	bInfiniteMass = false;
	bIsInWater = false;
	bHitByTrain = false;
	bSkipLineCol = false;

	m_fDistanceTravelled = 0.0f;
	m_treadable[PATH_CAR] = nil;
	m_treadable[PATH_PED] = nil;

	m_phy_flagA10 = false;
	m_phy_flagA20 = false;

#ifdef FIX_BUGS
	m_nSurfaceTouched = SURFACE_DEFAULT;
#endif
	m_nZoneLevel = LEVEL_GENERIC;
}

CPhysical::~CPhysical(void)
{
	m_entryInfoList.Flush();
}

void
CPhysical::AddToMovingList(void)
{
	m_movingListNode = CWorld::GetMovingEntityList().InsertItem(this);
}

void
CPhysical::RemoveFromMovingList(void)
{
	if(m_movingListNode){
		CWorld::GetMovingEntityList().DeleteNode(m_movingListNode);
		m_movingListNode = nil;
	}
}

void
CPhysical::SetDamagedPieceRecord(uint16 piece, float impulse, CEntity *entity, CVector dir)
{
	m_nDamagePieceType = piece;
	m_fDamageImpulse = impulse;
	m_pDamageEntity = entity;
	entity->RegisterReference(&m_pDamageEntity);
	m_vecDamageNormal = dir;
}

static void
SetOffAlarm(CVehicle *vehicle)
{
	if(vehicle->m_nAlarmState == -1)
		vehicle->m_nAlarmState = 15000;
}

void
CPhysical::AddCollisionRecord(CEntity *ent)
{
	AddCollisionRecord_Treadable(ent);
	this->bHasCollided = true;
	ent->bHasCollided = true;
	if(IsVehicle() && ent->IsVehicle()){
		SetOffAlarm((CVehicle*)this);
		SetOffAlarm((CVehicle*)ent);
	}
	if(bUseCollisionRecords){
		int i;
		for(i = 0; i < m_nCollisionRecords; i++)
			if(m_aCollisionRecords[i] == ent)
				return;
		if(m_nCollisionRecords < PHYSICAL_MAX_COLLISIONRECORDS)
			m_aCollisionRecords[m_nCollisionRecords++] = ent;
		m_nLastTimeCollided = CTimer::GetTimeInMilliseconds();
	}
}

static bool
HasPathNode(CTreadable *t, int type)
{
	return t->m_nodeIndices[type][0] >= 0 ||
		t->m_nodeIndices[type][1] >= 0 ||
		t->m_nodeIndices[type][2] >= 0 ||
		t->m_nodeIndices[type][3] >= 0;
}

void
CPhysical::AddCollisionRecord_Treadable(CEntity *ent)
{
	if(ent->IsBuilding() && ((CBuilding*)ent)->GetIsATreadable()){
		CTreadable *t = (CTreadable*)ent;
		if(HasPathNode(t, PATH_PED))
			m_treadable[PATH_PED] = t;
		if(HasPathNode(t, PATH_CAR))
			m_treadable[PATH_CAR] = t;
	}
}

bool
CPhysical::GetHasCollidedWith(CEntity *ent)
{
	int i;
	if(bUseCollisionRecords)
		for(i = 0; i < m_nCollisionRecords; i++)
			if(m_aCollisionRecords[i] == ent)
				return true;
	return false;
}

static void
RemoveCollisionRecord(CPhysical *physical, int i)
{
	int j;

	for(j = i; j < physical->m_nCollisionRecords-1; j++)
		physical->m_aCollisionRecords[j] = physical->m_aCollisionRecords[j+1];
	physical->m_nCollisionRecords--;
}

void
CPhysical::RemoveRefsToEntity(CEntity *ent)
{
	int i = 0;

	while(i < m_nCollisionRecords) {
		if(m_aCollisionRecords[i] == ent){
			RemoveCollisionRecord(this, i);
		} else
			i++;
	}
}

void
CPhysical::PlacePhysicalRelativeToOtherPhysical(CPhysical *other, CPhysical *phys, CVector localPos)
{
	CVector worldPos = other->GetMatrix() * localPos;
	float step = 0.9f * CTimer::GetTimeStep();
	CVector pos = other->m_vecMoveSpeed*step + worldPos;

	CWorld::Remove(phys);
	phys->GetMatrix() = other->GetMatrix();
	phys->SetPosition(pos);
	phys->m_vecMoveSpeed = other->m_vecMoveSpeed;
	phys->GetMatrix().UpdateRW();
	phys->UpdateRwFrame();
	CWorld::Add(phys);
}

int32
CPhysical::ProcessEntityCollision(CEntity *ent, CColPoint *colpoints)
{
	int32 numSpheres = CCollision::ProcessColModels(
		GetMatrix(), *GetColModel(),
		ent->GetMatrix(), *ent->GetColModel(),
		colpoints,
		nil, nil);	// No Lines allowed!
	if(numSpheres > 0){
		AddCollisionRecord(ent);
		if(!ent->IsBuilding())	// Can't this catch dummies too?
			((CPhysical*)ent)->AddCollisionRecord(this);
		if(ent->IsBuilding() || ent->GetIsStatic())
			this->bHasHitWall = true;
	}
	return numSpheres;
}

static bool
CanFallAsleep(CPhysical *physical)
{
	return physical->IsObject() || physical->IsPed() && !physical->bPedPhysics;
}

static bool
FallsAsleep(CPhysical *physical)
{
	if(CanFallAsleep(physical)){
		physical->m_vecMoveSpeedAvg = (physical->m_vecMoveSpeedAvg + physical->m_vecMoveSpeed)/2.0f;
		physical->m_vecTurnSpeedAvg = (physical->m_vecTurnSpeedAvg + physical->m_vecTurnSpeed)/2.0f;
		float step = CTimer::GetTimeStep() * 0.003f;
		if(physical->m_vecMoveSpeedAvg.MagnitudeSqr() < step*step &&
		   physical->m_vecTurnSpeedAvg.MagnitudeSqr() < step*step){
			physical->m_nStaticFrames++;
			if(physical->m_nStaticFrames > 10){
				physical->m_nStaticFrames = 10;
				physical->SetIsStatic(true);
				physical->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
				physical->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
				physical->m_vecMoveFriction = physical->m_vecMoveSpeed;
				physical->m_vecTurnFriction = physical->m_vecTurnSpeed;
				return true;
			}
		}else 
			physical->m_nStaticFrames = 0;
	}
	return false;
}

void
CPhysical::ProcessControl(void)
{
	if(!IsPed())
		bIsInWater = false;
	bHasContacted = false;
	bIsInSafePosition = false;
	bWasPostponed = false;
	bHasHitWall = false;

	if(GetStatus() == STATUS_SIMPLE)
		return;

	m_nCollisionRecords = 0;
	bHasCollided = false;
	m_nDamagePieceType = 0;
	m_fDamageImpulse = 0.0f;
	m_pDamageEntity = nil;

	if(!bIsStuck){
		if(FallsAsleep(this))
			return;
	}
	ApplyGravity();
	ApplyFriction();
	ApplyAirResistance();
}
