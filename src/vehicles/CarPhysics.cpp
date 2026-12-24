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
CAutomobile::ProcessBuoyancy(void)	
{
	int i;
	CVector impulse, point;

	if(mod_Buoyancy.ProcessBuoyancy(this, m_fBuoyancy, &point, &impulse)){
		bTouchingWater = true;
		ApplyMoveForce(impulse);
		ApplyTurnForce(impulse, point);

		CVector initialSpeed = m_vecMoveSpeed;
		float timeStep = Max(CTimer::GetTimeStep(), 0.01f);
		float impulseRatio = impulse.z / (GRAVITY * m_fMass * timeStep);
		float waterResistance = Pow(1.0f - 0.05f*impulseRatio, CTimer::GetTimeStep());
		m_vecMoveSpeed *= waterResistance;
		m_vecTurnSpeed *= waterResistance;

		if(impulseRatio > 0.5f){
			bIsInWater = true;
			if(m_vecMoveSpeed.z < -0.1f)
				m_vecMoveSpeed.z = -0.1f;

			if(pDriver){
				pDriver->bIsInWater = true;
				if(pDriver->IsPlayer() || !bWaterTight)
					pDriver->InflictDamage(nil, WEAPONTYPE_DROWNING, CTimer::GetTimeStep(), PEDPIECE_TORSO, 0);
			}
			for(i = 0; i < m_nNumMaxPassengers; i++)
				if(pPassengers[i]){
					pPassengers[i]->bIsInWater = true;
					if(pPassengers[i]->IsPlayer() || !bWaterTight)
						pPassengers[i]->InflictDamage(nil, WEAPONTYPE_DROWNING, CTimer::GetTimeStep(), PEDPIECE_TORSO, 0);
				}
		}else
			bIsInWater = false;

		static uint32 nGenerateRaindrops = 0;
		static uint32 nGenerateWaterCircles = 0;

		if(initialSpeed.z < -0.3f && impulse.z > 0.3f){
#if defined(PC_PARTICLE) || defined (PS2_ALTERNATIVE_CARSPLASH)
			RwRGBA color;
			color.red = (0.5f * CTimeCycle::GetDirectionalRed() + CTimeCycle::GetAmbientRed())*0.45f*255;
			color.green = (0.5f * CTimeCycle::GetDirectionalGreen() + CTimeCycle::GetAmbientGreen())*0.45f*255;
			color.blue = (0.5f * CTimeCycle::GetDirectionalBlue() + CTimeCycle::GetAmbientBlue())*0.45f*255;
			color.alpha = CGeneral::GetRandomNumberInRange(0, 32) + 128;
			CParticleObject::AddObject(POBJECT_CAR_WATER_SPLASH, GetPosition(),
				CVector(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(0.15f, 0.3f)),
				0.0f, 75, color, true);
#else
			CVector pos = (initialSpeed * 2.0f) + (GetPosition() + point);
	
			for ( int32 i = 0; i < 360; i += 4 )
			{
				float fSin = Sin(float(i));
				float fCos = Cos(float(i));
				
				CVector dir(fSin*0.01f, fCos*0.01f, CGeneral::GetRandomNumberInRange(0.25f, 0.45f));
				
				CParticle::AddParticle(PARTICLE_CAR_SPLASH,
					pos + CVector(fSin*4.5f, fCos*4.5f, 0.0f),
					dir, NULL, 0.0f, CRGBA(225, 225, 255, 180));
	
				for ( int32 j = 0; j < 3; j++ )
				{
					float fMul = 1.5f * float(j + 1);
					
					CParticle::AddParticle(PARTICLE_CAR_SPLASH,
						pos + CVector(fSin * fMul, fCos * fMul, 0.0f),
						dir, NULL, 0.0f, CRGBA(225, 225, 255, 180));                      
				}
			}
#endif

			nGenerateRaindrops = CTimer::GetTimeInMilliseconds() + 300;
			nGenerateWaterCircles = CTimer::GetTimeInMilliseconds() + 60;
			if(m_vecMoveSpeed.z < -0.2f)
				m_vecMoveSpeed.z = -0.2f;
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_WATER_FALL, 0.0f);
		}

		if(nGenerateWaterCircles > 0 && nGenerateWaterCircles <= CTimer::GetTimeInMilliseconds()){
			CVector pos = GetPosition();
			float waterLevel = 0.0f;
			if(CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &waterLevel, false))
				pos.z = waterLevel;
			static RwRGBA black;
			if(pos.z != 0.0f){
				nGenerateWaterCircles = 0;
				pos.z += 1.0f;
				for(i = 0; i < 4; i++){
					CVector p = pos;
					p.x += CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
					p.y += CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
					CParticle::AddParticle(PARTICLE_RAIN_SPLASH_BIGGROW,
						p, CVector(0.0f, 0.0f, 0.0f),
						nil, 0.0f, black, 0, 0, 0, 0);
				}
			}
		}

		if(nGenerateRaindrops > 0 && nGenerateRaindrops <= CTimer::GetTimeInMilliseconds()){
			CVector pos = GetPosition();
			float waterLevel = 0.0f;
			if(CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &waterLevel, false))
				pos.z = waterLevel;
			static RwRGBA black;
			if(pos.z >= 0.0f){
				nGenerateRaindrops = 0;
				pos.z += 0.5f;
				CParticleObject::AddObject(POBJECT_SPLASHES_AROUND,
					pos, CVector(0.0f, 0.0f, 0.0f), 6.5f, 2500, black, true);
			}
		}
	}else{
		bIsInWater = false;
		bTouchingWater = false;

		static RwRGBA splashCol = {155, 155, 185, 196};
		static RwRGBA smokeCol = {255, 255, 255, 255};

		for(i = 0; i < 4; i++){
			if(m_aSuspensionSpringRatio[i] < 1.0f && m_aWheelColPoints[i].surfaceB == SURFACE_WATER){
				CVector pos = m_aWheelColPoints[i].point + 0.3f*GetUp() - GetPosition();
				CVector vSpeed = GetSpeed(pos);
				vSpeed.z = 0.0f;
#ifdef GTA_PS2_STUFF
				// ps2 puddle physics
				CVector moveForce = CTimer::GetTimeStep() * (m_fMass * (vSpeed * -0.003f));
				ApplyMoveForce(moveForce.x, moveForce.y, moveForce.z);
#endif
				float fSpeed = vSpeed.MagnitudeSqr();
#ifdef PC_PARTICLE
				if(fSpeed > sq(0.05f)){
					fSpeed = Sqrt(fSpeed);

					float size = Min((fSpeed < 0.15f ? 0.25f : 0.75f)*fSpeed, 0.6f);
					CVector right = 0.2f*fSpeed*GetRight() + 0.2f*vSpeed;

					CParticle::AddParticle(PARTICLE_PED_SPLASH,
						pos + GetPosition(), -0.5f*right,
						nil, size, splashCol,
						CGeneral::GetRandomNumberInRange(0.0f, 10.0f),
						CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1, 0);

					CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
						pos + GetPosition(), -0.6f*right,
						nil, size, smokeCol, 0, 0, 0, 0);
				
					if((CTimer::GetFrameCounter() & 0xF) == 0)
						DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_SPLASH, 2000.0f*fSpeed);
				}
#else
				if ( ( (CTimer::GetFrameCounter() + i) & 3 ) == 0 )
				{
					if(fSpeed > sq(0.05f))
					{
						fSpeed = Sqrt(fSpeed);
						CRGBA color(155, 185, 155, 255);
						float boxY = GetColModel()->boundingBox.max.y;
						CVector right = 0.5f * GetRight();
						
						if ( i == 2 )
						{
							CParticle::AddParticle(PARTICLE_PED_SPLASH,
								GetPosition() + (boxY * GetForward()) + right,
								0.75f*m_vecMoveSpeed, NULL, 0.0f, color);
			
						}
						else if ( i == 0 )
						{
							CParticle::AddParticle(PARTICLE_PED_SPLASH,
								GetPosition() + (boxY * GetForward()) - right,
								0.75f*m_vecMoveSpeed, NULL, 0.0f, color);
						}
						
						if((CTimer::GetFrameCounter() & 0xF) == 0)
							DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_SPLASH, 2000.0f*fSpeed);
					}
				}
#endif	
			}
		}
	}
}

static bool
HitsWheelsInSector(CAutomobile *car, CSector *s)
{
	return car->RcbanditCheck1CarWheels(s->m_lists[ENTITYLIST_VEHICLES]) ||
		car->RcbanditCheck1CarWheels(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
}

int32
CAutomobile::RcbanditCheckHitWheels(void)
{
	int x, xmin, xmax;
	int y, ymin, ymax;

	xmin = CWorld::GetSectorIndexX(GetPosition().x - 2.0f);
	if(xmin < 0) xmin = 0;
	xmax = CWorld::GetSectorIndexX(GetPosition().x + 2.0f);
	if(xmax > NUMSECTORS_X-1) xmax = NUMSECTORS_X-1;
	ymin = CWorld::GetSectorIndexY(GetPosition().y - 2.0f);
	if(ymin < 0) ymin = 0;
	ymax = CWorld::GetSectorIndexY(GetPosition().y + 2.0f);
	if(ymax > NUMSECTORS_Y-1) ymax = NUMSECTORS_X-1;

	CWorld::AdvanceCurrentScanCode();

	for(y = ymin; y <= ymax; y++)
		for(x = xmin; x <= xmax; x++){
			CSector *s = CWorld::GetSector(x, y);
			if(HitsWheelsInSector(this, s))
				return 1;
		}
	return 0;
}

static bool
IsOtherCarToScan(CAutomobile *rcBandit, CAutomobile *car)
{
	return rcBandit != car && car->IsCar() && car->m_scanCode != CWorld::GetCurrentScanCode();
}

static bool
IsCarNearby(CAutomobile *rcBandit, CAutomobile *car)
{
	return Abs(rcBandit->GetPosition().x - car->GetPosition().x) < 10.0f &&
		Abs(rcBandit->GetPosition().y - car->GetPosition().y) < 10.0f;
}

static bool
HasWheelOnGround(CAutomobile *car, int i)
{
	return car->m_aSuspensionSpringRatioPrev[i] < 1.0f || car->GetStatus() == STATUS_SIMPLE;
}

int32
CAutomobile::RcbanditCheck1CarWheels(CPtrList &list)
{
	static CMatrix matW2B;
	int i;
	CPtrNode *node;
	CAutomobile *car;
	CColModel *colModel = GetColModel();
	CVehicleModelInfo *mi;

	for(node = list.first; node; node = node->next){
		car = (CAutomobile*)node->item;
		if(IsOtherCarToScan(this, car)){
			car->m_scanCode = CWorld::GetCurrentScanCode();

			if(IsCarNearby(this, car)){
				mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(car->GetModelIndex());

				for(i = 0; i < 4; i++){
					if(HasWheelOnGround(car, i)){
						CVector wheelPos;
						CColSphere sph;
						mi->GetWheelPosn(i, wheelPos);
						matW2B = Invert(GetMatrix());
						sph.center = matW2B * (car->GetMatrix() * wheelPos);
						sph.radius = mi->m_wheelScale*0.25f;
						if(CCollision::TestSphereBox(sph, colModel->boundingBox))
							return 1;
					}
				}
			}
		}
	}
	return 0;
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
	if(CWorld::ProcessVerticalLine(front, GetPosition().z - 5.0f, point, entity,
			true, false, false, false, false, false, nil)){
		frontZ = point.point.z;
		m_pCurGroundEntity = entity;
	}else{
		frontZ = m_fMapObjectHeightAhead;
	}

	CVector rear(GetPosition().x - GetForward().x*lenBack,
	             GetPosition().y - GetForward().y*lenBack,
	             GetPosition().z + 5.0f);
	if(CWorld::ProcessVerticalLine(rear, GetPosition().z - 5.0f, point, entity,
			true, false, false, false, false, false, nil)){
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

void
CPed::DeadPedMakesTyresBloody(void)
{
	int minX = CWorld::GetSectorIndexX(GetPosition().x - 2.0f);
	if (minX < 0) minX = 0;
	int minY = CWorld::GetSectorIndexY(GetPosition().y - 2.0f);
	if (minY < 0) minY = 0;
	int maxX = CWorld::GetSectorIndexX(GetPosition().x + 2.0f);
	if (maxX > NUMSECTORS_X-1) maxX = NUMSECTORS_X-1;
	int maxY = CWorld::GetSectorIndexY(GetPosition().y + 2.0f);
	if (maxY > NUMSECTORS_Y-1) maxY = NUMSECTORS_Y-1;

	CWorld::AdvanceCurrentScanCode();

	for (int curY = minY; curY <= maxY; curY++) {
		for (int curX = minX; curX <= maxX; curX++) {
			CSector *sector = CWorld::GetSector(curX, curY);
			MakeTyresMuddySectorList(sector->m_lists[ENTITYLIST_VEHICLES]);
			MakeTyresMuddySectorList(sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
		}
	}
}

static CVector
GetWheelOffset(CColModel *vehCol, int wheel)
{
	CVector approxWheelOffset;
	switch (wheel) {
		case 0:
			approxWheelOffset = CVector(-vehCol->boundingBox.max.x, vehCol->boundingBox.max.y, 0.0f);
			break;
		case 1:
			approxWheelOffset = CVector(-vehCol->boundingBox.max.x, vehCol->boundingBox.min.y, 0.0f);
			break;
		case 2:
			approxWheelOffset = CVector(vehCol->boundingBox.max.x, vehCol->boundingBox.max.y, 0.0f);
			break;
		case 3:
			approxWheelOffset = CVector(vehCol->boundingBox.max.x, vehCol->boundingBox.min.y, 0.0f);
			break;
		default:
			break;
	}
	return approxWheelOffset;
}

static void
MakeWheelBloody(CVehicle *veh, int wheel)
{
	if (CGame::nastyGame) {
		((CAutomobile*)veh)->m_aWheelSkidmarkBloody[wheel] = true;
		DMAudio.PlayOneShot(veh->m_audioEntityId, SOUND_SPLATTER, 0.0f);
	}
}

static void
ShakePadOfDriver(CVehicle *veh)
{
	if (veh == FindPlayerVehicle()) {
		CPad::GetPad(0)->StartShake(300, 70);
	}
}

static void
SplashWheel(CPed *ped, CVehicle *veh, int wheel, const CVector &wheelPos)
{
	if ((wheelPos - ped->GetPosition()).MagnitudeSqr2D() < 1.0f) {
		MakeWheelBloody(veh, wheel);
		veh->ApplyMoveForce(CVector(0.0f, 0.0f, 50.0f));
		
		CVector vehAndWheelDist = wheelPos - veh->GetPosition();
		veh->ApplyTurnForce(CVector(0.0f, 0.0f, 50.0f), vehAndWheelDist);

		ShakePadOfDriver(veh);
	}
}

static bool
CanWheelGetBloody(CVehicle *veh, int wheel)
{
	return !((CAutomobile*)veh)->m_aWheelSkidmarkBloody[wheel]
		&& ((CAutomobile*)veh)->m_aSuspensionSpringRatio[wheel] < 1.0f;
}

static void
MakeTyresOfCarMuddy(CPed *ped, CVehicle *veh)
{
	for(int wheel = 0; wheel < 4; wheel++) {

		if (CanWheelGetBloody(veh, wheel)) {

			CColModel *vehCol = veh->GetModelInfo()->GetColModel();
			CVector approxWheelOffset = GetWheelOffset(vehCol, wheel);

			// I hope so
			CVector wheelPos = veh->GetMatrix() * approxWheelOffset;
			if (Abs(wheelPos.z - ped->GetPosition().z) < 2.0f) {

				SplashWheel(ped, veh, wheel, wheelPos);
			}
		}
	}
}

static bool
PassesQuickly(CPed *ped, CVehicle *veh)
{
	return Abs(ped->GetPosition().y - veh->GetPosition().y) < 10.0f
		&& veh->m_vecMoveSpeed.MagnitudeSqr2D() > 0.05f;
}

static void
MakeTyresMuddyWhenNear(CPed *ped, CVehicle *veh)
{
	if (Abs(ped->GetPosition().x - veh->GetPosition().x) < 10.0f) {

		if (PassesQuickly(ped, veh)) {

			MakeTyresOfCarMuddy(ped, veh);
		}
	}
}

void
CPed::MakeTyresMuddySectorList(CPtrList &list)
{
	for (CPtrNode *node = list.first; node; node = node->next) {
		CVehicle *veh = (CVehicle*)node->item;
		if (!veh->IsCar() || veh->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		veh->m_scanCode = CWorld::GetCurrentScanCode();

		MakeTyresMuddyWhenNear(this, veh);
	}
}

bool
CAutomobile::GetAllWheelsOffGround(void)
{
	return m_nDriveWheelsOnGround == 0;
}
