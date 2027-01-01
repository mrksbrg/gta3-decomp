#include "common.h"

#include "main.h"
#include "General.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "DMAudio.h"
#include "Timecycle.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "WaterLevel.h"
#include "Floater.h"
#include "World.h"
#include "SurfaceTable.h"
#include "Ped.h"
#include "Object.h"
#include "Automobile.h"
#include "HandlingMgr.h"
#include "PlayerPed.h"

static bool
ShouldSkipWheelCollision(CAutomobile *car, CEntity *ent)
{
	return car->m_bIsVehicleBeingShifted || car->bSkipLineCol ||
	       car->GetModelIndex() == MI_DODO && (ent->IsPed() || ent->IsVehicle());
}

static bool
IsImmovable(CEntity *ent)
{
	return ent->IsBuilding() ||
	       ent->IsObject() && ((CPhysical*)ent)->bInfiniteMass;
}

static void
HurtBodyCast(CAutomobile *car, float speed)
{
	if(speed > 0.1f){
		CObject::nBodyCastHealth -= 0.1f*car->m_fMass*speed;
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_PED_BODYCAST_HIT, 0.0f);
	}
}

static void
MoveBodyCast(CAutomobile *car, CPhysical *phys, float speed)
{
	if(phys->GetIsStatic()){
		phys->SetIsStatic(false);
		phys->m_nStaticFrames = 0;
		phys->ApplyMoveForce(car->m_vecMoveSpeed / Sqrt(speed));
		phys->AddToMovingList();
	}
}

static void
HitBodyCast(CAutomobile *car, CPhysical *phys)
{
	// damage body cast
	float speed = car->m_vecMoveSpeed.MagnitudeSqr();
	HurtBodyCast(car, speed);

	// move body cast
	MoveBodyCast(car, phys, speed);
}

static bool
IsWheelTouching(CAutomobile *car, int i, float *prevRatios)
{
	return car->m_aSuspensionSpringRatio[i] < 1.0f && car->m_aSuspensionSpringRatio[i] < prevRatios[i];
}

static void
RecordCollision(CAutomobile *car, CEntity *ent, int numCollisions)
{
	car->AddCollisionRecord(ent);
	if(!ent->IsBuilding())
		((CPhysical*)ent)->AddCollisionRecord(car);

	if(numCollisions > 0)
		if(IsImmovable(ent))
			car->bHasHitWall = true;
}

static void
SetGroundPhysical(CAutomobile *car, CEntity *ent, int i)
{
	if(ent->IsVehicle() || ent->IsObject()){
		CPhysical *phys = (CPhysical*)ent;

		car->m_aGroundPhysical[i] = phys;
		phys->RegisterReference((CEntity**)&car->m_aGroundPhysical[i]);
		car->m_aGroundOffset[i] = car->m_aWheelColPoints[i].point - phys->GetPosition();

		if(phys->GetModelIndex() == MI_BODYCAST && car->GetStatus() == STATUS_PLAYER){
			HitBodyCast(car, phys);
		}
	}
}

static int
ProcessWheelCollisions(CAutomobile *car, CEntity *ent, float *prevRatios)
{
	int i;
	int numWheelCollisions = 0;

	for(i = 0; i < 4; i++){
		if(!(IsWheelTouching(car, i, prevRatios)))
			continue;

		numWheelCollisions++;

		// wheel is touching a physical
		SetGroundPhysical(car, ent, i);

		car->m_nSurfaceTouched = car->m_aWheelColPoints[i].surfaceB;
		if(ent->IsBuilding())
			car->m_pCurGroundEntity = ent;
	}

	return numWheelCollisions;
}

static bool
HasHitAnything(int numCollisions, int numWheelCollisions)
{
	return numCollisions > 0 || numWheelCollisions > 0;
}

static void
RestoreSpringRatios(CAutomobile *car, float *prevRatios)
{
	int i;

	for(i = 0; i < 4; i++)
		car->m_aSuspensionSpringRatio[i] = prevRatios[i];
}

static CColModel*
GetColModelToTest(CAutomobile *car)
{
	CColModel *colModel;

	if(car->bUsingSpecialColModel)
		colModel = &CWorld::Players[CWorld::PlayerInFocus].m_ColModel;
	else
		colModel = car->GetColModel();
	return colModel;
}

int32
CAutomobile::ProcessEntityCollision(CEntity *ent, CColPoint *colpoints)
{
	int i;
	CColModel *colModel;

	if(GetStatus() != STATUS_SIMPLE)
		bVehicleColProcessed = true;

	colModel = GetColModelToTest(this);

	int numWheelCollisions = 0;
	float prevRatios[4] = { 0.0f, 0.0f, 0.0f, 0.0f};
	for(i = 0; i < 4; i++)
		prevRatios[i] = m_aSuspensionSpringRatio[i];

	int numCollisions = CCollision::ProcessColModels(GetMatrix(), *colModel,
		ent->GetMatrix(), *ent->GetColModel(),
		colpoints,
		m_aWheelColPoints, m_aSuspensionSpringRatio);

	// m_aSuspensionSpringRatio are now set to the point where the tyre touches ground.
	// In ProcessControl these will be re-normalized to ignore the tyre radius.

	if(ShouldSkipWheelCollision(this, ent)){
		// don't do line collision
		RestoreSpringRatios(this, prevRatios);
	}else{
		numWheelCollisions = ProcessWheelCollisions(this, ent, prevRatios);
	}

	if(HasHitAnything(numCollisions, numWheelCollisions)){
		RecordCollision(this, ent, numCollisions);
	}

	return numCollisions;
}

void
CAutomobile::PlaceOnRoadProperly(void)
{
	CColPoint point;
	CEntity *entity;
	CColModel *colModel = GetColModel();
	float lenFwd, lenBack;
	float frontZ, rearZ;

	lenFwd = colModel->boundingBox.max.y;
	lenBack = -colModel->boundingBox.min.y;

	CVector front(GetPosition().x + GetForward().x*lenFwd,
	              GetPosition().y + GetForward().y*lenFwd,
	              GetPosition().z + 5.0f);
	if(CWorld::ProcessVerticalLine(front, GetPosition().z - 5.0f, { &point, &entity,
			true, false, false, false, false, false }, nil)){
		frontZ = point.point.z;
		m_pCurGroundEntity = entity;
	}else{
		frontZ = m_fMapObjectHeightAhead;
	}

	CVector rear(GetPosition().x - GetForward().x*lenBack,
	             GetPosition().y - GetForward().y*lenBack,
	             GetPosition().z + 5.0f);
	if(CWorld::ProcessVerticalLine(rear, GetPosition().z - 5.0f, { &point, &entity,
			true, false, false, false, false, false }, nil)){
		rearZ = point.point.z;
		m_pCurGroundEntity = entity;
	}else{
		rearZ = m_fMapObjectHeightBehind;
	}

	float len = lenFwd + lenBack;
	float angle = Atan((frontZ - rearZ)/len);
	float c = Cos(angle);
	float s = Sin(angle);

	GetMatrix().GetRight() = CVector((front.y - rear.y) / len, -(front.x - rear.x) / len, 0.0f);
	GetMatrix().GetForward() = CVector(-c * GetRight().y, c * GetRight().x, s);
	GetMatrix().GetUp() = CrossProduct(GetRight(), GetForward());
	GetMatrix().GetPosition() = CVector((front.x + rear.x) / 2.0f, (front.y + rear.y) / 2.0f, (frontZ + rearZ) / 2.0f + GetHeightAboveRoad());
}

static void
PlaceMiddleWheels(CAutomobile *car, CVehicleModelInfo *mi, CMatrix &mat, CColModel *colModel)
{
	if(car->m_aCarNodes[CAR_WHEEL_LM] != nil && car->m_aCarNodes[CAR_WHEEL_RM] != nil){
		mat.Attach(RwFrameGetMatrix(car->m_aCarNodes[CAR_WHEEL_LM]));
		colModel->spheres[4].Set(mi->m_wheelScale, mat.GetPosition(), SURFACE_RUBBER, CAR_PIECE_WHEEL_LR);
		mat.Attach(RwFrameGetMatrix(car->m_aCarNodes[CAR_WHEEL_RM]));
		colModel->spheres[5].Set(mi->m_wheelScale, mat.GetPosition(), SURFACE_RUBBER, CAR_PIECE_WHEEL_RR);
		colModel->numSpheres = 6;
	}else
		colModel->numSpheres = 4;
}

bool
CAutomobile::SetUpWheelColModel(CColModel *colModel)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());
	CColModel *vehColModel = mi->GetColModel();

	colModel->boundingSphere = vehColModel->boundingSphere;
	colModel->boundingBox = vehColModel->boundingBox;

	CMatrix mat;
	mat.Attach(RwFrameGetMatrix(m_aCarNodes[CAR_WHEEL_LF]));
	colModel->spheres[0].Set(mi->m_wheelScale, mat.GetPosition(), SURFACE_RUBBER, CAR_PIECE_WHEEL_LF);
	mat.Attach(RwFrameGetMatrix(m_aCarNodes[CAR_WHEEL_LB]));
	colModel->spheres[1].Set(mi->m_wheelScale, mat.GetPosition(), SURFACE_RUBBER, CAR_PIECE_WHEEL_LR);
	mat.Attach(RwFrameGetMatrix(m_aCarNodes[CAR_WHEEL_RF]));
	colModel->spheres[2].Set(mi->m_wheelScale, mat.GetPosition(), SURFACE_RUBBER, CAR_PIECE_WHEEL_RF);
	mat.Attach(RwFrameGetMatrix(m_aCarNodes[CAR_WHEEL_RB]));
	colModel->spheres[3].Set(mi->m_wheelScale, mat.GetPosition(), SURFACE_RUBBER, CAR_PIECE_WHEEL_RR);

	PlaceMiddleWheels(this, mi, mat, colModel);

	return true;
}

float
CAutomobile::GetHeightAboveRoad(void)
{
	return m_fHeightAboveRoad;
}


void
CAutomobile::ResetSuspension(void)
{
	int i;
	for(i = 0; i < 4; i++){
		m_aSuspensionSpringRatio[i] = 1.0f;
		m_aWheelTimer[i] = 0.0f;
		m_aWheelRotation[i] = 0.0f;
		m_aWheelState[i] = WHEEL_STATE_NORMAL;
	}
}

static void
EnlargeRcBandit(CAutomobile *car, CColModel *colModel)
{
	int i;

	if(car->GetModelIndex() == MI_RCBANDIT){
		colModel->boundingSphere.radius = 2.0f;
		for(i = 0; i < colModel->numSpheres; i++)
			colModel->spheres[i].radius = 0.3f;
	}
}

static void
FitSphereAroundBox(CColModel *colModel)
{
	float radius = Max(colModel->boundingBox.min.Magnitude(), colModel->boundingBox.max.Magnitude());
	if(colModel->boundingSphere.radius < radius)
		colModel->boundingSphere.radius = radius;
}

void
CAutomobile::SetupSuspensionLines(void)
{
	int i;
	CVector posn;
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());
	CColModel *colModel = mi->GetColModel();

	// Each suspension line starts at the uppermost wheel position
	// and extends down to the lowermost point on the tyre
	for(i = 0; i < 4; i++){
		mi->GetWheelPosn(i, posn);
		m_aWheelPosition[i] = posn.z;

		// uppermost wheel position
		posn.z += pHandling->fSuspensionUpperLimit;
		colModel->lines[i].p0 = posn;

		// lowermost wheel position
		posn.z += pHandling->fSuspensionLowerLimit - pHandling->fSuspensionUpperLimit;
		// lowest point on tyre
		posn.z -= mi->m_wheelScale*0.5f;
		colModel->lines[i].p1 = posn;

		// this is length of the spring at rest
		m_aSuspensionSpringLength[i] = pHandling->fSuspensionUpperLimit - pHandling->fSuspensionLowerLimit;
		m_aSuspensionLineLength[i] = colModel->lines[i].p0.z - colModel->lines[i].p1.z;
	}

	// Compress spring somewhat to get normal height on road
	m_fHeightAboveRoad = -(colModel->lines[0].p0.z + (colModel->lines[0].p1.z - colModel->lines[0].p0.z)*
	                                                  (1.0f - 1.0f/(8.0f*pHandling->fSuspensionForceLevel)));
	for(i = 0; i < 4; i++)
		m_aWheelPosition[i] = mi->m_wheelScale*0.5f - m_fHeightAboveRoad;

	// adjust col model to include suspension lines
	if(colModel->boundingBox.min.z > colModel->lines[0].p1.z)
		colModel->boundingBox.min.z = colModel->lines[0].p1.z;
	FitSphereAroundBox(colModel);

	EnlargeRcBandit(this, colModel);
}

bool
CAutomobile::GetAllWheelsOffGround(void)
{
	return m_nDriveWheelsOnGround == 0;
}
