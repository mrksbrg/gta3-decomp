#include "common.h"
#include "World.h"
#include "Ped.h"
#include "Object.h"
#include "Glass.h"
#include "ParticleObject.h"
#include "Bike.h"
#include "PhysicalPush.h"

void
PushBackPed(CPhysical *B, CVector &fB, float speedA, bool ispedcontactA)
{
	if(!B->bInfiniteMass){
		if(fB.z < 0.0f){
			fB.z = 0.0f;
			if(Abs(speedA) < 0.01f)
				fB *= 0.5f;
		}
		if(ispedcontactA){
			fB.x *= 2.0f;
			fB.y *= 2.0f;
		}
		B->ApplyMoveForce(fB);
	}
}

void
PushOffObject(CPhysical *A, CColPoint &colpoint, const CVector &pointposA, float impulseA)
{
	CVector f = colpoint.GetNormal() * impulseA;
	if(A->IsVehicle() && colpoint.normal.z < 0.7f)
		f.z *= 0.3f;
	if(!A->bInfiniteMass){
		A->ApplyMoveForce(f);
		if(!A->IsVehicle() || !CWorld::bNoMoreCollisionTorque)
			A->ApplyTurnForce(f, pointposA);
	}
}

void
PushBody(CPhysical *B, const CVector &fB, const CVector &pointposB)
{
	if(!B->bInfiniteMass){
		if(B->bIsInSafePosition)
			B->UnsetIsInSafePosition();
		B->ApplyMoveForce(fB);
		B->ApplyTurnForce(fB, pointposB);
	}
}

float
GetSpeedAfterHit(CPhysical *A, CPhysical *B, float speedA, float speedSum)
{
	float eA;

	if(A->bHasHitWall)
		eA = speedSum;
	else
		eA = speedSum - (speedA - speedSum) * (A->m_fElasticity+B->m_fElasticity)/2.0f;
	return eA;
}

static bool
IsPlayerPushingWreck(CPhysical *A, CPhysical *B)
{
	return A->IsPed() && ((CPed*)A)->IsPlayer() && B->IsVehicle() &&
	       (B->GetStatus() == STATUS_ABANDONED || B->GetStatus() == STATUS_WRECKED || A->bHasHitWall);
}

float
GetMassFactorAgainst(CPhysical *A, CPhysical *B, bool &ispedcontactA)
{
	float massFactorA;

	if(B->bPedPhysics){
		massFactorA = 10.0f;
		if(B->IsPed() && ((CPed*)B)->m_pCurrentPhysSurface == A)
			ispedcontactA = true;
	}else
		massFactorA = A->bIsHeavy ? 2.0f : 1.0f;
	return massFactorA;
}

float
GetMassFactorOfHitBody(CPhysical *A, CPhysical *B, bool &ispedcontactB)
{
	float massFactorB;

	if(A->bPedPhysics){
		if(IsPlayerPushingWreck(A, B))
			massFactorB = 2200.0f / B->m_fMass;
		else
			massFactorB = 10.0f;

		if(A->IsPed() && ((CPed*)A)->m_pCurrentPhysSurface == B)
			ispedcontactB = true;
	}else
		massFactorB = B->bIsHeavy ? 2.0f : 1.0f;
	return massFactorB;
}

void
DampVehicleImpulse(CPhysical *A, const CColPoint &colpoint, CVector &fA, CVector &pointposA)
{
	fA.x *= 1.4f;
	fA.y *= 1.4f;
	if(colpoint.normal.z < 0.7f)
		fA.z *= 0.3f;
	if(A->GetStatus() == STATUS_PLAYER)
		pointposA *= 0.8f;
	if(CWorld::bNoMoreCollisionTorque){
		A->ApplyFrictionMoveForce(fA*-0.3f);
		A->ApplyFrictionTurnForce(fA*-0.3f, pointposA);
	}
}

float
GetBounce(CPhysical *A)
{
	float eA;
	if(A->bHasHitWall)
		eA = -1.0f;
	else
		eA = -(1.0f + A->m_fElasticity);
	return eA;
}

void
DampHitVehicle(CPhysical *B, const CColPoint &colpoint, CVector &fB, CVector &pointposB)
{
	fB.x *= 1.4f;
	fB.y *= 1.4f;
	if(-colpoint.normal.z < 0.7f)
		fB.z *= 0.3f;
	if(B->GetStatus() == STATUS_PLAYER)
		pointposB *= 0.8f;
}

void
PushHeavyBody(CPhysical *B, const CVector &fB, const CVector &pointposB, bool ispedcontactB)
{
	if(!B->bInfiniteMass && !ispedcontactB){
		B->ApplyMoveForce(fB);
		B->ApplyTurnForce(fB, pointposB);
	}
}

void
PushHittingBody(CPhysical *A, const CVector &fA, const CVector &pointposA)
{
	if(!A->bInfiniteMass){
		A->ApplyMoveForce(fA);
		A->ApplyTurnForce(fA, pointposA);
	}
}

void
PushBackHeavyBody(CPhysical *A, CVector &fA, const CVector &pointposA, bool ispedcontactA)
{
	if(!A->bInfiniteMass && !ispedcontactA){
		if(fA.z < 0.0f) fA.z = 0.0f;
		A->ApplyMoveForce(fA);
		A->ApplyTurnForce(fA, pointposA);
	}
}

bool
IsTornLoose(CPhysical *A, CPhysical *B, CObject *Bobj, float impulseA)
{
	return (impulseA > Bobj->m_fUprootLimit || A->bIsStuck) &&
		!B->bInfiniteMass;
}

bool
IsDamagedByImpact(CObject *object, float impulse)
{
	return object->m_nCollisionDamageEffect && impulse > 20.0f;
}

void
TouchGlass(CPhysical *B, float impulseA)
{
	if(IsGlass(B->GetModelIndex()))
		CGlass::WindowRespondsToSoftCollision(B, impulseA);
}

void
BreakOrLoosen(CPhysical *A, CPhysical *B, CColPoint &colpoint, float impulseA)
{
	if(IsGlass(B->GetModelIndex()))
		CGlass::WindowRespondsToCollision(B, { impulseA, A->m_vecMoveSpeed, colpoint.point, false });
	else
		B->SetIsStatic(false);
}

void
BreakOrMove(CPhysical *A, CPhysical *B, CColPoint &colpoint, float impulseA)
{
	if(IsGlass(B->GetModelIndex()))
		CGlass::WindowRespondsToCollision(B, { impulseA, A->m_vecMoveSpeed, colpoint.point, false });
	else if(!B->bInfiniteMass)
		B->SetIsStatic(false);
}

void
PushBackLightly(CPhysical *A, CColPoint &colpoint, const CVector &pointposA, const float &impulseA)
{
	if(!A->bInfiniteMass){
		A->ApplyMoveForce(colpoint.normal*0.2f*impulseA);
		A->ApplyTurnForce(colpoint.normal*0.2f*impulseA, pointposA);
	}
}

void
NoteDamage(CPhysical *B, CObject *Bobj)
{
	int16 model = B->GetModelIndex();
	if(model == MI_FIRE_HYDRANT && !Bobj->bHasBeenDamaged){
		CParticleObject::AddObject(POBJECT_FIRE_HYDRANT, B->GetPosition() - CVector(0.0f, 0.0f, 0.5f), true);
		Bobj->bHasBeenDamaged = true;
	}else if(B->IsObject() && !IsExplosiveThingModel(model))
		Bobj->bHasBeenDamaged = true;
}
