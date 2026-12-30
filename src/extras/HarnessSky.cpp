#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "HarnessForms.h"
#include "Heli.h"
#include "Plane.h"

extern int32 CesnaMissionStartTime;
extern int32 DropOffCesnaMissionStartTime;
extern float TakeOffPoint;
extern float LandingPoint;
extern float PlanePathPosition[3];

namespace harness {

// "sky": Catalina's helicopter goes along all of its paths and drops its bombs, police helicopters dodge walls and get
// shot at, and aeroplanes land or are hit by a rocket. No helicopter gets as far as its last explosion: there the game
// takes colours from beyond the end of a table, and what stands there is not the same in every build.

bool gSky;

enum { HOVER, CHASE_PLAYER, FLY_AWAY, SHOT_DOWN, HOVER2 }; // as in Heli.cpp
enum { STEP_FRAMES = 10, SAME_STATE = -1 };

struct PathStep
{
	int32 state;
	float x, y, z;
};
static const PathStep aPathSteps[] = {
	{ 0, -478.0f, 227.0f, 77.0f }, { SAME_STATE, -677.0f, 206.0f, 66.0f }, { SAME_STATE, -907.0f, 210.0f, 60.0f },
	{ SAME_STATE, -1095.0f, 242.0f, 53.0f }, { SAME_STATE, -1152.0f, 278.0f, 51.0f }, { SAME_STATE, -1161.0f, 341.0f, 46.0f },
	{ SAME_STATE, -1158.0f, 338.0f, 36.0f }, { SAME_STATE, -1161.0f, 341.0f, 31.0f }, // down, and landed
	{ 8, -1161.0f, 341.0f, 35.0f }, { SAME_STATE, -1161.0f, 341.0f, 45.0f }, // up again
	{ SAME_STATE, -1128.0f, 429.0f, 28.0f }, { SAME_STATE, -1072.0f, 447.0f, 28.0f }, { SAME_STATE, -1007.0f, 449.0f, 31.0f },
	{ SAME_STATE, -971.0f, 416.0f, 33.0f }, // now the short way
	{ SAME_STATE, -974.0f, 340.0f, 41.0f }, { SAME_STATE, -1036.0f, 312.0f, 38.0f }, { SAME_STATE, -1112.0f, 317.0f, 32.0f },
	{ 11, -905.0f, 362.0f, 90.0f }, { SAME_STATE, -906.0f, 488.0f, 105.0f }, { SAME_STATE, -1063.0f, 548.0f, 100.0f },
	{ SAME_STATE, -1204.0f, 451.0f, 81.0f }, { SAME_STATE, -1233.0f, 346.0f, 79.0f }, { SAME_STATE, -1207.0f, 308.0f, 70.0f },
	{ SAME_STATE, -1191.0f, 350.0f, 42.0f },
};

enum { TURN_FRAMES = 1400, PATHS_FROM = 20, BOMBS_FROM = 270, SEA_FROM = 330, AWAY_FROM = 390, CATALINA_ENDS = 440 };
enum { WALLS_FROM = 450, SHOTS_FROM = 700, FIRST_BLAST = 1100, POLICE_ENDS = 1200 };

static CVector gSkyHome;
static CVector gSea;

static void
LoadSkyModels(void)
{
	CStreaming::RequestModel(MI_ESCAPE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_CHOPPER, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
}

static void
MoveHeli(CHeli *heli, const CVector &pos)
{
	heli->SetPosition(pos);
	heli->SetMoveSpeed(0.0f, 0.0f, 0.0f);
}

// one step along her paths every STEP_FRAMES
static void
FollowPath(int32 frame, CHeli *heli)
{
	if(frame % STEP_FRAMES != 0)
		return;
	const PathStep &step = aPathSteps[frame / STEP_FRAMES];
	if(step.state != SAME_STATE)
		heli->m_pathState = step.state;
	MoveHeli(heli, CVector(step.x, step.y, step.z));
}

static void
DropBombs(int32 frame, CHeli *heli, CPlayerPed *player)
{
	CVector place = frame < SEA_FROM ? gSkyHome : gSea + CVector(0.0f, 0.0f, 15.0f);
	if(frame % STEP_FRAMES == 0)
		player->Teleport(place);
	MoveHeli(heli, place + CVector(5.0f, 5.0f, 25.0f));
}

static void
EndCatalina(int32 frame, CPlayerPed *player)
{
	if(frame == AWAY_FROM){
		player->Teleport(gSkyHome);
		CHeli::MakeCatalinaHeliFlyAway();
	}else if(frame == CATALINA_ENDS)
		CHeli::RemoveCatalinaHeli();
}

static void
FlyCatalina(int32 frame, CPlayerPed *player)
{
	enum { PATHS_END = PATHS_FROM + ARRAY_SIZE(aPathSteps)*STEP_FRAMES };
	static_assert(PATHS_END <= BOMBS_FROM, "she drops bombs after the paths");
	if(frame == 0)
		CHeli::StartCatalinaFlyBy();
	CHeli *heli = CHeli::FindPointerToCatalinasHeli();
	if(heli == nil || frame < PATHS_FROM)
		return;
	if(frame < PATHS_END)
		FollowPath(frame - PATHS_FROM, heli);
	else if(frame >= AWAY_FROM)
		EndCatalina(frame, player);
	else if(frame >= BOMBS_FROM)
		DropBombs(frame, heli, player);
}

// where a helicopter that looks to its right, or to its left, sees a wall
static bool
FindWallForHeli(int32 no, float side, CHeli *heli, CVector &place)
{
	for(int32 i = 0; i < 24*6; i++){
		float angle = (i + no*7) % 24 * (TWOPI/24.0f), dist = 10.0f + i/24*8.0f;
		CVector pos = gSkyHome + CVector(dist*Cos(angle), dist*Sin(angle), 6.0f);
		if(TouchesSphere<CWorld>(SphereTest{ pos, 2.0f, heli, true, false, false, false, false, false }, 0)){
			place = pos - heli->GetRight()*(4.0f*side);
			return true;
		}
	}
	return false;
}

static void
DodgeWalls(int32 frame, CHeli *heli)
{
	int32 no = frame / 25;
	bool right = no & 1;
	CVector place;
	heli->m_heliStatus = HOVER2;
	if(frame % 25 == 0)
		heli->m_bTestRight = right;
	if(FindWallForHeli(no, heli->m_bTestRight ? 1.0f : -1.0f, heli, place))
		MoveHeli(heli, place);
}

static void
ShootAtHeli(int32 frame, CHeli *heli, CPlayerPed *player)
{
	if(frame % 16 != 0)
		return;
	CVector from = player->GetPosition(), at = heli->GetPosition(), hit(0.0f, 0.0f, 0.0f);
	CVector beside(frame % 5 == 4 ? 30.0f : 1.0f, 0.0f, 0.0f); // sometimes it misses
	CVector to = at + (at - from)*0.5f + beside;
	gYardHash.I32(CHeli::TestBulletCollision(&from, &to, &hit, 60));
	gYardHash.Vec(hit);
}

// the last explosion stays far off, and high above the houses nothing brings it nearer
static void
KeepShotHeli(int32 frame, CHeli *heli)
{
	if(heli->m_heliStatus != SHOT_DOWN)
		return;
	uint32 now = CTimer::GetTimeInMilliseconds();
	if(frame % 40 == 0){
		heli->m_bTestRight = frame % 80 == 0;
		MoveHeli(heli, gSkyHome + CVector(0.0f, 0.0f, 90.0f));
	}
	if(frame < FIRST_BLAST)
		heli->m_nExplosionTimer = now + 9000;
	else if(frame == FIRST_BLAST)
		heli->m_nExplosionTimer = now + 7010;
}

static void
LoseParts(int32 frame, CHeli *heli)
{
	int32 part = (frame - FIRST_BLAST) / 8;
	bool exists = part >= HELI_CHASSIS && part < NUM_HELI_NODES;
	if(frame % 8 != FIRST_BLAST % 8 || !exists)
		return;
	CObject *object = heli->SpawnFlyingComponent(part);
	gYardHash.I32(object != nil);
	if(object)
		gYardHash.Vec(object->GetPosition());
}

static void
SendHeliAway(CHeli *heli)
{
	heli->m_heliStatus = FLY_AWAY;
	MoveHeli(heli, gSkyHome + CVector(0.0f, 0.0f, 200.0f));
}

static void
FlyPoliceHeli(int32 frame, CHeli *heli, CPlayerPed *player)
{
	if(frame < SHOTS_FROM){
		DodgeWalls(frame, heli);
		return;
	}
	if(frame < FIRST_BLAST)
		ShootAtHeli(frame, heli, player);
	KeepShotHeli(frame, heli);
	LoseParts(frame, heli);
}

static void
SendPoliceAway(void)
{
	for(int32 i = HELI_RANDOM0; i <= HELI_RANDOM1; i++)
		if(CHeli::pHelis[i])
			SendHeliAway(CHeli::pHelis[i]);
}

static void
FlyPolice(int32 frame, CPlayerPed *player)
{
	static const int32 levels[] = { 6, 5, 4 }; // long enough for its next shot
	bool on = frame >= WALLS_FROM && frame < POLICE_ENDS;
	int32 level = on ? levels[(frame - WALLS_FROM) / 250 % ARRAY_SIZE(levels)] : 0;
	if(player->m_pWanted->GetWantedLevel() != level)
		player->SetWantedLevel(level);
	if(frame == WALLS_FROM)
		CHeli::TestForNewRandomHelisTimer = 0;
	if(!on)
		SendPoliceAway();
	else if(CHeli::pHelis[HELI_RANDOM0]) // the other one does what the game wants
		FlyPoliceHeli(frame, CHeli::pHelis[HELI_RANDOM0], player);
}

struct PlaneKind
{
	int32 model;
	bool drugRun, dropOff;
};

static bool
IsPlaneOfKind(CVehicle *veh, const PlaneKind &kind)
{
	if(veh == nil || !veh->IsPlane())
		return false;
	CPlane *plane = (CPlane*)veh;
	return plane->GetModelIndex() == kind.model && plane->m_bIsDrugRunCesna == kind.drugRun && plane->m_bIsDropOffCesna == kind.dropOff;
}

static CPlane*
FindPlane(const PlaneKind &kind)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = pool->GetSize() - 1; i >= 0; i--)
		if(IsPlaneOfKind(pool->GetSlot(i), kind))
			return (CPlane*)pool->GetSlot(i);
	return nil;
}

static void
HitPlane(CPlane *plane)
{
	if(plane == nil)
		return;
	CVector pos = plane->GetPosition();
	gYardHash.I32(CPlane::TestRocketCollision(&pos));
}

// a rocket does not hurt a big aeroplane in this game, but the code for it is there
static void
HitBigPlane(void)
{
	CPlane *plane = FindPlane({ MI_AIRTRAIN, false, false });
	if(plane == nil)
		return;
	plane->m_bHasBeenHit = true;
	plane->m_nFrameWhenHit = CTimer::GetFrameCounter();
}

enum { ONE_BIG_PLANE = 150, NUM_BIG_PLANES = 3 };

// frames since the first plane's turn: is it the turn of one of them?
static bool
IsTurnOfBigPlane(int32 frame)
{
	return frame >= 0 && frame < ONE_BIG_PLANE*NUM_BIG_PLANES;
}

// The big aeroplanes need minutes to the airport: the places where they land and take off come to them instead.
static void
LandBigPlane(int32 frame)
{
	enum { LAND = 100, TAKE_OFF = 600 };
	static float land, takeOff;
	if(frame == LAND){
		land = LandingPoint;
		takeOff = TakeOffPoint;
	}
	int32 landing = frame - LAND, takingOff = frame - TAKE_OFF; // each place goes past one plane after the other
	if(IsTurnOfBigPlane(landing))
		LandingPoint = PlanePathPosition[landing / ONE_BIG_PLANE] + 220.0f - 2.0f*(landing % ONE_BIG_PLANE);
	if(IsTurnOfBigPlane(takingOff))
		TakeOffPoint = PlanePathPosition[takingOff / ONE_BIG_PLANE] + 90.0f - 1.5f*(takingOff % ONE_BIG_PLANE);
	if(landing == ONE_BIG_PLANE*NUM_BIG_PLANES)
		LandingPoint = land;
	if(takingOff == ONE_BIG_PLANE*NUM_BIG_PLANES)
		TakeOffPoint = takeOff;
}

static bool
IsBigPlane(CVehicle *veh)
{
	return veh && veh->IsPlane() && veh->GetModelIndex() == MI_AIRTRAIN;
}

static void
HashBigPlanes(void)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = pool->GetSize() - 1; i >= 0; i--)
		if(IsBigPlane(pool->GetSlot(i)))
			gYardHash.Mat(pool->GetSlot(i)->GetMatrix());
}

enum { RUN_TIME = 128072, DROP_TIME = 521288 };
static const PlaneKind aSmallPlanes[] = { { MI_DEADDODO, true, false }, { MI_DEADDODO, false, true }, { MI_DEADDODO, false, false } };

// at these frames
static const struct { int32 frame; void (*act)(void); } aPlaneActs[] = {
	{ 50, CPlane::CreateIncomingCesna },
	{ 60, CPlane::CreateDropOffCesna },
	{ 300, []() { HitPlane(FindPlane(aSmallPlanes[0])); } },
	{ 400, []() { HitPlane(FindPlane(aSmallPlanes[1])); } },
	{ 500, CPlane::CreateIncomingCesna },
	{ 510, CPlane::CreateDropOffCesna },
	{ 850, []() { CesnaMissionStartTime -= RUN_TIME; } }, // lands
	{ 900, []() { DropOffCesnaMissionStartTime -= DROP_TIME; } },
	{ 1000, HitBigPlane },
	{ 1150, []() { HitPlane(FindPlane(aSmallPlanes[2])); } }
};

static void
FlyPlanes(int32 frame)
{
	enum { RUN2 = 500, LAND_RUN = 850, JUMPS = 6 };
	for(const auto &a : aPlaneActs)
		if(a.frame == frame)
			a.act();
	bool onTheWay = frame > RUN2 && frame < LAND_RUN;
	if(onTheWay && frame % 50 == 25){ // further along the way, a piece at a time
		CesnaMissionStartTime -= RUN_TIME / (JUMPS + 2);
		DropOffCesnaMissionStartTime -= DROP_TIME / (JUMPS + 2);
	}
}

static void
HashHeli(CHeli *heli)
{
	gYardHash.I32(heli != nil);
	if(heli == nil)
		return;
	gYardHash.Mat(heli->GetMatrix());
	gYardHash.Vec(heli->m_vecMoveSpeed);
	gYardHash.I32(heli->m_heliStatus);
	gYardHash.I32(heli->m_pathState);
	gYardHash.F(heli->m_fTargetZ);
	gYardHash.F(heli->m_fTargetOffset);
	gYardHash.F(heli->m_fAngularSpeed);
	gYardHash.I32(heli->m_bTestRight);
	gYardHash.I32(heli->m_nBulletDamage);
}

static void
HashSmallPlane(CPlane *plane)
{
	gYardHash.I32(plane != nil);
	if(plane == nil)
		return;
	gYardHash.Mat(plane->GetMatrix());
	gYardHash.I32(plane->m_nCurPathNode);
	gYardHash.I32(plane->bRenderScorched);
}

static void
HashSky(void)
{
	for(int32 i = 0; i < NUM_HELIS; i++)
		HashHeli(CHeli::pHelis[i]);
	for(const PlaneKind &kind : aSmallPlanes)
		HashSmallPlane(FindPlane(kind));
	gYardHash.I32(CPlane::HasCesnaLanded());
	gYardHash.I32(CPlane::HasCesnaBeenDestroyed());
	gYardHash.I32(CPlane::HasDropOffCesnaBeenShotDown());
	gYardHash.I32(CHeli::NumRandomHelis);
}

void
UpdateSky(void)
{
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil)
		return;
	if(frame == 0){
		gSkyHome = player->GetPosition();
		if(!FindDeepWater(gSkyHome, gSea))
			gSea = gSkyHome;
		LoadSkyModels();
	}
	player->m_fHealth = 100.0f;
	player->bBulletProof = player->bFireProof = player->bCollisionProof = player->bMeleeProof = player->bExplosionProof = true;
	FlyCatalina(frame % TURN_FRAMES, player);
	FlyPolice(frame % TURN_FRAMES, player);
	FlyPlanes(frame % TURN_FRAMES);
	LandBigPlane(frame % TURN_FRAMES);
	HashSky();
	HashBigPlanes();
}

} // namespace harness

#endif
