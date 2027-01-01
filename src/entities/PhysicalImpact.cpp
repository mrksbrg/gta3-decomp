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
#include "PhysicalPush.h"

static void
PushPed(CPhysical *A, CVector &fA, bool ispedcontactB)
{
	if(!A->bInfiniteMass){
		if(fA.z < 0.0f) fA.z = 0.0f;
		if(ispedcontactB){
			fA.x *= 2.0f;
			fA.y *= 2.0f;
		}
		A->ApplyMoveForce(fA);
	}
}

static void
TouchObject(CPhysical *A, CPhysical *B, CColPoint &colpoint, float impulseA)
{
	TouchGlass(B, impulseA);
	if(!A->bInfiniteMass)
		A->ApplyMoveForce(colpoint.GetNormal() * (1.0f + A->m_fElasticity) * impulseA);
}

static void
BounceOff(CPhysical *A, CColPoint &colpoint, float impulseA)
{
	if(!A->bInfiniteMass)
		A->ApplyMoveForce(colpoint.normal*(1.0f + A->m_fElasticity)*impulseA);
}

// Two bodies that hit each other: how fast and how heavy they are where they touch, seen from the middle of each
struct HitOfTwoBodies
{
	CPhysical *A;
	CPhysical *B;
	float speedA;
	float speedB;
	float speedSum;
	float mA;
	float mB;
	float massFactorA;
	float massFactorB;
	CVector pointposA;
	CVector pointposB;
};

static void
PushTwoBodies(HitOfTwoBodies hit, CColPoint &colpoint, float &impulseA, float &impulseB)
{
	float eA = GetSpeedAfterHit(hit.A, hit.B, hit.speedA, hit.speedSum);
	float eB = GetSpeedAfterHit(hit.B, hit.A, hit.speedB, hit.speedSum);
	impulseA = (eA - hit.speedA) * hit.mA;
	impulseB = -(eB - hit.speedB) * hit.mB;
	CVector fA = colpoint.normal*(impulseA/hit.massFactorA);
	CVector fB = colpoint.normal*(-impulseB/hit.massFactorB);
	if(hit.A->IsVehicle() && !hit.A->bHasHitWall){
		DampVehicleImpulse(hit.A, colpoint, fA, hit.pointposA);
	}
	if(hit.B->IsVehicle() && !hit.B->bHasHitWall){
		DampHitVehicle(hit.B, colpoint, fB, hit.pointposB);
		if(CWorld::bNoMoreCollisionTorque){
#ifdef FIX_BUGS
			hit.B->ApplyFrictionMoveForce(fB*-0.3f);
			hit.B->ApplyFrictionTurnForce(fB*-0.3f, hit.pointposB);
#else
			hit.A->ApplyFrictionMoveForce(fB*-0.3f);
			hit.A->ApplyFrictionTurnForce(fB*-0.3f, hit.pointposB);
#endif
		}
	}
	PushHittingBody(hit.A, fA, hit.pointposA);
	PushBody(hit.B, fB, hit.pointposB);
}

static bool
HitMovingBody(CPhysical *A, CPhysical *B, float massFactorA, float massFactorB, bool ispedcontactA, bool ispedcontactB, CColPoint &colpoint, float &impulseA, float &impulseB)
{
	float eA, eB;
	float speedA, speedB;

	if(A->bPedPhysics && B->bPedPhysics){
		// negative if A is moving towards B
		speedA = DotProduct(A->m_vecMoveSpeed, colpoint.normal);
		// positive if B is moving towards A
		// not interested in how much B moves into A apparently?
		// only interested in cases where A collided into B
		speedB = DotProduct(B->m_vecMoveSpeed, colpoint.normal);
		float speedSum = Max(0.0f, DotProduct(B->m_vecMoveSpeed, colpoint.normal));
		// A has moved into B
		if(speedA < speedSum){
			eA = GetSpeedAfterHit(A, B, speedA, speedSum);
			impulseA = (eA-speedA) * A->m_fMass * massFactorA;
			if(!A->bInfiniteMass)
				A->ApplyMoveForce(colpoint.normal*(impulseA/massFactorA));
			return true;
		}
	}else if(A->bPedPhysics){
		CVector pointposB = colpoint.point - B->GetPosition();
		speedA = DotProduct(A->m_vecMoveSpeed, colpoint.normal);
		speedB = DotProduct(B->GetSpeed(pointposB), colpoint.normal);

		float mA = A->m_fMass*massFactorA;
		float mB = B->GetMassTweak(pointposB, colpoint.normal, massFactorB);
		float speedSum = (mB*speedB + mA*speedA)/(mA + mB);
		if(speedA < speedSum){
			eA = GetSpeedAfterHit(A, B, speedA, speedSum);
			eB = GetSpeedAfterHit(B, A, speedB, speedSum);
			impulseA = (eA - speedA) * mA;
			impulseB = -(eB - speedB) * mB;
			CVector fA = colpoint.normal*(impulseA/massFactorA);
			CVector fB = colpoint.normal*(-impulseB/massFactorB);
			PushPed(A, fA, ispedcontactB);
			PushHeavyBody(B, fB, pointposB, ispedcontactB);
			return true;
		}
	}else if(B->bPedPhysics){
		CVector pointposA = colpoint.point - A->GetPosition();
		speedA = DotProduct(A->GetSpeed(pointposA), colpoint.normal);
		speedB = DotProduct(B->m_vecMoveSpeed, colpoint.normal);

		float mA = A->GetMassTweak(pointposA, colpoint.normal, massFactorA);
		float mB = B->m_fMass*massFactorB;
		float speedSum = (mB*speedB + mA*speedA)/(mA + mB);
		if(speedA < speedSum){
			eA = GetSpeedAfterHit(A, B, speedA, speedSum);
			eB = GetSpeedAfterHit(B, A, speedB, speedSum);
			impulseA = (eA - speedA) * mA;
			impulseB = -(eB - speedB) * mB;
			CVector fA = colpoint.normal*(impulseA/massFactorA);
			CVector fB = colpoint.normal*(-impulseB/massFactorB);
			PushBackHeavyBody(A, fA, pointposA, ispedcontactA);
			PushBackPed(B, fB, speedA, ispedcontactA);
			return true;
		}
	}else{
		CVector pointposA = colpoint.point - A->GetPosition();
		CVector pointposB = colpoint.point - B->GetPosition();
		speedA = DotProduct(A->GetSpeed(pointposA), colpoint.normal);
		speedB = DotProduct(B->GetSpeed(pointposB), colpoint.normal);
		float mA = A->GetMassTweak(pointposA, colpoint.normal, massFactorA);
		float mB = B->GetMassTweak(pointposB, colpoint.normal, massFactorB);
		float speedSum = (mB*speedB + mA*speedA)/(mA + mB);
		if(speedA < speedSum){
			PushTwoBodies({ A, B, speedA, speedB, speedSum, mA, mB, massFactorA, massFactorB, pointposA, pointposB }, colpoint, impulseA, impulseB);
			return true;
		}
	}

	return false;
}

bool
CPhysical::ApplyCollision(CPhysical *B, CColPoint &colpoint, float &impulseA, float &impulseB)
{
	float eA, eB;
	CPhysical *A = this;
	CObject *Bobj = (CObject*)B;

	bool ispedcontactA = false;
	bool ispedcontactB = false;

	float massFactorA;
	massFactorA = GetMassFactorAgainst(A, B, ispedcontactA);

	float massFactorB;
	massFactorB = GetMassFactorOfHitBody(A, B, ispedcontactB);

	float speedA, speedB;
	if(B->GetIsStatic()){
		if(A->bPedPhysics){
			speedA = DotProduct(A->m_vecMoveSpeed, colpoint.normal);
			if(speedA < 0.0f){
				if(B->IsObject()){
					impulseA = -speedA * A->m_fMass;
					impulseB = impulseA;
					if(impulseA > Bobj->m_fUprootLimit){
						BreakOrMove(A, B, colpoint, impulseA);
					}else{
						TouchObject(A, B, colpoint, impulseA);
						return true;
					}
				}else if(!B->bInfiniteMass)
					B->SetIsStatic(false);
	
				if(B->bInfiniteMass){
					impulseA = -speedA * A->m_fMass;
					impulseB = 0.0f;
					BounceOff(A, colpoint, impulseA);
					return true;
				}
			}
		}else{
			CVector pointposA = colpoint.point - A->GetPosition();
			speedA = DotProduct(A->GetSpeed(pointposA), colpoint.normal);
			if(speedA < 0.0f){
				if(B->IsObject()){
					eA = GetBounce(A);
					impulseA = eA * speedA * A->GetMass(pointposA, colpoint.normal);
					impulseB = impulseA;

					if(IsDamagedByImpact(Bobj, impulseA)){
						Bobj->ObjectDamage(impulseA);
						if(!B->bUsesCollision){
							PushBackLightly(A, colpoint, pointposA, impulseA);
							return false;
						}
					}

					if(IsTornLoose(A, B, Bobj, impulseA)){
						BreakOrLoosen(A, B, colpoint, impulseA);
						NoteDamage(B, Bobj);
					}else{
						TouchGlass(B, impulseA);
						PushOffObject(A, colpoint, pointposA, impulseA);
						return true;
					}
				}else if(!B->bInfiniteMass)
					B->SetIsStatic(false);
			}
		}
	
		if(B->GetIsStatic())
			return false;
		if(!B->bInfiniteMass)
			B->AddToMovingList();
	}

	// B is not static

	if(HitMovingBody(A, B, massFactorA, massFactorB, ispedcontactA, ispedcontactB, colpoint, impulseA, impulseB))
		return true;
	return false;
}
