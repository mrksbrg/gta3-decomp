#include "common.h"
#include "Ped.h"
#include "Object.h"
#include "DMAudio.h"
#include "Bike.h"
#include "AudioCollision.h"
#include "PhysicalMovable.h"

static bool
IsPedHitByVehicle(CPhysical *A, CPhysical *B, CPed *Bped)
{
	return B->IsPed() && A->IsVehicle() &&
		(!Bped->IsPlayer() || B->bHasHitWall && A->m_vecMoveSpeed.MagnitudeSqr() > SQR(0.05f));
}

static bool
IsPedHitByTrain(CPhysical *A, CPhysical *B, CPed *Aped)
{
	return B->GetModelIndex() == MI_TRAIN && A->IsPed() &&
		(!Aped->IsPlayer() || A->bHasHitWall);
}

static bool
IsObjectHitByVehicle(CPhysical *A, CPhysical *B)
{
	return B->IsObject() && B->bUsesCollision && A->IsVehicle();
}

static void
DamageObjectHitHard(CObject *object, float maxImpulse)
{
	if(object->m_nCollisionDamageEffect && maxImpulse > 20.0f)
		object->ObjectDamage(maxImpulse);
}

static void
RestoreFriction(CPhysical *physical, const CVector &moveFriction, const CVector &turnFriction)
{
	if(!physical->bHasContacted){
		physical->bHasContacted = true;
		physical->m_vecMoveFriction = moveFriction;
		physical->m_vecTurnFriction = turnFriction;
	}
}

static void
RubTogether(CPhysical *A, CPhysical *B, CColPoint &colPoint, int numCollisions)
{
	if(A->ApplyFriction(B, CSurfaceTable::GetAdhesiveLimit(colPoint)/numCollisions, colPoint)){
		A->bHasContacted = true;
		B->bHasContacted = true;
	}
}

static void
StopFriction(CPhysical *physical)
{
	physical->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
	physical->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
	physical->bHasContacted = false;
}

static void
KeepHardestHit(float impulseA, float impulseB, float &maxImpulseA, float &maxImpulseB)
{
	if(impulseA > maxImpulseA) maxImpulseA = impulseA;
	if(impulseB > maxImpulseB) maxImpulseB = impulseB;
}

static void
ReportCollisionSound(CPhysical *A, CPhysical *B, CColPoint &colpoint, float impulseA)
{
	float turnSpeedDiff = (B->m_vecTurnSpeed - A->m_vecTurnSpeed).MagnitudeSqr();
	float moveSpeedDiff = (B->m_vecMoveSpeed - A->m_vecMoveSpeed).MagnitudeSqr();

	DMAudio.ReportCollision(A, B, { colpoint.surfaceA, colpoint.surfaceB, impulseA, Max(turnSpeedDiff, moveSpeedDiff) });
}

static void
RecordDamageToFirst(CPhysical *A, CPhysical *B, const CColPoint &colpoint, float impulseA)
{
	if(impulseA > A->m_fDamageImpulse)
		A->SetDamagedPieceRecord(colpoint.pieceA, impulseA, B, colpoint.normal);
}

static void
RecordDamageToSecond(CPhysical *A, CPhysical *B, const CColPoint &colpoint, float impulseB)
{
	if(impulseB > B->m_fDamageImpulse)
		B->SetDamagedPieceRecord(colpoint.pieceB, impulseB, A, colpoint.normal);
}

static void
HurtByHit(CPhysical *A, CPhysical *B, float maxImpulseA, float maxImpulseB)
{
	CObject *Aobj = (CObject*)A;
	CObject *Bobj = (CObject*)B;
	CPed *Aped = (CPed*)A;
	CPed *Bped = (CPed*)B;

	if(IsPedHitByVehicle(A, B, Bped))
		Bped->KillPedWithCar((CVehicle*)A, maxImpulseB);
	else if(IsPedHitByTrain(A, B, Aped))
		Aped->KillPedWithCar((CVehicle*)B, maxImpulseA*2.0f);
	else if(IsObjectHitByVehicle(A, B)){
		// BUG? not impulseA?
		DamageObjectHitHard(Bobj, maxImpulseB);
	}else if(IsObjectHitByVehicle(B, A)){
		DamageObjectHitHard(Aobj, maxImpulseB);
	}
}

// Where two things touch
struct PointsOfContact
{
	CColPoint *aColPoints;
	int numCollisions;
};

// Where to put how hard they hit each other, now and at most
struct ImpulsesOfContact
{
	float *impulseA;
	float *impulseB;
	float *maxImpulseA;
	float *maxImpulseB;
};

static void
RubAtEveryPoint(CPhysical *A, CPhysical *B, const PointsOfContact &points, const ImpulsesOfContact &impulses)
{
	for(int i = 0; i < points.numCollisions; i++){
		if(!A->ApplyCollision(B, points.aColPoints[i], *impulses.impulseA, *impulses.impulseB))
			continue;

		KeepHardestHit(*impulses.impulseA, *impulses.impulseB, *impulses.maxImpulseA, *impulses.maxImpulseB);

		RecordDamageToFirst(A, B, points.aColPoints[i], *impulses.impulseA);

		RecordDamageToSecond(A, B, points.aColPoints[i], *impulses.impulseB);

		ReportCollisionSound(A, B, points.aColPoints[i], *impulses.impulseA);

		RubTogether(A, B, points.aColPoints[i], points.numCollisions);
	}
}

void
CollideWithMovable(CPhysical *A, CPhysical *B, const ContactWithMovable &contact)
{
	float maxImpulseA = 0.0f;
	float maxImpulseB = 0.0f;
	if(A->bHasContacted && B->bHasContacted){
		for(int i = 0; i < contact.numCollisions; i++){
			if(!A->ApplyCollision(B, contact.aColPoints[i], *contact.impulseA, *contact.impulseB))
				continue;

			KeepHardestHit(*contact.impulseA, *contact.impulseB, maxImpulseA, maxImpulseB);

			RecordDamageToFirst(A, B, contact.aColPoints[i], *contact.impulseA);

			RecordDamageToSecond(A, B, contact.aColPoints[i], *contact.impulseB);

			ReportCollisionSound(A, B, contact.aColPoints[i], *contact.impulseA);
		}
	}else if(A->bHasContacted){
		CVector savedMoveFriction = A->m_vecMoveFriction;
		CVector savedTurnFriction = A->m_vecTurnFriction;
		StopFriction(A);

		RubAtEveryPoint(A, B, { contact.aColPoints, contact.numCollisions }, { &*contact.impulseA, &*contact.impulseB, &maxImpulseA, &maxImpulseB });

		RestoreFriction(A, savedMoveFriction, savedTurnFriction);
	}else if(B->bHasContacted){
		CVector savedMoveFriction = B->m_vecMoveFriction;
		CVector savedTurnFriction = B->m_vecTurnFriction;
		StopFriction(B);

		RubAtEveryPoint(A, B, { contact.aColPoints, contact.numCollisions }, { &*contact.impulseA, &*contact.impulseB, &maxImpulseA, &maxImpulseB });

		RestoreFriction(B, savedMoveFriction, savedTurnFriction);
	}else{
		RubAtEveryPoint(A, B, { contact.aColPoints, contact.numCollisions }, { &*contact.impulseA, &*contact.impulseB, &maxImpulseA, &maxImpulseB });
	}

	HurtByHit(A, B, maxImpulseA, maxImpulseB);
}
