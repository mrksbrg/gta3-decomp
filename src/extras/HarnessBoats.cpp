#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "drift": use it with "boat=". Every 60 frames another boat lies near that of the player: on its way without physics, at
// anchor, on fire, smoking with a driver, falling into the water, hit hard, or a wreck. The boat of the player is hit too, and now and then
// the camera looks from above.
enum { DRIFT_SIMPLE, DRIFT_ANCHOR, DRIFT_FIRE, DRIFT_SMOKE, DRIFT_FALL, DRIFT_HIT, DRIFT_WRECK, DRIFT_FAR, NUM_DRIFTS };
static CBoat *gDriftBoat;

static void
RemoveDriftBoat(void)
{
	CBoat *boat = gDriftBoat;
	gDriftBoat = nil;
	if(boat == nil)
		return;
	CWorld::Remove(boat);
	delete boat;
}

static bool
IsDrift(int32 turn, int32 kind)
{
	return turn % NUM_DRIFTS == kind;
}

static bool
FindDryPlace(const CVector &from, CVector &spot)
{
	float level;
	for(int32 i = 0; i < 256; i++){
		float angle = i*TWOPI/16.0f, dist = 40.0f + i/16*25.0f;
		spot = from + CVector(dist*Cos(angle), dist*Sin(angle), 0.0f);
		if(!CWaterLevel::GetWaterLevelNoWaves(spot.x, spot.y, spot.z, &level))
			return true;
	}
	return false;
}

// false if this is no place for the boat of this turn
static bool
FindDriftPlace(CVehicle *own, int32 turn, CVector &spot)
{
	float dist = IsDrift(turn, DRIFT_FAR) ? 170.0f : 25.0f;
	spot = own->GetPosition() + own->GetForward()*dist + own->GetRight()*(turn & 1 ? 8.0f : -8.0f);
	bool dry = IsDrift(turn, DRIFT_WRECK) && turn / NUM_DRIFTS & 1;
	if(dry && !FindDryPlace(own->GetPosition(), spot))
		return false;
	float level = 5.0f;
	bool wet = CWaterLevel::GetWaterLevelNoWaves(spot.x, spot.y, spot.z, &level);
	spot.z = level + (IsDrift(turn, DRIFT_FALL) ? 25.0f : 0.5f);
	return wet || dry;
}

static CBoat*
AddDriftBoat(CVehicle *own, int32 turn)
{
	static const int32 models[] = { MI_SPEEDER, MI_REEFER, MI_PREDATOR };
	int32 model = models[turn % ARRAY_SIZE(models)];
	CVector spot;
	if(!LoadModel(model) || !FindDriftPlace(own, turn, spot))
		return nil;
	CBoat *boat = new CBoat(model, MISSION_VEHICLE);
	boat->SetPosition(spot);
	boat->SetOrientation(0.0f, 0.0f, turn*0.7f);
	boat->SetStatus(STATUS_ABANDONED);
	CWorld::Add(boat);
	gDriftBoat = boat;
	boat->RegisterReference((CEntity**)&gDriftBoat);
	return boat;
}

static void
GiveDriver(CBoat *boat)
{
	boat->VehicleCreatedBy = RANDOM_VEHICLE; // only those get one
	boat->SetUpDriver();
	boat->VehicleCreatedBy = MISSION_VEHICLE;
}

struct Drift
{
	CBoat *boat;
	CVehicle *own;
	bool odd; // every other round
};

static void
DriftSimple(const Drift &drift)
{
	drift.boat->SetStatus(STATUS_SIMPLE);
	drift.boat->SetMoveSpeed(drift.boat->GetForward()*0.1f);
	drift.boat->bHasHitWall = true;
}

static void
DriftAtAnchor(const Drift &drift)
{
	drift.boat->m_bIsAnchored = true;
	drift.boat->SetMoveSpeed(0.05f, 0.02f, 0.0f);
	drift.boat->SetTurnSpeed(0.0f, 0.0f, 0.02f);
}

static void
DriftOnFire(const Drift &drift)
{
	drift.boat->m_fHealth = 140.0f;
	drift.boat->m_fDamage = drift.odd ? 0.0f : 4000.0f;
	drift.boat->SetMoveSpeed(0.0f, 0.1f, 0.05f);
}

static void
DriftWithSmoke(const Drift &drift)
{
	CBoat *boat = drift.boat;
	boat->SetStatus(STATUS_PHYSICS);
	GiveDriver(boat);
	boat->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_ASTHECROWSWIMS;
	boat->AutoPilot.m_nCruiseSpeed = 20;
	boat->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	boat->AutoPilot.m_vecDestinationCoors = drift.own->GetPosition();
	boat->bEngineOn = true;
	boat->m_fHealth = drift.odd ? 300.0f : 500.0f;
}

static void
DriftFarAway(const Drift &drift)
{
	drift.boat->SetMoveSpeed(0.1f, 0.1f, 0.0f);
	drift.boat->SetTurnSpeed(0.0f, 0.0f, 0.02f);
	if(drift.odd) // on an island that is not loaded
		drift.boat->m_nZoneLevel = LEVEL_SUBURBAN;
}

static void
DriftAsWreck(const Drift &drift)
{
	if(drift.odd){ // on land; one without a driver would do nothing so far away
		drift.boat->SetStatus(STATUS_PHYSICS);
		drift.boat->bBoatInWater = true;
		return;
	}
	drift.boat->SetStatus(STATUS_WRECKED);
	drift.boat->SetMoveSpeed(0.2f, 0.0f, 0.0f);
}

static void
SetDrift(CBoat *boat, CVehicle *own, int32 turn)
{
	static const struct { int32 kind; void (*set)(const Drift &drift); } drifts[] = {
		{ DRIFT_SIMPLE, DriftSimple }, { DRIFT_ANCHOR, DriftAtAnchor }, { DRIFT_FIRE, DriftOnFire }, { DRIFT_SMOKE, DriftWithSmoke },
		{ DRIFT_HIT, [](const Drift &drift) { GiveDriver(drift.boat); } }, { DRIFT_FAR, DriftFarAway }, { DRIFT_WRECK, DriftAsWreck }
	};
	bool odd = turn / NUM_DRIFTS & 1;
	if(!IsDrift(turn, DRIFT_ANCHOR) || odd)
		boat->m_fOrientation = 1.0f; // as if it had been at anchor
	boat->bBoatInWater = false; // it has to find out
	boat->bPropellerInWater = false;
	for(const auto &drift : drifts)
		if(IsDrift(turn, drift.kind))
			drift.set({ boat, own, odd });
}

// As much of a hit as gives this damage.
static void
HitBoat(CVehicle *boat, float damage)
{
	if(boat->pHandling->fCollisionDamageMultiplier > 0.0f)
		boat->m_fDamageImpulse = damage / boat->pHandling->fCollisionDamageMultiplier;
}

static void
HashBoat(CBoat *boat)
{
	const CVector *vectors[] = { &boat->GetPosition(), &boat->GetForward(), &boat->m_vecMoveSpeed, &boat->m_vecTurnSpeed };
	for(int32 i = 0; i < ARRAY_SIZE(vectors); i++){
		gDriftHash.F(vectors[i]->x);
		gDriftHash.F(vectors[i]->y);
		gDriftHash.F(vectors[i]->z);
	}
	gDriftHash.F(boat->m_fHealth);
	gDriftHash.F(boat->m_fDamage);
	gDriftHash.I32(boat->bHasHitWall);
	gDriftHash.F(boat->m_fOrientation);
	gDriftHash.F(boat->m_fVolumeUnderWater);
	gDriftHash.I32(boat->m_bIsAnchored);
	gDriftHash.I32(boat->bBoatInWater);
	gDriftHash.I32(boat->bPropellerInWater);
	gDriftHash.I32(boat->bIsInWater);
	gDriftHash.I32(boat->GetStatus());
	gDriftHash.I32(EntityRef(boat->m_pSetOnFireEntity));
}

static void
StartDrift(CVehicle *own, int32 turn)
{
	RemoveDriftBoat();
	CBoat *boat = AddDriftBoat(own, turn);
	if(boat)
		SetDrift(boat, own, turn);
	DebugCamMode = turn % 7 == 3 ? CCam::MODE_TOPDOWN : CCam::MODE_NONE;
	if(gTrace)
		fprintf(gTrace, "# drift %d %d at frame %d: %s\n", turn % NUM_DRIFTS, turn / NUM_DRIFTS, gFrame, boat ? "ok" : "no");
}

static const float aBoatDamages[] = { 20.0f, 30.0f, 70.0f, 400.0f, 5000.0f };

static void
HitDriftBoat(CVehicle *own, int32 hit)
{
	gDriftBoat->bTakeLessDamage = hit % 4 == 1;
	gDriftBoat->bCollisionProof = hit % 6 == 5;
	HitBoat(gDriftBoat, aBoatDamages[hit % ARRAY_SIZE(aBoatDamages)]);
	gDriftBoat->m_pDamageEntity = own;
}

static void
HitBoats(CVehicle *own, int32 turn, int32 hit)
{
	own->m_fHealth = hit % 3 == 0 ? 200.0f : 1000.0f; // the player goes on
	own->bTakeLessDamage = hit % 4 == 1;
	HitBoat(own, aBoatDamages[hit % (ARRAY_SIZE(aBoatDamages) - 2)]);
	if(gDriftBoat && IsDrift(turn, DRIFT_HIT))
		HitDriftBoat(own, hit);
}

void
UpdateDrift(void)
{
	enum { DRIFT_FRAMES = 60 };
	int32 frame = ViewFrame();
	CVehicle *own = FindPlayerVehicle();
	bool sails = own && own->IsBoat();
	if(frame < 0 || !sails)
		return;
	int32 turn = frame / DRIFT_FRAMES, step = frame % DRIFT_FRAMES;
	if(step == 0)
		StartDrift(own, turn);
	if(step % 10 == 5)
		HitBoats(own, turn, step / 10 + turn);
	HashBoat((CBoat*)own);
	if(gDriftBoat)
		HashBoat(gDriftBoat);
}

} // namespace harness

#endif
