#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// A ped exactly here, also where SpawnPed finds no room.
CPed*
AddPedAt(const CVector &pos)
{
	CStreaming::RequestModel(MI_MALE01, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if(!CStreaming::HasModelLoaded(MI_MALE01) || CPools::GetPedPool()->GetNoOfUsedSpaces() > CPools::GetPedPool()->GetSize() - 10)
		return nil;
	return CPopulation::AddPed(PEDTYPE_CIVMALE, MI_MALE01, pos);
}

// "opendoors": every 120 frames a van, a bus, a low car or an ordinary one with all its doors open stands
// near the player, and a ped beside or behind it gets in, as the driver or as a passenger.
bool gOpenDoors;

void
UpdateOpenDoors(void)
{
	static const int32 models[] = { MI_PONY, MI_BUS, MI_RUMPO, MI_CHEETAH, MI_COACH, MI_TAXI };
	static const int32 components[] = { CAR_DOOR_LF, CAR_DOOR_RF, CAR_DOOR_LR, CAR_DOOR_RR };
	static const eDoors doors[] = { DOOR_FRONT_LEFT, DOOR_FRONT_RIGHT, DOOR_REAR_LEFT, DOOR_REAR_RIGHT };
	static int32 no;
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % 120 != 0)
		return;
	int32 turn = no++;
	static CVehicle *car;
	if(car) // makes room, and the game removes it there
		car->Teleport(car->GetPosition() + CVector(0.0f, 0.0f, 200.0f));
	car = nil;
	for(int32 i = 0; i < 24 && car == nil; i++)
		car = SpawnParkedCar(models[turn % ARRAY_SIZE(models)], PlaceAround(player, 7.0f + i/8*5.0f, i*HALFPI/2.0f));
	CPed *ped = nil;
	int32 side = turn / ARRAY_SIZE(models) & 1;
	int32 behind = turn / (2*ARRAY_SIZE(models)) & 1;
	if(car){
		behind |= car->bIsVan;
		car->RegisterReference((CEntity**)&car);
		for(int32 i = 0; i < ARRAY_SIZE(doors); i++)
			if(((CAutomobile*)car)->m_aCarNodes[components[i]])
				car->OpenDoor(components[i], doors[i], 1.0f);
			else // the left side of a bus
				((CAutomobile*)car)->Damage.SetDoorStatus(doors[i], DOOR_STATUS_MISSING);
		if(car->bIsBus)
			behind = 0;
		CVector pos = CPed::GetPositionToOpenCarDoor(car, components[2*behind + side]);
		ped = AddPedAt(pos + car->GetRight()*(side ? 0.4f : -0.4f));
	}
	if(ped){
		ped->CharCreatedBy = MISSION_CHAR;
		ped->SetObjective(side || behind ? OBJECTIVE_ENTER_CAR_AS_PASSENGER : OBJECTIVE_ENTER_CAR_AS_DRIVER, car);
	}
	if(gTrace)
		fprintf(gTrace, "# open doors %d at frame %d: %s\n", turn, gFrame, ped ? "ok" : car ? "no room for the ped" : "no room");
}

void
UpdateRollDoor(void)
{
	CVehicle *veh = FindPlayerVehicle();
	if(gFrame % ROLL_CYCLE != 5 || veh == nil || !veh->IsCar() || veh->pDriver != FindPlayerPed())
		return;
	((CAutomobile*)veh)->Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_SWINGING);
}

void
UpdateStrikes(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % STRIKE_CYCLE != 0)
		return;
	player->SetCurrentWeapon(WEAPONTYPE_UNARMED);
	// every other time without, so that both kinds of hits are there
	player->m_bAdrenalineActive = gFrame / STRIKE_CYCLE % 2 == 0;
	player->m_nAdrenalineTime = CTimer::GetTimeInMilliseconds() + 20000;
	player->m_fHealth = 100.0f;
	CPed *ped = AddPedAt(PlaceAround(player, 1.0f, 0.0f));
	if(ped)
		ped->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
	if(gTrace)
		fprintf(gTrace, "# strike at frame %d: %s\n", gFrame, ped ? "ok" : "no room");
}

// "brawl": every 100 frames a ped fights with bare hands, one ordered to attack the other or without an order.
// The kind of ped decides which moves it may use. The others are held at a distance where one move is chosen,
// they stand there, lie on the ground or are dead.
static CPed *gBrawlers[3]; // the attacker, then the others

void
UpdateBrawl(void)
{
	enum { EVERY = 100, START = 25, LAST_START = 45, PRESS_AFTER = 8, LAST_PRESS = 35 };
	enum { STANDS, LIES, IS_DEAD };
	enum { PRESSES, STEPS, ENDS, STOPS };
	static const struct { int32 stat; bool ordered; int32 does; struct { int32 state; float dist, angle; } others[2]; } rounds[] = {
		{ PEDSTAT_OLDSHOPPER, true, PRESSES, { { STANDS, 1.2f, 0.0f } } },
		{ PEDSTAT_OLDSHOPPER, true, PRESSES, { { STANDS, 2.4f, 0.0f } } },
		{ PEDSTAT_GEEK_GUY, true, PRESSES, { { STANDS, 1.0f, 0.0f } } },
		{ PEDSTAT_GEEK_GUY, true, PRESSES, { { STANDS, 2.0f, 0.0f } } },
		{ PEDSTAT_GANG2, true, PRESSES, { { STANDS, 3.6f, 0.0f } } },
		{ PEDSTAT_GANG2, true, PRESSES, { { LIES, 1.0f, 0.0f } } },
		{ PEDSTAT_GANG2, true, PRESSES, { { LIES, 1.8f, 0.0f } } },
		{ PEDSTAT_GANG2, false, PRESSES, { { LIES, 1.0f, 0.2f } } },
		{ PEDSTAT_GANG2, false, PRESSES, { { IS_DEAD, 1.0f, 0.3f }, { LIES, 1.1f, -0.3f } } },
		{ PEDSTAT_GANG2, false, PRESSES, { { STANDS, 1.85f, 0.0f } } },
		{ PEDSTAT_OLDSHOPPER, false, PRESSES, { { STANDS, 1.0f, 0.0f } } },
		{ PEDSTAT_GEEK_GUY, false, PRESSES, { { STANDS, 1.0f, 0.0f } } },
		{ PEDSTAT_GANG1, false, STEPS, { { STANDS, 1.2f, 0.0f } } },
		{ PEDSTAT_GANG1, true, ENDS, { { STANDS, 1.2f, 0.0f } } },
		{ PEDSTAT_GANG1, true, STOPS, { { STANDS, 1.2f, 0.0f } } }
	};
	static int32 started;
	CPlayerPed *player = FindPlayerPed();
	int32 frame = gFrame - gScenarioFrame - 1;
	if(frame < 0 || player == nil || player->bInVehicle)
		return;
	int32 no = frame / EVERY % ARRAY_SIZE(rounds), at = frame % EVERY;
	if(at == 0){
		started = -1;
		WatchPed(nil);
		for(int32 i = 0; i < ARRAY_SIZE(gBrawlers); i++)
			if(gBrawlers[i] && !gBrawlers[i]->bInVehicle)
				CPopulation::RemovePed(gBrawlers[i]);
		for(int32 i = 0; i < ARRAY_SIZE(gBrawlers); i++){
			gBrawlers[i] = nil;
			if(i > 0 && rounds[no].others[i-1].dist == 0.0f)
				continue;
			for(int32 k = 0; k < 8 && gBrawlers[i] == nil; k++)
				gBrawlers[i] = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 4.0f, i*2.0f + k*0.8f));
			if(gBrawlers[i] == nil)
				continue;
			gBrawlers[i]->RegisterReference((CEntity**)&gBrawlers[i]);
			gBrawlers[i]->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
			if(i > 0 && rounds[no].others[i-1].state == LIES)
				gBrawlers[i]->SetFall(20000, ANIM_STD_KO_FRONT, true);
			else if(i > 0 && rounds[no].others[i-1].state == IS_DEAD)
				gBrawlers[i]->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
		}
		return;
	}
	CPed *attacker = gBrawlers[0];
	if(gTrace && at == LAST_START && started < 0)
		fprintf(gTrace, "# brawl %d at frame %d: no attacker, state %d\n", no, gFrame, attacker ? attacker->m_nPedState : -1);
	if(attacker == nil || at < START || started < 0 && (at > LAST_START || !attacker->IsPedInControl()))
		return;
	for(int32 i = 1; i < ARRAY_SIZE(gBrawlers); i++)
		if(gBrawlers[i]){
			gBrawlers[i]->SetPosition(PlaceAround(attacker, rounds[no].others[i-1].dist, rounds[no].others[i-1].angle));
			gBrawlers[i]->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		}
	if(started < 0){
		started = at;
		WatchPed(rounds[no].others[1].state == LIES ? gBrawlers[2] : rounds[no].others[0].state == LIES ? gBrawlers[1] : attacker);
		attacker->m_pedStats = CPedStats::ms_apPedStats[rounds[no].stat];
		attacker->ClearObjective();
		if(rounds[no].ordered && gBrawlers[1]){ // only the ped: with the whole order he would go after it
			attacker->m_pedInObjective = gBrawlers[1];
			gBrawlers[1]->RegisterReference((CEntity**)&attacker->m_pedInObjective);
		}
		attacker->SetCurrentWeapon(WEAPONTYPE_UNARMED);
		attacker->m_attackTimer = 0;
		attacker->StartFightAttack(200);
	}else if(attacker->m_nPedState == PED_FIGHT && at - started >= PRESS_AFTER &&
	   (at - started <= LAST_PRESS || rounds[no].does == STEPS)){
		switch(rounds[no].does){
		case PRESSES: attacker->StartFightAttack(at & 1 ? 100 : 200); break;
		case STEPS: attacker->m_takeAStepAfterAttack = attacker->m_curFightMove != FIGHTMOVE_SHUFFLE_F; break;
		case ENDS: attacker->m_curFightMove = FIGHTMOVE_IDLE2NORM; break;
		case STOPS: attacker->m_curFightMove = FIGHTMOVE_NULL; break;
		}
	}
	if(gTrace && (at - started) % 10 == 0)
		fprintf(gTrace, "# brawl %d at frame %d: near %d, state %d, move %d\n", no, gFrame, attacker->m_numNearPeds,
			attacker->m_nPedState, attacker->m_curFightMove);
}

// "attack": every 45 frames a ped attacks somebody in a situation of its own: the player where no police may come, a
// victim without health, on the left back seat, on the roof of a car, behind an object or out of reach of bullets; a
// gunman who ducks; and somebody whose friend already drives the car he wants.
enum { ATTACK_NO_POLICE, ATTACK_NO_HEALTH, ATTACK_BACK_SEAT, ATTACK_ON_ROOF, ATTACK_DUCKING, ATTACK_OBJECT, ATTACK_NO_HIT,
	ATTACK_FRIEND_DRIVES, NUM_ATTACKS };

static void
StartAttack(int32 what, int32 round, const CVector &pos, CVehicle *car)
{
	static const Smash bin = { "wastebin", 0, false };
	CPed *ped = gFollower;
	CPed *friendInCar;
	if(what != ATTACK_BACK_SEAT)
		ped->SetCurrentWeapon(ped->GiveWeapon(round == 1 ? WEAPONTYPE_UZI : WEAPONTYPE_COLT45, 200));
	switch(what){
	case ATTACK_NO_POLICE:
		if(round == 1)
			ped->m_nPedType = PEDTYPE_COP;
		ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, FindPlayerPed());
		return;
	case ATTACK_BACK_SEAT:
		AddPassengers(car, pos, 1);
		SeatPed(gLeader, car, OBJECTIVE_ENTER_CAR_AS_PASSENGER);
		break;
	case ATTACK_ON_ROOF:
		ped->Teleport(car->GetPosition() + CVector(3.0f, 0.0f, 0.0f));
		gLeader->Teleport(car->GetPosition() + CVector(0.0f, 0.0f, 1.8f));
		break;
	case ATTACK_DUCKING:
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_LOW, 1000.0f);
		break;
	case ATTACK_OBJECT:
		PlaceObjectToSmash(bin, pos);
		break;
	case ATTACK_FRIEND_DRIVES:
		friendInCar = AddStandingPed(pos + CVector(0.0f, 3.0f, 0.0f));
		if(friendInCar == nil)
			return;
		friendInCar->CharCreatedBy = MISSION_CHAR;
		SeatPed(friendInCar, car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
		friendInCar->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, gLeader);
		ped = AddStandingPed(car->GetPosition() + CVector(round == 1 ? -24.0f : 24.0f, 0.0f, 0.0f));
		if(ped == nil)
			return;
		KeepPed(gFollower, ped);
		WatchPed(ped);
		ped->CharCreatedBy = MISSION_CHAR;
		ped->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, gLeader);
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, car);
		return;
	}
	ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, gLeader);
}

// What the game would change again in the next frames.
static void
KeepAttack(int32 what, CVehicle *car)
{
	CPed *ped = gFollower;
	CPed *victim = gLeader;
	if(ped == nil || victim == nil)
		return;
	CVector head = ped->GetMatrix() * CVector(0.5f, 0.0f, 0.6f);
	CVector dir = victim->GetPosition() - head;
	dir.Normalise();
	switch(what){
	case ATTACK_NO_POLICE:
		CCullZones::CurrentFlags_Player |= ATTRZONE_NOPOLICE;
		break;
	case ATTACK_NO_HEALTH:
		victim->m_fHealth = 0.0f;
		break;
	case ATTACK_ON_ROOF:
		victim->m_getUpTimer = CTimer::GetTimeInMilliseconds() + 1000;
		break;
	case ATTACK_DUCKING:
		ped->bIsDucking = true;
		ped->m_attackTimer = 0;
		break;
	case ATTACK_OBJECT:
		if(gSmashed){
			gSmashed->SetPosition(head + dir*0.8f);
			gSmashed->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		}
		break;
	case ATTACK_FRIEND_DRIVES:
		if(car && car->pDriver)
			car->pDriver->m_objective = OBJECTIVE_KILL_CHAR_ANY_MEANS;
		break;
	case ATTACK_NO_HIT:
		victim->Teleport(ped->GetPosition() + ped->GetForward() + CVector(0.0f, 0.0f, 2.0f)); // the bullets fly into the sky
		victim->bUsesCollision = false;
		break;
	}
}

void
UpdateAttack(void)
{
	enum { ATTACK_FRAMES = 45, ATTACK_RETRY = 5, ATTACK_TRIES = 10 };
	static int32 turn, tries, start;
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle)
		return;
	if(start != 0 && tries == 0)
		KeepAttack(turn % NUM_ATTACKS, gErrandCar);
	if(gFrame - start < (tries ? ATTACK_RETRY : ATTACK_FRAMES))
		return;
	if(start != 0 && tries == 0)
		turn++;
	int32 what = turn % NUM_ATTACKS;
	start = gFrame;
	RemoveFollowPeds();
	RemoveErrandCar();
	bool needsCar = what == ATTACK_BACK_SEAT || what == ATTACK_ON_ROOF || what == ATTACK_FRIEND_DRIVES;
	CVehicle *car = needsCar ? FindRoomForFourDoors(player) : nil;
	CVector pos = PlaceAround(player, 5.0f, 0.3f);
	KeepPed(gLeader, AddStandingPed(pos + CVector(what == ATTACK_NO_HIT ? 2.0f : 6.0f, 0.0f, 0.0f)));
	KeepPed(gFollower, AddStandingPed(pos));
	bool ok = gLeader && gFollower && (car || !needsCar);
	if(gTrace)
		fprintf(gTrace, "# attack %d at frame %d: %s\n", what, gFrame, ok ? "ok" : "no room");
	if(!ok){
		tries = (tries + 1) % ATTACK_TRIES;
		return;
	}
	tries = 0;
	gLeader->CharCreatedBy = MISSION_CHAR;
	gLeader->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
	gFollower->CharCreatedBy = MISSION_CHAR;
	WatchPed(gFollower);
	StartAttack(what, turn / NUM_ATTACKS % 3, pos, car);
	KeepAttack(what, car);
}

// "wounds": every 12 frames a ped is hurt in another way: by each kind of weapon, at each part of the body and from each
// side, by the player, somebody else or nobody, on foot or in a car, with armour, or protected from it. Six frames later
// an object breaks, in each way that the game knows.
enum { WOUND_PLAIN, WOUND_PROOF, WOUND_DRIVER, WOUND_PASSENGER, WOUND_ARMOUR, WOUND_BY_PLAYER, WOUND_LIGHT, NUM_WOUNDS = 13 };

static void
RemoveWoundedPeds(void)
{
	for(int32 i = 0; i < ARRAY_SIZE(gFollowPeds); i++){
		if(gFollowPeds[i] && !gFollowPeds[i]->bInVehicle)
			CPopulation::RemovePed(gFollowPeds[i]);
		gFollowPeds[i] = nil;
	}
}

static void
PrepareWound(CPed *ped, int32 what, CVehicle *car, const CVector &pos)
{
	switch(what){
	case WOUND_PROOF:
		ped->bMeleeProof = ped->bBulletProof = ped->bExplosionProof = ped->bFireProof = ped->bCollisionProof = true;
		break;
	case WOUND_DRIVER:
		SeatPed(ped, car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
		AddPassengers(car, pos, 2);
		break;
	case WOUND_PASSENGER:
		AddPassengers(car, pos, 1);
		SeatPed(ped, car, OBJECTIVE_ENTER_CAR_AS_PASSENGER);
		ped->bUsesCollision = true; // else nothing but water hurts anybody in a car
		break;
	case WOUND_ARMOUR: ped->m_fArmour = 60.0f; break;
	case WOUND_BY_PLAYER: ped->bOnlyDamagedByPlayer = true; break;
	}
}

// Nothing else in the trace says what the blow did to the body.
static void
HashWounds(void)
{
	if(gFollower){
		gWoundHash.F(gFollower->m_fHealth);
		gWoundHash.F(gFollower->m_fArmour);
		gWoundHash.I32(gFollower->m_nPedState);
		gWoundHash.I32(gFollower->m_lastWepDam);
		gWoundHash.I32(gFollower->bBodyPartJustCameOff ? gFollower->m_bodyPartBleeding : -1);
		gWoundHash.I32(gFollower->m_threatEntity == FindPlayerPed());
		gWoundHash.I32(CDarkel::QueryModelsKilledByPlayer(gFollower->GetModelIndex()));
	}
	if(gSmashed){
		gWoundHash.I32(gSmashed->bRenderDamaged);
		gWoundHash.I32(gSmashed->bIsVisible);
		gWoundHash.I32(gSmashed->bUsesCollision);
		gWoundHash.I32(gSmashed->bExplosionProof);
		gWoundHash.I32(gSmashed->GetIsStatic());
	}
	gWoundHash.I32(CObject::nBodyCastHealth);
}

static void
HurtPed(CPlayerPed *player, int32 turn)
{
	static const eWeaponType methods[] = { WEAPONTYPE_SNIPERRIFLE, WEAPONTYPE_UNARMED, WEAPONTYPE_M16, WEAPONTYPE_BASEBALLBAT,
		WEAPONTYPE_ROCKETLAUNCHER, WEAPONTYPE_SHOTGUN, WEAPONTYPE_SNIPERRIFLE, WEAPONTYPE_GRENADE, WEAPONTYPE_RAMMEDBYCAR,
		WEAPONTYPE_EXPLOSION, WEAPONTYPE_MOLOTOV, WEAPONTYPE_COLT45, WEAPONTYPE_RUNOVERBYCAR, WEAPONTYPE_FLAMETHROWER,
		WEAPONTYPE_SNIPERRIFLE, WEAPONTYPE_DROWNING, WEAPONTYPE_FALL };
	int32 what = turn % NUM_WOUNDS;
	bool needsCar = what == WOUND_DRIVER || what == WOUND_PASSENGER;
	RemoveWoundedPeds();
	RemoveErrandCar();
	CVector pos = PlaceAround(player, 5.0f, 0.3f);
	CVehicle *car = needsCar ? FindRoomForFourDoors(player) : nil;
	KeepPed(gFollower, AddStandingPed(pos));
	KeepPed(gLeader, AddStandingPed(pos + CVector(3.0f, 0.0f, 0.0f)));
	bool ok = gFollower && gLeader && (car || !needsCar);
	eWeaponType method = methods[turn % ARRAY_SIZE(methods)];
	ePedPieceTypes piece = (ePedPieceTypes)(turn % (PEDPIECE_HEAD + 1));
	if(ok){
		CEntity *attackers[] = { player, gLeader, nil };
		gFollower->CharCreatedBy = MISSION_CHAR;
		gLeader->CharCreatedBy = MISSION_CHAR;
		gLeader->SetMoveSpeed(0.2f, 0.1f, 0.0f); // the speed of what hits the ped
		WatchPed(gFollower);
		PrepareWound(gFollower, what, car, pos);
		float damage = what == WOUND_LIGHT ? 10.0f : what == WOUND_ARMOUR ? 50.0f + turn % 3 * 60.0f : 500.0f;
		gWoundHash.I32(gFollower->InflictDamage(attackers[turn % 3], method, damage, piece, turn / 7 % 4));
		HashWounds(); // before the next blow hides it
		gWoundHash.I32(gFollower->InflictDamage(player, WEAPONTYPE_COLT45, 1.0f, PEDPIECE_TORSO, 0)); // often dead by now
		bool canBeDamaged = player->m_bCanBeDamaged;
		player->m_bCanBeDamaged = false;
		gWoundHash.I32(player->InflictDamage(gLeader, method, damage, piece, 0));
		player->m_bCanBeDamaged = canBeDamaged;
	}
	player->m_pWanted->SetWantedLevel(0);
	if(gTrace)
		fprintf(gTrace, "# wound %d by %d at %d at frame %d: %s\n", what, method, piece, gFrame, ok ? "ok" : "no room");
}

void
UpdateWounds(void)
{
	enum { WOUND_FRAMES = 12 };
	static int32 turn, smashed;
	HashWounds();
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle)
		return;
	if(gFrame % WOUND_FRAMES == 0)
		HurtPed(player, turn++);
	else if(gFrame % WOUND_FRAMES == WOUND_FRAMES/2){
		const Smash &smash = aSmashes[smashed++ % ARRAY_SIZE(aSmashes)];
		bool ok = smash.again ? gSmashed != nil : PlaceObjectToSmash(smash, PlaceAround(player, 7.0f, -0.4f));
		if(ok)
			gSmashed->ObjectDamage(smashed % 5 == 0 ? 40.0f : 820.0f);
	}
}

// "pill": every 200 frames the player takes an adrenaline pill and walks, runs or sprints with it until it ends, and
// 50 frames after. In every fourth part the player hits a ped with the bat instead, who lies on the ground and dies.
static CAnimBlendAssociation*
FindMoveAnim(CPlayerPed *player, AnimationId anim)
{
	return RpAnimBlendClumpGetAssociation(player->GetClump(), anim);
}

static void
HashPill(CPlayerPed *player)
{
	static const AnimationId anims[] = { ANIM_STD_STARTWALK, ANIM_STD_WALK, ANIM_STD_RUN, ANIM_STD_RUNFAST };
	for(int32 i = 0; i < ARRAY_SIZE(anims); i++){
		CAnimBlendAssociation *assoc = FindMoveAnim(player, anims[i]);
		gPillHash.F(assoc ? assoc->speed : -1.0f);
	}
	gPillHash.F(CTimer::GetTimeScale());
	gPillHash.I32(player->m_bAdrenalineActive);
	if(gFloorPeds[0]){
		gPillHash.F(gFloorPeds[0]->GetMoveSpeed().x);
		gPillHash.F(gFloorPeds[0]->GetMoveSpeed().y);
		gPillHash.F(gFloorPeds[0]->GetMoveSpeed().z);
		gPillHash.I32(gFloorPeds[0]->m_nPedState);
		gPillHash.I32(gFloorPeds[0]->bIsStanding);
	}
}

static void
HitPedOnGround(CPlayerPed *player, int32 frame)
{
	enum { LIES_AT = 2, ATTACK_AT = 60, ATTACK_EVERY = 35 };
	if(frame == LIES_AT){
		CPed *ped = PlaceFloorPed(0, PEDTYPE_CIVMALE, MI_MALE01, 0.0f);
		if(ped == nil)
			return;
		ped->SetFall(20000, ANIM_STD_KO_FRONT, true);
		ped->m_fHealth = 2.0f;
	}
	if(frame < ATTACK_AT || (frame - ATTACK_AT) % ATTACK_EVERY != 0 || gFloorPeds[0] == nil || gFloorPeds[0]->DyingOrDead())
		return;
	int32 attack = (frame - ATTACK_AT) / ATTACK_EVERY;
	gFloorPeds[0]->SetPosition(PlaceAround(player, 0.5f + 0.25f*attack, 0.0f));
	player->m_fRotationCur = player->m_fRotationDest = player->GetForward().Heading();
	player->m_attackTimer = 0;
	ScenarioWeapon("bat");
	player->SetAttack(gFloorPeds[0]);
	if(gTrace)
		fprintf(gTrace, "# pill, attack %d at frame %d: player %d, ped %d, health %.1f, near %d\n", attack, gFrame, player->m_nPedState, gFloorPeds[0]->m_nPedState,
			gFloorPeds[0]->m_fHealth, player->m_numNearPeds);
}

void
UpdatePill(void)
{
	CPlayerPed *player = FindPlayerPed();
	int32 frame = ViewFrame();
	if(frame < 0 || player == nil || player->bInVehicle)
		return;
	int32 part = frame / PILL_CYCLE % PILL_PARTS;
	frame %= PILL_CYCLE;
	if(frame == 0){
		if(gFloorPeds[0])
			CPopulation::RemovePed(gFloorPeds[0]);
		player->m_fHealth = 100.0f;
		if(part != PILL_BAT){
			player->m_bAdrenalineActive = true; // as CPickup::Update does
			player->m_nAdrenalineTime = CTimer::GetTimeInMilliseconds() + 800;
		}
	}
	if(part == PILL_BAT)
		HitPedOnGround(player, frame);
	HashPill(player);
	if(gTrace && frame % 50 == 30)
		fprintf(gTrace, "# pill at frame %d: part %d, active %d, scale %.2f, move %d, ped %d\n", gFrame, part, player->m_bAdrenalineActive,
			CTimer::GetTimeScale(), player->m_nMoveState, gFloorPeds[0] ? gFloorPeds[0]->m_nPedState : -1);
}

} // namespace harness

#endif
