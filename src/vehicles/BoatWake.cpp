#include "common.h"
#include "main.h"
#include "General.h"
#include "Timecycle.h"
#include "HandlingMgr.h"
#include "CarCtrl.h"
#include "RwHelper.h"
#include "ModelIndices.h"
#include "VisibilityPlugins.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Darkel.h"
#include "Explosion.h"
#include "Particle.h"
#include "WaterLevel.h"
#include "Floater.h"
#include "World.h"
#include "Pools.h"
#include "Pad.h"
#include "Boat.h"
#include "SaveBuf.h"

extern float WAKE_LIFETIME;
extern float fShapeLength;
extern float fShapeTime;
extern float fRangeMult;
extern float fTimeMult;

// The wake of a boat, and the sector that it may reach
struct WakeAtSector
{
	CBoat *pBoat;
	int32 i;
	CVector2D sector;
	float fSize;
};

static void
NoteWakeAtSector(const WakeAtSector &wake, CBoat **apBoats, uint8 &numVerts)
{
	for ( int j = 0; j < wake.pBoat->m_nNumWakePoints; j++ )
	{
		 float fDist = (WAKE_LIFETIME - wake.pBoat->m_afWakePointLifeTime[j]) * fShapeTime + float(j) * fShapeLength + wake.fSize;
			 
		 if ( Abs(wake.pBoat->m_avec2dWakePoints[j].x - wake.sector.x) < fDist
			&& Abs(wake.pBoat->m_avec2dWakePoints[wake.i].y - wake.sector.y) < fDist )
		 {
			 apBoats[numVerts] = wake.pBoat;
			 numVerts = 1; // += ?
			 return;
		 }
	}
}

bool
CBoat::IsSectorAffectedByWake(CVector2D sector, float fSize, CBoat **apBoats)
{
	uint8 numVerts = 0;
	
	if ( apFrameWakeGeneratingBoats[0] == NULL )
		return false;
	
	for ( int32 i = 0; i < 4; i++ )
	{
		CBoat *pBoat = apFrameWakeGeneratingBoats[i];
		if ( !pBoat )
			break;
		
		NoteWakeAtSector({ pBoat, i, sector, fSize }, apBoats, numVerts);
	}
	
	return numVerts != 0;
}

float
CBoat::IsVertexAffectedByWake(CVector vecVertex, CBoat *pBoat)
{
	for ( int i = 0; i < pBoat->m_nNumWakePoints; i++ )
	{
		float fMaxDist = (WAKE_LIFETIME - pBoat->m_afWakePointLifeTime[i]) * fShapeTime + float(i) * fShapeLength;
		
		CVector2D vecDist = pBoat->m_avec2dWakePoints[i] - CVector2D(vecVertex);
		
		float fDist = vecDist.MagnitudeSqr();
		
		if ( fDist < SQR(fMaxDist) )
			return 1.0f - Min(fRangeMult * Sqrt(fDist / SQR(fMaxDist)) + (WAKE_LIFETIME - pBoat->m_afWakePointLifeTime[i]) * fTimeMult, 1.0f);
	}

	return 0.0f;
}

static void
ReplaceBoatWithShorterWake(CBoat *boat, int16 nNumWakePoints)
{
	int16 frameId2 = -1;
	for (int16 j = 0; j < ARRAY_SIZE(CBoat::apFrameWakeGeneratingBoats); j++) {
		if (CBoat::apFrameWakeGeneratingBoats[j]->m_nNumWakePoints < nNumWakePoints) {
			frameId2 = j;
			nNumWakePoints = CBoat::apFrameWakeGeneratingBoats[j]->m_nNumWakePoints;
		}
	}

	if (frameId2 != -1)
		CBoat::apFrameWakeGeneratingBoats[frameId2] = boat;
}

static void
AddBoatToFrameList(CBoat *boat, int16 &frameId)
{
	int16 nNumWakePoints = boat->m_nNumWakePoints;
	if (nNumWakePoints != 0) {
		if (frameId >= ARRAY_SIZE(CBoat::apFrameWakeGeneratingBoats)) {
			ReplaceBoatWithShorterWake(boat, nNumWakePoints);
		} else {
			CBoat::apFrameWakeGeneratingBoats[frameId++] = boat;
		}
	}
}

void
CBoat::FillBoatList()
{
	int16 frameId = 0;
	
	apFrameWakeGeneratingBoats[0] = nil;
	apFrameWakeGeneratingBoats[1] = nil;
	apFrameWakeGeneratingBoats[2] = nil;
	apFrameWakeGeneratingBoats[3] = nil;

	for (int i = CPools::GetVehiclePool()->GetSize() - 1; i >= 0; i--) {
		CBoat *boat = (CBoat *)(CPools::GetVehiclePool()->GetSlot(i));
		if (boat && boat->m_vehType == VEHICLE_TYPE_BOAT) {
			AddBoatToFrameList(boat, frameId);
		}
	}
}
