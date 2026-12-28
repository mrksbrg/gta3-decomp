#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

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

// The peds of the last turn go away, unless they sit in a car.
void
RemoveFollowPeds(void)
{
	for(int32 i = 0; i < ARRAY_SIZE(gFollowPeds); i++){
		if(gFollowPeds[i] && !gFollowPeds[i]->bInVehicle && gFollowPeds[i]->IsPedInControl())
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

void
UpdateFollow(void)
{
	enum { FOLLOW_FRAMES = 70, FOLLOW_CHANGE = 45 };
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle)
		return;
	int32 turn = gFrame / FOLLOW_FRAMES;
	int32 what = turn % NUM_FOLLOWS;
	int32 round = turn / NUM_FOLLOWS;
	if(gFrame % FOLLOW_FRAMES == FOLLOW_CHANGE){
		if((what == FOLLOW_CAR || what == FOLLOW_DRIVER || what == FOLLOW_RIDE) && gLeader && gLeader->m_pMyVehicle)
			gLeader->SetObjective(OBJECTIVE_LEAVE_CAR, gLeader->m_pMyVehicle);
		if(what == FOLLOW_CLEAR && gFollower)
			gFollower->ClearLeader();
		if(what == FOLLOW_WAIT && gLeader)
			gLeader->SetObjective(OBJECTIVE_HAIL_TAXI);
		return;
	}
	if(gFrame % FOLLOW_FRAMES != 0)
		return;
	RemoveFollowPeds();
	bool behind = what == FOLLOW_TAXI || what == FOLLOW_WARP; // nobody may see it
	CVector pos = PlaceAround(player, behind ? 14.0f : 6.0f, behind ? PI : 0.3f);
	KeepPed(gLeader, what == FOLLOW_PLAYER ? player : AddFollowPed(pos));
	KeepPed(gFollower, AddFollowPed(pos + (behind ? CVector(9.0f, 9.0f, 0.0f) : CVector(2.0f, 0.0f, 0.0f))));
	if(gTrace)
		fprintf(gTrace, "# follow %d at frame %d: %s\n", what, gFrame, gLeader && gFollower ? "ok" : "no room");
	if(gLeader == nil || gFollower == nil)
		return;
	if(gLeader != player)
		gLeader->CharCreatedBy = MISSION_CHAR;
	gFollower->CharCreatedBy = what == FOLLOW_ALONE || round & 1 ? RANDOM_CHAR : MISSION_CHAR;
	if(what == FOLLOW_ALONE)
		gFollower->m_nPedType = PEDTYPE_PROSTITUTE;
	gFollower->SetLeader(gLeader);
	gFollower->SetObjective(OBJECTIVE_NONE);
	gFollower->SetObjectiveTimer(0);
	WatchPed(gFollower);
	CVehicle *car;
	CPed *victim = nil;
	if(what == FOLLOW_ATTACK || what == FOLLOW_PLAYER || what == FOLLOW_FIGHT){
		victim = AddFollowPed(pos + CVector(-3.0f, 3.0f, 0.0f));
		if(victim == nil)
			return;
		victim->CharCreatedBy = MISSION_CHAR;
		victim->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
		gFollower->SetCurrentWeapon(gFollower->GiveWeapon(WEAPONTYPE_COLT45, 100));
	}
	switch(what){
	case FOLLOW_WAIT: gLeader->SetObjective(OBJECTIVE_WAIT_ON_FOOT); break;
	case FOLLOW_WALK: gLeader->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, pos + CVector(10.0f, 5.0f, 0.0f)); break;
	case FOLLOW_ATTACK:
		gLeader->SetCurrentWeapon(gLeader->GiveWeapon(WEAPONTYPE_UZI, 200));
		gLeader->SetObjective(OBJECTIVE_NONE);
		gLeader->SetLookFlag(victim, true);
		gLeader->SetWeaponLockOnTarget(victim);
		gLeader->SetAttack(victim);
		break;
	case FOLLOW_DEAD: gLeader->SetDead(); break;
	case FOLLOW_CAR:
	case FOLLOW_DRIVER:
	case FOLLOW_RIDE:
		car = FindRoomForCar(player);
		if(gTrace)
			fprintf(gTrace, "# follow car: %s\n", car ? "ok" : "no room");
		if(car == nil)
			break;
		if(what == FOLLOW_CAR){
			gLeader->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, car);
			break;
		}
		gLeader->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, car);
		gLeader->WarpPedIntoCar(car);
		gLeader->SetObjective(OBJECTIVE_NONE);
		if(what == FOLLOW_RIDE){
			gFollower->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, car);
			gFollower->WarpPedIntoCar(car);
			gFollower->SetObjective(OBJECTIVE_NONE);
		}
		break;
	case FOLLOW_PLAYER: // guards the player against the other
		gFollower->m_fearFlags |= CPedType::GetFlag(PEDTYPE_CIVMALE);
		break;
	case FOLLOW_TAXI:
		gFollower->m_nWaitState = WAITSTATE_PLAYANIM_TAXI;
		gFollower->UpdateFromLeader();
		break;
	case FOLLOW_FORMATION: StartFormation(gLeader, pos, round); break;
	case FOLLOW_FAR: gLeader->Teleport(pos + CVector(40.0f, 0.0f, 0.0f)); break;
	case FOLLOW_GUARD: gLeader->SetObjective(OBJECTIVE_GUARD_SPOT, pos + CVector(3.0f, 3.0f, 0.0f)); break;
	case FOLLOW_WARP: gFollower->WarpPedToNearEntityOffScreen(gLeader); break;
	case FOLLOW_FIGHT: gLeader->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, victim); break;
	}
}

// "errand": every 45 frames a ped gets an order that needs a car, a victim far away, or that has lost its aim. Without
// room for the ped and the car it is tried again after 5 frames, ten times.
enum { ERRAND_STEAL_CAR, ERRAND_MAKE_CAR, ERRAND_OWN_CAR, ERRAND_RAM, ERRAND_STOP, ERRAND_NOBODY, ERRAND_SHOOT_CAR,
	ERRAND_PUNCH_CAR, ERRAND_DRIVE_TO, ERRAND_FIND_CAR, ERRAND_RIDE, ERRAND_LEAVE, ERRAND_TRAIN, ERRAND_MUG,
	ERRAND_HAS_CAR, ERRAND_FLEE_CAR, ERRAND_FLEE_DRIVER, ERRAND_SIT, ERRAND_GUARD, ERRAND_KILL_IN_CAR, NUM_ERRANDS };

CVehicle *gErrandCar;

// The car of the last turn makes room, with whoever sits in it, unless somebody is getting in or out.
void
RemoveErrandCar(void)
{
	CVehicle *car = gErrandCar;
	gErrandCar = nil;
	if(car == nil || car->m_nNumGettingIn != 0 || car->m_nGettingInFlags != 0 || car->m_nGettingOutFlags != 0)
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
WarpPeds(CPlayerPed *player, int32 turn, bool first)
{
	static const float dists[] = { 20.0f, 32.0f, 8.0f };
	static const float angles[] = { PI + 0.5f, -2.0f, -0.6f };
	if(turn % 4 != 0)
		return;
	if(first)
		KeepPed(gWarpGoal, AddStandingPed(PlaceAround(player, 18.0f, -1.7f)));
	int32 high = turn / 4 % 4;
	for(int32 i = 0; i < ARRAY_SIZE(gWarped); i++){
		if(first)
			KeepPed(gWarped[i], AddStandingPed(PlaceAround(player, dists[i], angles[i])));
		if(gWarped[i] == nil || gWarpGoal == nil)
			continue;
		gWarped[i]->CharCreatedBy = MISSION_CHAR;
		WarpPed(gWarped[i], i == 0, first && i == high ? 5.0f : 0.0f);
	}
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
	gFireWatcher->SetInvestigateEvent(EVENT_FIRE, gFireWatcher->GetPosition(), 3.0f, 7000, 0.0f);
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

// After half the time: the victim comes near, the car is lost or destroyed, or the order was given long ago.
static void
ChangeErrand(int32 what, int32 round)
{
	if(gFollower == nil)
		return;
	CVehicle *car = gFollower->m_carInObjective;
	switch(what){
	case ERRAND_STEAL_CAR:
	case ERRAND_OWN_CAR:
		if(gLeader && round != 1)
			gLeader->Teleport(gFollower->GetPosition() + CVector(6.0f, 0.0f, 0.0f));
		break;
	case ERRAND_SHOOT_CAR:
		if(car)
			car->m_fHealth = 0.0f;
		break;
	case ERRAND_PUNCH_CAR:
		gFollower->m_carInObjective = nil;
		break;
	case ERRAND_TRAIN:
		gFollower->m_objectiveTimer = 1; // long ago
		break;
	}
}

// A place on a road out of sight, where no car stands or drives near.
static bool
FindEmptyRoad(CPed *ped, CVector &road)
{
	for(int32 i = 0; i < 300; i++){
		int32 node = ThePaths.FindNodeClosestToCoors(PlaceAround(ped, 40.0f + i % 60, i*2.4f), PATH_CAR, 15.0f);
		if(node < 0)
			continue;
		road = ThePaths.m_pathNodes[node].GetPosition();
		road.x += 13.0f; // a new car needs the place itself
		int16 cars;
		CWorld::FindObjectsInRange(road, 26.0f, true, &cars, 2, nil, false, true, false, false, false);
		if(cars == 0 && (road - ped->GetPosition()).Magnitude2D() > 35.0f && !TheCamera.IsSphereVisible(road, 3.0f))
			return true;
	}
	return false;
}

static void
StartErrand(int32 what, int32 round, const CVector &pos, CVehicle *car)
{
	CPed *ped = gFollower;
	switch(what){
	case ERRAND_OWN_CAR:
		KeepPed((CPed*&)ped->m_pMyVehicle, (CPed*)car);
		// fall through
	case ERRAND_STEAL_CAR: ped->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, gLeader); break;
	case ERRAND_MAKE_CAR: ped->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, FindPlayerPed()); break;
	case ERRAND_RAM:
		if(round == 1)
			ped->m_nPedType = PEDTYPE_COP;
		// fall through
	case ERRAND_STOP:
		SeatPed(ped, car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
		ped->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, gLeader);
		break;
	case ERRAND_NOBODY:
		if(round == 0)
			SendNowhere(pos, gLeader);
		else
			SendToLostCar(pos, gLeader, car);
		break;
	case ERRAND_SHOOT_CAR:
		ped->SetCurrentWeapon(ped->GiveWeapon(round == 1 ? WEAPONTYPE_UZI : WEAPONTYPE_COLT45, 200));
		if(round != 0)
			ped->Teleport(car->GetPosition() + CVector(round == 1 ? 4.0f : 12.0f, 0.0f, 0.0f));
		// fall through
	case ERRAND_PUNCH_CAR: ped->SetObjective(OBJECTIVE_DESTROY_CAR, car); break;
	case ERRAND_DRIVE_TO:
		SeatPed(ped, car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
		ped->SetObjective(OBJECTIVE_GOTO_AREA_ANY_MEANS, car->GetPosition() + CVector(round == 1 ? 10.0f : 50.0f, 0.0f, 0.0f));
		break;
	case ERRAND_FIND_CAR: // the search asks whose car it is, and without a victim the game would crash
		ped->SetObjective(OBJECTIVE_GOTO_AREA_ANY_MEANS, pos + CVector(50.0f, 0.0f, 0.0f));
		KeepPed(ped->m_pedInObjective, FindPlayerPed());
		if(round == 2)
			KeepPed((CPed*&)ped->m_pMyVehicle, (CPed*)car);
		break;
	case ERRAND_RIDE:
		AddPassengers(car, pos, round == 0 ? 0 : round + 1);
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, car);
		ped->m_objectiveTimer = 1; // long ago
		break;
	case ERRAND_LEAVE:
		AddPassengers(car, pos, round);
		SeatPed(ped, car, OBJECTIVE_ENTER_CAR_AS_PASSENGER);
		ped->SetObjective(OBJECTIVE_LEAVE_CAR, car);
		break;
	case ERRAND_TRAIN:
		KeepPed(ped->m_pedInObjective, FindPlayerPed());
		ped->SetObjective(OBJECTIVE_CATCH_TRAIN);
		if(round != 0){
			AddPassengers(car, pos, 1);
			KeepPed((CPed*&)ped->m_carInObjective, (CPed*)car);
		}
		break;
	case ERRAND_MUG: SetMugging(ped, gLeader, round); break;
	case ERRAND_HAS_CAR:
		SeatPed(ped, car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
		ped->SetObjective(OBJECTIVE_STEAL_ANY_CAR);
		break;
	case ERRAND_FLEE_CAR:
		KeepPed((CPed*&)ped->m_pMyVehicle, (CPed*)car);
		ped->SetObjective(OBJECTIVE_FLEE_CAR, car);
		break;
	case ERRAND_FLEE_DRIVER:
		SeatPed(ped, car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
		ped->SetObjective(round == 1 ? OBJECTIVE_RUN_TO_AREA : OBJECTIVE_GOTO_AREA_ON_FOOT, pos);
		if(round == 0)
			ped->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, gLeader);
		break;
	case ERRAND_SIT:
		SeatPed(ped, car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
		if(round != 0)
			ped->SetObjective(OBJECTIVE_WAIT_IN_CAR);
		else
			ped->SetObjective(OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT, (void*)700);
		break;
	case ERRAND_GUARD:
		ped->SetHeading(0.0f);
		ped->m_fRotationCur = ped->m_fRotationDest = 0.0f;
		ped->m_fearFlags |= CPedType::GetFlag(PEDTYPE_CIVMALE);
		ped->SetObjective(OBJECTIVE_GUARD_SPOT, pos + CVector(round == 1 ? 3.0f : 0.0f, 0.0f, 0.0f), 2.0f);
		gLeader->Teleport(pos + CVector(0.0f, 3.0f, 0.0f)); // in front of the guard
		if(round == 2)
			KeepPed(ped->m_pedInObjective, gLeader);
		break;
	case ERRAND_KILL_IN_CAR:
		AddPassengers(car, pos, round);
		SeatPed(gLeader, car, OBJECTIVE_ENTER_CAR_AS_PASSENGER);
		ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, gLeader);
		ped = AddStandingPed(pos + CVector(0.0f, -2.0f, 0.0f));
		if(ped)
			ped->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, gLeader);
		break;
	}
}

void
UpdateErrand(void)
{
	enum { ERRAND_FRAMES = 45, ERRAND_CHANGE = 22, ERRAND_RETRY = 5, ERRAND_TRIES = 10 };
	static int32 turn, tries, start;
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle)
		return;
	int32 what = turn % NUM_ERRANDS;
	int32 round = turn / NUM_ERRANDS % 3;
	if(start != 0 && gFrame - start == ERRAND_CHANGE){
		ChangeErrand(what, round);
		WarpPeds(player, turn, false);
		if(what == ERRAND_NOBODY)
			ActAtFire();
	}
	if(gFrame - start < (tries ? ERRAND_RETRY : ERRAND_FRAMES))
		return;
	if(start != 0 && tries == 0){
		turn++;
		what = turn % NUM_ERRANDS;
		round = turn / NUM_ERRANDS % 3;
	}
	start = gFrame;
	RemoveFollowPeds();
	RemoveErrandCar();
	bool isFar = what == ERRAND_STEAL_CAR || what == ERRAND_OWN_CAR || what == ERRAND_RAM;
	bool noCar = what == ERRAND_MAKE_CAR || what == ERRAND_NOBODY && round == 0 || what == ERRAND_MUG || what == ERRAND_GUARD;
	CVector pos = PlaceAround(player, 5.0f, 0.3f);
	bool found = what != ERRAND_MAKE_CAR || FindEmptyRoad(player, pos);
	CVehicle *car = noCar ? nil : FindRoomForFourDoors(player);
	KeepPed(gLeader, AddStandingPed(pos + CVector(isFar ? 40.0f : 3.0f, 0.0f, 0.0f)));
	KeepPed(gFollower, AddStandingPed(pos));
	bool ok = gLeader && gFollower && (car || noCar) && found;
	if(gTrace)
		fprintf(gTrace, "# errand %d at frame %d: %s%s\n", what, gFrame, ok ? "ok" : "no room", car || noCar ? "" : " for a car");
	if(!ok){
		tries = (tries + 1) % ERRAND_TRIES;
		return;
	}
	tries = 0;
	gLeader->CharCreatedBy = MISSION_CHAR;
	gLeader->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
	gFollower->CharCreatedBy = MISSION_CHAR;
	WatchPed(gFollower);
	StartErrand(what, round, pos, car);
	WarpPeds(player, turn, true);
	if(what == ERRAND_NOBODY && round != 0)
		AddFireWatcher(player, round == 2);
}

} // namespace harness

#endif
