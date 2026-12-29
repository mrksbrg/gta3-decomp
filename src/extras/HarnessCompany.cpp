#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "company": somebody of the trade rides in the player's car, which stands beside a road, on a road or rolls. The player
// has much money, little or none. Meanwhile people of the same kind stand together, or one looks for them in vain.

bool gCompany;

enum { RIDE_FRAMES = 330, STAND_EVERY = 90, SEARCH_STEPS = 60 };

struct Ride
{
	int32 car;
	int32 money;
	int32 frequency; // milliseconds between two jerks of the car
	bool offRoad;
	bool rolls;
	bool isDriver; // else the player looks on from outside
};
static const Ride aRides[] = {
	{ MI_IDAHO, 500, 1000, true, false, true },
	{ MI_IDAHO, 5, 700, true, false, true },
	{ MI_STINGER, 500, 600, true, false, true },
	{ MI_KURUMA, 500, 320, true, false, true },
	{ MI_KURUMA, 0, 1200, false, false, true },
	{ MI_IDAHO, 200, 400, true, true, true },
	{ MI_IDAHO, 200, 260, true, false, false },
	{ MI_KURUMA, 90, 360, true, false, true },
};

static CVector gOffRoad;
static CVector gOnRoad;
static CVehicle *gRideCar;
static CPed *gCompanion;
static CPed *gStanding[3];

template<class T> static void
Remember(T *&place, T *entity)
{
	place = entity;
	if(entity)
		entity->RegisterReference((CEntity**)&place);
}

static bool
IsSoftGround(CVector &pos)
{
	CColPoint point;
	CEntity *entity;
	if(!CWorld::ProcessVerticalLine(pos + CVector(0.0f, 0.0f, 4.0f), pos.z - 20.0f, point, entity, true, false, false, false, false, false, nil))
		return false;
	pos.z = point.point.z + 1.0f;
	return point.surfaceB != SURFACE_DEFAULT && point.surfaceB != SURFACE_TARMAC && point.surfaceB != SURFACE_PAVEMENT;
}

// The nearest place on a spiral around the player that is no road.
static void
FindSoftGround(CPlayerPed *player)
{
	gOnRoad = player->GetPosition();
	gOffRoad = gOnRoad;
	for(int32 i = 1; i < SEARCH_STEPS; i++){
		CVector pos = PlaceAround(player, 2.0f * i, 0.7f * i);
		if(IsSoftGround(pos)){
			gOffRoad = pos;
			return;
		}
	}
}

static void
RemoveRide(CPlayerPed *player)
{
	StepOut();
	player->Teleport(gOnRoad);
	if(gCompanion)
		CPopulation::RemovePed(gCompanion);
	if(gRideCar){
		CWorld::Remove(gRideCar);
		delete gRideCar;
	}
}

static CVehicle*
SpawnCarNear(int32 model, const CVector &pos)
{
	CVehicle *car = SpawnParkedCar(model, pos);
	for(int32 i = 0; i < 24 && car == nil; i++){
		float angle = i % 8 * (TWOPI/8.0f), dist = 4.0f + 3.0f*(i / 8);
		car = SpawnParkedCar(model, pos + CVector(dist*Cos(angle), dist*Sin(angle), 0.0f));
	}
	return car;
}

static CPed*
SpawnCompanion(CPlayerPed *player)
{
	CPed *ped = nil;
	for(int32 i = 0; i < 12 && ped == nil; i++)
		ped = SpawnPed(PEDTYPE_PROSTITUTE, MI_PROSTITUTE, PlaceAround(player, 4.0f + i / 6 * 3.0f, 1.0f + i));
	return ped;
}

static void
StartRide(CPlayerPed *player, const Ride &ride)
{
	CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	Remember(gRideCar, SpawnCarNear(ride.car, ride.offRoad ? gOffRoad : gOnRoad));
	Remember(gCompanion, SpawnCompanion(player));
	if(gRideCar == nil || gCompanion == nil)
		return;
	if(ride.isDriver)
	{
		player->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, gRideCar);
		player->WarpPedIntoCar(gRideCar);
	}
	else
		gRideCar->SetUpDriver();
	if(gRideCar->AddPassenger(gCompanion)){
		gCompanion->m_pMyVehicle = gRideCar;
		gCompanion->m_pMyVehicle->RegisterReference((CEntity**)&gCompanion->m_pMyVehicle);
		gCompanion->bInVehicle = true;
		gCompanion->bUsesCollision = false;
		gCompanion->SetPedState(PED_DRIVING);
	}
	info.m_pHooker = (CCivilianPed*)gCompanion;
	info.m_nMoney = ride.money;
	info.m_nSexFrequency = ride.frequency;
	info.m_nNextSexFrequencyUpdateTime = CTimer::GetTimeInMilliseconds() + 500;
	info.m_nNextSexMoneyUpdateTime = CTimer::GetTimeInMilliseconds() + 800;
}

static void
KeepRide(const Ride &ride)
{
	if(gRideCar == nil)
		return;
	float speed = ride.rolls ? 0.1f : 0.0f;
	gRideCar->SetMoveSpeed(speed * gRideCar->GetForward());
	gRideCar->SetTurnSpeed(0.0f, 0.0f, 0.0f);
}

static void
StandTogether(CPlayerPed *player, int32 turn)
{
	for(int32 i = 0; i < ARRAY_SIZE(gStanding); i++){
		CPed *&ped = gStanding[i];
		if(ped == nil)
			Remember(ped, SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 7.0f, 2.0f + 0.3f * i)));
		else if(turn % 4 != i && ped->IsPedInControl())
			ped->SetPedState(PED_UNKNOWN);
	}
}

static void
HashPed(CPed *ped)
{
	gYardHash.I32(EntityRef(ped));
	if(ped == nil)
		return;
	gYardHash.I32(ped->m_nPedState);
	gYardHash.I32(ped->m_objective);
	gYardHash.I32(ped->bWanderPathAfterExitingCar);
	gYardHash.F(ped->m_fHealth);
	gYardHash.Vec(ped->GetPosition());
}

static void
HashCompany(CPlayerPed *player)
{
	const CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	gYardHash.I32(info.m_nMoney);
	gYardHash.I32(info.m_nSexFrequency);
	gYardHash.U32(info.m_nNextSexFrequencyUpdateTime);
	gYardHash.U32(info.m_nNextSexMoneyUpdateTime);
	gYardHash.I32(EntityRef((CEntity*)info.m_pHooker));
	HashPed(player);
	HashPed(gCompanion);
	for(CPed *ped : gStanding)
		HashPed(ped);
	if(gRideCar)
		gYardHash.Vec(gRideCar->m_vecTurnSpeed);
}

void
UpdateCompany(void)
{
	CPlayerPed *player = LivingPlayer();
	if(player == nil)
		return;
	const Ride &ride = aRides[ViewFrame() / RIDE_FRAMES % ARRAY_SIZE(aRides)];
	if(ViewFrame() == 0)
		FindSoftGround(player);
	if(ViewFrame() % RIDE_FRAMES == 0){
		RemoveRide(player);
		StartRide(player, ride);
	}
	KeepRide(ride);
	if(ViewFrame() % STAND_EVERY == 45)
		StandTogether(player, ViewFrame() / STAND_EVERY);
	HashCompany(player);
}

} // namespace harness

#endif
