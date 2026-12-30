#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "garagekinds": a real garage becomes one of every type in every state, with its door shut, half open and open, sliding and
// turning, with and without a car and a ped inside. Each is updated once, then the garage is as before. In between it is
// asked all the questions that the game has about garages.

bool gGarageKinds;

enum { NUM_TYPES = GARAGE_MISSION_KEEPCAR_REMAINCLOSED, NUM_STATES = GS_AFTERDROPOFF + 1, NUM_DOORS = 3 };
enum { ROUND = NUM_TYPES*NUM_STATES };

static CVehicle *gGuestCar;
static CPed *gGuest;
static int32 gKindGarage;

static CVector
MiddleOfGarage(CGarage &garage)
{
	return CVector(garage.GetGarageCenterX(), garage.GetGarageCenterY(), garage.m_fZ1 + 1.0f);
}

static void
FindGuestCar(const CVector &pos)
{
	if(gGuestCar)
		return;
	gGuestCar = SpawnParkedCar(MI_KURUMA, pos);
	if(gGuestCar)
		gGuestCar->RegisterReference((CEntity**)&gGuestCar);
}

static void
FindGuest(const CVector &pos)
{
	if(gGuest)
		return;
	gGuest = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, pos);
	if(gGuest)
		gGuest->RegisterReference((CEntity**)&gGuest);
}

static void
FindGuests(CGarage &garage)
{
	CVector pos = MiddleOfGarage(garage);
	FindGuestCar(pos);
	FindGuest(pos + CVector(2.0f, 0.0f, 0.0f));
}

static void
SendGuestsAway(CGarage &garage, bool away)
{
	CVector pos = MiddleOfGarage(garage) + CVector(0.0f, 0.0f, away ? 40.0f : 0.0f);
	if(gGuestCar)
		gGuestCar->Teleport(pos);
	if(gGuest)
		gGuest->Teleport(pos + CVector(2.0f, 0.0f, 0.0f));
}

static float
DoorPosition(CGarage &garage, int32 door)
{
	const float positions[NUM_DOORS] = { 0.01f, garage.m_fDoorHeight*0.5f, garage.m_fDoorHeight - 0.01f };
	return positions[door];
}

static void
MakeUpGarage(CGarage &garage, int32 no)
{
	bool late = no / (ROUND*NUM_DOORS) & 1;
	garage.m_eGarageType = 1 + no % NUM_TYPES;
	garage.m_eGarageState = no / NUM_TYPES % NUM_STATES;
	garage.m_bRotatedDoor = late;
	garage.m_fDoorPos = DoorPosition(garage, no / ROUND % NUM_DOORS);
	garage.m_nTimeToStartAction = no & 1 ? 0 : CTimer::GetTimeInMilliseconds() + 1000;
	garage.m_nTargetModelIndex = late ? MI_SECURICA : MI_POLICE;
	garage.m_pTarget = no / 5 % 3 ? gGuestCar : nil;
	garage.m_bDeactivated = false;
	CGarages::BankVansCollected = CGarages::PoliceCarsCollected = no % 5;
}

static void
HashGarage(CGarage &garage)
{
	gYardHash.I32(garage.m_eGarageType);
	gYardHash.I32(garage.m_eGarageState);
	gYardHash.F(garage.m_fDoorPos);
	gYardHash.I32(garage.m_nTimeToStartAction);
	gYardHash.I32(garage.m_bCollectedCarsState);
	gYardHash.I32(garage.m_bClosingWithoutTargetCar);
	gYardHash.I32(garage.m_bResprayHappened);
	gYardHash.I32(CGarages::bCamShouldBeOutisde);
	gYardHash.I32(CGarages::BankVansCollected);
	gYardHash.I32(CGarages::PoliceCarsCollected);
	gYardHash.I32(CWorld::Players[CWorld::PlayerInFocus].m_nMoney);
	gYardHash.I32(gGuestCar != nil);
	if(garage.m_pDoor1)
		gYardHash.Mat(garage.m_pDoor1->GetMatrix());
}

static void
PutGarageBack(CGarage &garage, CGarage &before)
{
	before.m_pDoor1 = garage.m_pDoor1; // it may have found a door
	before.m_pDoor2 = garage.m_pDoor2;
	before.m_bDoor1PoolIndex = garage.m_bDoor1PoolIndex;
	before.m_bDoor2PoolIndex = garage.m_bDoor2PoolIndex;
	before.m_bDoor1IsDummy = garage.m_bDoor1IsDummy;
	before.m_bDoor2IsDummy = garage.m_bDoor2IsDummy;
	garage = before;
	garage.m_pTarget = nil; // the car may be gone
	garage.UpdateDoorsHeight();
}

// The doors move with the garage that is only made up, and back again.
static void
UpdateAs(CGarage &garage, int32 no)
{
	CGarage before = garage;
	MakeUpGarage(garage, no);
	garage.Update();
	HashGarage(garage);
	PutGarageBack(garage, before);
}

static void
AskGarage(CGarage &garage, int32 no)
{
	CVehicle *other = no & 1 ? gGuestCar : nil;
	CVector pos = FindPlayerCoors();
	gYardHash.I32(garage.IsGarageEmpty());
	gYardHash.I32(garage.IsPlayerEntirelyInsideGarage());
	gYardHash.I32(garage.IsPlayerOutsideGarage());
	gYardHash.I32(garage.IsStaticPlayerCarEntirelyInside());
	gYardHash.I32(garage.IsAnyOtherCarTouchingGarage(other));
	if(gGuest) // it takes the shape of this one for all others
		gYardHash.I32(garage.IsAnyOtherPedTouchingGarage(no & 1 ? gGuest : FindPlayerPed()));
	gYardHash.I32(garage.IsAnyCarBlockingDoor());
	gYardHash.I32(garage.CountCarsWithCenterPointWithinGarage(other));
	gYardHash.F(garage.CalcDistToGarageRectangleSquared(pos.x, pos.y));
	gYardHash.F(garage.CalcSmallestDistToGarageDoorSquared(pos.x, pos.y));
	int32 model = MI_LANDSTAL + no % 60;
	uint8 collected = garage.m_bCollectedCarsState;
	gYardHash.I32(garage.Does60SecondsNeedThisCarAtAll(model));
	gYardHash.I32(garage.Does60SecondsNeedThisCar(model));
	garage.MarkThisCarAsCollectedFor60Seconds(model);
	gYardHash.I32(garage.Does60SecondsNeedThisCar(model));
	garage.m_bCollectedCarsState = collected;
	gYardHash.I32(CGarages::IsPointInAGarageCameraZone(pos));
	gYardHash.I32(CGarages::IsPointWithinHideOutGarage(pos));
	gYardHash.I32(CGarages::IsPointWithinAnyGarage(pos));
}

// what happens to a garage of every type and state when the player is arrested, or the script opens or shuts it
static void
OrderGarage(CGarage &garage, int32 no)
{
	uint8 type = garage.m_eGarageType, state = garage.m_eGarageState;
	for(int32 order = 0; order < 3; order++){
		garage.m_eGarageType = 1 + no % NUM_TYPES;
		garage.m_eGarageState = no / NUM_TYPES % NUM_STATES;
		if(order == 0)
			garage.PlayerArrestedOrDied();
		else if(order == 1)
			garage.OpenThisGarage();
		else
			garage.CloseThisGarage();
		gYardHash.I32(garage.m_eGarageState);
	}
	garage.m_eGarageType = type;
	garage.m_eGarageState = state;
}

enum { IN_GARAGE, BESIDE_GARAGE, OFF_CORNER, NUM_PLACES }; // the game has a rule of its own for an ice-cream van off that corner

static void
PlacePlayer(CPlayerPed *player, CGarage &garage, int32 place)
{
	CVector pos = MiddleOfGarage(garage) + CVector(0.0f, 0.0f, 1.0f);
	if(place == BESIDE_GARAGE)
		pos.x = garage.m_fX2 + 8.0f;
	else if(place == OFF_CORNER)
		pos = CVector(garage.m_fX1 - 2.0f, garage.m_fY2 + 2.0f, pos.z);
	if(player->bInVehicle && player->m_pMyVehicle)
		player->m_pMyVehicle->Teleport(pos);
	else
		player->Teleport(pos);
}

static void
GoToGarage(CPlayerPed *player, CGarage &garage)
{
	CVector pos = MiddleOfGarage(garage) + CVector(0.0f, 0.0f, 1.0f);
	CStreaming::LoadScene(pos);
	garage.RefreshDoorPointers(true);
	PlacePlayer(player, garage, IN_GARAGE);
}

static void
GoToNextGarage(CPlayerPed *player)
{
	do
		gKindGarage = (gKindGarage + 7) % CGarages::NumGarages;
	while(!CGarages::aGarages[gKindGarage].IsUsed());
	GoToGarage(player, CGarages::aGarages[gKindGarage]);
	if(gTrace)
		fprintf(gTrace, "# garage %d at frame %d\n", gKindGarage, gFrame);
}

static void
MoveAll(CPlayerPed *player, CGarage &garage, int32 frame)
{
	FindGuests(garage);
	if(frame % 40 == 0)
		SendGuestsAway(garage, frame / 40 & 1);
	if(frame % 80 == 0)
		PlacePlayer(player, garage, frame / 80 % NUM_PLACES);
}

void
UpdateGarageKinds(void)
{
	enum { EACH_GARAGE = ROUND*2 };
	int32 frame = ViewFrame();
	CPlayerPed *player = CGarages::NumGarages == 0 ? nil : FindPlayerPed();
	if(frame < 0 || player == nil)
		return;
	player->m_fHealth = 100.0f;
	if(frame % EACH_GARAGE == 0)
		GoToNextGarage(player);
	CGarage &garage = CGarages::aGarages[gKindGarage];
	MoveAll(player, garage, frame);
	UpdateAs(garage, frame*3 % (ROUND*NUM_DOORS*2) + frame / (ROUND*2) % 3);
	OrderGarage(garage, frame);
	AskGarage(garage, frame);
}

} // namespace harness

#endif
