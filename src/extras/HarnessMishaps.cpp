#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "mishaps": the player drives one car after another, and to each something happens that is rare in a game: burst tyres,
// a bomb that waits for the next driver, a siren, a fire, a car that jumps or flies, every kind of damage, the edge of
// the world. The driver steers, by the number of the frame alone.

bool gMishaps;

enum { TYRES, BOMB, SIREN, FIRE, JUMPS, LIFTS, FLIES, DAMAGE, EDGE };
enum { MISHAP_FRAMES = 90, EDGE_FRAMES = 9 };

struct Mishap
{
	int32 model;
	int32 what;
	int32 detail; // the tyres, or the way to fly
};
static const Mishap aMishaps[] = {
	{ MI_KURUMA, TYRES, 0x3 },
	{ MI_YARDIE, LIFTS, 0 },
	{ MI_KURUMA, FLIES, FLIGHT_MODEL_HELI },
	{ MI_KURUMA, BOMB, CARBOMB_ONIGNITION },
	{ MI_STINGER, TYRES, 0xC },
	{ MI_MRWHOOP, SIREN, 0 },
	{ MI_KURUMA, FLIES, FLIGHT_MODEL_RCPLANE },
	{ MI_TAXI, DAMAGE, 0 },
	{ MI_STINGER, JUMPS, 0 },
	{ MI_PATRIOT, TYRES, 0xF },
	{ MI_KURUMA, FLIES, FLIGHT_MODEL_SEAPLANE },
	{ MI_FIRETRUCK, FIRE, 0 },
	{ MI_POLICE, SIREN, 0 },
	{ MI_KURUMA, BOMB, CARBOMB_TIMED },
	{ MI_KURUMA, FLIES, FLIGHT_MODEL_DODO },
	{ MI_KURUMA, EDGE, 0 },
};

static CVector gHome;
static CVehicle *gMishapCar; // that the player drives
static CVehicle *gHitCar;    // that has a driver of its own

static void
DropMishapCar(CVehicle *&car)
{
	if(car == nil)
		return;
	CPed *driver = car->pDriver;
	if(driver && !driver->IsPlayer())
		driver->FlagToDestroyWhenNextProcessed();
	CWorld::Remove(car);
	delete car; // its reference makes the pointer nil
}

static void
KeepMishapCar(CVehicle *&place, CVehicle *car)
{
	place = car;
	if(car)
		car->RegisterReference((CEntity**)&place);
}

static void
LeaveMishapCar(CPlayerPed *player)
{
	CVehicle::bCheat3 = false;
	if(player->bInVehicle && player->m_pMyVehicle){
		player->m_pMyVehicle->RemoveDriver();
		player->bInVehicle = false;
		player->m_pMyVehicle = nil;
		player->SetPedState(PED_IDLE);
		player->bUsesCollision = true;
	}
	DropMishapCar(gMishapCar);
	DropMishapCar(gHitCar);
	player->Teleport(gHome);
	player->SetMoveSpeed(0.0f, 0.0f, 0.0f);
}

static CVehicle*
FindRoomForMishap(int32 model, int32 turn)
{
	for(int32 i = 0; i < 48; i++){
		float angle = (turn*5 + i) % 24 * (TWOPI/24.0f), dist = i < 24 ? 8.0f : 14.0f;
		CVehicle *car = SpawnParkedCar(model, gHome + CVector(dist*Cos(angle), dist*Sin(angle), 0.0f));
		if(car)
			return car;
	}
	return nil;
}

static void
PrepareMishap(const Mishap &mishap, int32 turn)
{
	CAutomobile *car = (CAutomobile*)gMishapCar;
	switch(mishap.what){
	case TYRES:
		for(int32 i = 0; i < 4; i++)
			if(mishap.detail & 1 << i)
				car->BurstTyre(CAR_PIECE_WHEEL_LF + i); // the pieces are in another order than the wheels
		break;
	case BOMB:
		car->m_bombType = mishap.detail;
		car->bCanBeDamaged = false; // it goes off, and the car stays whole
		break;
	case FIRE:
		car->bCanBeDamaged = false;
		break;
	case FLIES:
		car->SetPosition(car->GetPosition() + CVector(0.0f, 0.0f, turn & 16 ? 90.0f : 30.0f));
		car->SetMoveSpeed(car->GetForward()*0.6f);
		break;
	case JUMPS:
		CVehicle::bCheat3 = true;
		break;
	case DAMAGE:
		KeepMishapCar(gHitCar, FindRoomForMishap(turn & 16 ? MI_POLICE : MI_KURUMA, turn + 9));
		break;
	}
}

static bool
StartMishap(const Mishap &mishap, int32 turn, CPlayerPed *player)
{
	LeaveMishapCar(player);
	KeepMishapCar(gMishapCar, FindRoomForMishap(mishap.model, turn));
	if(gMishapCar == nil)
		return false;
	gMishapCar->VehicleCreatedBy = MISSION_VEHICLE;
	player->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, gMishapCar);
	player->WarpPedIntoCar(gMishapCar);
	PrepareMishap(mishap, turn);
	return true;
}

// one side of the world after the other, twice, the car once to the left and once to the right of the way out
static void
PutAtEdge(int32 no)
{
	int32 side = no % 4;
	float out = side & 1 ? -1.0f : 1.0f, along = no % 8 < 4 ? 0.6f : -0.6f;
	CVector pos(side < 2 ? 1895.0f*out : 300.0f, side < 2 ? 300.0f : 1895.0f*out, 60.0f);
	CVector ahead(side < 2 ? out : along, side < 2 ? along : out, 0.0f);
	gMishapCar->SetPosition(pos);
	gMishapCar->SetHeading(CGeneral::LimitRadianAngle(Atan2(-ahead.x, ahead.y)));
	gMishapCar->SetMoveSpeed(ahead*0.9f);
}

// every kind of damage, to a car that somebody else drives; every other time it is proof against that
static void
HurtCar(int32 no, CPlayerPed *player)
{
	if(gHitCar == nil)
		return;
	if(gHitCar->pDriver == nil && no % 4 == 0)
		gHitCar->SetUpDriver();
	static const eWeaponType kinds[] = { WEAPONTYPE_UNARMED, WEAPONTYPE_BASEBALLBAT, WEAPONTYPE_COLT45, WEAPONTYPE_SNIPERRIFLE, WEAPONTYPE_ROCKETLAUNCHER,
		WEAPONTYPE_MOLOTOV, WEAPONTYPE_GRENADE, WEAPONTYPE_FLAMETHROWER, WEAPONTYPE_RAMMEDBYCAR, WEAPONTYPE_FALL, WEAPONTYPE_UZI_DRIVEBY };
	int32 way = no / ARRAY_SIZE(kinds);
	CVehicle *car = gHitCar;
	car->bMeleeProof = car->bBulletProof = car->bExplosionProof = car->bFireProof = car->bCollisionProof = way % 3 == 1;
	car->bOnlyDamagedByPlayer = way % 3 == 2;
	car->VehicleCreatedBy = no & 1 ? RANDOM_VEHICLE : MISSION_VEHICLE;
	car->AutoPilot.m_nCarMission = MISSION_CRUISE;
	if(car->GetStatus() != STATUS_WRECKED)
		car->SetStatus(STATUS_PHYSICS);
	car->m_fHealth = no % 5 == 4 ? 255.0f : 1000.0f;
	car->InflictDamage(no % 3 == 0 ? nil : player, kinds[no % ARRAY_SIZE(kinds)], 20.0f);
}

static void
GoOnWithMishap(const Mishap &mishap, int32 frame, CPlayerPed *player)
{
	CAutomobile *car = (CAutomobile*)gMishapCar;
	switch(mishap.what){
	case BOMB:
		if(frame == 40)
			car->bDriverLastFrame = false; // as if the next driver had sat down
		break;
	case FIRE:
		car->m_fHealth = 200.0f;
		break;
	case FLIES:
		car->FlyingControl((eFlightModel)mishap.detail);
		break;
	case DAMAGE:
		HurtCar(frame, player);
		break;
	case EDGE:
		if(frame % EDGE_FRAMES == 1)
			PutAtEdge(frame / EDGE_FRAMES);
		break;
	}
}

static void
HashMishap(void)
{
	gYardHash.I32(gMishapCar->GetStatus());
	gYardHash.Mat(gMishapCar->GetMatrix());
	gYardHash.Vec(gMishapCar->m_vecMoveSpeed);
	gYardHash.Vec(gMishapCar->m_vecTurnSpeed);
	gYardHash.I32(gMishapCar->m_bSirenOrAlarm);
	gYardHash.I32(gMishapCar->m_nCarHornTimer);
	gYardHash.I32(gMishapCar->m_nBombTimer);
	gYardHash.I32(((CAutomobile*)gMishapCar)->m_bombType);
	for(int32 i = 0; i < 4; i++){
		gYardHash.F(((CAutomobile*)gMishapCar)->m_aSuspensionSpringRatio[i]);
		gYardHash.F(((CAutomobile*)gMishapCar)->m_aWheelSpeed[i]);
	}
	if(gHitCar){
		gYardHash.F(gHitCar->m_fHealth);
		gYardHash.I32(gHitCar->GetStatus());
		gYardHash.I32(gHitCar->m_nLastWeaponDamage);
		gYardHash.I32(((CAutomobile*)gHitCar)->Damage.GetEngineStatus());
	}
	gYardHash.I32(FindPlayerPed()->m_pWanted->m_nChaos);
}

void
UpdateMishaps(void)
{
	int32 frame = ViewFrame(), turn = frame / MISHAP_FRAMES;
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil || player->DyingOrDead())
		return;
	if(frame == 0)
		gHome = player->GetPosition();
	const Mishap &mishap = aMishaps[turn % ARRAY_SIZE(aMishaps)];
	player->m_fHealth = 100.0f;
	if(frame % MISHAP_FRAMES == 0){
		bool ok = StartMishap(mishap, turn, player);
		if(gTrace)
			fprintf(gTrace, "# mishap %d at frame %d: %s\n", turn, gFrame, ok ? "ok" : "no room");
	}
	if(gMishapCar == nil)
		return;
	GoOnWithMishap(mishap, frame % MISHAP_FRAMES, player);
	HashMishap();
}

void
SteerMishap(CControllerState &pad)
{
	int32 frame = ViewFrame();
	if(frame < 0)
		return;
	int32 what = aMishaps[frame / MISHAP_FRAMES % ARRAY_SIZE(aMishaps)].what, i = frame % MISHAP_FRAMES;
	bool lifts = what == LIFTS;
	pad.Cross = i % 60 < 45 && !lifts ? 255 : 0;
	pad.Square = i % 60 >= 50 ? 255 : 0;
	pad.LeftStickX = i / 12 % 3 == 0 ? 0 : i / 12 % 3 == 1 ? 128 : -128;
	pad.LeftStickY = i / 18 % 3 == 0 ? 0 : i / 18 % 3 == 1 ? 128 : -128;
	pad.RightStickX = lifts || what == FLIES ? (i / 7 % 3 - 1)*128 : 0;
	pad.RightStickY = lifts || what == FLIES ? (i / 11 % 3 - 1)*128 : 0;
	pad.LeftShoulder2 = what == FLIES && i / 10 % 4 == 1 ? 255 : 0;
	pad.RightShoulder2 = what == FLIES && i / 10 % 4 == 3 ? 255 : 0;
	pad.LeftShock = i % 16 < (lifts ? 6 : i / 32 % 2 ? 1 : 5) && i > 8 ? 255 : 0; // the horn, short and long
	pad.Circle = i == 20 || lifts && i % 30 == 25 ? 255 : 0;
}

} // namespace harness

#endif
