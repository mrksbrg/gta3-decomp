#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "HarnessForms.h"

namespace harness {

// "follow": every 70 frames a ped follows a leader who does something else each time.
enum { FOLLOW_WAIT, FOLLOW_WALK, FOLLOW_ATTACK, FOLLOW_DEAD, FOLLOW_CAR, FOLLOW_PLAYER, FOLLOW_TAXI, FOLLOW_FORMATION,
	FOLLOW_FAR, FOLLOW_ALONE, FOLLOW_CLEAR, FOLLOW_GUARD, FOLLOW_WARP, FOLLOW_FIGHT, FOLLOW_DRIVER, FOLLOW_RIDE, NUM_FOLLOWS };
CPed *gLeader, *gFollower;
CPed *gFollowPeds[12];

void
KeepPed(CPed *&place, CPed *ped)
{
	place = ped;
	if(ped)
		ped->RegisterReference((CEntity**)&place);
}

static bool
MayGoAway(CPed *ped)
{
	return ped && !ped->bInVehicle && ped->IsPedInControl();
}

// The peds of the last turn go away, unless they sit in a car.
void
RemoveFollowPeds(void)
{
	for(int32 i = 0; i < ARRAY_SIZE(gFollowPeds); i++){
		if(MayGoAway(gFollowPeds[i]))
			CPopulation::RemovePed(gFollowPeds[i]);
		gFollowPeds[i] = nil;
	}
}

static CPed*
AddFollowPed(const CVector &pos)
{
	CPed *ped = AddPedAt(pos);
	for(int32 i = 0; ped && i < ARRAY_SIZE(gFollowPeds); i++)
		if(gFollowPeds[i] == nil){
			KeepPed(gFollowPeds[i], ped);
			break;
		}
	return ped;
}

CVehicle*
FindRoomForCar(CPlayerPed *player)
{
	CVehicle *car = nil;
	for(int32 i = 0; i < 12 && car == nil; i++)
		car = SpawnParkedCar(MI_IDAHO, PlaceAround(player, 10.0f + i % 3 * 3.0f, i*TWOPI/12.0f));
	return car;
}

static void
StartFormation(CPed *leader, const CVector &pos, int32 round)
{
	for(int32 i = 0; i < 8; i++){
		CPed *ped = AddFollowPed(pos + CVector(Cos(i*HALFPI/2.0f), Sin(i*HALFPI/2.0f), 0.0f)*3.0f);
		if(ped == nil)
			continue;
		ped->CharCreatedBy = MISSION_CHAR;
		ped->SetObjective(OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, leader); // sets the formation to the rear
		ped->SetFormation((eFormation)(FORMATION_REAR + i));
	}
	leader->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, pos + CVector(12.0f, 0.0f, 0.0f));
	if(round & 1){ // the followers go on after the next one; without one the game would crash
		KeepPed(leader->m_pedInObjective, FindPlayerPed());
		leader->SetDead();
	}
}

struct FollowScene
{
	CPlayerPed *player;
	CVector pos;
	int32 round;
};

static void
FollowWait(const FollowScene&)
{
	gLeader->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
}

static void
FollowWalk(const FollowScene &scene)
{
	gLeader->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, scene.pos + CVector(10.0f, 5.0f, 0.0f));
}

static CPed*
AddFollowVictim(const FollowScene &scene)
{
	CPed *victim = AddFollowPed(scene.pos + CVector(-3.0f, 3.0f, 0.0f));
	if(victim){
		victim->CharCreatedBy = MISSION_CHAR;
		victim->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
		gFollower->SetCurrentWeapon(gFollower->GiveWeapon(WEAPONTYPE_COLT45, 100));
	}
	return victim;
}

static void
FollowAttack(const FollowScene &scene)
{
	CPed *victim = AddFollowVictim(scene);
	if(victim == nil)
		return;
	gLeader->SetCurrentWeapon(gLeader->GiveWeapon(WEAPONTYPE_UZI, 200));
	gLeader->SetObjective(OBJECTIVE_NONE);
	gLeader->SetLookFlag(victim, true);
	gLeader->SetWeaponLockOnTarget(victim);
	gLeader->SetAttack(victim);
}

static void
FollowDead(const FollowScene&)
{
	gLeader->SetDead();
}

static CVehicle*
OrderLeaderIntoCar(const FollowScene &scene)
{
	CVehicle *car = FindRoomForCar(scene.player);
	if(gTrace)
		fprintf(gTrace, "# follow car: %s\n", car ? "ok" : "no room");
	if(car)
		gLeader->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, car);
	return car;
}

static void
FollowCar(const FollowScene &scene)
{
	OrderLeaderIntoCar(scene);
}

static CVehicle*
SeatLeader(const FollowScene &scene)
{
	CVehicle *car = OrderLeaderIntoCar(scene);
	if(car){
		gLeader->WarpPedIntoCar(car);
		gLeader->SetObjective(OBJECTIVE_NONE);
	}
	return car;
}

static void
FollowDriver(const FollowScene &scene)
{
	SeatLeader(scene);
}

static void
FollowRide(const FollowScene &scene)
{
	CVehicle *car = SeatLeader(scene);
	if(car == nil)
		return;
	gFollower->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, car);
	gFollower->WarpPedIntoCar(car);
	gFollower->SetObjective(OBJECTIVE_NONE);
}

// guards the player against the other
static void
FollowPlayer(const FollowScene &scene)
{
	if(AddFollowVictim(scene))
		gFollower->m_fearFlags |= CPedType::GetFlag(PEDTYPE_CIVMALE);
}

static void
FollowTaxi(const FollowScene&)
{
	gFollower->m_nWaitState = WAITSTATE_PLAYANIM_TAXI;
	gFollower->UpdateFromLeader();
}

static void
FollowFormation(const FollowScene &scene)
{
	StartFormation(gLeader, scene.pos, scene.round);
}

static void
FollowFar(const FollowScene &scene)
{
	gLeader->Teleport(scene.pos + CVector(40.0f, 0.0f, 0.0f));
}

static void
FollowOnly(const FollowScene&)
{
}

static void
FollowGuard(const FollowScene &scene)
{
	gLeader->SetObjective(OBJECTIVE_GUARD_SPOT, scene.pos + CVector(3.0f, 3.0f, 0.0f));
}

static void
FollowWarp(const FollowScene&)
{
	gFollower->WarpPedToNearEntityOffScreen(gLeader);
}

static void
FollowFight(const FollowScene &scene)
{
	CPed *victim = AddFollowVictim(scene);
	if(victim)
		gLeader->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, victim);
}

// in the order of FOLLOW_WAIT and so on
static void (*const aFollows[NUM_FOLLOWS])(const FollowScene&) = { FollowWait, FollowWalk, FollowAttack, FollowDead, FollowCar, FollowPlayer,
	FollowTaxi, FollowFormation, FollowFar, FollowOnly, FollowOnly, FollowGuard, FollowWarp, FollowFight, FollowDriver, FollowRide };

static void
LeaveFollowCar(void)
{
	if(gLeader && gLeader->m_pMyVehicle)
		gLeader->SetObjective(OBJECTIVE_LEAVE_CAR, gLeader->m_pMyVehicle);
}

static void
ChangeFollow(int32 what)
{
	switch(what){
	case FOLLOW_CAR:
	case FOLLOW_DRIVER:
	case FOLLOW_RIDE: LeaveFollowCar(); break;
	case FOLLOW_CLEAR:
		if(gFollower)
			gFollower->ClearLeader();
		break;
	case FOLLOW_WAIT:
		if(gLeader)
			gLeader->SetObjective(OBJECTIVE_HAIL_TAXI);
		break;
	}
}

// false if there is no room
static bool
AddLeaderAndFollower(CPlayerPed *player, int32 what, CVector &pos)
{
	bool behind = what == FOLLOW_TAXI || what == FOLLOW_WARP; // nobody may see it
	pos = PlaceAround(player, behind ? 14.0f : 6.0f, behind ? PI : 0.3f);
	KeepPed(gLeader, what == FOLLOW_PLAYER ? player : AddFollowPed(pos));
	KeepPed(gFollower, AddFollowPed(pos + (behind ? CVector(9.0f, 9.0f, 0.0f) : CVector(2.0f, 0.0f, 0.0f))));
	return gLeader && gFollower;
}

static void
PrepareFollower(int32 what, int32 round)
{
	gFollower->CharCreatedBy = what == FOLLOW_ALONE || round & 1 ? RANDOM_CHAR : MISSION_CHAR;
	if(what == FOLLOW_ALONE)
		gFollower->m_nPedType = PEDTYPE_PROSTITUTE;
	gFollower->SetLeader(gLeader);
	gFollower->SetObjective(OBJECTIVE_NONE);
	gFollower->SetObjectiveTimer(0);
	WatchPed(gFollower);
}

static void
StartFollow(CPlayerPed *player, int32 what, int32 round)
{
	FollowScene scene;
	scene.player = player;
	scene.round = round;
	RemoveFollowPeds();
	bool ok = AddLeaderAndFollower(player, what, scene.pos);
	WriteTurn("follow", what, ok);
	if(!ok)
		return;
	if(gLeader != player)
		gLeader->CharCreatedBy = MISSION_CHAR;
	PrepareFollower(what, round);
	aFollows[what](scene);
}

void
UpdateFollow(void)
{
	enum { FOLLOW_FRAMES = 70, FOLLOW_CHANGE = 45 };
	CPlayerPed *player = PlayerOnFoot();
	if(player == nil)
		return;
	int32 turn = gFrame / FOLLOW_FRAMES;
	int32 what = turn % NUM_FOLLOWS;
	int32 frame = gFrame % FOLLOW_FRAMES;
	if(frame == FOLLOW_CHANGE)
		ChangeFollow(what);
	else if(frame == 0)
		StartFollow(player, what, turn / NUM_FOLLOWS);
}

// "errand": every 45 frames a ped gets an order that needs a car, a victim far away, or that has lost its aim. Without
// room for the ped and the car it is tried again after 5 frames, ten times.
enum { ERRAND_STEAL_CAR, ERRAND_MAKE_CAR, ERRAND_OWN_CAR, ERRAND_RAM, ERRAND_STOP, ERRAND_NOBODY, ERRAND_SHOOT_CAR,
	ERRAND_PUNCH_CAR, ERRAND_DRIVE_TO, ERRAND_FIND_CAR, ERRAND_RIDE, ERRAND_LEAVE, ERRAND_TRAIN, ERRAND_MUG,
	ERRAND_HAS_CAR, ERRAND_FLEE_CAR, ERRAND_FLEE_DRIVER, ERRAND_SIT, ERRAND_GUARD, ERRAND_KILL_IN_CAR, NUM_ERRANDS };

CVehicle *gErrandCar;

static bool
IsInUse(CVehicle *car)
{
	return car->m_nNumGettingIn != 0 || car->m_nGettingInFlags != 0 || car->m_nGettingOutFlags != 0;
}

// The car of the last turn makes room, with whoever sits in it, unless somebody is getting in or out.
void
RemoveErrandCar(void)
{
	CVehicle *car = gErrandCar;
	gErrandCar = nil;
	if(car == nil || IsInUse(car))
		return;
	CWorld::Remove(car);
	delete car;
}

CVehicle*
FindRoomForCar(CPed *ped, int32 model)
{
	CVehicle *car = nil;
	for(int32 i = 0; i < 48 && car == nil; i++)
		car = SpawnParkedCar(model, PlaceAround(ped, 7.0f + i % 4 * 4.0f, i*TWOPI/16.0f));
	gErrandCar = car;
	if(car)
		car->RegisterReference((CEntity**)&gErrandCar);
	return car;
}

CVehicle*
FindRoomForFourDoors(CPed *ped)
{
	return FindRoomForCar(ped, MI_KURUMA);
}

// On its feet at once: a ped that still falls does nothing.
CPed*
AddStandingPed(CVector pos)
{
	bool found;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &found);
	if(found)
		pos.z = ground + FEET_OFFSET;
	CPed *ped = AddFollowPed(pos);
	if(ped)
		ped->bIsStanding = true;
	return ped;
}

void
SeatPed(CPed *ped, CVehicle *car, eObjective seat)
{
	ped->SetObjective(seat, car);
	ped->WarpPedIntoCar(car);
	if(seat == OBJECTIVE_ENTER_CAR_AS_PASSENGER)
		car->m_nNumPassengers++;
	ped->m_objective = ped->m_prevObjective = OBJECTIVE_NONE; // SetObjective waits until the ped is out again
}

void
AddPassengers(CVehicle *car, const CVector &pos, int32 num)
{
	for(int32 i = 0; i < num; i++){
		CPed *ped = AddStandingPed(pos + CVector(0.0f, 3.0f + i, 0.0f));
		if(ped){
			ped->CharCreatedBy = MISSION_CHAR;
			SeatPed(ped, car, OBJECTIVE_ENTER_CAR_AS_PASSENGER);
		}
	}
}

// Orders whose car is gone, or that somebody else gives up.
static void
SendToLostCar(const CVector &pos, CPed *victim, CVehicle *car)
{
	CPed *ped = gFollower;
	ped->SetObjective(OBJECTIVE_BUY_ICE_CREAM, car);
	ped->m_carInObjective = nil;
	ped = AddStandingPed(pos + CVector(0.0f, 2.0f, 0.0f));
	if(ped){ // a taxi without a light
		ped->SetObjective(OBJECTIVE_HAIL_TAXI);
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, car);
	}
	ped = AddStandingPed(pos + CVector(0.0f, -2.0f, 0.0f));
	if(ped)
		ped->SetObjective(OBJECTIVE_GUARD_ATTACK, victim);
	victim->Teleport(pos + CVector(25.0f, 0.0f, 0.0f));
}

// Orders whose aim is gone.
static void
SendNowhere(const CVector &pos, CPed *victim)
{
	static const eObjective orders[] = { OBJECTIVE_KILL_CHAR_ANY_MEANS, OBJECTIVE_KILL_CHAR_ON_FOOT, OBJECTIVE_GOTO_CHAR_ON_FOOT,
		OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, OBJECTIVE_GUARD_ATTACK, OBJECTIVE_MUG_CHAR };
	for(int32 i = 0; i < ARRAY_SIZE(orders); i++){
		CPed *ped = AddStandingPed(pos + CVector(Cos(i*1.0f), Sin(i*1.0f), 0.0f)*3.0f);
		if(ped == nil)
			continue;
		ped->CharCreatedBy = MISSION_CHAR;
		ped->SetObjective(orders[i], victim);
		ped->m_pedInObjective = nil;
	}
}

static void
SetMugging(CPed *mugger, CPed *victim, int32 round)
{
	mugger->SetObjective(OBJECTIVE_MUG_CHAR, victim);
	if(round == 0)
		return;
	victim->SetObjective(round == 1 ? OBJECTIVE_KILL_CHAR_ON_FOOT : OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, mugger);
	victim->SetMoveState(PEDMOVE_STILL);
}

// Every fourth turn two peds come nearer to another one in steps while nobody looks. Every other time one of them hangs
// too high above the ground to find a place. A third one is in sight and stays. Half a turn later they have to wait.
static CPed *gWarped[3];
static CPed *gWarpGoal;

static void
WarpPed(CPed *ped, bool toLeader, float height)
{
	ped->GetMatrix().GetPosition().z += height;
	gWarpGoal->GetMatrix().GetPosition().z += 2.0f*height;
	if(toLeader){
		ped->SetLeader(gWarpGoal);
		ped->WarpPedToNearLeaderOffScreen();
		ped->ClearLeader();
	}else
		ped->WarpPedToNearEntityOffScreen(gWarpGoal);
	ped->GetMatrix().GetPosition().z -= height;
	gWarpGoal->GetMatrix().GetPosition().z -= 2.0f*height;
}

static void
WarpOneOf(int32 i, float height)
{
	if(gWarped[i] == nil || gWarpGoal == nil)
		return;
	gWarped[i]->CharCreatedBy = MISSION_CHAR;
	WarpPed(gWarped[i], i == 0, height);
}

static void
StartWarping(CPlayerPed *player, int32 turn)
{
	static const float dists[] = { 20.0f, 32.0f, 8.0f };
	static const float angles[] = { PI + 0.5f, -2.0f, -0.6f };
	if(turn % 4 != 0)
		return;
	KeepPed(gWarpGoal, AddStandingPed(PlaceAround(player, 18.0f, -1.7f)));
	int32 high = turn / 4 % 4;
	for(int32 i = 0; i < ARRAY_SIZE(gWarped); i++){
		KeepPed(gWarped[i], AddStandingPed(PlaceAround(player, dists[i], angles[i])));
		WarpOneOf(i, i == high ? 5.0f : 0.0f);
	}
}

static void
WarpAgain(int32 turn)
{
	if(turn % 4 != 0)
		return;
	for(int32 i = 0; i < ARRAY_SIZE(gWarped); i++)
		WarpOneOf(i, 0.0f);
}

// Somebody looks at a fire. With a camera he lowers it half a turn later. Without one he then stands there tired and is moving his hands when he
// thinks of something else to do. The hands move on top of the way he stands, and only a tired ped has no other idea.
static CPed *gFireWatcher;

static void
AddFireWatcher(CPlayerPed *player, bool camera)
{
	KeepPed(gFireWatcher, AddStandingPed(PlaceAround(player, 6.0f, 1.2f)));
	if(gFireWatcher == nil)
		return;
	gFireWatcher->CharCreatedBy = RANDOM_CHAR;
	gFireWatcher->bHasACamera = camera;
	SendToLook<CPed>(Errand{ gFireWatcher, EVENT_FIRE, gFireWatcher->GetPosition(), 3.0f, 7000, 0.0f }, 0);
	gFireWatcher->SetLookTimer(5000);
	WatchPed(gFireWatcher);
}

static void
ActAtFire(void)
{
	if(gFireWatcher == nil)
		return;
	if(gFireWatcher->bHasACamera)
		CAnimManager::BlendAnimation(gFireWatcher->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_CAM, 1000.0f);
	else{
		CAnimManager::BlendAnimation(gFireWatcher->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 1000.0f);
		CAnimManager::BlendAnimation(gFireWatcher->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 1000.0f);
	}
	gFireWatcher->m_lookTimer = CTimer::GetTimeInMilliseconds() + 100;
}

static void
BringLeaderNear(void)
{
	if(gLeader)
		gLeader->Teleport(gFollower->GetPosition() + CVector(6.0f, 0.0f, 0.0f));
}

// After half the time: the victim comes near, the car is lost or destroyed, or the order was given long ago.
static void
ChangeErrand(int32 what, int32 round)
{
	switch(what){
	case ERRAND_STEAL_CAR:
	case ERRAND_OWN_CAR:
		if(round != 1)
			BringLeaderNear();
		break;
	case ERRAND_SHOOT_CAR:
		if(gFollower->m_carInObjective)
			gFollower->m_carInObjective->m_fHealth = 0.0f;
		break;
	case ERRAND_PUNCH_CAR:
		gFollower->m_carInObjective = nil;
		break;
	case ERRAND_TRAIN:
		gFollower->m_objectiveTimer = 1; // long ago
		break;
	}
}

static bool
IsOutOfSight(CPed *ped, const CVector &road)
{
	return (road - ped->GetPosition()).Magnitude2D() > 35.0f && !TheCamera.IsSphereVisible(road, 3.0f);
}

// A place on a road out of sight, where no car stands or drives near.
static bool
FindEmptyRoad(CPed *ped, CVector &road)
{
	for(int32 i = 0; i < 300; i++){
		int32 node = FindNodeNear(PlaceAround(ped, 40.0f + i % 60, i*2.4f), PATH_CAR, 15.0f);
		if(node < 0)
			continue;
		road = ThePaths.m_pathNodes[node].GetPosition();
		road.x += 13.0f; // a new car needs the place itself
		int16 cars;
		FindInRange<CWorld>(RangeSearch{ road, 26.0f, true, { &cars, 2, nil }, { false, true, false, false, false } }, 0);
		if(cars == 0 && IsOutOfSight(ped, road))
			return true;
	}
	return false;
}

// The follower gets the order; the leader is the victim.
struct ErrandScene
{
	CPed *ped;
	int32 round;
	CVector pos;
	CVehicle *car;
};

static void
KeepCar(CVehicle *&place, CVehicle *car)
{
	KeepPed((CPed*&)place, (CPed*)car);
}

static void
ErrandStealCar(const ErrandScene &scene)
{
	scene.ped->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, gLeader);
}

static void
ErrandMakeCar(const ErrandScene &scene)
{
	scene.ped->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, FindPlayerPed());
}

static void
ErrandOwnCar(const ErrandScene &scene)
{
	KeepCar(scene.ped->m_pMyVehicle, scene.car);
	ErrandStealCar(scene);
}

static void
ErrandStop(const ErrandScene &scene)
{
	SeatPed(scene.ped, scene.car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
	scene.ped->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, gLeader);
}

static void
ErrandRam(const ErrandScene &scene)
{
	if(scene.round == 1)
		scene.ped->m_nPedType = PEDTYPE_COP;
	ErrandStop(scene);
}

static void
ErrandNobody(const ErrandScene &scene)
{
	if(scene.round == 0)
		SendNowhere(scene.pos, gLeader);
	else
		SendToLostCar(scene.pos, gLeader, scene.car);
}

static void
ErrandPunchCar(const ErrandScene &scene)
{
	scene.ped->SetObjective(OBJECTIVE_DESTROY_CAR, scene.car);
}

static void
ErrandShootCar(const ErrandScene &scene)
{
	CPed *ped = scene.ped;
	ped->SetCurrentWeapon(ped->GiveWeapon(scene.round == 1 ? WEAPONTYPE_UZI : WEAPONTYPE_COLT45, 200));
	if(scene.round != 0)
		ped->Teleport(scene.car->GetPosition() + CVector(scene.round == 1 ? 4.0f : 12.0f, 0.0f, 0.0f));
	ErrandPunchCar(scene);
}

static void
ErrandDriveTo(const ErrandScene &scene)
{
	SeatPed(scene.ped, scene.car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
	scene.ped->SetObjective(OBJECTIVE_GOTO_AREA_ANY_MEANS, scene.car->GetPosition() + CVector(scene.round == 1 ? 10.0f : 50.0f, 0.0f, 0.0f));
}

// the search asks whose car it is, and without a victim the game would crash
static void
ErrandFindCar(const ErrandScene &scene)
{
	scene.ped->SetObjective(OBJECTIVE_GOTO_AREA_ANY_MEANS, scene.pos + CVector(50.0f, 0.0f, 0.0f));
	KeepPed(scene.ped->m_pedInObjective, FindPlayerPed());
	if(scene.round == 2)
		KeepCar(scene.ped->m_pMyVehicle, scene.car);
}

static void
ErrandRide(const ErrandScene &scene)
{
	AddPassengers(scene.car, scene.pos, scene.round == 0 ? 0 : scene.round + 1);
	scene.ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, scene.car);
	scene.ped->m_objectiveTimer = 1; // long ago
}

static void
ErrandLeave(const ErrandScene &scene)
{
	AddPassengers(scene.car, scene.pos, scene.round);
	SeatPed(scene.ped, scene.car, OBJECTIVE_ENTER_CAR_AS_PASSENGER);
	scene.ped->SetObjective(OBJECTIVE_LEAVE_CAR, scene.car);
}

static void
ErrandTrain(const ErrandScene &scene)
{
	KeepPed(scene.ped->m_pedInObjective, FindPlayerPed());
	scene.ped->SetObjective(OBJECTIVE_CATCH_TRAIN);
	if(scene.round != 0){
		AddPassengers(scene.car, scene.pos, 1);
		KeepCar(scene.ped->m_carInObjective, scene.car);
	}
}

static void
ErrandMug(const ErrandScene &scene)
{
	SetMugging(scene.ped, gLeader, scene.round);
}

static void
ErrandHasCar(const ErrandScene &scene)
{
	SeatPed(scene.ped, scene.car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
	scene.ped->SetObjective(OBJECTIVE_STEAL_ANY_CAR);
}

static void
ErrandFleeCar(const ErrandScene &scene)
{
	KeepCar(scene.ped->m_pMyVehicle, scene.car);
	scene.ped->SetObjective(OBJECTIVE_FLEE_CAR, scene.car);
}

static void
ErrandFleeDriver(const ErrandScene &scene)
{
	SeatPed(scene.ped, scene.car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
	scene.ped->SetObjective(scene.round == 1 ? OBJECTIVE_RUN_TO_AREA : OBJECTIVE_GOTO_AREA_ON_FOOT, scene.pos);
	if(scene.round == 0)
		scene.ped->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, gLeader);
}

static void
ErrandSit(const ErrandScene &scene)
{
	SeatPed(scene.ped, scene.car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
	if(scene.round != 0)
		scene.ped->SetObjective(OBJECTIVE_WAIT_IN_CAR);
	else
		scene.ped->SetObjective(OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT, (void*)700);
}

static void
ErrandGuard(const ErrandScene &scene)
{
	CPed *ped = scene.ped;
	ped->SetHeading(0.0f);
	ped->m_fRotationCur = ped->m_fRotationDest = 0.0f;
	ped->m_fearFlags |= CPedType::GetFlag(PEDTYPE_CIVMALE);
	ped->SetObjective(OBJECTIVE_GUARD_SPOT, scene.pos + CVector(scene.round == 1 ? 3.0f : 0.0f, 0.0f, 0.0f), 2.0f);
	gLeader->Teleport(scene.pos + CVector(0.0f, 3.0f, 0.0f)); // in front of the guard
	if(scene.round == 2)
		KeepPed(ped->m_pedInObjective, gLeader);
}

static void
ErrandKillInCar(const ErrandScene &scene)
{
	AddPassengers(scene.car, scene.pos, scene.round);
	SeatPed(gLeader, scene.car, OBJECTIVE_ENTER_CAR_AS_PASSENGER);
	scene.ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, gLeader);
	CPed *other = AddStandingPed(scene.pos + CVector(0.0f, -2.0f, 0.0f));
	if(other)
		other->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, gLeader);
}

// in the order of ERRAND_STEAL_CAR and so on
static const struct { void (*start)(const ErrandScene&); bool isFar, needsCar; } aErrands[NUM_ERRANDS] = {
	{ ErrandStealCar, true, true },
	{ ErrandMakeCar, false, false },
	{ ErrandOwnCar, true, true },
	{ ErrandRam, true, true },
	{ ErrandStop, false, true },
	{ ErrandNobody, false, true }, // but not in the first round
	{ ErrandShootCar, false, true },
	{ ErrandPunchCar, false, true },
	{ ErrandDriveTo, false, true },
	{ ErrandFindCar, false, true },
	{ ErrandRide, false, true },
	{ ErrandLeave, false, true },
	{ ErrandTrain, false, true },
	{ ErrandMug, false, false },
	{ ErrandHasCar, false, true },
	{ ErrandFleeCar, false, true },
	{ ErrandFleeDriver, false, true },
	{ ErrandSit, false, true },
	{ ErrandGuard, false, false },
	{ ErrandKillInCar, false, true }
};

static bool
ErrandNeedsCar(int32 what, int32 round)
{
	if(what == ERRAND_NOBODY && round == 0)
		return false;
	return aErrands[what].needsCar;
}

static bool
FindErrandPlace(CPlayerPed *player, int32 what, CVector &pos)
{
	pos = PlaceAround(player, 5.0f, 0.3f);
	return what != ERRAND_MAKE_CAR || FindEmptyRoad(player, pos);
}

static bool
AddErrandPeds(ErrandScene &scene, float dist)
{
	KeepPed(gLeader, AddStandingPed(scene.pos + CVector(dist, 0.0f, 0.0f)));
	KeepPed(gFollower, AddStandingPed(scene.pos));
	scene.ped = gFollower;
	return gLeader && gFollower;
}

// false if there is no room
static bool
SetUpErrand(CPlayerPed *player, int32 what, ErrandScene &scene)
{
	bool needsCar = ErrandNeedsCar(what, scene.round);
	bool found = FindErrandPlace(player, what, scene.pos);
	scene.car = needsCar ? FindRoomForFourDoors(player) : nil;
	bool hasPeds = AddErrandPeds(scene, aErrands[what].isFar ? 40.0f : 3.0f);
	bool hasCar = (scene.car != nil) == needsCar;
	bool ok = hasPeds && hasCar && found;
	if(gTrace)
		fprintf(gTrace, "# errand %d at frame %d: %s%s\n", what, gFrame, ok ? "ok" : "no room", hasCar ? "" : " for a car");
	return ok;
}

static bool
StartErrand(CPlayerPed *player, int32 turn)
{
	int32 what = turn % NUM_ERRANDS;
	ErrandScene scene;
	scene.round = turn / NUM_ERRANDS % 3;
	RemoveFollowPeds();
	RemoveErrandCar();
	if(!SetUpErrand(player, what, scene))
		return false;
	gLeader->CharCreatedBy = MISSION_CHAR;
	gLeader->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
	gFollower->CharCreatedBy = MISSION_CHAR;
	WatchPed(gFollower);
	aErrands[what].start(scene);
	StartWarping(player, turn);
	if(what == ERRAND_NOBODY && scene.round != 0)
		AddFireWatcher(player, scene.round == 2);
	return true;
}

static void
HalfErrand(int32 turn)
{
	int32 what = turn % NUM_ERRANDS;
	if(gFollower)
		ChangeErrand(what, turn / NUM_ERRANDS % 3);
	WarpAgain(turn);
	if(what == ERRAND_NOBODY)
		ActAtFire();
}

static bool
IsErrandOver(int32 age, int32 tries)
{
	enum { ERRAND_FRAMES = 45, ERRAND_RETRY = 5 };
	return age >= (tries ? ERRAND_RETRY : ERRAND_FRAMES);
}

void
UpdateErrand(void)
{
	enum { ERRAND_CHANGE = 22, ERRAND_TRIES = 10 };
	static int32 turn, tries, start;
	CPlayerPed *player = PlayerOnFoot();
	if(player == nil)
		return;
	int32 age = gFrame - start;
	if(start != 0 && age == ERRAND_CHANGE)
		HalfErrand(turn);
	if(!IsErrandOver(age, tries))
		return;
	if(start != 0 && tries == 0)
		turn++;
	start = gFrame;
	if(StartErrand(player, turn))
		tries = 0;
	else
		tries = (tries + 1) % ERRAND_TRIES;
}

} // namespace harness

#endif
