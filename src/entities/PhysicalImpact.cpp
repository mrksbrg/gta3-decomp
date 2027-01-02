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

// Two bodies that touch: how much the mass of each counts, whether only the feet of a ped touch it, and where the impulses go
struct BodiesInContact
{
	CPhysical *A;
	CPhysical *B;
	float massFactorA;
	float massFactorB;
	bool ispedcontactA;
	bool ispedcontactB;
	float *impulseA;
	float *impulseB;
};

static bool
HitPedByPed(const BodiesInContact &bodies, CColPoint &colpoint)
{
	float eA;
	float speedA, speedB;

	// negative if A is moving towards B
	speedA = DotProduct(bodies.A->m_vecMoveSpeed, colpoint.normal);
	// positive if B is moving towards A
	// not interested in how much B moves into A apparently?
	// only interested in cases where A collided into B
	speedB = DotProduct(bodies.B->m_vecMoveSpeed, colpoint.normal);
	float speedSum = Max(0.0f, DotProduct(bodies.B->m_vecMoveSpeed, colpoint.normal));
	// A has moved into B
	if(speedA < speedSum){
		eA = GetSpeedAfterHit(bodies.A, bodies.B, speedA, speedSum);
		*bodies.impulseA = (eA-speedA) * bodies.A->m_fMass * bodies.massFactorA;
		if(!bodies.A->bInfiniteMass)
			bodies.A->ApplyMoveForce(colpoint.normal*(*bodies.impulseA/bodies.massFactorA));
		return true;
	}

	return false;
}

static bool
HitBodyByPed(const BodiesInContact &bodies, CColPoint &colpoint)
{
	float eA, eB;
	float speedA, speedB;
	CVector pointposB = colpoint.point - bodies.B->GetPosition();
	speedA = DotProduct(bodies.A->m_vecMoveSpeed, colpoint.normal);
	speedB = DotProduct(bodies.B->GetSpeed(pointposB), colpoint.normal);

	float mA = bodies.A->m_fMass*bodies.massFactorA;
	float mB = bodies.B->GetMassTweak(pointposB, colpoint.normal, bodies.massFactorB);
	float speedSum = (mB*speedB + mA*speedA)/(mA + mB);
	if(speedA < speedSum){
		eA = GetSpeedAfterHit(bodies.A, bodies.B, speedA, speedSum);
		eB = GetSpeedAfterHit(bodies.B, bodies.A, speedB, speedSum);
		*bodies.impulseA = (eA - speedA) * mA;
		*bodies.impulseB = -(eB - speedB) * mB;
		CVector fA = colpoint.normal*(*bodies.impulseA/bodies.massFactorA);
		CVector fB = colpoint.normal*(-*bodies.impulseB/bodies.massFactorB);
		PushPed(bodies.A, fA, bodies.ispedcontactB);
		PushHeavyBody(bodies.B, fB, pointposB, bodies.ispedcontactB);
		return true;
	}

	return false;
}

static bool
HitBodyByBody(const BodiesInContact &bodies, CColPoint &colpoint)
{
	float speedA, speedB;
	CVector pointposA = colpoint.point - bodies.A->GetPosition();
	CVector pointposB = colpoint.point - bodies.B->GetPosition();
	speedA = DotProduct(bodies.A->GetSpeed(pointposA), colpoint.normal);
	speedB = DotProduct(bodies.B->GetSpeed(pointposB), colpoint.normal);
	float mA = bodies.A->GetMassTweak(pointposA, colpoint.normal, bodies.massFactorA);
	float mB = bodies.B->GetMassTweak(pointposB, colpoint.normal, bodies.massFactorB);
	float speedSum = (mB*speedB + mA*speedA)/(mA + mB);
	if(speedA < speedSum){
		PushTwoBodies({ bodies.A, bodies.B, speedA, speedB, speedSum, mA, mB, bodies.massFactorA, bodies.massFactorB, pointposA, pointposB }, colpoint, *bodies.impulseA, *bodies.impulseB);
		return true;
	}

	return false;
}

static bool
HitMovingBody(const BodiesInContact &bodies, CColPoint &colpoint)
{
	float eA, eB;
	float speedA, speedB;

	if(bodies.A->bPedPhysics && bodies.B->bPedPhysics)
		return HitPedByPed(bodies, colpoint);
	if(bodies.A->bPedPhysics)
		return HitBodyByPed(bodies, colpoint);
	if(!bodies.B->bPedPhysics)
		return HitBodyByBody(bodies, colpoint);

	CVector pointposA = colpoint.point - bodies.A->GetPosition();
	speedA = DotProduct(bodies.A->GetSpeed(pointposA), colpoint.normal);
	speedB = DotProduct(bodies.B->m_vecMoveSpeed, colpoint.normal);

	float mA = bodies.A->GetMassTweak(pointposA, colpoint.normal, bodies.massFactorA);
	float mB = bodies.B->m_fMass*bodies.massFactorB;
	float speedSum = (mB*speedB + mA*speedA)/(mA + mB);
	if(speedA < speedSum){
		eA = GetSpeedAfterHit(bodies.A, bodies.B, speedA, speedSum);
		eB = GetSpeedAfterHit(bodies.B, bodies.A, speedB, speedSum);
		*bodies.impulseA = (eA - speedA) * mA;
		*bodies.impulseB = -(eB - speedB) * mB;
		CVector fA = colpoint.normal*(*bodies.impulseA/bodies.massFactorA);
		CVector fB = colpoint.normal*(-*bodies.impulseB/bodies.massFactorB);
		PushBackHeavyBody(bodies.A, fA, pointposA, bodies.ispedcontactA);
		PushBackPed(bodies.B, fB, speedA, bodies.ispedcontactA);
		return true;
	}
	return false;
}

// A body and the object that it hits, how hard and where; Bobj is the same as B, as an object
struct ImpactOnObject
{
	CPhysical *A;
	CPhysical *B;
	CObject *Bobj;
	const float *impulseA;
};

static bool
BreaksAtImpact(const ImpactOnObject &hit, CColPoint &colpoint, const CVector &pointposA)
{
	if(IsDamagedByImpact(hit.Bobj, *hit.impulseA)){
		hit.Bobj->ObjectDamage(*hit.impulseA);
		if(!hit.B->bUsesCollision){
			PushBackLightly(hit.A, colpoint, pointposA, *hit.impulseA);
			return true;
		}
	}

	return false;
}

static bool
StaysInPlace(const ImpactOnObject &hit, CColPoint &colpoint, const CVector &pointposA)
{
	if(IsTornLoose(hit.A, hit.B, hit.Bobj, *hit.impulseA)){
		BreakOrLoosen(hit.A, hit.B, colpoint, *hit.impulseA);
		NoteDamage(hit.B, hit.Bobj);
	}else{
		TouchGlass(hit.B, *hit.impulseA);
		PushOffObject(hit.A, colpoint, pointposA, *hit.impulseA);
		return true;
	}

	return false;
}

static void
LetGo(CPhysical *B)
{
	if(!B->bInfiniteMass)
		B->SetIsStatic(false);
}

static void
KeepMoving(CPhysical *B)
{
	if(!B->bInfiniteMass)
		B->AddToMovingList();
}

// Somebody on foot and the unmoving body that they hit, and how hard
struct PedOnStaticBody
{
	CPhysical *A;
	CPhysical *B;
	CObject *Bobj;
	float speedA;
	float *impulseA;
	float *impulseB;
};

static bool
StopsAtStaticBody(const PedOnStaticBody &hit, CColPoint &colpoint)
{
	if(hit.speedA < 0.0f){
		if(hit.B->IsObject()){
			*hit.impulseA = -hit.speedA * hit.A->m_fMass;
			*hit.impulseB = *hit.impulseA;
			if(*hit.impulseA > hit.Bobj->m_fUprootLimit){
				BreakOrMove(hit.A, hit.B, colpoint, *hit.impulseA);
			}else{
				TouchObject(hit.A, hit.B, colpoint, *hit.impulseA);
				return true;
			}
		}else
			LetGo(hit.B);
	
		if(hit.B->bInfiniteMass){
			*hit.impulseA = -hit.speedA * hit.A->m_fMass;
			*hit.impulseB = 0.0f;
			BounceOff(hit.A, colpoint, *hit.impulseA);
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
			if(StopsAtStaticBody({ A, B, Bobj, speedA, &impulseA, &impulseB }, colpoint))
				return true;
		}else{
			CVector pointposA = colpoint.point - A->GetPosition();
			speedA = DotProduct(A->GetSpeed(pointposA), colpoint.normal);
			if(speedA < 0.0f){
				if(B->IsObject()){
					eA = GetBounce(A);
					impulseA = eA * speedA * A->GetMass(pointposA, colpoint.normal);
					impulseB = impulseA;

					if(BreaksAtImpact({ A, B, Bobj, &impulseA }, colpoint, pointposA))
						return false;

					if(StaysInPlace({ A, B, Bobj, &impulseA }, colpoint, pointposA))
						return true;
				}else
					LetGo(B);
			}
		}
	
		if(B->GetIsStatic())
			return false;
		KeepMoving(B);
	}

	// B is not static

	if(HitMovingBody({ A, B, massFactorA, massFactorB, ispedcontactA, ispedcontactB, &impulseA, &impulseB }, colpoint))
		return true;
	return false;
}
