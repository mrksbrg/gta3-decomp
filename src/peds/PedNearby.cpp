#include "common.h"

#include "main.h"
#include "Pools.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Bones.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Fire.h"
#include "DMAudio.h"
#include "General.h"
#include "VisibilityPlugins.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Radar.h"
#include "PedPlacement.h"
#include "Shadows.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "Population.h"
#include "Pad.h"
#include "Phones.h"
#include "TrafficLights.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "WaterLevel.h"
#include "Timecycle.h"
#include "ParticleObject.h"
#include "Floater.h"
#include "Range2D.h"
#include "Wanted.h"
#include "SaveBuf.h"

CPed *gapTempPedList[50];
uint16 gnNumTempPedList;

#ifdef FIX_BUGS
static void
MakeRoomInTempPedList(CPed *ped)
{
	if( gnNumTempPedList == ARRAY_SIZE(gapTempPedList) - 1 )
	{
		gapTempPedList[gnNumTempPedList] = nil;
		ped->SortPeds(gapTempPedList, 0, gnNumTempPedList - 1);
		gnNumTempPedList = ARRAY_SIZE(ped->m_nearPeds);
	}
}
#endif

static void
CollectPedsOfSector(CPed *me, int x, int y)
{
	for (CPtrNode *pedPtrNode = CWorld::GetSector(x,y)->m_lists[ENTITYLIST_PEDS].first; pedPtrNode; pedPtrNode = pedPtrNode->next) {
		CPed *ped = (CPed*)pedPtrNode->item;
		if (ped != me && !ped->bInVehicle) {
			float dist = (ped->GetPosition() - me->GetPosition()).Magnitude2D();
			if (CPed::nThreatReactionRangeMultiplier * 30.0f > dist) {
#ifdef FIX_BUGS
				// If the gap ped list is full, sort it and truncate it
				// before pushing more unsorted peds
				MakeRoomInTempPedList(me);
#endif

				gapTempPedList[gnNumTempPedList] = ped;
				gnNumTempPedList++;
				// NOTE: We cannot absolutely fill the gap list, as the list is null-terminated before being passed to SortPeds
				assert(gnNumTempPedList < ARRAY_SIZE(gapTempPedList));
			}
		}
	}
}

static void
CheckIfPedIsFar(CPed *ped, CPed *nearPed, bool &removePed)
{
	if (nearPed) {
		if (nearPed->IsPointerValid()) {
			float distSqr = (ped->GetPosition() - nearPed->GetPosition()).MagnitudeSqr2D();
			if (distSqr > 900.0f)
				removePed = true;
		} else
			removePed = true;
	}
}

static void
RemoveNearPed(CPed *ped, int i)
{
	// If we arrive here, the ped we're checking isn't "near", so we should remove it.
	for (int j = i; j < ARRAY_SIZE(ped->m_nearPeds) - 1; j++) {
		ped->m_nearPeds[j] = ped->m_nearPeds[j + 1];
		ped->m_nearPeds[j + 1] = nil;
	}
	ped->m_nearPeds[ARRAY_SIZE(ped->m_nearPeds) - 1] = nil;
	ped->m_numNearPeds--;	
}

static void
ForgetDistantPeds(CPed *ped)
{
	for(int i = 0; i < ARRAY_SIZE(ped->m_nearPeds); ) {
		bool removePed = false;
		CheckIfPedIsFar(ped, ped->m_nearPeds[i], removePed);

		assert(i == ARRAY_SIZE(ped->m_nearPeds) - 1 || ped->m_nearPeds[i] || !ped->m_nearPeds[i+1]); // ensure nil comes after nil

		if (removePed) {
			RemoveNearPed(ped, i);
		} else
			i++;
	}
}

static void
TakeNearestPeds(CPed *me)
{
	for (me->m_numNearPeds = 0; me->m_numNearPeds < ARRAY_SIZE(me->m_nearPeds); me->m_numNearPeds++) {
		CPed *ped = gapTempPedList[me->m_numNearPeds];
		if (!ped)
			break;

		me->m_nearPeds[me->m_numNearPeds] = ped;
	}
	for (int pedToClear = me->m_numNearPeds; pedToClear < ARRAY_SIZE(me->m_nearPeds); pedToClear++)
		me->m_nearPeds[pedToClear] = nil;
}

static void
CollectPedsAround(CPed *me)
{
	CVector centre = me->CEntity::GetBoundCentre();
	CRect rect(centre.x - 20.0f,
		centre.y - 20.0f,
		centre.x + 20.0f,
		centre.y + 20.0f);
	int xstart = CWorld::GetSectorIndexX(rect.left);
	int ystart = CWorld::GetSectorIndexY(rect.top);
	int xend = CWorld::GetSectorIndexX(rect.right);
	int yend = CWorld::GetSectorIndexY(rect.bottom);
	gnNumTempPedList = 0;

	for(int y = ystart; y <= yend; y++) {
		for(int x = xstart; x <= xend; x++) {
			CollectPedsOfSector(me, x, y);
		}
	}
}

void
CPed::BuildPedLists(void)
{
	if (((CTimer::GetFrameCounter() + m_randomSeed) % 16) == 0) {
		CollectPedsAround(this);
		gapTempPedList[gnNumTempPedList] = nil;
		SortPeds(gapTempPedList, 0, gnNumTempPedList - 1);
		TakeNearestPeds(this);
	} else {
		ForgetDistantPeds(this);
	}
}

// Some kind of binary sort
void
CPed::SortPeds(CPed **list, int min, int max)
{
	if (min >= max)
		return;

	CVector leftDiff, rightDiff;
	CVector middleDiff = GetPosition() - list[(max + min) / 2]->GetPosition();
	float middleDist = middleDiff.Magnitude();

	int left = max;
	int right = min;
	while(right <= left){
		float rightDist, leftDist;
		do {
			rightDiff = GetPosition() - list[right]->GetPosition();
			rightDist = rightDiff.Magnitude();
		} while (middleDist > rightDist && ++right);

		do {
			leftDiff = GetPosition() - list[left]->GetPosition();
			leftDist = leftDiff.Magnitude();
		} while (middleDist < leftDist && left--);

		if (right <= left) {
			CPed *ped = list[right];
			list[right] = list[left];
			list[left] = ped;
			right++;
			left--;
		}
	}
	SortPeds(list, min, left);
	SortPeds(list, right, max);
}

static float
GetRadiusToAvoid(CEntity *object)
{
	float radius = object->GetBoundRadius();
	if (radius > 4.5f || radius < 1.0f)
		radius = 1.0f;
	return radius;
}

static bool
IsAtPhone(CPed *ped, CEntity *object)
{
	return ped->bRunningToPhone && gPhoneInfo.PhoneAtThisPosition(object->GetPosition());
}

void
CPed::CheckAroundForPossibleCollisions(void)
{
	CVector ourCentre, objCentre;
	CEntity *objects[8];
	int16 maxObject;

	if (CTimer::GetTimeInMilliseconds() <= m_nPedStateTimer)
		return;

	ourCentre = GetBoundCentre();

	CWorld::FindObjectsInRange(ourCentre, { 10.0f, true, &maxObject, 6, objects }, { false, true, false, true, false });
	for (int i = 0; i < maxObject; i++) {
		CEntity *object = objects[i];
		if (IsAtPhone(this, object))
			break;
		objCentre = object->GetBoundCentre();
		float radius = GetRadiusToAvoid(object);

		// Developers gave up calculating Z diff. later according to asm.
		float diff = CVector(ourCentre - objCentre).MagnitudeSqr2D();

		if (sq(radius + 1.0f) > diff)
			m_fRotationDest += DEGTORAD(22.5f);
	}
}

bool
CPed::IsPointerValid(void)
{
	int pedIndex = CPools::GetPedPool()->GetIndex(this) >> 8;
	if (pedIndex < 0 || pedIndex >= NUMPEDS)
		return false;

	if (m_entryInfoList.first || FindPlayerPed() == this)
		return true;

	return false;
}
