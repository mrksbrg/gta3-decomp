#include "common.h"
#include "main.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "PedPlacement.h"
#include "Pad.h"
#include "WaterLevel.h"
#include "Automobile.h"
#include "World.h"

static bool
IsFreePlaceNearVehicle(CPed *ped, CVector &vehPos, CVector &potentialPos, CVector &adjustedPotentialPos)
{
	return CWorld::GetIsLineOfSightClear(vehPos, adjustedPotentialPos, { true, false, false, true, false, false, false })
		&& !CWorld::TestSphereAgainstWorld(potentialPos, 0.6f, ped, { true, false, false, true, false, false });
}

static bool
IsNoPlaceFree(bool putSomewhereClose, bool putNearVeh)
{
	return !putSomewhereClose && !putNearVeh;
}

// The nearest places found so far, near the vehicle and somewhere close
struct PlacesFound
{
	CVector posNearVeh;
	CVector posSomewhereClose;
	bool putNearVeh;
	bool putSomewhereClose;
	int smallestDistNearVeh;
	int smallestDistSomewhereClose;
};

static void
KeepNearestPlace(const CVector &potentialPos, float potentialChangeSqr, CVehicle *veh, PlacesFound &places)
{
	if (veh) {
		if (potentialChangeSqr < places.smallestDistNearVeh) {
			places.posNearVeh = potentialPos;
			places.putNearVeh = true;
			places.smallestDistNearVeh = potentialChangeSqr;
		}
	} else if (potentialChangeSqr < places.smallestDistSomewhereClose) {
		places.smallestDistSomewhereClose = potentialChangeSqr;
		places.posSomewhereClose = potentialPos;
		places.putSomewhereClose = true;
	}
}

bool
CPed::PositionPedOutOfCollision(void)
{
	CVehicle *veh;
	PlacesFound places = { CVector(), CVector(), false, false, 999, 999 };

	if (!m_pMyVehicle)
		return false;

	CVector vehPos = m_pMyVehicle->GetPosition();
	CVector potentialPos;
	potentialPos.y = GetPosition().y - 3.5f;
	potentialPos.z = GetPosition().z;

	for (int yTry = 0; yTry < 15; yTry++) {
		potentialPos.x = GetPosition().x - 3.5f;

		for (int xTry = 0; xTry < 15; xTry++) {
			CPedPlacement::FindZCoorForPed(&potentialPos);
			CVector distVec = potentialPos - vehPos;
			float dist = distVec.Magnitude();

			// Makes close distances bigger for some reason.
			float mult = (0.6f + dist) / dist;
			CVector adjustedPotentialPos = distVec * mult + vehPos;
			if (IsFreePlaceNearVehicle(this, vehPos, potentialPos, adjustedPotentialPos)) {

				float potentialChangeSqr = (potentialPos - GetPosition()).MagnitudeSqr();
				veh = (CVehicle*)CWorld::TestSphereAgainstWorld(potentialPos, 0.6f, this, { false, true, false, false, false, false });
				KeepNearestPlace(potentialPos, potentialChangeSqr, veh, places);
			}
			potentialPos.x += 0.5f;
		}
		potentialPos.y += 0.5f;
	}

	if (IsNoPlaceFree(places.putSomewhereClose, places.putNearVeh))
		return false;

	// We refrain from using posNearVeh, probably because of it may be top of the vehicle.
	if (places.putSomewhereClose) {
		SetPosition(places.posSomewhereClose);
	} else {
		CVector vehSize = veh->GetModelInfo()->GetColModel()->boundingBox.max;
		places.posNearVeh.z += vehSize.z;
		SetPosition(places.posNearVeh);
	}
	return true;
}
