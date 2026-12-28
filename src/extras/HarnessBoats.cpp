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

static CBoat*
AddDriftBoat(CVehicle *own, int32 turn)
{
	static const int32 models[] = { MI_SPEEDER, MI_REEFER, MI_PREDATOR };
	int32 model = models[turn % ARRAY_SIZE(models)];
	CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if(!CStreaming::HasModelLoaded(model))
		return nil;
	float dist = IsDrift(turn, DRIFT_FAR) ? 170.0f : 25.0f;
	CVector spot = own->GetPosition() + own->GetForward()*dist + own->GetRight()*(turn & 1 ? 8.0f : -8.0f);
	float level;
	bool dry = IsDrift(turn, DRIFT_WRECK) && turn / NUM_DRIFTS & 1;
	if(dry && !FindDryPlace(own->GetPosition(), spot))
		return nil;
	if(!CWaterLevel::GetWaterLevelNoWaves(spot.x, spot.y, spot.z, &level)){
		if(!dry)
			return nil;
		level = 5.0f;
	}
	spot.z = level + (IsDrift(turn, DRIFT_FALL) ? 25.0f : 0.5f);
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

static void
SetDrift(CBoat *boat, CVehicle *own, int32 turn)
{
	int32 round = turn / NUM_DRIFTS;
	if(turn % NUM_DRIFTS != DRIFT_ANCHOR || round & 1)
		boat->m_fOrientation = 1.0f; // as if it had been at anchor
	boat->bBoatInWater = false; // it has to find out
	boat->bPropellerInWater = false;
	switch(turn % NUM_DRIFTS){
	case DRIFT_SIMPLE:
		boat->SetStatus(STATUS_SIMPLE);
		boat->SetMoveSpeed(boat->GetForward()*0.1f);
		boat->bHasHitWall = true;
		break;
	case DRIFT_ANCHOR:
		boat->m_bIsAnchored = true;
		boat->SetMoveSpeed(0.05f, 0.02f, 0.0f);
		boat->SetTurnSpeed(0.0f, 0.0f, 0.02f);
		break;
	case DRIFT_FIRE:
		boat->m_fHealth = 140.0f;
		boat->m_fDamage = round & 1 ? 0.0f : 4000.0f;
		boat->SetMoveSpeed(0.0f, 0.1f, 0.05f);
		break;
	case DRIFT_SMOKE:
		boat->SetStatus(STATUS_PHYSICS);
		GiveDriver(boat);
		boat->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_ASTHECROWSWIMS;
		boat->AutoPilot.m_nCruiseSpeed = 20;
		boat->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		boat->AutoPilot.m_vecDestinationCoors = own->GetPosition();
		boat->bEngineOn = true;
		boat->m_fHealth = round & 1 ? 300.0f : 500.0f;
		break;
	case DRIFT_HIT: GiveDriver(boat); break;
	case DRIFT_FAR:
		boat->SetMoveSpeed(0.1f, 0.1f, 0.0f);
		boat->SetTurnSpeed(0.0f, 0.0f, 0.02f);
		if(round & 1) // on an island that is not loaded
			boat->m_nZoneLevel = LEVEL_SUBURBAN;
		break;
	case DRIFT_WRECK:
		if(round & 1){ // on land; one without a driver would do nothing so far away
			boat->SetStatus(STATUS_PHYSICS);
			boat->bBoatInWater = true;
			break;
		}
		boat->SetStatus(STATUS_WRECKED);
		boat->SetMoveSpeed(0.2f, 0.0f, 0.0f);
		break;
	default: break;
	}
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

void
UpdateDrift(void)
{
	enum { DRIFT_FRAMES = 60 };
	static const float damages[] = { 20.0f, 30.0f, 70.0f, 400.0f, 5000.0f };
	int32 frame = ViewFrame();
	CVehicle *own = FindPlayerVehicle();
	if(frame < 0 || own == nil || !own->IsBoat())
		return;
	int32 turn = frame / DRIFT_FRAMES, step = frame % DRIFT_FRAMES;
	if(step == 0){
		RemoveDriftBoat();
		CBoat *boat = AddDriftBoat(own, turn);
		if(boat)
			SetDrift(boat, own, turn);
		DebugCamMode = turn % 7 == 3 ? CCam::MODE_TOPDOWN : CCam::MODE_NONE;
		if(gTrace)
			fprintf(gTrace, "# drift %d %d at frame %d: %s\n", turn % NUM_DRIFTS, turn / NUM_DRIFTS, gFrame, boat ? "ok" : "no");
	}
	if(step % 10 == 5){
		int32 hit = step / 10 + turn;
		own->m_fHealth = hit % 3 == 0 ? 200.0f : 1000.0f; // the player goes on
		own->bTakeLessDamage = hit % 4 == 1;
		HitBoat(own, damages[hit % (ARRAY_SIZE(damages) - 2)]);
		if(gDriftBoat && IsDrift(turn, DRIFT_HIT)){
			gDriftBoat->bTakeLessDamage = hit % 4 == 1;
			gDriftBoat->bCollisionProof = hit % 6 == 5;
			HitBoat(gDriftBoat, damages[hit % ARRAY_SIZE(damages)]);
			gDriftBoat->m_pDamageEntity = own;
		}
	}
	HashBoat((CBoat*)own);
	if(gDriftBoat)
		HashBoat(gDriftBoat);
}

} // namespace harness

#endif
