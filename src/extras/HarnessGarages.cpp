#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "garage": garages of different kinds are added behind doors of the map, as the script command
// SET_GARAGE does. Every 240 frames the player is put into the next one, and out again after half of them.
bool gInGarages;
static std::vector<CVector> gGaragePlaces;

static bool
IsDoorOfThisIsland(CEntity *door)
{
	if(door == nil || !CGarages::IsModelIndexADoor(door->GetModelIndex()))
		return false;
	CVector pos = door->GetPosition();
	return CTheZones::GetLevelFromPosition(&pos) == CGame::currLevel;
}

static bool
IsGarageCloseTo(const CVector &pos)
{
	for(size_t i = 0; i < gGaragePlaces.size(); i++)
		if((gGaragePlaces[i] - pos).Magnitude2D() < 25.0f)
			return true;
	return false;
}

// is there a floor and a low roof 5 m from the door on this side?
static bool
IsRoomAt(CVector &in, float doorHeight)
{
	bool ground, roof;
	float z = CWorld::FindGroundZFor3DCoord(in.x, in.y, doorHeight, &ground);
	float top = CWorld::FindRoofZFor3DCoord(in.x, in.y, z + 1.0f, &roof);
	in.z = z;
	bool isLow = doorHeight - z <= 5.0f && top - z <= 12.0f;
	return ground && roof && isLow;
}

static bool
AddGarageBeside(CEntity *door, int32 k, uint8 type)
{
	CVector pos = door->GetPosition();
	CVector in = k & 1 ? door->GetRight() : door->GetForward();
	in = pos + in*(k & 2 ? -5.0f : 5.0f);
	if(!IsRoomAt(in, pos.z))
		return false;
	CGarages::AddOne(CVector(in.x - 5.0f, in.y - 5.0f, in.z - 0.5f), CVector(in.x + 5.0f, in.y + 5.0f, in.z + 5.0f), type, -1);
	in.z += 1.0f;
	gGaragePlaces.push_back(in);
	return true;
}

static void
AddGarageBehind(CEntity *door)
{
	static const uint8 types[] = { GARAGE_RESPRAY, GARAGE_BOMBSHOP1, GARAGE_COLLECTCARS_1, GARAGE_HIDEOUT_ONE, GARAGE_BOMBSHOP2, GARAGE_MISSION_KEEPCAR };
	uint32 no = (uint32)gGaragePlaces.size();
	if(no >= ARRAY_SIZE(types) || !IsDoorOfThisIsland(door))
		return;
	if(IsGarageCloseTo(door->GetPosition()))
		return;
	for(int32 k = 0; k < 4; k++)
		if(AddGarageBeside(door, k, types[no]))
			return;
}

static void
AddGarages(void)
{
	CDummyPool *dummies = CPools::GetDummyPool();
	for(int32 i = 0; i < dummies->GetSize(); i++)
		AddGarageBehind(dummies->GetSlot(i));
	CObjectPool *objects = CPools::GetObjectPool();
	for(int32 i = 0; i < objects->GetSize(); i++)
		AddGarageBehind(objects->GetSlot(i));
	if(gTrace)
		fprintf(gTrace, "# garages: %d added\n", (int32)gGaragePlaces.size());
}

static bool
FindRoadNear(CVector &pos)
{
	int32 node = ThePaths.FindNodeClosestToCoors(pos, 0, 400.0f, false, false);
	if(node < 0)
		return false;
	pos = ThePaths.m_pathNodes[node].GetPosition() + CVector(0.0f, 0.0f, 1.0f);
	return true;
}

void
UpdateGarages(void)
{
	CEntity *ent = FindPlayerEntity();
	int32 frame = ViewFrame();
	if(!IsTurnOfView(frame, 120) || ent == nil)
		return;
	if(frame == 0)
		AddGarages();
	if(gGaragePlaces.empty())
		return;
	CVector pos = gGaragePlaces[frame / 240 % gGaragePlaces.size()];
	if(frame % 240 != 0 && !FindRoadNear(pos))
		return;
	CWorld::Players[CWorld::PlayerInFocus].m_nMoney = 5000;
	CStreaming::LoadScene(pos);
	ent->Teleport(pos);
	TurnPlayer(0.0f);
}

// The game never saves a player who sits in a car: there is nobody to load then. As the script's
// WARP_PLAYER_FROM_CAR_TO_COORD.
void
StepOut(void)
{
	CPlayerPed *player = FindPlayerPed();
	CVehicle *car = player && player->bInVehicle ? player->m_pMyVehicle : nil;
	if(car == nil)
		return;
	if(car->pDriver == player){
		car->RemoveDriver();
		car->SetStatus(STATUS_ABANDONED);
		car->bEngineOn = false;
		car->AutoPilot.m_nCruiseSpeed = 0;
	}else
		car->RemovePassenger(player);
	player->bInVehicle = false;
	player->m_pMyVehicle = nil;
	player->SetPedState(PED_IDLE);
	player->bUsesCollision = true;
	player->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	player->AddWeaponModel(CWeaponInfo::GetWeaponInfo(player->GetWeapon()->m_eWeaponType)->m_nModelId);
	player->RemoveInCarAnims();
	if(player->m_pVehicleAnim)
		player->m_pVehicleAnim->blendDelta = -1000.0f;
	player->m_pVehicleAnim = nil;
	player->SetMoveState(PEDMOVE_NONE);
	CAnimManager::BlendAnimation(player->GetClump(), player->m_animGroup, ANIM_STD_IDLE, 100.0f);
	player->RestartNonPartialAnims();
	player->Teleport(car->GetPosition() + car->GetRight()*3.0f + CVector(0.0f, 0.0f, 0.5f));
}

// "deliver": one garage behind a door of the map is each kind of garage in turn. The player brings it the right car or a
// wrong one, with and without money, wanted by the police, with a damaged, burning or upside-down car, gets out and
// walks off, or drives away again. Meanwhile the crusher of the map shuts on empty cars, and once on the player.
// The door is made lower and the waiting shorter, so that all of it fits into one run.
enum { DELIVER_PLAIN, DELIVER_POOR, DELIVER_WANTED, DELIVER_ROOF, DELIVER_FREE, DELIVER_ONE_COLOUR, DELIVER_BOMBED, DELIVER_PAD3,
	DELIVER_LEAVE, DELIVER_LOSE, DELIVER_NEAR, DELIVER_MISSION_CAR, DELIVER_BURNING, DELIVER_LAST, DELIVER_CRUSHED };
enum { DELIVER_IN = 40, DELIVER_OUT = 52, DELIVER_LOST = 62, DELIVER_OFF = 118 };
struct Delivery { uint8 type; int32 model; int32 what; int32 frames; };
static const Delivery aDeliveries[] = {
	{ GARAGE_RESPRAY, MI_KURUMA, DELIVER_POOR, 30 }, { GARAGE_RESPRAY, MI_POLICE, DELIVER_PLAIN, 30 },
	{ GARAGE_RESPRAY, MI_KURUMA, DELIVER_WANTED, 95 }, { GARAGE_RESPRAY, MI_KURUMA, DELIVER_ROOF, 95 },
	{ GARAGE_RESPRAY, MI_KURUMA, DELIVER_FREE, 95 }, { GARAGE_RESPRAY, MI_SENTINEL, DELIVER_ONE_COLOUR, 95 },
	{ GARAGE_RESPRAY, MI_KURUMA, DELIVER_PLAIN, 95 }, { GARAGE_RESPRAY, MI_SENTINEL, DELIVER_PLAIN, 95 },
	{ GARAGE_RESPRAY, MI_KURUMA, DELIVER_PLAIN, 95 },
	{ GARAGE_MISSION, MI_KURUMA, DELIVER_PLAIN, 100 }, { GARAGE_MISSION, MI_KURUMA, DELIVER_LEAVE, 110 },
	{ GARAGE_MISSION, MI_SENTINEL, DELIVER_LOSE, 100 },
	{ GARAGE_COLLECTCARS_2, MI_KURUMA, DELIVER_PLAIN, 100 }, { GARAGE_COLLECTCARS_2, MI_KURUMA, DELIVER_NEAR, 12 },
	{ GARAGE_COLLECTCARS_2, MI_TAXI, DELIVER_MISSION_CAR, 12 }, { GARAGE_COLLECTCARS_2, MI_POLICE, DELIVER_NEAR, 12 },
	{ GARAGE_COLLECTCARS_2, MI_TAXI, DELIVER_LEAVE, 80 }, { GARAGE_COLLECTCARS_2, MI_TAXI, DELIVER_BURNING, 115 },
	{ GARAGE_COLLECTCARS_2, MI_SENTINEL, DELIVER_LAST, 100 }, { GARAGE_COLLECTCARS_1, MI_KURUMA, DELIVER_NEAR, 12 },
	{ GARAGE_MISSION_KEEPCAR, MI_KURUMA, DELIVER_PLAIN, 155 }, { GARAGE_MISSION_KEEPCAR_REMAINCLOSED, MI_SENTINEL, DELIVER_PLAIN, 150 },
	{ GARAGE_MISSION_KEEPCAR, MI_KURUMA, DELIVER_LOSE, 90 }, { GARAGE_CRUSHER, MI_KURUMA, DELIVER_CRUSHED, 70 },
	{ GARAGE_BOMBSHOP1, MI_KURUMA, DELIVER_POOR, 30 }, { GARAGE_BOMBSHOP2, MI_KURUMA, DELIVER_BOMBED, 30 },
	{ GARAGE_BOMBSHOP3, MI_KURUMA, DELIVER_PLAIN, 95 }, { GARAGE_BOMBSHOP1, MI_KURUMA, DELIVER_PAD3, 95 },
	{ GARAGE_BOMBSHOP2, MI_KURUMA, DELIVER_PAD3, 95 },
	{ GARAGE_COLLECTSPECIFICCARS, MI_POLICE, DELIVER_PLAIN, 100 }, { GARAGE_COLLECTSPECIFICCARS, MI_SECURICA, DELIVER_PLAIN, 100 },
	{ GARAGE_COLLECTSPECIFICCARS, MI_POLICE, DELIVER_LAST, 100 }, { GARAGE_COLLECTSPECIFICCARS, MI_POLICE, DELIVER_LEAVE, 80 }
};
static CVector gDeliverIn, gDeliverOut; // the middle of the garage, and from there out through the door
static int32 gDeliverGarage = -1;
static CVehicle *gScrapCar;

static void
HashGarage(const CGarage &garage)
{
	gDeliverHash.I32(garage.m_eGarageType);
	gDeliverHash.I32(garage.m_eGarageState);
	gDeliverHash.I32(garage.m_pTarget != nil);
	gDeliverHash.I32(garage.m_bResprayHappened);
	gDeliverHash.F(garage.m_fDoorPos);
	gDeliverHash.I32(garage.m_nTimeToStartAction);
	if(garage.m_pDoor1)
		gDeliverHash.F(garage.m_pDoor1->GetPosition().z);
	if(garage.m_pDoor2)
		gDeliverHash.F(garage.m_pDoor2->GetUp().z);
}

static void
HashPaidPlayer(void)
{
	CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	gDeliverHash.I32(info.m_nMoney);
	gDeliverHash.I32(CPad::GetPad(0)->DisablePlayerControls);
	if(info.m_pPed){
		gDeliverHash.F(info.m_pPed->m_fHealth);
		gDeliverHash.I32(info.m_pPed->m_pWanted->m_bIgnoredByCops);
		gDeliverHash.I32(info.m_pPed->m_pWanted->GetWantedLevel());
	}
}

static void
HashDeliveredCar(CAutomobile *car)
{
	gDeliverHash.F(car->m_fHealth);
	gDeliverHash.F(car->GetUp().z);
	gDeliverHash.I32(car->m_currentColour1);
	gDeliverHash.I32(car->m_currentColour2);
	gDeliverHash.I32(car->m_bombType);
	gDeliverHash.F(car->m_fFireBlowUpTimer);
}

// Nothing else in the trace says what garages do and what the player gets for it.
static void
HashDeliveries(void)
{
	uint32 i;
	for(i = 0; i < CGarages::NumGarages; i++)
		HashGarage(CGarages::aGarages[i]);
	for(i = 0; i < TOTAL_COLLECTCARS_GARAGES; i++)
		gDeliverHash.I32(CGarages::CarTypesCollected[i]);
	gDeliverHash.I32(CGarages::PoliceCarsCollected);
	gDeliverHash.I32(CGarages::BankVansCollected);
	gDeliverHash.I32(CGarages::CrushedCarId);
	for(const char *c = CGarages::MessageIDString; *c; c++)
		gDeliverHash.I32(*c);
	gDeliverHash.I32(CGarages::MessageNumberInString);
	gDeliverHash.I32(CGarages::MessageStartTime);
	gDeliverHash.I32(CGarages::MessageEndTime);
	gDeliverHash.I32(CStats::CarsCrushed);
	gDeliverHash.I32(CStats::KgsOfExplosivesUsed);
	HashPaidPlayer();
	if(gErrandCar && gErrandCar->IsCar())
		HashDeliveredCar((CAutomobile*)gErrandCar);
	gDeliverHash.I32(gScrapCar != nil);
}

static bool
FindDeliveryGarage(void)
{
	AddGarages();
	if(gGaragePlaces.empty())
		return false;
	gDeliverGarage = CGarages::NumGarages - (int32)gGaragePlaces.size();
	CGarage &garage = CGarages::aGarages[gDeliverGarage];
	if(garage.m_pDoor1 == nil)
		return false;
	garage.m_fDoorHeight = 1.0f;
	gDeliverIn = gGaragePlaces[0];
	gDeliverOut = garage.m_pDoor1->GetPosition() - gDeliverIn;
	gDeliverOut.z = 0.0f;
	gDeliverOut.Normalise();
	return true;
}

static void
MovePlayerTo(CVector pos)
{
	CEntity *ent = FindPlayerEntity();
	bool found;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &found);
	if(found)
		pos.z = ground;
	pos.z += FindPlayerVehicle() ? FindPlayerVehicle()->GetHeightAboveRoad() : 1.0f;
	ent->Teleport(pos);
	TurnPlayer(0.0f);
}

static void
DriveFarAway(void)
{
	int32 node = ThePaths.FindNodeClosestToCoors(gDeliverIn + CVector(90.0f, 0.0f, 0.0f), 0, 400.0f, false, false);
	if(node >= 0)
		MovePlayerTo(ThePaths.m_pathNodes[node].GetPosition());
}

static void
PrepareDeliveredCar(int32 what, CAutomobile *car)
{
	switch(what){
	case DELIVER_ROOF:
	case DELIVER_FREE: car->m_fHealth = 600.0f; break;
	case DELIVER_BOMBED: car->m_bombType = CARBOMB_TIMED; break;
	case DELIVER_MISSION_CAR: car->VehicleCreatedBy = MISSION_VEHICLE; break;
	}
}

static void
PrepareDelivery(const Delivery &job, CPlayerPed *player, CAutomobile *car)
{
	CGarages::BombsAreFree = false;
	CGarages::RespraysAreFree = job.what == DELIVER_FREE;
	CGarages::PoliceCarsCollected = 0;
	CWorld::Players[CWorld::PlayerInFocus].m_nMoney = job.what == DELIVER_POOR ? 500 : 5000;
	PrepareDeliveredCar(job.what, car);
	switch(job.what){
	case DELIVER_WANTED: player->m_pWanted->SetWantedLevel(2); break;
	case DELIVER_CRUSHED: player->m_fHealth = 1000.0f; break; // so that being crushed does not kill
	case DELIVER_LAST:
		CGarages::PoliceCarsCollected = 10;
		CGarages::CarTypesCollected[1] = 0xFFFE; // all but the first of the list
		break;
	}
	CPad::GetPad(0)->Mode = job.what == DELIVER_PAD3 ? 3 : 0;
}

static bool
KeepsCar(const Delivery &job)
{
	return job.type == GARAGE_MISSION_KEEPCAR || job.type == GARAGE_MISSION_KEEPCAR_REMAINCLOSED;
}

static CVector
MiddleOfCrusher(void)
{
	return CVector((CRUSHER_GARAGE_X1 + CRUSHER_GARAGE_X2)/2.0f, (CRUSHER_GARAGE_Y1 + CRUSHER_GARAGE_Y2)/2.0f, 0.0f);
}

static bool
IsOpenAtFirst(uint8 type)
{
	return type == GARAGE_RESPRAY || type >= GARAGE_BOMBSHOP1 && type <= GARAGE_BOMBSHOP3;
}

static bool
StartDelivery(const Delivery &job, CPlayerPed *player)
{
	StepOut();
	RemoveErrandCar();
	player->m_pWanted->SetWantedLevel(0);
	player->m_fHealth = 100.0f;
	CPad::GetPad(0)->DisablePlayerControls = PLAYERCONTROL_PHONE; // nobody but the run moves the player
	CGarage &garage = CGarages::aGarages[gDeliverGarage];
	if(job.type == GARAGE_CRUSHER){
		PrepareDelivery(job, player, nil);
		CVector pos = MiddleOfCrusher();
		CStreaming::LoadScene(pos);
		MovePlayerTo(pos);
		return true;
	}
	CStreaming::LoadScene(gDeliverIn);
	CVehicle *car = SpawnParkedCar(job.model, gDeliverIn);
	gErrandCar = car;
	if(car == nil)
		return false;
	car->RegisterReference((CEntity**)&gErrandCar);
	SeatPed(player, car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
	PrepareDelivery(job, player, (CAutomobile*)car);
	CGarages::ChangeGarageType(gDeliverGarage, job.type, job.model);
	garage.m_fDoorPos = 0.0f;
	bool isMission = job.type == GARAGE_MISSION || KeepsCar(job);
	CGarages::SetTargetCarForMissonGarage(gDeliverGarage, isMission ? car : nil);
	if(IsOpenAtFirst(job.type)){
		garage.m_eGarageState = GS_OPENED;
		garage.m_fDoorPos = garage.m_fDoorHeight;
		MovePlayerTo(gDeliverIn);
	}else
		MovePlayerTo(gDeliverIn + gDeliverOut*11.0f);
	return true;
}

static bool
IsWaiting(const CGarage &garage, uint8 type)
{
	if(garage.m_eGarageState == GS_CLOSEDCONTAINSCAR)
		return true;
	return garage.m_eGarageState == GS_FULLYCLOSED && IsOpenAtFirst(type);
}

// The game waits two seconds before the door opens again.
static void
ShortenWait(const Delivery &job, CGarage &garage)
{
	static int32 waited;
	waited = IsWaiting(garage, job.type) ? waited + 1 : 0;
	bool turns = waited == 2 && job.what == DELIVER_ROOF;
	if(turns && gErrandCar)
		gErrandCar->SetOrientation(0.0f, PI, 0.0f);
	if(waited == 6)
		garage.m_nTimeToStartAction = CTimer::GetTimeInMilliseconds();
}

static void
BurnDeliveredCar(CAutomobile *car, int32 frame)
{
	if(frame > DELIVER_OUT + 16 || frame < DELIVER_OUT)
		return;
	int32 step = (frame - DELIVER_OUT) / 4;
	car->Damage.SetEngineStatus(step == 0 ? ENGINE_STATUS_ON_FIRE + 5 : 0);
	car->m_fFireBlowUpTimer = step == 1 ? 1.0f : 0.0f;
	car->SetStatus(step == 2 ? STATUS_WRECKED : STATUS_ABANDONED);
}

static void
ComeOrDriveAway(const Delivery &job)
{
	if(job.what != DELIVER_LEAVE){
		MovePlayerTo(gDeliverIn);
		return;
	}
	if(job.type == GARAGE_COLLECTSPECIFICCARS)
		StepOut(); // this kind waits for a player on foot
	DriveFarAway();
}

static void
WalkOff(const Delivery &job)
{
	if(KeepsCar(job) || job.what == DELIVER_LEAVE)
		return;
	StepOut();
	MovePlayerTo(gDeliverIn + gDeliverOut*14.0f);
}

static void
LoseCar(const Delivery &job)
{
	if(job.what != DELIVER_LOSE)
		return;
	CGarages::SetTargetCarForMissonGarage(gDeliverGarage, nil); // first: the garage would keep the pointer
	if(!KeepsCar(job))
		RemoveErrandCar();
}

static void
VisitGarage(const Delivery &job, int32 frame)
{
	switch(frame){
	case DELIVER_IN: ComeOrDriveAway(job); break;
	case DELIVER_OUT: WalkOff(job); break;
	case DELIVER_LOST: LoseCar(job); break;
	case DELIVER_OFF:
		if(KeepsCar(job))
			DriveFarAway();
		break;
	}
}

static bool
StaysOutside(const Delivery &job)
{
	return job.type == GARAGE_CRUSHER || job.what == DELIVER_NEAR || job.what == DELIVER_MISSION_CAR;
}

static void
GoOnWithDelivery(const Delivery &job, int32 frame)
{
	ShortenWait(job, CGarages::aGarages[gDeliverGarage]);
	if(StaysOutside(job))
		return;
	if(IsOpenAtFirst(job.type)){
		if(frame == job.frames - 5)
			MovePlayerTo(gDeliverIn + gDeliverOut*11.0f);
		return;
	}
	if(job.what == DELIVER_BURNING && gErrandCar)
		BurnDeliveredCar((CAutomobile*)gErrandCar, frame);
	VisitGarage(job, frame);
}

static void
GiveCrusherCar(int32 model, float health)
{
	if(gScrapCar)
		return;
	gScrapCar = SpawnParkedCar(model, MiddleOfCrusher());
	if(gTrace)
		fprintf(gTrace, "# crusher gets a car at frame %d: %s\n", gFrame, gScrapCar ? "ok" : "no room");
	if(gScrapCar == nil)
		return;
	gScrapCar->RegisterReference((CEntity**)&gScrapCar);
	gScrapCar->VehicleCreatedBy = MISSION_VEHICLE; // stays, however far the player is
	gScrapCar->m_fHealth = health;
}

static void
FeedCrusher(int32 frame)
{
	enum { FIRST_CAR = 5, SECOND_CAR = 850, SECOND_CAR_GONE = 900, THIRD_CAR = 1100, CRUSHER_CYCLE = 1950 };
	switch(frame % CRUSHER_CYCLE){
	case FIRST_CAR: GiveCrusherCar(MI_KURUMA, 1000.0f); break;
	case SECOND_CAR:
	case THIRD_CAR: GiveCrusherCar(MI_SENTINEL, 600.0f); break;
	case SECOND_CAR_GONE: RemoveCar(gScrapCar); break;
	}
}

// a model with a single colour: the car keeps the one it has
static void
SetOneColour(const Delivery &job, bool on)
{
	static int32 numColours;
	if(job.what != DELIVER_ONE_COLOUR)
		return;
	CVehicleModelInfo *info = (CVehicleModelInfo*)CModelInfo::GetModelInfo(job.model);
	if(on)
		numColours = info->m_numColours;
	info->m_numColours = on ? 1 : numColours;
}

static void
EndDelivery(const Delivery &job, int32 no, CPlayerPed *player)
{
	SetOneColour(job, false);
	if(gTrace)
		fprintf(gTrace, "# delivery %d ends at frame %d: state %d, money %d, health %.1f, message %.8s\n", no, gFrame,
			CGarages::aGarages[gDeliverGarage].m_eGarageState, CWorld::Players[CWorld::PlayerInFocus].m_nMoney,
			player->m_fHealth, CGarages::MessageIDString);
}

static void
Deliver(CPlayerPed *player, int32 frame)
{
	static int32 no, start;
	if(frame == start + aDeliveries[no % ARRAY_SIZE(aDeliveries)].frames){
		EndDelivery(aDeliveries[no % ARRAY_SIZE(aDeliveries)], no, player);
		start = frame;
		no++;
	}
	const Delivery &job = aDeliveries[no % ARRAY_SIZE(aDeliveries)];
	if(frame != start){
		GoOnWithDelivery(job, frame - start);
		return;
	}
	SetOneColour(job, true);
	bool ok = StartDelivery(job, player);
	if(gTrace)
		fprintf(gTrace, "# delivery %d of model %d to garage of type %d at frame %d: %s\n", no, job.model, job.type, gFrame, ok ? "ok" : "no room");
}

void
UpdateDeliveries(void)
{
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	HashDeliveries();
	if(frame < 0 || player == nil)
		return;
	if(frame == 0 && !FindDeliveryGarage())
		return;
	if(gDeliverGarage < 0)
		return;
	FeedCrusher(frame);
	Deliver(player, frame);
}

} // namespace harness

#endif
