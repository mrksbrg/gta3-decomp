#include "common.h"
#include "main.h"

#include "General.h"
#include "ModelIndices.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "Replay.h"
#include "Camera.h"
#include "DMAudio.h"
#include "Wanted.h"
#include "Coronas.h"
#include "Particle.h"
#include "Explosion.h"
#include "World.h"
#include "HandlingMgr.h"
#include "Plane.h"
#include "MemoryHeap.h"
#include "PlaneShared.h"

CPlaneNode *pPathNodes;
CPlaneNode *pPath2Nodes;
CPlaneNode *pPath3Nodes;
CPlaneNode *pPath4Nodes;
int32 NumPathNodes;
int32 NumPath2Nodes;
int32 NumPath3Nodes;
int32 NumPath4Nodes;
float TotalLengthOfFlightPath;
float TotalLengthOfFlightPath2;
float TotalLengthOfFlightPath3;
float TotalLengthOfFlightPath4;
float TotalDurationOfFlightPath;
float TotalDurationOfFlightPath2;
float TotalDurationOfFlightPath3;
float TotalDurationOfFlightPath4;
float LandingPoint;
float TakeOffPoint;
CPlaneInterpolationLine aPlaneLineBits[6];

float PlanePathPosition[3];
float OldPlanePathPosition[3];
float PlanePathSpeed[3];
float PlanePath2Position[3];
float PlanePath3Position;
float PlanePath4Position;
float PlanePath2Speed[3];
float PlanePath3Speed;
float PlanePath4Speed;

int32 CesnaMissionStatus;
int32 CesnaMissionStartTime;
CPlane *pDrugRunCesna;
int32 DropOffCesnaMissionStatus;
int32 DropOffCesnaMissionStartTime;
CPlane *pDropOffCesna;

CPlane::CPlane(int32 id, uint8 CreatedBy)
 : CVehicle(CreatedBy)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(id);
	m_vehType = VEHICLE_TYPE_PLANE;
	pHandling = mod_HandlingManager.GetHandlingData((tVehicleType)mi->m_handlingId);
	SetModelIndex(id);

	m_fMass = 100000000.0f;
	m_fTurnMass = 100000000.0f;
	m_fAirResistance = 0.9994f;
	m_fElasticity = 0.05f;

	bUsesCollision = false;
	m_bHasBeenHit = false;
	m_bIsDrugRunCesna = false;
	m_bIsDropOffCesna = false;

	SetStatus(STATUS_PLANE);
	bIsBIGBuilding = true;
	m_level = LEVEL_GENERIC;

#ifdef FIX_BUGS
	m_isFarAway = false;
#endif
}

CPlane::~CPlane()
{
	DeleteRwObject();
}

void
CPlane::SetModelIndex(uint32 id)
{
	CVehicle::SetModelIndex(id);
}

void
CPlane::DeleteRwObject(void)
{
	if(m_rwObject && RwObjectGetType(m_rwObject) == rpATOMIC){
		GetMatrix().Detach();
		if(RwObjectGetType(m_rwObject) == rpATOMIC){	// useless check
			RwFrame *f = RpAtomicGetFrame((RpAtomic*)m_rwObject);
			RpAtomicDestroy((RpAtomic*)m_rwObject);
			RwFrameDestroy(f);
		}
		m_rwObject = nil;
	}
	CEntity::DeleteRwObject();
}

static void
DestroyCesna(CPlane *plane)
{
	if(plane->m_bIsDrugRunCesna){
		CesnaMissionStatus = CESNA_STATUS_DESTROYED;
		pDrugRunCesna = nil;
	}
	if(plane->m_bIsDropOffCesna){
		DropOffCesnaMissionStatus = CESNA_STATUS_DESTROYED;
		pDropOffCesna = nil;
	}
	plane->FlagToDestroyWhenNextProcessed();
}

static void
SwitchToLODModel(CPlane *plane, CVehicleModelInfo *mi)
{
	if(plane->m_rwObject && RwObjectGetType(plane->m_rwObject) == rpCLUMP){
		plane->DeleteRwObject();
		if(mi->m_planeLodId != -1){
			PUSH_MEMID(MEMID_WORLD);
			plane->m_rwObject = CModelInfo::GetModelInfo(mi->m_planeLodId)->CreateInstance();
			POP_MEMID();
			if(plane->m_rwObject)
				plane->GetMatrix().AttachRW(RwFrameGetMatrix(RpAtomicGetFrame((RpAtomic*)plane->m_rwObject)));
		}
	}
}

// There's a LOT of copy and paste in here. Maybe this could be refactored somehow
struct CFlightPath
{
	CPlaneNode *pathNodes;
	int numPathNodes;
	float totalLengthOfFlightPath;
};

// returns where the part of the path that begins at curPathNode ends
static float
FindNextPathNode(const CFlightPath &path, int curPathNode, int &nextTrackNode)
{
	float pos2;
	nextTrackNode = curPathNode + 1;
	if(nextTrackNode < path.numPathNodes)
		pos2 = path.pathNodes[nextTrackNode].t;
	else{
		nextTrackNode = 0;
		pos2 = path.totalLengthOfFlightPath;
	}
	return pos2;
}

static CVector
InterpolateNodes(const CPlaneNode &node, const CPlaneNode &nextNode, float pathPosition, float dist)
{
	float f = (pathPosition - node.t)/dist;
	return (1.0f - f)*node.p + f*nextNode.p;
}

static void
SetPlaneAxes(CMatrix &matrix, CVector right, const CVector &fwd)
{
	right.Normalise();
	CVector up = CrossProduct(right, fwd);
	matrix.GetRight() = right;
	matrix.GetUp() = up;
	matrix.GetForward() = fwd;
}

static void
SwitchToHighDetailModel(CPlane *plane)
{
	if(plane->m_rwObject && RwObjectGetType(plane->m_rwObject) == rpATOMIC){
		// Get rid of LOD model
		plane->GetMatrix().Detach();
		if(plane->m_rwObject){	// useless check
			if(RwObjectGetType(plane->m_rwObject) == rpATOMIC){	// useless check
				RwFrame *f = RpAtomicGetFrame((RpAtomic*)plane->m_rwObject);
				RpAtomicDestroy((RpAtomic*)plane->m_rwObject);
				RwFrameDestroy(f);
			}
			plane->m_rwObject = nil;
		}
	}
	// Set high detail model
	if(plane->m_rwObject == nil){
		int id = plane->GetModelIndex();
		plane->m_modelIndex = -1;
		plane->SetModelIndex(id);
	}
}

static bool
IsPositionUpdateDue(CPlane *plane)
{
	return plane->GetModelIndex() == MI_AIRTRAIN || !plane->m_isFarAway || ((CTimer::GetFrameCounter() + plane->m_randomSeed) & 7) == 0;
}

// Finds the part of the path that a position lies on
static void
AdvancePathNode(const CFlightPath &path, float pathPosition, int &curPathNode, int &nextPathNode)
{
	float pos1, pos2;
	pos1 = path.pathNodes[curPathNode].t;
	pos2 = FindNextPathNode(path, curPathNode, nextPathNode);
	while(pathPosition < pos1 || pathPosition > pos2){
		curPathNode = (curPathNode+1) % path.numPathNodes;
		pos1 = path.pathNodes[curPathNode].t;
		pos2 = FindNextPathNode(path, curPathNode, nextPathNode);
	}
}

// Finds the part of the path that the tail of the plane is on
static void
AdvancePlane(CPlane *plane, const CFlightPath &path, float pathPosition, int &nextPathNode)
{
	float pos1, pos2;
	pos1 = path.pathNodes[plane->m_nCurPathNode].t;
	pos2 = FindNextPathNode(path, plane->m_nCurPathNode, nextPathNode);
	while(pathPosition < pos1 || pathPosition > pos2){
		plane->m_nCurPathNode = (plane->m_nCurPathNode+1) % path.numPathNodes;
		pos1 = path.pathNodes[plane->m_nCurPathNode].t;
		pos2 = FindNextPathNode(path, plane->m_nCurPathNode, nextPathNode);
	}
}

static CVector
FindPositionOnPath(const CFlightPath &path, int curPathNode, int nextPathNode, float pathPosition)
{
	float dist = path.pathNodes[nextPathNode].t - path.pathNodes[curPathNode].t;
	if(dist < 0.0f)
		dist += path.totalLengthOfFlightPath;
	return InterpolateNodes(path.pathNodes[curPathNode], path.pathNodes[nextPathNode], pathPosition, dist);
}

static void
SetPitchNear(float &pitch, float dist, float before, float after)
{
	if(dist <= 0.0f && dist > before){
		// shortly before the point
		pitch = 1.0f - dist/before;
	}else if(dist >= 0.0f && dist < after){
		// shortly after the point
		pitch = 1.0f - dist/after;
	}
}

static float
FindPitch(float pathPosition)
{
	float pitch = 0.0f;
	float distSinceTakeOff = pathPosition - TakeOffPoint;
	SetPitchNear(pitch, distSinceTakeOff, -70.0f, 100.0f);

	float distSinceLanding = pathPosition - LandingPoint;
	SetPitchNear(pitch, distSinceLanding, -200.0f, 70.0f);
	return pitch;
}

static bool
IsExplosionFrame(int frm, int lastFrame)
{
	return frm >= 40 && frm <= lastFrame && frm & 1;
}

static float
FindPathPositionAhead(float pathPosition, float ahead, float totalLength)
{
	float pathPositionAhead = pathPosition + ahead;
	if(pathPositionAhead > totalLength)
		pathPositionAhead -= totalLength;
	return pathPositionAhead;
}

static void
MoveAirtrain(CPlane *plane)
{
	CFlightPath path = { pPathNodes, NumPathNodes, TotalLengthOfFlightPath };
	float pathPositionRear = PlanePathPosition[plane->m_nPlaneId] - 30.0f;
	if(pathPositionRear < 0.0f)
		pathPositionRear += TotalLengthOfFlightPath;
	float pathPosition = pathPositionRear + 30.0f;

	float pitch = FindPitch(pathPosition);


	// Advance current node to appropriate position
	int nextTrackNode;
	AdvancePlane(plane, path, pathPositionRear, nextTrackNode);
	bool bothOnGround = pPathNodes[plane->m_nCurPathNode].bOnGround && pPathNodes[nextTrackNode].bOnGround;
	if(PlanePathPosition[plane->m_nPlaneId] >= LandingPoint && OldPlanePathPosition[plane->m_nPlaneId] < LandingPoint)
		DMAudio.PlayOneShot(plane->m_audioEntityId, SOUND_PLANE_ON_GROUND, 0.0f);
	CVector posRear = FindPositionOnPath(path, plane->m_nCurPathNode, nextTrackNode, pathPositionRear);

	// Same for the front
	float pathPositionFront = FindPathPositionAhead(pathPositionRear, 60.0f, TotalLengthOfFlightPath);
	int curPathNodeFront = plane->m_nCurPathNode;
	int nextPathNodeFront;
	AdvancePathNode(path, pathPositionFront, curPathNodeFront, nextPathNodeFront);
	CVector posFront = FindPositionOnPath(path, curPathNodeFront, nextPathNodeFront, pathPositionFront);

	// And for another point 60 units in front of the plane, used to calculate roll
	float pathPositionFront2 = FindPathPositionAhead(pathPositionFront, 60.0f, TotalLengthOfFlightPath);
	int curPathNodeFront2 = plane->m_nCurPathNode;
	int nextPathNodeFront2;
	AdvancePathNode(path, pathPositionFront2, curPathNodeFront2, nextPathNodeFront2);
	CVector posFront2 = FindPositionOnPath(path, curPathNodeFront2, nextPathNodeFront2, pathPositionFront2);

	// Now set matrix
	plane->GetMatrix().SetTranslateOnly((posRear + posFront) / 2.0f);
	plane->GetMatrix().GetPosition().z += 4.3f;
	CVector fwd = posFront - posRear;
	fwd.Normalise();
	if(pitch != 0.0f){
		fwd.z += 0.4f*pitch;
		fwd.Normalise();
	}
	CVector fwd2 = posFront2 - posRear;
	fwd2.Normalise();
	CVector roll = CrossProduct(fwd, fwd2);
	CVector right = CrossProduct(fwd, CVector(0.0f, 0.0f, 1.0f));
	if(!bothOnGround)
		right.z += 3.0f*roll.z;
	SetPlaneAxes(plane->GetMatrix(), right, fwd);

	// Set speed
	plane->m_vecMoveSpeed = fwd*PlanePathSpeed[plane->m_nPlaneId]/60.0f;
	plane->m_fSpeed = PlanePathSpeed[plane->m_nPlaneId]/60.0f;
	plane->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);

	plane->m_isFarAway = !((posFront - TheCamera.GetPosition()).MagnitudeSqr2D() < sq(300.0f));
}

static void
RemoveLandedDrugRunCesna(CPlane *plane)
{
	if(CesnaMissionStatus == CESNA_STATUS_LANDED){
		pDrugRunCesna = nil;
		plane->FlagToDestroyWhenNextProcessed();
	}
}

static void
MoveCesna(CPlane *plane)
{
	float planePathPosition;
	float totalLengthOfFlightPath;
	CPlaneNode *pathNodes;
	float planePathSpeed;
	int numPathNodes;

	if(plane->m_bIsDrugRunCesna){
		planePathPosition = PlanePath3Position;
		totalLengthOfFlightPath = TotalLengthOfFlightPath3;
		pathNodes = pPath3Nodes;
		planePathSpeed = PlanePath3Speed;
		numPathNodes = NumPath3Nodes;
		RemoveLandedDrugRunCesna(plane);
	}else if(plane->m_bIsDropOffCesna){
		planePathPosition = PlanePath4Position;
		totalLengthOfFlightPath = TotalLengthOfFlightPath4;
		pathNodes = pPath4Nodes;
		planePathSpeed = PlanePath4Speed;
		numPathNodes = NumPath4Nodes;
		if(DropOffCesnaMissionStatus == CESNA_STATUS_LANDED){
			pDropOffCesna = nil;
			plane->FlagToDestroyWhenNextProcessed();
		}
	}else{
		planePathPosition = PlanePath2Position[plane->m_nPlaneId];
		totalLengthOfFlightPath = TotalLengthOfFlightPath2;
		pathNodes = pPath2Nodes;
		planePathSpeed = PlanePath2Speed[plane->m_nPlaneId];
		numPathNodes = NumPath2Nodes;
	}

	// Advance current node to appropriate position
	CFlightPath path = { pathNodes, numPathNodes, totalLengthOfFlightPath };
	float pathPositionRear = planePathPosition - 10.0f;
	if(pathPositionRear < 0.0f)
		pathPositionRear += totalLengthOfFlightPath;
	int nextTrackNode;
	AdvancePlane(plane, path, pathPositionRear, nextTrackNode);
	CVector posRear = FindPositionOnPath(path, plane->m_nCurPathNode, nextTrackNode, pathPositionRear);

	// Same for the front
	float pathPositionFront = FindPathPositionAhead(pathPositionRear, 20.0f, totalLengthOfFlightPath);
	int curPathNodeFront = plane->m_nCurPathNode;
	int nextPathNodeFront;
	AdvancePathNode(path, pathPositionFront, curPathNodeFront, nextPathNodeFront);
	CVector posFront = FindPositionOnPath(path, curPathNodeFront, nextPathNodeFront, pathPositionFront);

	// And for another point 30 units in front of the plane, used to calculate roll
	float pathPositionFront2 = FindPathPositionAhead(pathPositionFront, 30.0f, totalLengthOfFlightPath);
	int curPathNodeFront2 = plane->m_nCurPathNode;
	int nextPathNodeFront2;
	AdvancePathNode(path, pathPositionFront2, curPathNodeFront2, nextPathNodeFront2);
	CVector posFront2 = FindPositionOnPath(path, curPathNodeFront2, nextPathNodeFront2, pathPositionFront2);

	// Now set matrix
	plane->GetMatrix().SetTranslateOnly((posRear + posFront) / 2.0f);
	plane->GetMatrix().GetPosition().z += 1.0f;
	CVector fwd = posFront - posRear;
	fwd.Normalise();
	CVector fwd2 = posFront2 - posRear;
	fwd2.Normalise();
	CVector roll = CrossProduct(fwd, fwd2);
	CVector right = CrossProduct(fwd, CVector(0.0f, 0.0f, 1.0f));
	right.z += 3.0f*roll.z;
	SetPlaneAxes(plane->GetMatrix(), right, fwd);

	// Set speed
	plane->m_vecMoveSpeed = fwd*planePathSpeed/60.0f;
	plane->m_fSpeed = planePathSpeed/60.0f;
	plane->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);

	plane->m_isFarAway = !((posFront - TheCamera.GetPosition()).MagnitudeSqr2D() < sq(300.0f));
}

static void
FindAirtrainBlast(CPlane *plane, int frm, CVector &pos)
{
	if(frm & 1){
		pos.x = ((CGeneral::GetRandomNumber() & 0x3F) - 32) * 0.2f;
		pos.z = ((CGeneral::GetRandomNumber() & 0x3F) - 32) * 0.2f;
		pos.y = frm - 40;
		pos = plane->GetMatrix() * pos;
	}else{
		pos.x = ((CGeneral::GetRandomNumber() & 0x3F) - 32) * 0.2f;
		pos.z = ((CGeneral::GetRandomNumber() & 0x3F) - 32) * 0.2f;
		pos.y = 40 - frm;
		pos = plane->GetMatrix() * pos;
	}
}

static void
ExplodeAirtrain(CPlane *plane)
{
	int i;
	CVector pos;

	int frm = CTimer::GetFrameCounter() - plane->m_nFrameWhenHit;
	if(frm == 20){
		static int nFrameGen;
		CRGBA colors[8];

		CExplosion::AddExplosion(nil, FindPlayerPed(), EXPLOSION_HELI, plane->GetMatrix() * CVector(0.0f, 0.0f, 0.0f), 0);

		colors[0] = CRGBA(0, 0, 0, 255);
		colors[1] = CRGBA(224, 230, 238, 255);
		colors[2] = CRGBA(224, 230, 238, 255);
		colors[3] = CRGBA(0, 0, 0, 255);
		colors[4] = CRGBA(224, 230, 238, 255);
		colors[5] = CRGBA(0, 0, 0, 255);
		colors[6] = CRGBA(0, 0, 0, 255);
		colors[7] = CRGBA(224, 230, 238, 255);

		CVector dir;
		for(i = 0; i < 40; i++){
			dir.x = CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
			dir.y = CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
			dir.z = CGeneral::GetRandomNumberInRange(0.0f, 2.0f);
			int rotSpeed = CGeneral::GetRandomNumberInRange(10, 30);
			if(CGeneral::GetRandomNumber() & 1)
				rotSpeed = -rotSpeed;
			int f = ++nFrameGen & 3;
			CParticle::AddParticle(PARTICLE_HELI_DEBRIS, plane->GetMatrix() * CVector(0.0f, 0.0f, 0.0f), dir,
				nil, CGeneral::GetRandomNumberInRange(0.1f, 1.0f),
				colors[nFrameGen&7], rotSpeed, 0, f, 0);
		}
	}
	if(IsExplosionFrame(frm, 80)){
		FindAirtrainBlast(plane, frm, pos);
		CExplosion::AddExplosion(nil, FindPlayerPed(), EXPLOSION_HELI, pos, 0);
	}
	if(frm == 60)
		plane->bRenderScorched = true;
	if(frm == 82){
		TheCamera.SetFadeColour(255, 255, 255);
		TheCamera.Fade(0.0f, FADE_OUT);
		TheCamera.ProcessFade();
		TheCamera.Fade(1.0f, FADE_IN);
		plane->FlagToDestroyWhenNextProcessed();
	}
}

static void
ThrowCesnaDebris(CPlane *plane)
{
	int i;
	static int nFrameGen;
	CRGBA colors[8];

	CExplosion::AddExplosion(nil, FindPlayerPed(), EXPLOSION_HELI, plane->GetMatrix() * CVector(0.0f, 0.0f, 0.0f), 0);

	colors[0] = CRGBA(0, 0, 0, 255);
	colors[1] = CRGBA(224, 230, 238, 255);
	colors[2] = CRGBA(224, 230, 238, 255);
	colors[3] = CRGBA(0, 0, 0, 255);
	colors[4] = CRGBA(252, 66, 66, 255);
	colors[5] = CRGBA(0, 0, 0, 255);
	colors[6] = CRGBA(0, 0, 0, 255);
	colors[7] = CRGBA(252, 66, 66, 255);

	CVector dir;
	for(i = 0; i < 40; i++){
		dir.x = CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
		dir.y = CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
		dir.z = CGeneral::GetRandomNumberInRange(0.0f, 2.0f);
		int rotSpeed = CGeneral::GetRandomNumberInRange(30.0f, 20.0f);
		if(CGeneral::GetRandomNumber() & 1)
			rotSpeed = -rotSpeed;
		int f = ++nFrameGen & 3;
		CParticle::AddParticle(PARTICLE_HELI_DEBRIS, plane->GetMatrix() * CVector(0.0f, 0.0f, 0.0f), dir,
			nil, CGeneral::GetRandomNumberInRange(0.1f, 1.0f),
			colors[nFrameGen&7], rotSpeed, 0, f, 0);
	}
}

static void
ExplodeCesna(CPlane *plane)
{
	CVector pos;

	int frm = CTimer::GetFrameCounter() - plane->m_nFrameWhenHit;
	if(frm == 20){
		ThrowCesnaDebris(plane);
	}
	if(IsExplosionFrame(frm, 60)){
		if(frm & 1){
			pos.x = ((CGeneral::GetRandomNumber() & 0x3F) - 32) * 0.1f;
			pos.z = ((CGeneral::GetRandomNumber() & 0x3F) - 32) * 0.1f;
			pos.y = (frm - 40)*0.3f;
			pos = plane->GetMatrix() * pos;
		}else{
			pos.x = ((CGeneral::GetRandomNumber() & 0x3F) - 32) * 0.1f;
			pos.z = ((CGeneral::GetRandomNumber() & 0x3F) - 32) * 0.1f;
			pos.y = (40 - frm)*0.3f;
			pos = plane->GetMatrix() * pos;
		}
		CExplosion::AddExplosion(nil, FindPlayerPed(), EXPLOSION_HELI, pos, 0);
	}
	if(frm == 30)
		plane->bRenderScorched = true;
	if(frm == 62){
		TheCamera.SetFadeColour(200, 200, 200);
		TheCamera.Fade(0.0f, FADE_OUT);
		TheCamera.ProcessFade();
		TheCamera.Fade(1.0f, FADE_IN);
		DestroyCesna(plane);
	}
}

static void
MoveAlongPath(CPlane *plane)
{
	if(plane->GetModelIndex() == MI_AIRTRAIN){
		MoveAirtrain(plane);
	}else{
		MoveCesna(plane);
	}
}

void
CPlane::ProcessControl(void)
{
	// Explosion
	if(m_bHasBeenHit){
		// BUG: since this is all based on frames, you can skip the explosion processing when you go into the menu
		if(GetModelIndex() == MI_AIRTRAIN){
			ExplodeAirtrain(this);
		}else{
			ExplodeCesna(this);
		}
	}

	// Update plane position and speed
	if(IsPositionUpdateDue(this)){
		MoveAlongPath(this);
	}

	bIsInSafePosition = true;
	GetMatrix().UpdateRW();
	UpdateRwFrame();

	// Handle streaming and such
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());
	if(m_isFarAway){
		// Switch to LOD model
		SwitchToLODModel(this, mi);
	}else if(CStreaming::HasModelLoaded(GetModelIndex())){
		SwitchToHighDetailModel(this);
	}else{
		CStreaming::RequestModel(GetModelIndex(), STREAMFLAGS_DEPENDENCY);
	}
}

void
CPlane::PreRender(void)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());

	CVector lookVector = GetPosition() - TheCamera.GetPosition();
	float camDist = lookVector.Magnitude();
	if(camDist != 0.0f)
		lookVector *= 1.0f/camDist;
	else
		lookVector = CVector(1.0f, 0.0f, 0.0f);
	float behindness = DotProduct(lookVector, GetForward());

	// Wing lights
	if(behindness < 0.0f){
		// in front of plane
		CVector lightPos = mi->m_positions[PLANE_POS_LIGHT_RIGHT];
		CVector lightR = GetMatrix() * lightPos;
		CVector lightL = lightR;
		lightL -= GetRight()*2.0f*lightPos.x;

		float intensity = -0.6f*behindness + 0.4f;
		float size = 1.0f - behindness;

		if(behindness < -0.9f && camDist < 50.0f){
			// directly in front
			CCoronas::RegisterCorona((uintptr)this + 10, 255*intensity, 255*intensity, 255*intensity, 255,
				lightL, size, 240.0f,
				CCoronas::TYPE_NORMAL, CCoronas::FLARE_HEADLIGHTS, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
			CCoronas::RegisterCorona((uintptr)this + 11, 255*intensity, 255*intensity, 255*intensity, 255,
				lightR, size, 240.0f,
				CCoronas::TYPE_NORMAL, CCoronas::FLARE_HEADLIGHTS, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
		}else{
			CCoronas::RegisterCorona((uintptr)this + 10, 255*intensity, 255*intensity, 255*intensity, 255,
				lightL, size, 240.0f,
				CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
			CCoronas::RegisterCorona((uintptr)this + 11, 255*intensity, 255*intensity, 255*intensity, 255,
				lightR, size, 240.0f,
				CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
		}
	}

	// Tail light
	if(CTimer::GetTimeInMilliseconds() & 0x200){
		CVector pos = GetMatrix() * mi->m_positions[PLANE_POS_LIGHT_TAIL];

		CCoronas::RegisterCorona((uintptr)this + 12, 255, 0, 0, 255,
			pos, 1.0f, 120.0f,
			CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
	}
}

void
CPlane::Render(void)
{
	CEntity::Render();
}

#define CRUISE_SPEED (50.0f)
#define TAXI_SPEED (5.0f)

bool CPlane::HasDropOffCesnaBeenShotDown(void) { return DropOffCesnaMissionStatus == CESNA_STATUS_DESTROYED; }
