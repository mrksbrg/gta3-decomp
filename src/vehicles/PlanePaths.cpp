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

extern CPlaneNode *pPathNodes;
extern CPlaneNode *pPath2Nodes;
extern CPlaneNode *pPath3Nodes;
extern CPlaneNode *pPath4Nodes;
extern int32 NumPathNodes;
extern int32 NumPath2Nodes;
extern int32 NumPath3Nodes;
extern int32 NumPath4Nodes;
extern float TotalLengthOfFlightPath;
extern float TotalLengthOfFlightPath2;
extern float TotalLengthOfFlightPath3;
extern float TotalLengthOfFlightPath4;
extern float TotalDurationOfFlightPath;
extern float TotalDurationOfFlightPath2;
extern float TotalDurationOfFlightPath3;
extern float TotalDurationOfFlightPath4;
extern float LandingPoint;
extern float TakeOffPoint;
extern CPlaneInterpolationLine aPlaneLineBits[6];

extern int32 CesnaMissionStatus;

#define CRUISE_SPEED (50.0f)
#define TAXI_SPEED (5.0f)

static void
PlanFlight()
{
	float time = 0.0f;
	float position = 0.0f;
	// Start on ground with slow speed
	aPlaneLineBits[0].type = 1;
	aPlaneLineBits[0].time = time;
	aPlaneLineBits[0].position = position;
	aPlaneLineBits[0].speed = TAXI_SPEED;
	aPlaneLineBits[0].acceleration = 0.0f;
	float dist = (TakeOffPoint-600.0f) - position;
	time += dist/TAXI_SPEED;
	position += dist;

	// Accelerate to take off
	aPlaneLineBits[1].type = 2;
	aPlaneLineBits[1].time = time;
	aPlaneLineBits[1].position = position;
	aPlaneLineBits[1].speed = TAXI_SPEED;
	aPlaneLineBits[1].acceleration = 618.75f/600.0f;
	time += 600.0f/((CRUISE_SPEED+TAXI_SPEED)/2.0f);
	position += 600.0f;

	// Fly at cruise speed
	aPlaneLineBits[2].type = 1;
	aPlaneLineBits[2].time = time;
	aPlaneLineBits[2].position = position;
	aPlaneLineBits[2].speed = CRUISE_SPEED;
	aPlaneLineBits[2].acceleration = 0.0f;
	dist = LandingPoint - TakeOffPoint;
	time += dist/CRUISE_SPEED;
	position += dist;

	// Brake after landing
	aPlaneLineBits[3].type = 2;
	aPlaneLineBits[3].time = time;
	aPlaneLineBits[3].position = position;
	aPlaneLineBits[3].speed = CRUISE_SPEED;
	aPlaneLineBits[3].acceleration = -618.75f/600.0f;
	time += 600.0f/((CRUISE_SPEED+TAXI_SPEED)/2.0f);
	position += 600.0f;

	// Taxi
	aPlaneLineBits[4].type = 1;
	aPlaneLineBits[4].time = time;
	aPlaneLineBits[4].position = position;
	aPlaneLineBits[4].speed = TAXI_SPEED;
	aPlaneLineBits[4].acceleration = 0.0f;
	time += (TotalLengthOfFlightPath - position)/TAXI_SPEED;

	// end
	aPlaneLineBits[5].time = time;
	TotalDurationOfFlightPath = time;
}

static void
SpawnPlanes(int32 model)
{
	int i;

	for(i = 0; i < 3; i++){
		CPlane *plane = new CPlane(model, PERMANENT_VEHICLE);
		plane->GetMatrix().SetTranslate(0.0f, 0.0f, 0.0f);
		plane->SetStatus(STATUS_ABANDONED);
		plane->bIsLocked = true;
		plane->m_nPlaneId = i;
		plane->m_nCurPathNode = 0;
		CWorld::Add(plane);
	}
}

static void
LoadOtherFlightPaths()
{
	if(pPath2Nodes == nil){
		pPath2Nodes = CPlane::LoadPath("data\\paths\\flight2.dat", NumPath2Nodes, TotalLengthOfFlightPath2, true);
		TotalDurationOfFlightPath2 = TotalLengthOfFlightPath2/CRUISE_SPEED;
	}

	// Mission Cesna
	if(pPath3Nodes == nil){
		pPath3Nodes = CPlane::LoadPath("data\\paths\\flight3.dat", NumPath3Nodes, TotalLengthOfFlightPath3, false);
		TotalDurationOfFlightPath3 = TotalLengthOfFlightPath3/CRUISE_SPEED;
	}

	// Mission Cesna
	if(pPath4Nodes == nil){
		pPath4Nodes = CPlane::LoadPath("data\\paths\\flight4.dat", NumPath4Nodes, TotalLengthOfFlightPath4, false);
		TotalDurationOfFlightPath4 = TotalLengthOfFlightPath4/CRUISE_SPEED;
	}
}

static void
FindLandingAndTakeOffPoints()
{
	int i;

	LandingPoint = -1.0f;
	TakeOffPoint = -1.0f;
	bool lastOnGround = pPathNodes[NumPathNodes-1].bOnGround;
	for(i = 0; i < NumPathNodes; i++){
		if(pPathNodes[i].bOnGround && !lastOnGround)
			LandingPoint = pPathNodes[i].t;
		else if(!pPathNodes[i].bOnGround && lastOnGround)
			TakeOffPoint = pPathNodes[i].t;
		lastOnGround = pPathNodes[i].bOnGround;
	}
}

void
CPlane::InitPlanes(void)
{
	int i;

	CesnaMissionStatus = CESNA_STATUS_NONE;

	// Jumbo
	if(pPathNodes == nil){
		pPathNodes = LoadPath("data\\paths\\flight.dat", NumPathNodes, TotalLengthOfFlightPath, true);

		// Figure out which nodes are on ground
		CColPoint colpoint;
		CEntity *entity;
		for(i = 0; i < NumPathNodes; i++){
			if(CWorld::ProcessVerticalLine(pPathNodes[i].p, 1000.0f, { &colpoint, &entity, true, false, false, false, true, false }, nil)){
				pPathNodes[i].p.z = colpoint.point.z;
				pPathNodes[i].bOnGround = true;
			}else
				pPathNodes[i].bOnGround = false;
		}

		// Find lading and takeoff points
		FindLandingAndTakeOffPoints();

		// Animation
		PlanFlight();
	}

	// Dodo
	LoadOtherFlightPaths();

	CStreaming::LoadAllRequestedModels(false);
	CStreaming::RequestModel(MI_AIRTRAIN, 0);
	CStreaming::LoadAllRequestedModels(false);

	SpawnPlanes(MI_AIRTRAIN);


	CStreaming::RequestModel(MI_DEADDODO, 0);
	CStreaming::LoadAllRequestedModels(false);

	SpawnPlanes(MI_DEADDODO);
}

void
CPlane::Shutdown(void)
{
	delete[] pPathNodes;
	delete[] pPath2Nodes;
	delete[] pPath3Nodes;
	delete[] pPath4Nodes;
	pPathNodes = nil;
	pPath2Nodes = nil;
	pPath3Nodes = nil;
	pPath4Nodes = nil;
}

static void
EndPathAtLastNode(bool loop, bool isLastNode, float &l)
{
	if(!loop && isLastNode)
		l = 0.0f;
}

CPlaneNode*
CPlane::LoadPath(char const *filename, int32 &numNodes, float &totalLength, bool loop)
{
	int bp, lp;
	int i;

	CFileMgr::LoadFile(filename, work_buff, sizeof(work_buff), "r");
	*gString = '\0';
	for(bp = 0, lp = 0; work_buff[bp] != '\n'; bp++, lp++)
		gString[lp] = work_buff[bp];
	bp++;
	gString[lp] = '\0';
	sscanf(gString, "%d", &numNodes);
	CPlaneNode *nodes = new CPlaneNode[numNodes];

	for(i = 0; i < numNodes; i++){
		*gString = '\0';
		for(lp = 0; work_buff[bp] != '\n'; bp++, lp++)
			gString[lp] = work_buff[bp];
		bp++;
		// BUG: game doesn't terminate string
		gString[lp] = '\0';
		sscanf(gString, "%f %f %f", &nodes[i].p.x, &nodes[i].p.y, &nodes[i].p.z);
	}

	// Calculate length of segments and path
	totalLength = 0.0f;
	for(i = 0; i < numNodes; i++){
		nodes[i].t = totalLength;
		float l = (nodes[(i+1) % numNodes].p - nodes[i].p).Magnitude2D();
		EndPathAtLastNode(loop, i == numNodes-1, l);
		totalLength += l;
	}

	return nodes;
}
