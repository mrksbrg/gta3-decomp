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

static void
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

static void
PushBody(CPhysical *B, const CVector &fB, const CVector &pointposB)
{
	if(!B->bInfiniteMass){
		if(B->bIsInSafePosition)
			B->UnsetIsInSafePosition();
		B->ApplyMoveForce(fB);
		B->ApplyTurnForce(fB, pointposB);
	}
}

static float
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

static float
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

static float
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

static void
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

static float
GetBounce(CPhysical *A)
{
	float eA;
	if(A->bHasHitWall)
		eA = -1.0f;
	else
		eA = -(1.0f + A->m_fElasticity);
	return eA;
}

static void
DampHitVehicle(CPhysical *B, const CColPoint &colpoint, CVector &fB, CVector &pointposB)
{
	fB.x *= 1.4f;
	fB.y *= 1.4f;
	if(-colpoint.normal.z < 0.7f)
		fB.z *= 0.3f;
	if(B->GetStatus() == STATUS_PLAYER)
		pointposB *= 0.8f;
}

static void
PushHeavyBody(CPhysical *B, const CVector &fB, const CVector &pointposB, bool ispedcontactB)
{
	if(!B->bInfiniteMass && !ispedcontactB){
		B->ApplyMoveForce(fB);
		B->ApplyTurnForce(fB, pointposB);
	}
}

static void
PushHittingBody(CPhysical *A, const CVector &fA, const CVector &pointposA)
{
	if(!A->bInfiniteMass){
		A->ApplyMoveForce(fA);
		A->ApplyTurnForce(fA, pointposA);
	}
}

static void
PushBackHeavyBody(CPhysical *A, CVector &fA, const CVector &pointposA, bool ispedcontactA)
{
	if(!A->bInfiniteMass && !ispedcontactA){
		if(fA.z < 0.0f) fA.z = 0.0f;
		A->ApplyMoveForce(fA);
		A->ApplyTurnForce(fA, pointposA);
	}
}

static bool
IsTornLoose(CPhysical *A, CPhysical *B, CObject *Bobj, float impulseA)
{
	return (impulseA > Bobj->m_fUprootLimit || A->bIsStuck) &&
		!B->bInfiniteMass;
}

static bool
IsDamagedByImpact(CObject *object, float impulse)
{
	return object->m_nCollisionDamageEffect && impulse > 20.0f;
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
						if(IsGlass(B->GetModelIndex()))
							CGlass::WindowRespondsToCollision(B, impulseA, A->m_vecMoveSpeed, colpoint.point, false);
						else if(!B->bInfiniteMass)
							B->SetIsStatic(false);
					}else{
						if(IsGlass(B->GetModelIndex()))
							CGlass::WindowRespondsToSoftCollision(B, impulseA);
						if(!A->bInfiniteMass)
							A->ApplyMoveForce(colpoint.GetNormal() * (1.0f + A->m_fElasticity) * impulseA);
						return true;
					}
				}else if(!B->bInfiniteMass)
					B->SetIsStatic(false);
	
				if(B->bInfiniteMass){
					impulseA = -speedA * A->m_fMass;
					impulseB = 0.0f;
					if(!A->bInfiniteMass)
						A->ApplyMoveForce(colpoint.normal*(1.0f + A->m_fElasticity)*impulseA);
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
							if(!A->bInfiniteMass){
								A->ApplyMoveForce(colpoint.normal*0.2f*impulseA);
								A->ApplyTurnForce(colpoint.normal*0.2f*impulseA, pointposA);
							}
							return false;
						}
					}

					if(IsTornLoose(A, B, Bobj, impulseA)){
						if(IsGlass(B->GetModelIndex()))
							CGlass::WindowRespondsToCollision(B, impulseA, A->m_vecMoveSpeed, colpoint.point, false);
						else
							B->SetIsStatic(false);
						int16 model = B->GetModelIndex();
						if(model == MI_FIRE_HYDRANT && !Bobj->bHasBeenDamaged){
							CParticleObject::AddObject(POBJECT_FIRE_HYDRANT, B->GetPosition() - CVector(0.0f, 0.0f, 0.5f), true);
							Bobj->bHasBeenDamaged = true;
						}else if(B->IsObject() && !IsExplosiveThingModel(model))
							Bobj->bHasBeenDamaged = true;
					}else{
						if(IsGlass(B->GetModelIndex()))
							CGlass::WindowRespondsToSoftCollision(B, impulseA);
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
			if(A->bHasHitWall)
				eA = speedSum;
			else
				eA = speedSum - (speedA - speedSum) * (A->m_fElasticity+B->m_fElasticity)/2.0f;
			if(B->bHasHitWall)
				eB = speedSum;
			else
				eB = speedSum - (speedB - speedSum) * (A->m_fElasticity+B->m_fElasticity)/2.0f;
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
			if(A->bHasHitWall)
				eA = speedSum;
			else
				eA = speedSum - (speedA - speedSum) * (A->m_fElasticity+B->m_fElasticity)/2.0f;
			if(B->bHasHitWall)
				eB = speedSum;
			else
				eB = speedSum - (speedB - speedSum) * (A->m_fElasticity+B->m_fElasticity)/2.0f;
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
			if(A->bHasHitWall)
				eA = speedSum;
			else
				eA = speedSum - (speedA - speedSum) * (A->m_fElasticity+B->m_fElasticity)/2.0f;
			if(B->bHasHitWall)
				eB = speedSum;
			else
				eB = speedSum - (speedB - speedSum) * (A->m_fElasticity+B->m_fElasticity)/2.0f;
			impulseA = (eA - speedA) * mA;
			impulseB = -(eB - speedB) * mB;
			CVector fA = colpoint.normal*(impulseA/massFactorA);
			CVector fB = colpoint.normal*(-impulseB/massFactorB);
			if(A->IsVehicle() && !A->bHasHitWall){
				DampVehicleImpulse(A, colpoint, fA, pointposA);
			}
			if(B->IsVehicle() && !B->bHasHitWall){
				DampHitVehicle(B, colpoint, fB, pointposB);
				if(CWorld::bNoMoreCollisionTorque){
#ifdef FIX_BUGS
					B->ApplyFrictionMoveForce(fB*-0.3f);
					B->ApplyFrictionTurnForce(fB*-0.3f, pointposB);
#else
					A->ApplyFrictionMoveForce(fB*-0.3f);
					A->ApplyFrictionTurnForce(fB*-0.3f, pointposB);
#endif
				}
			}
			PushHittingBody(A, fA, pointposA);
			PushBody(B, fB, pointposB);
			return true;
		}
	}
	return false;
}

static bool
IsSlowerThan(CPhysical *body, float minspeed)
{
	return Abs(body->m_vecMoveSpeed.x) < minspeed &&
	          Abs(body->m_vecMoveSpeed.y) < minspeed &&
	          Abs(body->m_vecMoveSpeed.z) < minspeed*2.0f;
}

static bool
IsSlowAtFixedEntity(CPhysical *A, CEntity *B)
{
	return !(A->m_vecMoveSpeed.MagnitudeSqr() > 0.1 || !(B->IsBuilding() || ((CPhysical*)B)->bInfiniteMass));
}

#if GTA_VERSION >= GTA3_PC_11
static bool
CanComeToRest(CPhysical *body)
{
	return body->IsObject() || body->IsVehicle() && (body->GetUp().z < -0.3f || ((CVehicle*)body)->IsBike() && (body->GetStatus() == STATUS_ABANDONED || body->GetStatus() == STATUS_WRECKED));
}
#endif

bool
CPhysical::ApplyCollisionAlt(CEntity *B, CColPoint &colpoint, float &impulse, CVector &moveSpeed, CVector &turnSpeed)
{
	float normalSpeed;
	float e;
	CVector speed;
	CVector vImpulse;

	if(bPedPhysics){
		normalSpeed = DotProduct(m_vecMoveSpeed, colpoint.normal);
		if(normalSpeed < 0.0f){
			impulse = -normalSpeed * m_fMass;
			ApplyMoveForce(colpoint.normal * impulse);
			return true;
		}
	}else{
		CVector pointpos = colpoint.point - GetPosition();
		speed = GetSpeed(pointpos);
		normalSpeed = DotProduct(speed, colpoint.normal);
		if(normalSpeed < 0.0f){
			float minspeed = 1.3f*GRAVITY * CTimer::GetTimeStep();
#if GTA_VERSION >= GTA3_PC_11
			if (CanComeToRest(this) &&
#else
			if((IsObject() || IsVehicle() && GetUp().z < -0.3f) &&
#endif
			   !bHasContacted &&
			   IsSlowerThan(this, minspeed))
				e = -1.0f;
			else
				e = -(m_fElasticity + 1.0f);
			impulse = normalSpeed * e * GetMass(pointpos, colpoint.normal);

			// ApplyMoveForce
			vImpulse = colpoint.normal*impulse;
			if(IsVehicle() &&
			   (!bHasHitWall ||
			    IsSlowAtFixedEntity(this, B)))
				moveSpeed += vImpulse * 1.2f * (1.0f/m_fMass);
			else
				moveSpeed += vImpulse * (1.0f/m_fMass);

			// ApplyTurnForce
			CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
			CVector turnimpulse = CrossProduct(pointpos-com, vImpulse);
			turnSpeed += turnimpulse*(1.0f/m_fTurnMass);

			return true;
		}
	}
	return false;
}
