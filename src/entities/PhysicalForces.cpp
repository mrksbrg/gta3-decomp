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

/*
 * Some quantities (german in parens):
 *
 * acceleration: distance/time^2: a
 * velocity: distance/time: v	(GTA: speed)
 * momentum (impuls): velocity*mass: p
 * impulse (kraftstoss): delta momentum, force*time: J
 *
 * angular equivalents:
 * velocity -> angular velocity	(GTA: turn speed)
 * momentum -> angular momentum (drehimpuls): L = r cross p
 * force -> torque (drehmoment): tau = r cross F
 * mass -> moment of inertia, angular mass (drehmoment, drehmasse): I = L/omega	(GTA: turn mass)
 */

CVector
CPhysical::GetSpeed(const CVector &r)
{
	return m_vecMoveSpeed + m_vecMoveFriction + CrossProduct(m_vecTurnFriction + m_vecTurnSpeed, r);
}

void
CPhysical::ApplyMoveSpeed(void)
{
	GetMatrix().Translate(m_vecMoveSpeed * CTimer::GetTimeStep());
}

void
CPhysical::ApplyTurnSpeed(void)
{
	// Move the coordinate axes by their speed
	// Note that this denormalizes the matrix
	CVector turnvec = m_vecTurnSpeed*CTimer::GetTimeStep();
	GetRight() += CrossProduct(turnvec, GetRight());
	GetForward() += CrossProduct(turnvec, GetForward());
	GetUp() += CrossProduct(turnvec, GetUp());
}

void
CPhysical::ApplyMoveForce(float jx, float jy, float jz)
{
	m_vecMoveSpeed += CVector(jx, jy, jz)*(1.0f/m_fMass);
}

void
CPhysical::ApplyTurnForce(float jx, float jy, float jz, float px, float py, float pz)
{
	CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
	CVector turnimpulse = CrossProduct(CVector(px, py, pz)-com, CVector(jx, jy, jz));
	m_vecTurnSpeed += turnimpulse*(1.0f/m_fTurnMass);
}

void
CPhysical::ApplyFrictionMoveForce(float jx, float jy, float jz)
{
	m_vecMoveFriction += CVector(jx, jy, jz)*(1.0f/m_fMass);
}

void
CPhysical::ApplyFrictionTurnForce(float jx, float jy, float jz, float px, float py, float pz)
{
	CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
	CVector turnimpulse = CrossProduct(CVector(px, py, pz)-com, CVector(jx, jy, jz));
	m_vecTurnFriction += turnimpulse*(1.0f/m_fTurnMass);
}

bool
CPhysical::ApplySpringCollision(float springConst, CVector &springDir, CVector &point, float springRatio, float bias)
{
	float compression = 1.0f - springRatio;
	if(compression > 0.0f){
		float step = Min(CTimer::GetTimeStep(), 3.0f);
		float impulse = -GRAVITY*m_fMass*step * springConst * compression * bias*2.0f;
		ApplyMoveForce(springDir*impulse);
		ApplyTurnForce(springDir*impulse, point);
	}
	return true;
}

// What exactly is speed?
bool
CPhysical::ApplySpringDampening(float damping, CVector &springDir, CVector &point, CVector &speed)
{
	float speedA = DotProduct(speed, springDir);
	float speedB = DotProduct(GetSpeed(point), springDir);
#ifdef FIX_BUGS
	if (speedB == 0.0f)
		return true;
#endif
	float step = Min(CTimer::GetTimeStep(), 3.0f);
	float impulse = -damping * (speedA + speedB)/2.0f * m_fMass * step * 0.53f;

	// what is this?
	float a = m_fTurnMass / ((point.MagnitudeSqr() + 1.0f) * 2.0f * m_fMass);
	a = Min(a, 1.0f);
	float b = Abs(impulse / (speedB * m_fMass));
	if(a < b)
		impulse *= a/b;

	ApplyMoveForce(springDir*impulse);
	ApplyTurnForce(springDir*impulse, point);
	return true;
}

void
CPhysical::ApplyGravity(void)
{
	if(bAffectedByGravity)
		m_vecMoveSpeed.z -= GRAVITY * CTimer::GetTimeStep();
}

void
CPhysical::ApplyFriction(void)
{
	m_vecMoveSpeed += m_vecMoveFriction;
	m_vecTurnSpeed += m_vecTurnFriction;
	m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
	m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
}

void
CPhysical::ApplyAirResistance(void)
{
	if(m_fAirResistance > 0.1f){
		float f = Pow(m_fAirResistance, CTimer::GetTimeStep());
		m_vecMoveSpeed *= f;
		m_vecTurnSpeed *= f;
	}else{
		float f = Pow(1.0f/Abs(m_fAirResistance*0.5f*m_vecMoveSpeed.MagnitudeSqr() + 1.0f), CTimer::GetTimeStep());
		m_vecMoveSpeed *= f;
		m_vecTurnSpeed *= 0.99f;
	}
}

static void
LimitImpulses(float &impulseA, float &impulseB, const float &impulseLimit)
{
	if(impulseA < -impulseLimit) impulseA = -impulseLimit;
	if(impulseB > impulseLimit) impulseB = impulseLimit;
}

static void
SetFrictionDirection(CVector &frictionDir, const CVector &vOtherSpeed, float fOtherSpeed)
{
#ifdef FIX_BUGS // division by 0
	frictionDir = vOtherSpeed;
	frictionDir.Normalise();
#else
	frictionDir = vOtherSpeed * (1.0f/fOtherSpeed);
#endif
}

// How fast two things slide past each other, how fast both would go together, and how heavy they are
struct SlidingPair
{
	float fOtherSpeedA;
	float fOtherSpeedB;
	float speedSum;
	float massA;
	float massB;
};

static void
FindFrictionImpulses(const SlidingPair &pair, float adhesiveLimit, float &impulseA, float &impulseB)
{
	impulseA = (pair.speedSum - pair.fOtherSpeedA) * pair.massA;
	impulseB = (pair.speedSum - pair.fOtherSpeedB) * pair.massB;
	float impulseLimit = adhesiveLimit*CTimer::GetTimeStep();
	LimitImpulses(impulseA, impulseB, impulseLimit);
}

static bool
ApplyFrictionOfPedOnObject(CPhysical *A, CPhysical *B, float adhesiveLimit, CColPoint &colpoint)
{
	CVector speedB;
	float normalSpeedA, normalSpeedB;
	CVector vOtherSpeedA, vOtherSpeedB;
	float fOtherSpeedA, fOtherSpeedB;
	float speedSum;
	CVector frictionDir;
	float impulseA, impulseB;

	CVector pointposB = colpoint.point - B->GetPosition();
	speedB = B->GetSpeed(pointposB);

	normalSpeedA = DotProduct(A->m_vecMoveSpeed, colpoint.normal);
	normalSpeedB = DotProduct(speedB, colpoint.normal);
	vOtherSpeedA = A->m_vecMoveSpeed - colpoint.normal*normalSpeedA;
	vOtherSpeedB = speedB - colpoint.normal*normalSpeedB;

	fOtherSpeedA = vOtherSpeedA.Magnitude();
	fOtherSpeedB = vOtherSpeedB.Magnitude();

	SetFrictionDirection(frictionDir, vOtherSpeedA, fOtherSpeedA);
	float massB = B->GetMass(pointposB, frictionDir);
	speedSum = (massB*fOtherSpeedB + A->m_fMass*fOtherSpeedA)/(massB + A->m_fMass);
	if(fOtherSpeedA > speedSum){
		FindFrictionImpulses({ fOtherSpeedA, fOtherSpeedB, speedSum, A->m_fMass, massB }, adhesiveLimit, impulseA, impulseB);
		A->ApplyFrictionMoveForce(frictionDir*impulseA);
		B->ApplyFrictionMoveForce(frictionDir*impulseB);
		B->ApplyFrictionTurnForce(frictionDir*impulseB, pointposB);
		return true;
	}
	return false;
}

static bool
ApplyFrictionBetweenObjects(CPhysical *A, CPhysical *B, float adhesiveLimit, CColPoint &colpoint)
{
	CVector speedA, speedB;
	float normalSpeedA, normalSpeedB;
	CVector vOtherSpeedA, vOtherSpeedB;
	float fOtherSpeedA, fOtherSpeedB;
	float speedSum;
	CVector frictionDir;
	float impulseA, impulseB;

	CVector pointposA = colpoint.point - A->GetPosition();
	CVector pointposB = colpoint.point - B->GetPosition();
	speedA = A->GetSpeed(pointposA);
	speedB = B->GetSpeed(pointposB);

	normalSpeedA = DotProduct(speedA, colpoint.normal);
	normalSpeedB = DotProduct(speedB, colpoint.normal);
	vOtherSpeedA = speedA - colpoint.normal*normalSpeedA;
	vOtherSpeedB = speedB - colpoint.normal*normalSpeedB;

	fOtherSpeedA = vOtherSpeedA.Magnitude();
	fOtherSpeedB = vOtherSpeedB.Magnitude();

	SetFrictionDirection(frictionDir, vOtherSpeedA, fOtherSpeedA);
	float massA = A->GetMass(pointposA, frictionDir);
	float massB = B->GetMass(pointposB, frictionDir);
	speedSum = (massB*fOtherSpeedB + massA*fOtherSpeedA)/(massB + massA);
	if(fOtherSpeedA > speedSum){
		FindFrictionImpulses({ fOtherSpeedA, fOtherSpeedB, speedSum, massA, massB }, adhesiveLimit, impulseA, impulseB);
		A->ApplyFrictionMoveForce(frictionDir*impulseA);
		A->ApplyFrictionTurnForce(frictionDir*impulseA, pointposA);
		B->ApplyFrictionMoveForce(frictionDir*impulseB);
		B->ApplyFrictionTurnForce(frictionDir*impulseB, pointposB);
		return true;
	}
	return false;
}

static bool
ApplyFrictionBetweenPeds(CPhysical *A, CPhysical *B, float adhesiveLimit, CColPoint &colpoint)
{
	float normalSpeedA, normalSpeedB;
	CVector vOtherSpeedA, vOtherSpeedB;
	float fOtherSpeedA, fOtherSpeedB;
	float speedSum;
	CVector frictionDir;
	float impulseA, impulseB;
	float impulseLimit;

	normalSpeedA = DotProduct(A->m_vecMoveSpeed, colpoint.normal);
	normalSpeedB = DotProduct(B->m_vecMoveSpeed, colpoint.normal);
	vOtherSpeedA = A->m_vecMoveSpeed - colpoint.normal*normalSpeedA;
	vOtherSpeedB = B->m_vecMoveSpeed - colpoint.normal*normalSpeedB;

	fOtherSpeedA = vOtherSpeedA.Magnitude();
	fOtherSpeedB = vOtherSpeedB.Magnitude();

	SetFrictionDirection(frictionDir, vOtherSpeedA, fOtherSpeedA);

	speedSum = (B->m_fMass*fOtherSpeedB + A->m_fMass*fOtherSpeedA)/(B->m_fMass + A->m_fMass);
	if(fOtherSpeedA > speedSum){
		impulseA = (speedSum - fOtherSpeedA) * A->m_fMass;
		impulseB = (speedSum - fOtherSpeedB) * B->m_fMass;
		impulseLimit = adhesiveLimit*CTimer::GetTimeStep();
		if(impulseA < -impulseLimit) impulseA = -impulseLimit;
#ifdef FIX_BUGS
		if(impulseB > impulseLimit) impulseB = impulseLimit;
#else
		if(impulseA < -impulseLimit) impulseA = -impulseLimit; // duplicate
#endif
		A->ApplyFrictionMoveForce(frictionDir*impulseA);
		B->ApplyFrictionMoveForce(frictionDir*impulseB);
		return true;
	}
	return false;
}

bool
CPhysical::ApplyFriction(CPhysical *B, float adhesiveLimit, CColPoint &colpoint)
{
	CVector speedA, speedB;
	float normalSpeedA, normalSpeedB;
	CVector vOtherSpeedA, vOtherSpeedB;
	float fOtherSpeedA, fOtherSpeedB;
	float speedSum;
	CVector frictionDir;
	float impulseA, impulseB;
	CPhysical *A = this;

	if(A->bPedPhysics && B->bPedPhysics){
		if(ApplyFrictionBetweenPeds(A, B, adhesiveLimit, colpoint))
			return true;
	}else if(A->bPedPhysics){
		if(B->IsVehicle())
			return false;
		if(ApplyFrictionOfPedOnObject(A, B, adhesiveLimit, colpoint))
			return true;
	}else if(B->bPedPhysics){
		if(A->IsVehicle())
			return false;
		CVector pointposA = colpoint.point - A->GetPosition();
		speedA = A->GetSpeed(pointposA);

		normalSpeedA = DotProduct(speedA, colpoint.normal);
		normalSpeedB = DotProduct(B->m_vecMoveSpeed, colpoint.normal);
		vOtherSpeedA = speedA - colpoint.normal*normalSpeedA;
		vOtherSpeedB = B->m_vecMoveSpeed - colpoint.normal*normalSpeedB;

		fOtherSpeedA = vOtherSpeedA.Magnitude();
		fOtherSpeedB = vOtherSpeedB.Magnitude();

		SetFrictionDirection(frictionDir, vOtherSpeedA, fOtherSpeedA);
		float massA = A->GetMass(pointposA, frictionDir);
		speedSum = (B->m_fMass*fOtherSpeedB + massA*fOtherSpeedA)/(B->m_fMass + massA);
		if(fOtherSpeedA > speedSum){
			FindFrictionImpulses({ fOtherSpeedA, fOtherSpeedB, speedSum, massA, B->m_fMass }, adhesiveLimit, impulseA, impulseB);
			A->ApplyFrictionMoveForce(frictionDir*impulseA);
			A->ApplyFrictionTurnForce(frictionDir*impulseA, pointposA);
			B->ApplyFrictionMoveForce(frictionDir*impulseB);
			return true;
		}
	}else{
		if(ApplyFrictionBetweenObjects(A, B, adhesiveLimit, colpoint))
			return true;
	}
	return false;
}

static bool
MakesSparks(CColPoint &colpoint, float fOtherSpeed)
{
	return fOtherSpeed > 0.1f &&
		colpoint.surfaceB != SURFACE_GRASS && colpoint.surfaceB != SURFACE_MUD_DRY &&
		CSurfaceTable::GetAdhesionGroup(colpoint.surfaceA) == ADHESIVE_HARD;
}

static void
AddFrictionSparks(CColPoint &colpoint, float fOtherSpeed, const CVector &frictionDir)
{
	if(MakesSparks(colpoint, fOtherSpeed)){
		CVector v = frictionDir * fOtherSpeed * 0.25f;
		for(int i = 0; i < 4; i++)
			CParticle::AddParticle(PARTICLE_SPARK_SMALL, colpoint.point, v);
	}
}

static bool
ApplyFrictionToPed(CPhysical *A, float adhesiveLimit, CColPoint &colpoint)
{
	float normalSpeed;
	CVector vOtherSpeed;
	float fOtherSpeed;
	CVector frictionDir;
	float fImpulse;
	float impulseLimit;

	normalSpeed = DotProduct(A->m_vecMoveSpeed, colpoint.normal);
	vOtherSpeed = A->m_vecMoveSpeed - colpoint.normal*normalSpeed;

	fOtherSpeed = vOtherSpeed.Magnitude();
	if(fOtherSpeed > 0.0f){
#ifdef FIX_BUGS // division by 0
		frictionDir = vOtherSpeed;
		frictionDir.Normalise();
#else
		frictionDir = vOtherSpeed * (1.0f/fOtherSpeed);
#endif
		// not really impulse but speed
		// maybe use A->ApplyFrictionMoveForce instead?
		fImpulse = -fOtherSpeed;
		impulseLimit = adhesiveLimit*CTimer::GetTimeStep() / A->m_fMass;
		if(fImpulse < -impulseLimit) fImpulse = -impulseLimit;
		CVector vImpulse = frictionDir*fImpulse;
		A->m_vecMoveFriction += CVector(vImpulse.x, vImpulse.y, 0.0f);
		return true;
	}
	return false;
}

static bool
ApplyFrictionToObject(CPhysical *A, float adhesiveLimit, CColPoint &colpoint)
{
	CVector speed;
	float normalSpeed;
	CVector vOtherSpeed;
	float fOtherSpeed;
	CVector frictionDir;
	float fImpulse;
	float impulseLimit;

	CVector pointpos = colpoint.point - A->GetPosition();
	speed = A->GetSpeed(pointpos);
	normalSpeed = DotProduct(speed, colpoint.normal);
	vOtherSpeed = speed - colpoint.normal*normalSpeed;

	fOtherSpeed = vOtherSpeed.Magnitude();
	if(fOtherSpeed > 0.0f){
#ifdef FIX_BUGS // division by 0
		frictionDir = vOtherSpeed;
		frictionDir.Normalise();
#else
		frictionDir = vOtherSpeed * (1.0f/fOtherSpeed);
#endif
		fImpulse = -fOtherSpeed * A->m_fMass;
		impulseLimit = adhesiveLimit*CTimer::GetTimeStep() * 1.5;
		if(fImpulse < -impulseLimit) fImpulse = -impulseLimit;
		A->ApplyFrictionMoveForce(frictionDir*fImpulse);
		A->ApplyFrictionTurnForce(frictionDir*fImpulse, pointpos);

		AddFrictionSparks(colpoint, fOtherSpeed, frictionDir);
		return true;
	}
	return false;
}

bool
CPhysical::ApplyFriction(float adhesiveLimit, CColPoint &colpoint)
{
	if(bPedPhysics){
		if(ApplyFrictionToPed(this, adhesiveLimit, colpoint))
			return true;
	}else{
		if(ApplyFrictionToObject(this, adhesiveLimit, colpoint))
			return true;
	}
	return false;
}
