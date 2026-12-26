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
#include "AudioCollision.h"

static bool
CanCollideWith(CPhysical *A, CPhysical *B, CVUVECTOR &center, float radius)
{
	return B != A && B->m_scanCode != CWorld::GetCurrentScanCode() && B->bUsesCollision && B->GetIsTouching(center, radius);
}

static CPtrList*
FindList(CPtrList *lists, int listtype)
{
	CPtrList *list;
	switch(listtype){
	case 0:	list = &lists[ENTITYLIST_VEHICLES]; break;
	case 1:	list = &lists[ENTITYLIST_VEHICLES_OVERLAP]; break;
	case 2:	list = &lists[ENTITYLIST_OBJECTS]; break;
	case 3:	list = &lists[ENTITYLIST_OBJECTS_OVERLAP]; break;
	}
	return list;
}

static void
SwitchToRealPhysics(CPhysical *B)
{
	if(B->GetStatus() == STATUS_SIMPLE){
		B->SetStatus(STATUS_PHYSICS);
		if(B->IsVehicle())
			CCarCtrl::SwitchVehicleToRealPhysics((CVehicle*)B);
	}
}

// How hard two things push each other in a collision
struct CollisionImpulses
{
	float A;
	float B;
};

static void
RecordDamageOfHit(CPhysical *A, CPhysical *B, CColPoint &point, const CollisionImpulses &impulses)
{
	if(impulses.A > A->m_fDamageImpulse)
		A->SetDamagedPieceRecord(point.pieceA, impulses.A, B, point.normal);

	if(impulses.B > B->m_fDamageImpulse)
		B->SetDamagedPieceRecord(point.pieceB, impulses.B, A, point.normal);

	float turnSpeedDiff = (B->m_vecTurnSpeed - A->m_vecTurnSpeed).MagnitudeSqr();
	float moveSpeedDiff = (B->m_vecMoveSpeed - A->m_vecMoveSpeed).MagnitudeSqr();

	DMAudio.ReportCollision(A, B, { point.surfaceA, point.surfaceB, impulses.A, Max(turnSpeedDiff, moveSpeedDiff) });
}

static void
BumpWithoutFriction(CPhysical *A, CPhysical *B, CColPoint *aColPoints, int numCollisions)
{
	int i;
	float impulseA = -1.0f;
	float impulseB = -1.0f;

	for(i = 0; i < numCollisions; i++){
		if(!A->ApplyCollision(B, aColPoints[i], impulseA, impulseB))
			continue;

		RecordDamageOfHit(A, B, aColPoints[i], { impulseA, impulseB });
	}
}

static void
KeepOldContact(CPhysical *physical, const CVector &savedMoveFriction, const CVector &savedTurnFriction)
{
	if(!physical->bHasContacted){
		physical->bHasContacted = true;
		physical->m_vecMoveFriction = savedMoveFriction;
		physical->m_vecTurnFriction = savedTurnFriction;
	}
}

static void
CollideAndRub(CPhysical *A, CPhysical *B, CColPoint *aColPoints, int numCollisions)
{
	int i;
	float impulseA = -1.0f;
	float impulseB = -1.0f;

	for(i = 0; i < numCollisions; i++){
		if(!A->ApplyCollision(B, aColPoints[i], impulseA, impulseB))
			continue;

		RecordDamageOfHit(A, B, aColPoints[i], { impulseA, impulseB });

		if(A->ApplyFriction(B, CSurfaceTable::GetAdhesiveLimit(aColPoints[i])/numCollisions, aColPoints[i])){
			A->bHasContacted = true;
			B->bHasContacted = true;
		}
	}
}

static void
BumpAndRub(CPhysical *A, CPhysical *B, CColPoint *aColPoints, int numCollisions)
{
	if(A->bHasContacted && B->bHasContacted){
		BumpWithoutFriction(A, B, aColPoints, numCollisions);
	}else if(A->bHasContacted){
		CVector savedMoveFriction = A->m_vecMoveFriction;
		CVector savedTurnFriction = A->m_vecTurnFriction;
		A->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
		A->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
		A->bHasContacted = false;

		CollideAndRub(A, B, aColPoints, numCollisions);

		KeepOldContact(A, savedMoveFriction, savedTurnFriction);
	}else if(B->bHasContacted){
		CVector savedMoveFriction = B->m_vecMoveFriction;
		CVector savedTurnFriction = B->m_vecTurnFriction;
		B->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
		B->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
		B->bHasContacted = false;

		CollideAndRub(A, B, aColPoints, numCollisions);

		KeepOldContact(B, savedMoveFriction, savedTurnFriction);
	}else{
		CollideAndRub(A, B, aColPoints, numCollisions);
	}
}

bool
CPhysical::ProcessCollisionSectorList_SimpleCar(CPtrList *lists)
{
	static CColPoint aColPoints[MAX_COLLISION_POINTS];
	float radius;
	CVUVECTOR center;
	int listtype;
	CPhysical *A, *B;
	int numCollisions;

	A = (CPhysical*)this;

	radius = A->GetBoundRadius();
	A->GetBoundCentre(center);

	for(listtype = 3; listtype >= 0; listtype--){
		// Go through vehicles and objects
		CPtrList *list;
		list = FindList(lists, listtype);

		// Find first collision in list
		CPtrNode *listnode;
		for(listnode = list->first; listnode; listnode = listnode->next){
			B = (CPhysical*)listnode->item;
			if(!CanCollideWith(A, B, center, radius))
				continue;

			B->m_scanCode = CWorld::GetCurrentScanCode();
			numCollisions = A->ProcessEntityCollision(B, aColPoints);
			if(numCollisions > 0)
				goto collision;
		}
	}
	// no collision
	return false;

collision:

	BumpAndRub(A, B, aColPoints, numCollisions);


	SwitchToRealPhysics(B);

	return true;
}

bool
CPhysical::CheckCollision_SimpleCar(void)
{
	CEntryInfoNode *node;

	bCollisionProcessed = false;
	CWorld::AdvanceCurrentScanCode();
	for(node = m_entryInfoList.first; node; node = node->next)
		if(ProcessCollisionSectorList_SimpleCar(node->sector->m_lists))
			return true;
	return false;
}
