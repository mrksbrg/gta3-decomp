#include "common.h"
#include "Timer.h"
#include "Vehicle.h"
#include "Object.h"
#include "Physical.h"
#include "Bike.h"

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

static float
GetBounceOffFixed(CPhysical *body)
{
	float minspeed = 1.3f*GRAVITY * CTimer::GetTimeStep();
#if GTA_VERSION >= GTA3_PC_11
	if (CanComeToRest(body) &&
#else
	if((body->IsObject() || body->IsVehicle() && body->GetUp().z < -0.3f) &&
#endif
	   !body->bHasContacted &&
	   IsSlowerThan(body, minspeed))
		return -1.0f;
	else
		return -(body->m_fElasticity + 1.0f);
}

static bool
IsPushedHarderByWall(CPhysical *physical, CEntity *B)
{
	return physical->IsVehicle() &&
	       (!physical->bHasHitWall ||
	        IsSlowAtFixedEntity(physical, B));
}

static bool
StopAtWall(CPhysical *physical, CColPoint &colpoint, float &impulse)
{
	float normalSpeed;

	normalSpeed = DotProduct(physical->m_vecMoveSpeed, colpoint.normal);
	if(normalSpeed < 0.0f){
		impulse = -normalSpeed * physical->m_fMass;
		physical->ApplyMoveForce(colpoint.normal * impulse);
		return true;
	}
	return false;
}

static void
PushOffWall(CPhysical *physical, CEntity *B, const CVector &vImpulse, CVector &moveSpeed)
{
	if(IsPushedHarderByWall(physical, B))
		moveSpeed += vImpulse * 1.2f * (1.0f/physical->m_fMass);
	else
		moveSpeed += vImpulse * (1.0f/physical->m_fMass);
}

bool
CPhysical::ApplyCollisionAlt(CEntity *B, CColPoint &colpoint, float &impulse, const SpeedsAfterHit &speeds)
{
	float normalSpeed;
	float e;
	CVector speed;
	CVector vImpulse;

	if(bPedPhysics){
		return StopAtWall(this, colpoint, impulse);
	}else{
		CVector pointpos = colpoint.point - GetPosition();
		speed = GetSpeed(pointpos);
		normalSpeed = DotProduct(speed, colpoint.normal);
		if(normalSpeed < 0.0f){
			e = GetBounceOffFixed(this);
			impulse = normalSpeed * e * GetMass(pointpos, colpoint.normal);

			// ApplyMoveForce
			vImpulse = colpoint.normal*impulse;
			PushOffWall(this, B, vImpulse, *speeds.moveSpeed);

			// ApplyTurnForce
			CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
			CVector turnimpulse = CrossProduct(pointpos-com, vImpulse);
			*speeds.turnSpeed += turnimpulse*(1.0f/m_fTurnMass);

			return true;
		}
	}
	return false;
}
