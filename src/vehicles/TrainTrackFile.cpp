#include "common.h"
#include "main.h"
#include "Timer.h"
#include "ModelIndices.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "Pad.h"
#include "Camera.h"
#include "Coronas.h"
#include "World.h"
#include "Ped.h"
#include "DMAudio.h"
#include "HandlingMgr.h"
#include "Train.h"
#include "AudioScriptObject.h"

static void
MoveNodesFromCenter(CTrainNode **nodes, int16 *numNodes, float toCenter)
{
	CVector fwd;
	int i;

	for(i = 0; i < *numNodes; i++){
		if(i == *numNodes-1)
			fwd = (*nodes)[0].p - (*nodes)[i].p;
		else
			fwd = (*nodes)[i+1].p - (*nodes)[i].p;
		CVector right = CrossProduct(fwd, CVector(0.0f, 0.0f, 1.0f));
		right.Normalise();
		(*nodes)[i].p -= right*toCenter;
	}
}

static void
CalculateLengthOfTrack(CTrainNode **nodes, int16 *numNodes, float *totalLength)
{
	int i;

	float t = 0.0f;
	for(i = 0; i < *numNodes; i++){
		(*nodes)[i].t = t;
		t += ((*nodes)[(i+1) % (*numNodes)].p - (*nodes)[i].p).Magnitude2D();
	}
	*totalLength = t;
}

static void
ReadLineOfTrack(int &bp)
{
	int lp;
	*gString = '\0';
	for(lp = 0; work_buff[bp] != '\n'; bp++, lp++)
		gString[lp] = work_buff[bp];
	bp++;
	// BUG: game doesn't terminate string
	gString[lp] = '\0';
}

static void
ReadNodesOfTrack(CTrainNode **nodes, int16 *numNodes, int &bp)
{
	int i;

	for(i = 0; i < *numNodes; i++){
		ReadLineOfTrack(bp);
		sscanf(gString, "%f %f %f", &(*nodes)[i].p.x, &(*nodes)[i].p.y, &(*nodes)[i].p.z);
	}
}

// How many stations a line has, and how far from the start of the track each of them is
struct StationsOfLine
{
	int32 number;
	float *dists;
};

static void
PlanStops(const StationsOfLine &stations, const float *totalLength, float *totalDuration, CTrainInterpolationLine *interpLines)
{
	int i;

	float position = 0.0f;
	float time = 0.0f;
	int j = 0;
	for(i = 0; i < stations.number; i++){
		// Start at full speed
		interpLines[j].type = 1;
		interpLines[j].time = time;
		interpLines[j].position = position;
		interpLines[j].speed = 15.0f;
		interpLines[j].acceleration = 0.0f;
		j++;
		// distance to next keyframe
		float dist = (stations.dists[i]-40.0f) - position;
		time += dist/15.0f;
		position += dist;

		// Now slow down 40 units before stop
		interpLines[j].type = 2;
		interpLines[j].time = time;
		interpLines[j].position = position;
		interpLines[j].speed = 15.0f;
		interpLines[j].acceleration = -45.0f/32.0f;
		j++;
		time += 80.0f/15.0f;
		position += 40.0f;	// at station

		// stopping
		interpLines[j].type = 0;
		interpLines[j].time = time;
		interpLines[j].position = position;
		interpLines[j].speed = 0.0f;
		interpLines[j].acceleration = 0.0f;
		j++;
		time += 25.0f;

		// accelerate again
		interpLines[j].type = 2;
		interpLines[j].time = time;
		interpLines[j].position = position;
		interpLines[j].speed = 0.0f;
		interpLines[j].acceleration = 45.0f/32.0f;
		j++;
		time += 80.0f/15.0f;
		position += 40.0f;	// after station
	}
	// last keyframe
	interpLines[j].type = 1;
	interpLines[j].time = time;
	interpLines[j].position = position;
	interpLines[j].speed = 15.0f;
	interpLines[j].acceleration = 0.0f;
	j++;
	*totalDuration = time + (*totalLength - position)/15.0f;

	// end
	interpLines[j].time = *totalDuration;
}

void
CTrain::ReadAndInterpretTrackFile(Const char *filename, CTrainNode **nodes, int16 *numNodes, int32 numStations, float *stationDists,
		float *totalLength, float *totalDuration, CTrainInterpolationLine *interpLines, bool rightRail)
{
	bool readingFile = false;
	int bp;
	int i, tmp;

	if(*nodes == nil){
		readingFile = true;

		CFileMgr::LoadFile(filename, work_buff, sizeof(work_buff), "r");
		bp = 0;
		ReadLineOfTrack(bp);
		sscanf(gString, "%d", &tmp);
		*numNodes = tmp;
		*nodes = new CTrainNode[*numNodes];

		ReadNodesOfTrack(nodes, numNodes, bp);

		// Coordinates are of one of the rails, but we want the center
		float toCenter = rightRail ? 0.9f : -0.9f;
		MoveNodesFromCenter(nodes, numNodes, toCenter);
	}

	// Calculate length of segments and track
	CalculateLengthOfTrack(nodes, numNodes, totalLength);

	// Find correct z values
	if(readingFile){
		CColPoint colpoint;
		CEntity *entity;
		for(i = 0; i < *numNodes; i++){
			CVector p = (*nodes)[i].p;
			p.z += 1.0f;
			if(CWorld::ProcessVerticalLine(p, p.z-0.5f, colpoint, entity, true, false, false, false, true, false, nil))
				(*nodes)[i].p.z = colpoint.point.z;
			(*nodes)[i].p.z += 0.2f;
		}
	}

	// Create animation for stopping at stations
	// TODO: figure out magic numbers?
	PlanStops({ numStations, stationDists }, totalLength, totalDuration, interpLines);
}
