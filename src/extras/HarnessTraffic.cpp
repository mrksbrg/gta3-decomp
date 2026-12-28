#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "train": brings the player to a train that stands in a station, lets him get in when its
// doors are open, and out again at the next stop.
bool gTrain;
static bool gTrainMoved;
static int32 gTrainSince;

static CTrain*
FindStandingTrain(float maxDist)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *veh = pool->GetSlot(i);
		if(veh == nil || !veh->IsTrain() || veh->GetStatus() != STATUS_TRAIN_NOT_MOVING)
			continue;
		if((veh->GetPosition() - FindPlayerCoors()).Magnitude() < maxDist)
			return (CTrain*)veh;
	}
	return nil;
}

void
UpdateTrain(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->DyingOrDead())
		return;
	if(player->bInVehicle){
		CVehicle *veh = player->m_pMyVehicle;
		if(!veh->IsTrain())
			return;
		gTrainSince = gFrame;
		if(veh->GetStatus() == STATUS_TRAIN_MOVING)
			gTrainMoved = true;
		else if(gTrainMoved && ((CTrain*)veh)->Doors[0].IsFullyOpen() && player->m_objective != OBJECTIVE_LEAVE_CAR)
			player->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
		return;
	}
	if(!player->IsPedInControl() || gFrame - gTrainSince < 100)
		return;
	CTrain *train = FindStandingTrain(30.0f);
	bool isNear = train != nil;
	if(!isNear)
		train = FindStandingTrain(100000.0f);
	if(train == nil)
		return;
	CVector door;
	if(isNear){
		if(!train->Doors[0].IsFullyOpen())
			return;
	}else{
		CGame::currLevel = CTheZones::GetLevelFromPosition(&train->GetPosition());
		CCollision::SortOutCollisionAfterLoad();
		CStreaming::LoadScene(train->GetPosition());
	}
	player->GetNearestTrainDoor(train, door);
	door.z += 0.5f;
	player->Teleport(door);
	gTrainSince = gFrame - (isNear ? 0 : 80); // look again soon after the first move
	if(isNear){
		gTrainMoved = false;
		player->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, train);
	}
}

// "acts=crime|walk|car": every 150 frames a new ped near the player gets the next objective of
// the list, as the SET_CHAR_OBJ_... script commands give them.
extern const eObjective aCrimeActs[] = { OBJECTIVE_STEAL_ANY_CAR, OBJECTIVE_MUG_CHAR };
extern const eObjective aWalkActs[] = {
	OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, OBJECTIVE_GUARD_SPOT, OBJECTIVE_GOTO_AREA_ON_FOOT,
	OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, OBJECTIVE_RUN_TO_AREA,
	OBJECTIVE_KILL_CHAR_ANY_MEANS, OBJECTIVE_GOTO_AREA_ANY_MEANS, OBJECTIVE_FOLLOW_ROUTE,
	OBJECTIVE_GUARD_ATTACK
};
extern const eObjective aCarActs[] = {
	OBJECTIVE_ENTER_CAR_AS_DRIVER, OBJECTIVE_ENTER_CAR_AS_PASSENGER, OBJECTIVE_HAIL_TAXI,
	OBJECTIVE_BUY_ICE_CREAM, OBJECTIVE_SOLICIT_VEHICLE, OBJECTIVE_DESTROY_CAR, OBJECTIVE_FLEE_CAR
}; // not OBJECTIVE_CATCH_TRAIN: it reads m_pedInObjective, which is nil
const eObjective *gActs;
int32 gNumActs;
int32 gActNo;

// A parked car that belongs to nobody, on the road next to this place.
CVehicle*
SpawnParkedCar(int32 model, CVector pos)
{
	CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if(!CStreaming::HasModelLoaded(model) || CPools::GetVehiclePool()->GetNoOfUsedSpaces() > CPools::GetVehiclePool()->GetSize() - 10)
		return nil;
	bool found;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &found);
	if(!found)
		return nil;
	pos.z = ground + 1.0f;
	int16 colliding;
	CWorld::FindObjectsKindaColliding(pos, 3.0f, true, &colliding, 2, nil, false, true, true, false, false);
	if(colliding > 0)
		return nil;
	CVehicle *car = new CAutomobile(model, RANDOM_VEHICLE);
	car->SetPosition(pos);
	car->SetOrientation(0.0f, 0.0f, 0.0f);
	car->SetStatus(STATUS_ABANDONED);
	car->m_nDoorLock = CARLOCK_UNLOCKED;
	CWorld::Add(car);
	return car;
}

// "chase": the player's car is seen with the chase camera that scripts and remote-controlled cars
// use, and every 300 frames it is put on another road: under a roof or bridge, on a slope, in turn.
bool gChase;
static int32 gChaseNo;

static bool
IsRoadForChase(const CVector &pos, bool roofed)
{
	bool found, found2;
	if(roofed){
		float roof = CWorld::FindRoofZFor3DCoord(pos.x, pos.y, pos.z + 2.5f, &found);
		return found && roof - pos.z < 10.0f;
	}
	float a = CWorld::FindGroundZFor3DCoord(pos.x + 4.0f, pos.y, pos.z + 3.0f, &found);
	float b = CWorld::FindGroundZFor3DCoord(pos.x - 4.0f, pos.y, pos.z + 3.0f, &found2);
	return found && found2 && Abs(a - b) > 1.2f && Abs(a - b) < 4.0f;
}

void
UpdateChase(void)
{
	CVehicle *veh = FindPlayerVehicle();
	if(veh == nil || !veh->IsCar())
		return;
	if(TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_BEHINDCAR)
		TheCamera.TakeControl(veh, CCam::MODE_BEHINDCAR, JUMP_CUT, CAMCONTROL_SCRIPT);
	if(gFrame % 300 != 0)
		return;
	bool roofed = gChaseNo++ % 2 == 0;
	int32 skip = gChaseNo * 7;
	for(int32 pass = 0; pass < 2; pass++)
		for(int32 i = 0; i < ThePaths.m_numCarPathNodes; i++){
			CVector pos = ThePaths.m_pathNodes[i].GetPosition();
			if(CTheZones::GetLevelFromPosition(&pos) != CGame::currLevel || !IsRoadForChase(pos, roofed) || skip-- > 0)
				continue;
			CStreaming::LoadScene(pos);
			pos.z += veh->GetDistanceFromCentreOfMassToBaseOfModel() + 0.5f;
			veh->Teleport(pos);
			veh->SetMoveSpeed(0.0f, 0.0f, 0.0f);
			veh->SetTurnSpeed(0.0f, 0.0f, 0.0f);
			return;
		}
}

// "planes": the places of the planes on their paths follow from the time alone, and a round takes nearly nine
// minutes. So the time is set forward, to a little before one of the three airtrains comes to the end of its
// path (as a dodo does then), takes off or lands. The planes of the drug missions land on the way.
// The last piece of the path takes an airtrain some frames, but a dodo only 11 milliseconds, and it is moved in
// every eighth frame: the last three times are such that this frame falls into the piece, for one of the three
// points on the path that the game looks at each.
bool gPlanes;

void
UpdatePlaneTime(void)
{
	enum { ROUND = 0x80000, THIRD = ROUND/3 };
	static const struct { int32 frame, line, before; } jumps[] = { // line: which part of the airtrain's round begins
		{ 60, 0, 28000 }, { 960, 2, 5000 }, { 1300, 3, 5000 }, { 1650, 0, 9994 }, { 2600, 0, 4954 }, { 2830, 0, -424 }
	};
	for(int32 i = 0; i < ARRAY_SIZE(jumps); i++){
		if(gFrame != jumps[i].frame)
			continue;
		uint32 now = CTimer::GetTimeInMilliseconds();
		uint32 moment = (uint32)(aPlaneLineBits[jumps[i].line].time/TotalDurationOfFlightPath*ROUND) % THIRD;
		uint32 then = now - now % THIRD + moment;
		while(then < now + jumps[i].before)
			then += THIRD;
		uint32 forward = then - jumps[i].before - now;
		CTimer::SetTimeInMilliseconds(now + forward);
		CTimer::SetTimeInMillisecondsNonClipped(CTimer::GetTimeInMillisecondsNonClipped() + forward);
		// A car on its curve is where the time since it entered the curve puts it: it stays there.
		for(int32 k = 0; k < CPools::GetVehiclePool()->GetSize(); k++)
			if(CPools::GetVehiclePool()->GetSlot(k))
				CPools::GetVehiclePool()->GetSlot(k)->AutoPilot.m_nTimeEnteredCurve += forward;
		if(gTrace)
			fprintf(gTrace, "# planes: frame %d, time %u to %u\n", gFrame, now, now + forward);
	}
}

// "helis": the player sits in a car that nothing damages, and is wanted at levels that change, so that police
// helicopters come, hover and shoot. In between the car stands under a roof, where they cannot see him. Then
// one of them is hit by a rocket, so late that the run ends before it is gone: then the game picks the colours of
// the debris from beyond the end of a table, and they differ in every run. Use it with 3000 frames and a car.
bool gHelis;
static CVector gHeliOpenPlace, gHeliRoofPlace;

static void
FindHeliPlaces(CVehicle *veh)
{
	float best = sq(400.0f);
	gHeliOpenPlace = gHeliRoofPlace = veh->GetPosition();
	for(int32 i = 0; i < ThePaths.m_numCarPathNodes; i++){
		CVector pos = ThePaths.m_pathNodes[i].GetPosition();
		float dist = (pos - gHeliOpenPlace).MagnitudeSqr2D();
		bool roof;
		if(dist >= best || CTheZones::GetLevelFromPosition(&pos) != CGame::currLevel)
			continue;
		CWorld::FindRoofZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &roof);
		if(!roof)
			continue;
		best = dist;
		gHeliRoofPlace = pos + CVector(0.0f, 0.0f, 1.0f);
	}
	if(gTrace)
		fprintf(gTrace, "# helis: a roof %.1f m away\n", Sqrt(best));
}

void
UpdateHelis(void)
{
	static const struct { int32 frame, wanted; } levels[] = {
		{ 0, 6 }, { 1500, 5 }, { 2350, 4 }, { 2600, 3 }, { 2850, 0 }
	};
	enum { UNDER_ROOF = 1000, IN_OPEN = 1500, ROCKET = 2600 };
	static int32 status[NUM_HELIS];
	CPlayerPed *player = FindPlayerPed();
	int32 frame = gFrame - gScenarioFrame - 1;
	if(frame < 0 || player == nil || !player->bInVehicle)
		return;
	CVehicle *veh = player->m_pMyVehicle;
	if(frame == 0){
		FindHeliPlaces(veh);
		// the game asks for it only while nothing in view waits for its own model
		CStreaming::RequestModel(MI_CHOPPER, STREAMFLAGS_DONT_REMOVE);
		CStreaming::LoadAllRequestedModels(false);
	}
	veh->bBulletProof = veh->bFireProof = veh->bCollisionProof = veh->bMeleeProof = veh->bExplosionProof = true;
	veh->m_nDoorLock = CARLOCK_LOCKED_PLAYER_INSIDE;
	if(frame == UNDER_ROOF || frame == IN_OPEN){
		CVector pos = frame == UNDER_ROOF ? gHeliRoofPlace : gHeliOpenPlace;
		CStreaming::LoadScene(pos);
		veh->Teleport(pos);
	}
	veh->SetMoveSpeed(0.0f, 0.0f, veh->GetMoveSpeed().z);
	for(int32 i = ARRAY_SIZE(levels) - 1; i >= 0; i--)
		if(frame >= levels[i].frame){
			if(player->m_pWanted->m_nWantedLevel != levels[i].wanted)
				player->SetWantedLevel(levels[i].wanted);
			break;
		}
	for(int32 i = 0; i < NUM_HELIS; i++){
		CHeli *heli = CHeli::pHelis[i];
		int32 now = heli ? heli->m_heliStatus + 1 : 0;
		if(gTrace && now != status[i])
			fprintf(gTrace, "# helis: frame %d, helicopter %d from %d to %d\n", gFrame, i, status[i], now);
		status[i] = now;
	}
	if(frame == ROCKET && CHeli::pHelis[HELI_RANDOM0]){
		CVector pos = CHeli::pHelis[HELI_RANDOM0]->GetPosition();
		CHeli::TestRocketCollision(&pos);
	}
}

} // namespace harness

#endif
