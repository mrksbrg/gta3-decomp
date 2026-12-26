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
IsPlayer(CPhysical *physical, CPed *ped)
{
	return physical->GetStatus() == STATUS_PLAYER ||
		physical->IsPed() && ped->IsPlayer();
}

static void
ScaleVehicleAdhesion(CPhysical *A, float impulseA, float &adhesion)
{
	if(A->GetStatus() == STATUS_WRECKED)
		adhesion *= 3.0f;
	else if(A->GetUp().z > 0.3f)
		adhesion = 0.0f;
	else
		adhesion *= Min(5.0f, 0.03f*impulseA + 1.0f);
}

static float
ScaleAdhesion(CPhysical *A, CColPoint &colpoint, float impulseA, float adhesion)
{
	if(A->GetModelIndex() == MI_RCBANDIT)
		adhesion *= 0.2f;
	else if(IsBoatModel(A->GetModelIndex())){
		if(colpoint.normal.z > 0.6f){
			if(CSurfaceTable::GetAdhesionGroup(colpoint.surfaceB) == ADHESIVE_LOOSE)
				adhesion *= 3.0f;
		}else
			adhesion = 0.0f;
	}else if(A->IsVehicle()){
		ScaleVehicleAdhesion(A, impulseA, adhesion);
	}

	return adhesion;
}

static bool
IsVehicleLyingOnRoof(CPhysical *A)
{
	return A->IsVehicle() && A->GetUp().z < -0.6f &&
		Abs(A->m_vecMoveSpeed.x) < 0.05f &&
		Abs(A->m_vecMoveSpeed.y) < 0.05f;
}

static bool
IsTouchedObject(CObject *obj)
{
	return obj->ObjectCreatedBy == TEMP_OBJECT ||
		obj->bHasBeenDamaged ||
		!obj->GetIsStatic();
}

static bool
IsFastPlayerCar(CPhysical *A)
{
	return !CWorld::bNoMoreCollisionTorque &&
		A->GetStatus() == STATUS_PLAYER && A->IsVehicle() &&
		Abs(A->m_vecMoveSpeed.x) > 0.2f &&
		Abs(A->m_vecMoveSpeed.y) > 0.2f;
}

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
IsStreetLightHit(CPhysical *A, CPhysical *B)
{
	return IsStreetLight(A->GetModelIndex()) &&
		(B->IsVehicle() || B->IsPed());
}

static bool
IsImmovable(CPhysical *B, bool altcollision)
{
	return B->IsBuilding() || B->bIsStuck || B->bInfiniteMass || altcollision;
}

static bool
CannotCollide(CPhysical *A, CPhysical *B)
{
	return B == A ||
		B->m_scanCode == CWorld::GetCurrentScanCode() ||
		!B->bUsesCollision;
}

static bool
IsPedAtUprootableObject(CPhysical *A, CPhysical *B, CObject *Bobj)
{
	return A->IsPed() && B->IsObject() && Bobj->m_fUprootLimit > 0.0f;
}

static bool
IsObjectHitByVehicle(CPhysical *A, CPhysical *B)
{
	return B->IsObject() && B->bUsesCollision && A->IsVehicle();
}

static void
SkipObjectUnderOrBehindCar(CPhysical *A, CPhysical *B, CObject *Aobj, bool &skipCollision)
{
	if(Aobj->m_pCollidingEntity == B)
		skipCollision = true;
	else{
		CMatrix inv;
		CVector size = CModelInfo::GetColModel(A->GetModelIndex())->boundingBox.GetSize();
		size = A->GetMatrix() * size;
		if(size.z < B->GetPosition().z ||
		   (Invert(B->GetMatrix(), inv) * size).z < 0.0f){
			skipCollision = true;
			Aobj->m_pCollidingEntity = B;
		}
	}
}

static void
DamageObjectHitHard(CObject *object, float maxImpulse)
{
	if(object->m_nCollisionDamageEffect && maxImpulse > 20.0f)
		object->ObjectDamage(maxImpulse);
}

static void
WeakenOnRoof(CPhysical *physical, float &impulse)
{
	if(IsVehicleLyingOnRoof(physical))
		impulse *= 0.1f;
}

static void
LeaveSimplePhysics(CPhysical *B)
{
	if(B->GetStatus() == STATUS_SIMPLE){
		B->SetStatus(STATUS_PHYSICS);
		if(B->IsVehicle())
			CCarCtrl::SwitchVehicleToRealPhysics((CVehicle*)B);
	}
}

static void
SkipOtherObjectUnderOrBehindCar(CPhysical *A, CPhysical *B, bool &skipCollision)
{
	CMatrix inv;
	CVector size = CModelInfo::GetColModel(B->GetModelIndex())->boundingBox.GetSize();
	size = B->GetMatrix() * size;
	if(size.z < A->GetPosition().z ||
	   (Invert(A->GetMatrix(), inv) * size).z < 0.0f){
		skipCollision = true;
	}
}

static void
SkipObjectAtVehicle(CPhysical *A, CPhysical *B, CObject *Bobj, bool &skipCollision)
{
	if(B->GetModelIndex() == MI_CAR_BUMPER || B->GetModelIndex() == MI_FILES)
		skipCollision = true;
	else if(IsTouchedObject(Bobj)){
		if(Bobj->m_pCollidingEntity == A)
			skipCollision = true;
		else{
			SkipOtherObjectUnderOrBehindCar(A, B, skipCollision);
		}
	}
}

static void
SkipVehicleAtObject(CPhysical *A, CPhysical *B, CObject *Aobj, bool &skipCollision)
{
	if(A->GetModelIndex() == MI_CAR_BUMPER || A->GetModelIndex() == MI_FILES)
		skipCollision = true;
	else if(IsTouchedObject(Aobj)){
		SkipObjectUnderOrBehindCar(A, B, Aobj, skipCollision);
	}
}

static void
SlowFastPlayerCar(CPhysical *A, const CVector &moveSpeed, const CVector &turnSpeed, int numCollisions)
{
	if(IsFastPlayerCar(A)){
		A->m_vecMoveFriction.x += moveSpeed.x * -0.3f / numCollisions;
		A->m_vecMoveFriction.y += moveSpeed.y * -0.3f / numCollisions;
		A->m_vecTurnFriction += turnSpeed * -0.3f / numCollisions;
	}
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

static bool
IsPedAtBodyPart(CPhysical *A, CPhysical *B)
{
	return A->IsPed() && IsBodyPart(B->GetModelIndex());
}

static bool
IsBodyPartAtPed(CPhysical *A, CPhysical *B)
{
	return IsBodyPart(A->GetModelIndex()) && B->IsPed();
}

static bool
IsPedInside(CPhysical *A, CPhysical *B, CPed *Aped)
{
	return A->IsPed() && Aped->m_pCollidingEntity == B;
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

static bool
IsTouchingRcBandit(CPhysical *A, CPhysical *B)
{
	return A->GetModelIndex() == MI_RCBANDIT && (B->IsPed() || B->IsVehicle()) ||
		B->GetModelIndex() == MI_RCBANDIT && (A->IsPed() || A->IsVehicle());
}

static bool
IsPassingFallenStreetLight(CPhysical *A, CPhysical *B)
{
	return (A->IsVehicle() || A->IsPed()) &&
		B->GetUp().z < 0.66f &&
		IsStreetLight(B->GetModelIndex());
}

static void
ForgetCollidingEntity(CPhysical *A, CPhysical *B)
{
	CObject *Aobj = (CObject*)A;
	CObject *Bobj = (CObject*)B;
	CPed *Aped = (CPed*)A;
	CPed *Bped = (CPed*)B;

	if(A->IsObject() && Aobj->m_pCollidingEntity == B)
		Aobj->m_pCollidingEntity = nil;
	else if(B->IsObject() && Bobj->m_pCollidingEntity == A)
		Bobj->m_pCollidingEntity = nil;
	else if(IsPedInside(A, B, Aped))
		Aped->m_pCollidingEntity = nil;
	else if(B->IsPed() && Bped->m_pCollidingEntity == A)
		Bped->m_pCollidingEntity = nil;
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
RubAgainstFixed(CPhysical *A, CColPoint &colpoint, float impulseA, int numCollisions)
{
	float adhesion = CSurfaceTable::GetAdhesiveLimit(colpoint) / numCollisions;

	adhesion = ScaleAdhesion(A, colpoint, impulseA, adhesion);

	if(A->ApplyFriction(adhesion, colpoint))
		A->bHasContacted = true;
}

static bool
IsFallenStreetLightHit(CPhysical *A, CPhysical *B)
{
	return IsStreetLightHit(A, B) &&
		A->GetUp().z < 0.66f;
}

static void
PassThroughSurrounding(CPhysical *A, CPed *Aped, bool &skipCollision)
{
	skipCollision = true;
	if(!Aped->bKnockedUpIntoAir)
		A->bSkipLineCol = true;
}

static void
PassThrough(CPhysical *A, bool &skipCollision)
{
	skipCollision = true;
	A->bSkipLineCol = true;
}

static void
PassThroughPed(CPhysical *A, CPhysical *B, bool &skipCollision, bool &altcollision)
{
	CObject *Bobj = (CObject*)B;
	CPed *Aped = (CPed*)A;
	CPed *Bped = (CPed*)B;

	if(IsBodyPartAtPed(A, B)){
		skipCollision = true;
	}else if(IsPedAtBodyPart(A, B)){
		PassThrough(A, skipCollision);
	}else if(IsPedInside(A, B, Aped)){
		PassThroughSurrounding(A, Aped, skipCollision);
	}else if(IsPedInside(B, A, Bped)){
		PassThrough(A, skipCollision);
	}else if(IsTouchingRcBandit(A, B)){
		PassThrough(A, skipCollision);
	}else if(IsPedAtUprootableObject(A, B, Bobj))
		altcollision = true;
}

static void
PassThroughLight(CPhysical *A, CObject *light, CPhysical *other, bool &skipCollision)
{
	PassThrough(A, skipCollision);
	light->m_pCollidingEntity = other;
}

static void
ReportSoundOnFixed(CPhysical *A, CPhysical *B, CColPoint &colpoint, float imp)
{
	float turnSpeedDiff = A->m_vecTurnSpeed.MagnitudeSqr();
	float moveSpeedDiff = A->m_vecMoveSpeed.MagnitudeSqr();

	DMAudio.ReportCollision(A, B, { colpoint.surfaceA, colpoint.surfaceB, imp, Max(turnSpeedDiff, moveSpeedDiff) });
}

static void
ReportHitOnFixed(CPhysical *A, CPhysical *B, CColPoint &colpoint, float impulseA)
{
	RecordDamageToFirst(A, B, colpoint, impulseA);

	float imp = impulseA;
	WeakenOnRoof(A, imp);

	ReportSoundOnFixed(A, B, colpoint, imp);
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

static void
AddAverageSpeed(CPhysical *A, const CVector &moveSpeed, const CVector &turnSpeed, int numResponses)
{
	A->m_vecMoveSpeed += moveSpeed / numResponses;
	A->m_vecTurnSpeed += turnSpeed / numResponses;
}

static int
CollideOnce(CPhysical *A, CPhysical *B, CColPoint *colpoints)
{
	B->m_scanCode = CWorld::GetCurrentScanCode();
	return A->ProcessEntityCollision(B, colpoints);
}

static void
DecideHowToPass(CPhysical *A, CPhysical *B, bool &skipCollision, bool &altcollision)
{
	if(B->IsBuilding())
		skipCollision = false;
	else if(IsFallenStreetLightHit(A, B)){
		PassThroughLight(A, (CObject*)A, B, skipCollision);
	}else if(IsPassingFallenStreetLight(A, B)){
		PassThroughLight(A, (CObject*)B, A, skipCollision);
	}else if(A->IsObject() && B->IsVehicle()){
		SkipVehicleAtObject(A, B, (CObject*)A, skipCollision);
	}else if(B->IsObject() && A->IsVehicle()){
		SkipObjectAtVehicle(A, B, (CObject*)B, skipCollision);
	}else
		PassThroughPed(A, B, skipCollision, altcollision);
}

bool
CPhysical::ProcessCollisionSectorList(CPtrList *lists)
{
	static CColPoint aColPoints[MAX_COLLISION_POINTS];
	float radius;
	CVUVECTOR center;
	CPtrList *list;
	CPhysical *A, *B;
	CObject *Aobj, *Bobj;
	CPed *Aped, *Bped;
	int numCollisions;
	int numResponses;
	int i, j;
	bool skipCollision, altcollision;
	float impulseA = -1.0f;
	float impulseB = -1.0f;

	A = (CPhysical*)this;
	Aobj = (CObject*)A;
	Aped = (CPed*)A;

	radius = A->GetBoundRadius();
	A->GetBoundCentre(center);

	for(j = 0; j <= ENTITYLIST_PEDS_OVERLAP; j++){
		list = &lists[j];

		CPtrNode *listnode;
		for(listnode = list->first; listnode; listnode = listnode->next){
			B = (CPhysical*)listnode->item;
			Bobj = (CObject*)B;
			Bped = (CPed*)B;

			bool isTouching = true;
			if(CannotCollide(A, B))
				continue;
			if(!B->GetIsTouching(center, radius)){
				ForgetCollidingEntity(A, B);
				continue;
			}

			A->bSkipLineCol = false;
			skipCollision = false;
			altcollision = false;

			DecideHowToPass(A, B, skipCollision, altcollision);



			if(!A->bUsesCollision || skipCollision){
				B->m_scanCode = CWorld::GetCurrentScanCode();
				A->ProcessEntityCollision(B, aColPoints);
			}else if(IsImmovable(B, altcollision)){

				// This is the case where B doesn't move

				numCollisions = CollideOnce(A, B, aColPoints);
				if(numCollisions <= 0)
					continue;

				CVector moveSpeed = CVector(0.0f, 0.0f, 0.0f);
				CVector turnSpeed = CVector(0.0f, 0.0f, 0.0f);
				numResponses = 0;
				if(A->bHasContacted){
					for(i = 0; i < numCollisions; i++){
						if(!A->ApplyCollisionAlt(B, aColPoints[i], impulseA, moveSpeed, turnSpeed))
							continue;

						numResponses++;

						ReportHitOnFixed(A, B, aColPoints[i], impulseA);
					}
				}else{
					for(i = 0; i < numCollisions; i++){
						if(!A->ApplyCollisionAlt(B, aColPoints[i], impulseA, moveSpeed, turnSpeed))
							continue;

						numResponses++;

						ReportHitOnFixed(A, B, aColPoints[i], impulseA);

						RubAgainstFixed(A, aColPoints[i], impulseA, numCollisions);
					}
				}

				if(numResponses){
					AddAverageSpeed(this, moveSpeed, turnSpeed, numResponses);
					SlowFastPlayerCar(A, moveSpeed, turnSpeed, numCollisions);
					return true;
				}
			}else{

				// B can move

				numCollisions = CollideOnce(A, B, aColPoints);
				if(numCollisions <= 0)
					continue;

				float maxImpulseA = 0.0f;
				float maxImpulseB = 0.0f;
				if(A->bHasContacted && B->bHasContacted){
					for(i = 0; i < numCollisions; i++){
						if(!A->ApplyCollision(B, aColPoints[i], impulseA, impulseB))
							continue;

						KeepHardestHit(impulseA, impulseB, maxImpulseA, maxImpulseB);

						RecordDamageToFirst(A, B, aColPoints[i], impulseA);

						RecordDamageToSecond(A, B, aColPoints[i], impulseB);

						ReportCollisionSound(A, B, aColPoints[i], impulseA);
					}
				}else if(A->bHasContacted){
					CVector savedMoveFriction = A->m_vecMoveFriction;
					CVector savedTurnFriction = A->m_vecTurnFriction;
					StopFriction(A);

					for(i = 0; i < numCollisions; i++){
						if(!A->ApplyCollision(B, aColPoints[i], impulseA, impulseB))
							continue;

						KeepHardestHit(impulseA, impulseB, maxImpulseA, maxImpulseB);

						RecordDamageToFirst(A, B, aColPoints[i], impulseA);

						RecordDamageToSecond(A, B, aColPoints[i], impulseB);

						ReportCollisionSound(A, B, aColPoints[i], impulseA);

						RubTogether(A, B, aColPoints[i], numCollisions);
					}

					RestoreFriction(A, savedMoveFriction, savedTurnFriction);
				}else if(B->bHasContacted){
					CVector savedMoveFriction = B->m_vecMoveFriction;
					CVector savedTurnFriction = B->m_vecTurnFriction;
					StopFriction(B);

					for(i = 0; i < numCollisions; i++){
						if(!A->ApplyCollision(B, aColPoints[i], impulseA, impulseB))
							continue;

						KeepHardestHit(impulseA, impulseB, maxImpulseA, maxImpulseB);

						RecordDamageToFirst(A, B, aColPoints[i], impulseA);

						RecordDamageToSecond(A, B, aColPoints[i], impulseB);

						ReportCollisionSound(A, B, aColPoints[i], impulseA);

						RubTogether(A, B, aColPoints[i], numCollisions);
					}

					RestoreFriction(B, savedMoveFriction, savedTurnFriction);
				}else{
					for(i = 0; i < numCollisions; i++){
						if(!A->ApplyCollision(B, aColPoints[i], impulseA, impulseB))
							continue;

						KeepHardestHit(impulseA, impulseB, maxImpulseA, maxImpulseB);

						RecordDamageToFirst(A, B, aColPoints[i], impulseA);

						RecordDamageToSecond(A, B, aColPoints[i], impulseB);

						ReportCollisionSound(A, B, aColPoints[i], impulseA);

						RubTogether(A, B, aColPoints[i], numCollisions);
					}
				}

				HurtByHit(A, B, maxImpulseA, maxImpulseB);

				LeaveSimplePhysics(B);

				return true;
			}
			
		}
	}

	return false;
}
