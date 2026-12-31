#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "HarnessForms.h"

namespace harness {

// ---------------------------------------------------------------------------
// "cranes": the cranes with a magnet lift cars, the harbour's own one for the army as well. Each job sets one crane to
// work close to where its hook hangs and gives it a car that it takes, refuses or loses.
// "finds": things to pick up of every kind appear in front of the player and then where they stand or sail.
// ---------------------------------------------------------------------------

bool gCranes;
bool gFinds;
Hasher gYardHash;

enum { CRANE_TAKES, CRANE_REFUSES, CRANE_DRIVEN, CRANE_MOVED, CRANE_BROKEN, CRANE_STOPS };

struct CraneJob
{
	int32 model;
	bool military;
	int32 what;
	int32 collected; // what the army has already
	int32 frames;
};
static const CraneJob aCraneJobs[] = {
	{ MI_POLICE, true, CRANE_TAKES, 0, 480 },
	{ MI_POLICE, true, CRANE_REFUSES, 0x40, 40 },
	{ MI_TAXI, true, CRANE_REFUSES, 0, 40 },
	{ MI_KURUMA, false, CRANE_BROKEN, 0, 40 },
	{ MI_KURUMA, false, CRANE_MOVED, 0, 60 },
	{ MI_KURUMA, false, CRANE_DRIVEN, 0, 330 },
	{ MI_KURUMA, false, CRANE_TAKES, 0, 480 },
	{ MI_AMBULAN, true, CRANE_TAKES, 0x7D, 480 },
	{ MI_KURUMA, false, CRANE_STOPS, 0, 260 },
};

static int32 gCrane = -1;
static CVehicle *gCraneCar;
static CVector gCranePickup, gCraneDropoff;

static void
RemoveCraneCar(void)
{
	RemoveCar(gCraneCar);
}

static bool
FindGroundBelowHook(const CVector &crane, float dist, float angle, CVector &pos)
{
	pos = crane + CVector(dist*Cos(angle), dist*Sin(angle), 0.0f);
	bool found;
	float water;
	pos.z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, crane.z + 10.0f, &found);
	return found && !(CWaterLevel::GetWaterLevelNoWaves(pos.x, pos.y, pos.z, &water) && water > pos.z);
}

static bool
AreCranePlaces(const CVector &pos, float dist, float angle)
{
	return FindGroundBelowHook(pos, dist, angle, gCranePickup) && FindGroundBelowHook(pos, dist, angle + 0.45f, gCraneDropoff) &&
		Abs(gCranePickup.z - gCraneDropoff.z) <= 1.0f;
}

static bool
HasRoomForCar(void)
{
	RemoveCraneCar();
	gCraneCar = SpawnParkedCar(MI_KURUMA, gCranePickup);
	if(gCraneCar == nil)
		return false;
	gCraneCar->RegisterReference((CEntity**)&gCraneCar);
	RemoveCraneCar();
	return true;
}

// a place to take a car from and one beside it to put it down
static bool
FindCranePlaces(int32 crane)
{
	CVector pos = CCranes::aCranes[crane].m_pCraneEntity->GetPosition();
	for(int32 i = 0; i < 96; i++){
		float dist = 14.0f + 4.0f*(i / 32), angle = i % 32 * (TWOPI/32.0f);
		if(AreCranePlaces(pos, dist, angle) && HasRoomForCar())
			return true;
	}
	return false;
}

static bool
FindCraneToWorkWith(void)
{
	for(int32 i = 0; i < CCranes::NumCranes; i++){
		if(!CCranes::aCranes[i].m_bIsTop || CCranes::aCranes[i].m_pHook == nil)
			continue;
		if(ScenarioTeleport(CCranes::aCranes[i].m_pCraneEntity->GetPosition()) && FindCranePlaces(i)){
			gCrane = i;
			return true;
		}
	}
	return false;
}

static bool
StartCraneJob(const CraneJob &job)
{
	RemoveCraneCar();
	const CVector &a = gCranePickup, &b = gCraneDropoff;
	CVector at = CCranes::aCranes[gCrane].m_pCraneEntity->GetPosition();
	StartCrane<CCranes>(CraneAtWork{ a.x - 3.0f, a.x + 3.0f, a.y - 3.0f, a.y + 3.0f, b, 0.2f, false, job.military, at.x, at.y }, 0);
	CCrane &crane = CCranes::aCranes[gCrane];
	CCranes::CarsCollectedMilitaryCrane = job.collected;
	if(job.military)
		crane.m_fPickupHeight = a.z; // the game takes the height of the army's dock
	crane.m_fHookAngle = crane.m_fPickupAngle;
	crane.m_fHookOffset = crane.m_fPickupDistance;
	crane.m_fHookHeight = crane.GetHeightToPickup();
	gCraneCar = SpawnParkedCar(job.model, a);
	if(gCraneCar == nil)
		return false;
	gCraneCar->RegisterReference((CEntity**)&gCraneCar);
	gCraneCar->VehicleCreatedBy = MISSION_VEHICLE; // stays, however far the player is
	if(job.what == CRANE_BROKEN)
		gCraneCar->m_fHealth = 200.0f;
	return true;
}

// the way to where the car goes takes a minute; only its last part is played
static void
SkipWayOfCrane(CCrane &crane)
{
	crane.m_fHookAngle = crane.m_fDropoffAngle - 0.03f;
	crane.m_fHookOffset = crane.m_fDropoffDistance - 0.4f;
	crane.m_fHookHeight = crane.GetHeightToDropoff() + 0.5f;
}

// true if it happens now
static bool
DisturbCrane(const CCrane &crane, int32 what)
{
	bool lifts = crane.m_nCraneState == CCrane::LIFTING_TARGET;
	CVector at = crane.m_pCraneEntity->GetPosition();
	switch(what){
	case CRANE_MOVED:
		if(crane.m_nCraneState != CCrane::GOING_TOWARDS_TARGET)
			return false;
		gCraneCar->SetMoveSpeed(0.1f, 0.0f, 0.0f);
		return true;
	case CRANE_DRIVEN:
		if(lifts)
			gCraneCar->SetUpDriver();
		return lifts;
	case CRANE_STOPS:
		if(lifts)
			CCranes::DeActivateCrane(at.x, at.y);
		return lifts;
	}
	return false;
}

static void
GoOnWithCraneJob(const CraneJob &job, int32 frame)
{
	CCrane &crane = CCranes::aCranes[gCrane];
	static bool done;
	static int32 lifted;
	if(frame == 1){
		done = false;
		lifted = 0;
	}
	bool takes = job.what == CRANE_TAKES && crane.m_nCraneState == CCrane::LIFTING_TARGET;
	if(takes && ++lifted == 20)
		SkipWayOfCrane(crane);
	if(!done && gCraneCar)
		done = DisturbCrane(crane, job.what);
}

static void
HashCrane(void)
{
	const CCrane &crane = CCranes::aCranes[gCrane];
	gYardHash.I32(crane.m_nCraneState);
	gYardHash.I32(crane.m_nVehiclesCollected);
	gYardHash.I32(CCranes::CarsCollectedMilitaryCrane);
	gYardHash.Vec(crane.m_vecHookCurPos);
	gYardHash.I32(CGarages::MessageStartTime);
	if(gCraneCar)
		gYardHash.Mat(gCraneCar->GetMatrix());
	gYardHash.I32(CCranes::IsThisCarBeingCarriedByAnyCrane(gCraneCar));
	gYardHash.I32(CCranes::IsThisCarBeingTargettedByAnyCrane(gCraneCar));
}

static void
WriteCraneJobEnd(int32 no, int32 highest)
{
	const CCrane &crane = CCranes::aCranes[gCrane];
	if(gTrace)
		fprintf(gTrace, "# crane job %d ends at frame %d: state %d at most %d, %d cars, army %x, message %.8s\n", no, gFrame,
			crane.m_nCraneState, highest, crane.m_nVehiclesCollected, CCranes::CarsCollectedMilitaryCrane, CGarages::MessageIDString);
}

static void
DoCraneJob(int32 frame)
{
	static int32 no, start, highest;
	if(frame == start + aCraneJobs[no % ARRAY_SIZE(aCraneJobs)].frames){
		WriteCraneJobEnd(no, highest);
		start = frame;
		no++;
	}
	const CraneJob &job = aCraneJobs[no % ARRAY_SIZE(aCraneJobs)];
	if(frame == start){
		highest = 0;
		WriteTurn("crane job", no, StartCraneJob(job));
	}else
		GoOnWithCraneJob(job, frame - start);
	highest = Max(highest, (int32)CCranes::aCranes[gCrane].m_nCraneState);
	HashCrane();
}

void
UpdateCraneJobs(void)
{
	int32 frame = ViewFrame();
	if(frame < 0 || FindPlayerPed() == nil)
		return;
	if(frame == 0 && !FindCraneToWorkWith())
		SceneFailed("no crane has room for a car");
	if(gCrane >= 0)
		DoCraneJob(frame);
}

// ---------------------------------------------------------------------------

enum { FIND_PLAIN, FIND_POOR = 1, FIND_WANTED = 2, FIND_HURT = 4, FIND_LAST = 8, FIND_COMES_BACK = 16, FIND_AT_SEA = 32, FIND_LATE = 64 };
enum { FIND_FRAMES = 24, FIND_TAKEN = 12, FIND_BACK = 16 };

struct Find
{
	int32 model;
	uint8 type;
	int32 quantity;
	int32 how;
};

static const int32 NUM_FINDS = 29;

// the models' numbers are known only once the game has read its lists, so the table is made at its first use
static const Find&
FindOfTurn(int32 turn)
{
	static const Find finds[] = {
		{ MI_COLT, PICKUP_IN_SHOP, 0, FIND_COMES_BACK },
		{ MI_COLT, PICKUP_IN_SHOP, 0, FIND_POOR },
		{ MI_PICKUP_BODYARMOUR, PICKUP_IN_SHOP, 0, FIND_PLAIN },
		{ MI_AK47, PICKUP_IN_SHOP_OUT_OF_STOCK, 0, FIND_PLAIN },
		{ MI_UZI, PICKUP_ON_STREET, 0, FIND_COMES_BACK },
		{ MI_SHOTGUN, PICKUP_ON_STREET, 7, FIND_PLAIN },
		{ MI_PICKUP_BRIBE, PICKUP_ON_STREET_SLOW, 0, FIND_WANTED | FIND_COMES_BACK },
		{ MI_PICKUP_BRIBE, PICKUP_ON_STREET_SLOW, 0, FIND_PLAIN },
		{ MI_PICKUP_HEALTH, PICKUP_ON_STREET_SLOW, 0, FIND_HURT | FIND_COMES_BACK },
		{ MI_PICKUP_HEALTH, PICKUP_ONCE, 0, FIND_PLAIN },
		{ MI_PICKUP_BODYARMOUR, PICKUP_ONCE_TIMEOUT, 0, FIND_HURT },
		{ MI_PICKUP_BODYARMOUR, PICKUP_ONCE_TIMEOUT, 0, FIND_LATE },
		{ MI_PICKUP_CAMERA, PICKUP_ON_STREET, 0, FIND_PLAIN },
		{ MI_PICKUP_ADRENALINE, PICKUP_ONCE, 0, FIND_PLAIN },
		{ MI_PICKUP_INFO, PICKUP_ONCE, 0, FIND_PLAIN },
		{ MI_PICKUP_BONUS, PICKUP_ONCE, 3, FIND_PLAIN },
		{ MI_PICKUP_KILLFRENZY, PICKUP_ONCE, 0, FIND_PLAIN },
		{ MI_SNIPER, PICKUP_ONCE, 5, FIND_PLAIN },
		{ MI_ROCKETLAUNCHER, PICKUP_ONCE, 0, FIND_PLAIN },
		{ MI_COLLECTABLE1, PICKUP_COLLECTABLE1, 0, FIND_PLAIN },
		{ MI_COLLECTABLE1, PICKUP_COLLECTABLE1, 0, FIND_LAST },
		{ MI_MONEY, PICKUP_MONEY, 321, FIND_PLAIN },
		{ MI_MONEY, PICKUP_MONEY, 40, FIND_LATE },
		{ MI_CARMINE, PICKUP_MINE_INACTIVE, 0, FIND_PLAIN },
		{ MI_CARMINE, PICKUP_MINE_INACTIVE, 0, FIND_LATE },
		{ MI_NAUTICALMINE, PICKUP_NAUTICAL_MINE_INACTIVE, 0, FIND_AT_SEA },
		{ MI_NAUTICALMINE, PICKUP_NAUTICAL_MINE_INACTIVE, 0, FIND_AT_SEA | FIND_LATE },
		{ MI_FLOATPACKAGE1, PICKUP_FLOATINGPACKAGE, 0, FIND_AT_SEA },
		{ MI_FLOATPACKAGE1, PICKUP_FLOATINGPACKAGE, 0, FIND_AT_SEA | FIND_LATE },
	};
	static_assert(ARRAY_SIZE(finds) == NUM_FINDS, "every find has its turn");
	return finds[turn % NUM_FINDS];
}

static int32 gFindSlot = -1;
static CVector gFindSea;

static void
RemoveFind(void)
{
	if(gFindSlot < 0)
		return;
	CPickup &pickup = CPickups::aPickUps[gFindSlot];
	if(pickup.m_eType != PICKUP_NONE)
		CPickups::RemovePickUp(gFindSlot | pickup.m_nIndex << 16);
	gFindSlot = -1;
}

static void
PrepareForFind(const Find &find, CPlayerPed *player)
{
	CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	info.m_nMoney = find.how & FIND_POOR ? 3 : 20000;
	info.m_nCollectedPackages = find.how & FIND_LAST ? info.m_nTotalPackages - 1 : 4;
	player->m_fHealth = find.how & FIND_HURT ? 40.0f : 100.0f;
	player->m_fArmour = find.how & FIND_HURT ? 20.0f : 100.0f;
	if(find.type == PICKUP_IN_SHOP)
		player->m_fArmour = 0.0f;
	player->SetWantedLevel(find.how & FIND_WANTED ? 2 : 0);
}

static void
PlaceFind(const Find &find, const CVector &pos)
{
	RemoveFind();
	int32 index = CPickups::GenerateNewOne(pos, find.model, find.type, find.quantity);
	gFindSlot = CPickups::GetActualPickupIndex(index);
	gYardHash.I32(index);
	if(gTrace && gFindSlot < 0)
		fprintf(gTrace, "# find of model %d at frame %d: no room\n", find.model, gFrame);
}

static CVector
PlaceOfFind(const Find &find, CPlayerPed *player, float dist)
{
	CVehicle *vehicle = FindPlayerVehicle();
	if(vehicle)
		return vehicle->GetPosition() + vehicle->GetForward()*dist;
	if(find.how & FIND_AT_SEA)
		return gFindSea + CVector(dist, 0.0f, 0.5f);
	return player->GetPosition() + player->GetForward()*dist;
}

static void
HashFind(CPlayerPed *player)
{
	const CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	gYardHash.I32(info.m_nMoney);
	gYardHash.I32(info.m_nCollectedPackages);
	gYardHash.F(player->m_fHealth);
	gYardHash.F(player->m_fArmour);
	gYardHash.I32(player->m_nSelectedWepSlot);
	gYardHash.I32(player->m_pWanted->GetWantedLevel());
	gYardHash.I32(player->m_bAdrenalineActive);
	gYardHash.I32(CPickups::bPickUpcamActivated);
	gYardHash.I32(CGarages::MessageStartTime);
	for(int32 i = 0; i < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; i++)
		gYardHash.I32(player->GetWeapon(i).m_nAmmoTotal);
	if(gFindSlot < 0)
		return;
	const CPickup &pickup = CPickups::aPickUps[gFindSlot];
	gYardHash.I32(pickup.m_eType);
	gYardHash.I32(pickup.m_bRemoved);
	gYardHash.U32(pickup.m_nTimer);
	if(pickup.m_pObject)
		gYardHash.Vec(pickup.m_pObject->GetPosition());
}

static void
LoadFindModels(void)
{
	for(int32 i = 0; i < NUM_FINDS; i++)
		CStreaming::RequestModel(FindOfTurn(i).model, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
}

static void
KeepWhole(CPlayerPed *player)
{
	CVehicle *vehicle = FindPlayerVehicle();
	if(vehicle){
		vehicle->m_fHealth = 1000.0f;
		vehicle->bExplosionProof = true;
	}
	player->bExplosionProof = true;
}

static void
PrepareFinds(CPlayerPed *player)
{
	LoadFindModels();
	if(!FindDeepWater(player->GetPosition(), gFindSea))
		SceneFailed("no deep water near the player");
}

static void
LetFindComeBack(CPickup &pickup)
{
	pickup.m_nTimer = 0;
	pickup.m_vecPos.x += 11.0f; // far enough from the player to come back
}

static void
MoveFind(const Find &find, CPlayerPed *player, int32 frame)
{
	switch(frame){
	case 0:
		CPickups::bPickUpcamActivated = false;
		PrepareForFind(find, player);
		PlaceFind(find, PlaceOfFind(find, player, 6.0f));
		break;
	case FIND_TAKEN:
		if(!(find.how & FIND_LATE))
			PlaceFind(find, PlaceOfFind(find, player, 0.0f));
		else if(gFindSlot >= 0)
			CPickups::aPickUps[gFindSlot].m_nTimer = 0;
		break;
	case FIND_BACK:
		if(gFindSlot >= 0 && find.how & FIND_COMES_BACK)
			LetFindComeBack(CPickups::aPickUps[gFindSlot]);
		break;
	}
}

static void
WriteFind(const Find &find, CPlayerPed *player, int32 turn)
{
	if(gTrace)
		fprintf(gTrace, "# find %d of model %d, type %d at frame %d: now type %d, money %d, health %.1f, armour %.1f, message %.8s\n", turn, find.model,
			find.type, gFrame, gFindSlot < 0 ? -1 : CPickups::aPickUps[gFindSlot].m_eType, CWorld::Players[CWorld::PlayerInFocus].m_nMoney,
			player->m_fHealth, player->m_fArmour, CGarages::MessageIDString);
}

void
UpdateFinds(void)
{
	int32 frame = ViewFrame(), turn = frame / FIND_FRAMES;
	CPlayerPed *player = LivingPlayer();
	if(player == nil)
		return;
	if(frame == 0)
		PrepareFinds(player);
	const Find &find = FindOfTurn(turn);
	if(frame == FIND_FRAMES*NUM_FINDS)
		ScenarioCar("kuruma"); // the second time in a car
	KeepWhole(player);
	frame %= FIND_FRAMES;
	MoveFind(find, player, frame);
	HashFind(player);
	if(frame == FIND_FRAMES - 1)
		WriteFind(find, player, turn);
}

// ---------------------------------------------------------------------------
// "pursuit": cars get every mission in turn, near and far, with and without the police after the player. Use it on foot
// and with "car=".
// ---------------------------------------------------------------------------

enum { DUTY_WANTED = 1, DUTY_IGNORED = 2, DUTY_STRAIGHT = 4, DUTY_NO_TARGET = 8, DUTY_FIRE = 16, DUTY_CALLED = 32, DUTY_STOPS = 64 };
enum { DUTY_FRAMES = 50 };

struct Duty
{
	int32 model;
	int32 mission;
	float dist;
	int32 how;
};
static const Duty aDuties[] = {
	{ MI_POLICE, MISSION_RAMPLAYER_FARAWAY, 24.0f, DUTY_WANTED },
	{ MI_POLICE, MISSION_RAMPLAYER_CLOSE, 70.0f, DUTY_WANTED },
	{ MI_POLICE, MISSION_RAMPLAYER_CLOSE, 8.0f, DUTY_WANTED },
	{ MI_POLICE, MISSION_RAMPLAYER_FARAWAY, 60.0f, 0 },
	{ MI_POLICE, MISSION_RAMPLAYER_CLOSE, 20.0f, DUTY_WANTED | DUTY_IGNORED },
	{ MI_KURUMA, MISSION_RAMPLAYER_CLOSE, 9.0f, 0 },
	{ MI_POLICE, MISSION_BLOCKPLAYER_FARAWAY, 24.0f, DUTY_WANTED },
	{ MI_POLICE, MISSION_BLOCKPLAYER_CLOSE, 70.0f, DUTY_WANTED },
	{ MI_POLICE, MISSION_BLOCKPLAYER_CLOSE, 8.0f, DUTY_WANTED },
	{ MI_POLICE, MISSION_BLOCKPLAYER_CLOSE, 20.0f, 0 },
	{ MI_KURUMA, MISSION_BLOCKPLAYER_FARAWAY, 60.0f, DUTY_STRAIGHT },
	{ MI_KURUMA, MISSION_RAMCAR_FARAWAY, 24.0f, 0 },
	{ MI_KURUMA, MISSION_RAMCAR_FARAWAY, 24.0f, DUTY_NO_TARGET },
	{ MI_KURUMA, MISSION_RAMCAR_CLOSE, 70.0f, 0 },
	{ MI_KURUMA, MISSION_RAMCAR_CLOSE, 12.0f, 0 },
	{ MI_KURUMA, MISSION_RAMCAR_CLOSE, 24.0f, DUTY_NO_TARGET },
	{ MI_POLICE, MISSION_RAMCAR_CLOSE, 24.0f, 0 },
	{ MI_POLICE, MISSION_BLOCKCAR_FARAWAY, 24.0f, DUTY_WANTED },
	{ MI_KURUMA, MISSION_BLOCKCAR_FARAWAY, 24.0f, DUTY_NO_TARGET },
	{ MI_KURUMA, MISSION_BLOCKCAR_CLOSE, 70.0f, 0 },
	{ MI_KURUMA, MISSION_BLOCKCAR_CLOSE, 24.0f, DUTY_NO_TARGET },
	{ MI_KURUMA, MISSION_GOTOCOORDS, 20.0f, 0 },
	{ MI_KURUMA, MISSION_GOTOCOORDS_STRAIGHT, 70.0f, 0 },
	{ MI_KURUMA, MISSION_GOTOCOORDS_ACCURATE, 16.0f, 0 },
	{ MI_KURUMA, MISSION_GOTOCOORDS_ACCURATE, 60.0f, DUTY_STRAIGHT },
	{ MI_KURUMA, MISSION_GOTO_COORDS_STRAIGHT_ACCURATE, 70.0f, 0 },
	{ MI_KURUMA, MISSION_GOTO_COORDS_STRAIGHT_ACCURATE, 0.5f, 0 },
	{ MI_AMBULAN, MISSION_GOTOCOORDS_STRAIGHT, 18.0f, DUTY_CALLED },
	{ MI_AMBULAN, MISSION_EMERGENCYVEHICLE_STOP, 18.0f, DUTY_CALLED | DUTY_STOPS },
	{ MI_FIRETRUCK, MISSION_EMERGENCYVEHICLE_STOP, 18.0f, DUTY_CALLED | DUTY_STOPS },
	{ MI_FIRETRUCK, MISSION_EMERGENCYVEHICLE_STOP, 18.0f, DUTY_CALLED | DUTY_STOPS | DUTY_FIRE },
	{ MI_POLICE, MISSION_CRUISE, 7.0f, DUTY_WANTED },
	{ MI_POLICE, MISSION_CRUISE, 30.0f, DUTY_WANTED },
};

bool gPursuit;
static CVehicle *gDutyCar, *gDutyTarget;

static void
RemovePedsIn(CVehicle *car)
{
	for(int32 i = -1; i < car->m_nNumMaxPassengers; i++){
		CPed *ped = i < 0 ? car->pDriver : car->pPassengers[i];
		if(ped && !ped->IsPlayer())
			ped->FlagToDestroyWhenNextProcessed();
	}
}

static bool
IsSomebodyBusyWith(CVehicle *car)
{
	int32 atDoors = car->m_nNumGettingIn | car->m_nGettingInFlags | car->m_nGettingOutFlags;
	return FindPlayerVehicle() == car || atDoors != 0;
}

static void
RemoveDutyCar(CVehicle *&car)
{
	if(car == nil)
		return;
	RemovePedsIn(car);
	if(IsSomebodyBusyWith(car)){
		car = nil;
		return;
	}
	RemoveCar(car);
}

static CVehicle*
FindRoomForDuty(int32 model, float dist, int32 turn)
{
	CVector centre = FindPlayerCoors();
	for(int32 i = 0; i < 24; i++){
		float angle = (turn*5 + i) % 24 * (TWOPI/24.0f);
		CVehicle *car = SpawnParkedCar(model, centre + CVector(dist*Cos(angle), dist*Sin(angle), 0.0f));
		if(car)
			return car;
	}
	return nil;
}

static void
KeepDutyCar(CVehicle *&place, CVehicle *car)
{
	place = car;
	if(car)
		car->RegisterReference((CEntity**)&place);
}

static void
PrepareForDuty(const Duty &duty, CPlayerPed *player)
{
	player->SetWantedLevel(duty.how & DUTY_WANTED ? 2 : 0);
	player->m_pWanted->m_bIgnoredByEveryone = !!(duty.how & DUTY_IGNORED);
	RemoveDutyCar(gDutyTarget); // first, so that the car that hunts it forgets it
	RemoveDutyCar(gDutyCar);
}

static void
CallToDuty(const Duty &duty, CVehicle *car)
{
	if(!(duty.how & DUTY_CALLED))
		return;
	if(duty.model == MI_AMBULAN){
		car->bIsAmbulanceOnDuty = true;
		CCarCtrl::NumAmbulancesOnDuty++;
	}else{
		car->bIsFireTruckOnDuty = true;
		CCarCtrl::NumFiretrucksOnDuty++;
	}
	if(duty.how & DUTY_FIRE)
		gFireManager.StartFire(car->GetPosition() + CVector(9.0f, 0.0f, 0.0f), 1.0f, false);
}

static bool
IsMissionBetween(const Duty &duty, int32 first, int32 last)
{
	return duty.mission >= first && duty.mission <= last;
}

static void
SetDutyTarget(const Duty &duty, CVehicle *car, int32 turn)
{
	car->AutoPilot.m_pTargetCar = nil;
	if(!IsMissionBetween(duty, MISSION_RAMCAR_FARAWAY, MISSION_BLOCKCAR_CLOSE) || duty.how & DUTY_NO_TARGET)
		return;
	// a police car hunts the player's car, if there is one
	CVehicle *target = car->bIsLawEnforcer ? FindPlayerVehicle() : nil;
	if(target == nil){
		KeepDutyCar(gDutyTarget, FindRoomForDuty(MI_TAXI, 6.0f, turn + 7));
		target = gDutyTarget;
	}
	car->AutoPilot.m_pTargetCar = target;
	if(target)
		target->RegisterReference((CEntity**)&car->AutoPilot.m_pTargetCar);
}

static bool
StartDuty(const Duty &duty, int32 turn, CPlayerPed *player)
{
	PrepareForDuty(duty, player);
	bool toPlace = IsMissionBetween(duty, MISSION_GOTOCOORDS, MISSION_GOTO_COORDS_STRAIGHT_ACCURATE);
	KeepDutyCar(gDutyCar, FindRoomForDuty(duty.model, toPlace ? 12.0f : duty.dist, turn));
	if(gDutyCar == nil)
		return false;
	CVehicle *car = gDutyCar;
	car->SetUpDriver();
	car->VehicleCreatedBy = turn & 1 ? MISSION_VEHICLE : RANDOM_VEHICLE;
	car->SetStatus(STATUS_PHYSICS);
	car->bEngineOn = true;
	CCarCtrl::JoinCarWithRoadSystem(car);
	car->AutoPilot.m_nCarMission = (eCarMission)duty.mission;
	car->AutoPilot.m_nTempAction = TEMPACT_NONE;
	car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	car->AutoPilot.m_nCruiseSpeed = duty.how & DUTY_STOPS ? 0 : 15;
	car->AutoPilot.m_bIgnorePathfinding = !!(duty.how & DUTY_STRAIGHT);
	car->AutoPilot.m_vecDestinationCoors = car->GetPosition() + car->GetForward()*duty.dist;
	SetDutyTarget(duty, car, turn);
	CallToDuty(duty, car);
	return true;
}

static void
HashDuty(void)
{
	if(gDutyCar == nil)
		return;
	gYardHash.I32(gDutyCar->GetStatus());
	gYardHash.I32(gDutyCar->AutoPilot.m_nCarMission);
	gYardHash.I32(gDutyCar->AutoPilot.m_nTempAction);
	gYardHash.U32(gDutyCar->AutoPilot.m_nTimeTempAction);
	gYardHash.I32(gDutyCar->AutoPilot.m_nCruiseSpeed);
	gYardHash.I32(gDutyCar->AutoPilot.m_nDrivingStyle);
	gYardHash.I32(gDutyCar->m_bSirenOrAlarm);
	gYardHash.I32(gDutyCar->m_nCarHornTimer);
	gYardHash.Vec(gDutyCar->GetPosition());
}

static void
LoadDutyPeds(void)
{
	CStreaming::RequestModel(MI_COP, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_MEDIC, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_FIREMAN, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
}

static void
WriteDuty(const Duty &duty, int32 turn)
{
	if(gTrace && gDutyCar)
		fprintf(gTrace, "# pursuit %d at frame %d: mission %d is %d, action %d, siren %d, %.1f from the player\n", turn, gFrame, duty.mission,
			gDutyCar->AutoPilot.m_nCarMission, gDutyCar->AutoPilot.m_nTempAction, gDutyCar->m_bSirenOrAlarm,
			(gDutyCar->GetPosition() - FindPlayerCoors()).Magnitude());
}

void
UpdatePursuit(void)
{
	int32 frame = ViewFrame(), turn = frame / DUTY_FRAMES;
	CPlayerPed *player = LivingPlayer();
	if(player == nil)
		return;
	player->m_fHealth = 100.0f;
	if(FindPlayerVehicle())
		FindPlayerVehicle()->m_fHealth = 1000.0f;
	if(frame == 0)
		LoadDutyPeds();
	const Duty &duty = aDuties[turn % ARRAY_SIZE(aDuties)];
	frame %= DUTY_FRAMES;
	if(frame == 0 && !StartDuty(duty, turn, player))
		WriteNoRoom("pursuit", turn);
	HashDuty();
	if(frame == DUTY_FRAMES - 1)
		WriteDuty(duty, turn);
}

// ---------------------------------------------------------------------------
// "figures": the lines of the page with the statistics, and the names for how good a criminal the player is, for all
// kinds of numbers.
// "medics": people who lie on the ground, and medics who find them, sit into the ambulance, or meet a player with a bat
// or a gun.
// ---------------------------------------------------------------------------

bool gFigures;
bool gMedics;
enum { FIGURE_LINES = 64, MEDIC_FRAMES = 330 };

// not the game's random numbers: each frame's figures depend on its number only
static int32
Figure(int32 turn, int32 i, int32 most)
{
	uint32 x = (uint32)(turn*7919 + i*104729 + 12345);
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	return x % 3 == 0 ? 0 : (int32)(x / 3 % (uint32)most);
}

static void
SetFigures(int32 turn)
{
	static const int32 kills[] = { 0, 12, 40, 100, 200, 300, 500, 800, 1200, 1700, 2200, 2900, 3700, 4700, 6000 };
	int32 *counts[] = { &CStats::MissionsGiven, &CStats::MissionsPassed, &CStats::NumberKillFrenziesPassed, &CStats::NumberOfUniqueJumpsFound,
		&CStats::DaysPassed, &CStats::PeopleKilledByPlayer, &CStats::PeopleKilledByOthers, &CStats::CarsExploded, &CStats::TimesArrested, &CStats::TimesDied,
		&CStats::HelisDestroyed, &CStats::KgsOfExplosivesUsed, &CStats::InstantHitsHitByPlayer, &CStats::ElBurroTime, &CStats::Record4x4One,
		&CStats::Record4x4Two, &CStats::Record4x4Three, &CStats::Record4x4Mayhem, &CStats::LongestFlightInDodo, &CStats::TimeTakenDefuseMission,
		&CStats::CarsCrushed, &CStats::HighestScores[0], &CStats::HighestScores[1], &CStats::HighestScores[2], &CStats::HighestScores[3],
		&CStats::HighestScores[4], &CStats::mmRain, &CStats::MaximumJumpFlips, &CStats::MaximumJumpSpins, &CStats::PassengersDroppedOffWithTaxi,
		&CStats::MoneyMadeWithTaxi, &CStats::LivesSavedWithAmbulance, &CStats::HighestLevelAmbulanceMission, &CStats::CriminalsCaught,
		&CStats::FiresExtinguished };
	for(int32 i = 0; i < ARRAY_SIZE(counts); i++)
		*counts[i] = Figure(turn, i, 90);
	for(int32 i = 0; i < NUM_PEDTYPES; i++)
		CStats::PedsKilledOfThisType[i] = Figure(turn, 40 + i, 30);
	CStats::InstantHitsFiredByPlayer = turn % 3 == 0 ? 0 : CStats::InstantHitsHitByPlayer + 70;
	CStats::TotalProgressInGame = turn % 4 == 0 ? 0 : 154;
	CStats::ProgressMade = Figure(turn, 90, 160);
	CStats::BestStuntJump = turn % 10;
	CStats::TotalLegitimateKills = kills[turn % ARRAY_SIZE(kills)];
	CStats::IndustrialPassed = turn / 15 & 1;
	CStats::CommercialPassed = turn / 15 & 2;
	CStats::DistanceTravelledOnFoot = Figure(turn, 91, 9000) + 0.5f;
	CStats::DistanceTravelledInVehicle = Figure(turn, 92, 90000) + 0.25f;
	CStats::MaximumJumpDistance = Figure(turn, 93, 200) + 0.75f;
	CStats::MaximumJumpHeight = Figure(turn, 94, 60) + 0.5f;
}

static void
HashText(const wchar *text)
{
	for(int32 i = 0; text && text[i] && i < 200; i++)
		gYardHash.I32(text[i]);
	gYardHash.I32(-1);
}

void
UpdateFigures(void)
{
	int32 frame = ViewFrame(), turn = frame / FIGURE_LINES;
	if(frame < 0 || FindPlayerPed() == nil)
		return;
	SetFigures(turn);
	gYardHash.I32(CStats::FindCriminalRatingNumber());
	HashText(CStats::FindCriminalRatingString());
	int32 language = FrontEndMenuManager.m_PrefsLanguage;
	FrontEndMenuManager.m_PrefsLanguage = turn & 1 ? CMenuManager::LANGUAGE_FRENCH : CMenuManager::LANGUAGE_AMERICAN;
	gYardHash.I32(FrontEndMenuManager.ConstructStatLine(99999));
	gUString[0] = gUString2[0] = '\0';
	FrontEndMenuManager.ConstructStatLine(frame % FIGURE_LINES);
	HashText(gUString);
	HashText(gUString2);
	FrontEndMenuManager.m_PrefsLanguage = language;
}

static CPed *gVictims[2], *gMedicPeds[3];

static void
RemovePedsOf(CPed **peds, int32 num)
{
	for(int32 i = 0; i < num; i++){
		if(peds[i] && !peds[i]->bInVehicle)
			CPopulation::RemovePed(peds[i]);
		peds[i] = nil;
	}
}

struct MedicCase { int32 victims, medics; bool ambulance, threat, fire; };

static const MedicCase aMedicCases[] = {
	{ 1, 3, false, false, false },
	{ 2, 2, false, false, false },
	{ 0, 2, true, false, false },
	{ 0, 2, false, true, false },
	{ 0, 2, false, true, false },
	{ 1, 2, false, false, true }
};

static void
PlaceVictim(CPlayerPed *player, int32 turn, int32 i)
{
	KeepPed(gVictims[i], SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 6.0f + 4.0f*i, turn*1.1f + i)));
	if(gVictims[i])
		HurtPed<CPed>(Wound{ gVictims[i], player, WEAPONTYPE_COLT45, 1000.0f, PEDPIECE_TORSO, 0 }, 0);
}

static void
PlaceAmbulance(int32 turn)
{
	for(int32 i = 0; i < 5 && gDutyCar == nil; i++)
		KeepDutyCar(gDutyCar, FindRoomForDuty(MI_AMBULAN, 9.0f + 5.0f*i, turn));
}

static void
PlaceMedic(CPlayerPed *player, int32 turn, int32 i, bool threat)
{
	KeepPed(gMedicPeds[i], SpawnPed(PEDTYPE_EMERGENCY, MI_MEDIC, gDutyCar ? gDutyCar->GetPosition() + gDutyCar->GetRight()*(-6.0f - i) :
		PlaceAround(player, 7.0f + i, turn*1.1f + 0.6f + i*0.4f)));
	CPed *medic = gMedicPeds[i];
	if(medic == nil)
		return;
	if(threat)
		medic->m_fearFlags |= PED_FLAG_PLAYER1;
	if(gDutyCar){
		medic->m_pMyVehicle = gDutyCar;
		gDutyCar->RegisterReference((CEntity**)&medic->m_pMyVehicle);
	}
}

static void
PlaceMedics(CPlayerPed *player, int32 turn)
{
	// 0 one victim, 1 two victims, 2 an ambulance and nobody hurt, 3 and 4 the player threatens them, 5 a victim who burns
	int32 what = turn % ARRAY_SIZE(aMedicCases);
	const MedicCase &c = aMedicCases[what];
	RemovePedsOf(gVictims, ARRAY_SIZE(gVictims));
	RemovePedsOf(gMedicPeds, ARRAY_SIZE(gMedicPeds));
	RemoveDutyCar(gDutyCar);
	ScenarioWeapon(what == 3 ? "bat" : "uzi");
	int32 i;
	for(i = 0; i < c.victims; i++)
		PlaceVictim(player, turn, i);
	if(c.ambulance)
		PlaceAmbulance(turn);
	for(i = 0; i < c.medics; i++)
		PlaceMedic(player, turn, i, c.threat);
	if(c.fire && gVictims[0])
		gFireManager.StartFire(gVictims[0], player, 0.8f, false);
}

static void
ReportVictims(void)
{
	for(int32 i = 0; i < ARRAY_SIZE(gVictims); i++)
		if(gVictims[i])
			gAccidentManager.ReportAccident(gVictims[i]);
	if(gTrace)
		fprintf(gTrace, "# medics at frame %d: ambulance %d, %d accidents, first victim %d, health %.1f\n", gFrame, gDutyCar != nil, gAccidentManager.CountActiveAccidents(),
			gVictims[0] ? gVictims[0]->m_nPedState : -1, gVictims[0] ? gVictims[0]->m_fHealth : 0.0f);
}

static void
HashMedic(int32 i, int32 frame)
{
	CEmergencyPed *medic = (CEmergencyPed*)gMedicPeds[i];
	if(medic == nil)
		return;
	gYardHash.I32(medic->m_nPedState);
	gYardHash.I32(medic->m_nEmergencyPedState);
	gYardHash.I32(medic->m_objective);
	gYardHash.Vec(medic->GetPosition());
	if(gTrace && frame % 60 == 59)
		fprintf(gTrace, "# medic %d of case %d at frame %d: state %d, %d, objective %d, in a car %d\n", i, frame / MEDIC_FRAMES % (int32)ARRAY_SIZE(aMedicCases), gFrame,
			medic->m_nPedState, medic->m_nEmergencyPedState, medic->m_objective, medic->bInVehicle);
}

void
UpdateMedics(void)
{
	int32 frame = ViewFrame(), i;
	CPlayerPed *player = LivingPlayer();
	if(player == nil || player->bInVehicle)
		return;
	player->m_fHealth = 100.0f;
	player->SetWantedLevel(0);
	if(frame % MEDIC_FRAMES == 0)
		PlaceMedics(player, frame / MEDIC_FRAMES);
	if(frame % MEDIC_FRAMES == 45)
		ReportVictims();
	for(i = 0; i < ARRAY_SIZE(gMedicPeds); i++)
		HashMedic(i, frame);
	for(i = 0; i < ARRAY_SIZE(gVictims); i++)
		if(gVictims[i])
			gYardHash.F(gVictims[i]->m_fHealth);
}

} // namespace harness

#endif
