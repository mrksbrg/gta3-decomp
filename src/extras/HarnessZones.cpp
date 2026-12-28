#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "zones": every 50 frames the game computes what two neighbouring cull zones hide, as it does when
// data\cullzone.dat is missing. CCullZones::ResolveVisibilities is not called, because it writes that
// file. The zones of the game are put back afterwards.
enum { MAX_ZONE_CELLS = 6000, NUM_ZONE_PAIRS = 3, NUM_TEMP_INDICES = 140000 };

struct SavedZones
{
	int32 numZones, indicesUsed;
	CCullZone zones[NUMCULLZONES];
	uint16 indices[NUMZONEINDICES];
	int16 buildings[NUMBUILDINGS];
	int16 treadables[NUMTREADABLES];
};
static SavedZones gSavedZones;

static void
SaveZones(void)
{
	gSavedZones.numZones = CCullZones::NumCullZones;
	gSavedZones.indicesUsed = CCullZones::EntityIndicesUsed;
	memcpy(gSavedZones.zones, CCullZones::aZones, sizeof(gSavedZones.zones));
	memcpy(gSavedZones.indices, CCullZones::aIndices, sizeof(gSavedZones.indices));
	memcpy(gSavedZones.buildings, CCullZones::aPointersToBigBuildingsForBuildings, sizeof(gSavedZones.buildings));
	memcpy(gSavedZones.treadables, CCullZones::aPointersToBigBuildingsForTreadables, sizeof(gSavedZones.treadables));
}

static void
RestoreZones(void)
{
	CCullZones::NumCullZones = gSavedZones.numZones;
	CCullZones::EntityIndicesUsed = gSavedZones.indicesUsed;
	memcpy(CCullZones::aZones, gSavedZones.zones, sizeof(gSavedZones.zones));
	memcpy(CCullZones::aIndices, gSavedZones.indices, sizeof(gSavedZones.indices));
	memcpy(CCullZones::aPointersToBigBuildingsForBuildings, gSavedZones.buildings, sizeof(gSavedZones.buildings));
	memcpy(CCullZones::aPointersToBigBuildingsForTreadables, gSavedZones.treadables, sizeof(gSavedZones.treadables));
}

static float
ZoneSide(float min, float max)
{
	return Clamp(max - min + 1.0f, 2.0f, 32.0f);
}

static bool
IsSmallZoneHere(const CCullZone &z)
{
	CVector pos = z.position;
	return ZoneSide(z.minx, z.maxx)*ZoneSide(z.miny, z.maxy)*ZoneSide(z.minz, z.maxz) <= MAX_ZONE_CELLS &&
		CTheZones::GetLevelFromPosition(&pos) == CGame::currLevel;
}

static int32
FindNeighbourZone(int32 zone)
{
	int32 best = -1;
	float bestDist = 0.0f;
	for(int32 i = 0; i < gSavedZones.numZones; i++){
		float dist = (gSavedZones.zones[i].position - gSavedZones.zones[zone].position).Magnitude();
		if(i != zone && IsSmallZoneHere(gSavedZones.zones[i]) && (best < 0 || dist < bestDist)){
			best = i;
			bestDist = dist;
		}
	}
	return best;
}

static void
ComputeZones(int32 a, int32 b)
{
	CCullZones::aZones[0] = gSavedZones.zones[a];
	CCullZones::aZones[1] = gSavedZones.zones[b];
	CCullZones::NumCullZones = 2;
	CCullZones::EntityIndicesUsed = 0;
	// the finished file holds the same pairs, so without this nobody would notice if none were found
	memset(CCullZones::aPointersToBigBuildingsForBuildings, 0xFF, sizeof(gSavedZones.buildings)); // all -1
	memset(CCullZones::aPointersToBigBuildingsForTreadables, 0xFF, sizeof(gSavedZones.treadables));
	CCullZones::BuildListForBigBuildings();
	pTempArrayIndices = new uint16[NUM_TEMP_INDICES];
	TempEntityIndicesUsed = 0;
	for(int32 i = 0; i < CCullZones::NumCullZones; i++){
		CCullZones::DoVisibilityTestCullZone(i, true);
		gZoneHash.Bytes(aTestPoints, NumTestPoints*sizeof(aTestPoints[0]));
	}
	CCullZones::CompressIndicesArray();
	delete[] pTempArrayIndices;
	pTempArrayIndices = nil;
}

static void
HashZones(void)
{
	for(int32 i = 0; i < CCullZones::NumCullZones; i++){
		const CCullZone &z = CCullZones::aZones[i];
		gZoneHash.I32(z.m_indexStart);
		gZoneHash.I32(z.m_numBuildings);
		gZoneHash.I32(z.m_numTreadablesPlus10m);
		gZoneHash.I32(z.m_numTreadables);
	}
	gZoneHash.Bytes(CCullZones::aIndices, CCullZones::EntityIndicesUsed*sizeof(CCullZones::aIndices[0]));
	gZoneHash.Bytes(CCullZones::aPointersToBigBuildingsForBuildings, sizeof(gSavedZones.buildings));
	gZoneHash.Bytes(CCullZones::aPointersToBigBuildingsForTreadables, sizeof(gSavedZones.treadables));
}

void
UpdateZones(void)
{
	static int32 zone, pair;
	if(gFrame % 50 != 0 || pair == NUM_ZONE_PAIRS)
		return;
	SaveZones();
	while(zone < gSavedZones.numZones && !IsSmallZoneHere(gSavedZones.zones[zone]))
		zone++;
	int32 other = zone < gSavedZones.numZones ? FindNeighbourZone(zone) : -1;
	if(other < 0)
		return;
	ComputeZones(zone, other);
	HashZones();
	if(gTrace)
		fprintf(gTrace, "# zones: %d and %d in frame %d hide %d\n", zone, other, gFrame, CCullZones::EntityIndicesUsed);
	RestoreZones();
	pair++;
	zone += 40;
}

// "cubes": every 10 frames the world is searched in cubes at and beside the player, as the script commands
// IS_AREA_OCCUPIED and IS_POINT_OBSCURED_BY_A_MISSION_ENTITY do. For the second, every other person, car
// and object counts as made by a script, but only during the search. Nothing else in the game changes.
static void
MarkEveryOther(std::vector<uint8> &created)
{
	created.clear();
	for(int32 i = 0; i < CPools::GetPedPool()->GetSize(); i++){
		CPed *ped = CPools::GetPedPool()->GetSlot(i);
		if(ped == nil)
			continue;
		created.push_back(ped->CharCreatedBy);
		ped->CharCreatedBy = i & 1 ? MISSION_CHAR : RANDOM_CHAR;
	}
	for(int32 i = 0; i < CPools::GetVehiclePool()->GetSize(); i++){
		CVehicle *veh = CPools::GetVehiclePool()->GetSlot(i);
		if(veh == nil)
			continue;
		created.push_back(veh->VehicleCreatedBy);
		veh->VehicleCreatedBy = i & 1 ? MISSION_VEHICLE : RANDOM_VEHICLE;
	}
	for(int32 i = 0; i < CPools::GetObjectPool()->GetSize(); i++){
		CObject *object = CPools::GetObjectPool()->GetSlot(i);
		if(object == nil)
			continue;
		created.push_back(object->ObjectCreatedBy);
		object->ObjectCreatedBy = i & 1 ? MISSION_OBJECT : GAME_OBJECT;
	}
}

static void
UnmarkAll(const std::vector<uint8> &created)
{
	size_t n = 0;
	for(int32 i = 0; i < CPools::GetPedPool()->GetSize(); i++)
		if(CPools::GetPedPool()->GetSlot(i))
			CPools::GetPedPool()->GetSlot(i)->CharCreatedBy = created[n++];
	for(int32 i = 0; i < CPools::GetVehiclePool()->GetSize(); i++)
		if(CPools::GetVehiclePool()->GetSlot(i))
			CPools::GetVehiclePool()->GetSlot(i)->VehicleCreatedBy = created[n++];
	for(int32 i = 0; i < CPools::GetObjectPool()->GetSize(); i++)
		if(CPools::GetObjectPool()->GetSlot(i))
			CPools::GetObjectPool()->GetSlot(i)->ObjectCreatedBy = created[n++];
}

static void
HashFound(CEntity **found, int16 num)
{
	gCubeHash.I32(num);
	for(int32 i = 0; i < num; i++){
		gCubeHash.I32(EntityRef(found[i]));
		gCubeHash.Vec(found[i]->GetPosition());
	}
}

void
UpdateCubes(void)
{
	enum { MAX_FOUND = 32 };
	static const float sizes[] = { 2.0f, 8.0f, 25.0f, 70.0f };
	static int32 round, foundAny, foundMission;
	if(gFrame % 10 != 0 || FindPlayerPed() == nil)
		return;
	CEntity *found[MAX_FOUND];
	int16 num;
	float size = sizes[round % ARRAY_SIZE(sizes)];
	float angle = DEGTORAD(45.0f)*(round / ARRAY_SIZE(sizes));
	CVector half(size, size, round % 3 == 0 ? 1.0f : size);
	CVector pos = FindPlayerCoors();
	if(round & 1)
		pos += CVector(1.5f*size*Cos(angle), 1.5f*size*Sin(angle), round % 5 - 2.0f);

	for(int32 kind = 0; kind < 6; kind++){ // one kind at a time, then all of them
		bool all = kind == 5;
		CWorld::FindObjectsIntersectingCube(pos - half, pos + half, &num, MAX_FOUND, found,
			all || kind == 0, all || kind == 1, all || kind == 2, all || kind == 3, all || kind == 4);
		HashFound(found, num);
		foundAny += num;
	}
	CWorld::FindObjectsIntersectingCube(pos - half, pos + half, &num, 2, nil, true, true, true, true, true); // as scripts do
	gCubeHash.I32(num);

	std::vector<uint8> created;
	MarkEveryOther(created);
	for(int32 kind = 0; kind < 4; kind++){
		bool all = kind == 3;
		CWorld::FindMissionEntitiesIntersectingCube(pos - half, pos + half, &num, MAX_FOUND, found,
			all || kind == 0, all || kind == 1, all || kind == 2);
		HashFound(found, num);
		foundMission += num;
	}
	CWorld::FindMissionEntitiesIntersectingCube(pos - half, pos + half, &num, 2, nil, true, true, true);
	gCubeHash.I32(num);
	UnmarkAll(created);

	round++;
	if(gTrace && round % 50 == 0)
		fprintf(gTrace, "# cubes: %d in frame %d, found %d and %d of scripts\n", round, gFrame, foundAny, foundMission);
}

} // namespace harness

#endif
