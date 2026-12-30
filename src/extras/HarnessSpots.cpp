#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "HarnessForms.h"

namespace harness {

// "roofs": every 100 frames the player's car stands at another place of the road where a camera
// behind it has no ground below, but something above: beside and under bridges.
struct RoofSpot { CVector pos; float heading; };
bool gRoofs;
static std::vector<RoofSpot> gRoofSpots;

static bool
IsUnderRoof(const CVector &pos, float angle)
{
	CVector cam = pos + CVector(9.0f*Sin(angle), -9.0f*Cos(angle), 3.0f);
	bool ground, roof, over;
	CWorld::FindGroundZFor3DCoord(cam.x, cam.y, cam.z, &ground);
	if(ground)
		return false;
	CWorld::FindRoofZFor3DCoord(cam.x, cam.y, cam.z, &roof);
	CWorld::FindRoofZFor3DCoord(pos.x, pos.y, pos.z + 0.5f, &over);
	return roof && !over;
}

static void
AddRoofSpot(const CVector &pos)
{
	for(int32 k = 0; k < 8; k++){
		float angle = DEGTORAD(45.0f*k);
		if(IsUnderRoof(pos, angle)){
			RoofSpot spot = { pos, angle };
			gRoofSpots.push_back(spot);
			return;
		}
	}
}

static void
FindRoofSpots(void)
{
	for(int32 i = 0; i < ThePaths.m_numCarPathNodes; i++){
		CVector pos = ThePaths.m_pathNodes[i].GetPosition();
		if(CTheZones::GetLevelFromPosition(&pos) == CGame::currLevel)
			AddRoofSpot(pos);
	}
	if(gTrace)
		fprintf(gTrace, "# roofs: %d places\n", (int32)gRoofSpots.size());
}

void
UpdateRoofs(void)
{
	CPlayerPed *player = FindPlayerPed();
	int32 frame = ViewFrame();
	if(!IsTurnOfView(frame, 100))
		return;
	if(player == nil || !player->bInVehicle)
		return;
	if(frame == 0)
		FindRoofSpots();
	if(gRoofSpots.empty())
		return;
	const RoofSpot &spot = gRoofSpots[frame / 100 * 7 % gRoofSpots.size()];
	CVehicle *veh = player->m_pMyVehicle;
	CStreaming::LoadScene(spot.pos);
	veh->Teleport(spot.pos + CVector(0.0f, 0.0f, 1.0f));
	TurnPlayer(spot.heading);
	TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
}

// "memory": every 40 frames the player is turned a quarter, and two frames later the game removes models behind
// the camera, as it does when the memory for models is full. How much it has to free goes from almost nothing to
// more than there is, so that each of its steps is the last one at times.
bool gMemory;

static void
TurnPlayerAndCamera(CPlayerPed *player, float heading)
{
	if(!player->bInVehicle){
		player->m_fRotationCur = player->m_fRotationDest = heading;
		player->SetHeading(heading);
	}
	TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
}

static void
FreeMemory(size_t amount)
{
	size_t before = CStreaming::ms_memoryUsed;
	CStreaming::DeleteRwObjectsBehindCamera(amount == 0 || amount > before ? 0 : before - amount);
	if(gTrace)
		fprintf(gTrace, "# memory: frame %d, camera %.1f %.1f, to free %u, freed %u\n", gFrame,
			TheCamera.GetForward().x, TheCamera.GetForward().y, (uint32)amount, (uint32)(before - CStreaming::ms_memoryUsed));
}

void
UpdateMemory(void)
{
	enum { EVERY = 40, DELETE_AFTER = 2 };
	static const size_t toFree[] = { 1, 256*1024, 2*1024*1024, 8*1024*1024, 0 };
	static int32 round;
	CPlayerPed *player = FindPlayerPed();
	int32 frame = ViewFrame();
	if(frame < 0 || player == nil)
		return;
	if(frame % EVERY == 0)
		TurnPlayerAndCamera(player, HALFPI*(round % 4) - HALFPI + 0.2f);
	else if(frame % EVERY == DELETE_AFTER){
		FreeMemory(toFree[round / 4 % ARRAY_SIZE(toFree)]);
		round++;
	}
}

// "floor": every 100 frames somebody starts an attack without a gun beside others who lie on the ground, are dead,
// get up or stand there. In turn it is the player with a bat, the player with bare hands and another ped with a
// bat. First with the violence of the uncensored game, in the last rounds without it (in memory only).
bool gFloor;
CPed *gFloorPeds[4]; // the last one is the attacker of every third round

CPed*
PlaceFloorPed(int32 i, ePedType type, int32 model, float angle)
{
	CPlayerPed *player = FindPlayerPed();
	for(int32 k = 0; k < 8 && gFloorPeds[i] == nil; k++)
		gFloorPeds[i] = SpawnPed(type, model, PlaceAround(player, 3.0f, angle + k*0.8f));
	if(gFloorPeds[i])
		gFloorPeds[i]->RegisterReference((CEntity**)&gFloorPeds[i]);
	return gFloorPeds[i];
}

enum { STANDS, LIES, IS_DEAD, GETS_UP };
enum { FLOOR_FRAMES = 100 };

// who is there, how far away and at which angle from where the attacker looks
struct FloorGroup
{
	int32 num;
	struct { int32 state; float dist, angle; } peds[3];
};

static const FloorGroup aFloorGroups[] = {
	{ 1, { { LIES, 1.0f, 0.0f } } },
	{ 1, { { IS_DEAD, 1.0f, 0.3f } } },
	{ 3, { { IS_DEAD, 1.2f, -0.4f }, { LIES, 0.9f, 0.4f }, { LIES, 1.4f, 0.0f } } },
	{ 1, { { STANDS, 0.7f, 0.0f } } },
	{ 2, { { STANDS, 1.6f, 1.1f }, { LIES, 1.2f, PI } } },
	{ 1, { { GETS_UP, 1.0f, 0.0f } } },
	{ 3, { { STANDS, 1.8f, 1.2f }, { IS_DEAD, 1.0f, 0.0f }, { IS_DEAD, 1.3f, 0.5f } } },
	{ 0 }
};

static void
RemoveFloorPeds(void)
{
	for(int32 i = 0; i < ARRAY_SIZE(gFloorPeds); i++)
		if(gFloorPeds[i] && !gFloorPeds[i]->bInVehicle)
			CPopulation::RemovePed(gFloorPeds[i]);
}

static void
LayFloorPed(CPed *ped, int32 state)
{
	switch(state){
	case LIES:
	case GETS_UP: ped->SetFall(20000, ANIM_STD_KO_FRONT, true); break;
	case IS_DEAD: ped->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f); break;
	}
}

static void
PlaceFloorAttacker(void)
{
	CPed *ped = PlaceFloorPed(3, PEDTYPE_CRIMINAL, MI_CRIMINAL01, 1.0f);
	if(ped)
		ped->SetCurrentWeapon(ped->GiveWeapon(WEAPONTYPE_BASEBALLBAT, 500));
}

static void
PlaceFloorGroup(const FloorGroup &group)
{
	for(int32 i = 0; i < group.num; i++){
		CPed *ped = PlaceFloorPed(i, PEDTYPE_CIVMALE, MI_MALE01, i*2.0f);
		if(ped)
			LayFloorPed(ped, group.peds[i].state);
	}
}

static void
MoveFloorGroup(CPed *attacker, const FloorGroup &group)
{
	for(int32 i = 0; i < group.num; i++){
		CPed *ped = gFloorPeds[i];
		if(ped == nil || ped->bInVehicle)
			continue;
		ped->SetPosition(PlaceAround(attacker, group.peds[i].dist, group.peds[i].angle));
		if(group.peds[i].state == GETS_UP)
			ped->SetGetUp();
	}
}

static void
StartFloorAttack(CPed *attacker, int32 who)
{
	attacker->m_fRotationCur = attacker->m_fRotationDest = attacker->GetForward().Heading();
	attacker->m_attackTimer = 0;
	if(who == 1){
		attacker->SetCurrentWeapon(WEAPONTYPE_UNARMED);
		attacker->StartFightAttack(200);
		return;
	}
	if(who == 0)
		ScenarioWeapon("bat");
	attacker->SetAttack(gFloorPeds[0]);
	attacker->m_shootTimer = CTimer::GetTimeInMilliseconds() + 1200; // strikes again
}

static bool
CanAttackNow(CPed *attacker, int32 step)
{
	enum { ATTACK_AFTER = 72, LATEST_ATTACK = 90 };
	if(step < ATTACK_AFTER || step > LATEST_ATTACK)
		return false;
	return attacker && !attacker->bInVehicle && attacker->IsPedInControl();
}

static void
StartFloorRound(CPlayerPed *player, int32 round, const FloorGroup &group)
{
	enum { NASTY_ROUNDS = 24 };
	CGame::nastyGame = round < NASTY_ROUNDS;
	RemoveFloorPeds();
	if(player->bInVehicle)
		return;
	PlaceFloorGroup(group);
	if(round % 3 == 2)
		PlaceFloorAttacker();
}

void
UpdateFloor(void)
{
	static bool attacked;
	CPlayerPed *player = FindPlayerPed();
	int32 frame = ViewFrame();
	if(frame < 0 || player == nil)
		return;
	int32 round = frame / FLOOR_FRAMES, who = round % 3;
	int32 no = round / 3 % ARRAY_SIZE(aFloorGroups);
	if(frame % FLOOR_FRAMES == 0){
		attacked = false;
		StartFloorRound(player, round, aFloorGroups[no]);
		return;
	}
	CPed *attacker = who == 2 ? gFloorPeds[3] : player;
	if(attacked || !CanAttackNow(attacker, frame % FLOOR_FRAMES))
		return;
	attacked = true;
	MoveFloorGroup(attacker, aFloorGroups[no]);
	StartFloorAttack(attacker, who);
	if(gTrace)
		fprintf(gTrace, "# floor: frame %d, attacker %d, group %d, near %d, state %d, move %d\n", gFrame, who, no,
			attacker->m_numNearPeds, attacker->m_nPedState, attacker->m_curFightMove);
}

enum { NUM_SEATS = 3 };

// false if there are too few
static bool
FindPedsForSeats(CPed **peds)
{
	int32 n = 0;
	for(int32 i = 0; i < CPools::GetPedPool()->GetSize() && n < NUM_SEATS; i++){
		CPed *ped = CPools::GetPedPool()->GetSlot(i);
		if(ped && !ped->IsPlayer())
			peds[n++] = ped;
	}
	return n == NUM_SEATS;
}

// one bit for each seat that is taken, and for each door at which somebody gets in
static void
FillSeats(CVehicle *veh, CPed **peds, int32 taken, int32 entered)
{
	static const int8 doorFlags[NUM_SEATS] = { CAR_DOOR_FLAG_RF, CAR_DOOR_FLAG_LR, CAR_DOOR_FLAG_RR };
	memset(veh->pPassengers, 0, sizeof(veh->pPassengers));
	veh->m_nNumPassengers = 0;
	veh->m_nGettingInFlags = 0;
	for(int32 i = 0; i < NUM_SEATS; i++){
		peds[i]->m_vehDoor = 0;
		if(taken & 1 << i){
			veh->pPassengers[i] = peds[i];
			veh->m_nNumPassengers++;
		}
		if(entered & 1 << i)
			veh->m_nGettingInFlags |= doorFlags[i];
	}
}

static bool
AskForRoom(CVehicle *veh, CPed **peds)
{
	bool moved = veh->ShufflePassengersToMakeSpace();
	gSeatHash.I32(moved);
	gSeatHash.I32(veh->m_nNumPassengers);
	for(int32 i = 0; i < NUM_SEATS; i++){
		gSeatHash.I32(EntityRef(veh->pPassengers[i]));
		gSeatHash.U32(peds[i]->m_vehDoor);
	}
	return moved;
}

// every choice of seats and doors; how often somebody moved
static int32
AskForEveryRoom(CVehicle *veh, CPed **peds)
{
	int32 moves = 0;
	for(int32 choice = 0; choice < 1 << 2*NUM_SEATS; choice++){
		FillSeats(veh, peds, choice >> NUM_SEATS, choice & (1 << NUM_SEATS) - 1);
		moves += AskForRoom(veh, peds);
	}
	return moves;
}

static int32
AskAndPutBack(CVehicle *veh, CPed **peds)
{
	uint32 doors[NUM_SEATS];
	int32 i;
	for(i = 0; i < NUM_SEATS; i++)
		doors[i] = peds[i]->m_vehDoor;
	CPed *savedSeats[ARRAY_SIZE(veh->pPassengers)];
	memcpy(savedSeats, veh->pPassengers, sizeof(savedSeats));
	uint8 savedNum = veh->m_nNumPassengers;
	int8 savedFlags = veh->m_nGettingInFlags;
	int32 moves = AskForEveryRoom(veh, peds);
	memcpy(veh->pPassengers, savedSeats, sizeof(savedSeats));
	veh->m_nNumPassengers = savedNum;
	veh->m_nGettingInFlags = savedFlags;
	for(i = 0; i < NUM_SEATS; i++)
		peds[i]->m_vehDoor = doors[i];
	return moves;
}

// "seats": every 20 frames the car of the player is asked to make room for one more, as when somebody wants to get
// in, with each choice of taken seats and of doors at which somebody already gets in. The passengers are peds from
// around, and only during the call; after it seats, doors and numbers are as before. Nothing else in the game changes.
void
UpdateSeats(void)
{
	enum { EVERY = 20 };
	static int32 round, moves;
	CVehicle *veh = FindPlayerVehicle();
	if(gFrame % EVERY != 0 || veh == nil)
		return;
	CPed *peds[NUM_SEATS];
	if(veh->m_nNumMaxPassengers != NUM_SEATS || !FindPedsForSeats(peds))
		return;
	moves += AskAndPutBack(veh, peds);
	round++;
	if(gTrace && round % 10 == 0)
		fprintf(gTrace, "# seats: %d in frame %d, moved %d\n", round, gFrame, moves);
}

static bool
PutOnRoadNear(CPlayerPed *player, const CVector &place)
{
	int32 node = FindNodeNear(place, 0, 400.0f);
	if(node < 0)
		return false;
	player->Teleport(ThePaths.m_pathNodes[node].GetPosition() + CVector(0.0f, 0.0f, 1.0f));
	return true;
}

// "islands=medium|high": every 300 frames the player is on the next island. The game finds out
// itself that the level is another one, as when crossing a bridge; every second time the scene
// is loaded at once, as after a script moves the player.
void
GoToNextIsland(void)
{
	static const CVector places[] = {
		CVector(400.0f, -700.0f, 20.0f), CVector(-1110.0f, -88.0f, 20.0f), CVector(905.0f, -686.0f, 20.0f)
	};
	static int32 next;
	CPlayerPed *player = PlayerOnFoot();
	if(player == nil)
		return;
	CVector place = places[next % ARRAY_SIZE(places)];
	bool atOnce = next % 2 != 0;
	next++;
	if(atOnce)
		ScenarioTeleport(place);
	else if(!PutOnRoadNear(player, place))
		return;
	if(gTrace)
		fprintf(gTrace, "# islands: frame %d to %.0f,%.0f%s\n", gFrame, place.x, place.y, atOnce ? " at once" : "");
}

// "route": every 200 frames the player on foot walks to a point 15 to 40 m away on the path the
// game searches, as after the script command CHAR_FOLLOW_PATH.
bool gRoute;
static int32 gRouteNo;

void
WalkRoute(void)
{
	CPlayerPed *player = PlayerOnFoot();
	if(player == nil || player->m_fHealth <= 0.0f)
		return;
	float dist = 15.0f + 5.0f * (gRouteNo % 6);
	float angle = DEGTORAD(135.0f * gRouteNo);
	gRouteNo++;
	CVector to = player->GetPosition() + CVector(dist * Cos(angle), dist * Sin(angle), 0.0f);
	to.z = CWorld::FindGroundZForCoord(to.x, to.y);
	player->ClearAll();
	player->SetFollowPath(to);
}

// "blasts": every 40 frames an explosion of the next kind, 25 m from the player, as scripts and
// weapons make them. The last kind fills all places for explosions at once.
bool gBlasts;
static int32 gBlastNo;

static CBoat*
FindAnyBoat(void)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *veh = pool->GetSlot(i);
		if(veh && veh->IsBoat())
			return (CBoat*)veh;
	}
	return nil;
}

static void
FillExplosions(CPlayerPed *player, const CVector &pos)
{
	while(Explode<CExplosion>(NewExplosion{ nil, player, EXPLOSION_GRENADE, pos }, 0))
		;
}

void
NextBlast(void)
{
	static const eExplosionType kinds[] = {
		EXPLOSION_MOLOTOV, EXPLOSION_HELI, EXPLOSION_MINE, EXPLOSION_BARREL, EXPLOSION_HELI_BOMB,
		EXPLOSION_CAR, EXPLOSION_CAR_QUICK, EXPLOSION_MOLOTOV
	};
	CPlayerPed *player = FindPlayerPed();
	if(player == nil)
		return;
	int32 k = gBlastNo++ % (ARRAY_SIZE(kinds) + 1);
	CVector pos = PlaceAround(player, 25.0f, (gBlastNo % 5 - 2)*0.4f);
	if(k == ARRAY_SIZE(kinds)){
		FillExplosions(player, pos);
		return;
	}
	CEntity *victim = kinds[k] == EXPLOSION_CAR_QUICK ? FindAnyBoat() : nil;
	if(victim)
		pos = victim->GetPosition();
	if(k == ARRAY_SIZE(kinds) - 1)
		pos.z = -90.0f; // no ground there: this one goes out again
	Explode<CExplosion>(NewExplosion{ victim, player, kinds[k], pos }, 0);
}

// "places": use it with "freeroam". The sounds that scripts give to places, such as cinemas, parties and factories: ten
// at a time around the player for a while, near and far, and between them every sound that a script plays once.
enum { NUM_PLACES = 10 };

static void
RenewPlace(cAudioScriptObject *&place, int32 id)
{
	if(place){
		DMAudio.DestroyLoopingScriptObject(place->AudioEntity);
		delete place;
	}
	place = new cAudioScriptObject();
	place->AudioId = id;
	place->AudioEntity = DMAudio.CreateLoopingScriptObject(place);
}

static void
RenewPlaces(cAudioScriptObject **places, int32 group)
{
	for(int32 i = 0; i < NUM_PLACES; i++)
		RenewPlace(places[i], (group*NUM_PLACES + i) % SCRIPT_SOUND_TOTAL);
	if(gTrace)
		fprintf(gTrace, "# places %d at frame %d: from sound %d\n", group, gFrame, group*NUM_PLACES % SCRIPT_SOUND_TOTAL);
}

void
UpdatePlaces(void)
{
	enum { PLACE_FRAMES = 240 };
	static cAudioScriptObject *places[NUM_PLACES];
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil)
		return;
	int32 group = frame / PLACE_FRAMES, step = frame % PLACE_FRAMES;
	float gap = step < 120 ? 2.0f : 9.0f;
	if(step == 0)
		RenewPlaces(places, group);
	for(int32 i = 0; i < NUM_PLACES; i++){
		float angle = i*TWOPI/NUM_PLACES, distance = 2.0f + (i + step/40) % NUM_PLACES * gap;
		places[i]->Posn = player->GetPosition() + CVector(distance*Sin(angle), distance*Cos(angle), 0.5f);
	}
	if(step % 8 == 4)
		PlayOneShotScriptObject(frame / 8 % SCRIPT_SOUND_TOTAL, player->GetPosition() + CVector(3.0f, step / 20.0f, 0.0f));
}

} // namespace harness

#endif
