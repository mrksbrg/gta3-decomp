#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "HarnessForms.h"

namespace harness {

// "boxes": use it with "freeroam,armed". Things in boxes of the world, each looked for with a box around it and with
// one that ends just before it on each of the six sides: nodes whose roads a script opens, closes or marks, explosions
// and grenades. The lift bridge goes through its states. The player looks for the best target among people and things
// that can be aimed at, and changes it to the left and to the right. Peds get an order for a place twice, and people and things rub
// against each other.
enum { BOX_SIDES = 6, BOX_FRAMES = 200 };
static uint8 gRoadsBefore[NUM_PATHNODES];

static void
HashBridgeLights(void)
{
	int32 lights = 0;
	for(int32 i = 0; i < ThePaths.m_numCarPathLinks; i++)
		if(ThePaths.m_carPathLinks[i].bBridgeLights)
			lights = lights*31 + i;
	gBoxHash.I32(lights);
}

static void
HashRoads(void)
{
	for(int32 i = 0; i < ThePaths.m_numPathNodes; i++){
		const CPathNode &node = ThePaths.m_pathNodes[i];
		if(node.bDisabled || node.bBetweenLevels)
			gBoxHash.I32(i << 2 | node.bDisabled << 1 | node.bBetweenLevels);
	}
	HashBridgeLights();
}

static void
RunBoxCommand(int32 command)
{
	memset(ScriptParams, 0, sizeof(ScriptParams));
	gOpScript.SetIP(OP_CODE);
	gBoxHash.I32(gOpScript.ProcessOneCommand());
	gBoxHash.I32(gOpScript.m_bCondResult);
	if(gOpScript.m_nIp != gOpEnd && gTrace)
		fprintf(gTrace, "# boxes: command %d moved the script %d, not %d\n", command, gOpScript.m_nIp - OP_CODE, gOpEnd - OP_CODE);
}

static void
StartBoxCommand(int32 command)
{
	uint16 word = command;
	gOpEnd = OP_CODE;
	OpBytes(&word, sizeof(word));
}

// away: the side on which pos lies just outside, or BOX_SIDES for a box around it
static void
AskAboutBox(int32 command, int32 type, const CVector &pos, int32 away)
{
	float low[] = { pos.x - 4.0f, pos.y - 6.0f, pos.z - 3.0f };
	float high[] = { pos.x + 5.0f, pos.y + 3.0f, pos.z + 2.0f };
	const float at[] = { pos.x, pos.y, pos.z };
	if(away < BOX_SIDES)
		(away & 1 ? low : high)[away / 2] = at[away / 2] + (away & 1 ? 0.5f : -0.5f);
	StartBoxCommand(command);
	if(type >= 0)
		OpInt(type, 0);
	for(int32 i = 0; i < 3; i++)
		OpFloat(low[i]);
	for(int32 i = 0; i < 3; i++)
		OpFloat(high[i]);
	RunBoxCommand(command);
}

static void
AskAroundBox(int32 command, int32 type, const CVector &pos)
{
	for(int32 away = 0; away <= BOX_SIDES; away++)
		AskAboutBox(command, type, pos, away);
}

static void
AskAboutZone(int32 type, const char *zone)
{
	char key[KEY_LENGTH_IN_SCRIPT + 1] = "";
	strncpy(key, zone, KEY_LENGTH_IN_SCRIPT);
	StartBoxCommand(COMMAND_IS_EXPLOSION_IN_ZONE);
	OpInt(type, 0);
	OpBytes(key, KEY_LENGTH_IN_SCRIPT);
	RunBoxCommand(COMMAND_IS_EXPLOSION_IN_ZONE);
}

static void
SwitchRoadsAroundBox(int32 command, const CVector &pos)
{
	for(int32 away = 0; away <= BOX_SIDES; away++){
		AskAboutBox(command, -1, pos, away);
		HashRoads();
	}
}

static void
SwitchRoadsInBoxes(int32 turn)
{
	static const int32 commands[2][3] = {
		{ COMMAND_SWITCH_ROADS_OFF, COMMAND_SWITCH_ROADS_ON, COMMAND_MARK_ROADS_BETWEEN_LEVELS },
		{ COMMAND_SWITCH_PED_ROADS_OFF, COMMAND_SWITCH_PED_ROADS_ON, COMMAND_MARK_PED_ROADS_BETWEEN_LEVELS }
	};
	int32 peds = turn & 1, first = peds ? ThePaths.m_numCarPathNodes : 0;
	int32 node = first + turn*379 % (peds ? ThePaths.m_numPedPathNodes : ThePaths.m_numCarPathNodes);
	CVector pos = ThePaths.m_pathNodes[node].GetPosition();
	for(int32 i = 0; i < ThePaths.m_numPathNodes; i++)
		gRoadsBefore[i] = ThePaths.m_pathNodes[i].bDisabled | ThePaths.m_pathNodes[i].bBetweenLevels << 1;
	for(int32 i = 0; i < 3; i++)
		SwitchRoadsAroundBox(commands[peds][i], pos);
	for(int32 i = 0; i < ThePaths.m_numPathNodes; i++){
		ThePaths.m_pathNodes[i].bDisabled = gRoadsBefore[i] & 1;
		ThePaths.m_pathNodes[i].bBetweenLevels = gRoadsBefore[i] >> 1;
	}
}

// the sound of an explosion resets its counter, so the run remembers which one it made
static int32
ExplosionNear(const CVector &pos)
{
	for(int32 i = 0; i < NUM_EXPLOSIONS; i++)
		if((*CExplosion::GetExplosionPosition(i) - pos).Magnitude2D() < 0.1f)
			return i;
	return -1;
}

static void
FindExplosionInBoxes(int32 id, int32 turn)
{
	int32 type = CExplosion::GetExplosionType(id);
	CVector pos = *CExplosion::GetExplosionPosition(id);
	AskAroundBox(COMMAND_IS_EXPLOSION_IN_AREA, type, pos);
	bool found = gOpScript.m_bCondResult;
	AskAboutBox(COMMAND_IS_EXPLOSION_IN_AREA, type + 1, pos, BOX_SIDES);
	AskAboutZone(type, turn & 1 ? "IND_ZON" : "COM_ZON");
	if(gTrace && ViewFrame() % 20 == 0)
		fprintf(gTrace, "# boxes at frame %d: explosion %d found %d, in the zone %d\n", gFrame, type, found, gOpScript.m_bCondResult);
}

static void
FindGrenadeInBoxes(int32 no, bool destroy)
{
	CVector pos = CProjectileInfo::ms_apProjectile[no]->GetPosition();
	AskAroundBox(COMMAND_IS_PROJECTILE_IN_AREA, -1, pos);
	if(!destroy)
		return;
	for(int32 away = 0; away <= BOX_SIDES && gaProjectileInfo[no].m_bInUse; away++){
		AskAboutBox(COMMAND_DESTROY_PROJECTILES_IN_AREA, -1, pos, away);
		gBoxHash.I32(gaProjectileInfo[no].m_bInUse);
	}
}

static int32
FindGrenadesInBoxes(bool destroy)
{
	int32 found = 0;
	for(int32 i = 0; i < NUM_PROJECTILES; i++)
		if(gaProjectileInfo[i].m_bInUse && CProjectileInfo::ms_apProjectile[i]){
			FindGrenadeInBoxes(i, destroy);
			found++;
		}
	return found;
}

static void
HashTarget(CPlayerPed *player, bool found)
{
	CEntity *target = player->m_pPointGunAt;
	gBoxHash.I32(found);
	gBoxHash.I32(target ? target->GetType() : -1);
	if(target){
		gBoxHash.F(target->GetPosition().x);
		gBoxHash.F(target->GetPosition().y);
	}
}

static void
PlaceTargetPed(int32 i, const CVector &pos)
{
	if(gFloorPeds[i])
		CPopulation::RemovePed(gFloorPeds[i]);
	gFloorPeds[i] = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, pos);
	if(gFloorPeds[i])
		gFloorPeds[i]->RegisterReference((CEntity**)&gFloorPeds[i]);
}

static void
PlaceTargetThing(CPlayerPed *player, int32 i, const CVector &pos)
{
	CObject *old = CPools::GetObjectPool()->GetAt(player->m_nTargettableObjects[i]);
	if(old){
		old->SetPosition(pos);
		return;
	}
	gOpBase = pos - CVector(6.0f, 3.0f, 0.0f);
	gOpHandles[4] = MakeOpThing(COMMAND_CREATE_OBJECT, "'O @2 >L15");
	RunOpcode(COMMAND_MAKE_OBJECT_TARGETTABLE, "o", 0);
}

static void
PlaceTargets(CPlayerPed *player, int32 turn)
{
	static const struct { float dist, angle; } peds[] = { { 6.0f, 0.5f }, { 9.0f, -0.6f }, { 12.0f, 1.6f }, { 4.0f, 3.0f } };
	static const struct { float dist, angle; } things[] = { { 7.0f, 0.1f }, { 10.0f, -1.3f }, { 45.0f, 0.0f } };
	for(int32 i = 0; i < ARRAY_SIZE(peds); i++)
		PlaceTargetPed(i, PlaceAround(player, peds[i].dist, peds[i].angle + turn*0.4f));
	if(gFloorPeds[2])
		gFloorPeds[2]->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, player);
	for(int32 i = 0; i < ARRAY_SIZE(things); i++)
		PlaceTargetThing(player, i, PlaceAround(player, things[i].dist, things[i].angle));
}

static void
LockOnTargets(CPlayerPed *player, int32 turn)
{
	static const char *weapons[] = { "pistol", "ak47", "shotgun" };
	float heading = player->m_fRotationCur;
	int32 locked = 0;
	ScenarioWeapon(weapons[turn % ARRAY_SIZE(weapons)]);
	for(int32 way = 0; way < 8; way++){
		player->SetHeading(heading + way*0.8f);
		player->m_pPointGunAt = nil;
		bool found = player->FindWeaponLockOnTarget();
		HashTarget(player, found);
		locked += found;
		for(int32 i = 0; i < 4 && player->m_pPointGunAt; i++)
			HashTarget(player, player->FindNextWeaponLockOnTarget(player->m_pPointGunAt, (i + way) & 1));
		player->ClearWeaponTarget();
	}
	player->SetHeading(heading);
	if(gTrace)
		fprintf(gTrace, "# boxes at frame %d: %d of 8 ways have a target\n", gFrame, locked);
}

// an order for a place that is the ped's already leaves everything as it is
static void
OrderTwice(CPed *ped, int32 turn)
{
	static const eObjective orders[] = { OBJECTIVE_GOTO_AREA_ON_FOOT, OBJECTIVE_GUARD_SPOT, OBJECTIVE_RUN_TO_AREA, OBJECTIVE_GOTO_AREA_ANY_MEANS };
	eObjective order = orders[turn % ARRAY_SIZE(orders)];
	if(ped == nil || ped->DyingOrDead())
		return;
	CVector place = ped->GetPosition() + CVector(9.0f, 4.0f, 0.0f);
	ped->m_prevObjective = OBJECTIVE_NONE;
	ped->SetObjective(order, place);
	for(int32 i = 0; i < 2; i++){
		ped->bObjectiveCompleted = true;
		ped->m_prevObjective = OBJECTIVE_NONE;
		ped->SetObjective(order, place + CVector(2.0f*i, 0.0f, 0.0f));
		gBoxHash.I32(ped->m_objective);
		gBoxHash.I32(ped->bObjectiveCompleted);
		if(gTrace)
			fprintf(gTrace, "# boxes at frame %d: order %d is %d, done %d\n", gFrame, order, ped->m_objective, ped->bObjectiveCompleted);
	}
}

// people and loose things rub against each other: the first one is the faster or the slower one, and the friction
// has a tight limit or none that matters
static void
RubTogether(CPhysical *a, CPhysical *b, int32 way)
{
	static const float speeds[][2] = { { 0.2f, 0.05f }, { 0.05f, 0.2f }, { 0.2f, -0.1f } };
	static const float limits[] = { 1000.0f, 0.5f };
	if(a == nil || b == nil)
		return;
	const float *speed = speeds[way % ARRAY_SIZE(speeds)];
	CVector moves[] = { a->m_vecMoveSpeed, b->m_vecMoveSpeed };
	CVector aside = a->GetRight();
	a->SetMoveSpeed(a->GetForward()*speed[0]);
	b->SetMoveSpeed(a->GetForward()*speed[1]);
	CColPoint point;
	point.point = a->GetPosition() + aside*0.4f;
	point.normal = aside;
	gBoxHash.I32(a->ApplyFriction(b, limits[way / ARRAY_SIZE(speeds) % ARRAY_SIZE(limits)], point));
	CPhysical *both[] = { a, b };
	for(int32 i = 0; i < 2; i++){
		gBoxHash.F(both[i]->m_vecMoveFriction.x);
		gBoxHash.F(both[i]->m_vecMoveFriction.y);
		gBoxHash.F(both[i]->m_vecTurnFriction.z);
		both[i]->SetMoveSpeed(moves[i]);
	}
}

static void
RubAllKinds(CPlayerPed *player, int32 way)
{
	CObject *one = CPools::GetObjectPool()->GetAt(player->m_nTargettableObjects[0]);
	CObject *other = CPools::GetObjectPool()->GetAt(player->m_nTargettableObjects[1]);
	RubTogether(gFloorPeds[0], gFloorPeds[1], way);
	RubTogether(gFloorPeds[0], one, way);
	RubTogether(one, gFloorPeds[1], way);
	RubTogether(one, other, way);
}

static int32 gBoxExplosion;

static void
StartBoxTurn(CPlayerPed *player, int32 turn)
{
	// the bridge comes down, is down, is about to go up, and is up
	static const uint32 bridgeTimes[] = { 8000, 38500, 58000, 63000 };
	CBridge::TimeOfBridgeBecomingOperational = CTimer::GetTimeInMilliseconds() - bridgeTimes[turn % ARRAY_SIZE(bridgeTimes)];
	PlaceTargets(player, turn);
	gBoxExplosion = -1;
}

static void
TryTargets(CPlayerPed *player, int32 frame, int32 turn)
{
	bool rubs = frame > 40 && frame < 60 && frame % 3 == 0;
	if(frame == 20 || frame == 60)
		LockOnTargets(player, turn + frame / 60);
	else if(frame == 30)
		OrderTwice(gFloorPeds[0], turn);
	else if(rubs)
		RubAllKinds(player, frame / 3);
}

static void
TryExplosion(CPlayerPed *player, int32 frame, int32 turn)
{
	static const eExplosionType kinds[] = { EXPLOSION_GRENADE, EXPLOSION_MOLOTOV, EXPLOSION_ROCKET };
	if(frame == 80){
		CVector pos = PlaceAround(player, 30.0f, turn*0.7f);
		if(turn % 4 == 3)
			pos = CVector(1000.0f, 500.0f, 20.0f); // just north of the first island
		Explode<CExplosion>(NewExplosion{ nil, player, kinds[turn % ARRAY_SIZE(kinds)], pos }, 0);
		gBoxExplosion = ExplosionNear(pos);
	}
	if(gBoxExplosion >= 0 && frame % 5 == 0)
		FindExplosionInBoxes(gBoxExplosion, turn);
}

static void
WriteGrenades(int32 frame, int32 grenades)
{
	bool told = frame == 86 || frame == 126 || frame == 156;
	if(gTrace && told)
		fprintf(gTrace, "# boxes at frame %d: %d grenades, bridge %d\n", gFrame, grenades, CBridge::State);
}

static void
TryGrenades(CPlayerPed *player, int32 frame, bool destroy)
{
	enum { THROW = 120, DESTROY = 150 };
	if(frame == THROW){
		ScenarioWeapon("grenade");
		CProjectileInfo::AddProjectile(player, WEAPONTYPE_GRENADE, player->GetPosition() + CVector(0.0f, 0.0f, 1.0f), 0.5f);
	}
	bool looks = frame > THROW && frame % 5 == 1;
	int32 grenades = looks ? FindGrenadesInBoxes(destroy && frame > DESTROY) : 0;
	WriteGrenades(frame, grenades);
}

void
UpdateBoxes(void)
{
	CPlayerPed *player = LivingPlayer();
	if(player == nil || player->bInVehicle)
		return;
	if(ViewFrame() == 0){
		gOpScript.Init();
		CStats::CommercialPassed = true;
	}
	player->m_fHealth = 100.0f;
	int32 turn = ViewFrame() / BOX_FRAMES, frame = ViewFrame() % BOX_FRAMES;
	if(frame == 0)
		StartBoxTurn(player, turn);
	else if(frame % 10 == 5)
		SwitchRoadsInBoxes(ViewFrame() / 10);
	TryTargets(player, frame, turn);
	TryExplosion(player, frame, turn);
	TryGrenades(player, frame, turn & 1);
}

} // namespace harness

#endif
