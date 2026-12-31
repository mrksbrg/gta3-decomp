#include "common.h"
#include "Restart.h"
#include "SaveBuf.h"
#include "Zones.h"
#include "PathFind.h"

static void
FindClosestHospitalOnLevel(const CVector &pos, eLevelName curlevel, float &fMinDist, int &closestPoint)
{
	for (int i = 0; i < CRestart::NumberOfHospitalRestarts; i++) {
		if (CTheZones::FindZoneForPoint(CRestart::HospitalRestartPoints[i]) == (CRestart::OverrideHospitalLevel != LEVEL_GENERIC ? CRestart::OverrideHospitalLevel : curlevel)) {
			float dist = (pos - CRestart::HospitalRestartPoints[i]).MagnitudeSqr();
			if (fMinDist >= dist) {
				fMinDist = dist;
				closestPoint = i;
			}
		}
	}
}

void
CRestart::FindClosestHospitalRestartPoint(const CVector &pos, CVector *outPos, float *outHeading)
{
	if (bOverrideRestart) {
		*outPos = OverridePosition;
		*outHeading = OverrideHeading;
		CancelOverrideRestart();
		return;
	}

	eLevelName curlevel = CTheZones::FindZoneForPoint(pos);
	float fMinDist = SQR(4000.0f);
	int closestPoint = NUM_RESTART_POINTS;

	// find closest point on this level
	FindClosestHospitalOnLevel(pos, curlevel, fMinDist, closestPoint);

	// if we didn't find anything, find closest point on any level
	if (closestPoint == NUM_RESTART_POINTS) {
		for (int i = 0; i < NumberOfHospitalRestarts; i++) {
			float dist = (pos - HospitalRestartPoints[i]).MagnitudeSqr();
			if (fMinDist >= dist) {
				fMinDist = dist;
				closestPoint = i;
			}
		}
	}

	// if we still didn't find anything, find closest path node
	if (closestPoint == NUM_RESTART_POINTS) {
		*outPos = ThePaths.m_pathNodes[ThePaths.FindNodeClosestToCoors(pos, { PATH_PED, 999999.9f })].GetPosition();
		*outHeading = 0.0f;
		printf("Couldn't find a hospital restart zone near the player %f %f %f->%f %f %f\n", pos.x, pos.y, pos.z, outPos->x, outPos->y, outPos->z);
	} else {
		*outPos = HospitalRestartPoints[closestPoint];
		*outHeading = HospitalRestartHeadings[closestPoint];
	}
}

static void
SetPoliceRestartPoint(int closestPoint, CVector *outPos, const CVector &pos, float *outHeading)
{
	if (closestPoint == NUM_RESTART_POINTS) {
		printf("Couldn't find a police restart zone near the player\n");
		*outPos = ThePaths.m_pathNodes[ThePaths.FindNodeClosestToCoors(pos, { PATH_PED, 999999.9f })].GetPosition();
		*outHeading = 0.0f;
	} else {
		*outPos = CRestart::PoliceRestartPoints[closestPoint];
		*outHeading = CRestart::PoliceRestartHeadings[closestPoint];
	}
}

static int
FindClosestPoliceStation(const CVector &pos, float fMinDist, int closestPoint)
{
	for (int i = 0; i < CRestart::NumberOfPoliceRestarts; i++) {
		float dist = (pos - CRestart::PoliceRestartPoints[i]).MagnitudeSqr();
		if (fMinDist >= dist) {
			fMinDist = dist;
			closestPoint = i;
		}
	}
	return closestPoint;
}

void
CRestart::FindClosestPoliceRestartPoint(const CVector &pos, CVector *outPos, float *outHeading)
{
	if (bOverrideRestart) {
		*outPos = OverridePosition;
		*outHeading = OverrideHeading;
		CancelOverrideRestart();
		return;
	}

	eLevelName curlevel = CTheZones::FindZoneForPoint(pos);
	float fMinDist = SQR(4000.0f);
	int closestPoint = NUM_RESTART_POINTS;

	// find closest point on this level
	for (int i = 0; i < NumberOfPoliceRestarts; i++) {
		if (CTheZones::FindZoneForPoint(PoliceRestartPoints[i]) == (OverridePoliceStationLevel != LEVEL_GENERIC ? OverridePoliceStationLevel : curlevel)) {
			float dist = (pos - PoliceRestartPoints[i]).MagnitudeSqr();
			if (fMinDist >= dist) {
				fMinDist = dist;
				closestPoint = i;
			}
		}
	}

	// if we didn't find anything, find closest point on any level
	if (closestPoint == NUM_RESTART_POINTS) {
		closestPoint = FindClosestPoliceStation(pos, fMinDist, closestPoint);
	}

	// if we still didn't find anything, find closest path node
	SetPoliceRestartPoint(closestPoint, outPos, pos, outHeading);
}
