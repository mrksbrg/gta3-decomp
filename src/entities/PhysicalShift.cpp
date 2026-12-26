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

static bool
IsUntouchedObject(CObject *obj)
{
	return obj->ObjectCreatedBy != TEMP_OBJECT &&
		!obj->bHasBeenDamaged &&
		obj->GetIsStatic();
}

static bool
IsRcBanditInvolved(CPhysical *A, CPhysical *B)
{
	return A->GetModelIndex() == MI_RCBANDIT && B->IsVehicle() ||
		B->GetModelIndex() == MI_RCBANDIT && (A->IsPed() || A->IsVehicle());
}

static bool
CollidesAlready(CPhysical *A, CPhysical *B)
{
	return A->IsPed() && ((CPed*)A)->m_pCollidingEntity == B ||
	               B->IsPed() && ((CPed*)B)->m_pCollidingEntity == A;
}

static int
FindDeepestCollision(CColPoint *colpoints, int numCollisions)
{
	int j;
	int mostColliding;

	mostColliding = 0;
	for(j = 1; j < numCollisions; j++)
		if (colpoints[j].GetDepth() > colpoints[mostColliding].GetDepth())
			mostColliding = j;
	return mostColliding;
}

static bool
IsFallenStreetLightOn(CPhysical *A, CPhysical *B)
{
	return IsStreetLight(A->GetModelIndex()) &&
		(B->IsVehicle() || B->IsPed()) &&
		A->GetUp().z < 0.66f;
}

static bool
IsUnderFallenStreetLight(CPhysical *A, CPhysical *B)
{
	return (A->IsVehicle() || A->IsPed()) &&
		B->GetUp().z < 0.66f &&
		IsStreetLight(B->GetModelIndex());
}

static bool
IsPedAtWholeObject(CPhysical *A, CPhysical *B, CObject *Bobj)
{
	return A->IsPed() && B->IsObject() && B->GetIsStatic() && !Bobj->bHasBeenDamaged;
}

static bool
IsImmovable(CPhysical *B)
{
	return B->IsBuilding() ||
		B->IsObject() && B->bInfiniteMass;
}

static bool
CanAlwaysShift(CPhysical *A, CPhysical *B, CObject *Bobj)
{
	bool canshift;

	if(IsImmovable(B) ||
	   IsPedAtWholeObject(A, B, Bobj))
		canshift = true;
	else
		canshift = false;
	return canshift;
}

static void
ShiftByFactor(CVector &shift, CColPoint *colpoints, int numCollisions, float factor)
{
	int j;

	for(j = 0; j < numCollisions; j++)
		shift += colpoints[j].GetNormal() * colpoints[j].GetDepth() * factor / numCollisions;
}

static void
ShiftOutOfAll(CVector &shift, CColPoint *colpoints, int numCollisions)
{
	if(CWorld::bSecondShift)
		ShiftByFactor(shift, colpoints, numCollisions, 1.5f);
	else
		ShiftByFactor(shift, colpoints, numCollisions, 1.2f);
}

static bool
IsPushedDown(CPhysical *A, const CVector &dir)
{
	return dir.z < 0.0f && dir.z < A->GetForward().z && dir.z < A->GetRight().z;
}

static void
TurnDownwards(CPhysical *A, CVector &dir)
{
	dir.Normalise();
	if(IsPushedDown(A, dir))
		dir.z = Min(0.0f, Min(A->GetForward().z, A->GetRight().z));
}

static void
PushVehicleDown(CPhysical *A, CPhysical *B, CColPoint &colpoint, CVector &shift)
{
	CVector dir = A->GetPosition() - B->GetPosition();
	TurnDownwards(A, dir);
	shift += dir * colpoint.GetDepth() * 0.5f;
}

static void
PushPedOffBoat(CColPoint &colpoint, CVector &shift)
{
	CVector dir = colpoint.GetNormal();
	float f = Min(Abs(dir.z), 0.9f);
	dir.z = 0.0f;
	dir.Normalise();
	shift += dir * colpoint.GetDepth() / (1.0f - f);
}

static void
PushOffDeepest(CColPoint &colpoint, CVector &shift)
{
	if(CWorld::bSecondShift)
		shift += colpoint.GetNormal() * colpoint.GetDepth() * 0.4f;
	else
		shift += colpoint.GetNormal() * colpoint.GetDepth() * 0.2f;
}

static bool
IsPedOnBoat(CPhysical *A, CPhysical *B)
{
	return A->IsPed() && B->IsVehicle() && ((CVehicle*)B)->IsBoat();
}

static bool
LiesBelow(CPhysical *object, CPhysical *vehicle)
{
	CMatrix inv;
	CVector size = CModelInfo::GetColModel(object->GetModelIndex())->boundingBox.GetSize();
	size = object->GetMatrix() * size;
	return size.z < vehicle->GetPosition().z ||
		(Invert(vehicle->GetMatrix(), inv) * size).z < 0.0f;
}

static void
IgnoreVehicleAbove(CObject *Aobj, CPhysical *A, CPhysical *B, bool &skipShift)
{
	if(LiesBelow(A, B)){
		skipShift = true;
		Aobj->m_pCollidingEntity = B;
	}
}

static void
PassesThroughVehicle(CObject *Aobj, CPhysical *A, CPhysical *B, bool &skipShift)
{
	if(IsUntouchedObject(Aobj)){
		if(Aobj->m_pCollidingEntity == B)
			Aobj->m_pCollidingEntity = nil;
	}else if(Aobj->m_pCollidingEntity != B){
		IgnoreVehicleAbove(Aobj, A, B, skipShift);
	} else
		skipShift = true;
}

static bool
CannotShift(CPhysical *A, CPhysical *B, bool canshift)
{
	return B == A ||
		B->m_scanCode == CWorld::GetCurrentScanCode() ||
		!B->bUsesCollision ||
		(A->bHasHitWall && !canshift);
}

static void
IgnoreObjectBelow(CPhysical *object, CPhysical *vehicle, bool &skipShift)
{
	if(LiesBelow(object, vehicle))
		skipShift = true;
}

static void
PassesThroughObject(CObject *Bobj, CPhysical *A, CPhysical *B, bool &skipShift)
{
	if(IsUntouchedObject(Bobj)){
		if(Bobj->m_pCollidingEntity == A)
			Bobj->m_pCollidingEntity = nil;
	}else if(Bobj->m_pCollidingEntity != A){
		IgnoreObjectBelow(B, A, skipShift);
	} else
		skipShift = true;
}

static void
MoveAndHitBoat(CPhysical *physical, const CVector &shift, CEntity *boat, CColPoint *colpoints)
{
	physical->GetMatrix().Translate(shift);
	if(boat)
		physical->ProcessEntityCollision(boat, colpoints);
}

static void
CollideBoatWithPed(CPhysical *boat, CPhysical *ped, CColPoint *colpoints)
{
	if(boat->IsVehicle())
		boat->ProcessEntityCollision(ped, colpoints);
}

static bool
IsBodyPartOnPed(CPhysical *part, CPhysical *ped)
{
	return IsBodyPart(part->GetModelIndex()) && ped->IsPed();
}

static bool
IsPedOnBodyPart(CPhysical *ped, CPhysical *part)
{
	return ped->IsPed() && IsBodyPart(part->GetModelIndex());
}

static void
PassOtherThings(CPhysical *A, CPhysical *B, bool &skipShift)
{
	if(IsBodyPartOnPed(A, B))
		skipShift = true;
	else if(IsPedOnBodyPart(A, B))
		skipShift = true;
	else if(CollidesAlready(A, B))
		skipShift = true;
	else if(IsRcBanditInvolved(A, B))
		skipShift = true;
}

static void
DecideWhetherToSkip(CPhysical *A, CPhysical *B, bool &skipShift)
{
	if(B->IsBuilding())
		skipShift = false;
	else if(IsFallenStreetLightOn(A, B))
		skipShift = true;
	else if(IsUnderFallenStreetLight(A, B))
		skipShift = true;
	else if(A->IsObject() && B->IsVehicle()){
		CObject *Aobj = (CObject*)A;
		PassesThroughVehicle(Aobj, A, B, skipShift);
	}else if(B->IsObject() && A->IsVehicle()){
		CObject *Bobj = (CObject*)B;
		PassesThroughObject(Bobj, A, B, skipShift);
	}else
		PassOtherThings(A, B, skipShift);
}

// Two things that stand inside each other, and the point where they do so most
struct CollidingPair
{
	CPhysical *A;
	CPhysical *B;
	int mostColliding;
};

static void
ShiftApart(const CollidingPair &pair, CColPoint *colpoints, CVector &shift, CEntity *&boat)
{
	if(pair.A->IsVehicle() && pair.B->IsVehicle()){
		PushVehicleDown(pair.A, pair.B, colpoints[pair.mostColliding], shift);
	}else if(IsPedOnBoat(pair.A, pair.B)){
		PushPedOffBoat(colpoints[pair.mostColliding], shift);
		boat = pair.B;
	}else if(IsPedOnBoat(pair.B, pair.A)){
		CVector dir = colpoints[pair.mostColliding].GetNormal() * -1.0f;
		float f = Min(Abs(dir.z), 0.9f);
		dir.z = 0.0f;
		dir.Normalise();
		pair.B->GetMatrix().Translate(dir * colpoints[pair.mostColliding].GetDepth() / (1.0f - f));
		// BUG? how can that ever happen? A is a Ped
		CollideBoatWithPed(pair.B, pair.A, colpoints);
	}else{
		PushOffDeepest(colpoints[pair.mostColliding], shift);
	}
}

static bool
IsNotShifted(CPhysical *A, CPhysical *B, CVUVECTOR &center, float radius)
{
	CObject *Bobj;
	bool canshift;
	bool skipShift;

	Bobj = (CObject*)B;
	skipShift = false;

	canshift = CanAlwaysShift(A, B, Bobj);

	if(CannotShift(A, B, canshift) ||
	   !B->GetIsTouching(center, radius))
		return true;

	// This could perhaps be done a bit nicer

	DecideWhetherToSkip(A, B, skipShift);

	if(skipShift)
		return true;
	return false;
}

bool
CPhysical::ProcessShiftSectorList(CPtrList *lists)
{
	int i;
	CPtrList *list;
	CPtrNode *node;
	CPhysical *A, *B;
	CVUVECTOR center;
	float radius;

	int numCollisions;
	int mostColliding;
	CColPoint colpoints[MAX_COLLISION_POINTS];
	CVector shift = CVector(0.0f, 0.0f, 0.0f);
	bool doShift = false;
	CEntity *boat = nil;

	A = this;

	A->GetBoundCentre(center);
	radius = A->GetBoundRadius();
	for(i = 0; i <= ENTITYLIST_PEDS_OVERLAP; i++){
		list = &lists[i];
		for(node = list->first; node; node = node->next){
			B = (CPhysical*)node->item;
			if(IsNotShifted(A, B, center, radius))
				continue;


			B->m_scanCode = CWorld::GetCurrentScanCode();
			numCollisions = A->ProcessEntityCollision(B, colpoints);
			if(numCollisions <= 0)
				continue;

			mostColliding = FindDeepestCollision(colpoints, numCollisions);

			ShiftOutOfAll(shift, colpoints, numCollisions);

			ShiftApart({ A, B, mostColliding }, colpoints, shift, boat);


			doShift = true;
		}
	}

	if(!doShift)
		return false;
	MoveAndHitBoat(this, shift, boat, colpoints);
	return true;
}

static bool
ShiftOutOfSectors(CPhysical *A)
{
	CEntryInfoNode *node;

	bool hasshifted = false;
	for(node = A->m_entryInfoList.first; node; node = node->next)
		hasshifted |= A->ProcessShiftSectorList(node->sector->m_lists);
	return hasshifted;
}

static void
StartShift(CPhysical *physical)
{
	CWorld::AdvanceCurrentScanCode();

	if(physical->IsVehicle())
		physical->m_bIsVehicleBeingShifted = true;
}

static bool
GoesBackAfterShift(CPhysical *physical, const CMatrix &matrix)
{
	CEntryInfoNode *node;

	CWorld::AdvanceCurrentScanCode();
	for(node = physical->m_entryInfoList.first; node; node = node->next)
		if(physical->ProcessCollisionSectorList(node->sector->m_lists)){
			physical->GetMatrix() = matrix;
			return true;
		}
	return false;
}

static void
SetSafePosition(CPhysical *physical)
{
	physical->bIsStuck = false;
	physical->bIsInSafePosition = true;
}

void
CPhysical::ProcessShift(void)
{
	m_fDistanceTravelled = 0.0f;
	if(GetStatus() == STATUS_SIMPLE){
		SetSafePosition(this);
		RemoveAndAdd();
	}else{
		CMatrix matrix(GetMatrix());
		ApplyMoveSpeed();
		ApplyTurnSpeed();
		GetMatrix().Reorthogonalise();

		StartShift(this);

		bool hasshifted = ShiftOutOfSectors(this);
		m_bIsVehicleBeingShifted = false;
		if(hasshifted){
			if(GoesBackAfterShift(this, matrix))
				return;
		}
		SetSafePosition(this);
		m_fDistanceTravelled = (GetPosition() - matrix.GetPosition()).Magnitude();
		RemoveAndAdd();
	}
}
