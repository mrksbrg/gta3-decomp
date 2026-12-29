#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "lamps": for 5 frames each, a parked car shows its lamps and wheels right in front of the camera or far away, for
// the moment of the drawing only, and turns round for the last two of them, so that its lamps move: from the front,
// the back or the side, with the lamps on or off, one or both of a pair broken, the alarm or the siren on, while it
// brakes, reverses or skids, and as the car of the player; taxis, police cars, fire engines, trucks with six wheels,
// sports cars and a toy car.
static CAutomobile *gLampCar;

static void
HashLamps(void)
{
	gLampHash.I32(CPointLights::NumLights);
	for(int32 i = 0; i < CPointLights::NumLights; i++){
		const CRegisteredPointLight &light = CPointLights::aLights[i];
		gLampHash.F(light.coors.x);
		gLampHash.F(light.coors.y);
		gLampHash.F(light.coors.z);
		gLampHash.F(light.radius);
		gLampHash.F(light.red);
		gLampHash.F(light.green);
		gLampHash.F(light.blue);
		gLampHash.I32(light.fogType);
	}
	gLampHash.I32(CShadows::ShadowsStoredToBeRendered);
	for(int32 i = 0; i < CShadows::ShadowsStoredToBeRendered; i++){
		const CStoredShadow &shadow = CShadows::asShadowsStored[i];
		gLampHash.F(shadow.m_vecPos.x);
		gLampHash.F(shadow.m_vecPos.y);
		gLampHash.F(shadow.m_vecFront.x);
		gLampHash.F(shadow.m_vecSide.x);
		gLampHash.I32(shadow.m_nRed);
		gLampHash.I32(shadow.m_nGreen);
		gLampHash.I32(shadow.m_nBlue);
	}
	gLampHash.I32(gLampCar->bLightsOn);
}

static void
SetLampsOf(CAutomobile *car, int32 turn, bool around)
{
	static const uint32 lamps[] = { VEHLIGHT_FRONT_LEFT, VEHLIGHT_FRONT_RIGHT, VEHLIGHT_REAR_LEFT, VEHLIGHT_REAR_RIGHT };
	// all whole, the left ones broken, the right ones broken, all broken
	for(uint32 i = 0; i < ARRAY_SIZE(lamps); i++)
		car->Damage.SetLightStatus((eLights)lamps[i], turn % 4 >> (i & 1) & 1 ? LIGHT_STATUS_BROKEN : LIGHT_STATUS_OK);
	car->bLightsOn = turn / 4 % 3 != 0;
	car->bTaxiLight = turn % 5 != 0;
	car->m_bSirenOrAlarm = turn % 7 < 4;
	car->m_nAlarmState = around && turn % 3 != 1 ? 5000 : 0; // starts when the lamps are there
	car->m_fGasPedal = (turn / 3 + around) % 3 - 1.0f;
	car->m_fBrakePedal = (turn / 7 + around) % 2;
	car->bEngineOn = turn % 2;
}

static void
SetWheelsOf(CAutomobile *car, int32 turn)
{
	static const tWheelState states[] = { WHEEL_STATE_NORMAL, WHEEL_STATE_SPINNING, WHEEL_STATE_SKIDDING, WHEEL_STATE_FIXED };
	for(int32 i = 0; i < 4; i++){
		car->m_aWheelState[i] = states[(turn / 2 + i*(turn / 8)) % ARRAY_SIZE(states)];
		car->m_aWheelTimer[i] = turn / 5 % 3 ? 4.0f : 0.0f;
		car->m_aWheelSkidmarkBloody[i] = turn / 3 % 4 == i;
		car->m_aWheelSkidmarkMuddy[i] = turn / 7 % 4 == i;
		car->m_aWheelColPoints[i].point = car->GetMatrix() * car->GetColModel()->spheres[i % Max(car->GetColModel()->numSpheres, 1)].center;
		car->m_aWheelColPoints[i].normal = CVector(0.0f, 0.0f, 1.0f);
		car->m_aWheelColPoints[i].surfaceB = turn % 9 < 5 ? SURFACE_TARMAC : SURFACE_GRASS;
	}
}

static void
ShowLamps(CAutomobile *car, int32 turn, bool around, CPlayerPed *player)
{
	static const float distances[] = { 9.0f, 25.0f, 36.0f, 14.0f, 60.0f, 130.0f };
	static const float headings[] = { 0.0f, PI, 0.1f, PI + 0.6f, HALFPI };
	static const eEntityStatus states[] = { STATUS_PHYSICS, STATUS_ABANDONED, STATUS_SIMPLE, STATUS_WRECKED };
	CMatrix home(car->GetMatrix());
	uint8 status = car->GetStatus();
	const CVector &look = TheCamera.GetForward();
	float heading = Atan2(-look.x, look.y) + headings[turn % ARRAY_SIZE(headings)] + (around ? turn / 4 % 4 == 1 ? 0.2f : PI : 0.0f);
	car->SetOrientation(0.0f, 0.0f, heading);
	car->SetPosition(TheCamera.GetPosition() + look*distances[turn / 5 % ARRAY_SIZE(distances)]);
	car->SetStatus(states[turn / 11 % ARRAY_SIZE(states)]);
	car->SetMoveSpeed(car->GetForward()*(turn % 6 * 0.12f));
	SetLampsOf(car, turn, around);
	SetWheelsOf(car, turn);
	bool inCar = player->bInVehicle;
	CVehicle *myCar = player->m_pMyVehicle;
	if(turn / 6 % 2 && !inCar){
		player->bInVehicle = true;
		player->m_pMyVehicle = car;
	}
	car->PreRender();
	HashLamps();
	player->bInVehicle = inCar;
	player->m_pMyVehicle = myCar;
	car->m_nAlarmState = 0;
	car->m_bSirenOrAlarm = false;
	car->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	car->SetStatus(status);
	car->GetMatrix() = home;
	car->UpdateRwFrame();
}

static void
RemoveLampCar(void)
{
	if(gLampCar){
		CWorld::Remove(gLampCar);
		delete gLampCar;
	}
}

static void
WriteLampCar(int32 model)
{
	const char *result = "no room";
	if(gLampCar)
		result = gLampCar->m_aCarNodes[CAR_WHEEL_RM] ? "six wheels" : "ok";
	if(gTrace)
		fprintf(gTrace, "# lamps of model %d at frame %d: %s\n", model, gFrame, result);
}

static void
ChangeLampCar(CPlayerPed *player, int32 no)
{
	static const int32 models[] = { MI_KURUMA, MI_TAXI, MI_BARRACKS, MI_POLICE, MI_CHEETAH, MI_FIRETRUCK, MI_AMBULAN, MI_FBICAR, MI_ENFORCER, MI_RCBANDIT };
	RemoveLampCar();
	int32 model = models[no % ARRAY_SIZE(models)];
	for(int32 i = 0; i < 24 && gLampCar == nil; i++)
		gLampCar = (CAutomobile*)SpawnParkedCar(model, PlaceAround(player, 9.0f + i/8*4.0f, i*TWOPI/8.0f));
	WriteLampCar(model);
	if(gLampCar){
		gLampCar->RegisterReference((CEntity**)&gLampCar);
		gLampCar->VehicleCreatedBy = MISSION_VEHICLE; // stays, however far the player is
	}
}

void
UpdateLamps(void)
{
	enum { LAMP_FRAMES = 5, TURNS_PER_CAR = 53 };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil)
		return;
	int32 turn = frame / LAMP_FRAMES;
	if(frame % (LAMP_FRAMES*TURNS_PER_CAR) == 0)
		ChangeLampCar(player, turn / TURNS_PER_CAR);
	if(gLampCar)
		ShowLamps(gLampCar, turn, frame % LAMP_FRAMES >= 3, player);
}

// "beside": every 240 frames a car with a passenger in front stands near the player, and a ped at its right side gets in
// as the driver: the passenger has a reason to stay, or none, or the left side is blocked. Before that the ped is asked
// for the nearest door, from every side of the car, with each choice of taken seats, of doors at which somebody already
// gets in, and of sides at which another car stands. The other passengers are peds from around, and only during the call.
enum { STAYS_FOR_NOTHING, STAYS_FOR_LEADER, STAYS_FOR_SCRIPT, STAYS_FOR_MISSION, NUM_STAYS };
static CVehicle *gBesideWalls[2];

static void
RemoveBesideWalls(void)
{
	for(int32 i = 0; i < 2; i++){
		if(gBesideWalls[i] == nil)
			continue;
		CVehicle *wall = gBesideWalls[i];
		gBesideWalls[i] = nil;
		CWorld::Remove(wall);
		delete wall;
	}
}

// Another car at the left (0) or the right (1) side; the gap is that between the two.
static void
PutWallBeside(CVehicle *car, int32 side, float gap)
{
	if(gBesideWalls[side] == nil){
		gBesideWalls[side] = new CAutomobile(MI_KURUMA, MISSION_VEHICLE);
		gBesideWalls[side]->SetPosition(car->GetPosition());
		gBesideWalls[side]->SetStatus(STATUS_ABANDONED);
		gBesideWalls[side]->RegisterReference((CEntity**)&gBesideWalls[side]);
		CWorld::Add(gBesideWalls[side]);
	}
	float dist = 2.0f*car->GetColModel()->boundingBox.max.x + gap;
	gBesideWalls[side]->GetMatrix() = car->GetMatrix();
	gBesideWalls[side]->Teleport(car->GetPosition() + car->GetRight()*(side ? dist : -dist));
}

static bool
CanAskWith(CPed *ped, CPed *asker)
{
	return ped && ped != asker && !ped->IsPlayer();
}

static int32
FindPassengersForDoors(CPed *asker, CPed **peds, int32 num)
{
	int32 n = 0;
	CPedPool *pool = CPools::GetPedPool();
	for(int32 i = 0; i < pool->GetSize() && n < num; i++)
		if(CanAskWith(pool->GetSlot(i), asker))
			peds[n++] = pool->GetSlot(i);
	return n;
}

static void
SetReasonToStay(int32 reason, CPed *ped, CVehicle *car, CPed *passenger)
{
	passenger->m_leader = reason == STAYS_FOR_LEADER ? ped : nil;
	passenger->bDontDragMeOutCar = reason == STAYS_FOR_SCRIPT;
	car->VehicleCreatedBy = reason == STAYS_FOR_MISSION ? MISSION_VEHICLE : RANDOM_VEHICLE;
}

static void
HashDoor(CPed *ped, const CVector &pos)
{
	gBesideHash.U32(ped->m_vehDoor);
	gBesideHash.F(pos.x);
	gBesideHash.F(pos.y);
	gBesideHash.F(pos.z);
}

// one ped on all seats, or nobody
static void
SeatEverywhere(CVehicle *car, CPed *ped)
{
	memset(car->pPassengers, 0, sizeof(car->pPassengers));
	car->pPassengers[0] = car->pPassengers[1] = car->pPassengers[2] = ped;
	car->pDriver = ped;
}

static int32
SideOfDoor(uint32 door) // left, right, or none
{
	return door == CAR_DOOR_LF ? 0 : door == CAR_DOOR_RF ? 1 : 2;
}

static void
AskForNearestDoor(CPed *ped, CVehicle *car, CPed *passenger, int32 *chosen)
{
	static const uint32 doors[] = { 0, CAR_DOOR_LF, CAR_DOOR_RF, CAR_DOOR_LR, CAR_DOOR_RR };
	for(int32 way = 0; way < 2*2*2*NUM_STAYS*(int32)ARRAY_SIZE(doors); way++){
		car->m_nGettingInFlags = way & 2 ? CAR_DOOR_FLAG_RF : 0;
		SetReasonToStay(way / 8 % NUM_STAYS, ped, car, passenger);
		SeatEverywhere(car, way & 4 ? passenger : nil);
		ped->m_objective = way & 1 ? OBJECTIVE_ENTER_CAR_AS_DRIVER : OBJECTIVE_ENTER_CAR_AS_PASSENGER;
		ped->m_vehDoor = doors[way / (8*NUM_STAYS)];
		CVector pos(0.0f, 0.0f, 0.0f); // stays unset without room
		ped->GetNearestDoor(car, pos);
		HashDoor(ped, pos);
		chosen[SideOfDoor(ped->m_vehDoor)]++;
	}
}

enum { NUM_SEATS = 3 };

// the lowest bits of `way` are the taken seats, the next ones the doors at which somebody gets in
static void
TakeSeatsAndDoors(CVehicle *car, CPed **peds, int32 way)
{
	static const int8 doorFlags[NUM_SEATS] = { CAR_DOOR_FLAG_RF, CAR_DOOR_FLAG_LR, CAR_DOOR_FLAG_RR };
	memset(car->pPassengers, 0, sizeof(car->pPassengers));
	car->m_nGettingInFlags = 0;
	for(int32 i = 0; i < NUM_SEATS; i++){
		peds[i]->m_vehDoor = 0;
		if(way & 1 << i)
			car->pPassengers[i] = peds[i];
		if(way & 8 << i)
			car->m_nGettingInFlags |= doorFlags[i];
	}
}

static void
AskForPassengerDoor(CPed *ped, CVehicle *car, CPed **peds, int32 *chosen)
{
	uint32 doors[NUM_SEATS];
	for(int32 i = 0; i < NUM_SEATS; i++)
		doors[i] = peds[i]->m_vehDoor;
	for(int32 way = 0; way < 1 << 2*NUM_SEATS; way++){
		TakeSeatsAndDoors(car, peds, way);
		ped->m_vehDoor = 0;
		CVector pos(0.0f, 0.0f, 0.0f);
		bool found = ped->GetNearestPassengerDoor(car, pos);
		gBesideHash.I32(found);
		gBesideHash.U32(ped->m_vehDoor);
		if(found) // else it is unset
			HashDoor(ped, pos);
		for(int32 i = 0; i < NUM_SEATS; i++)
			gBesideHash.U32(peds[i]->m_vehDoor);
		chosen[found ? 3 : 4]++;
	}
	for(int32 i = 0; i < NUM_SEATS; i++)
		peds[i]->m_vehDoor = doors[i];
}

static void
PutWallsForDoors(CVehicle *car, int32 sides, int32 round)
{
	static const float gaps[] = { 0.4f, 0.9f, 1.5f, 2.2f };
	RemoveBesideWalls();
	for(int32 side = 0; side < 2; side++)
		if(sides & 1 << side)
			PutWallBeside(car, side, gaps[(round + side) % ARRAY_SIZE(gaps)]);
}

static void
AskForDoors(CPed *ped, CVehicle *car, int32 round)
{
	CPed *peds[NUM_SEATS];
	if(FindPassengersForDoors(ped, peds, NUM_SEATS) < NUM_SEATS)
		return;
	CPed *savedSeats[ARRAY_SIZE(car->pPassengers)];
	memcpy(savedSeats, car->pPassengers, sizeof(savedSeats));
	CPed *driver = car->pDriver, *leader = peds[0]->m_leader;
	uint8 num = car->m_nNumPassengers, createdBy = car->VehicleCreatedBy;
	int8 flags = car->m_nGettingInFlags;
	uint32 door = ped->m_vehDoor, stays = peds[0]->bDontDragMeOutCar;
	eObjective objective = ped->m_objective;
	CVector place = ped->GetPosition();
	int32 chosen[5] = { 0, 0, 0, 0, 0 };

	for(int32 where = 0; where < 8; where++){
		PutWallsForDoors(car, where >> 1, round);
		// not in the world meanwhile: only the place counts
		ped->SetPosition(car->GetPosition() + car->GetRight()*(where & 1 ? 3.0f : -3.0f) + car->GetForward()*(round & 1 ? 2.0f : -2.0f));
		AskForNearestDoor(ped, car, peds[0], chosen);
		AskForPassengerDoor(ped, car, peds, chosen);
	}
	RemoveBesideWalls();

	ped->SetPosition(place);
	ped->m_objective = objective;
	ped->m_vehDoor = door;
	peds[0]->bDontDragMeOutCar = stays;
	peds[0]->m_leader = leader;
	memcpy(car->pPassengers, savedSeats, sizeof(savedSeats));
	car->pDriver = driver;
	car->m_nNumPassengers = num;
	car->m_nGettingInFlags = flags;
	car->VehicleCreatedBy = createdBy;
	if(gTrace)
		fprintf(gTrace, "# doors in frame %d: left %d, right %d, none %d, for passengers %d, none %d\n", gFrame, chosen[0], chosen[1],
			chosen[2], chosen[3], chosen[4]);
}

static bool
RobBesideCar(CPed *ped, CVehicle *car, int32 round)
{
	CPed *passenger = car->pPassengers[0];
	if(passenger == nil)
		return false;
	SetReasonToStay(round % NUM_STAYS, ped, car, passenger);
	if(passenger->m_leader)
		passenger->SetLeader(ped);
	if(round % 7 == 6)
		PutWallBeside(car, 0, 0.4f);
	ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, car);
	ped->bIsRunning = true;
	return true;
}

static bool
GetInBeside(CPlayerPed *player, int32 round)
{
	static const int32 models[] = { MI_KURUMA, MI_IDAHO, MI_TAXI, MI_BUS, MI_COACH };
	RemoveBesideWalls();
	RemoveFollowPeds();
	RemoveErrandCar();
	CVehicle *car = FindRoomForCar(player, models[round % ARRAY_SIZE(models)]);
	if(car == nil)
		return false;
	// right of the middle, so that the right door is closer, and in front, so that the way round the car is short
	float front = car->GetColModel()->boundingBox.max.y + 1.0f;
	CPed *ped = AddStandingPed(car->GetPosition() + car->GetForward()*front + car->GetRight()*0.4f);
	if(ped == nil)
		return false;
	WatchPed(ped);
	ped->CharCreatedBy = MISSION_CHAR;
	for(int32 i = 0; i < 2; i++) // so that there are enough to ask with
		AddStandingPed(car->GetPosition() + car->GetForward()*(6.0f + i));
	AddPassengers(car, car->GetPosition() + car->GetRight()*5.0f, 1);
	car->SetStatus(STATUS_ABANDONED); // else the game crashes when a car without a driver is robbed from the right
	AskForDoors(ped, car, round);
	return RobBesideCar(ped, car, round);
}

static void
WriteBeside(CPed *ped, CVehicle *car)
{
	if(gTrace == nil || car == nil)
		return;
	CPed *passenger = car->pPassengers[0];
	fprintf(gTrace, "# beside at frame %d: door %d, state %d, at %.1f m, driver %d, passenger %d\n", gFrame, ped ? (int)ped->m_vehDoor : -1,
		ped ? ped->m_nPedState : -1, ped ? (ped->GetPosition() - car->GetPosition()).Magnitude() : 0.0f,
		ped && car->pDriver == ped, passenger ? passenger->m_objective : -1);
}

static void
HashWatchedDoor(Hasher &hs)
{
	hs.U32(gWatchedPed->m_vehDoor);
	hs.I32(gWatchedPed->m_nPedState);
	hs.I32(gWatchedPed->bInVehicle);
}

static void
StartBeside(CPlayerPed *player, int32 round)
{
	bool ok = GetInBeside(player, round);
	if(gTrace)
		fprintf(gTrace, "# beside %d at frame %d: %s\n", round, gFrame, ok ? "ok" : "no");
}

void
UpdateBeside(void)
{
	enum { BESIDE_FRAMES = 240 };
	int32 frame = ViewFrame();
	CPlayerPed *player = PlayerOnFoot();
	if(frame < 0 || player == nil)
		return;
	if(gWatchedPed)
		HashWatchedDoor(gBesideHash);
	int32 step = frame % BESIDE_FRAMES;
	if(step == BESIDE_FRAMES - 1)
		WriteBeside(gWatchedPed, gErrandCar);
	else if(step == 0)
		StartBeside(player, frame / BESIDE_FRAMES);
}

// "alight": every 100 or 200 frames a coach, a van or a car stands near the player with people in it, and one of them gets out:
// through each door, with another car close to one side or to both, in low cars and vans, and from a seat behind the third
// passenger. Ten frames later the next one wants to get out through the same door.
enum { ALIGHT_DRIVER = -1, ALIGHT_LEFT_WALL = 1, ALIGHT_RIGHT_WALL = 2, ALIGHT_LOW = 4, ALIGHT_RANDOM = 8, ALIGHT_FLEES = 16, ALIGHT_ALONE = 32 };

struct AlightTurn
{
	int32 model;
	uint32 door; // 0: the ped chooses one
	int32 seat;
	int32 passengers;
	int32 how;
};

static const AlightTurn aAlightTurns[] = {
	{ MI_KURUMA, CAR_DOOR_LR, 1, 3, ALIGHT_LEFT_WALL | ALIGHT_RANDOM },
	{ MI_COACH, CAR_DOOR_LF, 1, 2, 0 },
	{ MI_COACH, CAR_DOOR_RF, ALIGHT_DRIVER, 1, 0 },
	{ MI_KURUMA, CAR_DOOR_LR, 1, 2, ALIGHT_LEFT_WALL },
	{ MI_KURUMA, CAR_DOOR_LR, 1, 3, ALIGHT_LEFT_WALL },
	{ MI_KURUMA, CAR_DOOR_RR, 2, 3, ALIGHT_RIGHT_WALL },
	{ MI_KURUMA, CAR_DOOR_RF, 0, 1, ALIGHT_LEFT_WALL | ALIGHT_RIGHT_WALL },
	{ MI_KURUMA, CAR_DOOR_LF, ALIGHT_DRIVER, 0, ALIGHT_LEFT_WALL | ALIGHT_RIGHT_WALL | ALIGHT_RANDOM },
	{ MI_KURUMA, CAR_DOOR_LR, 1, 2, ALIGHT_LOW },
	{ MI_KURUMA, CAR_DOOR_RR, 2, 3, ALIGHT_LOW },
	{ MI_KURUMA, CAR_DOOR_RF, 0, 1, ALIGHT_LOW | ALIGHT_FLEES },
	{ MI_PONY, 0, 3, 5, 0 },
	{ MI_COACH, 0, 0, 3, ALIGHT_LEFT_WALL },
	{ MI_COACH, 0, ALIGHT_DRIVER, 0, ALIGHT_LEFT_WALL | ALIGHT_FLEES },
	{ MI_COACH, CAR_DOOR_RF, 0, 1, ALIGHT_RIGHT_WALL | ALIGHT_ALONE },
	{ MI_KURUMA, CAR_DOOR_RF, 0, 1, ALIGHT_RIGHT_WALL | ALIGHT_ALONE },
	{ MI_KURUMA, CAR_DOOR_LF, ALIGHT_DRIVER, 1, ALIGHT_LEFT_WALL },
	{ MI_KURUMA, CAR_DOOR_LF, ALIGHT_DRIVER, 0, ALIGHT_LEFT_WALL },
	{ MI_KURUMA, CAR_DOOR_LF, ALIGHT_DRIVER, 1, ALIGHT_LEFT_WALL | ALIGHT_RANDOM },
	{ MI_KURUMA, CAR_DOOR_RF, 0, 1, ALIGHT_RIGHT_WALL | ALIGHT_RANDOM },
	{ MI_KURUMA, CAR_DOOR_RR, 2, 3, ALIGHT_RIGHT_WALL | ALIGHT_RANDOM },
	{ MI_KURUMA, CAR_DOOR_LR, 1, 2, ALIGHT_LOW },
	{ MI_KURUMA, CAR_DOOR_RR, 0, 1, ALIGHT_RIGHT_WALL }
};

static bool
FillCarToAlight(CPlayerPed *player, const AlightTurn &turn)
{
	RemoveBesideWalls();
	RemoveFollowPeds();
	RemoveErrandCar();
	CVehicle *car = FindRoomForCar(player, turn.model);
	if(car == nil)
		return false;
	if(turn.how & ALIGHT_LOW)
		car->bLowVehicle = true;
	CVector place = car->GetPosition() + car->GetRight()*5.0f;
	if(!(turn.how & ALIGHT_ALONE)){
		CPed *driver = AddStandingPed(place);
		if(driver == nil)
			return false;
		SeatPed(driver, car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
	}
	if(turn.passengers > car->m_nNumMaxPassengers)
		car->m_nNumMaxPassengers = ARRAY_SIZE(car->pPassengers);
	AddPassengers(car, place, turn.passengers);
	car->SetStatus(STATUS_ABANDONED);
	return true;
}

static CPed*
FindPedOnSeat(CVehicle *car, int32 seat)
{
	return seat == ALIGHT_DRIVER ? car->pDriver : car->pPassengers[seat];
}

static void
StopCar(CVehicle *car)
{
	car->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	car->SetTurnSpeed(0.0f, 0.0f, 0.0f);
}

static void
PutWallsForTurn(CVehicle *car, int32 how)
{
	if(how & ALIGHT_LEFT_WALL)
		PutWallBeside(car, 0, 0.1f);
	if(how & ALIGHT_RIGHT_WALL)
		PutWallBeside(car, 1, 0.1f);
}

static void
GetOutOfCar(CVehicle *car, const AlightTurn &turn)
{
	PutWallsForTurn(car, turn.how);
	StopCar(car); // nobody gets out of a car that still settles
	CPed *ped = FindPedOnSeat(car, turn.seat);
	if(ped == nil)
		return;
	WatchPed(ped);
	ped->CharCreatedBy = turn.how & ALIGHT_RANDOM ? RANDOM_CHAR : MISSION_CHAR;
	if(turn.how & ALIGHT_FLEES)
		ped->m_nPedState = PED_FLEE_POS;
	ped->SetExitCar(car, turn.door);
	if(gTrace)
		fprintf(gTrace, "# alight in frame %d: door %d, state %d, anim %d\n", gFrame, (int)ped->m_vehDoor, ped->m_nPedState,
			ped->m_pVehicleAnim ? ped->m_pVehicleAnim->animId : -1);
}

static void
GetOutNext(CVehicle *car, const AlightTurn &turn)
{
	for(int32 i = 0; i < turn.passengers; i++){
		CPed *next = car->pPassengers[i];
		if(next && next != gWatchedPed){
			StopCar(car);
			next->SetExitCar(car, turn.door);
			gAlightHash.U32(next->m_vehDoor);
			gAlightHash.I32(next->m_nPedState);
			return;
		}
	}
}

// A coach or a van takes two parts of the time: its people need longer.
static int32
FindAlightTurn(int32 part, int32 &partOfTurn)
{
	partOfTurn = part;
	for(int32 i = 0; i < ARRAY_SIZE(aAlightTurns); i++){
		int32 parts = aAlightTurns[i].model == MI_KURUMA ? 1 : 2;
		if(partOfTurn < parts)
			return i;
		partOfTurn -= parts;
	}
	return -1;
}

static void
HashAlight(void)
{
	if(gWatchedPed){
		HashWatchedDoor(gAlightHash);
		gAlightHash.I32(gWatchedPed->bRenderPedInCar);
	}
	if(gErrandCar == nil)
		return;
	gAlightHash.I32(gErrandCar->GetStatus());
	gAlightHash.I32(gErrandCar->m_nGettingOutFlags);
	for(int32 door = DOOR_FRONT_LEFT; door <= DOOR_REAR_RIGHT; door++)
		gAlightHash.F(((CAutomobile*)gErrandCar)->Doors[door].GetAngleOpenRatio());
}

static void
StartAlightTurn(CPlayerPed *player, int32 no)
{
	if(gTrace && gWatchedPed)
		fprintf(gTrace, "# before frame %d: in a car %d, state %d\n", gFrame, (int)gWatchedPed->bInVehicle, gWatchedPed->m_nPedState);
	bool ok = FillCarToAlight(player, aAlightTurns[no]);
	if(gTrace)
		fprintf(gTrace, "# alight %d at frame %d: %s\n", no, gFrame, ok ? "ok" : "no");
}

static void
GoOnWithAlightTurn(CVehicle *car, const AlightTurn &turn, int32 frame)
{
	enum { FRAME_TO_GET_OUT = 12 };
	if(frame == FRAME_TO_GET_OUT)
		GetOutOfCar(car, turn);
	else if(frame == FRAME_TO_GET_OUT + 10)
		GetOutNext(car, turn);
}

void
UpdateAlight(void)
{
	enum { PART_FRAMES = 100 };
	int32 frame = ViewFrame();
	CPlayerPed *player = PlayerOnFoot();
	if(frame < 0 || player == nil)
		return;
	int32 part, no = FindAlightTurn(frame / PART_FRAMES, part);
	if(no < 0)
		return;
	int32 frameOfTurn = part*PART_FRAMES + frame % PART_FRAMES;
	HashAlight();
	if(frameOfTurn == 0)
		StartAlightTurn(player, no);
	else if(gErrandCar)
		GoOnWithAlightTurn(gErrandCar, aAlightTurns[no], frameOfTurn);
}

} // namespace harness

#endif
