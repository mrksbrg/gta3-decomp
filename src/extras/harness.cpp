#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "harness.h"
#include "GitSHA1.h"
#include "Pad.h"
#include "Pools.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Vehicle.h"
#include "Object.h"
#include "World.h"
#include "PlayerInfo.h"
#include "Wanted.h"
#include "Script.h"
#include "Clock.h"
#include "Weather.h"
#include "Stats.h"
#include "Fluff.h"
#include "Glass.h"
#include "Camera.h"
#include "Renderer.h"
#include "Timer.h"
#include "Streaming.h"
#include "Frontend.h"
#include "PCSave.h"
#include "PlayerSkin.h"
#include "Particle.h"
#include "Radar.h"
#include "Hud.h"
#include "Messages.h"
#include "User.h"
#include "Darkel.h"
#include "Font.h"
#include "ControllerConfig.h"
#include "CutsceneMgr.h"
#include "GenericGameStorage.h"
#include "skeleton.h"
#include "WeaponInfo.h"
#include "ModelInfo.h"
#include "PathFind.h"
#include "ZoneCull.h"
#include "Zones.h"
#include "Collision.h"
#include "Automobile.h"
#include "Boat.h"
#include "HandlingMgr.h"
#include "CopPed.h"
#include "WaterLevel.h"
#include "Remote.h"
#include "Restart.h"
#include "ModelIndices.h"
#include "PointLights.h"
#include "Population.h"
#include "Shadows.h"
#include "PedPlacement.h"
#include "Gangs.h"
#include "Train.h"
#include "PedRoutes.h"
#include "Plane.h"
#include "Heli.h"
#include "Explosion.h"
#include "main.h"
#include "General.h"
#include "DMAudio.h"
#include "AnimBlendAssociation.h"
#include "RpAnimBlend.h"
#include "Garages.h"
#include "Pickups.h"
#include "Phones.h"
#include "CarGen.h"
#include "ParticleObject.h"
#include "Restart.h"
#include "Text.h"
#include "RoadBlocks.h"
#include "BulletInfo.h"
#include "Fire.h"
#include "EmergencyPed.h"
#include "CarAI.h"
#include "AnimManager.h"

#include "TxdStore.h"
#include "Garages.h"
#include "SceneEdit.h"
#include "ScriptCommands.h"
#include "Credits.h"
#include "FileMgr.h"
#include "AudioManager.h"
#include "AudioScriptObject.h"
#include "Accident.h"
#include "Antennas.h"
#include "Bridge.h"
#include "CarCtrl.h"
#include "Coronas.h"
#include "Cranes.h"
#include "EventList.h"
#include "Projectile.h"
#include "ProjectileInfo.h"
#include "Rubbish.h"
#include "ShotInfo.h"
#include "Skidmarks.h"
#include "SpecialFX.h"
#include "Timecycle.h"
#include "WaterCannon.h"
#include <type_traits>
#include <vector>
#include <algorithm>
#include <string>

#ifdef USE_PS2_RAND
extern unsigned long long myrand_seed;
#else
extern unsigned long int myrand_seed;
#endif
extern bool gbNoMovies;

#ifdef _WIN32
#include <windows.h>
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")
#endif

bool CHarness::bActive;

static uint32 gSeed = 1;
static int32 gMaxFrames = 3000;
static char gTracePath[260] = "harness_trace.csv";
static int32 gLoadSlot = 0; // 1-based, 0 = new game
static bool gIdle;
static bool gWantDetail;
static bool gWantState;
static int32 gFieldsFrom = 0, gFieldsTo = -1;
static char gUserFilesArg[260];

// -harness-expect=PATH: a baseline trace; the run stops at the first frame that differs
// (mutation testing: a killed mutant costs only the frames up to its first effect).
static char gExpectPath[260];
static std::vector<std::string> gExpect;
static bool gExpectLoaded;

static void
LoadExpect(void)
{
	FILE *f = fopen(gExpectPath, "r");
	if(f == nil)
		return;
	char buf[512];
	bool header = true;
	while(fgets(buf, sizeof(buf), f)){
		if(buf[0] == '#')
			continue;
		if(header){ // the column line
			header = false;
			continue;
		}
		gExpect.push_back(buf);
	}
	fclose(f);
	gExpectLoaded = true;
}
static char gStartDir[260]; // working directory at start-up (the game folder)

// -harness-jitter=MS: sleep a random 0..MS milliseconds at several points per frame,
// seeded from the wall clock so every run differs. A deterministic game must still
// write the same trace; anything that does not depends on thread timing.
static int32 gJitterMaxMs;
static uint32 gJitterState;

static void
Jitter(void)
{
	if(gJitterMaxMs <= 0)
		return;
#ifdef _WIN32
	if(gJitterState == 0)
		gJitterState = (uint32)GetTickCount() ^ ((uint32)GetCurrentProcessId() << 16) | 1;
	gJitterState ^= gJitterState << 13;
	gJitterState ^= gJitterState >> 17;
	gJitterState ^= gJitterState << 5;
	Sleep(gJitterState % (uint32)(gJitterMaxMs + 1));
#endif
}

// The game reads some fields of its cars, peds and other objects that it never set. Their memory is
// zero in most runs, but about one start in ten gets used memory from the system, and then goes its
// own way. So every "new" gives memory filled with one value: 0, or -harness-fill=N to look for such
// reads on purpose.
static int32 gFill;

void *
operator new(size_t size)
{
	void *p = malloc(size ? size : 1);
	if(p == nil)
		abort();
	memset(p, gFill, size);
	return p;
}

void
operator delete(void *p) noexcept
{
	free(p);
}

// Scenario: start conditions applied once, at gScenarioFrame (after the start-up
// scripts have settled). Modifiers are comma separated, see harness.h.
static char gScenario[256];
static int32 gScenarioFrame = 30;
static bool gFreeroam;
// "islands=medium|high": how the game loads the three islands. In memory only, from the start on.
static int8 gIslands = -1;

static FILE *gTrace;
static int32 gFrame;

// ---------------------------------------------------------------------------
// Hashing: FNV-1a 64 over values only (never pointers), so traces compare across
// builds and address-space layouts.
// ---------------------------------------------------------------------------

struct Hasher
{
	uint64 h;
	Hasher(void) : h(0xcbf29ce484222325ULL) {}
	void Bytes(const void *p, size_t n) {
		const uint8 *b = (const uint8*)p;
		for(size_t i = 0; i < n; i++){
			h ^= b[i];
			h *= 0x100000001b3ULL;
		}
	}
	void U32(uint32 v) { Bytes(&v, sizeof(v)); }
	void I32(int32 v) { Bytes(&v, sizeof(v)); }
	void U64(uint64 v) { Bytes(&v, sizeof(v)); }
	void F(float v) { Bytes(&v, sizeof(v)); }
	void Vec(const CVector &v) { F(v.x); F(v.y); F(v.z); }
	void Mat(const CMatrix &m) { Vec(m.GetRight()); Vec(m.GetForward()); Vec(m.GetUp()); Vec(m.GetPosition()); }
};

static void
HashPhysical(Hasher &hs, CPhysical *e)
{
	hs.I32(e->GetModelIndex());
	hs.U32(e->GetStatus());
	hs.Mat(e->GetMatrix());
	hs.Vec(e->GetMoveSpeed());
	hs.Vec(e->GetTurnSpeed());
}

// An entity reference as a value: pool kind and slot, never the pointer.
static int32
EntityRef(CEntity *e)
{
	if(e == nil)
		return -1;
	if(e->IsPed())
		return 0x10000 + CPools::GetPedPool()->GetJustIndex_NoFreeAssert((CPed*)e);
	if(e->IsVehicle())
		return 0x20000 + CPools::GetVehiclePool()->GetJustIndex_NoFreeAssert((CVehicle*)e);
	if(e->IsObject())
		return 0x30000 + CPools::GetObjectPool()->GetJustIndex_NoFreeAssert((CObject*)e);
	return 0x40000 + e->GetModelIndex(); // buildings and dummies: their model
}

// The animations of a ped or a thing: which, how far, how strong, and whether something follows when they end.
// Nothing else in the trace shows a wrong one at once (2026-12-25).
static void
HashAnims(Hasher &hs, RwObject *obj)
{
	if(obj == nil || RwObjectGetType(obj) != rpCLUMP || !RpAnimBlendClumpIsInitialized((RpClump*)obj))
		return;
	int32 count = 0;
	CAnimBlendAssociation *assoc = RpAnimBlendClumpGetFirstAssociation((RpClump*)obj);
	for(; assoc; assoc = RpAnimBlendGetNextAssociation(assoc)){
		count++;
		hs.I32(assoc->animId);
		if(assoc->hierarchy) // animId alone does not say of which group
			for(const char *c = assoc->hierarchy->name; *c; c++)
				hs.I32(*c);
		hs.I32(assoc->flags);
		hs.F(assoc->currentTime);
		hs.F(assoc->speed);
		hs.F(assoc->blendAmount);
		hs.F(assoc->blendDelta);
		hs.I32(assoc->callbackType);
	}
	hs.I32(count);
}

static uint64
HashPeds(int32 &count)
{
	Hasher hs;
	count = 0;
	CPedPool *pool = CPools::GetPedPool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CPed *ped = pool->GetSlot(i);
		if(ped == nil)
			continue;
		count++;
		hs.I32(i);
		HashPhysical(hs, ped);
		hs.F(ped->m_fHealth);
		hs.F(ped->m_fArmour);
		hs.I32(ped->m_nPedState);
		hs.I32(ped->m_objective);
		hs.U32(ped->bInVehicle);
		hs.I32(ped->m_pMyVehicle ? CPools::GetVehiclePool()->GetIndex(ped->m_pMyVehicle) : -1);
		// steering and seeking state, which mutation testing showed changes before the
		// ped's position does (2026-11-22)
		hs.F(ped->m_fRotationCur);
		hs.F(ped->m_fRotationDest);
		hs.I32(ped->m_nMoveState);
		hs.Vec(ped->m_vecSeekPos);
		hs.I32(EntityRef(ped->m_pSeekTarget));
		hs.I32(EntityRef(ped->m_pLookTarget));
		hs.F(ped->m_fLookDirection);
		hs.U32(ped->bIsLooking);
		hs.I32(ped->m_animGroup);
		HashAnims(hs, ped->m_rwObject);
	}
	return hs.h;
}

static uint64
HashVehicles(int32 &count)
{
	Hasher hs;
	count = 0;
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *veh = pool->GetSlot(i);
		if(veh == nil)
			continue;
		count++;
		hs.I32(i);
		HashPhysical(hs, veh);
		hs.F(veh->m_fHealth);
		hs.U32(veh->m_nCurrentGear);
		// Trains and planes never initialise or read the driving controls; hashing
		// them would hash leftover heap memory.
		if(veh->IsCar() || veh->IsBoat()){
			hs.F(veh->m_fSteerAngle);
			hs.F(veh->m_fGasPedal);
			hs.F(veh->m_fBrakePedal);
			// the traffic AI's plan, which changes before the car's path does (2026-11-22)
			const CAutoPilot &ap = veh->AutoPilot;
			hs.I32(ap.m_nCurrentRouteNode);
			hs.I32(ap.m_nNextRouteNode);
			hs.I32(ap.m_nPrevRouteNode);
			hs.I32(ap.m_nCurrentLane);
			hs.I32(ap.m_nNextLane);
			hs.U32(ap.m_nDrivingStyle);
			hs.U32(ap.m_nCarMission);
			hs.U32(ap.m_nCruiseSpeed);
			hs.F(ap.m_fMaxTrafficSpeed);
		}
		if(veh->IsCar()){
			// wheels, suspension and doors: state the body position does not show
			CAutomobile *car = (CAutomobile*)veh;
			for(int32 w = 0; w < 4; w++){
				hs.F(car->m_aSuspensionSpringRatio[w]);
				hs.F(car->m_aWheelRotation[w]);
				hs.F(car->m_aWheelSpeed[w]);
			}
			for(int32 d = 0; d < 6; d++)
				hs.F(car->Doors[d].m_fAngle);
		}
	}
	return hs.h;
}

static uint64
HashObjects(int32 &count)
{
	Hasher hs;
	count = 0;
	CObjectPool *pool = CPools::GetObjectPool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CObject *obj = pool->GetSlot(i);
		if(obj == nil)
			continue;
		count++;
		hs.I32(i);
		HashPhysical(hs, obj);
		HashAnims(hs, obj->m_rwObject);
	}
	return hs.h;
}

static uint64
HashPlayer(void)
{
	Hasher hs;
	CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	hs.I32(info.m_nMoney);
	CPlayerPed *player = FindPlayerPed();
	if(player){
		hs.Mat(player->GetMatrix());
		hs.F(player->m_fHealth);
		hs.F(player->m_fArmour);
		if(player->m_pWanted){
			hs.I32(player->m_pWanted->m_nWantedLevel);
			hs.I32(player->m_pWanted->m_nChaos);
		}
	}
	return hs.h;
}

static uint64
HashScript(void)
{
	Hasher hs;
	hs.Bytes(CTheScripts::ScriptSpace, sizeof(CTheScripts::ScriptSpace));
	for(CRunningScript *s = CTheScripts::pActiveScripts; s; s = s->next){
		hs.Bytes(s->m_abScriptName, sizeof(s->m_abScriptName));
		hs.U32(s->m_nIp);
		hs.U32(s->m_nStackPointer);
		hs.Bytes(s->m_anStack, sizeof(s->m_anStack));
		hs.Bytes(s->m_anLocalVariables, sizeof(s->m_anLocalVariables));
		hs.U32(s->m_nWakeTime);
		hs.U32(s->m_bCondResult);
	}
	return hs.h;
}

// -harness-detail: per frame, each running script and every changed 4-byte word of
// script space, so a script-only divergence can be traced to a variable.
static FILE *gDetail;
static uint8 *gPrevScriptSpace;

static void
WriteScriptDetail(void)
{
	if(gDetail == nil)
		return;
	for(CRunningScript *s = CTheScripts::pActiveScripts; s; s = s->next){
		Hasher locals;
		locals.Bytes(s->m_anLocalVariables, sizeof(s->m_anLocalVariables));
		fprintf(gDetail, "%d S %.8s ip=%u wake=%u sp=%u cond=%d locals=%016llx\n", gFrame, s->m_abScriptName,
			s->m_nIp, s->m_nWakeTime, (uint32)s->m_nStackPointer, s->m_bCondResult ? 1 : 0, (unsigned long long)locals.h);
	}
	fprintf(gDetail, "%d M active=%d screen=%d option=%d prev=%d showmouse=%d\n", gFrame,
		FrontEndMenuManager.m_bMenuActive ? 1 : 0, FrontEndMenuManager.m_nCurrScreen, FrontEndMenuManager.m_nCurrOption,
		FrontEndMenuManager.m_nPrevScreen, FrontEndMenuManager.m_bShowMouse ? 1 : 0);
	CVehiclePool *vehPool = CPools::GetVehiclePool();
	for(int32 i = 0; i < vehPool->GetSize(); i++){
		CVehicle *veh = vehPool->GetSlot(i);
		if(veh == nil)
			continue;
		Hasher mat;
		mat.Mat(veh->GetMatrix());
		const CVector &pos = veh->GetPosition();
		const CVector &ms = veh->GetMoveSpeed();
		const CVector &ts = veh->GetTurnSpeed();
		fprintf(gDetail, "%d V %d model=%d status=%u pos=%a,%a,%a mat=%016llx move=%a,%a,%a turn=%a,%a,%a health=%a gear=%u steer=%a gas=%a brake=%a\n",
			gFrame, i, veh->GetModelIndex(), (uint32)veh->GetStatus(), pos.x, pos.y, pos.z, (unsigned long long)mat.h,
			ms.x, ms.y, ms.z, ts.x, ts.y, ts.z, veh->m_fHealth, (uint32)veh->m_nCurrentGear,
			veh->m_fSteerAngle, veh->m_fGasPedal, veh->m_fBrakePedal);
	}
	CPedPool *pedPool = CPools::GetPedPool();
	for(int32 i = 0; i < pedPool->GetSize(); i++){
		CPed *ped = pedPool->GetSlot(i);
		if(ped == nil)
			continue;
		Hasher mat;
		mat.Mat(ped->GetMatrix());
		const CVector &pos = ped->GetPosition();
		const CVector &ms = ped->GetMoveSpeed();
		fprintf(gDetail, "%d P %d model=%d type=%d state=%d obj=%d pos=%a,%a,%a mat=%016llx move=%a,%a,%a health=%a armour=%a weapon=%d invehicle=%d\n",
			gFrame, i, ped->GetModelIndex(), (int)ped->m_nPedType, (int)ped->m_nPedState, (int)ped->m_objective,
			pos.x, pos.y, pos.z, (unsigned long long)mat.h, ms.x, ms.y, ms.z, ped->m_fHealth, ped->m_fArmour,
			(int)ped->GetWeapon()->m_eWeaponType, ped->bInVehicle ? 1 : 0);
		fprintf(gDetail, "%d P+ %d seek=%a,%a,%a offseek=%a,%a,%a rot=%a->%a move=%d timer=%u pathnode=%d dir=%d seekdone=%a\n",
			gFrame, i, ped->m_vecSeekPos.x, ped->m_vecSeekPos.y, ped->m_vecSeekPos.z,
			ped->m_vecOffsetSeek.x, ped->m_vecOffsetSeek.y, ped->m_vecOffsetSeek.z,
			ped->m_fRotationCur, ped->m_fRotationDest, (int)ped->m_nMoveState, ped->m_nPedStateTimer,
			(int)ped->m_nCurPathNode, (int)ped->m_nPathDir, ped->m_distanceToCountSeekDone);
		// path node pointers as indices into ThePaths.m_pathNodes (out of range = not a node)
		fprintf(gDetail, "%d PN %d next=%lld last=%lld\n", gFrame, i,
			ped->m_pNextPathNode ? (long long)(ped->m_pNextPathNode - ThePaths.m_pathNodes) : -999999LL,
			ped->m_pLastPathNode ? (long long)(ped->m_pLastPathNode - ThePaths.m_pathNodes) : -999999LL);
		if(ped->m_nPedType == PEDTYPE_COP){
			CCopPed *cop = (CCopPed*)ped;
			fprintf(gDetail, "%d C %d dist=%a pursuit=%d roadblock=%d beating=%d type=%d\n", gFrame, i,
				cop->m_fDistanceToTarget, cop->m_bIsInPursuit ? 1 : 0, (int)cop->m_nRoadblockNode,
				cop->m_bBeatingSuspect ? 1 : 0, (int)cop->m_nCopType);
		}
	}
	if(gPrevScriptSpace == nil){
		gPrevScriptSpace = new uint8[sizeof(CTheScripts::ScriptSpace)];
		memcpy(gPrevScriptSpace, CTheScripts::ScriptSpace, sizeof(CTheScripts::ScriptSpace));
		return;
	}
	for(uint32 off = 0; off + 4 <= sizeof(CTheScripts::ScriptSpace); off += 4){
		int32 now, before;
		memcpy(&now, &CTheScripts::ScriptSpace[off], 4);
		memcpy(&before, &gPrevScriptSpace[off], 4);
		if(now != before)
			fprintf(gDetail, "%d G %u %d -> %d\n", gFrame, off, before, now);
	}
	memcpy(gPrevScriptSpace, CTheScripts::ScriptSpace, sizeof(CTheScripts::ScriptSpace));
}

// Audio: every sound request the audio code makes in a frame, in order.
static Hasher gAudioHash;

// 2D draws (HUD, radar, text, fades, menus): every immediate-mode 2D primitive, via the
// gHarnessDraw2DHook in src/fakerw/fake.cpp. Draws happen while rendering, after the
// frame's trace line, so each line carries the previous frame's draws.
static Hasher gDrawHash;
static int32 gDrawCalls;
static int32 gStackDrawFrame = -1, gStackDrawCall = -1; // -harness-stack-draw=FRAME:CALL

#ifdef LIBRW
extern void (*gHarnessDraw2DHook)(int primType, const void *vertices, int numVertices, int vertexSize, const void *indices, int numIndices);

static void
HarnessDraw2D(int primType, const void *vertices, int numVertices, int vertexSize, const void *indices, int numIndices)
{
	Hasher one;
	one.I32(primType);
	one.I32(numVertices);
	one.Bytes(vertices, (size_t)numVertices * vertexSize);
	one.I32(numIndices);
	if(indices && numIndices > 0)
		one.Bytes(indices, (size_t)numIndices * sizeof(uint16));
	gDrawHash.U64(one.h);
	if(gDetail){
		// first vertex position and colour make the draw recognisable on screen
		const float *v = (const float*)vertices;
		fprintf(gDetail, "%d D %d prim=%d verts=%d idx=%d hash=%016llx v0=%.1f,%.1f col=%08x\n", gFrame, gDrawCalls,
			primType, numVertices, numIndices, (unsigned long long)one.h,
			numVertices > 0 ? v[0] : 0.0f, numVertices > 0 ? v[1] : 0.0f, numVertices > 0 ? ((const uint32*)vertices)[4] : 0u);
	}
	if(gFrame == gStackDrawFrame && gDrawCalls == gStackDrawCall)
		CHarness::ReportStack("draw2d call requested by -harness-stack-draw");
	gDrawCalls++;
}
#endif
static int32 gAudioRequests;

void
CHarness::AddAudioRequest(const void *data, size_t size)
{
	gAudioHash.Bytes(data, size);
	gAudioRequests++;
}

static uint64
HashCamera(void)
{
	Hasher hs;
	hs.Mat(TheCamera.GetMatrix());
	// the active camera's own state: mode, angles, field of view (2026-11-22)
	const CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
	hs.U32(TheCamera.ActiveCam);
	hs.I32(cam.Mode);
	hs.F(cam.FOV);
	hs.F(cam.Alpha);
	hs.F(cam.Beta);
	hs.Vec(cam.Source);
	hs.Vec(cam.Front);
	return hs.h;
}

// "zones": what the computed cull zones contain
static Hasher gZoneHash;
static bool gZones;

// "cubes": what the searches in cubes find
static Hasher gCubeHash;
static bool gCubes;

// "seats": which passengers change seats
static Hasher gSeatHash;
static bool gSeats;

// "scene": the scene editor of the debug menu
static bool gScene;

// "credits": those at the end of the game
static bool gCredits;

// "phone": what the phones of scripts do
static bool gPhones;
static void HashPhones(Hasher &hs);

// "firemen": what firemen do at a fire
static bool gFiremen;
static void HashFiremen(Hasher &hs);

// "fate=passenger": who sits where
static bool gFatePassenger;
static void HashSeats(Hasher &hs);

// "obbe": what the cinematic camera answers
static Hasher gObbeHash;
static bool gObbe;

// The animations of the ped that a run watches. Of a dead ped nothing else in the trace says how it lies and moves,
// and of one that looks at something or follows somebody nothing else says what it does with its body.
static CPed *gWatchedPed;
static bool gDents;
static Hasher gDentHash;
static bool gWounds;
static Hasher gWoundHash;
static bool gDeliver;
static Hasher gDeliverHash;
static bool gNudge;
static Hasher gNudgeHash;
static bool gLamps;
static Hasher gLampHash;
static bool gRamming;
static Hasher gRamHash;
static bool gBeside;
static Hasher gBesideHash;
static bool gPill;
static Hasher gPillHash;
static bool gBoxes;
static Hasher gBoxHash;
static bool gAlight;
static Hasher gAlightHash;
static bool gDrift;
static Hasher gDriftHash;
static Hasher gWordsHash;
static Hasher gOpHash;
static bool gOpcodes, gCommands, gButtons;
static Hasher gButtonHash;
static Hasher gVoiceHash;
static bool gVoices;
static bool gPlaces;
static const char *gOpNow; // the command that runs now
static int32 gOpNowCommand;
static bool gWords;
static bool gWatching; // from the first watched ped on
static Hasher gAnimHash;
static bool gRunOver, gBullets, gShots, gBrawl;

static void
WatchPed(CPed *ped)
{
	gWatchedPed = ped;
	gWatching = true;
	if(ped)
		ped->RegisterReference((CEntity**)&gWatchedPed);
}

static void
HashWatchedPed(void)
{
	if(gWatchedPed == nil || gWatchedPed->GetClump() == nil)
		return;
	CAnimBlendAssociation *assoc = RpAnimBlendClumpGetFirstAssociation(gWatchedPed->GetClump());
	for(; assoc; assoc = RpAnimBlendGetNextAssociation(assoc)){
		gAnimHash.I32(assoc->animId);
		gAnimHash.I32(assoc->flags);
		gAnimHash.F(assoc->currentTime);
		gAnimHash.F(assoc->blendAmount);
		gAnimHash.F(assoc->blendDelta);
	}
}

// "cams": what the camera sees in each of its modes
static Hasher gCamsHash;
static bool gCams;

static void HashScene(Hasher &hs);

static uint64
HashWorld(void)
{
	Hasher hs;
	if(gObbe)
		hs.U64(gObbeHash.h);
	if(gRunOver || gBullets || gShots || gBrawl || gWatching)
		hs.U64(gAnimHash.h);
	if(gDents)
		hs.U64(gDentHash.h);
	if(gWounds)
		hs.U64(gWoundHash.h);
	if(gDeliver)
		hs.U64(gDeliverHash.h);
	if(gNudge)
		hs.U64(gNudgeHash.h);
	if(gLamps)
		hs.U64(gLampHash.h);
	if(gRamming)
		hs.U64(gRamHash.h);
	if(gBeside)
		hs.U64(gBesideHash.h);
	if(gPill)
		hs.U64(gPillHash.h);
	if(gBoxes)
		hs.U64(gBoxHash.h);
	if(gAlight)
		hs.U64(gAlightHash.h);
	if(gDrift)
		hs.U64(gDriftHash.h);
	if(gWords)
		hs.U64(gWordsHash.h);
	if(gButtons)
		hs.U64(gButtonHash.h);
	if(gOpcodes || gCommands)
		hs.U64(gOpHash.h);
	if(gVoices)
		hs.U64(gVoiceHash.h);
	if(gCams)
		hs.U64(gCamsHash.h);
	if(gZones)
		hs.U64(gZoneHash.h);
	if(gCubes)
		hs.U64(gCubeHash.h);
	if(gSeats)
		hs.U64(gSeatHash.h);
	if(gPhones)
		HashPhones(hs);
	if(gFiremen)
		HashFiremen(hs);
	if(gFatePassenger)
		HashSeats(hs);
	if(gScene)
		HashScene(hs);
	if(gCredits)
		hs.I32(CCredits::AreCreditsDone());
	hs.U32(CClock::ms_nGameClockHours);
	hs.U32(CClock::ms_nGameClockMinutes);
	hs.U32(CClock::ms_nGameClockSeconds);
	hs.I32(CWeather::OldWeatherType);
	hs.I32(CWeather::NewWeatherType);
	hs.F(CWeather::InterpolationValue);
	hs.F(CWeather::Wind);
	hs.U32(CCutsceneMgr::IsRunning());
	hs.U32(FrontEndMenuManager.m_bMenuActive);
	return hs.h;
}

// ---------------------------------------------------------------------------
// Input generator: open loop (never reads game state), seeded, xorshift64*.
// ---------------------------------------------------------------------------

enum eAction
{
	ACT_IDLE,
	ACT_MOVE,
	ACT_SPRINT,
	ACT_CAMERA,
	ACT_ENTER_EXIT,
	ACT_FIRE,
	ACT_JUMP_BRAKE,
	ACT_TARGET,
	ACT_REVERSE,
	ACT_WEAPON,
	ACT_CAMERA_MODE,	// Select: cycle camera views (on foot and in vehicles)
	ACT_LOOK,		// shoulder 2 buttons (look left/right/behind in a car), L3 (behind on foot)
	// Only with the "input=" scenario words. They stay at the end of the list with weight 0,
	// so that every other scenario draws the same sequence as before.
	ACT_LOOK_BEHIND,	// R3 held: look behind on foot
	ACT_AIM,		// aim held while the mouse moves, with the zoom buttons and single shots
	ACT_STICK,		// right stick far out while standing
	ACT_DRIVEBY,		// in a car: look left or right and fire, a second each, while driving
	NUM_ACTIONS
};

static int32 aActionWeights[NUM_ACTIONS] = { 1, 4, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0 };

static struct
{
	uint64 s;
	int32 action;
	int32 remaining;
	int32 age;
	int16 stickX, stickY;
	float mouseX, mouseY;
} gGen;

static uint32
GenNext(void)
{
	gGen.s ^= gGen.s >> 12;
	gGen.s ^= gGen.s << 25;
	gGen.s ^= gGen.s >> 27;
	return (uint32)((gGen.s * 0x2545F4914F6CDD1DULL) >> 32);
}

static int32
GenRange(int32 lo, int32 hi)
{
	return lo + (int32)(GenNext() % (uint32)(hi - lo + 1));
}

static void
GenNewSegment(void)
{
	int32 total = 0;
	for(int32 i = 0; i < NUM_ACTIONS; i++)
		total += aActionWeights[i];
	int32 r = GenRange(0, total - 1);
	gGen.action = 0;
	while(r >= aActionWeights[gGen.action]){
		r -= aActionWeights[gGen.action];
		gGen.action++;
	}
	gGen.remaining = GenRange(10, 120);
	gGen.age = 0;
	gGen.stickX = (int16)GenRange(-128, 128);
	gGen.stickY = (int16)GenRange(-128, 0);
	gGen.mouseX = (float)GenRange(-15, 15);
	gGen.mouseY = (float)GenRange(-3, 3);
}

// Menu mode ("menu" scenario modifier): single taps of the buttons the menu reads,
// each followed by a few idle frames so it sees a press and a release.
static bool gMenuMode;

enum eHarnessMenuAction
{
	MACT_IDLE, MACT_UP, MACT_DOWN, MACT_LEFT, MACT_RIGHT, MACT_SELECT, MACT_BACK, MACT_BACK2, MACT_START,
	NUM_MENU_ACTIONS
};
static const int32 aMenuActionWeights[NUM_MENU_ACTIONS] = { 2, 3, 3, 2, 2, 3, 2, 1, 1 };

static void
GenMenuFrame(CControllerState &pad)
{
	if(gGen.remaining <= 0){
		int32 total = 0;
		for(int32 i = 0; i < NUM_MENU_ACTIONS; i++)
			total += aMenuActionWeights[i];
		int32 r = GenRange(0, total - 1);
		gGen.action = 0;
		while(r >= aMenuActionWeights[gGen.action]){
			r -= aMenuActionWeights[gGen.action];
			gGen.action++;
		}
		gGen.remaining = GenRange(3, 20);
		gGen.age = 0;
	}
	gGen.remaining--;
	bool tap = gGen.age < 1;
	gGen.age++;
	if(!tap)
		return;
	switch(gGen.action){
	case MACT_UP: pad.DPadUp = 255; break;
	case MACT_DOWN: pad.DPadDown = 255; break;
	case MACT_LEFT: pad.DPadLeft = 255; break;
	case MACT_RIGHT: pad.DPadRight = 255; break;
	case MACT_SELECT: pad.Cross = 255; break;
	case MACT_BACK: pad.Triangle = 255; break;
	case MACT_BACK2: pad.Circle = 255; break;
	case MACT_START: pad.Start = 255; break;
	}
}

// "menu=tour": every page of the menu that can be opened without a memory card or another player,
// each for a while with random buttons, keys, mouse positions and clicks. Nothing is chosen on
// the pages that would end the game or start another one; the settings are never written, and the
// saves go to the run's own folder.
static bool gTour;
static CKeyboardState gKeys, gKeysBefore; // what InjectInput gives to the game as the keyboard
static bool gUseKeys;
static const int16 aTourPages[] = {
	MENUPAGE_PAUSE_MENU, MENUPAGE_STATS, MENUPAGE_BRIEFS, MENUPAGE_MAP, MENUPAGE_OPTIONS,
	MENUPAGE_KEYBOARD_CONTROLS, MENUPAGE_SKIN_SELECT, MENUPAGE_SOUND_SETTINGS, MENUPAGE_DISPLAY_SETTINGS,
	MENUPAGE_GRAPHICS_SETTINGS, MENUPAGE_CONTROLLER_PC, MENUPAGE_CONTROLLER_SETTINGS, MENUPAGE_MOUSE_CONTROLS,
	MENUPAGE_DETECT_JOYSTICK, MENUPAGE_LANGUAGE_SETTINGS, MENUPAGE_NEW_GAME, MENUPAGE_CHOOSE_LOAD_SLOT,
	MENUPAGE_CHOOSE_DELETE_SLOT, MENUPAGE_MISSION_RETRY, MENUPAGE_SAVE_FAILED, MENUPAGE_LOAD_FAILED,
	MENUPAGE_DELETE_FAILED, MENUPAGE_KEYBOARD_CONTROLS, MENUPAGE_SKIN_SELECT
};
enum { TOUR_FRAMES = 110 }; // on each page
extern int32 *pControlEdit; // of the menu: the key or the name that is being typed
extern char *pEditString;

static void
OpenTourPage(int32 page)
{
	CMenuManager &menu = FrontEndMenuManager;
	pControlEdit = nil;
	pEditString = nil;
	menu.m_bWaitingForNewKeyBind = false;
	menu.m_bStartWaitingForKeyBind = false;
	menu.ThingsToDoBeforeGoingBack();
	if(page == MENUPAGE_SKIN_SELECT){ // as the menu's own entry does
		CPlayerSkin::BeginFrontendSkinEdit();
		menu.m_bSkinsEnumerated = false;
	}
	menu.m_nPrevScreen = menu.m_nCurrScreen;
	menu.m_nCurrScreen = page;
	menu.m_nCurrOption = 0;
	menu.m_nSelectedListRow = 0;
	menu.m_nFirstVisibleRowOnList = 0;
	menu.m_nScrollbarTopMargin = 0;
	menu.m_nTotalListRow = 0;
	while(menu.m_nTotalListRow < NUM_MENUROWS && aScreens[page].m_aEntries[menu.m_nTotalListRow].m_Action != MENUACTION_NOTHING)
		menu.m_nTotalListRow++;
	menu.m_nCurrExLayer = HOVEROPTION_LIST;
	menu.m_nMenuFadeAlpha = 0;
}

static void
GenTourFrame(CControllerState &pad, CMouseControllerState &mouse)
{
	CMenuManager &menu = FrontEndMenuManager;
	gKeys.Clear();
	int32 frame = gFrame - gScenarioFrame - 20; // the menu needs some frames to open
	if(frame < 0)
		return;
	if(!menu.m_bMenuActive){
		if(frame % 10 == 0)
			menu.RequestFrontEndStartUp();
		return;
	}
	if(frame % TOUR_FRAMES == 0){
		OpenTourPage(aTourPages[(frame / TOUR_FRAMES) % ARRAY_SIZE(aTourPages)]);
		return;
	}
	if(frame % 4 != 0)
		return; // a press needs a release
	int32 page = menu.m_nCurrScreen;
	bool choose = page != MENUPAGE_EXIT && page != MENUPAGE_NEW_GAME_RELOAD && page != MENUPAGE_MISSION_RETRY &&
		page != MENUPAGE_START_MENU && page != MENUPAGE_LOADING_IN_PROGRESS;
	int32 what = GenRange(0, 23);
	if(menu.m_bWaitingForNewKeyBind && what < 12)
		what = 12 + what / 2;
	switch(what){
	case 0: case 1: case 2: pad.DPadDown = 255; break;
	case 3: pad.DPadUp = 255; break;
	case 4: case 5: pad.DPadRight = 255; break;
	case 6: pad.DPadLeft = 255; break;
	case 7: case 8: if(choose) pad.Cross = 255; break;
	case 9: gKeys.TAB = 255; break;
	case 10: gKeys.PGDN = 255; break;
	case 11: gKeys.PGUP = 255; break;
	case 12: if(choose) gKeys.ENTER = 255; break;
	case 13: gKeys.BACKSP = 255; break;
	case 14: gKeys.VK_KEYS['A' + GenRange(0, 25)] = 255; break;
	case 15: { // not F12: it saves a picture in the game's folder
		int32 f = GenRange(0, 11);
		if(f != 11)
			gKeys.F[f] = 255;
		break;
	}
	case 16: gKeys.NUM5 = 255; break;
	case 17: mouse.WHEELDN = true; break;
	case 18: mouse.WHEELUP = true; break;
	case 19: mouse.RMB = true; break;
	default:
		// the mouse moves first and clicks the next time
		if(GenRange(0, 2) == 0 && choose)
			mouse.LMB = true;
		else{
			menu.m_nMouseTempPosX = GenRange(0, RsGlobal.maximumWidth - 1);
			menu.m_nMouseTempPosY = GenRange(0, RsGlobal.maximumHeight - 1);
		}
		break;
	}
}

// "menu=rare": first the pages that nobody can open any more, or only for a moment, then two pages with rows that
// show every value of the settings, also the values that cannot be chosen here. On the first pages only the choice moves.
static bool gMenuRare;
struct tRareRow
{
	int32 action;
	const char *name;
	int32 target;
};
static const tRareRow aRareRows[][NUM_MENUROWS - 1] = {
	{
		{ MENUACTION_CHANGEMENU, "FEM_SL1", MENUPAGE_MULTIPLAYER_MAP },
		{ MENUACTION_CHANGEMENU, "FEM_SL2", MENUPAGE_MULTIPLAYER_MODE },
		{ MENUACTION_WIDESCREEN, "FED_WIS", MENUPAGE_NONE },
		{ MENUACTION_RADIO, "FEA_RSS", MENUPAGE_NONE },
		{ MENUACTION_CTRLVIBRATION, "FEC_VIB", MENUPAGE_NONE },
		{ MENUACTION_CTRLCONFIG, "FEC_CCF", MENUPAGE_NONE },
		{ MENUACTION_CTRLDISPLAY, "FEC_CDP", MENUPAGE_NONE },
		{ MENUACTION_CTRLMETHOD, "FET_CME", MENUPAGE_NONE },
	},
	{
		{ MENUACTION_SPEAKERCONF, "FEA_SPK", MENUPAGE_NONE },
		{ MENUACTION_AUDIOHW, "FEA_3DH", MENUPAGE_NONE },
		{ MENUACTION_DYNAMICACOUSTIC, "FET_DAM", MENUPAGE_NONE },
		{ MENUACTION_FRAMESYNC, "FEM_VSC", MENUPAGE_NONE },
		{ MENUACTION_FRAMELIMIT, "FEM_FRM", MENUPAGE_NONE },
		{ MENUACTION_TRAILS, "FED_TRA", MENUPAGE_NONE },
		{ MENUACTION_SUBTITLES, "FED_SUB", MENUPAGE_NONE },
		{ MENUACTION_INVVERT, "FEC_IVV", MENUPAGE_NONE },
		{ MENUACTION_MOUSESTEER, "FET_MST", MENUPAGE_NONE },
		{ MENUACTION_SCREENRES, "FED_RES", MENUPAGE_NONE },
	},
	{
		{ MENUACTION_SETDBGFLAG, "FED_DFL", MENUPAGE_NONE },
		{ MENUACTION_SWITCHBIGWHITEDEBUGLIGHT, "FED_DLS", MENUPAGE_NONE },
		{ MENUACTION_PEDROADGROUPS, "FED_SPR", MENUPAGE_NONE },
		{ MENUACTION_CARROADGROUPS, "FED_SCR", MENUPAGE_NONE },
		{ MENUACTION_COLLISIONPOLYS, "FED_SCP", MENUPAGE_NONE },
		{ MENUACTION_SHOWCULL, "FED_SCZ", MENUPAGE_NONE },
		{ MENUACTION_SHOWHEADBOB, "FEC_GSL", MENUPAGE_NONE },
	},
};
static const int16 aRarePages[] = { // without the pages that save, load or delete as soon as they open
	MENUPAGE_LOAD_SLOT_CONFIRM, MENUPAGE_SAVE_OVERWRITE_CONFIRM, MENUPAGE_EXIT, MENUPAGE_START_MENU,
	MENUPAGE_DELETE_SLOT_CONFIRM, MENUPAGE_NEW_GAME_RELOAD, MENUPAGE_DELETING_IN_PROGRESS, MENUPAGE_DEBUG_MENU,
	MENUPAGE_MEMORY_CARD_DEBUG, MENUPAGE_MULTIPLAYER_MAIN, MENUPAGE_SAVE, MENUPAGE_NO_MEMORY_CARD_2,
	MENUPAGE_CHOOSE_SAVE_SLOT, MENUPAGE_MULTIPLAYER_MAP, MENUPAGE_MULTIPLAYER_CONNECTION,
	MENUPAGE_MULTIPLAYER_FIND_GAME, MENUPAGE_MULTIPLAYER_MODE, MENUPAGE_MULTIPLAYER_CREATE,
	MENUPAGE_MULTIPLAYER_START, MENUPAGE_SKIN_SELECT_OLD, MENUPAGE_CONTROLLER_PC_OLD1, MENUPAGE_CONTROLLER_PC_OLD2,
	MENUPAGE_CONTROLLER_PC_OLD3, MENUPAGE_CONTROLLER_PC_OLD4, MENUPAGE_CONTROLLER_DEBUG, MENUPAGE_SAVE_SUCCESSFUL,
	MENUPAGE_DELETE_SUCCESS, MENUPAGE_LOAD_FAILED_2, MENUPAGE_CHOOSE_MODE, MENUPAGE_OPTIONS
};
enum {
	RARE_PAGE_FRAMES = 24, RARE_ROWS_FRAMES = 260, RARE_VALUE_FRAMES = 100,
	RARE_PAGES_END = RARE_PAGE_FRAMES * 2 * (int32)ARRAY_SIZE(aRarePages), // once in the game, once as before a game
	RARE_ROWS_PAGE = MENUPAGE_MULTIPLAYER_CREATE // has no rows of its own
};

static void
OpenRareRows(int32 set)
{
	for(int32 i = 0; i < NUM_MENUROWS; i++){
		CMenuScreenCustom::CMenuEntry &entry = aScreens[RARE_ROWS_PAGE].m_aEntries[i];
		memset(&entry, 0, sizeof(entry));
		if(i >= NUM_MENUROWS - 1 || aRareRows[set][i].name == nil)
			continue;
		entry.m_Action = aRareRows[set][i].action;
		strcpy(entry.m_EntryName, aRareRows[set][i].name);
		entry.m_TargetMenu = aRareRows[set][i].target;
	}
	OpenTourPage(RARE_ROWS_PAGE);
}

static void
SetRareValues(int32 n)
{
	CMenuManager &menu = FrontEndMenuManager;
	CMenuManager::m_SelectedMap = n % 9; // 8 and more have no name
	CMenuManager::m_SelectedGameType = (n + 4) % 9;
	CMenuManager::m_PrefsUseWideScreen = n % AR_MAX;
	CMenuManager::m_PrefsRadioStation = n % (USERTRACK + 2);
	CMenuManager::m_PrefsSpeakers = n % 4;
	CMenuManager::m_PrefsUseVibration = n & 1;
	CMenuManager::m_DisplayControllerOnFoot = n >> 1 & 1;
	CMenuManager::m_PrefsVsyncDisp = n & 1;
	CMenuManager::m_PrefsShowSubtitles = n >> 1 & 1;
	CMenuManager::m_ControlMethod = n >> 2 & 1;
	menu.m_nPrefsAudio3DProviderIndex = n % 3 == 0 ? -1 : 0;
	menu.m_nCurrOption = n % 7;
}

static void
GenRareFrame(CControllerState &pad)
{
	CMenuManager &menu = FrontEndMenuManager;
	int32 frame = gFrame - gScenarioFrame - 20; // the menu needs some frames to open
	if(frame < 0)
		return;
	if(!menu.m_bMenuActive){
		if(frame % 10 == 0)
			menu.RequestFrontEndStartUp();
		return;
	}
	if(frame < RARE_PAGES_END){
		int32 page = aRarePages[frame / RARE_PAGE_FRAMES % ARRAY_SIZE(aRarePages)];
		if(frame % RARE_PAGE_FRAMES == 0){
			OpenTourPage(page);
			menu.m_bGameNotLoaded = frame >= RARE_PAGES_END / 2;
			menu.m_nCurrSaveSlot = 0;
			if(page == MENUPAGE_SAVE_OVERWRITE_CONFIRM)
				PcSaveHelper.PopulateSlotInfo(); // as the menu's own entry does
		}else if(frame % 6 == 3)
			pad.DPadDown = 255;
		// as while a key is awaited, but none is read
		if(page >= MENUPAGE_CONTROLLER_PC_OLD1 && page <= MENUPAGE_CONTROLLER_DEBUG && frame % RARE_PAGE_FRAMES >= 12)
			menu.m_bWaitingForNewKeyBind = menu.m_bStartWaitingForKeyBind = true;
		return;
	}
	menu.m_bGameNotLoaded = false;
	frame -= RARE_PAGES_END;
	if(frame % RARE_ROWS_FRAMES == 0 || menu.m_nCurrScreen != RARE_ROWS_PAGE){
		OpenRareRows(frame / RARE_ROWS_FRAMES % ARRAY_SIZE(aRareRows));
		return;
	}
	// first the values are set, then every row gets left, right and cross
	frame %= RARE_ROWS_FRAMES;
	if(frame < RARE_VALUE_FRAMES){
		if(frame % 5 == 0)
			SetRareValues(frame / 5);
		return;
	}
	frame -= RARE_VALUE_FRAMES;
	int32 row = frame / 16;
	if(aScreens[RARE_ROWS_PAGE].m_aEntries[row].m_Action == MENUACTION_NOTHING)
		return;
	menu.m_nCurrOption = row;
	int32 action = aScreens[RARE_ROWS_PAGE].m_aEntries[row].m_Action;
	switch(frame % 16){
	case 2: // from the first value to the last
		CMenuManager::m_PrefsRadioStation = HEAD_RADIO;
		CMenuManager::m_PrefsUseWideScreen = AR_AUTO;
		break;
	case 4: pad.DPadLeft = 255; break;
	case 6: // and back
		CMenuManager::m_PrefsRadioStation = USERTRACK;
		CMenuManager::m_PrefsUseWideScreen = AR_MAX - 1;
		break;
	case 8: pad.DPadRight = 255; break;
	case 12: // the resolution stays, and the pages of the first rows are empty
		if(action != MENUACTION_CHANGEMENU && action != MENUACTION_SCREENRES)
			pad.Cross = 255;
		break;
	}
}

// "menu=keys": binds every key and every mouse button in turn on the keyboard page.
// "input=keys": plays with the keyboard and the mouse instead of the pad; every key and button in
// turn is bound to an action and held for some frames.
static bool gMenuKeys, gKeyWalk;

// Key K of the walk is down: number I of the keys with a name of their own, some letters, digits and
// signs, and the mouse buttons. Returns its code, and whether it is a button.
enum { NAMED_KEYS = rsNULL - rsESC, WALK_CHARS = 16, WALK_KEYS = NAMED_KEYS + WALK_CHARS + 7 };

static int32
WalkKey(int32 i, bool &button)
{
	static const char aChars[] = "ADSWQE129 ,./;[]";
	i %= WALK_KEYS;
	button = i >= NAMED_KEYS + WALK_CHARS;
	if(button)
		return i - NAMED_KEYS - WALK_CHARS + rsMOUSELEFTBUTTON;
	return i >= NAMED_KEYS ? aChars[i - NAMED_KEYS] : rsESC + i;
}

static void
HoldKey(int32 key, bool button, CMouseControllerState &mouse)
{
	CKeyboardState &k = gKeys;
	if(button){
		switch(key){
		case rsMOUSELEFTBUTTON: mouse.LMB = true; break;
		case rsMOUSMIDDLEBUTTON: mouse.MMB = true; break;
		case rsMOUSERIGHTBUTTON: mouse.RMB = true; break;
		case rsMOUSEWHEELUPBUTTON: mouse.WHEELUP = true; break;
		case rsMOUSEWHEELDOWNBUTTON: mouse.WHEELDN = true; break;
		case rsMOUSEX1BUTTON: mouse.MXB1 = true; break;
		case rsMOUSEX2BUTTON: mouse.MXB2 = true; break;
		}
		return;
	}
	if(key < 255){
		k.VK_KEYS[key] = 255;
		return;
	}
	if(key >= rsF1 && key <= rsF12){
		if(key != rsF12) // it saves a picture in the game's folder
			k.F[key - rsF1] = 255;
		return;
	}
	const struct { int32 key; int16 *state; } named[] = {
		{ rsESC, &k.ESC }, { rsINS, &k.INS }, { rsDEL, &k.DEL }, { rsHOME, &k.HOME }, { rsEND, &k.END },
		{ rsPGUP, &k.PGUP }, { rsPGDN, &k.PGDN }, { rsUP, &k.UP }, { rsDOWN, &k.DOWN }, { rsLEFT, &k.LEFT },
		{ rsRIGHT, &k.RIGHT }, { rsDIVIDE, &k.DIV }, { rsTIMES, &k.MUL }, { rsPLUS, &k.ADD }, { rsMINUS, &k.SUB },
		{ rsPADDEL, &k.DECIMAL }, { rsPADEND, &k.NUM1 }, { rsPADDOWN, &k.NUM2 }, { rsPADPGDN, &k.NUM3 },
		{ rsPADLEFT, &k.NUM4 }, { rsPAD5, &k.NUM5 }, { rsNUMLOCK, &k.NUMLOCK }, { rsPADRIGHT, &k.NUM6 },
		{ rsPADHOME, &k.NUM7 }, { rsPADUP, &k.NUM8 }, { rsPADPGUP, &k.NUM9 }, { rsPADINS, &k.NUM0 },
		{ rsPADENTER, &k.EXTENTER }, { rsSCROLL, &k.SCROLLLOCK }, { rsPAUSE, &k.PAUSE }, { rsBACKSP, &k.BACKSP },
		{ rsTAB, &k.TAB }, { rsCAPSLK, &k.CAPSLOCK }, { rsENTER, &k.ENTER }, { rsLSHIFT, &k.LSHIFT },
		{ rsRSHIFT, &k.RSHIFT }, { rsSHIFT, &k.SHIFT }, { rsLCTRL, &k.LCTRL }, { rsRCTRL, &k.RCTRL },
		{ rsLALT, &k.LALT }, { rsRALT, &k.RALT }, { rsLWIN, &k.LWIN }, { rsRWIN, &k.RWIN }, { rsAPPS, &k.APPS }
	};
	for(int32 i = 0; i < ARRAY_SIZE(named); i++)
		if(named[i].key == key)
			*named[i].state = 255;
}

// "probe": asks in every frame for every key and mouse button whether it is down and whether it has just
// been pressed. The game itself asks for a few only. The answers become part of the player's hash.
static bool gProbe;
static uint64 gAnswers;

static void
ProbeKeys(void)
{
	gAnswers = 1469598103934665603ULL;
	for(int32 key = 0; key <= rsNULL; key++){
		if(key == 256)
			key = rsESC;
		int32 answer = (int32)ControlsManager.GetIsKeyboardKeyDown((RsKeyCodes)key) | ControlsManager.GetIsKeyboardKeyJustDown((RsKeyCodes)key) << 1;
		if(key <= rsMOUSEX2BUTTON)
			answer |= ControlsManager.GetIsMouseButtonDown((RsKeyCodes)key) << 2 | ControlsManager.GetIsMouseButtonUp((RsKeyCodes)key) << 3;
		gAnswers = (gAnswers ^ (uint64)(answer + key*16)) * 1099511628211ULL;
	}
}

static void
GenMenuKeysFrame(CControllerState &pad, CMouseControllerState &mouse)
{
	CMenuManager &menu = FrontEndMenuManager;
	gKeys.Clear();
	int32 frame = gFrame - gScenarioFrame - 20;
	if(frame < 0)
		return;
	if(!menu.m_bMenuActive){
		if(frame % 10 == 0)
			menu.RequestFrontEndStartUp();
		return;
	}
	int32 t = frame % 12, i = frame / 12;
	bool button;
	if(t == 0){
		OpenTourPage(MENUPAGE_KEYBOARD_CONTROLS);
		menu.m_nSelectedListRow = i % 25;
		menu.m_nFirstVisibleRowOnList = 0;
	}else if(t == 2)
		pad.Cross = 255;
	else if(t == 6){
		int32 key = WalkKey(i, button);
		HoldKey(key, button, mouse);
	}
}

static void
GenKeyWalkFrame(CMouseControllerState &mouse)
{
	gKeys.Clear();
	int32 frame = gFrame - gScenarioFrame - 1;
	if(frame < 0)
		return;
	if(FrontEndMenuManager.m_bMenuActive){ // Esc opened it
		if(frame % 8 == 0)
			FrontEndMenuManager.RequestFrontEndShutDown();
		return;
	}
	int32 t = frame % 8, i = frame / 8;
	bool button;
	int32 key = WalkKey(i, button);
	int32 action = i * 7 % MAX_CONTROLLERACTIONS;
	if(action == TAKE_SCREEN_SHOT)
		action = PED_FIREWEAPON; // no pictures on the disk
	if(t == 0)
		ControlsManager.SetControllerKeyAssociatedWithAction((e_ControllerAction)action, key,
			button ? MOUSE : i & 1 ? OPTIONAL_EXTRA : KEYBOARD);
	else if(t < 7)
		HoldKey(key, button, mouse);
}

// "cheats": types the cheats of the PC version,
// one every 40 frames, the harmless ones first.
static bool gCheats;

static void
TypeCheats(void)
{
	static const char *const aCheats[] = {
		"GUNSGUNSGUNS", "IFIWEREARICHMAN", "GESUNDHEIT", "MOREPOLICEPLEASE", "NOPOLICEPLEASE", "TORTOISE",
		"TURTOISE", "SKINCANCERFORME", "ILIKESCOTLAND", "ILOVESCOTLAND", "PEASOUP", "MADWEATHER", "BOOOOORING", "TIMEFLIESWHENYOU",
		"CORNERSLIKEMAD", "ANICESETOFWHEELS", "CHITTYCHITTYBB", "ILIKEDRESSINGUP", "ITSALLGOINGMAAAD", "NOBODYLIKESME",
		"WEAPONSFORALL", "NASTYLIMBSCHEAT", "KANGAROO", "IWANTTOMASTERDODO", "CARSAREHELI", "GIVEUSATANK", "BANGBANGBANG"
	};
	int32 t = gFrame - gScenarioFrame;
	const char *cheat = aCheats[t / 40 % ARRAY_SIZE(aCheats)];
	if(t % 40 < (int32)strlen(cheat))
		CPad::GetPad(0)->AddToPCCheatString(cheat[t % 40]);
}

// The camera reads the right stick beyond 85 of 128: 0 for the middle third, else beyond it.
static int16
FarOut(int16 stick)
{
	if(Abs(stick) < 22)
		return 0;
	return stick > 0 ? 86 + stick / 4 : -86 + stick / 4;
}

// "views": looks behind from eight directions, with the camera behind and in front of the player, and
// then gives the camera to a script and back, as POINT_CAMERA_AT_... and RESTORE_CAMERA do.
enum { VIEW_LOOKS = 16, VIEW_LOOK_FRAMES = 30, VIEW_SCRIPTS = 8, VIEW_SCRIPT_FRAMES = 60,
	VIEW_CYCLE = VIEW_LOOKS*VIEW_LOOK_FRAMES + VIEW_SCRIPTS*VIEW_SCRIPT_FRAMES };
static bool gViews;

static int32
ViewFrame(void)
{
	return gFrame - gScenarioFrame - 1;
}

static void
HoldLookBehind(CControllerState &pad, CMouseControllerState &mouse)
{
	int32 frame = ViewFrame() % VIEW_CYCLE;
	if(!gViews || frame < 0 || frame >= VIEW_LOOKS*VIEW_LOOK_FRAMES)
		return;
	pad.Clear();
	mouse.Clear();
	if(frame % VIEW_LOOK_FRAMES < 8)
		return;
	pad.LeftShoulder2 = 255; // in a car
	pad.RightShoulder2 = 255;
	pad.RightShock = 255; // on foot
}

// "ambulance": when the first story mission lets go of the player, it is ended and the player put into
// an ambulance, where the button starts the ambulance mission of the story script. The ambulance is
// then put beside every patient and at the hospital in turn.
enum { AMBULANCE_WAIT = 150, AMBULANCE_DRIVE = 40 };
static bool gAmbulance, gAskForCall, gOnCall;
static int32 gCallAge;

static void
HoldAmbulance(CControllerState &pad, CMouseControllerState &mouse)
{
	if(!gAskForCall && !gOnCall)
		return;
	pad.RightShock = 0; // starts the mission, and ends it
	pad.Triangle = 0; // gets out
	if(gOnCall && gCallAge >= AMBULANCE_WAIT)
		return;
	pad.Clear();
	mouse.Clear();
	pad.RightShoulder1 = 255; // handbrake
	if(gAskForCall && gFrame % 30 < 5)
		pad.RightShock = 255;
}

// "rolldoor": 40 frames of every 120 the driver's door stands open while nobody touches the controls,
// so the driver pulls it shut. "adrenaline": the player with bare hands and adrenaline hits a ped.
// With "brawl" the player only watches.
enum { ROLL_CYCLE = 120, ROLL_WAIT = 40, STRIKE_CYCLE = 100 };
static bool gRollDoor, gStrikes;

// see UpdatePill
enum { PILL_WALK, PILL_RUN, PILL_SPRINT, PILL_BAT, PILL_PARTS, PILL_CYCLE = 200 };

static void
HoldForDoorOrStrike(CControllerState &pad, CMouseControllerState &mouse)
{
	bool waits = gRollDoor && gFrame % ROLL_CYCLE < ROLL_WAIT;
	if(!waits && !gStrikes && !gBrawl)
		return;
	pad.Clear();
	mouse.Clear();
	if(gStrikes)
		pad.Circle = gFrame % 20 < 3 ? 255 : 0;
}

static void
HoldForPill(CControllerState &pad, CMouseControllerState &mouse)
{
	int32 frame = ViewFrame(), part = frame / PILL_CYCLE % PILL_PARTS;
	if(!gPill || frame < 0)
		return;
	pad.Clear();
	mouse.Clear();
	if(part == PILL_BAT)
		return;
	pad.LeftStickX = frame / PILL_CYCLE % 3 * 30 - 30;
	pad.LeftStickY = part == PILL_WALK ? -40 : -128;
	if(part == PILL_SPRINT)
		pad.Cross = 255;
}

static void
GenFrame(CControllerState &pad, CMouseControllerState &mouse)
{
	pad.Clear();
	mouse.Clear();
	if(gIdle || gScene)
		return;
	if(gMenuMode){
		GenMenuFrame(pad);
		return;
	}
	if(gMenuKeys){
		GenMenuKeysFrame(pad, mouse);
		return;
	}
	if(gKeyWalk){
		GenKeyWalkFrame(mouse);
		return;
	}
	if(gTour){
		GenTourFrame(pad, mouse);
		return;
	}
	if(gMenuRare){
		GenRareFrame(pad);
		return;
	}

	if(gGen.remaining <= 0)
		GenNewSegment();
	gGen.remaining--;
	bool tap = gGen.age < 2;
	gGen.age++;

	switch(gGen.action){
	case ACT_IDLE:
		break;
	case ACT_MOVE:
		pad.LeftStickX = gGen.stickX;
		pad.LeftStickY = gGen.stickY;
		break;
	case ACT_SPRINT:
		pad.LeftStickX = gGen.stickX / 4;
		pad.LeftStickY = -128;
		pad.Cross = 255;
		break;
	case ACT_CAMERA:
		mouse.x = gGen.mouseX;
		mouse.y = gGen.mouseY;
		break;
	case ACT_ENTER_EXIT:
		if(tap)
			pad.Triangle = 255;
		break;
	case ACT_FIRE:
		pad.LeftStickX = gGen.stickX / 2;
		pad.Circle = 255;
		mouse.LMB = true;
		break;
	case ACT_JUMP_BRAKE:
		pad.LeftStickY = gGen.stickY;
		pad.Square = tap ? 255 : 0;
		break;
	case ACT_TARGET:
		pad.RightShoulder1 = 255;
		pad.Circle = (gGen.age & 8) ? 255 : 0;
		break;
	case ACT_REVERSE:
		pad.LeftStickX = gGen.stickX;
		pad.LeftStickY = 128;
		pad.Square = 255;
		break;
	case ACT_WEAPON:
		if(tap)
			mouse.WHEELUP = true;
		break;
	case ACT_CAMERA_MODE:
		pad.LeftStickX = gGen.stickX;
		pad.LeftStickY = gGen.stickY;
		if(tap)
			pad.Select = 255;
		break;
	case ACT_LOOK:
		// the stick value picks the variant, so it stays fixed for the whole segment
		pad.LeftStickY = gGen.stickY;
		if(gGen.stickX < -64)
			pad.LeftShoulder2 = 255;
		else if(gGen.stickX < 0)
			pad.RightShoulder2 = 255;
		else if(gGen.stickX < 64){
			pad.LeftShoulder2 = 255;
			pad.RightShoulder2 = 255;
		}else
			pad.LeftShock = 255;
		break;
	case ACT_LOOK_BEHIND:
		pad.LeftStickX = gGen.stickX / 2;
		pad.LeftStickY = gGen.stickY;
		pad.RightShock = 255;
		break;
	case ACT_AIM:
		pad.RightShoulder1 = gGen.age % 48 < 44 ? 255 : 0; // the game looks for a target when it is pressed
		pad.LeftShoulder2 = gGen.age % 48 == 20 ? 255 : 0; // next target to the left, right
		pad.RightShoulder2 = gGen.age % 48 == 36 ? 255 : 0;
		mouse.x = gGen.mouseX / 2.0f;
		mouse.y = gGen.mouseY;
		pad.Square = (gGen.age / 16) % 4 == 1 ? 255 : 0; // zoom in
		pad.Cross = (gGen.age / 16) % 4 == 3 ? 255 : 0; // zoom out
		pad.Circle = (gGen.age & 31) == 30 ? 255 : 0;
		break;
	case ACT_STICK:
		pad.RightStickX = FarOut(gGen.stickX);
		pad.RightStickY = FarOut(gGen.stickY + 64);
		break;
	case ACT_DRIVEBY:
		pad.LeftStickX = gGen.stickX / 4;
		pad.Cross = 255;
		if((gGen.age / 25 + (gGen.stickX < 0)) & 1)
			pad.LeftShoulder2 = 255;
		else
			pad.RightShoulder2 = 255;
		pad.Circle = gGen.age % 25 > 4 ? 255 : 0;
		break;
	}
	HoldLookBehind(pad, mouse);
	HoldAmbulance(pad, mouse);
	HoldForDoorOrStrike(pad, mouse);
	HoldForPill(pad, mouse);
}

// ---------------------------------------------------------------------------
// Scenarios: built from the same calls the debug menu (re3.cpp) and the
// WARP_PLAYER_INTO_CAR / GIVE_WEAPON_TO_PLAYER script commands use.
// ---------------------------------------------------------------------------

static bool
ScenarioTeleport(CVector target)
{
	// snap to the nearest car path node so the player lands on a road
	int32 node = ThePaths.FindNodeClosestToCoors(target, 0, 400.0f, false, false);
	if(node >= 0)
		target = ThePaths.m_pathNodes[node].GetPosition();
	CEntity *ent = FindPlayerEntity();
	if(ent == nil)
		return false;
	CGame::currLevel = CTheZones::GetLevelFromPosition(&target);
	CCollision::SortOutCollisionAfterLoad();
	CStreaming::LoadScene(target);
	target.z = CWorld::FindGroundZForCoord(target.x, target.y) + ent->GetDistanceFromCentreOfMassToBaseOfModel();
	ent->Teleport(target);
	CStreaming::LoadScene(target);
	return true;
}

static bool
ScenarioCar(const char *name)
{
	int id;
	if(CModelInfo::GetModelInfo(name, &id) == nil)
		return false;
	CStreaming::RequestModel(id, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if(!CStreaming::HasModelLoaded(id))
		return false;
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle)
		return false;
	CVector pos = player->GetPosition();
	CVehicle *v;
	if(CModelInfo::IsBoatModel(id)){
		v = new CBoat(id, MISSION_VEHICLE);
	}else{
		int32 node = ThePaths.FindNodeClosestToCoors(pos, 0, 100.0f, false, false);
		if(node >= 0)
			pos = ThePaths.m_pathNodes[node].GetPosition();
		v = new CAutomobile(id, MISSION_VEHICLE);
	}
	v->SetPosition(pos + CVector(0.0f, 0.0f, 2.0f));
	v->SetOrientation(0.0f, 0.0f, 0.0f);
	v->SetStatus(STATUS_ABANDONED);
	v->m_nDoorLock = CARLOCK_UNLOCKED;
	v->bHasBeenOwnedByPlayer = true;
	CWorld::Add(v);
	player->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, v);
	player->WarpPedIntoCar(v);
	return true;
}

// Rings around origin, out to 400 m: the first spot where the sea is at least 3 m deep.
static bool
FindDeepWater(const CVector &origin, CVector &spot)
{
	float level = 0.0f;
	for(float r = 10.0f; r <= 400.0f; r += 10.0f)
		for(int32 a = 0; a < 32; a++){
			float angle = a * (TWOPI / 32.0f);
			CVector p = origin + CVector(r * Cos(angle), r * Sin(angle), 0.0f);
			if(CWaterLevel::GetWaterLevelNoWaves(p.x, p.y, p.z, &level) &&
			   CWorld::FindGroundZForCoord(p.x, p.y) < level - 3.0f){
				spot = CVector(p.x, p.y, level);
				return true;
			}
		}
	return false;
}

// Puts the player's car into deep water nearby (buoyancy, sinking, getting out).
static bool
ScenarioInWater(void)
{
	CVehicle *veh = FindPlayerVehicle();
	CVector spot;
	if(veh == nil || !FindDeepWater(veh->GetPosition(), spot))
		return false;
	CStreaming::LoadScene(spot);
	veh->Teleport(spot + CVector(0.0f, 0.0f, 1.0f));
	return true;
}

// Turns the player's car upside down where it stands (flipped-car damage and recovery).
static bool
ScenarioFlip(void)
{
	CVehicle *veh = FindPlayerVehicle();
	if(veh == nil)
		return false;
	CVector pos = veh->GetPosition() + CVector(0.0f, 0.0f, 1.5f);
	veh->SetOrientation(0.0f, PI, 0.0f); // rolled 180 degrees about the forward axis
	veh->SetPosition(pos);
	veh->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	veh->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	return true;
}

// Selects a weapon the player owns, as the SET_CURRENT_PLAYER_WEAPON script command does.
static bool
ScenarioWeapon(const char *name)
{
	static const struct { const char *name; eWeaponType type; } names[] = {
		{ "bat", WEAPONTYPE_BASEBALLBAT }, { "pistol", WEAPONTYPE_COLT45 }, { "uzi", WEAPONTYPE_UZI },
		{ "shotgun", WEAPONTYPE_SHOTGUN }, { "ak47", WEAPONTYPE_AK47 }, { "m16", WEAPONTYPE_M16 },
		{ "sniper", WEAPONTYPE_SNIPERRIFLE }, { "rocket", WEAPONTYPE_ROCKETLAUNCHER },
		{ "flame", WEAPONTYPE_FLAMETHROWER }, { "molotov", WEAPONTYPE_MOLOTOV }, { "grenade", WEAPONTYPE_GRENADE }
	};
	CPlayerPed *player = FindPlayerPed();
	if(player == nil)
		return false;
	for(int32 n = 0; n < ARRAY_SIZE(names); n++){
		if(strcmp(name, names[n].name) != 0)
			continue;
		for(int32 i = 0; i < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; i++)
			if(player->m_weapons[i].m_eWeaponType == names[n].type){
				player->m_nSelectedWepSlot = i;
				return true;
			}
		return false; // not owned: put "armed" first
	}
	return false;
}

// Boats need water: move the player to deep water nearby and start them in the boat.
static bool
ScenarioBoat(const char *name)
{
	int id;
	if(CModelInfo::GetModelInfo(name, &id) == nil || !CModelInfo::IsBoatModel(id))
		return false;
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle)
		return false;
	CVector spot;
	if(!FindDeepWater(player->GetPosition(), spot))
		return false;
	CStreaming::RequestModel(id, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if(!CStreaming::HasModelLoaded(id))
		return false;
	player->Teleport(spot + CVector(0.0f, 0.0f, 2.0f));
	CStreaming::LoadScene(spot);
	CVehicle *v = new CBoat(id, MISSION_VEHICLE);
	v->SetPosition(spot + CVector(0.0f, 0.0f, 1.0f));
	v->SetOrientation(0.0f, 0.0f, 0.0f);
	v->SetStatus(STATUS_ABANDONED);
	v->m_nDoorLock = CARLOCK_UNLOCKED;
	v->bHasBeenOwnedByPlayer = true;
	CWorld::Add(v);
	player->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, v);
	player->WarpPedIntoCar(v);
	return true;
}

static void
ScenarioArm(void)
{
	static const eWeaponType weapons[] = {
		WEAPONTYPE_BASEBALLBAT, WEAPONTYPE_COLT45, WEAPONTYPE_UZI, WEAPONTYPE_SHOTGUN,
		WEAPONTYPE_AK47, WEAPONTYPE_M16, WEAPONTYPE_SNIPERRIFLE, WEAPONTYPE_ROCKETLAUNCHER,
		WEAPONTYPE_FLAMETHROWER, WEAPONTYPE_MOLOTOV, WEAPONTYPE_GRENADE
	};
	CPlayerPed *player = FindPlayerPed();
	if(player == nil)
		return;
	for(int32 i = 0; i < ARRAY_SIZE(weapons); i++){
		int32 model = CWeaponInfo::GetWeaponInfo(weapons[i])->m_nModelId;
		if(model >= 0)
			CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
	}
	CStreaming::LoadAllRequestedModels(false);
	for(int32 i = 0; i < ARRAY_SIZE(weapons); i++)
		player->m_nSelectedWepSlot = player->GiveWeapon(weapons[i], 500);
}

// "remote": the player steers a remote-controlled car, as the script command
// GIVE_REMOTE_CONTROLLED_CAR_TO_PLAYER does. The fire button blows it up, so another one is
// given gRemoteGap frames after the last is gone. "remote=back" also takes it back,
// undamaged, every gRemoteBack frames.
static bool gRemote;
static int32 gRemoteBack;
static int32 gRemoteGap = 100;
static int32 gRemoteSince; // the frame in which the present state began
static bool gRemoteOn;

static bool
GiveRemoteCar(void)
{
	CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	if(FindPlayerPed() == nil || info.m_WBState != WBSTATE_PLAYING || info.IsPlayerInRemoteMode())
		return false;
	CStreaming::RequestModel(MI_RCBANDIT, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if(!CStreaming::HasModelLoaded(MI_RCBANDIT))
		return false;
	CVector pos = FindPlayerPed()->GetPosition();
	int32 node = ThePaths.FindNodeClosestToCoors(pos, 0, 100.0f, false, false);
	if(node >= 0)
		pos = ThePaths.m_pathNodes[node].GetPosition();
	CRemote::GivePlayerRemoteControlledCar(pos.x, pos.y, pos.z, 0.0f, MI_RCBANDIT);
	return true;
}

static void
UpdateRemote(void)
{
	bool on = CWorld::Players[CWorld::PlayerInFocus].IsPlayerInRemoteMode();
	if(on != gRemoteOn){
		gRemoteOn = on;
		gRemoteSince = gFrame;
		return;
	}
	if(!on && gFrame - gRemoteSince >= gRemoteGap)
		GiveRemoteCar();
	else if(on && gRemoteBack > 0 && gFrame - gRemoteSince == gRemoteBack){
		CVehicle *car = CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle;
		if(car && !car->bRemoveFromWorld && !CWorld::Players[CWorld::PlayerInFocus].m_bInRemoteMode)
			CRemote::TakeRemoteControlledCarFromPlayer();
	}
}

// One ped of the given kind at this place, with its model and weapons loaded.
static CPed*
SpawnPed(ePedType type, int32 model, CVector pos)
{
	CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
	if(type >= PEDTYPE_GANG1 && type <= PEDTYPE_GANG9){
		CGangInfo *gang = CGangs::GetGangInfo(type - PEDTYPE_GANG1);
		int32 weapons[] = { gang->m_Weapon1, gang->m_Weapon2 };
		for(int32 i = 0; i < ARRAY_SIZE(weapons); i++){
			int32 weaponModel = CWeaponInfo::GetWeaponInfo((eWeaponType)weapons[i])->m_nModelId;
			if(weaponModel >= 0)
				CStreaming::RequestModel(weaponModel, STREAMFLAGS_DONT_REMOVE);
		}
	}
	CStreaming::LoadAllRequestedModels(false);
	if(!CStreaming::HasModelLoaded(model) || CPools::GetPedPool()->GetNoOfUsedSpaces() > CPools::GetPedPool()->GetSize() - 10)
		return nil;
	bool found;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &found);
	if(!found)
		return nil;
	pos.z = ground + 1.0f;
	if(!CPedPlacement::IsPositionClearForPed(&pos))
		return nil;
	return CPopulation::AddPed(type, type == PEDTYPE_COP ? COP_STREET : model, pos);
}

// A place at this distance and angle (radians) from where the ped looks.
static CVector
PlaceAround(CPed *ped, float dist, float angle)
{
	const CVector &fwd = ped->GetForward();
	return ped->GetPosition() + CVector(dist*(fwd.x*Cos(angle) - fwd.y*Sin(angle)), dist*(fwd.x*Sin(angle) + fwd.y*Cos(angle)), 0.0f);
}

// "peds": every 200 frames, and with "input=aim" also when aiming begins, three peds of
// different kinds in front of the player on foot.
static bool gPeds;

static void
AddPedsInFront(void)
{
	static const struct { ePedType type; int32 model; } kinds[] = {
		{ PEDTYPE_CIVMALE, MI_MALE01 }, { PEDTYPE_GANG1, MI_GANG01 }, { PEDTYPE_COP, MI_COP },
		{ PEDTYPE_CRIMINAL, MI_CRIMINAL01 }, { PEDTYPE_EMERGENCY, MI_MEDIC }
	};
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle)
		return;
	for(int32 i = 0; i < 3; i++){
		int32 k = (gFrame / 100 + i) % ARRAY_SIZE(kinds);
		CPed *ped = SpawnPed(kinds[k].type, kinds[k].model, PlaceAround(player, 5.0f + i, (i - 1)*0.5f));
		if(ped && kinds[k].type == PEDTYPE_CIVMALE)
			ped->bRichFromMugging = true;
	}
}

// "followers": the player leads three gang peds. "gang": a gang ped leads three others and
// gets another objective every 250 frames. Missing ones are replaced.
static bool gFollowers, gGang;
static CPed *gGroup[4]; // 0 is the gang's leader

static void
UpdateGroup(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || gFrame % 50 != 0)
		return;
	CPed *leader = player;
	if(gGang){
		if(gGroup[0] == nil && !player->bInVehicle){
			gGroup[0] = SpawnPed(PEDTYPE_GANG1, MI_GANG01, PlaceAround(player, 8.0f, 0.0f));
			if(gGroup[0])
				gGroup[0]->RegisterReference((CEntity**)&gGroup[0]);
		}
		leader = gGroup[0];
		if(leader == nil)
			return;
	}
	for(int32 i = 1; i < 4; i++){
		if(gGroup[i] && gGroup[i]->m_leader == leader || leader->bInVehicle || leader->DyingOrDead())
			continue;
		CPed *ped = SpawnPed(PEDTYPE_GANG1, MI_GANG01, PlaceAround(leader, 3.0f, PI + (i - 2)*0.7f));
		if(ped == nil)
			continue;
		gGroup[i] = ped;
		ped->RegisterReference((CEntity**)&gGroup[i]);
		ped->SetObjective(OBJECTIVE_SET_LEADER, leader);
	}
	if(!gGang || gFrame % 250 != 0 || !leader->IsPedInControl() && !leader->bInVehicle)
		return;
	CVehicle *car = nil;
	float best = 30.0f;
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *veh = pool->GetSlot(i);
		if(veh == nil || !veh->IsCar() || veh->GetStatus() == STATUS_WRECKED)
			continue;
		float dist = (veh->GetPosition() - leader->GetPosition()).Magnitude();
		if(dist < best){
			best = dist;
			car = veh;
		}
	}
	switch(gFrame / 250 % 8){
	case 0: leader->SetObjective(OBJECTIVE_WAIT_ON_FOOT); break;
	case 1: leader->SetObjective(OBJECTIVE_GUARD_SPOT, leader->GetPosition()); break;
	case 2: leader->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, player); break;
	case 3: if(car) leader->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, car); break;
	case 4: if(leader->bInVehicle) leader->SetObjective(OBJECTIVE_LEAVE_CAR, leader->m_pMyVehicle); break;
	case 5: leader->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, player); break;
	case 6: leader->SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE); break;
	case 7: leader->SetObjective(OBJECTIVE_HAIL_TAXI); break;
	}
}

// "train": brings the player to a train that stands in a station, lets him get in when its
// doors are open, and out again at the next stop.
static bool gTrain;
static bool gTrainMoved;
static int32 gTrainSince;

static CTrain*
FindStandingTrain(float maxDist)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *veh = pool->GetSlot(i);
		if(veh == nil || !veh->IsTrain() || veh->GetStatus() != STATUS_TRAIN_NOT_MOVING)
			continue;
		if((veh->GetPosition() - FindPlayerCoors()).Magnitude() < maxDist)
			return (CTrain*)veh;
	}
	return nil;
}

static void
UpdateTrain(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->DyingOrDead())
		return;
	if(player->bInVehicle){
		CVehicle *veh = player->m_pMyVehicle;
		if(!veh->IsTrain())
			return;
		gTrainSince = gFrame;
		if(veh->GetStatus() == STATUS_TRAIN_MOVING)
			gTrainMoved = true;
		else if(gTrainMoved && ((CTrain*)veh)->Doors[0].IsFullyOpen() && player->m_objective != OBJECTIVE_LEAVE_CAR)
			player->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
		return;
	}
	if(!player->IsPedInControl() || gFrame - gTrainSince < 100)
		return;
	CTrain *train = FindStandingTrain(30.0f);
	bool isNear = train != nil;
	if(!isNear)
		train = FindStandingTrain(100000.0f);
	if(train == nil)
		return;
	CVector door;
	if(isNear){
		if(!train->Doors[0].IsFullyOpen())
			return;
	}else{
		CGame::currLevel = CTheZones::GetLevelFromPosition(&train->GetPosition());
		CCollision::SortOutCollisionAfterLoad();
		CStreaming::LoadScene(train->GetPosition());
	}
	player->GetNearestTrainDoor(train, door);
	door.z += 0.5f;
	player->Teleport(door);
	gTrainSince = gFrame - (isNear ? 0 : 80); // look again soon after the first move
	if(isNear){
		gTrainMoved = false;
		player->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, train);
	}
}

// "acts=crime|walk|car": every 150 frames a new ped near the player gets the next objective of
// the list, as the SET_CHAR_OBJ_... script commands give them.
static const eObjective aCrimeActs[] = { OBJECTIVE_STEAL_ANY_CAR, OBJECTIVE_MUG_CHAR };
static const eObjective aWalkActs[] = {
	OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, OBJECTIVE_GUARD_SPOT, OBJECTIVE_GOTO_AREA_ON_FOOT,
	OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, OBJECTIVE_RUN_TO_AREA,
	OBJECTIVE_KILL_CHAR_ANY_MEANS, OBJECTIVE_GOTO_AREA_ANY_MEANS, OBJECTIVE_FOLLOW_ROUTE,
	OBJECTIVE_GUARD_ATTACK
};
static const eObjective aCarActs[] = {
	OBJECTIVE_ENTER_CAR_AS_DRIVER, OBJECTIVE_ENTER_CAR_AS_PASSENGER, OBJECTIVE_HAIL_TAXI,
	OBJECTIVE_BUY_ICE_CREAM, OBJECTIVE_SOLICIT_VEHICLE, OBJECTIVE_DESTROY_CAR, OBJECTIVE_FLEE_CAR
}; // not OBJECTIVE_CATCH_TRAIN: it reads m_pedInObjective, which is nil
static const eObjective *gActs;
static int32 gNumActs;
static int32 gActNo;

// A parked car that belongs to nobody, on the road next to this place.
static CVehicle*
SpawnParkedCar(int32 model, CVector pos)
{
	CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if(!CStreaming::HasModelLoaded(model) || CPools::GetVehiclePool()->GetNoOfUsedSpaces() > CPools::GetVehiclePool()->GetSize() - 10)
		return nil;
	bool found;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &found);
	if(!found)
		return nil;
	pos.z = ground + 1.0f;
	int16 colliding;
	CWorld::FindObjectsKindaColliding(pos, 3.0f, true, &colliding, 2, nil, false, true, true, false, false);
	if(colliding > 0)
		return nil;
	CVehicle *car = new CAutomobile(model, RANDOM_VEHICLE);
	car->SetPosition(pos);
	car->SetOrientation(0.0f, 0.0f, 0.0f);
	car->SetStatus(STATUS_ABANDONED);
	car->m_nDoorLock = CARLOCK_UNLOCKED;
	CWorld::Add(car);
	return car;
}

// "hud": everything that scripts put on the screen and on the radar: markers for a person, a car, an
// object, places and shops, near, beyond the edge, above and below, in all colours; messages of all
// kinds, the pager, a timer and a counter as number and bar, car names, texts and rectangles of the
// intro, low health and armour. One step every 50 frames.
static bool gHud;
static int32 gBlips[NUMRADARBLIPS], gNumBlips;
enum { HUD_STEP = 50 };
// The last two script variables: the game asserts that timers and counters are among these.
#define HUD_TIMER ((CTheScripts::GetSizeOfVariableSpace() & ~3) - 8)
#define HUD_COUNTER ((CTheScripts::GetSizeOfVariableSpace() & ~3) - 4)

// A text that stays where it is: messages keep the pointer.
static wchar*
HudText(int32 i)
{
	static const char *const texts[] = {
		"A plain message", "Message with numbers ~1~ and ~1~ and ~1~", "Message with ~a~ inside",
		"~r~Red ~g~green ~b~blue ~y~yellow ~p~purple ~l~black ~h~bright ~w~white", "Press ~k~~PED_FIREWEAPON~ to fire, ~k~~VEHICLE_HORN~ to sound the horn",
		"A long message that needs more than one line on the screen because it goes on and on with many words until it ends here",
		"MISSION PASSED! $~1~", "WASTED!", "Pager message: come and see me, there is work for you", "Pager says ~1~ of ~1~",
		"SECOND NAME", "FIRST NAME", "the string", "Line one~n~line two", "ODD JOB ~1~", "Help for the player: look here"
	};
	static wchar wide[ARRAY_SIZE(texts)][256];
	if(wide[i][0] == 0)
		AsciiToUnicode(texts[i], wide[i]);
	return wide[i];
}

static void
AddBlip(int32 blip, int32 k)
{
	if(blip == -1 || gNumBlips == ARRAY_SIZE(gBlips))
		return;
	CRadar::ChangeBlipScale(blip, 1 + k % 4);
	CRadar::ChangeBlipBrightness(blip, k / 2 % 2);
	gBlips[gNumBlips++] = blip;
}

static void
SetBlips(int32 round)
{
	CPlayerPed *player = FindPlayerPed();
	for(int32 i = 0; i < gNumBlips; i++)
		CRadar::ClearBlip(gBlips[i]);
	gNumBlips = 0;
	eBlipDisplay both = round % 3 == 0 ? BLIP_DISPLAY_BOTH : round % 3 == 1 ? BLIP_DISPLAY_BLIP_ONLY : BLIP_DISPLAY_MARKER_ONLY;
	CPed *ped = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 8.0f, 0.4f));
	if(ped){
		ped->CharCreatedBy = MISSION_CHAR; // stays
		AddBlip(CRadar::SetEntityBlip(BLIP_CHAR, CPools::GetPedPool()->GetIndex(ped), round % 7, both), round);
	}
	CVehicle *car = SpawnParkedCar(MI_IDAHO, PlaceAround(player, 14.0f, -0.5f));
	if(car){
		car->VehicleCreatedBy = MISSION_VEHICLE;
		AddBlip(CRadar::SetEntityBlip(BLIP_CAR, CPools::GetVehiclePool()->GetIndex(car), (round + 1) % 7, both), round + 1);
	}
	for(int32 i = 0; i < CPools::GetObjectPool()->GetSize(); i++){
		CObject *object = CPools::GetObjectPool()->GetSlot(i);
		if(object){
			AddBlip(CRadar::SetEntityBlip(BLIP_OBJECT, CPools::GetObjectPool()->GetIndex(object), (round + 2) % 7, both), round + 2);
			break;
		}
	}
	const float dist[] = { 15.0f, 60.0f, 400.0f };
	for(int32 i = 0; i < 9; i++){
		CVector pos = PlaceAround(player, dist[i % 3], i*0.7f) + CVector(0.0f, 0.0f, (i / 3 - 1)*20.0f);
		int32 blip = CRadar::SetCoordBlip(i % 2 ? BLIP_COORD : BLIP_CONTACT_POINT, pos, i == 8 ? 0x80FF40FF : i % 7, both);
		AddBlip(blip, i);
		if(i % 3 == round % 3) // shops and the people who give missions
			CRadar::SetBlipSprite(blip, 1 + (round*3 + i) % (RADAR_SPRITE_WEAPON));
		if(blip != -1 && i == 4)
			CRadar::ChangeBlipColour(blip, (round + 3) % 7);
	}
}

static void
NextHud(void)
{
	int32 t = gFrame - gScenarioFrame - 1, step = t / HUD_STEP;
	CPlayerPed *player = FindPlayerPed();
	if(t < 0 || player == nil)
		return;
	// a name again and again, as CCurrentVehicle does, and the lines and rectangles of the intro
	if(step % 6 < 4)
		CHud::SetVehicleName(HudText(step % 6 < 2 ? 11 : 10));
	if(step % 5 == 1 || step % 5 == 2){
		for(int32 i = 0; i < 2; i++){
			intro_text_line &line = CTheScripts::IntroTextLines[i];
			line.m_fScaleX = 0.5f;
			line.m_fScaleY = 1.0f;
			line.m_fWrapX = 600.0f; // a text that starts beyond its edge never ends
			line.m_bTextBeforeFade = (step + i) % 2 == 0;
			line.m_bJustify = step % 3 == 0;
			line.m_bRightJustify = step % 3 == 1;
			line.m_bCentered = step % 3 == 2;
			line.m_bBackground = step % 2 == 0;
			line.m_bBackgroundOnly = step % 4 == 0;
			line.m_bTextProportional = step % 4 != 1;
			line.m_sBackgroundColor = CRGBA(20, 40, 60, 128);
			line.m_nFont = step % 3;
			line.m_fAtX = 200.0f;
			line.m_fAtY = 100.0f + 100.0f*i;
			CMessages::WideStringCopy(line.m_Text, HudText(i ? 13 : 5), 200);
			intro_script_rectangle &rect = CTheScripts::IntroRectangles[i];
			rect.m_bIsUsed = true;
			rect.m_bBeforeFade = (step + i) % 2 == 0;
			rect.m_nTextureId = -1;
			rect.m_sRect = CRect(50.0f + 60*i, 90.0f, 100.0f + 60*i, 50.0f);
			rect.m_sColor = CRGBA(200, 100, 50, 200);
		}
	}
	if(t % HUD_STEP != 0)
		return;
	if(step % 6 == 0)
		SetBlips(step / 6);
	CHud::m_ItemToFlash = step % 10;
	player->m_fHealth = step % 4 == 3 ? 7.0f : 90.0f;
	player->m_fArmour = step % 3 == 0 ? 0.0f : 55.0f;
	int32 &timer = *(int32*)&CTheScripts::ScriptSpace[HUD_TIMER];
	int32 &counter = *(int32*)&CTheScripts::ScriptSpace[HUD_COUNTER];
	counter = step * 7 % 120;
	static char name[] = "KILLS", none[] = "";
	uint16 flag = step % 3;
	switch(step % 24){
	case 0:
		CMessages::AddMessage(HudText(0), 1000, flag);
		CMessages::AddMessage(HudText(3), 1000, flag);
		timer = 4000;
		CUserDisplay::OnscnTimer.AddClock(HUD_TIMER, step % 48 ? none : name);
		break;
	case 1:
		CMessages::AddMessageWithNumber(HudText(1), 800, flag, 1, 22, 333, -1, -1, -1);
		CMessages::AddMessageSoon(HudText(5), 900, flag);
		CMessages::AddMessageSoonWithNumber(HudText(1), 900, flag, 5, 6, 7, -1, -1, -1);
		break;
	case 2: CMessages::AddMessageJumpQWithNumber(HudText(1), 700, flag, 4, 5, 6, -1, -1, -1); break;
	case 3: CMessages::AddMessageWithString(HudText(2), 700, flag, HudText(12)); break;
	case 4:
		CMessages::AddMessageJumpQWithString(HudText(2), 700, flag, HudText(12));
		CUserDisplay::OnscnTimer.AddCounter(HUD_COUNTER, COUNTER_DISPLAY_NUMBER, name);
		break;
	case 5: CMessages::AddMessageJumpQ(HudText(4), 900, flag); break;
	case 6: CMessages::AddBigMessageWithNumber(HudText(6), 1500, 0, 5000, -1, -1, -1, -1, -1); break;
	case 7:
		CMessages::ClearThisPrint(HudText(4));
		CMessages::ClearThisPrint(HudText(0));
		CUserDisplay::OnscnTimer.ClearCounter(HUD_COUNTER);
		break;
	case 8: CMessages::AddBigMessage(HudText(7), 1200, 2); break;
	case 9:
		CUserDisplay::Pager.AddMessage(HudText(8), 120, 1, 0);
		CUserDisplay::Pager.AddMessageWithNumber(HudText(9), 3, 9, -1, -1, -1, -1, 120, 2, 0);
		CUserDisplay::OnscnTimer.AddCounter(HUD_COUNTER, COUNTER_DISPLAY_BAR, step % 48 < 24 ? name : none);
		break;
	case 10: CHud::SetHelpMessage(HudText(15), false); break;
	case 11: CHud::SetHelpMessage(HudText(4), true); break;
	case 12: CMessages::AddBigMessage(HudText(13), 1200, 1); break;
	case 13: CMessages::AddBigMessageQ(HudText(0), 500, 1); CMessages::AddBigMessageWithNumberQ(HudText(14), 500, 1, 3, -1, -1, -1, -1, -1); break;
	case 14: CMessages::AddBigMessage(HudText(14), 900, 3); break;
	case 15: CMessages::AddBigMessage(HudText(0), 900, 4); break;
	case 16: CMessages::AddBigMessageWithNumber(HudText(14), 900, 5, 12, -1, -1, -1, -1, -1); break;
	case 17: CMessages::ClearThisBigPrint(HudText(14)); CMessages::ClearThisBigPrint(HudText(0)); break;
	case 18: CUserDisplay::Pager.AddMessage(HudText(0), 60, 0, 0); break;
	case 19:
		timer = 90000;
		CUserDisplay::OnscnTimer.AddClock(HUD_TIMER, name);
		break;
	case 20: CDarkel::StartFrenzy(WEAPONTYPE_UZI, 8000, 3, -1, HudText(0), -1, -1, -1, true, false); break;
	case 21: CUserDisplay::OnscnTimer.ClearClock(HUD_TIMER); CUserDisplay::OnscnTimer.ClearCounter(HUD_COUNTER); break;
	case 22: CMessages::ClearMessages(); break;
	case 23: CDarkel::ResetOnPlayerDeath(); CMessages::ClearAllMessagesDisplayedByGame(); break;
	}
}

// "icons": a car, a person (on foot or in the car) and an object, each marked on the radar with the
// icon of a bomb shop, a save place, a spray shop and a weapon shop in turn; also with the scripts'
// debug switch on, which draws the markers in the world. And drops of rain on the screen.
static bool gIcons;
enum { ICON_STEP = 60 };

static void
SetIcons(int32 round)
{
	static const int32 aIcons[] = { RADAR_SPRITE_BOMB, RADAR_SPRITE_SAVE, RADAR_SPRITE_SPRAY, RADAR_SPRITE_WEAPON };
	static const eBlipDisplay aShown[] = { BLIP_DISPLAY_BOTH, BLIP_DISPLAY_BLIP_ONLY, BLIP_DISPLAY_MARKER_ONLY };
	CPlayerPed *player = FindPlayerPed();
	for(int32 i = 0; i < gNumBlips; i++)
		CRadar::ClearBlip(gBlips[i]);
	gNumBlips = 0;
	CTheScripts::DbgFlag = round % 2 == 1;
	eBlipDisplay shown = aShown[round / 2 % 3];
	CVehicle *car = SpawnParkedCar(MI_IDAHO, PlaceAround(player, 14.0f + round % 3 * 40.0f, -0.5f));
	if(car){
		car->VehicleCreatedBy = MISSION_VEHICLE; // stays
		AddBlip(CRadar::SetEntityBlip(BLIP_CAR, CPools::GetVehiclePool()->GetIndex(car), round % 7, shown), round);
	}
	CPed *ped = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 8.0f, 0.4f));
	if(ped){
		ped->CharCreatedBy = MISSION_CHAR;
		if(car && round % 3 == 1)
			ped->WarpPedIntoCar(car);
		AddBlip(CRadar::SetEntityBlip(BLIP_CHAR, CPools::GetPedPool()->GetIndex(ped), (round + 1) % 7, shown), round + 1);
	}
	for(int32 i = 0; i < CPools::GetObjectPool()->GetSize(); i++){
		CObject *object = CPools::GetObjectPool()->GetSlot(i);
		if(object){
			AddBlip(CRadar::SetEntityBlip(BLIP_OBJECT, CPools::GetObjectPool()->GetIndex(object), (round + 2) % 7, shown), round + 2);
			break;
		}
	}
	AddBlip(CRadar::SetCoordBlip(BLIP_COORD, PlaceAround(player, 30.0f, 1.0f), (round + 3) % 7, shown), round + 3);
	for(int32 i = 0; i < gNumBlips; i++)
		if(round % 9 != 8) // and without an icon
			CRadar::SetBlipSprite(gBlips[i], aIcons[(round + i) % ARRAY_SIZE(aIcons)]);
}

static void
NextIcons(void)
{
	int32 t = gFrame - gScenarioFrame - 1;
	if(t < 0 || FindPlayerPed() == nil)
		return;
	if(t % ICON_STEP == 0)
		SetIcons(t / ICON_STEP);
	if(t % 5 == 0)
		CParticle::AddParticle(PARTICLE_RAINDROP_2D, CVector(40.0f + t * 7 % 500, 30.0f + t * 11 % 350, 0.0f), CVector(0.0f, 0.0f, 0.0f), nil,
			0.7f, 0, t % 10 == 0 ? 0 : t % 360, 0, 200);
}

static void
AddRoute(int16 route, CVector pos)
{
	static bool added;
	if(added)
		return;
	added = true;
	for(int32 i = 0; i < 4; i++)
		CRouteNode::AddRoutePoint(route, pos + CVector(i & 1 ? 8.0f : 0.0f, i & 2 ? 8.0f : 0.0f, 0.0f));
}

static void
NextAct(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle)
		return;
	eObjective act = gActs[gActNo % gNumActs];
	bool criminal = act == OBJECTIVE_STEAL_ANY_CAR || act == OBJECTIVE_MUG_CHAR;
	CPed *ped = SpawnPed(criminal ? PEDTYPE_CRIMINAL : PEDTYPE_CIVMALE, criminal ? MI_CRIMINAL01 : MI_MALE01,
		PlaceAround(player, 6.0f, (gActNo % 3 - 1)*0.6f));
	if(ped == nil)
		return; // no room: the same one again next time
	gActNo++;
	CVector there = PlaceAround(player, 15.0f, 0.3f);
	switch(act){
	case OBJECTIVE_STEAL_ANY_CAR:
	case OBJECTIVE_HAIL_TAXI:
		SpawnParkedCar(act == OBJECTIVE_HAIL_TAXI ? MI_TAXI : MI_IDAHO, PlaceAround(player, 12.0f, -0.3f));
		ped->SetObjective(act);
		break;
	case OBJECTIVE_MUG_CHAR: {
		CPed *victim = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 10.0f, 0.0f));
		if(victim){
			ped->SetObjective(act, victim);
		}
		break;
	}
	case OBJECTIVE_GUARD_SPOT:
		ped->SetObjective(act, ped->GetPosition(), 5.0f);
		break;
	case OBJECTIVE_GOTO_AREA_ON_FOOT:
	case OBJECTIVE_RUN_TO_AREA:
	case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		ped->SetObjective(act, there, 2.0f);
		break;
	case OBJECTIVE_FOLLOW_ROUTE:
		AddRoute(1, player->GetPosition());
		ped->SetObjective(act, 1, PEDROUTE_GO_TO_START_WHEN_DONE);
		break;
	case OBJECTIVE_ENTER_CAR_AS_DRIVER:
	case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
	case OBJECTIVE_BUY_ICE_CREAM:
	case OBJECTIVE_SOLICIT_VEHICLE:
	case OBJECTIVE_DESTROY_CAR:
	case OBJECTIVE_FLEE_CAR: {
		CVehicle *car = SpawnParkedCar(act == OBJECTIVE_BUY_ICE_CREAM ? MI_MRWHOOP : MI_IDAHO, PlaceAround(player, 12.0f, 0.3f));
		if(car){
			if(act == OBJECTIVE_BUY_ICE_CREAM || act == OBJECTIVE_SOLICIT_VEHICLE)
				car->SetUpDriver();
			ped->SetObjective(act, car);
		}
		break;
	}
	default:
		ped->SetObjective(act, player);
		break;
	}
}

// "hold": the weapon chosen with "weapon=" before it stays in the hand. The buttons for looking and
// aiming also change the weapon of a player on foot.
static bool gHold;
static int32 gHoldSlot;

static void
HoldWeapon(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player && !player->bInVehicle && player->m_nSelectedWepSlot != gHoldSlot &&
	   player->GetWeapon(gHoldSlot).m_nAmmoTotal > 0)
		player->m_nSelectedWepSlot = gHoldSlot;
}

// "pad=1" to "pad=3": the buttons work as in this one of the four controller setups. Keyboard and
// mouse have only the first, "pad=0", which all other scenarios play.
static int32 gPadMode;

// "wall=left", "wall=right": every 50 frames, unless aiming, the player on foot is put where the first person
// camera has 3 m of free view ahead and something close by 35 degrees to this side only.
static float gWallSide;

static bool
IsViewClear(const CVector &from, float angle)
{
	return CWorld::GetIsLineOfSightClear(from + CVector(3.0f * Cos(angle), 3.0f * Sin(angle), -1.0f), from,
		true, true, false, true, false, true, true);
}

static void
StandBesideWall(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || player->m_fHealth <= 0.0f || gGen.action == ACT_AIM)
		return;
	for(int32 n = 0; n < 400; n++){
		CVector at = player->GetPosition() + CVector((n % 20 - 10) * 2.5f, (n / 20 - 10) * 2.5f, 0.0f);
		bool found;
		at.z = CWorld::FindGroundZFor3DCoord(at.x, at.y, at.z + 2.0f, &found) + player->GetDistanceFromCentreOfMassToBaseOfModel();
		if(!found || Abs(at.z - player->GetPosition().z) > 3.0f || CWorld::TestSphereAgainstWorld(at, 0.6f, player, true, true, false, true, false, false))
			continue;
		CVector head = at + CVector(0.0f, 0.0f, 0.7f);
		for(int32 k = 0; k < 24; k++){
			float ahead = DEGTORAD(15.0f * k), side = DEGTORAD(35.0f) * gWallSide;
			if(IsViewClear(head, ahead + side) || !IsViewClear(head, ahead - side) || !IsViewClear(head, ahead))
				continue;
			player->Teleport(at);
			player->m_fRotationCur = player->m_fRotationDest = CGeneral::LimitRadianAngle(ahead - HALFPI);
			player->SetHeading(player->m_fRotationCur);
			return;
		}
	}
}

// "chase": the player's car is seen with the chase camera that scripts and remote-controlled cars
// use, and every 300 frames it is put on another road: under a roof or bridge, on a slope, in turn.
static bool gChase;
static int32 gChaseNo;

static bool
IsRoadForChase(const CVector &pos, bool roofed)
{
	bool found, found2;
	if(roofed){
		float roof = CWorld::FindRoofZFor3DCoord(pos.x, pos.y, pos.z + 2.5f, &found);
		return found && roof - pos.z < 10.0f;
	}
	float a = CWorld::FindGroundZFor3DCoord(pos.x + 4.0f, pos.y, pos.z + 3.0f, &found);
	float b = CWorld::FindGroundZFor3DCoord(pos.x - 4.0f, pos.y, pos.z + 3.0f, &found2);
	return found && found2 && Abs(a - b) > 1.2f && Abs(a - b) < 4.0f;
}

static void
UpdateChase(void)
{
	CVehicle *veh = FindPlayerVehicle();
	if(veh == nil || !veh->IsCar())
		return;
	if(TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_BEHINDCAR)
		TheCamera.TakeControl(veh, CCam::MODE_BEHINDCAR, JUMP_CUT, CAMCONTROL_SCRIPT);
	if(gFrame % 300 != 0)
		return;
	bool roofed = gChaseNo++ % 2 == 0;
	int32 skip = gChaseNo * 7;
	for(int32 pass = 0; pass < 2; pass++)
		for(int32 i = 0; i < ThePaths.m_numCarPathNodes; i++){
			CVector pos = ThePaths.m_pathNodes[i].GetPosition();
			if(CTheZones::GetLevelFromPosition(&pos) != CGame::currLevel || !IsRoadForChase(pos, roofed) || skip-- > 0)
				continue;
			CStreaming::LoadScene(pos);
			pos.z += veh->GetDistanceFromCentreOfMassToBaseOfModel() + 0.5f;
			veh->Teleport(pos);
			veh->SetMoveSpeed(0.0f, 0.0f, 0.0f);
			veh->SetTurnSpeed(0.0f, 0.0f, 0.0f);
			return;
		}
}

// "fate": every 350 frames the player is arrested, killed or fails a critical mission, on foot and
// in a car, at each wanted level that costs another amount, with the restart points and the ways out
// that scripts set. The game does the rest: cameras, fades, money, weapons and the restart.
static bool gFate;
static int32 gFateNo;
static bool gFateDue;

enum { FATE_ARREST, FATE_DEATH, FATE_FAIL };

static const struct Fate {
	int8 what;
	bool inCar;
	int8 wanted;
	bool free;     // out of jail or hospital free, as the script commands of those names
	bool override; // OVERRIDE_NEXT_RESTART, and no fade in after it
} aFates[] = {
	{ FATE_ARREST, false, 4, false, false },
	{ FATE_DEATH, true, 0, false, true },
	{ FATE_ARREST, true, 5, false, false },
	{ FATE_FAIL, true, 0, false, false },
	{ FATE_DEATH, false, 2, true, false },
	{ FATE_ARREST, false, 1, true, true },
	{ FATE_FAIL, false, 3, false, false },
	{ FATE_ARREST, true, 6, false, false }
};

// "fate=passenger": the same in a car that somebody else drives.
static const Fate aPassengerFates[] = {
	{ FATE_DEATH, true, 0, false, false },
	{ FATE_ARREST, true, 2, false, false },
	{ FATE_FAIL, true, 0, false, false },
	{ FATE_DEATH, true, 3, true, true },
	{ FATE_ARREST, true, 5, true, false }
};

static void
HashSeats(Hasher &hs)
{
	for(int32 i = 0; i < CPools::GetVehiclePool()->GetSize(); i++){
		CVehicle *veh = CPools::GetVehiclePool()->GetSlot(i);
		if(veh == nil)
			continue;
		hs.I32(i);
		hs.I32(EntityRef(veh->pDriver));
		hs.I32(veh->m_nNumPassengers);
		for(int32 j = 0; j < veh->m_nNumMaxPassengers; j++)
			hs.I32(EntityRef(veh->pPassengers[j]));
	}
}

static void
MakePlayerPassenger(CPlayerPed *player)
{
	CVehicle *veh = player->m_pMyVehicle;
	CPed *driver = CPopulation::AddPedInCar(veh);
	if(driver == nil)
		return;
	veh->pDriver = driver;
	driver->m_pMyVehicle = veh;
	driver->m_pMyVehicle->RegisterReference((CEntity**)&driver->m_pMyVehicle);
	driver->bInVehicle = true;
	driver->SetPedState(PED_DRIVING);
	veh->AddPassenger(player);
	veh->AutoPilot.m_nCarMission = MISSION_NONE;
	veh->AutoPilot.m_nCruiseSpeed = 0;
	veh->SetStatus(STATUS_PHYSICS);
}

static void
AddRestartPoints(void)
{
	CVector pos = FindPlayerCoors();
	static const float offsets[] = { 60.0f, 150.0f, 1500.0f }; // the last one on another island
	for(int32 i = 0; i < ARRAY_SIZE(offsets); i++){
		int32 node = ThePaths.FindNodeClosestToCoors(pos - CVector(offsets[i], 0.0f, 0.0f), PATH_PED, 999999.9f);
		if(node < 0)
			continue;
		CRestart::AddPoliceRestartPoint(ThePaths.m_pathNodes[node].GetPosition(), 90.0f*i);
		CRestart::AddHospitalRestartPoint(ThePaths.m_pathNodes[node].GetPosition(), 45.0f*i);
	}
}

static bool
ArrestPlayerNow(CPlayerPed *player)
{
	for(int32 i = 0; i < 24; i++){
		float dist = (player->bInVehicle ? 4.0f : 2.0f) + i/6;
		CCopPed *cop = (CCopPed*)SpawnPed(PEDTYPE_COP, MI_COP, PlaceAround(player, dist, DEGTORAD(60.0f*i)));
		if(cop == nil)
			continue;
		cop->SetArrestPlayer(player);
		return player->m_nPedState == PED_ARRESTED;
	}
	return false;
}

static void
UpdateFate(void)
{
	CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	CPlayerPed *player = FindPlayerPed();
	if(gFrame % 350 == 50)
		gFateDue = true;
	if(!gFateDue || player == nil || info.m_WBState != WBSTATE_PLAYING || !player->IsPedInControl() && !player->InVehicle())
		return;

	const Fate &fate = gFatePassenger ? aPassengerFates[gFateNo % ARRAY_SIZE(aPassengerFates)] : aFates[gFateNo % ARRAY_SIZE(aFates)];
	if(fate.inCar && !player->bInVehicle){
		ScenarioCar("taxi");
		return; // and the rest in the next frame
	}
	if(gFatePassenger && player->m_pMyVehicle->pDriver == player){
		MakePlayerPassenger(player);
		return;
	}
	if(gFateNo == 0)
		AddRestartPoints();
	player->m_pWanted->SetWantedLevel(fate.wanted);
	info.m_nMoney = 5000;
	info.m_bGetOutOfJailFree = info.m_bGetOutOfHospitalFree = fate.free;
	if(fate.what == FATE_ARREST){
		if(!ArrestPlayerNow(player))
			return; // no room for the policeman: again in the next frame
	}else if(fate.what == FATE_DEATH){
		if(gFatePassenger){ // an explosion would take a passenger out of the world
			player->m_fHealth = 0.0f;
			player->SetDead();
		}else if(player->bInVehicle)
			player->m_pMyVehicle->BlowUpCar(nil);
		else
			player->InflictDamage(nil, WEAPONTYPE_FALL, 1000.0f, PEDPIECE_TORSO, 0);
	}else
		info.PlayerFailedCriticalMission();
	if(fate.override){
		CRestart::OverrideNextRestart(player->GetPosition(), 180.0f);
		CRestart::bFadeInAfterNextDeath = CRestart::bFadeInAfterNextArrest = false;
	}
	if(gTrace)
		fprintf(gTrace, "# fate %d at frame %d\n", gFateNo, gFrame);
	gFateNo++;
	gFateDue = false;
}

static void
TurnPlayer(float heading)
{
	CPlayerPed *player = FindPlayerPed();
	if(player->bInVehicle){
		CVehicle *veh = player->m_pMyVehicle;
		veh->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		veh->SetTurnSpeed(0.0f, 0.0f, 0.0f);
		veh->SetOrientation(0.0f, 0.0f, heading);
		return;
	}
	player->m_fRotationCur = player->m_fRotationDest = heading;
	player->SetHeading(heading);
}

static void
GiveCameraToScript(int32 step, int32 cycle)
{
	CEntity *target = FindPlayerEntity();
	CPlayerPed *player = FindPlayerPed();
	int16 follow = player->bInVehicle ? CCam::MODE_CAM_ON_A_STRING : CCam::MODE_FOLLOWPED;
	CVector pos = target->GetPosition();
	switch(step){
	case 0:
		TheCamera.SetCamPositionForFixedMode(pos + CVector(8.0f, 8.0f, 4.0f), CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(target, CCam::MODE_FIXED, INTERPOLATION, CAMCONTROL_SCRIPT);
		break;
	case 1:
		TheCamera.Restore();
		break;
	case 2:
		TheCamera.SetCamPositionForFixedMode(pos + CVector(-10.0f, 5.0f, 6.0f), CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControlNoEntity(pos + CVector(0.0f, 20.0f, 0.0f), JUMP_CUT, CAMCONTROL_SCRIPT);
		break;
	case 3:
		TheCamera.RestoreWithJumpCut();
		break;
	case 4:
		TheCamera.SetParametersForScriptInterpolation(20.0f, 30.0f, 1500);
		TheCamera.TakeControl(target, follow, INTERPOLATION, CAMCONTROL_SCRIPT);
		break;
	case 5:
		if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED)
			TheCamera.SetZoomValueFollowPedScript(cycle % 4);
		else if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING)
			TheCamera.SetZoomValueCamStringScript(cycle % 4);
		break;
	case 6:
		TheCamera.Restore();
		break;
	case 7: // somebody between the player and the camera
		if(!player->bInVehicle)
			SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 0.8f, PI));
		TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
		break;
	}
}

static void
UpdateViews(void)
{
	CPlayerPed *player = FindPlayerPed();
	int32 frame = ViewFrame();
	if(frame < 0 || player == nil || player->DyingOrDead())
		return;
	int32 cycle = frame / VIEW_CYCLE;
	frame %= VIEW_CYCLE;
	if(frame < VIEW_LOOKS*VIEW_LOOK_FRAMES){
		if(frame % VIEW_LOOK_FRAMES != 0)
			return;
		int32 look = frame / VIEW_LOOK_FRAMES;
		TurnPlayer(DEGTORAD(45.0f)*(look / 2) + 0.1f);
		if(look & 1)
			TheCamera.SetCameraDirectlyInFrontForFollowPed_CamOnAString();
		else
			TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
		return;
	}
	frame -= VIEW_LOOKS*VIEW_LOOK_FRAMES;
	if(frame % VIEW_SCRIPT_FRAMES == 0)
		GiveCameraToScript(frame / VIEW_SCRIPT_FRAMES, cycle);
}

// "roofs": every 100 frames the player's car stands at another place of the road where a camera
// behind it has no ground below, but something above: beside and under bridges.
struct RoofSpot { CVector pos; float heading; };
static bool gRoofs;
static std::vector<RoofSpot> gRoofSpots;

static void
FindRoofSpots(void)
{
	for(int32 i = 0; i < ThePaths.m_numCarPathNodes; i++){
		CVector pos = ThePaths.m_pathNodes[i].GetPosition();
		if(CTheZones::GetLevelFromPosition(&pos) != CGame::currLevel)
			continue;
		for(int32 k = 0; k < 8; k++){
			float angle = DEGTORAD(45.0f*k);
			CVector cam = pos + CVector(9.0f*Sin(angle), -9.0f*Cos(angle), 3.0f);
			bool ground, roof, over;
			CWorld::FindGroundZFor3DCoord(cam.x, cam.y, cam.z, &ground);
			if(ground)
				continue;
			CWorld::FindRoofZFor3DCoord(cam.x, cam.y, cam.z, &roof);
			CWorld::FindRoofZFor3DCoord(pos.x, pos.y, pos.z + 0.5f, &over);
			if(!roof || over)
				continue;
			RoofSpot spot = { pos, angle };
			gRoofSpots.push_back(spot);
			break;
		}
	}
	if(gTrace)
		fprintf(gTrace, "# roofs: %d places\n", (int32)gRoofSpots.size());
}

static void
UpdateRoofs(void)
{
	CPlayerPed *player = FindPlayerPed();
	int32 frame = ViewFrame();
	if(frame < 0 || frame % 100 != 0 || player == nil || !player->bInVehicle)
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

// "garage": garages of different kinds are added behind doors of the map, as the script command
// SET_GARAGE does. Every 240 frames the player is put into the next one, and out again after half of them.
static bool gInGarages;
static std::vector<CVector> gGaragePlaces;

static void
AddGarageBehind(CEntity *door)
{
	static const uint8 types[] = { GARAGE_RESPRAY, GARAGE_BOMBSHOP1, GARAGE_COLLECTCARS_1, GARAGE_HIDEOUT_ONE, GARAGE_BOMBSHOP2, GARAGE_MISSION_KEEPCAR };
	uint32 no = (uint32)gGaragePlaces.size();
	if(door == nil || no >= ARRAY_SIZE(types) || !CGarages::IsModelIndexADoor(door->GetModelIndex()))
		return;
	CVector pos = door->GetPosition();
	if(CTheZones::GetLevelFromPosition(&pos) != CGame::currLevel)
		return;
	for(uint32 i = 0; i < no; i++)
		if((gGaragePlaces[i] - pos).Magnitude2D() < 25.0f)
			return;
	for(int32 k = 0; k < 4; k++){
		CVector in = k & 1 ? door->GetRight() : door->GetForward();
		in = pos + in*(k & 2 ? -5.0f : 5.0f);
		bool ground, roof;
		float z = CWorld::FindGroundZFor3DCoord(in.x, in.y, pos.z, &ground);
		float top = CWorld::FindRoofZFor3DCoord(in.x, in.y, z + 1.0f, &roof);
		if(!ground || !roof || pos.z - z > 5.0f || top - z > 12.0f)
			continue;
		CGarages::AddOne(CVector(in.x - 5.0f, in.y - 5.0f, z - 0.5f), CVector(in.x + 5.0f, in.y + 5.0f, z + 5.0f), types[no], -1);
		in.z = z + 1.0f;
		gGaragePlaces.push_back(in);
		return;
	}
}

static void
AddGarages(void)
{
	CDummyPool *dummies = CPools::GetDummyPool();
	for(int32 i = 0; i < dummies->GetSize(); i++)
		AddGarageBehind(dummies->GetSlot(i));
	CObjectPool *objects = CPools::GetObjectPool();
	for(int32 i = 0; i < objects->GetSize(); i++)
		AddGarageBehind(objects->GetSlot(i));
	if(gTrace)
		fprintf(gTrace, "# garages: %d added\n", (int32)gGaragePlaces.size());
}

static void
UpdateGarages(void)
{
	CEntity *ent = FindPlayerEntity();
	int32 frame = ViewFrame();
	if(frame < 0 || frame % 120 != 0 || ent == nil)
		return;
	if(frame == 0)
		AddGarages();
	if(gGaragePlaces.empty())
		return;
	CVector pos = gGaragePlaces[frame / 240 % gGaragePlaces.size()];
	if(frame % 240 != 0){
		int32 node = ThePaths.FindNodeClosestToCoors(pos, 0, 400.0f, false, false);
		if(node < 0)
			return;
		pos = ThePaths.m_pathNodes[node].GetPosition() + CVector(0.0f, 0.0f, 1.0f);
	}
	CWorld::Players[CWorld::PlayerInFocus].m_nMoney = 5000;
	CStreaming::LoadScene(pos);
	ent->Teleport(pos);
	TurnPlayer(0.0f);
}

// "zones": every 50 frames the game computes what two neighbouring cull zones hide, as it does when
// data\cullzone.dat is missing. CCullZones::ResolveVisibilities is not called, because it writes that
// file. The zones of the game are put back afterwards.
enum { MAX_ZONE_CELLS = 6000, NUM_ZONE_PAIRS = 3, NUM_TEMP_INDICES = 140000 };
extern uint16 *pTempArrayIndices;
extern int TempEntityIndicesUsed;
extern int32 NumTestPoints;
extern CVector aTestPoints[100];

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

static void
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

static void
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

// "planes": the places of the planes on their paths follow from the time alone, and a round takes nearly nine
// minutes. So the time is set forward, to a little before one of the three airtrains comes to the end of its
// path (as a dodo does then), takes off or lands. The planes of the drug missions land on the way.
// The last piece of the path takes an airtrain some frames, but a dodo only 11 milliseconds, and it is moved in
// every eighth frame: the last three times are such that this frame falls into the piece, for one of the three
// points on the path that the game looks at each.
extern CPlaneInterpolationLine aPlaneLineBits[6];
extern float TotalDurationOfFlightPath;
static bool gPlanes;

static void
UpdatePlaneTime(void)
{
	enum { ROUND = 0x80000, THIRD = ROUND/3 };
	static const struct { int32 frame, line, before; } jumps[] = { // line: which part of the airtrain's round begins
		{ 60, 0, 28000 }, { 960, 2, 5000 }, { 1300, 3, 5000 }, { 1650, 0, 9994 }, { 2600, 0, 4954 }, { 2830, 0, -424 }
	};
	for(int32 i = 0; i < ARRAY_SIZE(jumps); i++){
		if(gFrame != jumps[i].frame)
			continue;
		uint32 now = CTimer::GetTimeInMilliseconds();
		uint32 moment = (uint32)(aPlaneLineBits[jumps[i].line].time/TotalDurationOfFlightPath*ROUND) % THIRD;
		uint32 then = now - now % THIRD + moment;
		while(then < now + jumps[i].before)
			then += THIRD;
		uint32 forward = then - jumps[i].before - now;
		CTimer::SetTimeInMilliseconds(now + forward);
		CTimer::SetTimeInMillisecondsNonClipped(CTimer::GetTimeInMillisecondsNonClipped() + forward);
		// A car on its curve is where the time since it entered the curve puts it: it stays there.
		for(int32 k = 0; k < CPools::GetVehiclePool()->GetSize(); k++)
			if(CPools::GetVehiclePool()->GetSlot(k))
				CPools::GetVehiclePool()->GetSlot(k)->AutoPilot.m_nTimeEnteredCurve += forward;
		if(gTrace)
			fprintf(gTrace, "# planes: frame %d, time %u to %u\n", gFrame, now, now + forward);
	}
}

// "helis": the player sits in a car that nothing damages, and is wanted at levels that change, so that police
// helicopters come, hover and shoot. In between the car stands under a roof, where they cannot see him. Then
// one of them is hit by a rocket, so late that the run ends before it is gone: then the game picks the colours of
// the debris from beyond the end of a table, and they differ in every run. Use it with 3000 frames and a car.
static bool gHelis;
static CVector gHeliOpenPlace, gHeliRoofPlace;

static void
FindHeliPlaces(CVehicle *veh)
{
	float best = sq(400.0f);
	gHeliOpenPlace = gHeliRoofPlace = veh->GetPosition();
	for(int32 i = 0; i < ThePaths.m_numCarPathNodes; i++){
		CVector pos = ThePaths.m_pathNodes[i].GetPosition();
		float dist = (pos - gHeliOpenPlace).MagnitudeSqr2D();
		bool roof;
		if(dist >= best || CTheZones::GetLevelFromPosition(&pos) != CGame::currLevel)
			continue;
		CWorld::FindRoofZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &roof);
		if(!roof)
			continue;
		best = dist;
		gHeliRoofPlace = pos + CVector(0.0f, 0.0f, 1.0f);
	}
	if(gTrace)
		fprintf(gTrace, "# helis: a roof %.1f m away\n", Sqrt(best));
}

static void
UpdateHelis(void)
{
	static const struct { int32 frame, wanted; } levels[] = {
		{ 0, 6 }, { 1500, 5 }, { 2350, 4 }, { 2600, 3 }, { 2850, 0 }
	};
	enum { UNDER_ROOF = 1000, IN_OPEN = 1500, ROCKET = 2600 };
	static int32 status[NUM_HELIS];
	CPlayerPed *player = FindPlayerPed();
	int32 frame = gFrame - gScenarioFrame - 1;
	if(frame < 0 || player == nil || !player->bInVehicle)
		return;
	CVehicle *veh = player->m_pMyVehicle;
	if(frame == 0){
		FindHeliPlaces(veh);
		// the game asks for it only while nothing in view waits for its own model
		CStreaming::RequestModel(MI_CHOPPER, STREAMFLAGS_DONT_REMOVE);
		CStreaming::LoadAllRequestedModels(false);
	}
	veh->bBulletProof = veh->bFireProof = veh->bCollisionProof = veh->bMeleeProof = veh->bExplosionProof = true;
	veh->m_nDoorLock = CARLOCK_LOCKED_PLAYER_INSIDE;
	if(frame == UNDER_ROOF || frame == IN_OPEN){
		CVector pos = frame == UNDER_ROOF ? gHeliRoofPlace : gHeliOpenPlace;
		CStreaming::LoadScene(pos);
		veh->Teleport(pos);
	}
	veh->SetMoveSpeed(0.0f, 0.0f, veh->GetMoveSpeed().z);
	for(int32 i = ARRAY_SIZE(levels) - 1; i >= 0; i--)
		if(frame >= levels[i].frame){
			if(player->m_pWanted->m_nWantedLevel != levels[i].wanted)
				player->SetWantedLevel(levels[i].wanted);
			break;
		}
	for(int32 i = 0; i < NUM_HELIS; i++){
		CHeli *heli = CHeli::pHelis[i];
		int32 now = heli ? heli->m_heliStatus + 1 : 0;
		if(gTrace && now != status[i])
			fprintf(gTrace, "# helis: frame %d, helicopter %d from %d to %d\n", gFrame, i, status[i], now);
		status[i] = now;
	}
	if(frame == ROCKET && CHeli::pHelis[HELI_RANDOM0]){
		CVector pos = CHeli::pHelis[HELI_RANDOM0]->GetPosition();
		CHeli::TestRocketCollision(&pos);
	}
}

// "memory": every 40 frames the player is turned a quarter, and two frames later the game removes models behind
// the camera, as it does when the memory for models is full. How much it has to free goes from almost nothing to
// more than there is, so that each of its steps is the last one at times.
static bool gMemory;

static void
UpdateMemory(void)
{
	enum { EVERY = 40, DELETE_AFTER = 2 };
	static const size_t toFree[] = { 1, 256*1024, 2*1024*1024, 8*1024*1024, 0 };
	static int32 round;
	CPlayerPed *player = FindPlayerPed();
	int32 frame = gFrame - gScenarioFrame - 1;
	if(frame < 0 || player == nil)
		return;
	if(frame % EVERY == 0){
		if(!player->bInVehicle){
			float heading = HALFPI*(round % 4) - HALFPI + 0.2f;
			player->m_fRotationCur = player->m_fRotationDest = heading;
			player->SetHeading(heading);
		}
		TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
	}
	if(frame % EVERY != DELETE_AFTER)
		return;
	size_t before = CStreaming::ms_memoryUsed;
	size_t amount = toFree[round / 4 % ARRAY_SIZE(toFree)];
	CStreaming::DeleteRwObjectsBehindCamera(amount == 0 || amount > before ? 0 : before - amount);
	if(gTrace)
		fprintf(gTrace, "# memory: frame %d, camera %.1f %.1f, to free %u, freed %u\n", gFrame,
			TheCamera.GetForward().x, TheCamera.GetForward().y, (uint32)amount, (uint32)(before - CStreaming::ms_memoryUsed));
	round++;
}

// "floor": every 100 frames somebody starts an attack without a gun beside others who lie on the ground, are dead,
// get up or stand there. In turn it is the player with a bat, the player with bare hands and another ped with a
// bat. First with the violence of the uncensored game, in the last rounds without it (in memory only).
static bool gFloor;
static CPed *gFloorPeds[4]; // the last one is the attacker of every third round

static CPed*
PlaceFloorPed(int32 i, ePedType type, int32 model, float angle)
{
	CPlayerPed *player = FindPlayerPed();
	for(int32 k = 0; k < 8 && gFloorPeds[i] == nil; k++)
		gFloorPeds[i] = SpawnPed(type, model, PlaceAround(player, 3.0f, angle + k*0.8f));
	if(gFloorPeds[i])
		gFloorPeds[i]->RegisterReference((CEntity**)&gFloorPeds[i]);
	return gFloorPeds[i];
}

static void
UpdateFloor(void)
{
	enum { EVERY = 100, ATTACK_AFTER = 72, LATEST_ATTACK = 90, NASTY_ROUNDS = 24 };
	enum { STANDS, LIES, IS_DEAD, GETS_UP };
	// who is there, how far away and at which angle from where the attacker looks
	static const struct { int32 num; struct { int32 state; float dist, angle; } peds[3]; } groups[] = {
		{ 1, { { LIES, 1.0f, 0.0f } } },
		{ 1, { { IS_DEAD, 1.0f, 0.3f } } },
		{ 3, { { IS_DEAD, 1.2f, -0.4f }, { LIES, 0.9f, 0.4f }, { LIES, 1.4f, 0.0f } } },
		{ 1, { { STANDS, 0.7f, 0.0f } } },
		{ 2, { { STANDS, 1.6f, 1.1f }, { LIES, 1.2f, PI } } },
		{ 1, { { GETS_UP, 1.0f, 0.0f } } },
		{ 3, { { STANDS, 1.8f, 1.2f }, { IS_DEAD, 1.0f, 0.0f }, { IS_DEAD, 1.3f, 0.5f } } },
		{ 0 }
	};
	CPlayerPed *player = FindPlayerPed();
	int32 frame = gFrame - gScenarioFrame - 1;
	if(frame < 0 || player == nil)
		return;
	static bool attacked;
	int32 round = frame / EVERY, who = round % 3;
	int32 group = round / 3 % ARRAY_SIZE(groups);
	if(frame % EVERY == 0){
		attacked = false;
		CGame::nastyGame = round < NASTY_ROUNDS;
		for(int32 i = 0; i < ARRAY_SIZE(gFloorPeds); i++)
			if(gFloorPeds[i] && !gFloorPeds[i]->bInVehicle)
				CPopulation::RemovePed(gFloorPeds[i]);
		if(player->bInVehicle)
			return;
		for(int32 i = 0; i < groups[group].num; i++){
			CPed *ped = PlaceFloorPed(i, PEDTYPE_CIVMALE, MI_MALE01, i*2.0f);
			if(ped == nil)
				continue;
			switch(groups[group].peds[i].state){
			case LIES:
			case GETS_UP: ped->SetFall(20000, ANIM_STD_KO_FRONT, true); break;
			case IS_DEAD: ped->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f); break;
			}
		}
		if(who == 2){
			CPed *ped = PlaceFloorPed(3, PEDTYPE_CRIMINAL, MI_CRIMINAL01, 1.0f);
			if(ped)
				ped->SetCurrentWeapon(ped->GiveWeapon(WEAPONTYPE_BASEBALLBAT, 500));
		}
		return;
	}
	CPed *attacker = who == 2 ? gFloorPeds[3] : player;
	if(attacked || frame % EVERY < ATTACK_AFTER || frame % EVERY > LATEST_ATTACK || attacker == nil ||
	   attacker->bInVehicle || !attacker->IsPedInControl())
		return;
	attacked = true;
	for(int32 i = 0; i < groups[group].num; i++){
		CPed *ped = gFloorPeds[i];
		if(ped == nil || ped->bInVehicle)
			continue;
		ped->SetPosition(PlaceAround(attacker, groups[group].peds[i].dist, groups[group].peds[i].angle));
		if(groups[group].peds[i].state == GETS_UP)
			ped->SetGetUp();
	}
	attacker->m_fRotationCur = attacker->m_fRotationDest = attacker->GetForward().Heading();
	attacker->m_attackTimer = 0;
	if(who == 1){
		attacker->SetCurrentWeapon(WEAPONTYPE_UNARMED);
		attacker->StartFightAttack(200);
	}else{
		if(who == 0)
			ScenarioWeapon("bat");
		attacker->SetAttack(gFloorPeds[0]);
		attacker->m_shootTimer = CTimer::GetTimeInMilliseconds() + 1200; // strikes again
	}
	if(gTrace)
		fprintf(gTrace, "# floor: frame %d, attacker %d, group %d, near %d, state %d, move %d\n", gFrame, who, group,
			attacker->m_numNearPeds, attacker->m_nPedState, attacker->m_curFightMove);
}

// "seats": every 20 frames the car of the player is asked to make room for one more, as when somebody wants to get
// in, with each choice of taken seats and of doors at which somebody already gets in. The passengers are peds from
// around, and only during the call; after it seats, doors and numbers are as before. Nothing else in the game changes.
static void
UpdateSeats(void)
{
	enum { NUM_SEATS = 3, EVERY = 20 };
	static const int8 doorFlags[NUM_SEATS] = { CAR_DOOR_FLAG_RF, CAR_DOOR_FLAG_LR, CAR_DOOR_FLAG_RR };
	static int32 round, moves;
	CVehicle *veh = FindPlayerVehicle();
	if(gFrame % EVERY != 0 || veh == nil || veh->m_nNumMaxPassengers != NUM_SEATS)
		return;
	CPed *peds[NUM_SEATS];
	uint32 doors[NUM_SEATS];
	int32 n = 0;
	for(int32 i = 0; i < CPools::GetPedPool()->GetSize() && n < NUM_SEATS; i++){
		CPed *ped = CPools::GetPedPool()->GetSlot(i);
		if(ped == nil || ped->IsPlayer())
			continue;
		peds[n] = ped;
		doors[n++] = ped->m_vehDoor;
	}
	if(n < NUM_SEATS)
		return;

	CPed *savedSeats[ARRAY_SIZE(veh->pPassengers)];
	memcpy(savedSeats, veh->pPassengers, sizeof(savedSeats));
	uint8 savedNum = veh->m_nNumPassengers;
	int8 savedFlags = veh->m_nGettingInFlags;
	for(int32 taken = 0; taken < 1 << NUM_SEATS; taken++)
		for(int32 entered = 0; entered < 1 << NUM_SEATS; entered++){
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
			bool moved = veh->ShufflePassengersToMakeSpace();
			moves += moved;
			gSeatHash.I32(moved);
			gSeatHash.I32(veh->m_nNumPassengers);
			for(int32 i = 0; i < NUM_SEATS; i++){
				gSeatHash.I32(EntityRef(veh->pPassengers[i]));
				gSeatHash.U32(peds[i]->m_vehDoor);
			}
		}
	memcpy(veh->pPassengers, savedSeats, sizeof(savedSeats));
	veh->m_nNumPassengers = savedNum;
	veh->m_nGettingInFlags = savedFlags;
	for(int32 i = 0; i < NUM_SEATS; i++)
		peds[i]->m_vehDoor = doors[i];

	round++;
	if(gTrace && round % 10 == 0)
		fprintf(gTrace, "# seats: %d in frame %d, moved %d\n", round, gFrame, moves);
}

// CCredits keeps the time at which it started to itself. An explicit instantiation may name it anyway.
template<uint32 *START> struct CreditsClock
{
	friend uint32 *GetCreditsStart(void) { return START; }
};
template struct CreditsClock<&CCredits::CreditsStartTime>;
uint32 *GetCreditsStart(void);

// "credits": those at the end of the game run, faster than there, so that each line passes over the screen in a few
// hundred frames. Every other time with the spaces of the Italian version, whose texts are not needed for that, and
// with the bars of a cutscene. When they are done they start again. The setting is only changed in memory.
static void
UpdateCredits(void)
{
	enum { FASTER = 260 }; // milliseconds a frame, on top of its own
	static int32 rounds;
	static int32 language;
	if(CCredits::AreCreditsDone()){
		if(rounds > 0 && gTrace)
			fprintf(gTrace, "# credits: %d done in frame %d\n", rounds, gFrame);
		if(rounds == 0)
			language = CMenuManager::m_PrefsLanguage;
		bool italian = rounds % 2 != 0;
		CMenuManager::m_PrefsLanguage = italian ? CMenuManager::LANGUAGE_ITALIAN : language;
		if(italian)
			TheCamera.SetWideScreenOn();
		else
			TheCamera.SetWideScreenOff();
		CCredits::Start();
		rounds++;
	}else
		*GetCreditsStart() -= FASTER;
}

// "scene": a movie is made, saved, loaded and played in the scene editor of the debug menu, as somebody with the second
// pad would do it. Each step goes to a command in the list, starts it and then does what its letters say:
//   T C L R  Triangle, Circle, L1, R1          .  nothing for a moment
//   0 to 7   the camera looks at that place    d  until the command is over
//   i o      until the actor is in, or out of, a car
// Circle is only pressed where the editor has something selected: elsewhere it writes in front of its arrays.
// The editor keeps the movie in DATA in the folder of the game; here that is a folder of this run.
struct SceneStep
{
	int16 command;
	const char *todo;
};

static const SceneStep gSceneSteps[] = {
	{ CSceneEdit::MOVIE_NEW_ACTOR, "0..C" },
	{ CSceneEdit::MOVIE_NEW_ACTOR, "0..R..L..T" },
	{ CSceneEdit::MOVIE_NEW_ACTOR, "1..T" },
	{ CSceneEdit::MOVIE_NEW_ACTOR, "2..R..R..T" },
	{ CSceneEdit::MOVIE_NEW_VEHICLE, "3..C" },
	{ CSceneEdit::MOVIE_NEW_VEHICLE, "3..R..L..T" },
	{ CSceneEdit::MOVIE_NEW_VEHICLE, "4..T" },
	{ CSceneEdit::MOVIE_GIVE_WEAPON, ".R.T..L..C" },
	{ CSceneEdit::MOVIE_GIVE_WEAPON, ".T..L..L..R..T" },
	{ CSceneEdit::MOVIE_GET_IN_CAR, ".R.T..R..L..Ti" },
	{ CSceneEdit::MOVIE_GOTO, ".R.T.5..Td" },
	{ CSceneEdit::MOVIE_GET_OUT_CAR, ".R.To" },
	{ CSceneEdit::MOVIE_GOTO_WAIT, ".T.6..Td" },
	{ CSceneEdit::MOVIE_WAIT, ".R.R.T" },
	{ CSceneEdit::MOVIE_POSITION_CAMERA, "7..T" },
	{ CSceneEdit::MOVIE_POSITION_CAMERA, ".C" },
	{ CSceneEdit::MOVIE_SET_CAMERA_TARGET, ".T..T" },
	{ CSceneEdit::MOVIE_FLEE, ".R.R.T..L..T" },
	{ CSceneEdit::MOVIE_KILL, ".T..R..T....." },
	{ CSceneEdit::MOVIE_SELECT_ACTOR, ".R.L.C..T" },
	{ CSceneEdit::MOVIE_SELECT_VEHICLE, ".R.L.C..T" },
	{ CSceneEdit::MOVIE_SELECT_CAMERA_MODE, "." },
	{ CSceneEdit::MOVIE_SAVE_MOVIE, "." },
	{ CSceneEdit::MOVIE_MOVE_ACTOR, ".R.T" },
	{ CSceneEdit::MOVIE_MOVE_VEHICLE, ".R.T" },
	{ CSceneEdit::MOVIE_DELETE_ACTOR, ".C" },
	{ CSceneEdit::MOVIE_DELETE_ACTOR, ".R.T" },
	{ CSceneEdit::MOVIE_DELETE_VEHICLE, ".T" },
	{ CSceneEdit::MOVIE_LOAD_MOVIE, "." },
	{ CSceneEdit::MOVIE_PLAY_MOVIE, "." },
	// what was made just now is played over itself, without a file
	{ CSceneEdit::MOVIE_NEW_ACTOR, "1..T" },
	{ CSceneEdit::MOVIE_NEW_VEHICLE, "3..T" },
	{ CSceneEdit::MOVIE_GET_IN_CAR, "..T." },
	{ CSceneEdit::MOVIE_END, "." },
};

static struct
{
	int32 step;
	int32 letter; // -1: on the way to the command
	int32 wait; // frames until the next button
	int32 since; // frames that this letter, or this command of a movie, has taken
	int32 played; // the command of the movie that is played, or -1
	int32 rounds, files;
	CVector origin;
} gScn;

static void
HashScene(Hasher &hs)
{
	hs.I32(CSceneEdit::m_nCurrentCommand);
	hs.I32(CSceneEdit::m_nCurrentMovieCommand);
	hs.I32(CSceneEdit::m_nNumMovieCommands);
	hs.I32(CSceneEdit::m_nActor);
	hs.I32(CSceneEdit::m_nActor2);
	hs.I32(CSceneEdit::m_nVehicle);
	hs.I32(CSceneEdit::m_nNumActors);
	hs.I32(CSceneEdit::m_nNumVehicles);
	hs.I32(CSceneEdit::m_nPedmodelId);
	hs.I32(CSceneEdit::m_nVehiclemodelId);
	hs.I32(CSceneEdit::m_nWeaponType);
	hs.I32(CSceneEdit::m_bCommandActive);
	hs.I32(CSceneEdit::m_bRecording);
	hs.I32(CSceneEdit::m_bActorSelected);
	hs.I32(CSceneEdit::m_bActor2Selected);
	hs.I32(CSceneEdit::m_bVehicleSelected);
	hs.I32(CSceneEdit::m_bDrawGotoArrow);
	hs.I32(CSceneEdit::m_bCameraFollowActor);
	hs.Vec(CSceneEdit::m_vecCurrentPosition);
	hs.Vec(CSceneEdit::m_vecGotoPosition);
	hs.Vec(CSceneEdit::m_vecCamHeading);
	for(int32 i = 0; i < CSceneEdit::NUM_ACTORS_IN_MOVIE; i++)
		hs.I32(EntityRef(CSceneEdit::pActors[i]));
	for(int32 i = 0; i < CSceneEdit::NUM_VEHICLES_IN_MOVIE; i++)
		hs.I32(EntityRef(CSceneEdit::pVehicles[i]));
	for(int32 i = 0; i < CSceneEdit::NUM_COMMANDS_IN_MOVIE; i++){
		const CMovieCommand &c = CSceneEdit::Movie[i];
		hs.I32(c.m_nCommandId);
		hs.Vec(c.m_vecPosition);
		hs.Vec(c.m_vecCamera);
		hs.I32(c.m_nActorId);
		hs.I32(c.m_nActor2Id);
		hs.I32(c.m_nVehicleId);
		hs.I32(c.m_nModelIndex);
	}
}

// The editor saves or loads its movie: in this one call the folder of the game is that of this run.
static void
SceneFileCommand(void)
{
	char root[128], folder[260];
	char *gameRoot = CFileMgr::GetRootDirName();
	strcpy(root, gameRoot);
	snprintf(folder, sizeof(folder), "%s\\DATA", CHarness::GetUserFilesFolder());
	CreateDirectoryA(folder, nil);
	uint32 len = (uint32)GetShortPathNameA(CHarness::GetUserFilesFolder(), folder, sizeof(folder));
	if(len == 0 || len + 10 > sizeof(root)){
		CSceneEdit::m_bCommandActive = false; // never in the folder of the game
		if(gTrace)
			fprintf(gTrace, "# scene: FAILED, the path of the user folder is too long\n");
		return;
	}
	// a movie that sets the target of the camera reads the entry after its last one, too
	if(CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_SAVE_MOVIE)
		CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nActorId = 0;
	sprintf(gameRoot, "%s\\", folder);
	CSceneEdit::Update();
	strcpy(gameRoot, root);
	CFileMgr::SetDir("");
	gScn.files++;
}

static void
ScenePlace(int32 k)
{
	static const CVector2D places[] = { { 3.0f, 3.0f }, { -9.0f, 3.0f }, { 0.0f, 6.0f }, { -6.0f, 3.0f }, { 7.0f, 0.0f },
		{ 0.0f, 25.0f }, { 5.0f, 10.0f }, { 0.0f, -8.0f } };
	CVector pos = gScn.origin + CVector(places[k].x, places[k].y, 0.0f);
	bool found;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &found);
	pos.z = (found ? ground : pos.z) + 1.0f;
	TheCamera.Cams[TheCamera.ActiveCam].Source = pos - CSceneEdit::m_vecCamHeading;
}

static void
NextSceneStep(void)
{
	if(gTrace && gScn.rounds == 0)
		fprintf(gTrace, "# scene: step %d, %d, over in frame %d, movie %d, actors %d, vehicles %d\n", gScn.step,
			gSceneSteps[gScn.step].command, gFrame, CSceneEdit::m_nNumMovieCommands, CSceneEdit::m_nNumActors, CSceneEdit::m_nNumVehicles);
	gScn.letter = -1;
	gScn.since = 0;
	if(++gScn.step == ARRAY_SIZE(gSceneSteps)){
		gScn.step = 0;
		gScn.rounds++;
		if(gTrace)
			fprintf(gTrace, "# scene: round %d in frame %d, files %d\n", gScn.rounds, gFrame, gScn.files);
	}
}

// The movie runs by itself. A command that takes too long is left out; Triangle after the last one goes back.
static void
WatchSceneMovie(CControllerState &pad)
{
	if(gScn.played != CSceneEdit::m_nCurrentMovieCommand){
		gScn.played = CSceneEdit::m_nCurrentMovieCommand;
		gScn.since = 0;
	}
	if(CSceneEdit::m_nCurrentMovieCommand >= CSceneEdit::m_nNumMovieCommands){
		if(gScn.since == 20)
			pad.Triangle = 255;
	}else if(gScn.since == (CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_GET_IN_CAR ? 500 : 200)){
		if(gTrace)
			fprintf(gTrace, "# scene: command %d of the movie, %d, left out in frame %d\n",
				CSceneEdit::m_nCurrentMovieCommand, CSceneEdit::m_nCurrentCommand, gFrame);
		CSceneEdit::m_nCurrentMovieCommand++;
	}
	gScn.since++;
}

static bool
IsSceneLetterDone(char letter)
{
	CPed *actor = CSceneEdit::pActors[CSceneEdit::m_nNumActors > 1 ? 1 : 0];
	bool done = gScn.since > (letter == 'd' ? 120 : 400) || actor == nil;
	if(letter == 'i')
		done = done || actor->bInVehicle;
	else if(letter == 'o')
		done = done || !actor->bInVehicle;
	else if(!CSceneEdit::m_bCommandActive)
		done = true;
	else if(done)
		CSceneEdit::m_bCommandActive = false;
	return done;
}

static void
PressSceneButton(CControllerState &pad)
{
	const SceneStep &step = gSceneSteps[gScn.step];
	if(gScn.letter < 0){
		if(CSceneEdit::m_nCurrentCommand != step.command){
			int32 ahead = (step.command - CSceneEdit::m_nCurrentCommand + CSceneEdit::MOVIE_END) % CSceneEdit::MOVIE_END;
			(ahead <= CSceneEdit::MOVIE_END / 2 ? pad.DPadDown : pad.DPadUp) = 255;
			gScn.wait = 2;
			return;
		}
		pad.Triangle = 255;
		gScn.letter = 0;
		return;
	}
	char letter = step.todo[gScn.letter];
	if(letter == '\0'){
		if(CSceneEdit::m_bCommandActive){
			if(gTrace)
				fprintf(gTrace, "# scene: step %d is not over in frame %d\n", gScn.step, gFrame);
			CSceneEdit::m_bCommandActive = false;
		}
		NextSceneStep();
		return;
	}
	if(letter == 'd' || letter == 'i' || letter == 'o'){
		gScn.since += 4;
		if(!IsSceneLetterDone(letter))
			return;
		gScn.since = 0;
	}else if(letter >= '0' && letter <= '7')
		ScenePlace(letter - '0');
	else if(letter == 'T')
		pad.Triangle = 255;
	else if(letter == 'C')
		pad.Circle = 255;
	else if(letter == 'L')
		pad.LeftShoulder1 = 255;
	else if(letter == 'R')
		pad.RightShoulder1 = 255;
	gScn.letter++;
}

// Before the game logic of a frame, after the pads were read.
static void
UpdateScene(void)
{
	enum { EVERY = 4 };
	if(!CSceneEdit::m_bEditOn){
		gScn.letter = -1;
		gScn.played = -1;
		gScn.wait = 10;
		gScn.origin = FindPlayerCoors();
		CSceneEdit::ReInitialise();
	}
	CControllerState pad;
	pad.Clear();
	if(!CSceneEdit::m_bRecording)
		WatchSceneMovie(pad);
	else{
		gScn.played = -1;
		if(CSceneEdit::m_bCommandActive && (CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_SAVE_MOVIE ||
		   CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_LOAD_MOVIE || CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_PLAY_MOVIE))
			SceneFileCommand();
		// without this "Goto" ends as soon as somebody is selected
		if((CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_GOTO || CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_GOTO_WAIT) &&
		   CSceneEdit::m_bActorSelected && CSceneEdit::m_bDrawGotoArrow)
			CSceneEdit::m_bCommandActive = true;
		if(--gScn.wait <= 0){
			gScn.wait = EVERY;
			PressSceneButton(pad);
		}
	}
	CPad::GetPad(1)->OldState.Clear();
	CPad::GetPad(1)->NewState = pad;
}

// "phone": every 420 frames another phone of the map rings, as scripts let it: once, again and again, or without a
// message. The player stands beside it, then on its wrong side, then goes to it and picks it up; once the player sits in a car. The time until
// a message comes again is a minute, so its start is put back. At the end of one call the player has stopped talking.
enum { PHONE_ROUND = 420, PHONE_BEHIND = 60, PHONE_PICKUP = 90, PHONE_AGAIN = 300 };
enum { RING_ONCE, RING_AGAIN, RING_ONLY, RING_CAR, RING_REMOVED, NUM_RINGS };
static int32 gPhoneRound = -1, gPhoneId = -1, gPhoneCalls;

static void
HashPhones(Hasher &hs)
{
	hs.U32(CPhoneInfo::bDisplayingPhoneMessage);
	hs.U32(CPhoneInfo::bPickingUpPhone);
	hs.U32(CPhoneInfo::PhoneEnableControlsTimer);
	for(int32 i = 0; i < gPhoneInfo.m_nScriptPhonesMax; i++){
		const CPhone &phone = gPhoneInfo.m_aPhones[i];
		hs.I32(phone.m_nState);
		hs.U32(phone.m_visibleToCam);
		hs.U32(phone.m_repeatedMessagePickupStart);
		hs.U32(gPhoneInfo.HasMessageBeenDisplayed(i));
		hs.U32(gPhoneInfo.IsMessageBeingDisplayed(i));
		if(phone.m_pEntity)
			hs.F(phone.m_pEntity->GetUp().z);
	}
}

// The next phone of this island that no script has, as GRAB_PHONE gives it.
static int32
GrabNextPhone(void)
{
	for(int32 i = gPhoneInfo.m_nScriptPhonesMax; i < gPhoneInfo.m_nMax; i++){
		CVector pos = gPhoneInfo.m_aPhones[i].m_vecPos;
		if(CTheZones::GetLevelFromPosition(&pos) == CGame::currLevel)
			return gPhoneInfo.GrabPhone(pos.x, pos.y);
	}
	return -1;
}

static void
SetPhoneRinging(int32 kind)
{
	switch(kind){
	case RING_ONCE:
		gPhoneInfo.SetPhoneMessage_JustOnce(gPhoneId, HudText(0), nil, nil, nil, nil, nil);
		break;
	case RING_AGAIN:
	case RING_CAR:
		gPhoneInfo.SetPhoneMessage_Repeatedly(gPhoneId, HudText(0), HudText(12), nil, nil, nil, nil);
		break;
	case RING_ONLY:
		gPhoneInfo.m_aPhones[gPhoneId].m_nState = PHONE_STATE_9;
		break;
	case RING_REMOVED:
		gPhoneInfo.SetPhoneMessage_JustOnce(gPhoneId, nil, nil, nil, nil, nil, nil);
		break;
	}
}

static void
PutPlayerAtPhone(CPlayerPed *player, const CPhone &phone, float dist)
{
	CVector pos = phone.m_vecPos - dist*phone.m_pEntity->GetForward();
	bool found;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, phone.m_vecPos.z + 1.0f, &found);
	pos.z = (found ? ground : phone.m_vecPos.z) + 1.0f;
	player->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	player->Teleport(pos);
}

static void
StartPhoneRound(CPlayerPed *player)
{
	int32 kind = (gPhoneRound + 1) % NUM_RINGS;
	if(player->bInVehicle){
		player->m_pMyVehicle->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		player->SetObjective(OBJECTIVE_LEAVE_CAR, player->m_pMyVehicle);
		return; // and the rest when the player is out
	}
	gPhoneId = GrabNextPhone();
	gPhoneRound++;
	if(gPhoneId < 0)
		return;
	const CPhone &phone = gPhoneInfo.m_aPhones[gPhoneId];
	CStreaming::LoadScene(phone.m_vecPos);
	PutPlayerAtPhone(player, phone, 3.0f);
	SetPhoneRinging(kind);
	if(kind == RING_CAR)
		ScenarioCar("taxi");
	if(gTrace)
		fprintf(gTrace, "# phone: frame %d phone %d kind %d\n", gFrame, gPhoneId, kind);
}

static void
UpdatePhones(void)
{
	static int32 start = -PHONE_ROUND;
	static bool wasPicking;
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->DyingOrDead())
		return;
	if(CPhoneInfo::bPickingUpPhone && !wasPicking && gTrace)
		fprintf(gTrace, "# phone: call %d in frame %d\n", ++gPhoneCalls, gFrame);
	wasPicking = CPhoneInfo::bPickingUpPhone;
	bool calling = CPhoneInfo::bPickingUpPhone || CPhoneInfo::bDisplayingPhoneMessage;
	if(gFrame >= start + PHONE_ROUND && !calling){
		int32 before = gPhoneRound;
		StartPhoneRound(player);
		if(gPhoneRound != before)
			start = gFrame;
		return;
	}
	if(gPhoneId < 0)
		return;
	CPhone &phone = gPhoneInfo.m_aPhones[gPhoneId];
	int32 age = gFrame - start;
	bool rings = phone.m_nState >= PHONE_STATE_ONETIME_MESSAGE_SET && phone.m_nState <= PHONE_STATE_REPEATED_MESSAGE_SHOWN_ONCE;
	if(age >= PHONE_BEHIND && rings && !calling && !player->bInVehicle && player->IsPedInControl())
		PutPlayerAtPhone(player, phone, age < PHONE_PICKUP ? -0.7f : 0.6f + 0.1f*(gPhoneRound % 3));
	if(age >= PHONE_AGAIN && !calling)
		for(int32 i = 0; i < gPhoneInfo.m_nScriptPhonesMax; i++)
			if(gPhoneInfo.m_aPhones[i].m_nState == PHONE_STATE_REPEATED_MESSAGE_STARTED)
				gPhoneInfo.m_aPhones[i].m_repeatedMessagePickupStart -= 1000;
	CAnimBlendAssociation *talk = RpAnimBlendClumpGetAssociation(player->GetClump(), ANIM_STD_PHONE_TALK);
	if(talk && gPhoneRound == RING_ONCE && CTimer::GetTimeInMilliseconds() + 400 > CPhoneInfo::PhoneEnableControlsTimer){
		talk->blendDelta = -8.0f;
		talk->flags |= ASSOC_DELETEFADEDOUT;
	}
}

// "firemen": every 600 frames a fire truck with its two men stands near the player and two fires, and the men get out
// as at the end of a drive. In every third round there is another fire, nearer to the men, while they run, and in
// every third the fires are out before the men are there. In the fourth round there is one fire: then the two men
// find that it has enough firemen, and walk away.
enum { FIRE_ROUND = 600, FIRE_CHANGE = 40 };

static CEmergencyPed*
GetFireman(int32 i)
{
	CPed *ped = CPools::GetPedPool()->GetSlot(i);
	return ped && ped->m_nPedType == PEDTYPE_FIREMAN ? (CEmergencyPed*)ped : nil;
}

static void
HashFiremen(Hasher &hs)
{
	for(int32 i = 0; i < CPools::GetPedPool()->GetSize(); i++){
		CEmergencyPed *man = GetFireman(i);
		if(man == nil)
			continue;
		hs.I32(i);
		hs.I32(man->m_nEmergencyPedState);
		// the game sets this when the man finds his first fire, not when it makes him
		if(man->m_nEmergencyPedState != EMERGENCY_PED_READY)
			hs.I32(man->m_pAttendedFire ? man->m_pAttendedFire - gFireManager.m_aFires : -1);
	}
	for(int32 i = 0; i < NUM_FIRES; i++){
		const CFire &fire = gFireManager.m_aFires[i];
		hs.U32(fire.m_bIsOngoing);
		hs.U32(fire.m_nFiremenPuttingOut);
		hs.U32(fire.m_nExtinguishTime);
	}
}

static void
StartFireAt(CVector pos)
{
	bool found;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &found);
	if(found)
		pos.z = ground;
	gFireManager.StartFire(pos, 1.0f, false);
}

static void
UpdateFiremen(void)
{
	static int32 next = 50, round, running;
	static CVector place;
	static uint32 seen;
	CPlayerPed *player = FindPlayerPed();
	if(player == nil)
		return;
	if(gFrame >= next){
		CStreaming::RequestModel(MI_FIREMAN, STREAMFLAGS_DONT_REMOVE);
		CStreaming::LoadAllRequestedModels(false);
		CVector truckPos = PlaceAround(player, 14.0f, 0.5f*(gFrame - next));
		CVehicle *truck = SpawnParkedCar(MI_FIRETRUCK, truckPos);
		if(truck == nil)
			return; // no room for it: another place in the next frame
		CCarAI::AddFiretruckOccupants(truck);
		CCarAI::TellOccupantsToLeaveCar(truck);
		place = truck->GetPosition() + CVector(0.0f, 14.0f, 0.0f);
		StartFireAt(place);
		if(round % 4 != 3)
			StartFireAt(place + CVector(4.0f, 0.0f, 0.0f));
		running = 0;
		round++;
		next = gFrame + FIRE_ROUND;
		if(gTrace)
			fprintf(gTrace, "# firemen: frame %d fire %d, states seen %x\n", gFrame, round, seen);
		seen = 0;
	}
	for(int32 i = 0; i < CPools::GetPedPool()->GetSize(); i++){
		CEmergencyPed *man = GetFireman(i);
		if(man == nil)
			continue;
		seen |= man->m_nEmergencyPedState;
		if(man->m_nEmergencyPedState != EMERGENCY_PED_DETERMINE_NEXT_STATE || man->m_nPedState != PED_SEEK_POS || ++running != FIRE_CHANGE)
			continue;
		if(round % 3 == 0)
			gFireManager.ExtinguishPoint(place, 10.0f);
		else if(round % 3 == 2)
			StartFireAt(man->GetPosition() + CVector(6.0f, 0.0f, 0.0f));
	}
}

// "obbe": the player drives, and every 60 frames the cinematic camera is asked for the next of its 14 positions,
// those that the game uses and those that it does not. A police car stands behind the player for the two that need
// one. In every frame after that the camera is asked if it is time for another position: at first as it is, then with
// a camera far behind, one too close, one below the ground, and at last when the time is up. Use it with 3000
// frames and a car.
static CVehicle *gObbePoliceCar;

static void
PlaceObbePoliceCar(CVehicle *veh)
{
	if(gObbePoliceCar == nil){
		CStreaming::RequestModel(MI_POLICE, STREAMFLAGS_DONT_REMOVE);
		CStreaming::LoadAllRequestedModels(false);
		gObbePoliceCar = new CAutomobile(MI_POLICE, MISSION_VEHICLE);
		gObbePoliceCar->SetStatus(STATUS_ABANDONED);
		gObbePoliceCar->bIsLawEnforcer = true;
		gObbePoliceCar->bExplosionProof = gObbePoliceCar->bFireProof = gObbePoliceCar->bBulletProof = true;
		gObbePoliceCar->SetPosition(veh->GetPosition() + CVector(0.0f, 0.0f, 20.0f));
		CWorld::Add(gObbePoliceCar);
	}
	gObbePoliceCar->Teleport(veh->GetPosition() - 12.0f*veh->GetForward() + CVector(0.0f, 0.0f, 1.0f));
	gObbePoliceCar->SetHeading(veh->GetForward().Heading());
	FindPlayerPed()->SetWantedLevel(1);
}

static void
UpdateObbe(void)
{
	enum { NUM_MODES = 14, EVERY = 60, FAR_BEHIND = 40, TOO_CLOSE = 45, BELOW = 50, TIME_UP = 55 };
	enum { COPCAR = 7, COPCAR_WHEEL = 8 };
	static bool started;
	CPlayerPed *player = FindPlayerPed();
	int32 frame = gFrame - gScenarioFrame - 1;
	if(frame < 0 || player == nil || !player->bInVehicle)
		return;
	CVehicle *veh = player->m_pMyVehicle;
	int32 mode = frame / EVERY % NUM_MODES;
	int32 step = frame % EVERY;
	int32 now = CTimer::GetTimeInMilliseconds();
	veh->bBulletProof = veh->bFireProof = veh->bCollisionProof = veh->bMeleeProof = veh->bExplosionProof = true;
	veh->m_nDoorLock = CARLOCK_LOCKED_PLAYER_INSIDE;
	if(step == 0){
		if(mode == COPCAR || mode == COPCAR_WHEEL)
			PlaceObbePoliceCar(veh);
		// Every other time from below the ground, where the game looks for a roof instead.
		CVector pos = veh->GetPosition();
		if(frame / (EVERY*NUM_MODES) & 1)
			veh->SetPosition(pos - CVector(0.0f, 0.0f, 9.0f));
		started = TheCamera.TryToStartNewCamMode(mode);
		veh->SetPosition(pos);
		gObbeHash.I32(started);
		gObbeHash.I32(TheCamera.WhoIsInControlOfTheCamera);
		gObbeHash.Vec(TheCamera.m_vecFixedModeSource);
		if(gTrace)
			fprintf(gTrace, "# obbe: frame %d, position %d: %s\n", gFrame, mode, started ? "yes" : "no");
		return;
	}
	if(step == FAR_BEHIND){
		veh->SetMoveSpeed(0.4f*veh->GetForward());
		TheCamera.m_vecFixedModeSource = veh->GetPosition() - 32.0f*veh->GetForward() + CVector(0.0f, 0.0f, 4.0f);
	}
	if(step == TOO_CLOSE)
		TheCamera.m_vecFixedModeSource = veh->GetPosition() + CVector(0.0f, 0.0f, 1.0f);
	if(step == BELOW)
		TheCamera.m_vecFixedModeSource = veh->GetPosition() - CVector(0.0f, 0.0f, 10.0f);
	bool over = TheCamera.IsItTimeForNewcam(mode, step >= TIME_UP ? now - 6000 : now);
	gObbeHash.I32(over);
	if(gTrace && step % 5 == 0)
		fprintf(gTrace, "# obbe: frame %d, position %d, step %d: %s\n", gFrame, mode, step, over ? "over" : "goes on");
}

// "cams": every 60 frames the switch of the debug menu asks for the next mode of the camera, also for those that no
// mission uses. Modes that need a path from a file or a second pad are left out. Every sixth mode is the normal one, so
// that the camera also comes back. The answers of the camera go into the hash. Use it with 3000 frames, on foot
// and in a car.
static void
UpdateCams(void)
{
	enum { EVERY = 60 };
	static const uint8 modes[] = {
		CCam::MODE_REACTION, CCam::MODE_FOLLOW_PED_WITH_BIND, CCam::MODE_CHRIS, CCam::MODE_CIRCLE, CCam::MODE_BILL,
		CCam::MODE_SPECIAL_FIXED_FOR_SYPHON, CCam::MODE_PED_DEAD_BABY, CCam::MODE_ARRESTCAM_ONE, CCam::MODE_ARRESTCAM_TWO, CCam::MODE_FIXED,
		CCam::MODE_CAM_ON_TRAIN_ROOF, CCam::MODE_CAM_RUNNING_SIDE_TRAIN, CCam::MODE_BLOOD_ON_THE_TRACKS, CCam::MODE_IM_THE_PASSENGER_WOOWOO, CCam::MODE_PLAYER_FALLEN_WATER,
		CCam::MODE_SYPHON, CCam::MODE_SYPHON_CRIM_IN_FRONT, CCam::MODE_FIGHT_CAM, CCam::MODE_TOP_DOWN_PED, CCam::MODE_TOPDOWN,
		CCam::MODE_SNIPER, CCam::MODE_ROCKETLAUNCHER, CCam::MODE_M16_1STPERSON, CCam::MODE_1STPERSON, CCam::MODE_1STPERSON_RUNABOUT,
		CCam::MODE_SNIPER_RUNABOUT, CCam::MODE_ROCKETLAUNCHER_RUNABOUT, CCam::MODE_M16_1STPERSON_RUNABOUT, CCam::MODE_FIGHT_CAM_RUNABOUT, CCam::MODE_BEHINDBOAT,
	};
	CPlayerPed *player = FindPlayerPed();
	int32 frame = gFrame - gScenarioFrame - 1;
	if(frame < 0 || player == nil)
		return;
	if(frame % EVERY == 0){
		int32 n = frame / EVERY % (ARRAY_SIZE(modes) * 6 / 5);
		DebugCamMode = n % 6 == 5 ? CCam::MODE_NONE : modes[n - n/6];
		if(gTrace)
			fprintf(gTrace, "# cams: frame %d, mode %d\n", gFrame, DebugCamMode);
	}
	const CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
	gCamsHash.I32(cam.Mode);
	gCamsHash.Vec(cam.Source);
	gCamsHash.Vec(cam.Front);
	gCamsHash.Vec(TheCamera.GetPosition());
}

// A ped exactly here, also where SpawnPed finds no room.
static CPed*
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
static bool gOpenDoors;

static void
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

static void
UpdateRollDoor(void)
{
	CVehicle *veh = FindPlayerVehicle();
	if(gFrame % ROLL_CYCLE != 5 || veh == nil || !veh->IsCar() || veh->pDriver != FindPlayerPed())
		return;
	((CAutomobile*)veh)->Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_SWINGING);
}

static void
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

static void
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

// "runover" and "smash": a car of their own that is thrown at peds and at objects.
static CVehicle *gRam;

static bool
ThrowCar(CVector pos, CVector speed, float heading, float pitch)
{
	if(gRam == nil){
		CStreaming::RequestModel(MI_TAXI, STREAMFLAGS_DONT_REMOVE);
		CStreaming::LoadAllRequestedModels(false);
		if(!CStreaming::HasModelLoaded(MI_TAXI))
			return false;
		gRam = new CAutomobile(MI_TAXI, MISSION_VEHICLE);
		gRam->SetPosition(pos);
		gRam->RegisterReference((CEntity**)&gRam);
		CWorld::Add(gRam);
	}
	gRam->Teleport(pos);
	gRam->SetOrientation(pitch, 0.0f, heading);
	gRam->SetStatus(STATUS_ABANDONED);
	gRam->m_fHealth = 1000.0f;
	if(gRam->GetIsStatic()){
		gRam->SetIsStatic(false);
		gRam->AddToMovingList();
	}
	gRam->SetMoveSpeed(speed);
	return true;
}

static float
HeadingOf(const CVector &dir)
{
	return Atan2(-dir.x, dir.y);
}

static CVehicle*
FindMovingTrain(void)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	CVehicle *nearest = nil;
	float best = 100000.0f;
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *veh = pool->GetSlot(i);
		if(veh == nil || !veh->IsTrain() || veh->GetStatus() != STATUS_TRAIN_MOVING || !((CTrain*)veh)->m_bIsFirstWagon)
			continue;
		float dist = (veh->GetPosition() - FindPlayerCoors()).Magnitude();
		if(dist < best){
			best = dist;
			nearest = veh;
		}
	}
	return nearest;
}

// "runover": every 60 frames a ped is hit: by a car whose front points up, from the right, from the
// left and straight, and by a train.
static int32 gRunOverNo;

static bool
HitPedWithTrain(void)
{
	CVehicle *train = FindMovingTrain();
	if(train == nil)
		return false;
	const CColBox &box = train->GetColModel()->boundingBox;
	CVector pos = train->GetPosition() + train->GetForward()*(box.max.y + 0.5f) + train->GetMoveSpeed()*CTimer::GetTimeStep();
	pos.z += box.min.z + 1.0f;
	CPed *ped = AddPedAt(pos);
	WatchPed(ped);
	return ped != nil;
}

static bool
HitPedWithCar(CPlayerPed *player, int32 kind)
{
	if(gRam) // out of the way of the next ped
		gRam->Teleport(PlaceAround(player, 25.0f, PI) + CVector(0.0f, 0.0f, 5.0f));
	CPed *ped = nil;
	for(int32 i = 0; i < 12 && ped == nil; i++)
		ped = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 7.0f + i%3*2.0f, (i&1 ? -0.3f : 0.3f)*(i/2)));
	if(ped == nil)
		return false;
	CVector fwd = player->GetForward();
	CVector right = player->GetRight();
	CVector size = CModelInfo::GetColModel(MI_TAXI)->boundingBox.max;
	float heading = HeadingOf(fwd);
	WatchPed(ped);
	CVector pos = ped->GetPosition() - CVector(0.0f, 0.0f, 0.3f);
	if(kind == 1 || kind == 2){
		// faces the side of the car, or turns its back to it: only then does the game look at the arm
		ped->m_fRotationCur = ped->m_fRotationDest = HeadingOf(gRunOverNo & 1 ? right : -1.0f*right);
		ped->SetHeading(ped->m_fRotationCur);
	}
	switch(kind){
	case 0: return ThrowCar(pos - fwd*(size.y + 0.9f) + CVector(0.0f, 0.0f, 0.3f), fwd*0.6f, heading, 0.25f);
	case 1: return ThrowCar(pos - right*(size.x + 0.7f), fwd*0.1f + right*0.7f, heading, 0.0f);
	case 2: return ThrowCar(pos + right*(size.x + 0.7f), fwd*0.1f - right*0.7f, heading, 0.0f);
	default: return ThrowCar(pos - fwd*(size.y + 0.9f), fwd*0.6f, heading, 0.0f);
	}
}

static void
UpdateRunOver(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || !player->IsPedInControl() || gFrame % 60 != 0)
		return;
	// more from the sides: which arm is hit shows in one of four deaths only
	static const int32 kinds[] = { 0, 1, 2, 4, 1, 2, 3, 1, 2, 4 };
	int32 kind = kinds[gRunOverNo++ % ARRAY_SIZE(kinds)];
	bool ok = kind == 4 ? HitPedWithTrain() : HitPedWithCar(player, kind);
	if(gTrace)
		fprintf(gTrace, "# runover %d at frame %d: %s\n", kind, gFrame, ok ? "ok" : "no room");
}

// "smash": every 40 frames a car hits an object that breaks in one of the ways that the game knows,
// also those that no object in the game's data has.
static const struct Smash { const char *name; int32 effect; bool again; } aSmashes[] = {
	{ "trafficcone", 0, false }, { "cardboardbox", 0, false }, { "woodenbox", 0, false }, { "smashbar", 0, false }, { "trafficcone", DAMAGE_EFFECT_SMASH_BARPOST_COMPLETELY, false },
	{ "trafficcone", DAMAGE_EFFECT_SPLIT_MODEL, false }, { "woodenbox", DAMAGE_EFFECT_SMASH_COMPLETELY, false },
	{ "woodenbox", DAMAGE_EFFECT_CHANGE_THEN_SMASH, false }, { "woodenbox", DAMAGE_EFFECT_CHANGE_THEN_SMASH, true },
	{ "bodycast", 0, false }, { "bodycast", 0, true }, { "wastebin", 0, false }
};
static bool gSmash;
static int32 gSmashNo;
static CObject *gSmashed;

static bool
PlaceObjectToSmash(const Smash &smash, CVector pos)
{
	int id;
	if(CModelInfo::GetModelInfo(smash.name, &id) == nil)
		return false;
	CStreaming::RequestModel(id, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	bool found;
	pos.z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &found);
	if(!found || !CStreaming::HasModelLoaded(id))
		return false;
	CObject *object = new CObject(id, true);
	object->ObjectCreatedBy = TEMP_OBJECT;
	object->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 3000;
	CObject::nNoTempObjects++;
	if(smash.effect)
		object->m_nCollisionDamageEffect = smash.effect;
	object->SetPosition(pos + CVector(0.0f, 0.0f, object->GetDistanceFromCentreOfMassToBaseOfModel()));
	object->SetOrientation(0.0f, 0.0f, 0.0f);
	CWorld::Add(object);
	gSmashed = object;
	object->RegisterReference((CEntity**)&gSmashed);
	return true;
}

static void
UpdateSmash(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || !player->IsPedInControl() || gFrame % 40 != 0)
		return;
	const Smash &smash = aSmashes[gSmashNo++ % ARRAY_SIZE(aSmashes)];
	bool ok = smash.again ? gSmashed != nil : PlaceObjectToSmash(smash, PlaceAround(player, 9.0f, 0.0f));
	if(ok){
		CVector right = player->GetRight();
		float gap = CModelInfo::GetColModel(MI_TAXI)->boundingBox.max.y + 1.5f;
		CVector pos = gSmashed->GetPosition() - right*gap;
		pos.z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, nil) + 0.8f;
		ok = ThrowCar(pos, right*0.7f, HeadingOf(right), 0.0f);
	}
	if(gTrace)
		fprintf(gTrace, "# smash %s %d at frame %d: %s\n", smash.name, smash.effect, gFrame, ok ? "ok" : "no room");
}

// "bullets": every 40 frames a sniper's bullet flies at a ped, at a car, at an object and at
// the same ped, now dead. The same call as when the player shoots the sniper rifle.
static CPed *gShotPed;

static void
ShootAt(CPlayerPed *player, CEntity *target)
{
	CVector from = player->GetPosition() + player->GetForward()*1.0f;
	CVector to = target->GetPosition();
	if(target->IsPed() && ((CPed*)target)->DyingOrDead()){ // lies on the ground: from above, at its body
		((CPed*)target)->m_pedIK.GetComponentPosition(to, PED_MID);
		from = to + CVector(1.0f, 0.5f, 2.0f);
	}
	CVector dir = to - from;
	dir.Normalise();
	CBulletInfo::AddBullet(player, WEAPONTYPE_SNIPERRIFLE, from, dir*8.0f);
}

static void
UpdateBullets(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % 40 != 0)
		return;
	CEntity *target = nil;
	switch(gFrame / 40 % 4){
	case 0:
		target = gShotPed = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 6.0f, 0.0f));
		if(gShotPed)
			gShotPed->RegisterReference((CEntity**)&gShotPed);
		WatchPed(gShotPed);
		break;
	case 1: target = SpawnParkedCar(MI_IDAHO, PlaceAround(player, 9.0f, 0.4f)); break;
	case 3: target = gShotPed; break; // dead by now
	case 2:
		if(PlaceObjectToSmash(aSmashes[gFrame / 160 % 2 ? 2 : ARRAY_SIZE(aSmashes) - 1], PlaceAround(player, 5.0f, -0.4f)))
			target = gSmashed;
		break;
	}
	if(target)
		ShootAt(player, target);
}

// "roadblocks": the player's car is put beside every road block in turn, where the police then always
// put up a road block, with the cars of wanted level 3 to 6. "roadblocks" needs a car.
static bool gRoadBlocks;
static int32 gRoadBlockNo;

// "shots": a ped with a pistol shoots at a ped that lies dead, and with a shotgun at an object, over and
// over again.
static CPed *gGunman, *gDeadPed;

static bool
ShootWith(eWeaponType type, CEntity *target, const CVector &offset)
{
	CWeapon weapon;
	weapon.Initialise(type, 10);
	CVector source = target->GetPosition() + offset;
	gGunman->m_wepAccuracy = 100;
	gGunman->m_pPointGunAt = target;
	uint32 flags = gGunman->m_pedIK.m_flags;
	gGunman->m_pedIK.m_flags |= CPedIK::GUN_POINTED_SUCCESSFULLY;
	bool fired = weapon.Fire(gGunman, &source);
	gGunman->m_pedIK.m_flags = flags;
	gGunman->m_pPointGunAt = nil;
	return fired;
}

static void
UpdateShots(void)
{
	enum { CYCLE = 200, SHOTS_FROM = 120, OBJECT = 40 };
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle)
		return;
	int32 step = gFrame % CYCLE;
	if(gGunman == nil && step == 0){
		// of another type than the dead ped: bullets do nothing between two peds of the same type
		gGunman = SpawnPed(PEDTYPE_CRIMINAL, MI_MALE01, PlaceAround(player, 4.0f, HALFPI));
		if(gGunman){
			gGunman->CharCreatedBy = MISSION_CHAR;
			gGunman->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
			gGunman->RegisterReference((CEntity**)&gGunman);
		}
	}
	if(gGunman == nil)
		return;
	const char *what = nil;
	bool fired = false;
	if(step == 0){
		gDeadPed = nil;
		for(int32 i = 0; i < 8 && gDeadPed == nil; i++)
			gDeadPed = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 5.0f + i/4*2.0f, i*HALFPI + 0.5f));
		WatchPed(gDeadPed);
		if(gDeadPed){
			gDeadPed->RegisterReference((CEntity**)&gDeadPed);
			// a pistol lets it fall on its face, a shotgun from the front on its back
			gDeadPed->InflictDamage(gGunman, gFrame / CYCLE & 1 ? WEAPONTYPE_SHOTGUN : WEAPONTYPE_COLT45, 1000.0f, PEDPIECE_TORSO, 0);
		}
	}else if(step >= SHOTS_FROM && step % 20 == 0 && gDeadPed){
		what = gDeadPed->Dead() ? "the dead ped" : "the dying ped";
		fired = ShootWith(WEAPONTYPE_COLT45, gDeadPed, CVector(1.0f, 0.5f, 2.0f));
	}else if(step == OBJECT){
		if(PlaceObjectToSmash(aSmashes[2], PlaceAround(player, 6.0f, 0.0f)) && gSmashed){
			what = "an object";
			fired = ShootWith(WEAPONTYPE_SHOTGUN, gSmashed, CVector(2.0f, 1.0f, 0.0f));
		}
	}
	if(gTrace && what)
		fprintf(gTrace, "# shot at %s at frame %d: %d\n", what, gFrame, fired);
}

// "rub": loose objects are thrown past a ped, so that they scrape along it, and a ped is pushed along
// loose objects. "meet": two mission peds walk towards each other, or one towards one that stands.
static bool gRub, gMeet, gSigns, gEffects, gGlass, gOnlook, gFollow, gScrape, gErrand, gAttack;

static void
UpdateRub(void)
{
	static const Smash bin = { "wastebin", 0, false };
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % 40 != 0)
		return;
	int32 turn = gFrame / 40;
	CPed *ped = AddPedAt(PlaceAround(player, 5.0f, (turn & 3)*HALFPI));
	bool ok = false;
	if(ped){
		CVector fwd = player->GetForward();
		CVector right = player->GetRight();
		float side = turn & 1 ? 0.35f : -0.35f;
		ok = PlaceObjectToSmash(bin, ped->GetPosition() - fwd*1.5f + right*side) && gSmashed;
		if(ok){
			if(((CObject*)gSmashed)->GetIsStatic()){
				((CObject*)gSmashed)->SetIsStatic(false);
				((CObject*)gSmashed)->AddToMovingList();
			}
			if(turn & 2)
				ped->SetMoveSpeed(-0.3f*fwd);
			else
				((CObject*)gSmashed)->SetMoveSpeed(0.4f*fwd + CVector(0.0f, 0.0f, 0.05f));
		}
	}
	if(gTrace)
		fprintf(gTrace, "# rub %d at frame %d: %s\n", turn & 3, gFrame, ok ? "ok" : "no room");
}

static void
UpdateMeet(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % 120 != 0)
		return;
	int32 turn = gFrame / 120;
	CVector mid = PlaceAround(player, 6.0f, (turn & 3)*HALFPI);
	CVector along = player->GetRight()*1.5f;
	CPed *a = AddPedAt(mid - along);
	CPed *b = AddPedAt(mid + along);
	if(a && b){
		a->CharCreatedBy = b->CharCreatedBy = MISSION_CHAR;
		a->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, a->GetPosition() + along*8.0f);
		if(turn & 1)
			b->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, b->GetPosition() - along*8.0f);
		else
			b->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
	}
	if(gTrace)
		fprintf(gTrace, "# meet %d at frame %d: %s\n", turn & 1, gFrame, a && b ? "ok" : "no room");
}

// "scrape": every 30 frames, in the first 1080 frames, the friction between two peds, a ped and an object,
// or an object and a ped, when the first moves past the second: with a loose and with a tight limit, and
// when the second is the faster one.
static void
UpdateScrape(void)
{
	static const Smash bin = { "wastebin", 0, false };
	static const float speeds[][2] = { { 0.2f, 0.0f }, { 0.2f, -0.1f }, { 0.05f, 0.2f } };
	static const float limits[] = { 1000.0f, 0.5f };
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % 30 != 0 || gFrame >= 1080)
		return;
	int32 turn = gFrame / 30;
	int32 pair = turn % 3;
	const float *speed = speeds[turn / 3 % ARRAY_SIZE(speeds)];
	float limit = limits[turn / 9 % ARRAY_SIZE(limits)];
	CVector right = player->GetRight();
	CVector fwd = player->GetForward();
	CVector pos = PlaceAround(player, 5.0f, (turn & 3)*HALFPI);
	CPhysical *a = nil, *b = nil;
	CPhysical *ped = AddPedAt(pos);
	if(pair == 0){
		a = ped;
		b = AddPedAt(pos + right*1.2f);
	}else if(ped && PlaceObjectToSmash(bin, pos + right*1.2f) && gSmashed){
		if(gSmashed->GetIsStatic()){
			gSmashed->SetIsStatic(false);
			gSmashed->AddToMovingList();
		}
		a = pair == 1 ? ped : gSmashed;
		b = pair == 1 ? gSmashed : ped;
	}
	bool rubbed = false;
	if(a && b){
		WatchPed((CPed*)ped);
		a->SetMoveSpeed(fwd*speed[0]);
		b->SetMoveSpeed(fwd*speed[1]);
		CColPoint point;
		point.point = (a->GetPosition() + b->GetPosition())*0.5f;
		point.normal = a->GetPosition() - b->GetPosition();
		point.normal.Normalise();
		rubbed = a->ApplyFriction(b, limit, point);
	}
	if(gTrace)
		fprintf(gTrace, "# scrape %d at frame %d: %s %d\n", turn % 18, gFrame, a && b ? "ok" : "no room", rubbed);
}

extern CScrollBar aScrollBars[11];
extern CTowerClock aTowerClocks[2];
extern CDigitalClock aDigitalClocks[3];

// "signs": the signs with running text and the clocks of the city stand in front of the camera, near and
// far. A sign picks its first message after 16 frames, at random.
static void
UpdateSigns(void)
{
	enum { SIGN_FRAMES = 60, NUM_SIGNS = 11, NUM_KINDS = 7, NUM_TOWER = 2, NUM_DIGITAL = 3 };
	if(gFrame % SIGN_FRAMES != 0)
		return;
	static const int16 weathers[] = { WEATHER_SUNNY, WEATHER_FOGGY, WEATHER_RAINY };
	int32 turn = gFrame / SIGN_FRAMES;
	CWeather::ForceWeatherNow(weathers[turn / 5 % ARRAY_SIZE(weathers)]);
	CClock::SetGameClock((uint8)(turn * 5 % 24), (uint8)(turn * 7 % 60));
	CStats::IndustrialPassed = turn / 3 % 3 >= 1;
	CStats::CommercialPassed = turn / 3 % 3 == 2;
	CMenuManager::m_PrefsLanguage = turn / 4 & 1 ? CMenuManager::LANGUAGE_FRENCH : CMenuManager::LANGUAGE_AMERICAN;
	CVector fwd = TheCamera.GetForward();
	CVector right = CrossProduct(fwd, CVector(0.0f, 0.0f, 1.0f));
	right.Normalise();
	CVector cam = TheCamera.GetPosition();
	int32 i;
	for(i = 0; i < NUM_SIGNS; i++){
		// the last four keep their text, so that some messages run to their end
		if(i >= NUM_KINDS && turn % 12 != 0)
			continue;
		float dist = (turn + i) % 5 == 4 ? 85.0f : 12.0f + i;
		CVector pos = cam + fwd*dist - right*(dist*0.4f) + CVector(0.0f, 0.0f, (i - 5)*0.8f);
		aScrollBars[i].Init(pos, (uint8)(i % NUM_KINDS), right.x*dist*0.02f, right.y*dist*0.02f, dist*0.01f,
			(uint8)(255 - 20*i), (uint8)(20*i), 128, 0.3f);
	}
	for(i = 0; i < NUM_TOWER; i++)
		aTowerClocks[i].Init(cam + fwd*((turn + i) % 3 == 2 ? 70.0f : 10.0f) + right*(i*2.0f - 1.0f),
			right.x, right.y, 200, (uint8)(100*i), 0, 80.0f, 2.0f);
	for(i = 0; i < NUM_DIGITAL; i++)
		aDigitalClocks[i].Init(cam + fwd*((turn + i) % 3 == 2 ? 85.0f : 12.0f) + right*(i*4.0f - 6.0f),
			right.x, right.y, (uint8)(80*i), 255, 0, 100.0f, 0.8f);
}

// "effects": every 30 frames another lasting particle effect starts in front of the camera, in each size.
static void
UpdateEffects(void)
{
	enum { EFFECT_FRAMES = 30, NUM_EFFECTS = POBJECT_CATALINAS_SHOTGUNFLASH + 1 };
	if(gFrame % EFFECT_FRAMES != 0)
		return;
	static const float sizes[] = { 1.0f, 0.0f, 0.4f, 2.0f };
	static const CVector targets[] = { CVector(0.0f, 0.0f, 0.1f), CVector(0.05f, 0.03f, 0.08f), CVector(0.0f, 0.0f, 0.0f) };
	int32 turn = gFrame / EFFECT_FRAMES;
	int32 round = turn / NUM_EFFECTS;
	RwRGBA color = { (uint8)(round * 60), 200, 255, 255 };
	if(round == 0) // the colour of the effect itself
		color.red = color.green = color.blue = color.alpha = 0;
	CVector pos = TheCamera.GetPosition() + TheCamera.GetForward()*(turn % 11 == 10 ? 120.0f : 8.0f);
	CParticleObject::AddObject((uint16)(turn % NUM_EFFECTS), pos, targets[round % ARRAY_SIZE(targets)],
		sizes[round % ARRAY_SIZE(sizes)], turn % 7 == 6 ? 4000 : 1200, color, true);
}

// "glass": every 70 frames a window breaks or cracks, in each way that the game knows.
static void
UpdateGlass(void)
{
	enum { GLASS_FRAMES = 70 };
	static const Smash panes[] = { { "glassfx1", 0, false }, { "glassfx3", 0, false }, { "glassfx55", 0, false } };
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % GLASS_FRAMES != 0)
		return;
	int32 turn = gFrame / GLASS_FRAMES;
	bool ok = PlaceObjectToSmash(panes[turn / 6 % ARRAY_SIZE(panes)], PlaceAround(player, 6.0f, 0.2f));
	if(ok){
		CVector fwd = player->GetForward();
		CVector pos = gSmashed->GetPosition();
		switch(turn % 6){
		case 0: CGlass::WindowRespondsToCollision(gSmashed, 400.0f, fwd*0.2f, pos, false); break;
		case 1: CGlass::WindowRespondsToCollision(gSmashed, 100.0f, fwd*0.1f, pos, false); break;
		case 2: CGlass::WindowRespondsToSoftCollision(gSmashed, 60.0f); break;
		case 3:
			for(int32 i = 0; i < 12; i++)
				CGlass::WasGlassHitByBullet(gSmashed, pos);
			break;
		case 4: CGlass::WindowRespondsToExplosion(gSmashed, pos + fwd*4.0f); break;
		case 5: CGlass::WindowRespondsToExplosion(gSmashed, pos + fwd*20.0f); break;
		}
	}
	if(gTrace)
		fprintf(gTrace, "# glass %d at frame %d: %s\n", turn % 6, gFrame, ok ? "ok" : "no room");
}

// "onlook": every 300 frames peds around the player investigate one event each: a fire with and without a
// camera, a dead ped, an accident, a stall, and some walk or run there first or find the place taken.
static void
UpdateOnlook(void)
{
	enum { ONLOOK_FRAMES = 300 };
	static const struct { eEventType event; float dist; bool camera, taken; } onlookers[] = {
		{ EVENT_FIRE, 2.0f, true, false }, { EVENT_FIRE, 2.0f, false, false }, { EVENT_DEAD_PED, 2.0f, false, false },
		{ EVENT_HIT_AND_RUN, 7.0f, false, false }, { EVENT_ICECREAM, 2.0f, false, false }, { EVENT_SHOPSTALL, 5.0f, false, false },
		{ EVENT_EXPLOSION, 12.0f, true, false }, { EVENT_ICECREAM, 5.0f, false, true }, { EVENT_ASSAULT, 2.0f, false, false },
		{ EVENT_ICECREAM, 4.0f, false, false }
	};
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % ONLOOK_FRAMES != 0)
		return;
	int32 turn = gFrame / ONLOOK_FRAMES;
	for(int32 i = 0; i < ARRAY_SIZE(onlookers); i++){
		float angle = i*TWOPI/ARRAY_SIZE(onlookers);
		CPed *ped = AddPedAt(PlaceAround(player, 6.0f, angle));
		if(ped == nil)
			continue;
		CVector place = PlaceAround(player, 6.0f + onlookers[i].dist, angle);
		CPed *other = onlookers[i].taken ? AddPedAt(place) : nil;
		if(other)
			other->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
		ped->bHasACamera = onlookers[i].camera;
		ped->m_pEventEntity = player;
		player->RegisterReference(&ped->m_pEventEntity);
		ped->SetInvestigateEvent(onlookers[i].event, place, onlookers[i].dist > 3.0f ? 0.3f : 3.0f, i & 1 ? 9500 : 7000, angle);
		if(i == turn % ARRAY_SIZE(onlookers))
			WatchPed(ped);
	}
}

// "follow": every 70 frames a ped follows a leader who does something else each time.
enum { FOLLOW_WAIT, FOLLOW_WALK, FOLLOW_ATTACK, FOLLOW_DEAD, FOLLOW_CAR, FOLLOW_PLAYER, FOLLOW_TAXI, FOLLOW_FORMATION,
	FOLLOW_FAR, FOLLOW_ALONE, FOLLOW_CLEAR, FOLLOW_GUARD, FOLLOW_WARP, FOLLOW_FIGHT, FOLLOW_DRIVER, FOLLOW_RIDE, NUM_FOLLOWS };
static CPed *gLeader, *gFollower;
static CPed *gFollowPeds[12];

static void
KeepPed(CPed *&place, CPed *ped)
{
	place = ped;
	if(ped)
		ped->RegisterReference((CEntity**)&place);
}

// The peds of the last turn go away, unless they sit in a car.
static void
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

static CVehicle*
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

static void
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

static CVehicle *gErrandCar;

// The car of the last turn makes room, with whoever sits in it, unless somebody is getting in or out.
static void
RemoveErrandCar(void)
{
	CVehicle *car = gErrandCar;
	gErrandCar = nil;
	if(car == nil || car->m_nNumGettingIn != 0 || car->m_nGettingInFlags != 0 || car->m_nGettingOutFlags != 0)
		return;
	CWorld::Remove(car);
	delete car;
}

static CVehicle*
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

static CVehicle*
FindRoomForFourDoors(CPed *ped)
{
	return FindRoomForCar(ped, MI_KURUMA);
}

// On its feet at once: a ped that still falls does nothing.
static CPed*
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

static void
SeatPed(CPed *ped, CVehicle *car, eObjective seat)
{
	ped->SetObjective(seat, car);
	ped->WarpPedIntoCar(car);
	if(seat == OBJECTIVE_ENTER_CAR_AS_PASSENGER)
		car->m_nNumPassengers++;
	ped->m_objective = ped->m_prevObjective = OBJECTIVE_NONE; // SetObjective waits until the ped is out again
}

static void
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

static void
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

static void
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

// "dents": a parked car gets a blow on each of its pieces, first a light and then a hard one, then the next car comes:
// normal and sturdy ones, a buggy whose engine shows its health, a security van, and cars that only the player damages.
static void
DentCar(CAutomobile *car, int32 blow, int32 round)
{
	enum { NUM_PIECES = CAR_PIECE_WINDSCREEN - CAR_PIECE_BONNET + 1 };
	static const float impulses[] = { 26.0f, 60.0f, 140.0f };
	static const int32 nodes[] = { CAR_BONNET, CAR_BOOT, CAR_BUMP_FRONT, CAR_BUMP_REAR, CAR_DOOR_LF, CAR_DOOR_RF, CAR_DOOR_LR,
		CAR_DOOR_RR, CAR_WING_LF, CAR_WING_RF, CAR_WING_LR, CAR_WING_RR, CAR_WHEEL_LF, CAR_WHEEL_RF, CAR_WHEEL_LB, CAR_WHEEL_RB,
		CAR_WINDSCREEN };
	if(car->m_aCarNodes[nodes[blow % NUM_PIECES]] == nil)
		return; // no collision reports a piece that the car does not have
	CEntity *player = FindPlayerPed();
	car->bOnlyDamagedByPlayer = round % 3 == 2;
	car->m_pDamageEntity = blow % 5 == 4 ? nil : player;
	if(car->m_pDamageEntity)
		car->m_pDamageEntity->RegisterReference(&car->m_pDamageEntity);
	car->VehicleDamage(impulses[blow / NUM_PIECES], CAR_PIECE_BONNET + blow % NUM_PIECES);
}

// Nothing else in the trace says which pieces are dented, open or gone.
static void
HashDents(void)
{
	if(gErrandCar == nil)
		return;
	CDamageManager &damage = ((CAutomobile*)gErrandCar)->Damage;
	gDentHash.I32(damage.GetEngineStatus());
	for(int32 i = 0; i < 4; i++){
		gDentHash.I32(damage.GetWheelStatus(i));
		gDentHash.I32(damage.GetLightStatus((eLights)i));
	}
	for(int32 i = 0; i < 6; i++)
		gDentHash.I32(damage.GetDoorStatus(i));
	for(int32 i = 0; i < 7; i++)
		gDentHash.I32(damage.GetPanelStatus(i));
}

static void
UpdateDents(void)
{
	enum { DENT_FRAMES = 3, NUM_BLOWS = 3*(CAR_PIECE_WINDSCREEN - CAR_PIECE_BONNET + 1) };
	static const int32 models[] = { MI_KURUMA, MI_BFINJECT, MI_SECURICA, MI_TAXI };
	static int32 round, blow;
	HashDents();
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % DENT_FRAMES != 0)
		return;
	if(gErrandCar == nil || blow == NUM_BLOWS){
		RemoveErrandCar();
		blow = 0;
		CAutomobile *next = (CAutomobile*)FindRoomForCar(player, models[round % ARRAY_SIZE(models)]);
		if(gTrace)
			fprintf(gTrace, "# dents %d at frame %d: %s\n", round, gFrame, next ? "ok" : "no room");
		if(next == nil)
			return;
		next->bMoreResistantToDamage = round / ARRAY_SIZE(models) % 2 == 1;
		if(next->GetModelIndex() == MI_BFINJECT)
			next->m_fHealth = 620.0f;
		round++;
		return;
	}
	DentCar((CAutomobile*)gErrandCar, blow++, round - 1);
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

static void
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

static void
UpdateRoadBlocks(void)
{
	enum { BLOCK_FRAMES = 60, BLOCK_STEP = 7 };
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || !player->bInVehicle || CRoadBlocks::NumRoadBlocks == 0 || gFrame % BLOCK_FRAMES != 0)
		return;
	static const int32 wanted[] = { 3, 4, 5, 6 };
	static const int32 models[] = { MI_ENFORCER, MI_SWAT, MI_FBICAR, MI_FBI, MI_BARRACKS, MI_ARMY };
	for(int32 i = 0; i < ARRAY_SIZE(models); i++)
		CStreaming::RequestModel(models[i], STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	player->SetWantedLevel(wanted[gRoadBlockNo / 2 % ARRAY_SIZE(wanted)]);
	player->m_pWanted->m_RoadblockDensity = 128; // the game's own values are a chance of 1 in 10
	player->m_fHealth = 100.0f;
	player->m_pMyVehicle->m_fHealth = 1000.0f;
	int32 no = gRoadBlockNo++ * BLOCK_STEP % CRoadBlocks::NumRoadBlocks;
	CVector pos = ThePaths.m_mapObjects[CRoadBlocks::RoadBlockObjects[no]]->GetPosition();
	bool ok = ScenarioTeleport(pos + CVector(30.0f, 0.0f, 0.0f));
	if(gTrace)
		fprintf(gTrace, "# road block %d at frame %d: %s\n", no, gFrame, ok ? "ok" : "FAILED");
}

static CRunningScript*
RunningMission(void)
{
	for(CRunningScript *s = CTheScripts::pActiveScripts; s; s = s->next)
		if(s->m_bMissionFlag)
			return s;
	return nil;
}

static bool
PlayerIsFree(void)
{
	CPlayerPed *player = FindPlayerPed();
	return player && !player->DyingOrDead() && !CPad::GetPad(0)->ArePlayerControlsDisabled() && !CCutsceneMgr::IsRunning();
}

// The mission goes to its own clean-up, as CRunningScript::DoDeatharrestCheck sends it after an arrest.
static void
FailMission(CRunningScript *s)
{
	if(!s->m_bDeatharrestEnabled || s->m_bDeatharrestExecuted || s->m_nStackPointer == 0)
		return;
	s->m_nStackPointer = 0;
	s->m_nIp = s->m_anStack[0];
	s->m_nWakeTime = 0;
	s->m_bDeatharrestExecuted = true;
	*(int32*)&CTheScripts::ScriptSpace[CTheScripts::OnAMissionFlag] = 0;
	if(gTrace)
		fprintf(gTrace, "# ambulance: %.8s ends in frame %d\n", s->m_abScriptName, gFrame);
}

// Patients first, while there is a seat for them, then the hospital.
static bool
FindNextCall(CVehicle *veh, CVector &pos)
{
	bool found = false;
	for(int32 i = 0; i < NUMRADARBLIPS; i++){
		const sRadarTrace &blip = CRadar::ms_RadarTrace[i];
		if(!blip.m_bInUse)
			continue;
		if(blip.m_eBlipType == BLIP_CHAR && veh->m_nNumPassengers < veh->m_nNumMaxPassengers){
			CPed *patient = CPools::GetPedPool()->GetAt(blip.m_nEntityHandle);
			if(patient && !patient->bInVehicle){
				pos = patient->GetPosition();
				return true;
			}
		}
		if(blip.m_eBlipType == BLIP_COORD && blip.m_eRadarSprite == RADAR_SPRITE_NONE){
			pos = blip.m_vecPos;
			found = true;
		}
	}
	return found;
}

static void
AskForAmbulanceMission(void)
{
	CRunningScript *mission = RunningMission();
	gAskForCall = mission == nil && FindPlayerVehicle();
	if(mission && strcmp(mission->m_abScriptName, "ambulan") == 0){
		gOnCall = true;
		gCallAge = 0;
		if(gTrace)
			fprintf(gTrace, "# ambulance: starts in frame %d\n", gFrame);
		return;
	}
	if(mission && !mission->m_bDeatharrestExecuted){
		if(gFrame % 10 == 0 && PlayerIsFree())
			FailMission(mission);
		return;
	}
	// At once: the clean-up leaves the player on foot at the place where the story mission starts again.
	CPlayerPed *player = FindPlayerPed();
	if(!player->bInVehicle && !player->DyingOrDead())
		ScenarioCar("ambulan");
}

static void
UpdateAmbulance(void)
{
	CVehicle *veh = FindPlayerVehicle();
	if(!gOnCall){
		AskForAmbulanceMission();
		return;
	}
	gAskForCall = false;
	if(RunningMission() == nil || veh == nil){
		gOnCall = false;
		if(gTrace)
			fprintf(gTrace, "# ambulance: over in frame %d\n", gFrame);
		return;
	}
	if(++gCallAge < AMBULANCE_WAIT + AMBULANCE_DRIVE)
		return;
	CVector pos;
	if(!FindNextCall(veh, pos))
		return;
	gCallAge = 0;
	CStreaming::LoadScene(pos);
	veh->Teleport(pos + CVector(4.0f, 0.0f, 1.0f));
	TurnPlayer(0.0f);
	if(gTrace)
		fprintf(gTrace, "# ambulance: frame %d at %.1f,%.1f,%.1f with %d\n", gFrame, pos.x, pos.y, pos.z, veh->m_nNumPassengers);
}

// "ini=empty": the settings are read again from a file that has none of them.
static void
ReadEmptyIni(void)
{
#ifdef _WIN32
	char path[300];
	snprintf(path, sizeof(path), "%s\\re3.ini", CHarness::GetUserFilesFolder());
	FILE *f = fopen(path, "w");
	if(f == nil)
		return;
	fputs("[Empty]\nNothing = 0\n", f);
	fclose(f);
	SetCurrentDirectoryA(CHarness::GetUserFilesFolder());
	LoadINISettings();
	SetCurrentDirectoryA(gStartDir);
	CHarness::ApplySettingsOverrides();
#endif
}

// "islands=medium|high": every 300 frames the player is on the next island. The game finds out
// itself that the level is another one, as when crossing a bridge; every second time the scene
// is loaded at once, as after a script moves the player.
static void
GoToNextIsland(void)
{
	static const CVector places[] = {
		CVector(400.0f, -700.0f, 20.0f), CVector(-1110.0f, -88.0f, 20.0f), CVector(905.0f, -686.0f, 20.0f)
	};
	static int32 next;
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle)
		return;
	CVector place = places[next % ARRAY_SIZE(places)];
	bool atOnce = next % 2 != 0;
	next++;
	if(atOnce)
		ScenarioTeleport(place);
	else{
		int32 node = ThePaths.FindNodeClosestToCoors(place, 0, 400.0f, false, false);
		if(node < 0)
			return;
		player->Teleport(ThePaths.m_pathNodes[node].GetPosition() + CVector(0.0f, 0.0f, 1.0f));
	}
	if(gTrace)
		fprintf(gTrace, "# islands: frame %d to %.0f,%.0f%s\n", gFrame, place.x, place.y, atOnce ? " at once" : "");
}

// "route": every 200 frames the player on foot walks to a point 15 to 40 m away on the path the
// game searches, as after the script command CHAR_FOLLOW_PATH.
static bool gRoute;
static int32 gRouteNo;

static void
WalkRoute(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || player->m_fHealth <= 0.0f)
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
static bool gBlasts;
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
		while(CExplosion::AddExplosion(nil, player, EXPLOSION_GRENADE, pos, 0))
			;
		return;
	}
	CEntity *victim = kinds[k] == EXPLOSION_CAR_QUICK ? FindAnyBoat() : nil;
	if(victim)
		pos = victim->GetPosition();
	if(k == ARRAY_SIZE(kinds) - 1)
		pos.z = -90.0f; // no ground there: this one goes out again
	CExplosion::AddExplosion(victim, player, kinds[k], pos, 0);
}

// "escort": a boat with a driver follows the player's boat, as BOAT_GOTO_COORDS makes it.
static bool gEscort;
static CBoat *gEscortBoat;

static void
UpdateEscort(void)
{
	CVehicle *own = FindPlayerVehicle();
	if(own == nil || !own->IsBoat())
		return;
	if(gEscortBoat == nil){
		CStreaming::RequestModel(MI_PREDATOR, STREAMFLAGS_DONT_REMOVE);
		CStreaming::LoadAllRequestedModels(false);
		CVector spot;
		if(!CStreaming::HasModelLoaded(MI_PREDATOR) || !FindDeepWater(own->GetPosition() + CVector(40.0f, 0.0f, 0.0f), spot))
			return;
		CBoat *boat = new CBoat(MI_PREDATOR, MISSION_VEHICLE);
		boat->SetPosition(spot + CVector(0.0f, 0.0f, 1.0f));
		boat->SetOrientation(0.0f, 0.0f, 0.0f);
		boat->SetStatus(STATUS_PHYSICS);
		CWorld::Add(boat);
		boat->SetUpDriver();
		boat->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_ASTHECROWSWIMS;
		boat->AutoPilot.m_nCruiseSpeed = 20;
		boat->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		boat->bEngineOn = true;
		gEscortBoat = boat;
		boat->RegisterReference((CEntity**)&gEscortBoat);
	}
	gEscortBoat->AutoPilot.m_vecDestinationCoors = own->GetPosition();
}

// "saves": saves the game, loads it, looks at a broken, a cut off and an empty slot, and starts a new
// game. What was written goes into the trace. The files are in a folder that this process makes new,
// so it cannot meet a save of the player; if the game's path for saves is another, the run ends at once.

static bool gSaves;
static char gSavesFolder[260];
static uint64 gSavesHash;

static void
CheckSavesFolder(void)
{
	char path[280];
	snprintf(path, sizeof(path), "%s\\GTA3sf", gSavesFolder);
	if(gSavesFolder[0] && strcmp(path, DefaultPCSaveFileName) == 0)
		return;
	if(gTrace){
		fprintf(gTrace, "# crash: the path for saves is not the run's own folder\n");
		fclose(gTrace);
	}
	TerminateProcess(GetCurrentProcess(), 3);
}

static const char*
SlotPath(int32 slot)
{
	static char path[280];
	CheckSavesFolder();
	snprintf(path, sizeof(path), "%s\\GTA3sf%d.b", gSavesFolder, slot + 1);
	return path;
}

static bool
StartSaves(void)
{
	snprintf(gSavesFolder, sizeof(gSavesFolder), "%s\\saves_p%lu_%u", CHarness::GetUserFilesFolder(),
		(unsigned long)GetCurrentProcessId(), (unsigned)GetTickCount());
	if(!CreateDirectoryA(gSavesFolder, nil)) // it must not exist yet
		return false;
	C_PcSave::SetSaveDirectory(gSavesFolder);
	CheckSavesFolder();
	gSaves = true;
	return true;
}

// Deletes the slots in the folder that StartSaves made, and the folder.
static void
RemoveSaves(void)
{
	if(!gSaves)
		return;
	for(int32 slot = 0; slot < SLOT_COUNT; slot++)
		DeleteFileA(SlotPath(slot));
	RemoveDirectoryA(gSavesFolder); // stays if it holds anything else
	gSaves = false;
}

static std::vector<uint8>
ReadSlot(int32 slot)
{
	std::vector<uint8> data;
	FILE *f = fopen(SlotPath(slot), "rb");
	if(f){
		uint8 buf[4096];
		for(size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0; )
			data.insert(data.end(), buf, buf + n);
		fclose(f);
	}
	return data;
}

static void
WriteSlot(int32 slot, const std::vector<uint8> &data, size_t size)
{
	FILE *f = fopen(SlotPath(slot), "wb");
	if(f){
		fwrite(data.data(), 1, Min(size, data.size()), f);
		fclose(f);
	}
}

// The objects are saved with their matrices, whose last bytes the game never sets: they hold what
// lay on the stack. Of a build that has other code there, they differ. They are made zero here.
static void
ClearUnsetBytes(std::vector<uint8> &data)
{
	enum { UNSET = sizeof(CCompressedMatrix) - sizeof(CVector) - 6*sizeof(int8), OBJECT = 84, HEADER = 8 };
	size_t at = 0;
	for(int32 block = 0; block < 4; block++){
		uint32 size;
		if(at + 4 > data.size())
			return;
		memcpy(&size, &data[at], 4);
		at += 4 + ((size + 3) & ~3u);
	}
	int32 n;
	if(at + 4 + HEADER > data.size())
		return;
	memcpy(&n, &data[at + 8], 4);
	for(int32 i = 0; i < n && at + 4 + HEADER + (i + 1)*OBJECT <= data.size(); i++){
		size_t first = at + 4 + HEADER + i*OBJECT + 6; // after the model and the reference
		size_t second = first + sizeof(CCompressedMatrix) + 4;
		memset(&data[first + sizeof(CCompressedMatrix) - UNSET], 0, UNSET);
		memset(&data[second + sizeof(CCompressedMatrix) - UNSET], 0, UNSET);
	}
}

// The game never saves a player who sits in a car: there is nobody to load then. As the script's
// WARP_PLAYER_FROM_CAR_TO_COORD.
static void
StepOut(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || !player->bInVehicle || player->m_pMyVehicle == nil)
		return;
	CVehicle *car = player->m_pMyVehicle;
	if(car->pDriver == player){
		car->RemoveDriver();
		car->SetStatus(STATUS_ABANDONED);
		car->bEngineOn = false;
		car->AutoPilot.m_nCruiseSpeed = 0;
	}else
		car->RemovePassenger(player);
	player->bInVehicle = false;
	player->m_pMyVehicle = nil;
	player->SetPedState(PED_IDLE);
	player->bUsesCollision = true;
	player->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	player->AddWeaponModel(CWeaponInfo::GetWeaponInfo(player->GetWeapon()->m_eWeaponType)->m_nModelId);
	player->RemoveInCarAnims();
	if(player->m_pVehicleAnim)
		player->m_pVehicleAnim->blendDelta = -1000.0f;
	player->m_pVehicleAnim = nil;
	player->SetMoveState(PEDMOVE_NONE);
	CAnimManager::BlendAnimation(player->GetClump(), player->m_animGroup, ANIM_STD_IDLE, 100.0f);
	player->RestartNonPartialAnims();
	player->Teleport(car->GetPosition() + car->GetRight()*3.0f + CVector(0.0f, 0.0f, 0.5f));
}

// "deliver": one garage behind a door of the map is each kind of garage in turn. The player brings it the right car or a
// wrong one, with and without money, wanted by the police, with a damaged, burning or upside-down car, gets out and
// walks off, or drives away again. Meanwhile the crusher of the map shuts on empty cars, and once on the player.
// The door is made lower and the waiting shorter, so that all of it fits into one run.
enum { DELIVER_PLAIN, DELIVER_POOR, DELIVER_WANTED, DELIVER_ROOF, DELIVER_FREE, DELIVER_ONE_COLOUR, DELIVER_BOMBED, DELIVER_PAD3,
	DELIVER_LEAVE, DELIVER_LOSE, DELIVER_NEAR, DELIVER_MISSION_CAR, DELIVER_BURNING, DELIVER_LAST, DELIVER_CRUSHED };
enum { DELIVER_IN = 40, DELIVER_OUT = 52, DELIVER_LOST = 62, DELIVER_OFF = 118 };
struct Delivery { uint8 type; int32 model; int32 what; int32 frames; };
static const Delivery aDeliveries[] = {
	{ GARAGE_RESPRAY, MI_KURUMA, DELIVER_POOR, 30 }, { GARAGE_RESPRAY, MI_POLICE, DELIVER_PLAIN, 30 },
	{ GARAGE_RESPRAY, MI_KURUMA, DELIVER_WANTED, 95 }, { GARAGE_RESPRAY, MI_KURUMA, DELIVER_ROOF, 95 },
	{ GARAGE_RESPRAY, MI_KURUMA, DELIVER_FREE, 95 }, { GARAGE_RESPRAY, MI_SENTINEL, DELIVER_ONE_COLOUR, 95 },
	{ GARAGE_RESPRAY, MI_KURUMA, DELIVER_PLAIN, 95 }, { GARAGE_RESPRAY, MI_SENTINEL, DELIVER_PLAIN, 95 },
	{ GARAGE_RESPRAY, MI_KURUMA, DELIVER_PLAIN, 95 },
	{ GARAGE_MISSION, MI_KURUMA, DELIVER_PLAIN, 100 }, { GARAGE_MISSION, MI_KURUMA, DELIVER_LEAVE, 110 },
	{ GARAGE_MISSION, MI_SENTINEL, DELIVER_LOSE, 100 },
	{ GARAGE_COLLECTCARS_2, MI_KURUMA, DELIVER_PLAIN, 100 }, { GARAGE_COLLECTCARS_2, MI_KURUMA, DELIVER_NEAR, 12 },
	{ GARAGE_COLLECTCARS_2, MI_TAXI, DELIVER_MISSION_CAR, 12 }, { GARAGE_COLLECTCARS_2, MI_POLICE, DELIVER_NEAR, 12 },
	{ GARAGE_COLLECTCARS_2, MI_TAXI, DELIVER_LEAVE, 80 }, { GARAGE_COLLECTCARS_2, MI_TAXI, DELIVER_BURNING, 115 },
	{ GARAGE_COLLECTCARS_2, MI_SENTINEL, DELIVER_LAST, 100 }, { GARAGE_COLLECTCARS_1, MI_KURUMA, DELIVER_NEAR, 12 },
	{ GARAGE_MISSION_KEEPCAR, MI_KURUMA, DELIVER_PLAIN, 155 }, { GARAGE_MISSION_KEEPCAR_REMAINCLOSED, MI_SENTINEL, DELIVER_PLAIN, 150 },
	{ GARAGE_MISSION_KEEPCAR, MI_KURUMA, DELIVER_LOSE, 90 }, { GARAGE_CRUSHER, MI_KURUMA, DELIVER_CRUSHED, 70 },
	{ GARAGE_BOMBSHOP1, MI_KURUMA, DELIVER_POOR, 30 }, { GARAGE_BOMBSHOP2, MI_KURUMA, DELIVER_BOMBED, 30 },
	{ GARAGE_BOMBSHOP3, MI_KURUMA, DELIVER_PLAIN, 95 }, { GARAGE_BOMBSHOP1, MI_KURUMA, DELIVER_PAD3, 95 },
	{ GARAGE_BOMBSHOP2, MI_KURUMA, DELIVER_PAD3, 95 },
	{ GARAGE_COLLECTSPECIFICCARS, MI_POLICE, DELIVER_PLAIN, 100 }, { GARAGE_COLLECTSPECIFICCARS, MI_SECURICA, DELIVER_PLAIN, 100 },
	{ GARAGE_COLLECTSPECIFICCARS, MI_POLICE, DELIVER_LAST, 100 }, { GARAGE_COLLECTSPECIFICCARS, MI_POLICE, DELIVER_LEAVE, 80 }
};
static CVector gDeliverIn, gDeliverOut; // the middle of the garage, and from there out through the door
static int32 gDeliverGarage = -1;
static CVehicle *gScrapCar;

// Nothing else in the trace says what garages do and what the player gets for it.
static void
HashDeliveries(void)
{
	CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	for(uint32 i = 0; i < CGarages::NumGarages; i++){
		const CGarage &garage = CGarages::aGarages[i];
		gDeliverHash.I32(garage.m_eGarageType);
		gDeliverHash.I32(garage.m_eGarageState);
		gDeliverHash.I32(garage.m_pTarget != nil);
		gDeliverHash.I32(garage.m_bResprayHappened);
		gDeliverHash.F(garage.m_fDoorPos);
		gDeliverHash.I32(garage.m_nTimeToStartAction);
		if(garage.m_pDoor1)
			gDeliverHash.F(garage.m_pDoor1->GetPosition().z);
		if(garage.m_pDoor2)
			gDeliverHash.F(garage.m_pDoor2->GetUp().z);
	}
	for(int32 i = 0; i < TOTAL_COLLECTCARS_GARAGES; i++)
		gDeliverHash.I32(CGarages::CarTypesCollected[i]);
	gDeliverHash.I32(CGarages::PoliceCarsCollected);
	gDeliverHash.I32(CGarages::BankVansCollected);
	gDeliverHash.I32(CGarages::CrushedCarId);
	for(const char *c = CGarages::MessageIDString; *c; c++)
		gDeliverHash.I32(*c);
	gDeliverHash.I32(CGarages::MessageNumberInString);
	gDeliverHash.I32(CGarages::MessageStartTime);
	gDeliverHash.I32(CGarages::MessageEndTime);
	gDeliverHash.I32(CStats::CarsCrushed);
	gDeliverHash.I32(CStats::KgsOfExplosivesUsed);
	gDeliverHash.I32(info.m_nMoney);
	gDeliverHash.I32(CPad::GetPad(0)->DisablePlayerControls);
	if(info.m_pPed){
		gDeliverHash.F(info.m_pPed->m_fHealth);
		gDeliverHash.I32(info.m_pPed->m_pWanted->m_bIgnoredByCops);
		gDeliverHash.I32(info.m_pPed->m_pWanted->GetWantedLevel());
	}
	CVehicle *car = gErrandCar;
	if(car && car->IsCar()){
		gDeliverHash.F(car->m_fHealth);
		gDeliverHash.F(car->GetUp().z);
		gDeliverHash.I32(car->m_currentColour1);
		gDeliverHash.I32(car->m_currentColour2);
		gDeliverHash.I32(((CAutomobile*)car)->m_bombType);
		gDeliverHash.F(((CAutomobile*)car)->m_fFireBlowUpTimer);
	}
	gDeliverHash.I32(gScrapCar != nil);
}

static bool
FindDeliveryGarage(void)
{
	AddGarages();
	if(gGaragePlaces.empty())
		return false;
	gDeliverGarage = CGarages::NumGarages - (int32)gGaragePlaces.size();
	CGarage &garage = CGarages::aGarages[gDeliverGarage];
	if(garage.m_pDoor1 == nil)
		return false;
	garage.m_fDoorHeight = 1.0f;
	gDeliverIn = gGaragePlaces[0];
	gDeliverOut = garage.m_pDoor1->GetPosition() - gDeliverIn;
	gDeliverOut.z = 0.0f;
	gDeliverOut.Normalise();
	return true;
}

static void
MovePlayerTo(CVector pos)
{
	CEntity *ent = FindPlayerEntity();
	bool found;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &found);
	if(found)
		pos.z = ground;
	pos.z += FindPlayerVehicle() ? FindPlayerVehicle()->GetHeightAboveRoad() : 1.0f;
	ent->Teleport(pos);
	TurnPlayer(0.0f);
}

static void
DriveFarAway(void)
{
	int32 node = ThePaths.FindNodeClosestToCoors(gDeliverIn + CVector(90.0f, 0.0f, 0.0f), 0, 400.0f, false, false);
	if(node >= 0)
		MovePlayerTo(ThePaths.m_pathNodes[node].GetPosition());
}

static void
PrepareDelivery(const Delivery &job, CPlayerPed *player, CAutomobile *car)
{
	CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	CGarages::RespraysAreFree = CGarages::BombsAreFree = false;
	CGarages::PoliceCarsCollected = 0;
	info.m_nMoney = 5000;
	switch(job.what){
	case DELIVER_POOR: info.m_nMoney = 500; break;
	case DELIVER_WANTED: player->m_pWanted->SetWantedLevel(2); break;
	case DELIVER_ROOF: car->m_fHealth = 600.0f; break;
	case DELIVER_FREE: car->m_fHealth = 600.0f; CGarages::RespraysAreFree = true; break;
	case DELIVER_BOMBED: car->m_bombType = CARBOMB_TIMED; break;
	case DELIVER_MISSION_CAR: car->VehicleCreatedBy = MISSION_VEHICLE; break;
	case DELIVER_CRUSHED: player->m_fHealth = 1000.0f; break; // so that being crushed does not kill
	case DELIVER_LAST:
		CGarages::PoliceCarsCollected = 10;
		CGarages::CarTypesCollected[1] = 0xFFFE; // all but the first of the list
		break;
	}
	CPad::GetPad(0)->Mode = job.what == DELIVER_PAD3 ? 3 : 0;
}

static bool
IsOpenAtFirst(uint8 type)
{
	return type == GARAGE_RESPRAY || type >= GARAGE_BOMBSHOP1 && type <= GARAGE_BOMBSHOP3;
}

static bool
StartDelivery(const Delivery &job, CPlayerPed *player)
{
	StepOut();
	RemoveErrandCar();
	player->m_pWanted->SetWantedLevel(0);
	player->m_fHealth = 100.0f;
	CPad::GetPad(0)->DisablePlayerControls = PLAYERCONTROL_PHONE; // nobody but the run moves the player
	CGarage &garage = CGarages::aGarages[gDeliverGarage];
	if(job.type == GARAGE_CRUSHER){
		PrepareDelivery(job, player, nil);
		CVector pos((CRUSHER_GARAGE_X1 + CRUSHER_GARAGE_X2)/2.0f, (CRUSHER_GARAGE_Y1 + CRUSHER_GARAGE_Y2)/2.0f, 0.0f);
		CStreaming::LoadScene(pos);
		MovePlayerTo(pos);
		return true;
	}
	CStreaming::LoadScene(gDeliverIn);
	CVehicle *car = SpawnParkedCar(job.model, gDeliverIn);
	gErrandCar = car;
	if(car == nil)
		return false;
	car->RegisterReference((CEntity**)&gErrandCar);
	SeatPed(player, car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
	PrepareDelivery(job, player, (CAutomobile*)car);
	CGarages::ChangeGarageType(gDeliverGarage, job.type, job.model);
	garage.m_fDoorPos = 0.0f;
	bool isMission = job.type == GARAGE_MISSION || job.type == GARAGE_MISSION_KEEPCAR || job.type == GARAGE_MISSION_KEEPCAR_REMAINCLOSED;
	CGarages::SetTargetCarForMissonGarage(gDeliverGarage, isMission ? car : nil);
	if(IsOpenAtFirst(job.type)){
		garage.m_eGarageState = GS_OPENED;
		garage.m_fDoorPos = garage.m_fDoorHeight;
		MovePlayerTo(gDeliverIn);
	}else
		MovePlayerTo(gDeliverIn + gDeliverOut*11.0f);
	return true;
}

// The game waits two seconds before the door opens again.
static void
ShortenWait(const Delivery &job, CGarage &garage)
{
	static int32 waited;
	bool waits = garage.m_eGarageState == GS_CLOSEDCONTAINSCAR || garage.m_eGarageState == GS_FULLYCLOSED && IsOpenAtFirst(job.type);
	waited = waits ? waited + 1 : 0;
	if(waited == 2 && job.what == DELIVER_ROOF && gErrandCar)
		gErrandCar->SetOrientation(0.0f, PI, 0.0f);
	if(waited == 6)
		garage.m_nTimeToStartAction = CTimer::GetTimeInMilliseconds();
}

static void
BurnDeliveredCar(CAutomobile *car, int32 frame)
{
	if(frame > DELIVER_OUT + 16 || frame < DELIVER_OUT)
		return;
	int32 step = (frame - DELIVER_OUT) / 4;
	car->Damage.SetEngineStatus(step == 0 ? ENGINE_STATUS_ON_FIRE + 5 : 0);
	car->m_fFireBlowUpTimer = step == 1 ? 1.0f : 0.0f;
	car->SetStatus(step == 2 ? STATUS_WRECKED : STATUS_ABANDONED);
}

static void
GoOnWithDelivery(const Delivery &job, CPlayerPed *player, int32 frame)
{
	CGarage &garage = CGarages::aGarages[gDeliverGarage];
	bool keeps = job.type == GARAGE_MISSION_KEEPCAR || job.type == GARAGE_MISSION_KEEPCAR_REMAINCLOSED;
	ShortenWait(job, garage);
	if(job.type == GARAGE_CRUSHER || job.what == DELIVER_NEAR || job.what == DELIVER_MISSION_CAR)
		return;
	if(IsOpenAtFirst(job.type)){
		if(frame == job.frames - 5)
			MovePlayerTo(gDeliverIn + gDeliverOut*11.0f);
		return;
	}
	if(job.what == DELIVER_BURNING && gErrandCar)
		BurnDeliveredCar((CAutomobile*)gErrandCar, frame);
	if(frame == DELIVER_IN){
		if(job.what != DELIVER_LEAVE)
			MovePlayerTo(gDeliverIn);
		else{
			if(job.type == GARAGE_COLLECTSPECIFICCARS)
				StepOut(); // this kind waits for a player on foot
			DriveFarAway();
		}
	}
	if(frame == DELIVER_OUT && !keeps && job.what != DELIVER_LEAVE){
		StepOut();
		MovePlayerTo(gDeliverIn + gDeliverOut*14.0f);
	}
	if(frame == DELIVER_LOST && job.what == DELIVER_LOSE){
		CGarages::SetTargetCarForMissonGarage(gDeliverGarage, nil); // first: the garage would keep the pointer
		if(!keeps)
			RemoveErrandCar();
	}
	if(frame == DELIVER_OFF && keeps)
		DriveFarAway();
}

static void
FeedCrusher(int32 frame)
{
	enum { FIRST_CAR = 5, SECOND_CAR = 850, SECOND_CAR_GONE = 900, THIRD_CAR = 1100, CRUSHER_CYCLE = 1950 };
	frame %= CRUSHER_CYCLE;
	if(frame == SECOND_CAR_GONE && gScrapCar){
		CWorld::Remove(gScrapCar);
		delete gScrapCar;
	}
	if(frame != FIRST_CAR && frame != SECOND_CAR && frame != THIRD_CAR || gScrapCar)
		return;
	CVector pos((CRUSHER_GARAGE_X1 + CRUSHER_GARAGE_X2)/2.0f, (CRUSHER_GARAGE_Y1 + CRUSHER_GARAGE_Y2)/2.0f, 0.0f);
	gScrapCar = SpawnParkedCar(frame == FIRST_CAR ? MI_KURUMA : MI_SENTINEL, pos);
	if(gTrace)
		fprintf(gTrace, "# crusher gets a car at frame %d: %s\n", gFrame, gScrapCar ? "ok" : "no room");
	if(gScrapCar == nil)
		return;
	gScrapCar->RegisterReference((CEntity**)&gScrapCar);
	gScrapCar->VehicleCreatedBy = MISSION_VEHICLE; // stays, however far the player is
	gScrapCar->m_fHealth = frame == FIRST_CAR ? 1000.0f : 600.0f;
}

static void
UpdateDeliveries(void)
{
	static int32 no, start;
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	HashDeliveries();
	if(frame < 0 || player == nil || frame == 0 && !FindDeliveryGarage() || gDeliverGarage < 0)
		return;
	FeedCrusher(frame);
	const Delivery *job = &aDeliveries[no % ARRAY_SIZE(aDeliveries)];
	// a model with a single colour: the car keeps the one it has
	static int32 numColours;
	CVehicleModelInfo *info = (CVehicleModelInfo*)CModelInfo::GetModelInfo(job->model);
	if(frame == start + job->frames){
		if(job->what == DELIVER_ONE_COLOUR)
			info->m_numColours = numColours;
		if(gTrace)
			fprintf(gTrace, "# delivery %d ends at frame %d: state %d, money %d, health %.1f, message %.8s\n", no, gFrame,
				CGarages::aGarages[gDeliverGarage].m_eGarageState, CWorld::Players[CWorld::PlayerInFocus].m_nMoney,
				player->m_fHealth, CGarages::MessageIDString);
		start = frame;
		no++;
		job = &aDeliveries[no % ARRAY_SIZE(aDeliveries)];
	}
	if(frame != start){
		GoOnWithDelivery(*job, player, frame - start);
		return;
	}
	if(job->what == DELIVER_ONE_COLOUR){
		info = (CVehicleModelInfo*)CModelInfo::GetModelInfo(job->model);
		numColours = info->m_numColours;
		info->m_numColours = 1;
	}
	bool ok = StartDelivery(*job, player);
	if(gTrace)
		fprintf(gTrace, "# delivery %d of model %d to garage of type %d at frame %d: %s\n", no, job->model, job->type, gFrame, ok ? "ok" : "no room");
}

// "nudge": every 8 frames one of these: a car that only follows its lane bumps into another car or an object, and
// both, one or none of them has touched something before; a window breaks that is small, narrow or low; a ped gets an
// order to go to a place, once more for the same place, and then for another one.
static CVehicle *gNudgeCars[2];
static CVector gNudgeHomes[2]; // where they stand between two bumps, apart from each other

static void
HashNudged(CPhysical *a)
{
	if(a == nil)
		return;
	const CVector *vectors[] = { &a->m_vecMoveSpeed, &a->m_vecTurnSpeed, &a->m_vecMoveFriction, &a->m_vecTurnFriction, &a->m_vecDamageNormal };
	for(uint32 i = 0; i < ARRAY_SIZE(vectors); i++){
		gNudgeHash.F(vectors[i]->x);
		gNudgeHash.F(vectors[i]->y);
		gNudgeHash.F(vectors[i]->z);
	}
	gNudgeHash.F(a->m_fDamageImpulse);
	gNudgeHash.I32(a->m_nDamagePieceType);
	gNudgeHash.I32(a->m_pDamageEntity != nil);
	gNudgeHash.I32(a->bHasContacted);
	gNudgeHash.I32(a->GetStatus());
}

static CVehicle*
FindNudgeCar(int32 i, CPlayerPed *player)
{
	static const int32 models[] = { MI_KURUMA, MI_SENTINEL };
	if(gNudgeCars[i])
		return gNudgeCars[i];
	for(int32 j = 0; j < 24 && gNudgeCars[i] == nil; j++)
		gNudgeCars[i] = SpawnParkedCar(models[i], PlaceAround(player, 8.0f + j/8*4.0f, j*TWOPI/8.0f + i));
	if(gNudgeCars[i]){
		gNudgeCars[i]->RegisterReference((CEntity**)&gNudgeCars[i]);
		gNudgeCars[i]->VehicleCreatedBy = MISSION_VEHICLE; // stays, however far the player is
		gNudgeHomes[i] = gNudgeCars[i]->GetPosition();
	}
	return gNudgeCars[i];
}

static bool
BumpInto(int32 turn, CPlayerPed *player)
{
	CVehicle *a = FindNudgeCar(0, player);
	CPhysical *b = FindNudgeCar(1, player);
	if(a == nil || b == nil)
		return false;
	a->Teleport(gNudgeHomes[0]);
	a->SetOrientation(0.0f, 0.0f, 0.0f);
	CVector pos = a->GetPosition();
	CVector fwd = a->GetForward();
	if(turn & 4){
		static const Smash bin = { "wastebin", 0, false };
		if(!PlaceObjectToSmash(bin, pos + fwd*2.4f) || gSmashed == nil)
			return false;
		b = gSmashed;
		if(b->GetIsStatic() && turn & 8){
			b->SetIsStatic(false);
			b->AddToMovingList();
		}
	}else
		b->Teleport(pos + fwd*(turn & 8 ? 4.6f : 4.0f) + a->GetRight()*0.4f);
	a->m_fHealth = 1000.0f;
	a->SetStatus(STATUS_SIMPLE);
	a->SetMoveSpeed(fwd*(turn & 16 ? 0.02f : 0.3f) + a->GetRight()*(turn / 4 % 3 == 0 ? 0.25f : 0.0f));
	a->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	if(b != gSmashed){
		b->SetStatus(turn & 32 ? STATUS_SIMPLE : STATUS_ABANDONED);
		b->SetMoveSpeed(a->GetRight()*(turn / 4 % 3 == 1 ? 0.25f : 0.0f));
		b->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	}
	for(int32 i = 0; i < 2; i++){
		CPhysical *body = i ? b : a;
		body->m_vecMoveFriction = CVector(0.01f + i, 0.02f, 0.03f);
		body->m_vecTurnFriction = CVector(0.04f + i, 0.05f, 0.06f);
		body->m_fDamageImpulse = 0.0f;
		body->bHasContacted = turn >> i & 1;
	}
	bool bumped = a->CheckCollision_SimpleCar();
	gNudgeHash.I32(bumped);
	HashNudged(a);
	HashNudged(b);
	for(int32 i = 0; i < 2; i++){
		CPhysical *body = i ? b : a;
		body->m_vecMoveFriction = body->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
		body->bHasContacted = false;
		body->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		body->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	}
	a->SetStatus(STATUS_ABANDONED);
	if(b != gSmashed){
		b->SetStatus(STATUS_ABANDONED);
		b->SetOrientation(0.0f, 0.0f, 0.0f);
		b->Teleport(gNudgeHomes[1]);
	}
	return bumped;
}

static bool
BreakSmallPane(int32 turn, CPlayerPed *player)
{
	static const float sizes[][2] = { { 0.2f, 0.2f }, { 0.2f, 1.5f }, { 2.6f, 0.1f }, { 0.25f, 0.26f }, { 5.0f, 0.2f }, { 0.2f, 5.0f }, { 1.5f, 5.0f } };
	const float *size = sizes[turn % ARRAY_SIZE(sizes)];
	CVector pos = PlaceAround(player, 4.0f, 0.3f);
	CVector fwd = player->GetForward();
	CGlass::GeneratePanesForWindow(turn & 1, pos, CVector(0.0f, 0.0f, size[0]), player->GetRight()*size[1], fwd*0.1f, pos, 0.1f, turn & 2, turn & 4);
	return true;
}

static bool
RepeatOrder(int32 turn, CPlayerPed *player)
{
	static const eObjective orders[] = { OBJECTIVE_GOTO_AREA_ANY_MEANS, OBJECTIVE_GOTO_AREA_ON_FOOT, OBJECTIVE_RUN_TO_AREA, OBJECTIVE_GUARD_SPOT,
		OBJECTIVE_WAIT_ON_FOOT };
	CPed *ped = AddPedAt(PlaceAround(player, 5.0f, turn*HALFPI));
	if(ped == nil)
		return false;
	WatchPed(ped);
	eObjective order = orders[turn / 2 % ARRAY_SIZE(orders)];
	CVector there = ped->GetPosition() + CVector(20.0f, 0.0f, 0.0f);
	for(int32 i = 0; i < 3; i++){
		// the same order for the same place counts only once, one for another place counts
		CVector place = i == 2 ? there + CVector(0.0f, 9.0f, 0.0f) : there;
		ped->bObjectiveCompleted = true;
		ped->bUsePedNodeSeek = false;
		if(turn & 1)
			ped->SetObjective(order, place, order == OBJECTIVE_GUARD_SPOT ? 2.0f : ped->m_distanceToCountSeekDone);
		else
			ped->SetObjective(order, place);
		gNudgeHash.I32(ped->m_objective);
		gNudgeHash.I32(ped->m_prevObjective);
		gNudgeHash.I32(ped->bObjectiveCompleted);
		gNudgeHash.I32(ped->bUsePedNodeSeek);
		gNudgeHash.F(ped->m_nextRoutePointPos.x);
		gNudgeHash.F(ped->m_nextRoutePointPos.y);
		gNudgeHash.F(ped->m_vecSeekPos.y);
		gNudgeHash.F(ped->m_distanceToCountSeekDone);
	}
	return true;
}

static void
UpdateNudges(void)
{
	enum { NUDGE_FRAMES = 8, NUM_KINDS = 3 };
	static bool (*const kinds[NUM_KINDS])(int32, CPlayerPed*) = { BumpInto, BreakSmallPane, RepeatOrder };
	static const char *const names[NUM_KINDS] = { "bump", "small pane", "order" };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil || frame % NUDGE_FRAMES != 0)
		return;
	int32 turn = frame / NUDGE_FRAMES;
	bool ok = kinds[turn % NUM_KINDS](turn / NUM_KINDS, player);
	if(gTrace)
		fprintf(gTrace, "# %s %d at frame %d: %s\n", names[turn % NUM_KINDS], turn / NUM_KINDS, gFrame, ok ? "ok" : "no");
}

// "lamps": for 5 frames each, a parked car shows its lamps and wheels right in front of the camera or far away, for
// the moment of the drawing only, and turns round for the last two of them, so that its lamps move: from the front,
// the back or the side, with the lamps on or off, one or both of a pair broken, the alarm or the siren on, while it
// brakes, reverses or skids, and as the car of the player; taxis, police cars, fire engines, trucks with six wheels,
// sports cars and a toy car.
static CAutomobile *gLampCar;

static void
HashLamps(void)
{
	gLampHash.I32(CPointLights::NumLights);
	for(int32 i = 0; i < CPointLights::NumLights; i++){
		const CRegisteredPointLight &light = CPointLights::aLights[i];
		gLampHash.F(light.coors.x);
		gLampHash.F(light.coors.y);
		gLampHash.F(light.coors.z);
		gLampHash.F(light.radius);
		gLampHash.F(light.red);
		gLampHash.F(light.green);
		gLampHash.F(light.blue);
		gLampHash.I32(light.fogType);
	}
	gLampHash.I32(CShadows::ShadowsStoredToBeRendered);
	for(int32 i = 0; i < CShadows::ShadowsStoredToBeRendered; i++){
		const CStoredShadow &shadow = CShadows::asShadowsStored[i];
		gLampHash.F(shadow.m_vecPos.x);
		gLampHash.F(shadow.m_vecPos.y);
		gLampHash.F(shadow.m_vecFront.x);
		gLampHash.F(shadow.m_vecSide.x);
		gLampHash.I32(shadow.m_nRed);
		gLampHash.I32(shadow.m_nGreen);
		gLampHash.I32(shadow.m_nBlue);
	}
	gLampHash.I32(gLampCar->bLightsOn);
}

static void
SetLampsOf(CAutomobile *car, int32 turn, bool around)
{
	static const uint32 lamps[] = { VEHLIGHT_FRONT_LEFT, VEHLIGHT_FRONT_RIGHT, VEHLIGHT_REAR_LEFT, VEHLIGHT_REAR_RIGHT };
	// all whole, the left ones broken, the right ones broken, all broken
	for(uint32 i = 0; i < ARRAY_SIZE(lamps); i++)
		car->Damage.SetLightStatus((eLights)lamps[i], turn % 4 >> (i & 1) & 1 ? LIGHT_STATUS_BROKEN : LIGHT_STATUS_OK);
	car->bLightsOn = turn / 4 % 3 != 0;
	car->bTaxiLight = turn % 5 != 0;
	car->m_bSirenOrAlarm = turn % 7 < 4;
	car->m_nAlarmState = around && turn % 3 != 1 ? 5000 : 0; // starts when the lamps are there
	car->m_fGasPedal = (turn / 3 + around) % 3 - 1.0f;
	car->m_fBrakePedal = (turn / 7 + around) % 2;
	car->bEngineOn = turn % 2;
}

static void
SetWheelsOf(CAutomobile *car, int32 turn)
{
	static const tWheelState states[] = { WHEEL_STATE_NORMAL, WHEEL_STATE_SPINNING, WHEEL_STATE_SKIDDING, WHEEL_STATE_FIXED };
	for(int32 i = 0; i < 4; i++){
		car->m_aWheelState[i] = states[(turn / 2 + i*(turn / 8)) % ARRAY_SIZE(states)];
		car->m_aWheelTimer[i] = turn / 5 % 3 ? 4.0f : 0.0f;
		car->m_aWheelSkidmarkBloody[i] = turn / 3 % 4 == i;
		car->m_aWheelSkidmarkMuddy[i] = turn / 7 % 4 == i;
		car->m_aWheelColPoints[i].point = car->GetMatrix() * car->GetColModel()->spheres[i % Max(car->GetColModel()->numSpheres, 1)].center;
		car->m_aWheelColPoints[i].normal = CVector(0.0f, 0.0f, 1.0f);
		car->m_aWheelColPoints[i].surfaceB = turn % 9 < 5 ? SURFACE_TARMAC : SURFACE_GRASS;
	}
}

static void
ShowLamps(CAutomobile *car, int32 turn, bool around, CPlayerPed *player)
{
	static const float distances[] = { 9.0f, 25.0f, 36.0f, 14.0f, 60.0f, 130.0f };
	static const float headings[] = { 0.0f, PI, 0.1f, PI + 0.6f, HALFPI };
	static const eEntityStatus states[] = { STATUS_PHYSICS, STATUS_ABANDONED, STATUS_SIMPLE, STATUS_WRECKED };
	CMatrix home(car->GetMatrix());
	uint8 status = car->GetStatus();
	const CVector &look = TheCamera.GetForward();
	float heading = Atan2(-look.x, look.y) + headings[turn % ARRAY_SIZE(headings)] + (around ? turn / 4 % 4 == 1 ? 0.2f : PI : 0.0f);
	car->SetOrientation(0.0f, 0.0f, heading);
	car->SetPosition(TheCamera.GetPosition() + look*distances[turn / 5 % ARRAY_SIZE(distances)]);
	car->SetStatus(states[turn / 11 % ARRAY_SIZE(states)]);
	car->SetMoveSpeed(car->GetForward()*(turn % 6 * 0.12f));
	SetLampsOf(car, turn, around);
	SetWheelsOf(car, turn);
	bool inCar = player->bInVehicle;
	CVehicle *myCar = player->m_pMyVehicle;
	if(turn / 6 % 2 && !inCar){
		player->bInVehicle = true;
		player->m_pMyVehicle = car;
	}
	car->PreRender();
	HashLamps();
	player->bInVehicle = inCar;
	player->m_pMyVehicle = myCar;
	car->m_nAlarmState = 0;
	car->m_bSirenOrAlarm = false;
	car->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	car->SetStatus(status);
	car->GetMatrix() = home;
	car->UpdateRwFrame();
}

static void
UpdateLamps(void)
{
	enum { LAMP_FRAMES = 5, TURNS_PER_CAR = 53 };
	static const int32 models[] = { MI_KURUMA, MI_TAXI, MI_BARRACKS, MI_POLICE, MI_CHEETAH, MI_FIRETRUCK, MI_AMBULAN, MI_FBICAR, MI_ENFORCER, MI_RCBANDIT };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil)
		return;
	int32 turn = frame / LAMP_FRAMES, phase = frame % LAMP_FRAMES;
	if(turn % TURNS_PER_CAR == 0 && phase == 0){
		if(gLampCar){
			CWorld::Remove(gLampCar);
			delete gLampCar;
		}
		int32 model = models[turn / TURNS_PER_CAR % ARRAY_SIZE(models)];
		for(int32 i = 0; i < 24 && gLampCar == nil; i++)
			gLampCar = (CAutomobile*)SpawnParkedCar(model, PlaceAround(player, 9.0f + i/8*4.0f, i*TWOPI/8.0f));
		if(gTrace)
			fprintf(gTrace, "# lamps of model %d at frame %d: %s\n", model, gFrame, gLampCar ? gLampCar->m_aCarNodes[CAR_WHEEL_RM] ? "six wheels" : "ok" : "no room");
		if(gLampCar){
			gLampCar->RegisterReference((CEntity**)&gLampCar);
			gLampCar->VehicleCreatedBy = MISSION_VEHICLE; // stays, however far the player is
		}
	}
	if(gLampCar)
		ShowLamps(gLampCar, turn, phase >= 3, player);
}

// "ram": every 4 frames one thing hits another one: a car, a pedestrian or a box runs into a pane, a hydrant, a cone,
// a box that breaks, another car or another pedestrian, softly or hard, standing still or moving, stuck, heavy,
// too heavy to move, or after it has hit a wall. In between a heavy gun or a shotgun hits a pedestrian, and a car
// that comes from any side runs one over, a gang member too, with the player at the wheel.
static CVehicle *gRamCars[2];

static CVehicle*
FindRamCar(int32 i, CPlayerPed *player)
{
	static const int32 models[] = { MI_KURUMA, MI_TAXI };
	for(int32 j = 0; j < 24 && gRamCars[i] == nil; j++){
		gRamCars[i] = SpawnParkedCar(models[i], PlaceAround(player, 10.0f + j/8*4.0f, j*TWOPI/8.0f + i));
		if(gRamCars[i] == nil)
			continue;
		gRamCars[i]->RegisterReference((CEntity**)&gRamCars[i]);
		gRamCars[i]->VehicleCreatedBy = MISSION_VEHICLE; // stays, however far the player is
	}
	return gRamCars[i];
}

static void
HashRammed(CPhysical *a)
{
	const CVector *vectors[] = { &a->m_vecMoveSpeed, &a->m_vecTurnSpeed, &a->m_vecMoveFriction, &a->m_vecTurnFriction };
	for(uint32 i = 0; i < ARRAY_SIZE(vectors); i++){
		gRamHash.F(vectors[i]->x);
		gRamHash.F(vectors[i]->y);
		gRamHash.F(vectors[i]->z);
	}
	gRamHash.I32(a->GetIsStatic());
	gRamHash.I32(a->bIsInSafePosition);
	gRamHash.I32(a->bUsesCollision);
	gRamHash.I32(a->bIsVisible);
	gRamHash.I32(a->m_movingListNode != nil);
	if(a->IsObject())
		gRamHash.I32(((CObject*)a)->bHasBeenDamaged);
}

// How hard a thing is to move, by the digits of `way`; put back afterwards.
struct RamState
{
	CPhysical *body;
	uint32 heavy, infinite, stuck, wall;

	RamState(CPhysical *b, int32 way) : body(b)
	{
		heavy = b->bIsHeavy;
		infinite = b->bInfiniteMass;
		stuck = b->bIsStuck;
		wall = b->bHasHitWall;
		b->bIsHeavy = way % 4 == 1;
		b->bInfiniteMass = way % 5 == 2;
		b->bIsStuck = way % 6 == 3;
		b->bHasHitWall = way % 3 == 1;
	}
	void
	Restore(void)
	{
		body->bIsHeavy = heavy;
		body->bInfiniteMass = infinite;
		body->bIsStuck = stuck;
		body->bHasHitWall = wall;
		body->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		body->SetTurnSpeed(0.0f, 0.0f, 0.0f);
		body->m_vecMoveFriction = body->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
	}
};

static CPhysical*
FindRammed(int32 what, CPlayerPed *player, CVector pos)
{
	static const Smash things[] = { { "glassfx1", 0, false }, { "fire_hydrant", 0, false }, { "trafficcone", 0, false },
		{ "woodenbox", DAMAGE_EFFECT_SMASH_COMPLETELY, false }, { "wastebin", 0, false }, { "glassfx3", 0, false } };
	if(what < (int32)ARRAY_SIZE(things))
		return PlaceObjectToSmash(things[what], pos) ? gSmashed : nil;
	if(what == ARRAY_SIZE(things))
		return FindRamCar(1, player);
	return AddPedAt(pos);
}

static bool
RamInto(int32 turn, CPlayerPed *player)
{
	enum { NUM_RAMMERS = 4, NUM_RAMMED = 8 };
	static const float speeds[] = { 0.004f, 0.05f, 0.3f, 0.9f };
	CPhysical *a = nil;
	switch(turn % NUM_RAMMERS){
	case 0: a = FindRamCar(0, player); break;
	case 1: a = AddPedAt(PlaceAround(player, 5.0f, turn*0.7f)); break;
	case 2: a = FindRammed(4, player, PlaceAround(player, 6.0f, turn*0.7f)); break;
	default: a = player; break;
	}
	if(a == nil)
		return false;
	CVector ahead(-Sin(turn*0.4f), Cos(turn*0.4f), 0.0f);
	CPhysical *b = FindRammed(turn / NUM_RAMMERS % NUM_RAMMED, player, a->GetPosition() + ahead*2.0f);
	if(b == nil || a == b)
		return false;
	int32 way = turn / (NUM_RAMMERS*NUM_RAMMED);
	CObject *hit = b->IsObject() ? (CObject*)b : nil;
	uint8 statusB = b->GetStatus();
	if(hit && way % 3 == 1)
		hit->m_fUprootLimit = 0.0f; // comes off at a touch
	if(b->GetIsStatic() && way % 7 == 6 && !IsGlass(b->GetModelIndex())){
		b->SetIsStatic(false);
		if(b->m_movingListNode == nil)
			b->AddToMovingList();
	}else if(hit == nil && way % 2 && b->IsVehicle())
		b->SetStatus(way % 4 == 1 ? STATUS_WRECKED : STATUS_PLAYER);
	RamState stateA(a, way), stateB(b, way / 2 + 1);
	CVector aSpeed = a->m_vecMoveSpeed;
	a->SetMoveSpeed(ahead*speeds[(way + turn) % ARRAY_SIZE(speeds)]);
	if(!b->GetIsStatic())
		b->SetMoveSpeed(ahead*(way % 2 ? 0.02f : -0.1f));
	if(a->IsPed() && way % 5 == 4)
		((CPed*)a)->m_pCurrentPhysSurface = b;
	if(b->IsPed() && way % 5 == 4)
		((CPed*)b)->m_pCurrentPhysSurface = a;
	CWorld::bNoMoreCollisionTorque = way % 4 == 2;

	CColPoint point;
	point.point = a->GetPosition() + ahead*1.0f + CVector(0.1f, 0.0f, 0.2f);
	point.normal = ahead*-1.0f;
	if(way % 3 == 2){
		point.normal = CVector(-0.6f*ahead.x, -0.6f*ahead.y, way % 2 ? 0.8f : -0.8f);
		a->m_vecMoveSpeed.z = way % 2 ? -0.1f : 0.1f;
	}
	point.surfaceA = point.surfaceB = SURFACE_TARMAC;
	point.pieceA = point.pieceB = 0;
	point.depth = 0.0f;
	float impulseA = -1.0f, impulseB = -1.0f;
	bool pushed = a->ApplyCollision(b, point, impulseA, impulseB);
	gRamHash.I32(pushed);
	gRamHash.F(impulseA);
	gRamHash.F(impulseB);
	HashRammed(a);
	HashRammed(b);
	for(CParticleObject *spray = CParticleObject::pCloseListHead; spray; spray = spray->m_pNext)
		if(spray->m_Type == POBJECT_FIRE_HYDRANT && spray->m_nRemoveTimer > CTimer::GetTimeInMilliseconds() + 200){
			gRamHash.F(spray->GetPosition().z);
			spray->m_nRemoveTimer = CTimer::GetTimeInMilliseconds() + 200; // or they all go on to spray
		}

	CWorld::bNoMoreCollisionTorque = false;
	if(a->IsPed())
		((CPed*)a)->m_pCurrentPhysSurface = nil;
	if(b->IsPed())
		((CPed*)b)->m_pCurrentPhysSurface = nil;
	stateA.Restore();
	stateB.Restore();
	if(hit && !hit->GetIsStatic() && hit->m_movingListNode){
		hit->RemoveFromMovingList(); // it is taken away with the next hit
		hit->SetIsStatic(true);
	}
	if(hit == nil)
		b->SetStatus(statusB);
	a->SetMoveSpeed(aSpeed);
	return pushed;
}

// The function may take all that belongs to the shot in one struct: then this file stays as it is.
template<class Gun> static auto
HitBy(Gun &gun, CEntity *shooter, CEntity *victim, CVector *source, CVector *target, CColPoint *point, CVector2D ahead, int)
	-> decltype(gun.DoBulletImpact(shooter, victim, source, target, point, ahead))
{
	return gun.DoBulletImpact(shooter, victim, source, target, point, ahead);
}

template<class Gun> static auto
HitBy(Gun &gun, CEntity *shooter, CEntity *victim, CVector *source, CVector *target, CColPoint *point, CVector2D ahead, long)
	-> decltype(gun.DoBulletImpact(victim, { shooter, source, target, point, ahead }))
{
	return gun.DoBulletImpact(victim, { shooter, source, target, point, ahead });
}

static bool
ShootWithHeavyGun(int32 turn, CPlayerPed *player)
{
	CPed *ped = AddPedAt(PlaceAround(player, 6.0f, turn*0.9f));
	if(ped == nil)
		return false;
	WatchPed(ped);
	CWeapon gun;
	gun.Initialise(turn % 3 == 2 ? WEAPONTYPE_SHOTGUN : turn % 3 == 1 ? WEAPONTYPE_COLT45 : WEAPONTYPE_HELICANNON, 100);
	CVector there = ped->GetPosition();
	CVector source = there + CVector(5.0f*Sin(turn*1.1f), 5.0f*Cos(turn*1.1f), 0.5f);
	CColPoint point;
	point.point = there + CVector(0.0f, 0.0f, 0.3f);
	point.normal = CVector(0.0f, 0.0f, 1.0f);
	point.surfaceA = point.surfaceB = SURFACE_TARMAC;
	point.pieceA = 0;
	point.pieceB = turn % 7;
	point.depth = 0.0f;
	CVector2D ahead(there.x - source.x, there.y - source.y);
	ahead.Normalise();
	bool lies = turn % 8 == 7;
	if(lies)
		ped->SetFall(5000, ANIM_STD_HIGHIMPACT_FRONT, true);
	HitBy(gun, player, ped, &source, &there, &point, ahead, 0);
	gRamHash.F(ped->m_fHealth);
	gRamHash.I32(ped->m_nPedState);
	gRamHash.I32(ped->bIsStanding);
	gRamHash.F(ped->m_vecMoveSpeed.x);
	gRamHash.F(ped->m_vecMoveSpeed.z);
	return true;
}

static bool
RunOneOver(int32 turn, CPlayerPed *player)
{
	CVehicle *car = FindRamCar(0, player);
	if(car == nil)
		return false;
	CVector away = turn & 1 ? car->GetForward()*3.0f : car->GetForward()*(turn & 2 ? 2.2f : -2.2f) + car->GetRight()*(turn & 4 ? 1.4f : -1.4f);
	CPed *ped = AddPedAt(car->GetPosition() + away);
	if(ped == nil)
		return false;
	WatchPed(ped);
	((CAutomobile*)car)->Fix();
	car->m_fHealth = 1000.0f;
	if(turn % 3 == 0)
		ped->m_nPedType = PEDTYPE_GANG1;
	CPed *driver = car->pDriver;
	if(turn % 4 < 3)
		car->pDriver = player;
	bool inCar = player->bInVehicle;
	CVehicle *myCar = player->m_pMyVehicle;
	if(turn % 6 < 3 && !inCar){
		player->bInVehicle = true;
		player->m_pMyVehicle = car;
	}
	car->SetMoveSpeed(car->GetForward()*(turn % 10 == 9 ? -0.5f : 0.2f + turn % 5*0.4f));
	ped->KillPedWithCar(car, turn % 9 == 8 ? 8.0f : 15.0f);
	player->bInVehicle = inCar;
	player->m_pMyVehicle = myCar;
	car->pDriver = driver;
	gRamHash.F(ped->m_fHealth);
	gRamHash.F(ped->m_vecMoveSpeed.x);
	gRamHash.F(ped->m_vecMoveSpeed.z);
	gRamHash.F(car->m_vecMoveSpeed.x);
	gRamHash.I32(((CAutomobile*)car)->Damage.GetDoorStatus(DOOR_BONNET));
	gRamHash.I32(CPad::GetPad(0)->ShakeDur);
	gRamHash.I32(CPad::GetPad(0)->ShakeFreq);
	car->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	return true;
}

static void
UpdateRams(void)
{
	enum { RAM_FRAMES = 4, NUM_KINDS = 6 };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil || player->bInVehicle || frame % RAM_FRAMES != 0)
		return;
	int32 turn = frame / RAM_FRAMES, no = turn / NUM_KINDS;
	bool ok;
	switch(turn % NUM_KINDS){
	case 4: ok = ShootWithHeavyGun(no, player); break;
	case 5: ok = RunOneOver(no, player); break;
	default: ok = RamInto(no*4 + turn % NUM_KINDS, player); break;
	}
	if(gTrace)
		fprintf(gTrace, "# ram %d %d at frame %d: %s\n", turn % NUM_KINDS, no, gFrame, ok ? "ok" : "no");
}

// "beside": every 240 frames a car with a passenger in front stands near the player, and a ped at its right side gets in
// as the driver: the passenger has a reason to stay, or none, or the left side is blocked. Before that the ped is asked
// for the nearest door, from every side of the car, with each choice of taken seats, of doors at which somebody already
// gets in, and of sides at which another car stands. The other passengers are peds from around, and only during the call.
enum { STAYS_FOR_NOTHING, STAYS_FOR_LEADER, STAYS_FOR_SCRIPT, STAYS_FOR_MISSION, NUM_STAYS };
static CVehicle *gBesideWalls[2];

static void
RemoveBesideWalls(void)
{
	for(int32 i = 0; i < 2; i++){
		if(gBesideWalls[i] == nil)
			continue;
		CVehicle *wall = gBesideWalls[i];
		gBesideWalls[i] = nil;
		CWorld::Remove(wall);
		delete wall;
	}
}

// Another car at the left (0) or the right (1) side; the gap is that between the two.
static void
PutWallBeside(CVehicle *car, int32 side, float gap)
{
	if(gBesideWalls[side] == nil){
		gBesideWalls[side] = new CAutomobile(MI_KURUMA, MISSION_VEHICLE);
		gBesideWalls[side]->SetPosition(car->GetPosition());
		gBesideWalls[side]->SetStatus(STATUS_ABANDONED);
		gBesideWalls[side]->RegisterReference((CEntity**)&gBesideWalls[side]);
		CWorld::Add(gBesideWalls[side]);
	}
	float dist = 2.0f*car->GetColModel()->boundingBox.max.x + gap;
	gBesideWalls[side]->GetMatrix() = car->GetMatrix();
	gBesideWalls[side]->Teleport(car->GetPosition() + car->GetRight()*(side ? dist : -dist));
}

static int32
FindPassengersForDoors(CPed *asker, CPed **peds, int32 num)
{
	int32 n = 0;
	for(int32 i = 0; i < CPools::GetPedPool()->GetSize() && n < num; i++){
		CPed *ped = CPools::GetPedPool()->GetSlot(i);
		if(ped && ped != asker && !ped->IsPlayer())
			peds[n++] = ped;
	}
	return n;
}

static void
SetReasonToStay(int32 reason, CPed *ped, CVehicle *car, CPed *passenger)
{
	passenger->m_leader = reason == STAYS_FOR_LEADER ? ped : nil;
	passenger->bDontDragMeOutCar = reason == STAYS_FOR_SCRIPT;
	car->VehicleCreatedBy = reason == STAYS_FOR_MISSION ? MISSION_VEHICLE : RANDOM_VEHICLE;
}

static void
HashDoor(CPed *ped, const CVector &pos)
{
	gBesideHash.U32(ped->m_vehDoor);
	gBesideHash.F(pos.x);
	gBesideHash.F(pos.y);
	gBesideHash.F(pos.z);
}

static void
AskForNearestDoor(CPed *ped, CVehicle *car, CPed *passenger, int32 *chosen)
{
	static const uint32 doors[] = { 0, CAR_DOOR_LF, CAR_DOOR_RF, CAR_DOOR_LR, CAR_DOOR_RR };
	for(int32 way = 0; way < 2*2*2*NUM_STAYS*(int32)ARRAY_SIZE(doors); way++){
		bool asDriver = way & 1;
		car->m_nGettingInFlags = way & 2 ? CAR_DOOR_FLAG_RF : 0;
		SetReasonToStay(way / 8 % NUM_STAYS, ped, car, passenger);
		memset(car->pPassengers, 0, sizeof(car->pPassengers));
		if(way & 4)
			car->pPassengers[0] = car->pPassengers[1] = car->pPassengers[2] = passenger;
		car->pDriver = way & 4 ? passenger : nil;
		ped->m_objective = asDriver ? OBJECTIVE_ENTER_CAR_AS_DRIVER : OBJECTIVE_ENTER_CAR_AS_PASSENGER;
		ped->m_vehDoor = doors[way / (8*NUM_STAYS)];
		CVector pos(0.0f, 0.0f, 0.0f); // stays unset without room
		ped->GetNearestDoor(car, pos);
		HashDoor(ped, pos);
		chosen[ped->m_vehDoor == CAR_DOOR_LF ? 0 : ped->m_vehDoor == CAR_DOOR_RF ? 1 : 2]++;
	}
}

static void
AskForPassengerDoor(CPed *ped, CVehicle *car, CPed **peds, int32 *chosen)
{
	enum { NUM_SEATS = 3 };
	static const int8 doorFlags[NUM_SEATS] = { CAR_DOOR_FLAG_RF, CAR_DOOR_FLAG_LR, CAR_DOOR_FLAG_RR };
	uint32 doors[NUM_SEATS];
	for(int32 i = 0; i < NUM_SEATS; i++)
		doors[i] = peds[i]->m_vehDoor;
	for(int32 way = 0; way < 1 << 2*NUM_SEATS; way++){
		memset(car->pPassengers, 0, sizeof(car->pPassengers));
		car->m_nGettingInFlags = 0;
		for(int32 i = 0; i < NUM_SEATS; i++){
			peds[i]->m_vehDoor = 0;
			if(way & 1 << i)
				car->pPassengers[i] = peds[i];
			if(way & 8 << i)
				car->m_nGettingInFlags |= doorFlags[i];
		}
		ped->m_vehDoor = 0;
		CVector pos(0.0f, 0.0f, 0.0f);
		bool found = ped->GetNearestPassengerDoor(car, pos);
		gBesideHash.I32(found);
		gBesideHash.U32(ped->m_vehDoor);
		if(found) // else it is unset
			HashDoor(ped, pos);
		for(int32 i = 0; i < NUM_SEATS; i++)
			gBesideHash.U32(peds[i]->m_vehDoor);
		chosen[found ? 3 : 4]++;
	}
	for(int32 i = 0; i < NUM_SEATS; i++)
		peds[i]->m_vehDoor = doors[i];
}

static void
AskForDoors(CPed *ped, CVehicle *car, int32 round)
{
	enum { NUM_SEATS = 3 };
	static const float gaps[] = { 0.4f, 0.9f, 1.5f, 2.2f };
	CPed *peds[NUM_SEATS];
	if(FindPassengersForDoors(ped, peds, NUM_SEATS) < NUM_SEATS)
		return;
	CPed *savedSeats[ARRAY_SIZE(car->pPassengers)];
	memcpy(savedSeats, car->pPassengers, sizeof(savedSeats));
	CPed *driver = car->pDriver, *leader = peds[0]->m_leader;
	uint8 num = car->m_nNumPassengers, createdBy = car->VehicleCreatedBy;
	int8 flags = car->m_nGettingInFlags;
	uint32 door = ped->m_vehDoor, stays = peds[0]->bDontDragMeOutCar;
	eObjective objective = ped->m_objective;
	CVector place = ped->GetPosition();
	int32 chosen[5] = { 0, 0, 0, 0, 0 };

	for(int32 where = 0; where < 8; where++){
		RemoveBesideWalls();
		for(int32 side = 0; side < 2; side++)
			if(where >> 1 & 1 << side)
				PutWallBeside(car, side, gaps[(round + side) % ARRAY_SIZE(gaps)]);
		// not in the world meanwhile: only the place counts
		ped->SetPosition(car->GetPosition() + car->GetRight()*(where & 1 ? 3.0f : -3.0f) + car->GetForward()*(round & 1 ? 2.0f : -2.0f));
		AskForNearestDoor(ped, car, peds[0], chosen);
		AskForPassengerDoor(ped, car, peds, chosen);
	}
	RemoveBesideWalls();

	ped->SetPosition(place);
	ped->m_objective = objective;
	ped->m_vehDoor = door;
	peds[0]->bDontDragMeOutCar = stays;
	peds[0]->m_leader = leader;
	memcpy(car->pPassengers, savedSeats, sizeof(savedSeats));
	car->pDriver = driver;
	car->m_nNumPassengers = num;
	car->m_nGettingInFlags = flags;
	car->VehicleCreatedBy = createdBy;
	if(gTrace)
		fprintf(gTrace, "# doors in frame %d: left %d, right %d, none %d, for passengers %d, none %d\n", gFrame, chosen[0], chosen[1],
			chosen[2], chosen[3], chosen[4]);
}

static bool
GetInBeside(CPlayerPed *player, int32 round)
{
	static const int32 models[] = { MI_KURUMA, MI_IDAHO, MI_TAXI, MI_BUS, MI_COACH };
	RemoveBesideWalls();
	RemoveFollowPeds();
	RemoveErrandCar();
	CVehicle *car = FindRoomForCar(player, models[round % ARRAY_SIZE(models)]);
	if(car == nil)
		return false;
	// right of the middle, so that the right door is closer, and in front, so that the way round the car is short
	float front = car->GetColModel()->boundingBox.max.y + 1.0f;
	CPed *ped = AddStandingPed(car->GetPosition() + car->GetForward()*front + car->GetRight()*0.4f);
	if(ped == nil)
		return false;
	WatchPed(ped);
	ped->CharCreatedBy = MISSION_CHAR;
	for(int32 i = 0; i < 2; i++) // so that there are enough to ask with
		AddStandingPed(car->GetPosition() + car->GetForward()*(6.0f + i));
	AddPassengers(car, car->GetPosition() + car->GetRight()*5.0f, 1);
	car->SetStatus(STATUS_ABANDONED); // else the game crashes when a car without a driver is robbed from the right
	AskForDoors(ped, car, round);
	CPed *passenger = car->pPassengers[0];
	if(passenger == nil)
		return false;
	SetReasonToStay(round % NUM_STAYS, ped, car, passenger);
	if(passenger->m_leader)
		passenger->SetLeader(ped);
	if(round % 7 == 6)
		PutWallBeside(car, 0, 0.4f);
	ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, car);
	ped->bIsRunning = true;
	return true;
}

static void
UpdateBeside(void)
{
	enum { BESIDE_FRAMES = 240 };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil || player->bInVehicle)
		return;
	if(gWatchedPed){
		gBesideHash.U32(gWatchedPed->m_vehDoor);
		gBesideHash.I32(gWatchedPed->m_nPedState);
		gBesideHash.I32(gWatchedPed->bInVehicle);
	}
	if(frame % BESIDE_FRAMES == BESIDE_FRAMES - 1 && gTrace && gErrandCar)
		fprintf(gTrace, "# beside at frame %d: door %d, state %d, at %.1f m, driver %d, passenger %d\n", gFrame, gWatchedPed ? (int)gWatchedPed->m_vehDoor : -1,
			gWatchedPed ? gWatchedPed->m_nPedState : -1, gWatchedPed ? (gWatchedPed->GetPosition() - gErrandCar->GetPosition()).Magnitude() : 0.0f,
			gWatchedPed && gErrandCar->pDriver == gWatchedPed, gErrandCar->pPassengers[0] ? gErrandCar->pPassengers[0]->m_objective : -1);
	if(frame % BESIDE_FRAMES != 0)
		return;
	bool ok = GetInBeside(player, frame / BESIDE_FRAMES);
	if(gTrace)
		fprintf(gTrace, "# beside %d at frame %d: %s\n", frame / BESIDE_FRAMES, gFrame, ok ? "ok" : "no");
}

// "drift": use it with "boat=". Every 60 frames another boat lies near that of the player: on its way without physics, at
// anchor, on fire, smoking with a driver, falling into the water, hit hard, or a wreck. The boat of the player is hit too, and now and then
// the camera looks from above.
enum { DRIFT_SIMPLE, DRIFT_ANCHOR, DRIFT_FIRE, DRIFT_SMOKE, DRIFT_FALL, DRIFT_HIT, DRIFT_WRECK, DRIFT_FAR, NUM_DRIFTS };
static CBoat *gDriftBoat;

static void
RemoveDriftBoat(void)
{
	CBoat *boat = gDriftBoat;
	gDriftBoat = nil;
	if(boat == nil)
		return;
	CWorld::Remove(boat);
	delete boat;
}

static bool
IsDrift(int32 turn, int32 kind)
{
	return turn % NUM_DRIFTS == kind;
}

static bool
FindDryPlace(const CVector &from, CVector &spot)
{
	float level;
	for(int32 i = 0; i < 256; i++){
		float angle = i*TWOPI/16.0f, dist = 40.0f + i/16*25.0f;
		spot = from + CVector(dist*Cos(angle), dist*Sin(angle), 0.0f);
		if(!CWaterLevel::GetWaterLevelNoWaves(spot.x, spot.y, spot.z, &level))
			return true;
	}
	return false;
}

static CBoat*
AddDriftBoat(CVehicle *own, int32 turn)
{
	static const int32 models[] = { MI_SPEEDER, MI_REEFER, MI_PREDATOR };
	int32 model = models[turn % ARRAY_SIZE(models)];
	CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if(!CStreaming::HasModelLoaded(model))
		return nil;
	float dist = IsDrift(turn, DRIFT_FAR) ? 170.0f : 25.0f;
	CVector spot = own->GetPosition() + own->GetForward()*dist + own->GetRight()*(turn & 1 ? 8.0f : -8.0f);
	float level;
	bool dry = IsDrift(turn, DRIFT_WRECK) && turn / NUM_DRIFTS & 1;
	if(dry && !FindDryPlace(own->GetPosition(), spot))
		return nil;
	if(!CWaterLevel::GetWaterLevelNoWaves(spot.x, spot.y, spot.z, &level)){
		if(!dry)
			return nil;
		level = 5.0f;
	}
	spot.z = level + (IsDrift(turn, DRIFT_FALL) ? 25.0f : 0.5f);
	CBoat *boat = new CBoat(model, MISSION_VEHICLE);
	boat->SetPosition(spot);
	boat->SetOrientation(0.0f, 0.0f, turn*0.7f);
	boat->SetStatus(STATUS_ABANDONED);
	CWorld::Add(boat);
	gDriftBoat = boat;
	boat->RegisterReference((CEntity**)&gDriftBoat);
	return boat;
}

static void
GiveDriver(CBoat *boat)
{
	boat->VehicleCreatedBy = RANDOM_VEHICLE; // only those get one
	boat->SetUpDriver();
	boat->VehicleCreatedBy = MISSION_VEHICLE;
}

static void
SetDrift(CBoat *boat, CVehicle *own, int32 turn)
{
	int32 round = turn / NUM_DRIFTS;
	if(turn % NUM_DRIFTS != DRIFT_ANCHOR || round & 1)
		boat->m_fOrientation = 1.0f; // as if it had been at anchor
	boat->bBoatInWater = false; // it has to find out
	boat->bPropellerInWater = false;
	switch(turn % NUM_DRIFTS){
	case DRIFT_SIMPLE:
		boat->SetStatus(STATUS_SIMPLE);
		boat->SetMoveSpeed(boat->GetForward()*0.1f);
		boat->bHasHitWall = true;
		break;
	case DRIFT_ANCHOR:
		boat->m_bIsAnchored = true;
		boat->SetMoveSpeed(0.05f, 0.02f, 0.0f);
		boat->SetTurnSpeed(0.0f, 0.0f, 0.02f);
		break;
	case DRIFT_FIRE:
		boat->m_fHealth = 140.0f;
		boat->m_fDamage = round & 1 ? 0.0f : 4000.0f;
		boat->SetMoveSpeed(0.0f, 0.1f, 0.05f);
		break;
	case DRIFT_SMOKE:
		boat->SetStatus(STATUS_PHYSICS);
		GiveDriver(boat);
		boat->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_ASTHECROWSWIMS;
		boat->AutoPilot.m_nCruiseSpeed = 20;
		boat->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		boat->AutoPilot.m_vecDestinationCoors = own->GetPosition();
		boat->bEngineOn = true;
		boat->m_fHealth = round & 1 ? 300.0f : 500.0f;
		break;
	case DRIFT_HIT: GiveDriver(boat); break;
	case DRIFT_FAR:
		boat->SetMoveSpeed(0.1f, 0.1f, 0.0f);
		boat->SetTurnSpeed(0.0f, 0.0f, 0.02f);
		if(round & 1) // on an island that is not loaded
			boat->m_nZoneLevel = LEVEL_SUBURBAN;
		break;
	case DRIFT_WRECK:
		if(round & 1){ // on land; one without a driver would do nothing so far away
			boat->SetStatus(STATUS_PHYSICS);
			boat->bBoatInWater = true;
			break;
		}
		boat->SetStatus(STATUS_WRECKED);
		boat->SetMoveSpeed(0.2f, 0.0f, 0.0f);
		break;
	default: break;
	}
}

// As much of a hit as gives this damage.
static void
HitBoat(CVehicle *boat, float damage)
{
	if(boat->pHandling->fCollisionDamageMultiplier > 0.0f)
		boat->m_fDamageImpulse = damage / boat->pHandling->fCollisionDamageMultiplier;
}

static void
HashBoat(CBoat *boat)
{
	const CVector *vectors[] = { &boat->GetPosition(), &boat->GetForward(), &boat->m_vecMoveSpeed, &boat->m_vecTurnSpeed };
	for(int32 i = 0; i < ARRAY_SIZE(vectors); i++){
		gDriftHash.F(vectors[i]->x);
		gDriftHash.F(vectors[i]->y);
		gDriftHash.F(vectors[i]->z);
	}
	gDriftHash.F(boat->m_fHealth);
	gDriftHash.F(boat->m_fDamage);
	gDriftHash.I32(boat->bHasHitWall);
	gDriftHash.F(boat->m_fOrientation);
	gDriftHash.F(boat->m_fVolumeUnderWater);
	gDriftHash.I32(boat->m_bIsAnchored);
	gDriftHash.I32(boat->bBoatInWater);
	gDriftHash.I32(boat->bPropellerInWater);
	gDriftHash.I32(boat->bIsInWater);
	gDriftHash.I32(boat->GetStatus());
	gDriftHash.I32(EntityRef(boat->m_pSetOnFireEntity));
}

static void
UpdateDrift(void)
{
	enum { DRIFT_FRAMES = 60 };
	static const float damages[] = { 20.0f, 30.0f, 70.0f, 400.0f, 5000.0f };
	int32 frame = ViewFrame();
	CVehicle *own = FindPlayerVehicle();
	if(frame < 0 || own == nil || !own->IsBoat())
		return;
	int32 turn = frame / DRIFT_FRAMES, step = frame % DRIFT_FRAMES;
	if(step == 0){
		RemoveDriftBoat();
		CBoat *boat = AddDriftBoat(own, turn);
		if(boat)
			SetDrift(boat, own, turn);
		DebugCamMode = turn % 7 == 3 ? CCam::MODE_TOPDOWN : CCam::MODE_NONE;
		if(gTrace)
			fprintf(gTrace, "# drift %d %d at frame %d: %s\n", turn % NUM_DRIFTS, turn / NUM_DRIFTS, gFrame, boat ? "ok" : "no");
	}
	if(step % 10 == 5){
		int32 hit = step / 10 + turn;
		own->m_fHealth = hit % 3 == 0 ? 200.0f : 1000.0f; // the player goes on
		own->bTakeLessDamage = hit % 4 == 1;
		HitBoat(own, damages[hit % (ARRAY_SIZE(damages) - 2)]);
		if(gDriftBoat && IsDrift(turn, DRIFT_HIT)){
			gDriftBoat->bTakeLessDamage = hit % 4 == 1;
			gDriftBoat->bCollisionProof = hit % 6 == 5;
			HitBoat(gDriftBoat, damages[hit % ARRAY_SIZE(damages)]);
			gDriftBoat->m_pDamageEntity = own;
		}
	}
	HashBoat((CBoat*)own);
	if(gDriftBoat)
		HashBoat(gDriftBoat);
}

// A hydrant is torn loose twice: it sprays at the first hit, and not again at the second.
static bool
HitHydrantTwice(CPlayerPed *player)
{
	static const Smash hydrant = { "fire_hydrant", 0, false };
	CPhysical *car = player->bInVehicle ? player->m_pMyVehicle : FindRamCar(0, player);
	if(car == nil || !PlaceObjectToSmash(hydrant, PlaceAround(player, 9.0f, 0.0f)))
		return false;
	CObject *object = gSmashed;
	object->m_fUprootLimit = 0.0f;
	CVector speed = car->m_vecMoveSpeed, turnSpeed = car->m_vecTurnSpeed;
	CVector friction = car->m_vecMoveFriction, turnFriction = car->m_vecTurnFriction;
	for(int32 i = 0; i < 2; i++){
		CColPoint point;
		point.point = car->GetPosition();
		point.normal = CVector(1.0f, 0.0f, 0.0f);
		point.surfaceA = point.surfaceB = SURFACE_TARMAC;
		point.pieceA = point.pieceB = 0;
		point.depth = 0.0f;
		car->SetMoveSpeed(-0.2f, 0.0f, 0.0f);
		car->SetTurnSpeed(0.0f, 0.0f, 0.0f);
		float impulseA = -1.0f, impulseB = -1.0f;
		gWordsHash.I32(car->ApplyCollision(object, point, impulseA, impulseB));
		gWordsHash.F(impulseA);
		gWordsHash.I32(object->GetIsStatic());
		gWordsHash.I32(object->bHasBeenDamaged);
		int32 sprays = 0;
		for(CParticleObject *spray = CParticleObject::pCloseListHead; spray; spray = spray->m_pNext)
			sprays += spray->m_Type == POBJECT_FIRE_HYDRANT;
		gWordsHash.I32(sprays);
		if(gTrace)
			fprintf(gTrace, "# hydrant hit %d at frame %d: %d spray\n", i + 1, gFrame, sprays);
		if(object->m_movingListNode)
			object->RemoveFromMovingList();
		object->SetIsStatic(true);
		object->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		object->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	}
	for(CParticleObject *spray = CParticleObject::pCloseListHead; spray; spray = spray->m_pNext)
		if(spray->m_Type == POBJECT_FIRE_HYDRANT)
			spray->m_nRemoveTimer = CTimer::GetTimeInMilliseconds() + 200;
	car->SetMoveSpeed(speed);
	car->m_vecTurnSpeed = turnSpeed;
	car->m_vecMoveFriction = friction;
	car->m_vecTurnFriction = turnFriction;
	return true;
}

// "words": every 375 frames, in turn as in the English, French, German, Spanish and Italian game: the result of a mission
// that stays until it fades out, a picture of a script, the names of a place and a car while no message is there, the
// words for a dead player, and the sight of the gun in a car. In between a hydrant is hit twice.
static void
UpdateWords(void)
{
	enum { WORDS_FRAMES = 375, NUM_LANGUAGES = 5 };
	static const int32 languages[NUM_LANGUAGES] = { CMenuManager::LANGUAGE_AMERICAN, CMenuManager::LANGUAGE_FRENCH, CMenuManager::LANGUAGE_GERMAN,
		CMenuManager::LANGUAGE_SPANISH, CMenuManager::LANGUAGE_ITALIAN };
	static const int32 names[] = { 5, 7, 10, 11, 12 };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil)
		return;
	int32 round = frame / WORDS_FRAMES, step = frame % WORDS_FRAMES, lang = round % NUM_LANGUAGES;
	// only what the display asks for; the texts stay as they are
	CGame::frenchGame = lang == 1;
	CGame::germanGame = lang == 2;
	FrontEndMenuManager.m_PrefsLanguage = languages[lang];
	intro_script_rectangle &rect = CTheScripts::IntroRectangles[0];
	rect.m_bIsUsed = step >= 20 && step < 60;
	rect.m_bBeforeFade = true;
	rect.m_nTextureId = round & 1 ? 0 : -1;
	rect.m_sRect = CRect(50.0f + step, 90.0f, 100.0f + 2*step, 50.0f);
	rect.m_sColor = CRGBA(200, 100, 50, 200);
	DebugCamMode = step >= 330 && step < 370 ? CCam::MODE_1STPERSON_RUNABOUT : CCam::MODE_NONE;
	switch(step){
	case 0:
		CMessages::ClearAllMessagesDisplayedByGame();
		CMessages::AddBigMessage(HudText(7), 7000, 0);
		break;
	case 280: CMessages::ClearAllMessagesDisplayedByGame(); break;
	case 285:
		CHud::SetZoneName(HudText(names[round % ARRAY_SIZE(names)]));
		CHud::SetVehicleName(HudText(names[(round + 1) % ARRAY_SIZE(names)]));
		break;
	case 150: HitHydrantTwice(player); break;
	case 320: CMessages::AddBigMessage(HudText(7), 1500, 2); break;
	default: break;
	}
	if(gTrace && (step == 0 || step == 275))
		fprintf(gTrace, "# words %d %d at frame %d: result %d\n", round, step, gFrame, CHud::m_BigMessage[0][0] != 0);
}

// "alight": every 100 or 200 frames a coach, a van or a car stands near the player with people in it, and one of them gets out:
// through each door, with another car close to one side or to both, in low cars and vans, and from a seat behind the third
// passenger. Ten frames later the next one wants to get out through the same door.
enum { ALIGHT_DRIVER = -1, ALIGHT_LEFT_WALL = 1, ALIGHT_RIGHT_WALL = 2, ALIGHT_LOW = 4, ALIGHT_RANDOM = 8, ALIGHT_FLEES = 16, ALIGHT_ALONE = 32 };

struct AlightTurn
{
	int32 model;
	uint32 door; // 0: the ped chooses one
	int32 seat;
	int32 passengers;
	int32 how;
};

static const AlightTurn aAlightTurns[] = {
	{ MI_KURUMA, CAR_DOOR_LR, 1, 3, ALIGHT_LEFT_WALL | ALIGHT_RANDOM },
	{ MI_COACH, CAR_DOOR_LF, 1, 2, 0 },
	{ MI_COACH, CAR_DOOR_RF, ALIGHT_DRIVER, 1, 0 },
	{ MI_KURUMA, CAR_DOOR_LR, 1, 2, ALIGHT_LEFT_WALL },
	{ MI_KURUMA, CAR_DOOR_LR, 1, 3, ALIGHT_LEFT_WALL },
	{ MI_KURUMA, CAR_DOOR_RR, 2, 3, ALIGHT_RIGHT_WALL },
	{ MI_KURUMA, CAR_DOOR_RF, 0, 1, ALIGHT_LEFT_WALL | ALIGHT_RIGHT_WALL },
	{ MI_KURUMA, CAR_DOOR_LF, ALIGHT_DRIVER, 0, ALIGHT_LEFT_WALL | ALIGHT_RIGHT_WALL | ALIGHT_RANDOM },
	{ MI_KURUMA, CAR_DOOR_LR, 1, 2, ALIGHT_LOW },
	{ MI_KURUMA, CAR_DOOR_RR, 2, 3, ALIGHT_LOW },
	{ MI_KURUMA, CAR_DOOR_RF, 0, 1, ALIGHT_LOW | ALIGHT_FLEES },
	{ MI_PONY, 0, 3, 5, 0 },
	{ MI_COACH, 0, 0, 3, ALIGHT_LEFT_WALL },
	{ MI_COACH, 0, ALIGHT_DRIVER, 0, ALIGHT_LEFT_WALL | ALIGHT_FLEES },
	{ MI_COACH, CAR_DOOR_RF, 0, 1, ALIGHT_RIGHT_WALL | ALIGHT_ALONE },
	{ MI_KURUMA, CAR_DOOR_RF, 0, 1, ALIGHT_RIGHT_WALL | ALIGHT_ALONE },
	{ MI_KURUMA, CAR_DOOR_LF, ALIGHT_DRIVER, 1, ALIGHT_LEFT_WALL },
	{ MI_KURUMA, CAR_DOOR_LF, ALIGHT_DRIVER, 0, ALIGHT_LEFT_WALL },
	{ MI_KURUMA, CAR_DOOR_LF, ALIGHT_DRIVER, 1, ALIGHT_LEFT_WALL | ALIGHT_RANDOM },
	{ MI_KURUMA, CAR_DOOR_RF, 0, 1, ALIGHT_RIGHT_WALL | ALIGHT_RANDOM },
	{ MI_KURUMA, CAR_DOOR_RR, 2, 3, ALIGHT_RIGHT_WALL | ALIGHT_RANDOM },
	{ MI_KURUMA, CAR_DOOR_LR, 1, 2, ALIGHT_LOW },
	{ MI_KURUMA, CAR_DOOR_RR, 0, 1, ALIGHT_RIGHT_WALL }
};

static bool
FillCarToAlight(CPlayerPed *player, const AlightTurn &turn)
{
	RemoveBesideWalls();
	RemoveFollowPeds();
	RemoveErrandCar();
	CVehicle *car = FindRoomForCar(player, turn.model);
	if(car == nil)
		return false;
	if(turn.how & ALIGHT_LOW)
		car->bLowVehicle = true;
	CVector place = car->GetPosition() + car->GetRight()*5.0f;
	if(!(turn.how & ALIGHT_ALONE)){
		CPed *driver = AddStandingPed(place);
		if(driver == nil)
			return false;
		SeatPed(driver, car, OBJECTIVE_ENTER_CAR_AS_DRIVER);
	}
	if(turn.passengers > car->m_nNumMaxPassengers)
		car->m_nNumMaxPassengers = ARRAY_SIZE(car->pPassengers);
	AddPassengers(car, place, turn.passengers);
	car->SetStatus(STATUS_ABANDONED);
	return true;
}

static CPed*
FindPedOnSeat(CVehicle *car, int32 seat)
{
	return seat == ALIGHT_DRIVER ? car->pDriver : car->pPassengers[seat];
}

static void
GetOutOfCar(CVehicle *car, const AlightTurn &turn)
{
	for(int32 side = 0; side < 2; side++)
		if(turn.how & (side ? ALIGHT_RIGHT_WALL : ALIGHT_LEFT_WALL))
			PutWallBeside(car, side, 0.1f);
	car->SetMoveSpeed(0.0f, 0.0f, 0.0f); // nobody gets out of a car that still settles
	car->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	CPed *ped = FindPedOnSeat(car, turn.seat);
	if(ped == nil)
		return;
	WatchPed(ped);
	ped->CharCreatedBy = turn.how & ALIGHT_RANDOM ? RANDOM_CHAR : MISSION_CHAR;
	if(turn.how & ALIGHT_FLEES)
		ped->m_nPedState = PED_FLEE_POS;
	ped->SetExitCar(car, turn.door);
	if(gTrace)
		fprintf(gTrace, "# alight in frame %d: door %d, state %d, anim %d\n", gFrame, (int)ped->m_vehDoor, ped->m_nPedState,
			ped->m_pVehicleAnim ? ped->m_pVehicleAnim->animId : -1);
}

static void
GetOutNext(CVehicle *car, const AlightTurn &turn)
{
	for(int32 i = 0; i < turn.passengers; i++){
		CPed *next = car->pPassengers[i];
		if(next && next != gWatchedPed){
			car->SetMoveSpeed(0.0f, 0.0f, 0.0f);
			car->SetTurnSpeed(0.0f, 0.0f, 0.0f);
			next->SetExitCar(car, turn.door);
			gAlightHash.U32(next->m_vehDoor);
			gAlightHash.I32(next->m_nPedState);
			return;
		}
	}
}

// A coach or a van takes two parts of the time: its people need longer.
static int32
FindAlightTurn(int32 part, int32 &partOfTurn)
{
	partOfTurn = part;
	for(int32 i = 0; i < ARRAY_SIZE(aAlightTurns); i++){
		int32 parts = aAlightTurns[i].model == MI_KURUMA ? 1 : 2;
		if(partOfTurn < parts)
			return i;
		partOfTurn -= parts;
	}
	return -1;
}

static void
UpdateAlight(void)
{
	enum { PART_FRAMES = 100, FRAME_TO_GET_OUT = 12 };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil || player->bInVehicle)
		return;
	int32 part, no = FindAlightTurn(frame / PART_FRAMES, part);
	if(no < 0)
		return;
	const AlightTurn &turn = aAlightTurns[no];
	int32 frameOfTurn = part*PART_FRAMES + frame % PART_FRAMES;
	if(gWatchedPed){
		gAlightHash.U32(gWatchedPed->m_vehDoor);
		gAlightHash.I32(gWatchedPed->m_nPedState);
		gAlightHash.I32(gWatchedPed->bInVehicle);
		gAlightHash.I32(gWatchedPed->bRenderPedInCar);
	}
	if(gErrandCar){
		gAlightHash.I32(gErrandCar->GetStatus());
		gAlightHash.I32(gErrandCar->m_nGettingOutFlags);
		for(int32 door = DOOR_FRONT_LEFT; door <= DOOR_REAR_RIGHT; door++)
			gAlightHash.F(((CAutomobile*)gErrandCar)->Doors[door].GetAngleOpenRatio());
	}
	if(frameOfTurn == 0){
		if(gTrace && gWatchedPed)
			fprintf(gTrace, "# before frame %d: in a car %d, state %d\n", gFrame, (int)gWatchedPed->bInVehicle, gWatchedPed->m_nPedState);
		bool ok = FillCarToAlight(player, turn);
		if(gTrace)
			fprintf(gTrace, "# alight %d at frame %d: %s\n", no, gFrame, ok ? "ok" : "no");
	}else if(gErrandCar && frameOfTurn == FRAME_TO_GET_OUT)
		GetOutOfCar(gErrandCar, turn);
	else if(gErrandCar && frameOfTurn == FRAME_TO_GET_OUT + 10)
		GetOutNext(gErrandCar, turn);
}

// "opcodes": use it with "freeroam". The driver writes commands for scripts into the unused end of the script space and
// runs them one by one, as a script of the game would: nearly all commands that the missions of the other runs never
// reach. Every round uses other surroundings: the player and a ped on foot or in cars, places near or far, with a height
// or with the ground to look for, corners the other way round. The answers, the variables and how far the script has
// moved go into the hash. The letters of the arguments:
//   P p q v w o  the player, two peds, two cars and an object of this round    L0 G0  a local or global variable, >  a result
//   @1 @2 @3 @f  places, @xy @fxy without height, @A @b @a @a3 @far  areas     m  whether to show a marker
//   'M 'KEY      a model or a text's name     S  a script that ends at once    .  the end of a list
//   +c +p +h /3  only while the player or the ped is in a car, or Catalina's helicopter flies; only every third round
//   !3           only in the first three rounds
enum { OP_CALLS = 8, OP_LOCALS = NUM_LOCAL_VARS, OP_GLOBALS = 4, OP_STUB = SIZE_SCRIPT_SPACE - 1024, OP_CODE = OP_STUB + 16 };
static const struct { int32 command; const char *args; } aOpCalls[] = {
	{ COMMAND_START_CATALINA_HELI, "" },
	{ COMMAND_CREATE_CHAR, "4 'M @2 >L4" },
	{ COMMAND_CHAR_WANDER_DIR, "L4 3" },
	{ COMMAND_DELETE_CHAR, "L4" },
	{ COMMAND_CREATE_CHAR, "6 'C @2 >L4" },
	{ COMMAND_DELETE_CHAR, "L4" },
	{ COMMAND_CREATE_CHAR, "16 'D @2 >L4" },
	{ COMMAND_DELETE_CHAR, "L4" },
	{ COMMAND_CREATE_CAR, "'V @2 >L5" },
	{ COMMAND_SET_CAR_COORDINATES, "L5 @3" },
	{ COMMAND_CREATE_CHAR_INSIDE_CAR, "L5 4 'M >L4" },
	{ COMMAND_CREATE_CHAR_AS_PASSENGER, "L5 4 'M 0 >L6" },
	{ COMMAND_CREATE_CHAR_AS_PASSENGER, "L5 6 'C -1 >L7" },
	{ COMMAND_GET_CHAR_IN_CAR_PASSENGER_SEAT, "L5 0 >L4" },
	{ COMMAND_CAR_WANDER_RANDOMLY, "L5" },
	{ COMMAND_SET_CAR_CRUISE_SPEED, "L5 20.0" },
	{ COMMAND_CAR_GOTO_COORDINATES, "L5 @1" },
	{ COMMAND_SET_JAMES_CAR_ON_PATH_TO_PLAYER, "L5" },
	{ COMMAND_CAR_GOTO_COORDINATES_ACCURATE, "L5 @1" },
	{ COMMAND_SET_CAR_MISSION, "L5 1" },
	{ COMMAND_CAR_SET_IDLE, "L5" },
	{ COMMAND_SET_ALL_OCCUPANTS_OF_CAR_LEAVE_CAR, "L5" },
	{ COMMAND_DELETE_CHAR, "L7" },
	{ COMMAND_DELETE_CHAR, "L6" },
	{ COMMAND_DELETE_CHAR, "L4" },
	{ COMMAND_DELETE_CAR, "L5" },
	{ COMMAND_CREATE_OBJECT, "'O @2 >L4" },
	{ COMMAND_CREATE_OBJECT_NO_OFFSET, "'O @3 >L5" },
	{ COMMAND_PLACE_OBJECT_RELATIVE_TO_OBJECT, "L4 L5 0.5 1.0 1.5" },
	{ COMMAND_SET_OBJECT_COORDINATES, "L4 @2" },
	{ COMMAND_SET_OBJECT_ROTATION, "L4 10.0 20.0 30.0" },
	{ COMMAND_SET_OBJECT_DYNAMIC, "L4 1" },
	{ COMMAND_ADD_TO_OBJECT_VELOCITY, "L4 0.1 0.2 0.3" },
	{ COMMAND_DOES_OBJECT_EXIST, "L4" },
	{ COMMAND_START_BOAT_FOAM_ANIMATION, "" },
	{ COMMAND_UPDATE_BOAT_FOAM_ANIMATION, "L4" },
	{ COMMAND_MARK_OBJECT_AS_NO_LONGER_NEEDED, "L5" },
	{ COMMAND_DELETE_OBJECT, "L4" },
	{ COMMAND_DELETE_OBJECT, "L5" },
	{ COMMAND_DOES_OBJECT_EXIST, "L4" },
	{ COMMAND_ADD_ROUTE_POINT, "0 @2" },
	{ COMMAND_ADD_ROUTE_POINT, "0 @3" },
	{ COMMAND_SET_CHAR_OBJ_FOLLOW_ROUTE, "p 0 1" },
	{ COMMAND_REMOVE_ROUTE, "0" },
	{ COMMAND_SET_CHAR_AS_LEADER, "p q" },
	{ COMMAND_IS_CHAR_IN_CHARS_GROUP, "p q" },
	{ COMMAND_GET_NUMBER_OF_FOLLOWERS, "q >L4" },
	{ COMMAND_SET_CHAR_OBJ_FOLLOW_CHAR_IN_FORMATION, "p q 3" },
	{ COMMAND_LEAVE_GROUP, "p" },
	{ COMMAND_SET_PLAYER_AS_LEADER, "p P" },
	{ COMMAND_LEAVE_GROUP, "p" },
	{ COMMAND_CREATE_MONEY_PICKUP, "@3 50 >L9" },
	{ COMMAND_ADD_BLIP_FOR_PICKUP_OLD, "L9 2 3 >L4" },
	{ COMMAND_CHANGE_BLIP_COLOUR, "L4 1" },
	{ COMMAND_DIM_BLIP, "L4 1" },
	{ COMMAND_CHANGE_BLIP_SCALE, "L4 2" },
	{ COMMAND_REMOVE_BLIP, "L4" },
	{ COMMAND_ADD_BLIP_FOR_PICKUP, "L9 >L4" },
	{ COMMAND_REMOVE_BLIP, "L4" },
	{ COMMAND_ADD_SPRITE_BLIP_FOR_PICKUP, "L9 5 >L4" },
	{ COMMAND_REMOVE_BLIP, "L4" },
	{ COMMAND_REMOVE_PICKUP, "L9" },
	{ COMMAND_ADD_BLIP_FOR_CAR_OLD, "v 1 3 >L4" },
	{ COMMAND_REMOVE_BLIP, "L4" },
	{ COMMAND_ADD_BLIP_FOR_CHAR_OLD, "p 2 2 >L4" },
	{ COMMAND_REMOVE_BLIP, "L4" },
	{ COMMAND_ADD_BLIP_FOR_OBJECT_OLD, "o 3 1 >L4" },
	{ COMMAND_REMOVE_BLIP, "L4" },
	{ COMMAND_ADD_BLIP_FOR_COORD_OLD, "@2 4 3 >L4" },
	{ COMMAND_REMOVE_BLIP, "L4" },
	{ COMMAND_ADD_BLIP_FOR_CONTACT_POINT, "@2 >L4" },
	{ COMMAND_REMOVE_BLIP, "L4" },
	{ COMMAND_ADD_BLIP_FOR_OBJECT, "o >L4" },
	{ COMMAND_REMOVE_BLIP, "L4" },
	{ COMMAND_ADD_SPRITE_BLIP_FOR_CAR, "v 6 >L4" },
	{ COMMAND_REMOVE_BLIP, "L4" },
	{ COMMAND_ADD_SPRITE_BLIP_FOR_CHAR, "p 7 >L4" },
	{ COMMAND_REMOVE_BLIP, "L4" },
	{ COMMAND_ADD_SPRITE_BLIP_FOR_OBJECT, "o 8 >L4" },
	{ COMMAND_REMOVE_BLIP, "L4" },
	{ COMMAND_ADD_SPHERE, "@2 3.0 >L4" },
	{ COMMAND_REMOVE_SPHERE, "L4" },
	{ COMMAND_START_SCRIPT_FIRE, "@f >L4" },
	{ COMMAND_SET_SCRIPT_FIRE_AUDIO, "L4 0" },
	{ COMMAND_IS_SCRIPT_FIRE_EXTINGUISHED, "L4" },
	{ COMMAND_REMOVE_SCRIPT_FIRE, "L4" },
	{ COMMAND_START_SCRIPT_FIRE, "@f >L4" },
	{ COMMAND_REMOVE_ALL_SCRIPT_FIRES, "" },
	{ COMMAND_CREATE_CAR, "'B @f >L5" },
	{ COMMAND_BOAT_GOTO_COORDS, "L5 @1" },
	{ COMMAND_SET_BOAT_CRUISE_SPEED, "L5 12.0" },
	{ COMMAND_BOAT_STOP, "L5" },
	{ COMMAND_DELETE_CAR, "L5" },
	{ COMMAND_ADD_STUCK_CAR_CHECK, "v 2.0 1000" },
	{ COMMAND_IS_CAR_STUCK, "v" },
	{ COMMAND_REMOVE_STUCK_CAR_CHECK, "v" },
	{ COMMAND_ADD_UPSIDEDOWN_CAR_CHECK, "v" },
	{ COMMAND_IS_CAR_STUCK_ON_ROOF, "v" },
	{ COMMAND_REMOVE_UPSIDEDOWN_CAR_CHECK, "v" },
	{ COMMAND_HAS_CATALINA_HELI_BEEN_SHOT_DOWN, "+h" },
	{ COMMAND_CATALINA_HELI_TAKE_OFF, "+h" },
	{ COMMAND_GRAB_CATALINA_HELI, ">L4" },
	{ COMMAND_START_PACMAN_RACE, "0" },
	{ COMMAND_CLEAR_PACMAN, "" },
	{ COMMAND_START_PACMAN_SCRAMBLE, "!3 @f 20.0 5" },
	{ COMMAND_ADD_POWER_PILL, "@f" },
	{ COMMAND_START_PACMAN_RECORD, "" },
	{ COMMAND_GET_NUMBER_OF_POWER_PILLS_EATEN, ">L4" },
	{ COMMAND_GET_NUMBER_OF_POWER_PILLS_CARRIED, ">L4" },
	{ COMMAND_CLEAR_NUMBER_OF_POWER_PILLS_CARRIED, "" },
	{ COMMAND_CLEAR_NUMBER_OF_POWER_PILLS_EATEN, "" },
	{ COMMAND_CLEAR_PACMAN, "" },
	{ COMMAND_FORCE_WEATHER, "1" },
	{ COMMAND_RELEASE_WEATHER, "" },
	{ COMMAND_SET_PLAYER_CONTROL, "P 0" },
	{ COMMAND_SET_PLAYER_CONTROL, "P 1" },
	{ COMMAND_ENABLE_PLAYER_CONTROL_CAMERA, "" },
	{ COMMAND_POINT_CAMERA_AT_PLAYER, "P 15 1" },
	{ COMMAND_POINT_CAMERA_AT_CAR, "v 15 2" },
	{ COMMAND_RESTORE_CAMERA_JUMPCUT, "" },
	{ COMMAND_SET_CAMERA_IN_FRONT_OF_PLAYER, "" },
	{ COMMAND_SET_INTERPOLATION_PARAMETERS, "20.0 500" },
	{ COMMAND_START_CREDITS, "" },
	{ COMMAND_ARE_CREDITS_FINISHED, "" },
	{ COMMAND_STOP_CREDITS, "" },
	{ COMMAND_DRAW_SPRITE, "1 100.0 100.0 50.0 60.0 200 150 100 255" },
	{ COMMAND_DRAW_RECT, "200.0 100.0 40.0 30.0 10 20 30 200" },
	{ COMMAND_SET_SPRITES_DRAW_BEFORE_FADE, "1" },
	{ COMMAND_SET_TEXT_DRAW_BEFORE_FADE, "1" },
	{ COMMAND_SET_TEXT_RIGHT_JUSTIFY, "1" },
	{ COMMAND_DISPLAY_TEXT_WITH_NUMBER, "100.0 100.0 'MONEY 7" },
	{ COMMAND_DISPLAY_TEXT_WITH_2_NUMBERS, "120.0 100.0 'MONEY 7 8" },
	{ COMMAND_DISPLAY_ONSCREEN_TIMER_WITH_STRING, "G0 'MONEY" },
	{ COMMAND_FREEZE_ONSCREEN_TIMER, "1" },
	{ COMMAND_FREEZE_ONSCREEN_TIMER, "0" },
	{ COMMAND_CLEAR_ONSCREEN_TIMER, "G0" },
	{ COMMAND_DISPLAY_ONSCREEN_COUNTER, "G1 0" },
	{ COMMAND_CLEAR_ONSCREEN_COUNTER, "G1" },
	{ COMMAND_DISPLAY_ONSCREEN_COUNTER_WITH_STRING, "G1 1 'MONEY" },
	{ COMMAND_CLEAR_ONSCREEN_COUNTER, "G1" },
	{ COMMAND_START_NEW_SCRIPT, "S 1 G0 L1 -300 100000 1.5 ." },
	{ COMMAND_GOTO_IF_TRUE, "S" },
	{ COMMAND_ANDOR, "0" },
	{ COMMAND_ANDOR, "1" },
	{ COMMAND_IS_CHAR_ON_FOOT, "p" },
	{ COMMAND_IS_PLAYER_ON_FOOT, "P" },
	{ COMMAND_ANDOR, "21" },
	{ COMMAND_IS_CHAR_ON_FOOT, "p" },
	{ COMMAND_IS_PLAYER_ON_FOOT, "P" },
	{ COMMAND_STORE_WANTED_LEVEL, "P >L4" },
	{ COMMAND_ALTER_WANTED_LEVEL, "P 2" },
	{ COMMAND_IS_WANTED_LEVEL_GREATER, "P 1" },
	{ COMMAND_ALTER_WANTED_LEVEL_NO_DROP, "P 1" },
	{ COMMAND_ALTER_WANTED_LEVEL, "P 0" },
	{ COMMAND_SET_PLAYER_HOOKER, "P q" },
	{ COMMAND_SET_PLAYER_HOOKER, "P -1" },
	{ COMMAND_OVERRIDE_HOSPITAL_LEVEL, "1" },
	{ COMMAND_OVERRIDE_HOSPITAL_LEVEL, "0" },
	{ COMMAND_OVERRIDE_POLICE_STATION_LEVEL, "1" },
	{ COMMAND_OVERRIDE_POLICE_STATION_LEVEL, "0" },
	{ COMMAND_SWITCH_ROADS_OFF_ANGLED, "@a3 4.0" },
	{ COMMAND_SWITCH_ROADS_ON_ANGLED, "@a3 4.0" },
	{ COMMAND_SWITCH_PED_ROADS_ON_ANGLED, "@a3 4.0" },
	{ COMMAND_SWITCH_ROADS_ON, "@b" },
	{ COMMAND_SET_GENERATE_CARS_AROUND_CAMERA, "1" },
	{ COMMAND_SET_GENERATE_CARS_AROUND_CAMERA, "0" },
	{ COMMAND_ACTIVATE_GARAGE, "0" },
	{ COMMAND_DEACTIVATE_GARAGE, "0" },
	{ COMMAND_ACTIVATE_GARAGE, "0" },
	{ COMMAND_STORE_CAR_PLAYER_IS_IN, "+c P >L4" },
	{ COMMAND_STORE_CAR_CHAR_IS_IN, "+p p >L4" },
	{ COMMAND_STORE_CAR_CHAR_IS_IN_NO_SAVE, "+p p >L4" },
	{ COMMAND_SET_CHAR_OBJ_FLEE_ON_FOOT_TILL_SAFE, "p" },
	{ COMMAND_SET_CHAR_OBJ_GUARD_SPOT, "p @2" },
	{ COMMAND_SET_CHAR_OBJ_GUARD_AREA, "p @A" },
	{ COMMAND_SET_CHAR_OBJ_WAIT_IN_CAR, "p" },
	{ COMMAND_IS_CAR_STOPPED_IN_AREA_3D, "v @b m" },
	{ COMMAND_LOCATE_STOPPED_CAR_3D, "v @1 6.0 6.0 6.0 m" },
	{ COMMAND_GET_GAME_TIMER, ">L4" },
	{ COMMAND_TURN_CHAR_TO_FACE_COORD, "p @2" },
	{ COMMAND_TURN_PLAYER_TO_FACE_COORD, "P @2" },
	{ COMMAND_DONT_REMOVE_CHAR, "p" },
	{ COMMAND_DONT_REMOVE_CAR, "v" },
	{ COMMAND_SET_CHAR_OBJ_KILL_CHAR_ON_FOOT, "p q" },
	{ COMMAND_SET_CHAR_OBJ_KILL_PLAYER_ON_FOOT, "p P" },
	{ COMMAND_SET_CHAR_OBJ_KILL_CHAR_ANY_MEANS, "p q" },
	{ COMMAND_SET_CHAR_OBJ_KILL_PLAYER_ANY_MEANS, "p P" },
	{ COMMAND_SET_CHAR_OBJ_FLEE_CHAR_ON_FOOT_TILL_SAFE, "p q" },
	{ COMMAND_SET_CHAR_OBJ_FLEE_PLAYER_ON_FOOT_TILL_SAFE, "p P" },
	{ COMMAND_SET_CHAR_OBJ_FLEE_CHAR_ON_FOOT_ALWAYS, "p q" },
	{ COMMAND_SET_CHAR_OBJ_FLEE_PLAYER_ON_FOOT_ALWAYS, "p P" },
	{ COMMAND_SET_CHAR_OBJ_GOTO_CHAR_ON_FOOT, "p q" },
	{ COMMAND_SET_CHAR_OBJ_GOTO_PLAYER_ON_FOOT, "p P" },
	{ COMMAND_SET_CHAR_OBJ_ENTER_CAR_AS_DRIVER, "p v" },
	{ COMMAND_SET_CHAR_OBJ_DESTROY_CAR, "p v" },
	{ COMMAND_SET_CHAR_OBJ_GOTO_AREA_ON_FOOT, "p @A" },
	{ COMMAND_PRINT_WITH_NUMBER, "'MONEY 1 1 1" },
	{ COMMAND_SET_CAR_DENSITY_MULTIPLIER, "1.0" },
	{ COMMAND_SET_CAR_HEAVY, "v 1" },
	{ COMMAND_ACTIVATE_CRANE, "@xy @A @f 90.0" },
	{ COMMAND_DEACTIVATE_CRANE, "@xy" },
	{ COMMAND_IS_CAR_IN_AIR_PROPER, "v" },
	{ COMMAND_IS_PLAYER_IN_AREA_3D, "P @b m" },
	{ COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_3D, "P @b m" },
	{ COMMAND_IS_PLAYER_IN_AREA_IN_CAR_3D, "P @b m" },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_3D, "P @b m" },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D, "P @b m" },
	{ COMMAND_IS_PLAYER_IN_AREA_2D, "P @A m" },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_2D, "P @A m" },
	{ COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_2D, "P @A m" },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_2D, "P @A m" },
	{ COMMAND_IS_PLAYER_IN_AREA_IN_CAR_2D, "P @A m" },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_2D, "P @A m" },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D, "P @b m" },
	{ COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D, "P @a3 5.0 m" },
	{ COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D, "P @a3 5.0 m" },
	{ COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D, "P @a3 5.0 m" },
	{ COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_2D, "P @a 5.0 m" },
	{ COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_2D, "P @a 5.0 m" },
	{ COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_2D, "P @a 5.0 m" },
	{ COMMAND_IS_PLAYER_IN_ANGLED_AREA_2D, "P @a 5.0 m" },
	{ COMMAND_IS_PLAYER_IN_ANGLED_AREA_3D, "P @a3 5.0 m" },
	{ COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_2D, "P @a 5.0 m" },
	{ COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_3D, "P @a3 5.0 m" },
	{ COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_2D, "P @a 5.0 m" },
	{ COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_3D, "P @a3 5.0 m" },
	{ COMMAND_IS_CHAR_IN_AREA_3D, "p @b m" },
	{ COMMAND_IS_CHAR_IN_AREA_ON_FOOT_3D, "p @b m" },
	{ COMMAND_IS_CHAR_IN_AREA_IN_CAR_3D, "p @b m" },
	{ COMMAND_IS_CHAR_STOPPED_IN_AREA_3D, "p @b m" },
	{ COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D, "p @b m" },
	{ COMMAND_IS_CHAR_IN_AREA_2D, "p @A m" },
	{ COMMAND_IS_CHAR_STOPPED_IN_AREA_2D, "p @A m" },
	{ COMMAND_IS_CHAR_IN_AREA_ON_FOOT_2D, "p @A m" },
	{ COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_2D, "p @A m" },
	{ COMMAND_IS_CHAR_IN_AREA_IN_CAR_2D, "p @A m" },
	{ COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_2D, "p @A m" },
	{ COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D, "p @b m" },
	{ COMMAND_IS_CAR_IN_AREA_3D, "v @b m" },
	{ COMMAND_IS_CAR_STOPPED_IN_AREA_2D, "v @A m" },
	{ COMMAND_IS_CAR_IN_AREA_2D, "v @A m" },
	{ COMMAND_IS_CHAR_IN_CONTROL, "p" },
	{ COMMAND_HAS_MILITARY_CRANE_COLLECTED_ALL_CARS, "" },
	{ COMMAND_SET_UPSIDEDOWN_CAR_NOT_DAMAGED, "v 1" },
	{ COMMAND_CLEAR_THREAT_FOR_PED_TYPE, "8 1" },
	{ COMMAND_GET_CAR_COLOURS, "v >L4 >L5" },
	{ COMMAND_SET_ALL_CARS_CAN_BE_DAMAGED, "1" },
	{ COMMAND_SET_CAR_CAN_BE_DAMAGED, "v 1" },
	{ COMMAND_GET_BODY_CAST_HEALTH, ">L4" },
	{ COMMAND_SET_CHARS_CHATTING, "p q 3000" },
	{ COMMAND_SET_CAR_STAYS_IN_CURRENT_LEVEL, "v 1" },
	{ COMMAND_SET_CHAR_STAYS_IN_CURRENT_LEVEL, "p 1" },
	{ COMMAND_REGISTER_4X4_ONE_TIME, "1" },
	{ COMMAND_REGISTER_4X4_TWO_TIME, "1" },
	{ COMMAND_REGISTER_4X4_THREE_TIME, "1" },
	{ COMMAND_REGISTER_4X4_MAYHEM_TIME, "1" },
	{ COMMAND_REGISTER_CRIMINAL_CAUGHT, "" },
	{ COMMAND_REGISTER_FIRE_EXTINGUISHED, "" },
	{ COMMAND_TURN_PHONE_ON, "0" },
	{ COMMAND_REGISTER_LONGEST_DODO_FLIGHT, "1" },
	{ COMMAND_REGISTER_DEFUSE_BOMB_TIME, "1" },
	{ COMMAND_BLOW_UP_RC_BUGGY, "" },
	{ COMMAND_IS_FRENCH_GAME, "" },
	{ COMMAND_IS_GERMAN_GAME, "" },
	{ COMMAND_CLEAR_MISSION_AUDIO, "" },
	{ COMMAND_SET_FADE_IN_AFTER_NEXT_ARREST, "1" },
	{ COMMAND_SET_FADE_IN_AFTER_NEXT_DEATH, "1" },
	{ COMMAND_SET_GANG_PED_MODEL_PREFERENCE, "1 -1" },
	{ COMMAND_SET_CHAR_USE_PEDNODE_SEEK, "p 1" },
	{ COMMAND_SWITCH_VEHICLE_WEAPONS, "v 1" },
	{ COMMAND_SET_GET_OUT_OF_JAIL_FREE, "P 1" },
	{ COMMAND_SET_FREE_HEALTH_CARE, "P 1" },
	{ COMMAND_IS_CAR_DOOR_CLOSED, "v 2" },
	{ COMMAND_LOAD_AND_LAUNCH_MISSION, "" },
	{ COMMAND_REGISTER_KILL_FRENZY_PASSED, "" },
	{ COMMAND_SET_CHAR_SAY, "p 97" },
	{ COMMAND_SET_CHAR_SAY, "p 98" },
	{ COMMAND_SET_CHAR_SAY, "p 103" },
	{ COMMAND_SET_CHAR_SAY, "p 105" },
	{ COMMAND_SET_CHAR_SAY, "p 106" },
	{ COMMAND_SET_CHAR_SAY, "p 107" },
	{ COMMAND_SET_CHAR_SAY, "p 1" },
	{ COMMAND_DOES_GARAGE_CONTAIN_CAR, "0 v" },
	{ COMMAND_SET_CAR_TRACTION, "v 2.5" },
	{ COMMAND_ARE_MEASUREMENTS_IN_METRES, "" },
	{ COMMAND_CONVERT_METRES_TO_FEET, "12.5 >L4" },
	{ COMMAND_MARK_PED_ROADS_BETWEEN_LEVELS, "@far" },
	{ COMMAND_SET_CAR_AVOID_LEVEL_TRANSITIONS, "v 1" },
	{ COMMAND_SET_CHAR_AVOID_LEVEL_TRANSITIONS, "1 p" },
	{ COMMAND_IS_THREAT_FOR_PED_TYPE, "6 2" },
	{ COMMAND_CLEAR_AREA_OF_CHARS, "@far" },
	{ COMMAND_CONVERT_METRES_TO_FEET_INT, "1 >L4" },
	{ COMMAND_REGISTER_FASTEST_TIME, "1 1" },
	{ COMMAND_REGISTER_HIGHEST_SCORE, "1 1" },
	{ COMMAND_IS_CAR_PASSENGER_SEAT_FREE, "v 0" },
	{ COMMAND_SET_CHAR_IS_CHRIS_CRIMINAL, "p 1" },
	{ COMMAND_CREATE_SINGLE_PARTICLE, "12 @1 0.0 0.1 0.2 1.0" },
	{ COMMAND_SET_CHAR_IGNORE_LEVEL_TRANSITIONS, "p 1" },
	{ COMMAND_GET_CAR_MODEL, "v >L4" },
	{ COMMAND_IS_PLAYER_SITTING_IN_ANY_CAR, "P" },
	{ COMMAND_SET_CHAR_SUFFERS_CRITICAL_HITS, "p 1" },
	{ COMMAND_IS_PLAYER_LIFTING_A_PHONE, "P" },
	{ COMMAND_IS_CHAR_SITTING_IN_ANY_CAR, "p" },
	{ COMMAND_LOAD_COLLISION_WITH_SCREEN, "'L" },
	{ COMMAND_SET_CAR_IGNORE_LEVEL_TRANSITIONS, "v 1" },
	{ COMMAND_MAKE_CRAIGS_CAR_A_BIT_STRONGER, "v 1" },
	{ COMMAND_GET_DEBUG_CAMERA_COORDINATES, ">L4 >L5 >L6" },
	{ COMMAND_GET_DEBUG_CAMERA_FRONT_VECTOR, ">L4 >L5 >L6" },
	{ COMMAND_IS_PLAYER_TARGETTING_ANY_CHAR, "P" },
	{ COMMAND_IS_PLAYER_TARGETTING_CHAR, "P p" },
	{ COMMAND_IS_PLAYER_TARGETTING_OBJECT, "P o" },
	{ COMMAND_TERMINATE_ALL_SCRIPTS_WITH_THIS_NAME, "'NOTHERE" },
	{ COMMAND_FAIL_CURRENT_MISSION, "" },
	{ COMMAND_GET_CLOSEST_OBJECT_OF_TYPE, "@1 30.0 'O >L4" },
	{ COMMAND_GET_CLOSEST_CAR_NODE_WITH_HEADING_TOWARDS_POINT, "@1 @fxy >L4 >L5 >L6 >L7" },
	{ COMMAND_GET_CLOSEST_CAR_NODE_WITH_HEADING_AWAY_POINT, "@1 @fxy >L4 >L5 >L6 >L7" },
	{ COMMAND_GET_DEBUG_CAMERA_POINT_AT, ">L4 >L5 >L6" },
	{ COMMAND_ATTACH_CHAR_TO_CAR, "" },
	{ COMMAND_DETACH_CHAR_FROM_CAR, "" },
	{ COMMAND_SET_CAR_CHANGE_LANE, "v 1" },
	{ COMMAND_CLEAR_CHAR_LAST_WEAPON_DAMAGE, "p" },
	{ COMMAND_CLEAR_CAR_LAST_WEAPON_DAMAGE, "v" },
	{ COMMAND_GET_RANDOM_COP_IN_AREA, "@A >L4" },
	{ COMMAND_GET_RANDOM_COP_IN_ZONE, "'PORT_E >L4" },
	{ COMMAND_SET_CHAR_OBJ_FLEE_CAR, "p v" },
	{ COMMAND_GET_DRIVER_OF_CAR, "v >L4" },
	{ COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_3D, "p o 6.0 6.0 6.0 m" },
	{ COMMAND_SET_CAR_HANDBRAKE_TURN_LEFT, "v 1" },
	{ COMMAND_SET_CAR_HANDBRAKE_TURN_RIGHT, "v 1" },
	{ COMMAND_SET_CAR_HANDBRAKE_STOP, "v 1" },
	{ COMMAND_IS_CHAR_ON_ANY_BIKE, "p" },
	{ COMMAND_LOCATE_SNIPER_BULLET_3D, "@1 5.0 5.0 5.0 m" },
	{ COMMAND_GET_NUMBER_OF_SEATS_IN_MODEL, "'V >L4" },
	{ COMMAND_IS_PLAYER_ON_ANY_BIKE, "P" },
	{ COMMAND_IS_CHAR_LYING_DOWN, "p" },
	{ COMMAND_CAN_CHAR_SEE_DEAD_CHAR, "p 1" },
	{ COMMAND_SET_ENTER_CAR_RANGE_MULTIPLIER, "1.0" },
	{ COMMAND_NOP, "" },
	{ COMMAND_SHAKE_CAM, "100" },
	{ COMMAND_SET_LVAR_FLOAT, "L2 1.5" },
	{ COMMAND_ADD_VAL_TO_INT_LVAR, "L0 4" },
	{ COMMAND_ADD_VAL_TO_FLOAT_LVAR, "L2 1.5" },
	{ COMMAND_SUB_VAL_FROM_INT_VAR, "G0 4" },
	{ COMMAND_SUB_VAL_FROM_INT_LVAR, "L0 4" },
	{ COMMAND_SUB_VAL_FROM_FLOAT_LVAR, "L2 1.5" },
	{ COMMAND_MULT_INT_LVAR_BY_VAL, "L0 4" },
	{ COMMAND_MULT_FLOAT_LVAR_BY_VAL, "L2 1.5" },
	{ COMMAND_DIV_INT_LVAR_BY_VAL, "L0 4" },
	{ COMMAND_DIV_FLOAT_LVAR_BY_VAL, "L2 1.5" },
	{ COMMAND_IS_INT_LVAR_GREATER_THAN_INT_VAR, "L0 G1" },
	{ COMMAND_IS_INT_VAR_GREATER_THAN_INT_LVAR, "G0 L1" },
	{ COMMAND_IS_INT_LVAR_GREATER_THAN_INT_LVAR, "L0 L1" },
	{ COMMAND_IS_FLOAT_LVAR_GREATER_THAN_NUMBER, "L2 1.5" },
	{ COMMAND_IS_NUMBER_GREATER_THAN_FLOAT_LVAR, "1.5 L2" },
	{ COMMAND_IS_FLOAT_LVAR_GREATER_THAN_FLOAT_VAR, "L2 G3" },
	{ COMMAND_IS_FLOAT_VAR_GREATER_THAN_FLOAT_LVAR, "G2 L3" },
	{ COMMAND_IS_FLOAT_LVAR_GREATER_THAN_FLOAT_LVAR, "L2 L3" },
	{ COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_INT_LVAR, "4 L0" },
	{ COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_INT_VAR, "G0 G1" },
	{ COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_INT_VAR, "L0 G1" },
	{ COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_INT_LVAR, "G0 L1" },
	{ COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_INT_LVAR, "L0 L1" },
	{ COMMAND_IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_NUMBER, "G2 1.5" },
	{ COMMAND_IS_FLOAT_LVAR_GREATER_OR_EQUAL_TO_NUMBER, "L2 1.5" },
	{ COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_FLOAT_VAR, "1.5 G2" },
	{ COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_FLOAT_LVAR, "1.5 L2" },
	{ COMMAND_IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_FLOAT_VAR, "G2 G3" },
	{ COMMAND_IS_FLOAT_LVAR_GREATER_OR_EQUAL_TO_FLOAT_VAR, "L2 G3" },
	{ COMMAND_IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_FLOAT_LVAR, "G2 L3" },
	{ COMMAND_IS_FLOAT_LVAR_GREATER_OR_EQUAL_TO_FLOAT_LVAR, "L2 L3" },
	{ COMMAND_IS_INT_LVAR_EQUAL_TO_NUMBER, "L0 4" },
	{ COMMAND_IS_INT_VAR_EQUAL_TO_INT_LVAR, "G0 L1" },
	{ COMMAND_IS_INT_LVAR_EQUAL_TO_INT_LVAR, "L0 L1" },
	{ COMMAND_IS_FLOAT_VAR_EQUAL_TO_NUMBER, "G2 1.5" },
	{ COMMAND_IS_FLOAT_LVAR_EQUAL_TO_NUMBER, "L2 1.5" },
	{ COMMAND_IS_FLOAT_VAR_EQUAL_TO_FLOAT_VAR, "G2 G3" },
	{ COMMAND_IS_FLOAT_VAR_EQUAL_TO_FLOAT_LVAR, "G2 L3" },
	{ COMMAND_IS_FLOAT_LVAR_EQUAL_TO_FLOAT_LVAR, "L2 L3" },
	{ COMMAND_LINE, "1 2 3 4 5 6" },
	{ COMMAND_SET_PLAYER_COORDINATES, "P @2" },
	{ COMMAND_ADD_INT_LVAR_TO_INT_VAR, "G0 L1" },
	{ COMMAND_ADD_INT_VAR_TO_INT_LVAR, "L0 G1" },
	{ COMMAND_ADD_INT_LVAR_TO_INT_LVAR, "L0 L1" },
	{ COMMAND_ADD_FLOAT_LVAR_TO_FLOAT_VAR, "G2 L3" },
	{ COMMAND_ADD_FLOAT_VAR_TO_FLOAT_LVAR, "L2 G3" },
	{ COMMAND_ADD_FLOAT_LVAR_TO_FLOAT_LVAR, "L2 L3" },
	{ COMMAND_SUB_INT_LVAR_FROM_INT_LVAR, "L0 L1" },
	{ COMMAND_SUB_FLOAT_LVAR_FROM_FLOAT_LVAR, "L2 L3" },
	{ COMMAND_PRINT_STRING_IN_STRING_NOW, "'MONEY 'BUSTED 1000 1" },
	{ COMMAND_SET_5_REPEATED_PHONE_MESSAGES, "1 'MONEY 'MONEY 'MONEY 'MONEY 'MONEY" },
	{ COMMAND_SET_5_PHONE_MESSAGES, "1 'MONEY 'MONEY 'MONEY 'MONEY 'MONEY" },
	{ COMMAND_SET_6_REPEATED_PHONE_MESSAGES, "1 'MONEY 'MONEY 'MONEY 'MONEY 'MONEY 'MONEY" },
	{ COMMAND_SET_6_PHONE_MESSAGES, "1 'MONEY 'MONEY 'MONEY 'MONEY 'MONEY 'MONEY" },
	{ COMMAND_IS_POINT_OBSCURED_BY_A_MISSION_ENTITY, "@1 2.0 2.0 2.0" },
	{ COMMAND_SET_CHAR_ANIM_SPEED, "p 2.5" },
	{ COMMAND_PLAY_MISSION_PASSED_TUNE, "1" },
	{ COMMAND_CLEAR_AREA, "@f 3.0 1" },
	{ COMMAND_SET_CAR_WATERTIGHT, "v 1" },
	{ COMMAND_ADD_MOVING_PARTICLE_EFFECT, "14 @1 0.1 0.2 0.3 1.5 10 20 30 500" },
	{ COMMAND_ADD_MOVING_PARTICLE_EFFECT, "9 @1 0.1 0.2 0.3 0.5 0 0 0 500" },
	{ COMMAND_TURN_CAR_TO_FACE_COORD, "v @xy" },
	{ COMMAND_IS_CRANE_LIFTING_CAR, "@xy v" },
	{ COMMAND_DRAW_SPHERE, "@1 2.0" },
	{ COMMAND_SET_CAR_STATUS, "v 4" },
	{ COMMAND_CHANGE_GARAGE_TYPE_WITH_CAR_MODEL, "0 1 'V" },
	{ COMMAND_SAVE_INT_TO_DEBUG_FILE, "1" },
	{ COMMAND_SAVE_FLOAT_TO_DEBUG_FILE, "2.5" },
	{ COMMAND_SAVE_NEWLINE_TO_DEBUG_FILE, "" },
	{ COMMAND_POLICE_RADIO_MESSAGE, "@1" },
	{ COMMAND_SET_CAR_STRONG, "v 1" },
	{ COMMAND_REMOVE_PARTICLE_EFFECTS_IN_AREA, "@b" },
	{ COMMAND_IS_GARAGE_OPEN, "1" },
	{ COMMAND_IS_GARAGE_CLOSED, "1" },
	{ COMMAND_SWAP_NEAREST_BUILDING_MODEL, "@1 5.0 'O 'O" },
	{ COMMAND_CLEAR_AREA_OF_CARS, "@far" },
	{ COMMAND_IS_PHONE_DISPLAYING_MESSAGE, "0" },
	{ COMMAND_CREATE_RANDOM_CAR_FOR_CAR_PARK, "@3 90.0" },
	{ COMMAND_IS_CAR_VISIBLY_DAMAGED, "v" },
	{ COMMAND_GET_CLOSEST_CAR_NODE_WITH_HEADING, "@2 >L4 >L5 >L6 >L7" },
	{ COMMAND_HAS_IMPORT_GARAGE_SLOT_BEEN_FILLED, "0 1" },
	{ COMMAND_CLEAR_THIS_BIG_PRINT, "'BUSTED" },
	{ COMMAND_SET_MISSION_AUDIO_POSITION, "@1" },
	{ COMMAND_HAS_SAVE_GAME_FINISHED, "" },
	{ COMMAND_SET_PED_DENSITY_MULTIPLIER, "1.0" },
	{ COMMAND_FORCE_RANDOM_PED_TYPE, "4" },
	{ COMMAND_FORCE_RANDOM_PED_TYPE, "-1" },
	{ COMMAND_REGISTER_EL_BURRO_TIME, "1" },
	{ COMMAND_PRINT_HELP, "'MONEY" },
	{ COMMAND_FLASH_HUD_OBJECT, "3" },
	{ COMMAND_SUB_INT_LVAR_FROM_INT_VAR, "G0 L1" },
	{ COMMAND_SUB_INT_VAR_FROM_INT_LVAR, "L0 G1" },
	{ COMMAND_SUB_FLOAT_LVAR_FROM_FLOAT_VAR, "G2 L3" },
	{ COMMAND_SUB_FLOAT_VAR_FROM_FLOAT_LVAR, "L2 G3" },
	{ COMMAND_MULT_INT_VAR_BY_INT_LVAR, "G0 L1" },
	{ COMMAND_MULT_INT_LVAR_BY_INT_VAR, "L0 G1" },
	{ COMMAND_MULT_INT_LVAR_BY_INT_LVAR, "L0 L1" },
	{ COMMAND_MULT_FLOAT_VAR_BY_FLOAT_LVAR, "G2 L3" },
	{ COMMAND_MULT_FLOAT_LVAR_BY_FLOAT_VAR, "L2 G3" },
	{ COMMAND_MULT_FLOAT_LVAR_BY_FLOAT_LVAR, "L2 L3" },
	{ COMMAND_DIV_INT_VAR_BY_INT_LVAR, "G0 L1" },
	{ COMMAND_DIV_INT_LVAR_BY_INT_VAR, "L0 G1" },
	{ COMMAND_DIV_INT_LVAR_BY_INT_LVAR, "L0 L1" },
	{ COMMAND_DIV_FLOAT_VAR_BY_FLOAT_LVAR, "G2 L3" },
	{ COMMAND_DIV_FLOAT_LVAR_BY_FLOAT_VAR, "L2 G3" },
	{ COMMAND_DIV_FLOAT_LVAR_BY_FLOAT_LVAR, "L2 L3" },
	{ COMMAND_ADD_TIMED_VAL_TO_FLOAT_VAR, "G2 1.5" },
	{ COMMAND_ADD_TIMED_VAL_TO_FLOAT_LVAR, "L2 1.5" },
	{ COMMAND_ADD_TIMED_FLOAT_VAR_TO_FLOAT_VAR, "G2 G3" },
	{ COMMAND_ADD_TIMED_FLOAT_LVAR_TO_FLOAT_VAR, "L3 G2" },
	{ COMMAND_ADD_TIMED_FLOAT_VAR_TO_FLOAT_LVAR, "G3 L2" },
	{ COMMAND_ADD_TIMED_FLOAT_LVAR_TO_FLOAT_LVAR, "L2 L3" },
	{ COMMAND_SUB_TIMED_VAL_FROM_FLOAT_VAR, "G2 1.5" },
	{ COMMAND_SUB_TIMED_VAL_FROM_FLOAT_LVAR, "L2 1.5" },
	{ COMMAND_SUB_TIMED_FLOAT_VAR_FROM_FLOAT_VAR, "G2 G3" },
	{ COMMAND_SUB_TIMED_FLOAT_LVAR_FROM_FLOAT_VAR, "L3 G2" },
	{ COMMAND_SUB_TIMED_FLOAT_VAR_FROM_FLOAT_LVAR, "G3 L2" },
	{ COMMAND_SUB_TIMED_FLOAT_LVAR_FROM_FLOAT_LVAR, "L2 L3" },
	{ COMMAND_SET_VAR_INT_TO_LVAR_INT, "G0 L1" },
	{ COMMAND_SET_LVAR_INT_TO_VAR_INT, "L0 G1" },
	{ COMMAND_SET_LVAR_INT_TO_LVAR_INT, "L0 L1" },
	{ COMMAND_SET_VAR_FLOAT_TO_LVAR_FLOAT, "G2 L3" },
	{ COMMAND_SET_LVAR_FLOAT_TO_VAR_FLOAT, "L2 G3" },
	{ COMMAND_SET_LVAR_FLOAT_TO_LVAR_FLOAT, "L2 L3" },
	{ COMMAND_CSET_VAR_INT_TO_LVAR_FLOAT, "G0 L1" },
	{ COMMAND_CSET_LVAR_INT_TO_VAR_FLOAT, "L0 G1" },
	{ COMMAND_CSET_LVAR_INT_TO_LVAR_FLOAT, "L0 L1" },
	{ COMMAND_CSET_VAR_FLOAT_TO_LVAR_INT, "G0 L1" },
	{ COMMAND_CSET_LVAR_FLOAT_TO_VAR_INT, "L0 G1" },
	{ COMMAND_CSET_LVAR_FLOAT_TO_LVAR_INT, "L0 L1" },
	{ COMMAND_ABS_VAR_INT, "G0" },
	{ COMMAND_ABS_LVAR_INT, "L0" },
	{ COMMAND_ABS_VAR_FLOAT, "G2" },
	{ COMMAND_ABS_LVAR_FLOAT, "L2" },
	{ COMMAND_GENERATE_RANDOM_FLOAT, "G2" },
	{ COMMAND_GENERATE_RANDOM_INT, "G0" },
	{ COMMAND_CHAR_FOLLOW_PATH, "p @2" },
	{ COMMAND_CHAR_SET_IDLE, "p" },
	{ COMMAND_GET_CHAR_COORDINATES, "p >L4 >L5 >L6" },
	{ COMMAND_SET_CHAR_COORDINATES, "p @2" },
	{ COMMAND_IS_CHAR_STILL_ALIVE, "p" },
	{ COMMAND_CREATE_CAR, "'V @3 >L5" },
	{ COMMAND_IS_CAR_STILL_ALIVE, "v" },
	{ COMMAND_PRINT_BIG, "'MONEY 1 1" },
	{ COMMAND_PRINT, "'MONEY 1 1" },
	{ COMMAND_PRINT_SOON, "'MONEY 1 1" },
	{ COMMAND_GET_MINUTES_TO_TIME_OF_DAY, "12 30 >L4" },
	{ COMMAND_IS_POINT_ON_SCREEN, "@2 2.0" },
	{ COMMAND_DEBUG_OFF, "" },
	{ COMMAND_RETURN_TRUE, "" },
	{ COMMAND_RETURN_FALSE, "" },
	{ COMMAND_HAS_PLAYER_BEEN_ARRESTED, "P" },
	{ COMMAND_CHANGE_CAR_LOCK, "v 1" },
	{ COMMAND_SHAKE_CAM_WITH_POINT, "100 @2" },
	{ COMMAND_IS_CAR_DEAD_IN_AREA_2D, "v @A m" },
	{ COMMAND_IS_CAR_DEAD_IN_AREA_3D, "v @b m" },
	{ COMMAND_IS_CAR_CRUSHED, "v" },
	{ COMMAND_SWITCH_CAR_GENERATOR, "0 0" },
	{ COMMAND_SWITCH_CAR_GENERATOR, "0 50" },
	{ COMMAND_SWITCH_CAR_GENERATOR, "0 101" },
	{ COMMAND_ADD_PAGER_MESSAGE, "'MONEY 1 1 1" },
	{ COMMAND_SET_ZONE_CAR_INFO, "'PORT_E 1 10 100 200 300 400 500 600 700 5 10 15 20 25 30 35" },
	{ COMMAND_IS_CHAR_IN_ZONE, "p 'PORT_E" },
	{ COMMAND_SET_CAR_DENSITY, "'PORT_E 1 8" },
	{ COMMAND_SET_PED_DENSITY, "'PORT_E 1 9" },
	{ COMMAND_SHAKE_PAD, "" },
	{ COMMAND_SET_ZONE_PED_INFO, "'PORT_E 1 10 100 200 300 400 500 600 700 2" },
	{ COMMAND_DRAW_SHADOW, "1 @1 30.0 2.0 100 50 60 70" },
	{ COMMAND_DRAW_SHADOW, "2 @1 0.0 2.0 100 50 60 70" },
	{ COMMAND_GET_PLAYER_HEADING, "P >L4" },
	{ COMMAND_SET_PLAYER_HEADING, "P 45.0" },
	{ COMMAND_GET_CHAR_HEADING, "p >L4" },
	{ COMMAND_SET_CHAR_HEADING, "p 90.0" },
	{ COMMAND_GET_OBJECT_HEADING, "o >L4" },
	{ COMMAND_IS_PLAYER_TOUCHING_OBJECT, "P o" },
	{ COMMAND_IS_CHAR_TOUCHING_OBJECT, "p o" },
	{ COMMAND_IS_PLAYER_HEALTH_GREATER, "P 1" },
	{ COMMAND_IS_CHAR_HEALTH_GREATER, "p 1" },
	{ COMMAND_IS_CAR_HEALTH_GREATER, "v 1" },
	{ COMMAND_ADD_ONE_OFF_SOUND, "@2 82" },
	{ COMMAND_ADD_ONE_OFF_SOUND, "@2 83" },
	{ COMMAND_ADD_ONE_OFF_SOUND, "@2 96" },
	{ COMMAND_ADD_ONE_OFF_SOUND, "@2 99" },
	{ COMMAND_ADD_ONE_OFF_SOUND, "@2 100" },
	{ COMMAND_ADD_ONE_OFF_SOUND, "@2 101" },
	{ COMMAND_ADD_ONE_OFF_SOUND, "@2 102" },
	{ COMMAND_ADD_ONE_OFF_SOUND, "@2 108" },
	{ COMMAND_ADD_ONE_OFF_SOUND, "@2 114" },
	{ COMMAND_REMOVE_SOUND, "-1" },
	{ COMMAND_SET_CHAR_HEED_THREATS, "p 1" },
	{ COMMAND_SET_PLAYER_HEED_THREATS, "P 1" },
	{ COMMAND_GET_CONTROLLER_MODE, ">L4" },
	{ COMMAND_SET_CAN_RESPRAY_CAR, "v 1" },
	{ COMMAND_IS_TAXI, "v" },
	{ COMMAND_RESET_NUM_OF_MODELS_KILLED_BY_PLAYER, "" },
	{ COMMAND_GET_NUM_OF_MODELS_KILLED_BY_PLAYER, "'M >L4" },
	{ COMMAND_SWITCH_TAXI_TIMER, "1" },
	{ COMMAND_SET_CHAR_OBJ_GOTO_AREA_ANY_MEANS, "p @A" },
	{ COMMAND_IS_PLAYER_STOPPED, "P" },
	{ COMMAND_IS_CHAR_STOPPED, "p" },
	{ COMMAND_MESSAGE_WAIT, "1 1" },
	{ COMMAND_SET_CAR_ONLY_DAMAGED_BY_PLAYER, "v 1" },
	{ COMMAND_SET_CHAR_PROOFS, "p 1 1 1 1 1" },
	{ COMMAND_SET_CAR_PROOFS, "v 0 0 0 0 0" },
	{ COMMAND_GET_NUMBER_OF_CARS_COLLECTED_BY_GARAGE, "1 >L4" },
	{ COMMAND_HAS_CAR_BEEN_TAKEN_TO_GARAGE, "0 1" },
	{ COMMAND_MISSION_HAS_FINISHED, "" },
	{ COMMAND_IS_CHAR_IN_CAR, "p v" },
	{ COMMAND_IS_CHAR_IN_MODEL, "p 'V" },
	{ COMMAND_GET_PAD_STATE, "1 >L4" },
	{ COMMAND_LOCATE_CHAR_IN_CAR_CHAR_2D, "p q 6.0 6.0 m" },
	{ COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D, "p @1 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_IN_CAR_CHAR_3D, "p q 6.0 6.0 6.0 m" },
	{ COMMAND_IS_SCORE_GREATER, "P 1" },
	{ COMMAND_STORE_SCORE, "P >L4" },
	{ COMMAND_HAS_DEATHARREST_BEEN_EXECUTED, "" },
	{ COMMAND_IS_PLAYER_DEAD, "P" },
	{ COMMAND_SET_CHAR_THREAT_SEARCH, "p 1" },
	{ COMMAND_SET_CHAR_OBJ_NO_OBJ, "p" },
	{ COMMAND_IS_PLAYER_PRESSING_HORN, "P" },
	{ COMMAND_HAS_CHAR_SPOTTED_PLAYER, "p P" },
	{ COMMAND_IS_CHAR_OBJECTIVE_PASSED, "p" },
	{ COMMAND_SET_SWAT_REQUIRED, "1" },
	{ COMMAND_SET_FBI_REQUIRED, "1" },
	{ COMMAND_SET_ARMY_REQUIRED, "1" },
	{ COMMAND_IS_CAR_IN_WATER, "v" },
	{ COMMAND_GET_CLOSEST_CAR_NODE, "@2 >L4 >L5 >L6" },
	{ COMMAND_IS_CAR_ON_SCREEN, "v" },
	{ COMMAND_IS_CHAR_ON_SCREEN, "p" },
	{ COMMAND_IS_OBJECT_ON_SCREEN, "o" },
	{ COMMAND_SET_COMEDY_CONTROLS, "v 1" },
	{ COMMAND_IS_PLAYER_SHOOTING_IN_AREA, "P @A m" },
	{ COMMAND_IS_CHAR_SHOOTING_IN_AREA, "q @A m" },
	{ COMMAND_GET_RANDOM_CHAR_IN_AREA, "@A >L4" },
	{ COMMAND_GET_RANDOM_CHAR_IN_ZONE, "'PORT_E >L4" },
	{ COMMAND_IS_PLAYER_SHOOTING, "P" },
	{ COMMAND_IS_CHAR_SHOOTING, "p" },
	{ COMMAND_SET_CHAR_ACCURACY, "p 1" },
	{ COMMAND_CREATE_COLLECTABLE1, "@f" },
	{ COMMAND_IS_PROJECTILE_IN_AREA, "@b" },
	{ COMMAND_DESTROY_PROJECTILES_IN_AREA, "@b" },
	{ COMMAND_DROP_MINE, "@f" },
	{ COMMAND_DROP_NAUTICAL_MINE, "@f" },
	{ COMMAND_IS_CHAR_MODEL, "p 'M" },
	{ COMMAND_SIN, "2.5 >L4" },
	{ COMMAND_COS, "2.5 >L4" },
	{ COMMAND_GET_CAR_FORWARD_X, "v >L4" },
	{ COMMAND_GET_CAR_FORWARD_Y, "v >L4" },
	{ COMMAND_CHANGE_GARAGE_TYPE, "0 1" },
	{ COMMAND_ACTIVATE_CRUSHER_CRANE, "@xy @A @f 90.0" },
	{ COMMAND_PRINT_WITH_2_NUMBERS, "'MONEY 1 1 1 1" },
	{ COMMAND_PRINT_WITH_2_NUMBERS_NOW, "'MONEY 1 1 1 1" },
	{ COMMAND_PRINT_WITH_2_NUMBERS_SOON, "'MONEY 1 1 1 1" },
	{ COMMAND_PRINT_WITH_3_NUMBERS, "'MONEY 1 1 1 1 1" },
	{ COMMAND_PRINT_WITH_3_NUMBERS_NOW, "'MONEY 1 1 1 1 1" },
	{ COMMAND_PRINT_WITH_3_NUMBERS_SOON, "'MONEY 1 1 1 1 1" },
	{ COMMAND_PRINT_WITH_4_NUMBERS, "'MONEY 1 1 1 1 1 1" },
	{ COMMAND_PRINT_WITH_4_NUMBERS_NOW, "'MONEY 1 1 1 1 1 1" },
	{ COMMAND_PRINT_WITH_4_NUMBERS_SOON, "'MONEY 1 1 1 1 1 1" },
	{ COMMAND_PRINT_WITH_5_NUMBERS, "'MONEY 1 1 1 1 1 1 1" },
	{ COMMAND_PRINT_WITH_5_NUMBERS_NOW, "'MONEY 1 1 1 1 1 1 1" },
	{ COMMAND_PRINT_WITH_5_NUMBERS_SOON, "'MONEY 1 1 1 1 1 1 1" },
	{ COMMAND_PRINT_WITH_6_NUMBERS, "'MONEY 1 1 1 1 1 1 1 1" },
	{ COMMAND_PRINT_WITH_6_NUMBERS_NOW, "'MONEY 1 1 1 1 1 1 1 1" },
	{ COMMAND_PRINT_WITH_6_NUMBERS_SOON, "'MONEY 1 1 1 1 1 1 1 1" },
	{ COMMAND_PLAYER_MADE_PROGRESS, "1" },
	{ COMMAND_REGISTER_JUMP_STUNT, "1" },
	{ COMMAND_REGISTER_UNIQUE_JUMP_FOUND, "" },
	{ COMMAND_REGISTER_PASSENGER_DROPPED_OFF_TAXI, "" },
	{ COMMAND_REGISTER_MONEY_MADE_TAXI, "1" },
	{ COMMAND_REGISTER_MISSION_PASSED, "'MONEY" },
	{ COMMAND_IS_FIRST_CAR_COLOUR, "v 1" },
	{ COMMAND_IS_SECOND_CAR_COLOUR, "v 1" },
	{ COMMAND_HAS_CHAR_BEEN_DAMAGED_BY_WEAPON, "p 1" },
	{ COMMAND_HAS_CAR_BEEN_DAMAGED_BY_WEAPON, "v 1" },
	{ COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_2D, "P @xy 6.0 6.0 m" },
	{ COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_3D, "P @1 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_2D, "P @xy 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_3D, "P @1 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_3D, "P @1 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_2D, "P @xy 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_IN_CAR_2D, "P @xy 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_IN_CAR_3D, "P @1 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_3D, "P q 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_3D, "P q 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_2D, "P q 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_2D, "P q 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_3D, "P w 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_3D, "P w 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_IN_CAR_CAR_3D, "P w 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_2D, "P w 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_2D, "P w 6.0 6.0 m" },
	{ COMMAND_LOCATE_PLAYER_IN_CAR_CAR_2D, "P w 6.0 6.0 m" },
	{ COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_2D, "p @xy 6.0 6.0 m" },
	{ COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D, "p @1 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_2D, "p @xy 6.0 6.0 m" },
	{ COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_2D, "p @xy 6.0 6.0 m" },
	{ COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D, "p @1 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_3D, "p @1 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_3D, "p @1 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_IN_CAR_3D, "p @1 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_2D, "p @xy 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_2D, "p @xy 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_IN_CAR_2D, "p @xy 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_3D, "p q 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_3D, "p q 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_2D, "p q 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_2D, "p q 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_3D, "p w 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_CAR_3D, "p w 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_IN_CAR_CAR_3D, "p w 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_2D, "p w 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_CAR_2D, "p w 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_IN_CAR_CAR_2D, "p w 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_3D, "p o 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_3D, "p o 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_2D, "p o 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_2D, "p o 6.0 6.0 m" },
	{ COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_2D, "p o 6.0 6.0 m" },
	{ COMMAND_LOCATE_CAR_3D, "v @1 6.0 6.0 6.0 m" },
	{ COMMAND_LOCATE_STOPPED_CAR_2D, "v @xy 6.0 6.0 m" },
	{ COMMAND_WARP_PLAYER_FROM_CAR_TO_COORD, "+c P @1" },
	{ COMMAND_GIVE_WEAPON_TO_PLAYER, "P 2 100" },
	{ COMMAND_SET_CURRENT_PLAYER_WEAPON, "P 2" },
	{ COMMAND_IS_CURRENT_PLAYER_WEAPON, "P 2" },
	{ COMMAND_GET_CURRENT_PLAYER_WEAPON, "P >L4" },
	{ COMMAND_SET_PLAYER_AMMO, "P 2 50" },
	{ COMMAND_ADD_AMMO_TO_PLAYER, "P 2 5" },
	{ COMMAND_GET_AMMO_IN_PLAYER_WEAPON, "P 2 >L4" },
	{ COMMAND_GET_AMMO_IN_PLAYER_WEAPON, "P 5 >L4" },
	{ COMMAND_REMOVE_ALL_PLAYER_WEAPONS, "P" },
	{ COMMAND_GIVE_WEAPON_TO_CHAR, "q 3 100" },
	{ COMMAND_SET_CURRENT_CHAR_WEAPON, "q 3" },
	{ COMMAND_IS_CURRENT_CHAR_WEAPON, "q 3" },
	{ COMMAND_GET_CURRENT_CHAR_WEAPON, "q >L4" },
	{ COMMAND_SET_CHAR_AMMO, "q 3 50" },
	{ COMMAND_ADD_AMMO_TO_CHAR, "q 3 5" },
	{ COMMAND_GET_AMMO_IN_CHAR_WEAPON, "q 3 >L4" },
	{ COMMAND_GET_AMMO_IN_CHAR_WEAPON, "q 5 >L4" },
	{ COMMAND_CATALINA_HELI_FLY_AWAY, "+h" },
	{ COMMAND_REMOVE_CATALINA_HELI, "+h" },
	{ COMMAND_SET_TIME_SCALE, "1.0" },
};
static CRunningScript gOpScript;
static int32 gOpHandles[5];	// p q v w o
static CVector gOpBase;
static int32 gOpRound, gOpSkipped, gOpWrong;

static CPed *OpPed(int32 i) { return CPools::GetPedPool()->GetAt(gOpHandles[i]); }
static CVehicle *OpCar(int32 i) { return CPools::GetVehiclePool()->GetAt(gOpHandles[2 + i]); }

static bool
IsOpThingThere(char letter)
{
	switch(letter){
	case 'p': return OpPed(0) != nil;
	case 'q': return OpPed(1) != nil;
	case 'v': return OpCar(0) != nil;
	case 'w': return OpCar(1) != nil;
	case 'o': return CPools::GetObjectPool()->GetAt(gOpHandles[4]) != nil;
	default: return true;
	}
}

static uint32 gOpEnd;

static void
OpBytes(const void *data, int32 size)
{
	memcpy(&CTheScripts::ScriptSpace[gOpEnd], data, size);
	gOpEnd += size;
}

static void
OpKind(uint8 kind)
{
	OpBytes(&kind, 1);
}

// each of the three ways to write a number, where it fits
static void
OpInt(int32 value, int32 way)
{
	int8 tiny = value;
	int16 middle = value;
	if(way % 3 == 0 && tiny == value){
		OpKind(ARGUMENT_INT8);
		OpBytes(&tiny, sizeof(tiny));
	}else if(way % 3 == 1 && middle == value){
		OpKind(ARGUMENT_INT16);
		OpBytes(&middle, sizeof(middle));
	}else{
		OpKind(ARGUMENT_INT32);
		OpBytes(&value, sizeof(value));
	}
}

static void
OpFloat(float value)
{
	OpKind(ARGUMENT_FLOAT);
	int16 fixed = (int16)(value * 16.0f);
	OpBytes(&fixed, sizeof(fixed));
}

static int32
OpGlobal(int32 i)
{
	return (CTheScripts::GetSizeOfVariableSpace() & ~3) - 40 + 4*i;
}

static void
OpVariable(char kind, int32 i)
{
	int16 index = kind == 'G' ? OpGlobal(i) : i;
	OpKind(kind == 'G' ? ARGUMENT_GLOBALVAR : ARGUMENT_LOCALVAR);
	OpBytes(&index, sizeof(index));
}

static bool OpBit(int32 bit) { return (gOpRound >> bit & 1) != 0; }

static CVector
OpPlace(char which)
{
	CVector pos = gOpBase;
	if(which == '1' || which == 'x')
		pos += OpBit(2) ? CVector(18.0f, -14.0f, 0.0f) : CVector(1.0f, 1.0f, 0.0f);
	else if(which == '2')
		pos += CVector(6.0f, 3.0f, 0.0f);
	else if(which == '3')
		pos += CVector(-5.0f, 8.0f, 0.0f);
	else
		pos += CVector(45.0f, 30.0f, 0.0f);
	return pos;
}

static void
OpArea(const CVector &middle, float half, bool height)
{
	float x = OpBit(0) ? -half : half, y = OpBit(1) ? -half : half, z = OpBit(3) ? -half : half;
	for(int32 i = -1; i <= 1; i += 2){
		OpFloat(middle.x + i*x);
		OpFloat(middle.y + i*y);
		if(height)
			OpFloat(middle.z + i*z);
	}
}

// the corners of a side of a crooked area
static void
OpSide(const CVector &middle, bool height)
{
	OpFloat(middle.x - 4.0f);
	OpFloat(middle.y - 3.0f);
	if(height)
		OpFloat(middle.z - 4.0f);
	OpFloat(middle.x + 4.0f);
	OpFloat(middle.y + (OpBit(0) ? 3.0f : -2.0f));
	if(height)
		OpFloat(middle.z + 4.0f);
}

static void
OpWherever(const char *tok)
{
	if(strcmp(tok, "@A") == 0)
		OpArea(OpPlace('1'), 5.0f, false);
	else if(strcmp(tok, "@R") == 0)
		OpSide(OpPlace('2'), false);
	else if(strcmp(tok, "@b") == 0)
		OpArea(OpPlace('1'), 5.0f, true);
	else if(strcmp(tok, "@far") == 0)
		OpArea(OpPlace('f'), 8.0f, true);
	else if(strcmp(tok, "@a") == 0 || strcmp(tok, "@a3") == 0)
		OpSide(OpPlace('1'), tok[2] == '3');
	else{
		CVector pos = OpPlace(tok[1]);
		OpFloat(pos.x);
		OpFloat(pos.y);
		if(strstr(tok, "xy") == nil)
			OpFloat(OpBit(3) ? -100.0f : pos.z);
	}
}

static int32
OpModel(char letter)
{
	switch(letter){
	case 'M': return MI_MALE01;
	case 'C': return MI_COP;
	case 'D': return MI_MEDIC;
	case 'V': return MI_KURUMA;
	case 'B': return MI_SPEEDER;
	case 'O': return MI_TRAFFICCONE;
	case 'W': return MI_MRWHOOP;
	case 'K': return MI_AK47;
	case 'Z': return MI_SPECIAL01;
	default: return CGame::currLevel;
	}
}

static void
OpArgument(const char *tok, int32 way)
{
	static const char things[] = "pqvwo";
	if(tok[0] == '>')
		tok++;
	const char *thing = strchr(things, tok[0]);
	if(tok[0] == '@')
		OpWherever(tok);
	else if(tok[0] == '\'' && tok[2] == '\0')
		OpInt(OpModel(tok[1]), way);
	else if(tok[0] == '\''){
		char key[KEY_LENGTH_IN_SCRIPT + 1] = "";
		strncpy(key, tok + 1, KEY_LENGTH_IN_SCRIPT);
		OpBytes(key, KEY_LENGTH_IN_SCRIPT);
	}else if(thing)
		OpInt(gOpHandles[thing - things], way);
	else if(tok[0] == 'L' || tok[0] == 'G')
		OpVariable(tok[0], atoi(tok + 1));
	else if(tok[0] == 'P')
		OpInt(CWorld::PlayerInFocus, way);
	else if(tok[0] == 'm')
		OpInt(OpBit(1), way);
	else if(tok[0] == 'S')
		OpInt(OP_STUB, way);
	else if(strcmp(tok, ".") == 0)
		OpKind(ARGUMENT_END);
	else if(strchr(tok, '.'))
		OpFloat(atof(tok));
	else
		OpInt(atoi(tok), way);
}

static bool
IsOpWanted(const char *tok)
{
	CPlayerPed *player = FindPlayerPed();
	if(tok[0] == '/')
		return gOpRound % atoi(tok + 1) == 0;
	if(tok[0] == '!')
		return gOpRound < atoi(tok + 1);
	if(tok[0] == '=')
		return gOpRound == atoi(tok + 1);
	if(tok[0] == '+')
		return tok[1] == 'h' ? CHeli::FindPointerToCatalinasHeli() != nil : tok[1] == 'c' ? player->bInVehicle : OpPed(0) && OpPed(0)->bInVehicle;
	return tok[1] != '\0' || IsOpThingThere(tok[0]);
}

static void
HashOpThings(void)
{
	for(int32 i = 0; i < 2; i++){
		CPed *ped = OpPed(i);
		CVehicle *car = OpCar(i);
		if(ped){
			gOpHash.I32(ped->m_objective);
			gOpHash.I32(ped->m_nPedState);
			gOpHash.I32(ped->bScriptObjectiveCompleted);
			gOpHash.F(ped->m_fHealth);
			gOpHash.I32(ped->m_nWaitState);
		}
		if(car){
			gOpHash.I32(car->GetStatus());
			gOpHash.I32(car->AutoPilot.m_nCarMission);
			gOpHash.I32(car->AutoPilot.m_nTempAction);
			gOpHash.F(car->m_fHealth);
			gOpHash.I32(car->m_nDoorLock);
		}
	}
}

// writes the command and its arguments, runs it, and looks at what it did
static void
RunOpcode(int32 command, const char *args, int32 way)
{
	int32 saved[OP_GLOBALS], *globals = (int32*)&CTheScripts::ScriptSpace[OpGlobal(0)];
	uint16 word = command | (way + gOpRound & 1 ? 0x8000 : 0);
	char text[128], *tok;
	strncpy(text, args, sizeof(text) - 1);
	text[sizeof(text) - 1] = '\0';
	gOpEnd = OP_CODE;
	OpBytes(&word, sizeof(word));
	for(tok = strtok(text, " "); tok; tok = strtok(nil, " ")){
		if(!IsOpWanted(tok)){
			gOpSkipped++;
			return;
		}
		if(strchr("/+!=", tok[0]) == nil)
			OpArgument(tok, way++);
	}
	memcpy(saved, globals, sizeof(saved));
	static const float floats[] = { 7.25f, -2.5f };
	int32 *locals = gOpScript.m_anLocalVariables;
	for(int32 i = 0; i < 2; i++){
		globals[i] = locals[i] = i ? 3 : gOpRound & 1 ? -70 : 7;
		memcpy(&globals[2 + i], &floats[i ^ (gOpRound & 1)], sizeof(float));
		locals[2 + i] = globals[2 + i];
	}
	memset(ScriptParams, 0, sizeof(ScriptParams));
	// the places for texts and pictures of one frame are few
	CTheScripts::NumberOfIntroTextLinesThisFrame = 0;
	CTheScripts::NumberOfIntroRectanglesThisFrame %= 8;
	gOpScript.SetIP(OP_CODE);
	gOpNow = args;
	gOpNowCommand = command;
	gOpHash.I32(gOpScript.ProcessOneCommand());
	gOpHash.U32(gOpScript.m_nIp);
	gOpHash.I32(gOpScript.m_bCondResult);
	gOpHash.I32(gOpScript.m_nAndOrState);
	gOpHash.Bytes(locals, OP_LOCALS*sizeof(int32));
	gOpHash.Bytes(globals, sizeof(saved));
	gOpHash.Bytes(ScriptParams, sizeof(ScriptParams));
	HashOpThings();
	if(gOpScript.m_nIp != gOpEnd){
		gOpWrong++;
		if(gTrace && gOpRound < 2)
			fprintf(gTrace, "# opcode %d (%s): the script moved %d, not %d\n", command, args, gOpScript.m_nIp - OP_CODE, gOpEnd - OP_CODE);
	}
	memcpy(globals, saved, sizeof(saved));
	gOpNow = nil;
}

// what the script stored in this variable
static int32
MakeOpThing(int32 command, const char *args)
{
	gOpScript.m_anLocalVariables[15] = -1;
	RunOpcode(command, args, 0);
	return gOpScript.m_anLocalVariables[15];
}

static void
RemoveOpThings(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player->bInVehicle)
		RunOpcode(COMMAND_WARP_PLAYER_FROM_CAR_TO_COORD, "P @2", 0);
	RunOpcode(COMMAND_DELETE_CHAR, "p", 0);
	RunOpcode(COMMAND_DELETE_CHAR, "q", 0);
	if(OpCar(0) && OpCar(0)->pDriver == nil)
		RunOpcode(COMMAND_DELETE_CAR, "v", 0);
	if(OpCar(1) && OpCar(1)->pDriver == nil)
		RunOpcode(COMMAND_DELETE_CAR, "w", 0);
	RunOpcode(COMMAND_DELETE_OBJECT, "o", 0);
}

static void
StartOpRound(CPlayerPed *player, int32 round)
{
	static const char letters[] = "MCDVBO";
	for(int32 i = 0; letters[i]; i++)
		CStreaming::RequestModel(OpModel(letters[i]), STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if(round)
		RemoveOpThings();
	else{
		gOpScript.Init();
		uint16 stub = COMMAND_TERMINATE_THIS_SCRIPT;
		memcpy(&CTheScripts::ScriptSpace[OP_STUB], &stub, sizeof(stub));
	}
	gOpRound = round;
	gOpBase = player->GetPosition();
	player->m_pWanted->SetWantedLevel(0);
	gOpHandles[2] = MakeOpThing(COMMAND_CREATE_CAR, "'V @2 >L15");
	gOpHandles[3] = MakeOpThing(COMMAND_CREATE_CAR, "'V @3 >L15");
	gOpHandles[0] = OpBit(1) ? MakeOpThing(COMMAND_CREATE_CHAR_INSIDE_CAR, "v 4 'M >L15") : MakeOpThing(COMMAND_CREATE_CHAR, "4 'M @1 >L15");
	gOpHandles[1] = MakeOpThing(COMMAND_CREATE_CHAR, "4 'M @2 >L15");
	gOpHandles[4] = MakeOpThing(COMMAND_CREATE_OBJECT, "'O @3 >L15");
	if(gTrace)
		fprintf(gTrace, "# opcodes %d: there is%s%s%s%s%s\n", round, OpPed(0) ? " p" : "", OpPed(1) ? " q" : "", OpCar(0) ? " v" : "", OpCar(1) ? " w" : "",
			IsOpThingThere('o') ? " o" : "");
	if(OpBit(0) && OpCar(1))
		RunOpcode(COMMAND_WARP_PLAYER_INTO_CAR, "P w", 0);
}

static void
UpdateOpcodes(void)
{
	enum { OP_FRAMES = ARRAY_SIZE(aOpCalls)/OP_CALLS + 2 };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil || player->DyingOrDead())
		return;
	int32 step = frame % OP_FRAMES;
	player->m_fHealth = 100.0f;
	if(step == 0){
		if(gTrace)
			fprintf(gTrace, "# opcodes %d at frame %d: %d left out, %d moved the script otherwise\n", frame / OP_FRAMES, gFrame, gOpSkipped, gOpWrong);
		StartOpRound(player, frame / OP_FRAMES);
		return;
	}
	gOpBase = player->GetPosition();
	for(int32 i = 0; i < 2; i++)
		if(OpCar(i) && gOpRound % 3 == 2)
			OpCar(i)->SetMoveSpeed(0.05f, 0.05f, 0.0f);
	for(int32 i = (step - 1)*OP_CALLS; i < step*OP_CALLS && i < ARRAY_SIZE(aOpCalls); i++)
		RunOpcode(aOpCalls[i].command, aOpCalls[i].args, i);
}

// "voices": use it with "freeroam". What every kind of ped says to every event: each frame asks the audio code for the
// samples of one ped model, or of one of the special characters, by the name of the model. The player and a ped nearby
// make the same sounds in turn, so that the comments also go through the queue.
static void
AskVoices(CPed *ped, int32 model, const char *name)
{
	CBaseModelInfo *info = CModelInfo::GetModelInfo(model);
	if(info == nil)
		return;
	char nameBefore[MAX_MODEL_NAME];
	int16 modelBefore = ped->m_modelIndex;
	int32 entityBefore = AudioManager.m_sQueueSample.m_nEntityIndex;
	memcpy(nameBefore, info->GetModelName(), sizeof(nameBefore));
	if(name)
		info->SetModelName(name);
	ped->m_modelIndex = model;
	AudioManager.m_sQueueSample.m_nEntityIndex = gFrame & 3; // picks one of the random numbers
	for(int32 sound = SOUND_PED_DEATH; sound <= SOUND_INJURED_PED_MALE_PRISON; sound++)
		gVoiceHash.I32(AudioManager.GetPedCommentSfx(ped, sound));
	AudioManager.m_sQueueSample.m_nEntityIndex = entityBefore;
	ped->m_modelIndex = modelBefore;
	memcpy(info->GetModelName(), nameBefore, sizeof(nameBefore));
}

static void
UpdateVoices(void)
{
	static const char *const special[] = { "eight", "eight2", "frankie", "misty", "ojg", "ojg_p", "cat", "bomber", "s_guard", "chunky", "asuka", "maria", "tony" };
	static const uint16 sounds[] = { SOUND_PED_DEATH, SOUND_PED_DAMAGE, SOUND_PED_HIT, SOUND_PED_LAND, SOUND_PED_BULLET_HIT, SOUND_PED_BURNING,
		SOUND_PED_HANDS_UP, SOUND_PED_CHAT, SOUND_PED_FLEE_SPRINT, SOUND_AMMUNATION_WELCOME_1, SOUND_AMMUNATION_WELCOME_2, SOUND_AMMUNATION_WELCOME_3,
		SOUND_FALL_LAND, SOUND_FALL_COLLAPSE, SOUND_WEAPON_HIT_PED, SOUND_WEAPON_BAT_ATTACK, SOUND_SPLASH, SOUND_FIGHT_PUNCH_33,
		SOUND_WEAPON_AK47_BULLET_ECHO, SOUND_WEAPON_FLAMETHROWER_FIRE };
	enum { NUM_MODELS = MI_LAST_PED - MI_COP + 1, VOICE_FRAMES = NUM_MODELS + ARRAY_SIZE(special) };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil)
		return;
	CPed *ped = nil;
	for(int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0 && ped == nil; i--){
		ped = CPools::GetPedPool()->GetSlot(i);
		if(ped && (ped->IsPlayer() || (ped->GetPosition() - player->GetPosition()).Magnitude() > 40.0f))
			ped = nil;
	}
	int32 step = frame % VOICE_FRAMES;
	if(gTrace && step == 0)
		fprintf(gTrace, "# voices %d at frame %d: %s\n", frame / VOICE_FRAMES, gFrame, ped ? "a ped speaks" : "nobody there");
	if(ped == nil)
		return;
	if(step < NUM_MODELS)
		AskVoices(ped, MI_COP + step, nil);
	else
		AskVoices(ped, MI_SPECIAL01 + step % 4, special[step - NUM_MODELS]);
	if(frame % 8 == 0){
		CPed *speaker = frame % 16 ? (CPed*)player : ped;
		DMAudio.PlayOneShot(speaker->m_audioEntityId, sounds[frame / 8 % ARRAY_SIZE(sounds)], 60.0f);
	}
}

// "places": use it with "freeroam". The sounds that scripts give to places, such as cinemas, parties and factories: ten
// at a time around the player for a while, near and far, and between them every sound that a script plays once.
static void
UpdatePlaces(void)
{
	enum { NUM_PLACES = 10, PLACE_FRAMES = 240 };
	static cAudioScriptObject *places[NUM_PLACES];
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil)
		return;
	int32 group = frame / PLACE_FRAMES, step = frame % PLACE_FRAMES;
	for(int32 i = 0; i < NUM_PLACES; i++){
		int32 id = (group*NUM_PLACES + i) % SCRIPT_SOUND_TOTAL;
		if(step == 0){
			if(places[i]){
				DMAudio.DestroyLoopingScriptObject(places[i]->AudioEntity);
				delete places[i];
			}
			places[i] = new cAudioScriptObject();
			places[i]->AudioId = id;
			places[i]->AudioEntity = DMAudio.CreateLoopingScriptObject(places[i]);
		}
		float angle = i*TWOPI/NUM_PLACES, distance = 2.0f + (i + step/40) % NUM_PLACES * (step < 120 ? 2.0f : 9.0f);
		places[i]->Posn = player->GetPosition() + CVector(distance*Sin(angle), distance*Cos(angle), 0.5f);
	}
	if(step % 8 == 4)
		PlayOneShotScriptObject(frame / 8 % SCRIPT_SOUND_TOTAL, player->GetPosition() + CVector(3.0f, step / 20.0f, 0.0f));
	if(gTrace && step == 0)
		fprintf(gTrace, "# places %d at frame %d: from sound %d\n", group, gFrame, group*NUM_PLACES % SCRIPT_SOUND_TOTAL);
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

static void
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

// "boxes": use it with "freeroam,armed". Things in boxes of the world, each looked for with a box around it and with
// one that ends just before it on each of the six sides: nodes whose roads a script opens, closes or marks, explosions
// and grenades. The lift bridge goes through its states. The player looks for the best target among people and things
// that can be aimed at, and changes it to the left and to the right. Peds get an order for a place twice, and people and things rub
// against each other.
enum { BOX_SIDES = 6, BOX_FRAMES = 200 };
static uint8 gRoadsBefore[NUM_PATHNODES];

static void
HashRoads(void)
{
	for(int32 i = 0; i < ThePaths.m_numPathNodes; i++)
		if(ThePaths.m_pathNodes[i].bDisabled || ThePaths.m_pathNodes[i].bBetweenLevels)
			gBoxHash.I32(i << 2 | ThePaths.m_pathNodes[i].bDisabled << 1 | ThePaths.m_pathNodes[i].bBetweenLevels);
	int32 lights = 0;
	for(int32 i = 0; i < ThePaths.m_numCarPathLinks; i++)
		if(ThePaths.m_carPathLinks[i].bBridgeLights)
			lights = lights*31 + i;
	gBoxHash.I32(lights);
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
	for(int32 away = 0; away <= BOX_SIDES; away++){
		AskAboutBox(commands[peds][0], -1, pos, away);
		HashRoads();
	}
	for(int32 away = 0; away <= BOX_SIDES; away++){
		AskAboutBox(commands[peds][1], -1, pos, away);
		HashRoads();
	}
	for(int32 away = 0; away <= BOX_SIDES; away++){
		AskAboutBox(commands[peds][2], -1, pos, away);
		HashRoads();
	}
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
	for(int32 away = 0; away <= BOX_SIDES; away++)
		AskAboutBox(COMMAND_IS_EXPLOSION_IN_AREA, type, pos, away);
	bool found = gOpScript.m_bCondResult;
	AskAboutBox(COMMAND_IS_EXPLOSION_IN_AREA, type + 1, pos, BOX_SIDES);
	AskAboutZone(type, turn & 1 ? "IND_ZON" : "COM_ZON");
	if(gTrace && ViewFrame() % 20 == 0)
		fprintf(gTrace, "# boxes at frame %d: explosion %d found %d, in the zone %d\n", gFrame, type, found, gOpScript.m_bCondResult);
}

static int32
FindGrenadesInBoxes(bool destroy)
{
	int32 found = 0;
	for(int32 i = 0; i < NUM_PROJECTILES; i++){
		if(!gaProjectileInfo[i].m_bInUse || CProjectileInfo::ms_apProjectile[i] == nil)
			continue;
		CVector pos = CProjectileInfo::ms_apProjectile[i]->GetPosition();
		for(int32 away = 0; away <= BOX_SIDES; away++)
			AskAboutBox(COMMAND_IS_PROJECTILE_IN_AREA, -1, pos, away);
		for(int32 away = 0; away <= BOX_SIDES && destroy && gaProjectileInfo[i].m_bInUse; away++){
			AskAboutBox(COMMAND_DESTROY_PROJECTILES_IN_AREA, -1, pos, away);
			gBoxHash.I32(gaProjectileInfo[i].m_bInUse);
		}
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
PlaceTargets(CPlayerPed *player, int32 turn)
{
	static const struct { float dist, angle; } peds[] = { { 6.0f, 0.5f }, { 9.0f, -0.6f }, { 12.0f, 1.6f }, { 4.0f, 3.0f } };
	static const struct { float dist, angle; } things[] = { { 7.0f, 0.1f }, { 10.0f, -1.3f }, { 45.0f, 0.0f } };
	for(int32 i = 0; i < ARRAY_SIZE(peds); i++){
		if(gFloorPeds[i])
			CPopulation::RemovePed(gFloorPeds[i]);
		gFloorPeds[i] = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, peds[i].dist, peds[i].angle + turn*0.4f));
		if(gFloorPeds[i])
			gFloorPeds[i]->RegisterReference((CEntity**)&gFloorPeds[i]);
	}
	if(gFloorPeds[2])
		gFloorPeds[2]->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, player);
	for(int32 i = 0; i < ARRAY_SIZE(things); i++){
		CObject *old = CPools::GetObjectPool()->GetAt(player->m_nTargettableObjects[i]);
		if(old)
			old->SetPosition(PlaceAround(player, things[i].dist, things[i].angle));
		else{
			gOpBase = PlaceAround(player, things[i].dist, things[i].angle) - CVector(6.0f, 3.0f, 0.0f);
			gOpHandles[4] = MakeOpThing(COMMAND_CREATE_OBJECT, "'O @2 >L15");
			RunOpcode(COMMAND_MAKE_OBJECT_TARGETTABLE, "o", 0);
		}
	}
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

static void
UpdateBoxes(void)
{
	// the bridge comes down, is down, is about to go up, and is up
	static const uint32 bridgeTimes[] = { 8000, 38500, 58000, 63000 };
	static const eExplosionType kinds[] = { EXPLOSION_GRENADE, EXPLOSION_MOLOTOV, EXPLOSION_ROCKET };
	CPlayerPed *player = FindPlayerPed();
	int32 frame = ViewFrame(), turn = frame / BOX_FRAMES;
	if(frame < 0 || player == nil || player->bInVehicle || player->DyingOrDead())
		return;
	if(frame == 0){
		gOpScript.Init();
		CStats::CommercialPassed = true;
	}
	player->m_fHealth = 100.0f;
	frame %= BOX_FRAMES;
	if(frame == 0){
		CBridge::TimeOfBridgeBecomingOperational = CTimer::GetTimeInMilliseconds() - bridgeTimes[turn % ARRAY_SIZE(bridgeTimes)];
		PlaceTargets(player, turn);
	}else if(frame % 10 == 5)
		SwitchRoadsInBoxes(ViewFrame() / 10);
	if(frame == 20 || frame == 60)
		LockOnTargets(player, turn + frame / 60);
	if(frame > 40 && frame < 60 && frame % 3 == 0)
		RubAllKinds(player, frame / 3);
	if(frame == 30)
		OrderTwice(gFloorPeds[0], turn);
	static int32 explosion;
	if(frame == 0)
		explosion = -1;
	if(frame == 80){
		CVector pos = PlaceAround(player, 30.0f, turn*0.7f);
		if(turn % 4 == 3)
			pos = CVector(1000.0f, 500.0f, 20.0f); // just north of the first island
		CExplosion::AddExplosion(nil, player, kinds[turn % ARRAY_SIZE(kinds)], pos, 0);
		explosion = ExplosionNear(pos);
	}
	if(explosion >= 0 && frame % 5 == 0)
		FindExplosionInBoxes(explosion, turn);
	if(frame == 120){
		ScenarioWeapon("grenade");
		CProjectileInfo::AddProjectile(player, WEAPONTYPE_GRENADE, player->GetPosition() + CVector(0.0f, 0.0f, 1.0f), 0.5f);
	}
	int32 grenades = frame > 120 && frame % 5 == 1 ? FindGrenadesInBoxes(frame > 150 && turn & 1) : 0;
	if(gTrace && (frame == 86 || frame == 126 || frame == 156))
		fprintf(gTrace, "# boxes at frame %d: %d grenades, bridge %d\n", gFrame, grenades, CBridge::State);
}

static void
NoteSave(const char *what, int32 result, int32 slot)
{
	// left out: the name of the last mission, which the game may not have set, the date, and the sum of all
	std::vector<uint8> data = ReadSlot(slot);
	ClearUnsetBytes(data);
	Hasher hs;
	hs.h = gSavesHash;
	hs.I32(result);
	hs.I32((int32)data.size());
	for(size_t i = 4 + 48 + 16; i + 4 < data.size(); i++)
		hs.Bytes(&data[i], 1);
	gSavesHash = hs.h;
	if(gTrace)
		fprintf(gTrace, "# saves frame %d: %s %d, %d bytes\n", gFrame, what, result, (int)data.size());
}

// Something of every kind that a save holds.
static void
FillWorld(int32 round)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil)
		return;
	const int32 cars[] = { MI_IDAHO, MI_TAXI, MI_POLICE, MI_STINGER };
	for(int32 i = 0; i < 4; i++){
		CVehicle *car = SpawnParkedCar(cars[i], PlaceAround(player, 10.0f + 4.0f*i, 0.9f*i + round));
		if(car == nil)
			continue;
		car->m_currentColour1 = 3*i + round;
		car->m_fHealth = 1000.0f - 90.0f*i;
		if(i % 2 == 0){
			CGarages::aCarsInSafeHouse1[i / 2].StoreCar(car);
			CGarages::aCarsInSafeHouse2[i].StoreCar(car);
			CGarages::aCarsInSafeHouse3[i + 1].StoreCar(car);
		}
		car->VehicleCreatedBy = MISSION_VEHICLE; // only these are saved
	}
	CPickups::GenerateNewOne_WeaponType(PlaceAround(player, 12.0f, 3.0f), WEAPONTYPE_UZI, PICKUP_ON_STREET, 30);
	CPickups::GenerateNewOne(PlaceAround(player, 16.0f, 3.5f), MI_PICKUP_HEALTH, PICKUP_ONCE, 0);
	CPickups::GenerateNewOne(PlaceAround(player, 9.0f, 4.2f), MI_MONEY, PICKUP_MONEY, 250);
	CPickups::AddToCollectedPickupsArray(7 + round);
	CTheCarGenerators::CreateCarGenerator(player->GetPosition().x + 30.0f, player->GetPosition().y + 5.0f, player->GetPosition().z,
		90.0f, MI_BANSHEE, 1, 2, 1, 20, 10, 100, 2000);
	CVector steam = PlaceAround(player, 7.0f, 5.0f);
	CParticleObject::AddObject(POBJECT_PAVEMENT_STEAM, steam, false);
	CParticleObject::AddObject(POBJECT_SMALL_FIRE, steam + CVector(2.0f, 0.0f, 0.0f), false);
	CRestart::AddHospitalRestartPoint(PlaceAround(player, 40.0f, 1.0f), 45.0f);
	CRestart::AddPoliceRestartPoint(PlaceAround(player, 40.0f, 2.0f), 90.0f);
	CRestart::OverrideNextRestart(player->GetPosition(), 180.0f);
	for(int16 gang = 0; gang < NUM_GANGS; gang++)
		CGangs::SetGangWeapons(gang, (gang + round) % 2 ? WEAPONTYPE_COLT45 : WEAPONTYPE_UZI, WEAPONTYPE_BASEBALLBAT);
	CGangs::SetGangPedModelOverride(1, round % 2);
	if(gPhoneInfo.m_nMax > 1){
		wchar *text = TheText.Get("PAGEB1");
		gPhoneInfo.SetPhoneMessage_JustOnce(0, text, text, nil, nil, nil, nil);
		gPhoneInfo.SetPhoneMessage_Repeatedly(1, text, nil, nil, nil, nil, nil);
	}
	for(int32 i = 0; i < 6; i++){ // places only: a mark on a person is saved, but the person is not
		int32 blip = CRadar::SetCoordBlip(i % 2 ? BLIP_COORD : BLIP_CONTACT_POINT, PlaceAround(player, 20.0f + 15.0f*i, i*1.1f), i % 7, BLIP_DISPLAY_BOTH);
		CRadar::ChangeBlipScale(blip, 1 + i % 3);
		if(i > 3)
			CRadar::SetBlipSprite(blip, i);
	}
	CWorld::Players[CWorld::PlayerInFocus].m_nMoney += 1234;
	player->GiveWeapon(WEAPONTYPE_SHOTGUN, 40);
	player->SetWantedLevel(1);
}

// As the menu does it: see CMenuManager::ProcessUserInput and DoSettingsBeforeStartingAGame.
static void
LoadSlot(int32 slot)
{
	SlotPath(slot); // looks at the folder
	FrontEndMenuManager.m_nCurrSaveSlot = slot;
	bool valid = CheckSlotDataValid(slot);
	NoteSave(valid ? "load, valid" : "load refused, error", PcSaveHelper.nErrorCode, slot);
	if(!valid)
		return;
	FrontEndMenuManager.m_bWantToRestart = true;
	FrontEndMenuManager.m_bWantToLoad = true;
	b_FoundRecentSavedGameWantToLoad = true;
	DMAudio.SetEffectsFadeVol(0);
	DMAudio.SetMusicFadeVol(0);
	DMAudio.ResetTimers(CTimer::GetTimeInMilliseconds());
}

static void
NextSave(void)
{
	CheckSavesFolder();
	switch(gFrame){
	case 150:
		FillWorld(0);
		break;
	case 400:
		StepOut();
		NoteSave("save", PcSaveHelper.SaveSlot(0), 0);
		break;
	case 410: {
		std::vector<uint8> data = ReadSlot(0);
		if(data.size() > 60000){
			WriteSlot(1, data, 50000); // cut off
			data[40000] ^= 0x55;
			WriteSlot(2, data, data.size()); // broken
		}
		PcSaveHelper.PopulateSlotInfo();
		for(int32 i = 1; i <= SLOT_COUNT; i++)
			gSavesHash = gSavesHash*31 + Slots[i];
		LoadSlot(1);
		LoadSlot(2);
		LoadSlot(5); // empty
		break;
	}
	case 800:
		LoadSlot(0);
		break;
	case 830:
		StepOut();
		NoteSave("save after loading", PcSaveHelper.SaveSlot(3), 3);
		break;
	case 1500: // a new game
		DMAudio.Service();
		FrontEndMenuManager.m_bWantToRestart = true;
		break;
	case 1700:
		FillWorld(1);
		break;
	case 1900:
		StepOut();
		NoteSave("save over the first", PcSaveHelper.SaveSlot(0), 0);
		break;
	case 2100:
		LoadSlot(3); // that of the earlier game
		break;
	case 2500:
		NoteSave("delete", PcSaveHelper.DeleteSlot(3), 3);
		LoadSlot(3);
		LoadSlot(0);
		break;
	}
}

static bool
ApplyModifier(const char *tok)
{
	if(strcmp(tok, "freeroam") == 0)
		return true; // applied at CGame::Initialise
	if(strcmp(tok, "menu") == 0){
		gMenuMode = true;
		FrontEndMenuManager.RequestFrontEndStartUp();
		return true;
	}
	if(strcmp(tok, "menu=tour") == 0){
		gTour = gUseKeys = true;
		FrontEndMenuManager.RequestFrontEndStartUp();
		return true;
	}
	if(strcmp(tok, "menu=rare") == 0){
		gMenuRare = true;
		FrontEndMenuManager.RequestFrontEndStartUp();
		return true;
	}
	if(strcmp(tok, "menu=keys") == 0){
		gMenuKeys = gUseKeys = true;
		FrontEndMenuManager.RequestFrontEndStartUp();
		return true;
	}
	if(strcmp(tok, "input=keys") == 0){
		gKeyWalk = gUseKeys = true;
		return true;
	}
	if(strcmp(tok, "icons") == 0){
		gIcons = true;
		return true;
	}
	if(strcmp(tok, "saves") == 0)
		return StartSaves();
	if(strcmp(tok, "probe") == 0){
		gProbe = true;
		return true;
	}
	if(strcmp(tok, "hud") == 0){
		gHud = true;
		return true;
	}
	if(strcmp(tok, "cheats") == 0){
		gCheats = true;
		return true;
	}
	if(strcmp(tok, "armed") == 0){
		ScenarioArm();
		return FindPlayerPed() != nil;
	}
	if(strncmp(tok, "weapon=", 7) == 0)
		return ScenarioWeapon(tok + 7);
	if(strcmp(tok, "inwater") == 0)
		return ScenarioInWater();
	if(strcmp(tok, "flip") == 0)
		return ScenarioFlip();
	if(strcmp(tok, "controls=classic") == 0){
		// classic (pad-style) controls: the camera follows without the mouse
		CMenuManager::m_ControlMethod = CONTROL_CLASSIC;
		TheCamera.m_bUseMouse3rdPerson = false;
		return true;
	}
#ifdef FREE_CAM
	if(strcmp(tok, "freecam") == 0){
		// re3's rotatable camera (the San Andreas style follow cameras)
		TheCamera.bFreeCam = true;
		return true;
	}
#endif
	if(strcmp(tok, "remote") == 0 || strcmp(tok, "remote=back") == 0){
		gRemote = true;
		gRemoteBack = tok[6] ? 250 : 0;
		gRemoteSince = gFrame;
		return GiveRemoteCar();
	}
	if(strcmp(tok, "peds") == 0){
		gPeds = true;
		return true;
	}
	if(strcmp(tok, "followers") == 0){
		gFollowers = true;
		return true;
	}
	if(strcmp(tok, "gang") == 0){
		gGang = true;
		return true;
	}
	if(strcmp(tok, "acts=crime") == 0){
		gActs = aCrimeActs;
		gNumActs = ARRAY_SIZE(aCrimeActs);
		return true;
	}
	if(strcmp(tok, "acts=walk") == 0){
		gActs = aWalkActs;
		gNumActs = ARRAY_SIZE(aWalkActs);
		return true;
	}
	if(strcmp(tok, "acts=car") == 0){
		gActs = aCarActs;
		gNumActs = ARRAY_SIZE(aCarActs);
		return true;
	}
	if(strcmp(tok, "blasts") == 0){
		gBlasts = true;
		return true;
	}
	if(strcmp(tok, "escort") == 0){
		gEscort = true;
		return true;
	}
	if(strcmp(tok, "cesna") == 0){ // the plane of the script command START_DRUG_RUN
		CPlane::CreateIncomingCesna();
		return true;
	}
	if(strcmp(tok, "cesna=drop") == 0){ // and of START_DRUG_DROP_OFF
		CPlane::CreateDropOffCesna();
		return true;
	}
	if(strcmp(tok, "train") == 0){
		gTrain = true;
		return true;
	}
	if(strcmp(tok, "input=look") == 0){
		aActionWeights[ACT_LOOK] = 6;
		aActionWeights[ACT_LOOK_BEHIND] = 4;
		return true;
	}
	if(strcmp(tok, "input=aim") == 0){
		aActionWeights[ACT_AIM] = 12;
		return true;
	}
	if(strcmp(tok, "input=stick") == 0){
		aActionWeights[ACT_STICK] = 10;
		return true;
	}
	if(strcmp(tok, "input=driveby") == 0){
		aActionWeights[ACT_DRIVEBY] = 12;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strncmp(tok, "pad=", 4) == 0){
		gPadMode = atoi(tok + 4);
		CPad::GetPad(0)->Mode = gPadMode;
		return gPadMode > 0 && gPadMode < 4;
	}
	if(strcmp(tok, "wall=left") == 0 || strcmp(tok, "wall=right") == 0){
		gWallSide = strcmp(tok + 5, "left") == 0 ? 1.0f : -1.0f;
		return true;
	}
	if(strcmp(tok, "chase") == 0){
		gChase = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "ini=empty") == 0) // done at the start
		return true;
	if(strcmp(tok, "islands=medium") == 0 || strcmp(tok, "islands=high") == 0) // set at the start
		return gIslands >= 0;
	if(strcmp(tok, "hold") == 0){
		if(FindPlayerPed() == nil)
			return false;
		gHold = true;
		gHoldSlot = FindPlayerPed()->m_nSelectedWepSlot;
		return true;
	}
	if(strcmp(tok, "fate=passenger") == 0){
		gFate = gFatePassenger = true;
		return true;
	}
	if(strcmp(tok, "phone") == 0){
		gPhones = true;
		return true;
	}
	if(strcmp(tok, "firemen") == 0){
		gFiremen = true;
		return true;
	}
	if(strcmp(tok, "fate") == 0){
		gFate = true;
		return true;
	}
	if(strcmp(tok, "route") == 0){
		gRoute = true;
		return true;
	}
	if(strcmp(tok, "views") == 0){
		gViews = true;
		return true;
	}
	if(strcmp(tok, "roofs") == 0){
		gRoofs = true;
		return true;
	}
	if(strcmp(tok, "garage") == 0){
		gInGarages = true;
		return true;
	}
	if(strcmp(tok, "zones") == 0){
		gZones = true;
		return true;
	}
	if(strcmp(tok, "cubes") == 0){
		gCubes = true;
		return true;
	}
	if(strcmp(tok, "seats") == 0){
		gSeats = true;
		return true;
	}
	if(strcmp(tok, "credits") == 0){
		gCredits = true;
		return true;
	}
	if(strcmp(tok, "scene") == 0){
		gScene = true;
		return true;
	}
	if(strcmp(tok, "memory") == 0){
		gMemory = true;
		return true;
	}
	if(strcmp(tok, "floor") == 0){
		gFloor = true;
		return true;
	}
	if(strcmp(tok, "cams") == 0){
		gCams = true;
		return true;
	}
	if(strcmp(tok, "colpolys") == 0){
		// the collision shapes instead of the models, as in the debug menu
		gbShowCollisionPolys = true;
		return true;
	}
	if(strcmp(tok, "brawl") == 0){
		gBrawl = true;
		return true;
	}
	if(strcmp(tok, "signs") == 0){
		gSigns = true;
		return true;
	}
	if(strcmp(tok, "scrape") == 0){
		gScrape = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "errand") == 0 || strcmp(tok, "attack") == 0){
		(tok[0] == 'e' ? gErrand : gAttack) = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "dents") == 0 || strcmp(tok, "wounds") == 0){
		(tok[0] == 'd' ? gDents : gWounds) = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "ram") == 0){
		gRamming = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "buttons") == 0){
		gButtons = true;
		return true;
	}
	if(strcmp(tok, "opcodes") == 0 || strcmp(tok, "commands") == 0){
		(tok[0] == 'o' ? gOpcodes : gCommands) = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "voices") == 0 || strcmp(tok, "places") == 0){
		(tok[0] == 'v' ? gVoices : gPlaces) = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "words") == 0){
		gWords = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "drift") == 0){
		gDrift = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "beside") == 0){
		gBeside = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "alight") == 0){
		gAlight = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "boxes") == 0){
		gBoxes = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "pill") == 0){
		gPill = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "lamps") == 0){
		gLamps = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "nudge") == 0){
		gNudge = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "deliver") == 0){
		gDeliver = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "onlook") == 0 || strcmp(tok, "follow") == 0){
		(tok[0] == 'o' ? gOnlook : gFollow) = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "effects") == 0){
		gEffects = true;
		return true;
	}
	if(strcmp(tok, "glass") == 0){
		gGlass = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "rolldoor") == 0){
		gRollDoor = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "opendoors") == 0){
		gOpenDoors = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "shots") == 0){
		gShots = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "rub") == 0 || strcmp(tok, "meet") == 0){
		(tok[0] == 'r' ? gRub : gMeet) = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "adrenaline") == 0){
		gStrikes = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "runover") == 0){
		gRunOver = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "smash") == 0){
		gSmash = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "bullets") == 0){
		gBullets = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "roadblocks") == 0){
		gRoadBlocks = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "obbe") == 0){
		gObbe = true;
		return true;
	}
	if(strcmp(tok, "helis") == 0){
		gHelis = true;
		return true;
	}
	if(strcmp(tok, "planes") == 0){
		gPlanes = true;
		return true;
	}
	if(strcmp(tok, "ambulance") == 0){
		gAmbulance = true;
		return true;
	}
	if(strcmp(tok, "carview=cinema") == 0){
		TheCamera.CarZoomIndicator = CAM_ZOOM_CINEMATIC;
		return true;
	}
	if(strcmp(tok, "carview=far") == 0 || strcmp(tok, "carview=top") == 0){
		TheCamera.CarZoomIndicator = strcmp(tok + 8, "far") == 0 ? CAM_ZOOM_3 : CAM_ZOOM_TOPDOWN;
		return true;
	}
	if(strncmp(tok, "wanted=", 7) == 0){
		if(FindPlayerPed() == nil)
			return false;
		FindPlayerPed()->SetWantedLevel(atoi(tok + 7));
		return true;
	}
	if(strncmp(tok, "car=", 4) == 0)
		return ScenarioCar(tok + 4);
	if(strncmp(tok, "boat=", 5) == 0)
		return ScenarioBoat(tok + 5);
	if(strncmp(tok, "hour=", 5) == 0){
		CClock::SetGameClock(atoi(tok + 5), 0);
		return true;
	}
	if(strncmp(tok, "weather=", 8) == 0){
		const char *w = tok + 8;
		int16 type = strcmp(w, "sunny") == 0 ? WEATHER_SUNNY : strcmp(w, "cloudy") == 0 ? WEATHER_CLOUDY :
			strcmp(w, "rain") == 0 ? WEATHER_RAINY : strcmp(w, "fog") == 0 ? WEATHER_FOGGY : -1;
		if(type < 0)
			return false;
		CWeather::ForceWeatherNow(type);
		return true;
	}
	if(strcmp(tok, "at=portland") == 0)
		return ScenarioTeleport(CVector(905.0f, -686.0f, 20.0f));
	if(strcmp(tok, "at=staunton") == 0)
		return ScenarioTeleport(CVector(400.0f, -700.0f, 20.0f));
	if(strcmp(tok, "at=shoreside") == 0)
		return ScenarioTeleport(CVector(-1110.0f, -88.0f, 20.0f));
	if(strncmp(tok, "at=", 3) == 0){
		float x, y;
		return sscanf(tok + 3, "%f:%f", &x, &y) == 2 && ScenarioTeleport(CVector(x, y, 20.0f));
	}
	return false;
}

static void
ApplyScenario(void)
{
	// teleport first, so the car is spawned and the weapons given at the destination
	char buf[256];
	strcpy(buf, gScenario);
	char *toks[16];
	int32 n = 0;
	for(char *tok = strtok(buf, ","); tok && n < 16; tok = strtok(nil, ","))
		toks[n++] = tok;
	for(int32 pass = 0; pass < 2; pass++)
		for(int32 i = 0; i < n; i++){
			bool isTeleport = strncmp(toks[i], "at=", 3) == 0;
			if(isTeleport != (pass == 0))
				continue;
			bool ok = ApplyModifier(toks[i]);
			if(gTrace)
				fprintf(gTrace, "# scenario frame %d: %s %s\n", gFrame, toks[i], ok ? "ok" : "FAILED");
		}
	if(gTrace){
		CVector pos = FindPlayerCoors();
		fprintf(gTrace, "# scenario frame %d: player at %.1f,%.1f,%.1f level %d in vehicle %d\n", gFrame,
			pos.x, pos.y, pos.z, (int)CGame::currLevel, FindPlayerVehicle() ? 1 : 0);
	}
}

// ---------------------------------------------------------------------------
// Crash report: an unattended run that crashes should say where, in
// harness_crash.txt (working directory) and at the end of the trace.
// ---------------------------------------------------------------------------

#ifdef _WIN32
static void
WriteStack(FILE *f)
{
	if(gOpNow)
		fprintf(f, "# in the opcode %d (%s)\n", gOpNowCommand, gOpNow);
	static bool symInit;
	HANDLE proc = GetCurrentProcess();
	if(!symInit){
		SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME);
		SymInitialize(proc, nil, TRUE);
		symInit = true;
	}
	void *frames[48];
	USHORT n = CaptureStackBackTrace(0, 48, frames, nil);
	char symBuf[sizeof(SYMBOL_INFO) + 256];
	SYMBOL_INFO *sym = (SYMBOL_INFO*)symBuf;
	for(USHORT i = 0; i < n; i++){
		DWORD64 addr = (DWORD64)frames[i];
		memset(symBuf, 0, sizeof(symBuf));
		sym->SizeOfStruct = sizeof(SYMBOL_INFO);
		sym->MaxNameLen = 255;
		DWORD64 disp = 0;
		DWORD lineDisp = 0;
		IMAGEHLP_LINE64 line;
		memset(&line, 0, sizeof(line));
		line.SizeOfStruct = sizeof(line);
		const char *name = SymFromAddr(proc, addr, &disp, sym) ? sym->Name : "?";
		if(SymGetLineFromAddr64(proc, addr, &lineDisp, &line))
			fprintf(f, "#   %s  %s:%lu\n", name, line.FileName, (unsigned long)line.LineNumber);
		else
			fprintf(f, "#   %s  0x%llx\n", name, (unsigned long long)addr);
	}
}

static void
WriteCrashReport(FILE *f, EXCEPTION_POINTERS *info)
{
	fprintf(f, "# crash: exception 0x%08lX at frame %d\n",
		(unsigned long)info->ExceptionRecord->ExceptionCode, gFrame);
	WriteStack(f);
}

static LONG WINAPI
HarnessCrashFilter(EXCEPTION_POINTERS *info)
{
	FILE *f = fopen("harness_crash.txt", "w");
	if(f){
		WriteCrashReport(f, info);
		fclose(f);
	}
	if(gTrace){
		WriteCrashReport(gTrace, info);
		fclose(gTrace);
		gTrace = nil;
	}
	return EXCEPTION_EXECUTE_HANDLER; // terminate without the Windows error dialog
}
#endif

// Diagnostic hook: game code can call this to log where a suspicious value came from.
// A failed assertion opens a window and waits for a click; after Ignore the game goes on. In a run
// nobody may be there, and nobody's click may decide: it goes to the trace, and the run ends.
extern "C" void *__imp_MessageBoxA;

static int WINAPI
NoMessageBox(HWND, LPCSTR text, LPCSTR title, UINT)
{
	char line[600];
	int32 n = 0;
	for(const char *c = text ? text : ""; *c && n < (int32)sizeof(line) - 1; c++)
		line[n++] = *c == '\n' || *c == '\r' ? ' ' : *c;
	line[n] = '\0';
	FILE *f = fopen("harness_crash.txt", "w");
	FILE *files[] = { gTrace, f };
	for(int32 i = 0; i < 2; i++)
		if(files[i]){
			fprintf(files[i], "# crash: %s at frame %d: %s\n", title ? title : "a message", gFrame, line);
			WriteStack(files[i]);
			fclose(files[i]);
		}
	TerminateProcess(GetCurrentProcess(), 3);
	return 0;
}

static void
HookMessageBox(void)
{
	DWORD old;
	if(VirtualProtect(&__imp_MessageBoxA, sizeof(void*), PAGE_READWRITE, &old)){
		__imp_MessageBoxA = (void*)NoMessageBox;
		VirtualProtect(&__imp_MessageBoxA, sizeof(void*), old, &old);
	}
}

void
CHarness::ReportStack(const char *why)
{
	FILE *f = fopen("harness_stack.txt", "a");
	if(f == nil)
		return;
	fprintf(f, "# frame %d: %s\n", gFrame, why);
#ifdef _WIN32
	WriteStack(f);
#endif
	fclose(f);
}

// ---------------------------------------------------------------------------

bool
CHarness::ParseArg(const char *arg)
{
	if(strcmp(arg, "-harness") == 0){
		bActive = true;
#ifdef _WIN32
		GetCurrentDirectoryA(sizeof(gStartDir), gStartDir);
#endif
#ifdef LIBRW
		gHarnessDraw2DHook = HarnessDraw2D;
#endif
#ifdef _WIN32
		SetUnhandledExceptionFilter(HarnessCrashFilter);
		HookMessageBox();
		SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#endif
		// The settings file was already read when the command line is parsed.
		ApplySettingsOverrides();
		return true;
	}
	if(strncmp(arg, "-harness-seed=", 14) == 0){
		gSeed = (uint32)strtoul(arg + 14, nil, 10);
		return true;
	}
	if(strncmp(arg, "-harness-frames=", 16) == 0){
		gMaxFrames = atoi(arg + 16);
		return true;
	}
	if(strncmp(arg, "-harness-trace=", 15) == 0){
		strncpy(gTracePath, arg + 15, sizeof(gTracePath) - 1);
		gTracePath[sizeof(gTracePath) - 1] = '\0';
		return true;
	}
	if(strncmp(arg, "-harness-load=", 14) == 0){
		gLoadSlot = atoi(arg + 14);
		return true;
	}
	if(strcmp(arg, "-harness-idle") == 0){
		gIdle = true;
		return true;
	}
	if(strncmp(arg, "-harness-scenario=", 18) == 0){
		strncpy(gScenario, arg + 18, sizeof(gScenario) - 1);
		gScenario[sizeof(gScenario) - 1] = '\0';
		gFreeroam = strstr(gScenario, "freeroam") != nil;
		if(strstr(gScenario, "ini=empty"))
			ReadEmptyIni();
#ifdef NO_ISLAND_LOADING
		if(strstr(gScenario, "islands=medium"))
			gIslands = CMenuManager::ISLAND_LOADING_MEDIUM;
		else if(strstr(gScenario, "islands=high"))
			gIslands = CMenuManager::ISLAND_LOADING_HIGH;
		if(gIslands >= 0)
			ApplySettingsOverrides();
#endif
		return true;
	}
	if(strncmp(arg, "-harness-scenario-frame=", 24) == 0){
		gScenarioFrame = atoi(arg + 24);
		return true;
	}
	if(strncmp(arg, "-harness-expect=", 16) == 0){
		strncpy(gExpectPath, arg + 16, sizeof(gExpectPath) - 1);
		return true;
	}
	if(strncmp(arg, "-harness-userfiles=", 19) == 0){
		strncpy(gUserFilesArg, arg + 19, sizeof(gUserFilesArg) - 1);
		return true;
	}
	if(strncmp(arg, "-harness-stack-draw=", 20) == 0){
		sscanf(arg + 20, "%d:%d", &gStackDrawFrame, &gStackDrawCall);
		return true;
	}
	if(strncmp(arg, "-harness-jitter=", 16) == 0){
		gJitterMaxMs = atoi(arg + 16);
		return true;
	}
	if(strncmp(arg, "-harness-fill=", 14) == 0){
		gFill = atoi(arg + 14);
		return true;
	}
	if(strcmp(arg, "-harness-state") == 0){
		gWantState = true;
		return true;
	}
	if(strncmp(arg, "-harness-state=", 15) == 0){
		gWantState = true;
		sscanf(arg + 15, "%d:%d", &gFieldsFrom, &gFieldsTo);
		return true;
	}
	if(strcmp(arg, "-harness-detail") == 0){
		gWantDetail = true;
		return true;
	}
	return false;
}

void
CHarness::ApplySettingsOverrides(void)
{
	if(!bActive)
		return;
	FrontEndMenuManager.m_nPrefsWidth = 1280;
	FrontEndMenuManager.m_nPrefsHeight = 720;
	FrontEndMenuManager.m_nPrefsDepth = 32;
	FrontEndMenuManager.m_nPrefsWindowed = 1;
	CMenuManager::m_PrefsFrameLimiter = false;
	CMenuManager::m_PrefsVsync = 0;
	CMenuManager::m_PrefsVsyncDisp = 0;
	CMenuManager::m_PrefsSfxVolume = 0;
	CMenuManager::m_PrefsMusicVolume = 0;
	CMenuManager::m_ControlMethod = CONTROL_STANDARD;
#ifdef NO_ISLAND_LOADING
	if(gIslands >= 0)
		CMenuManager::m_PrefsIslandLoading = gIslands;
#endif
	gbNoMovies = true;
}

// <trace>.draws.csv: what the draw2d column cannot see. For every immediate-mode draw, in 2D and in
// 3D (shadows, particles, glass, water, coronas), the texture by its name and the render states that
// are set at that moment, and the vertices of the 3D ones. The file is separate, so that traces stay
// comparable with older ones. The engine's own function pointers are wrapped; no game file knows.
static FILE *gDraws;

#ifdef LIBRW
static Hasher gState2D, gState3D, gVerts3D, gBatch3D;
static int32 gBatchSize;
static int32 gCalls3D, gCallsState;
static rw::Device gRealDevice;
typedef std::pair<void*, std::string> RasterName;
static std::vector<RasterName> gRasterNames; // sorted; of this frame, as the game loads and frees
static bool gRasterNamesNew;
static int32 gTxdSlot;

static RwTexture*
AddRasterName(RwTexture *texture, void*)
{
	char name[80];
	snprintf(name, sizeof(name), "%s/%s", CTxdStore::GetTxdName(gTxdSlot), RwTextureGetName(texture));
	gRasterNames.push_back(RasterName(RwTextureGetRaster(texture), name));
	return texture;
}

static std::string
NameOfRaster(RwRaster *raster)
{
	if(raster == nil)
		return "none";
	for(int32 pass = 0; pass < 2; pass++){
		std::vector<RasterName>::iterator it = std::lower_bound(gRasterNames.begin(), gRasterNames.end(), RasterName(raster, ""));
		if(it != gRasterNames.end() && it->first == raster)
			return it->second;
		if(gRasterNamesNew)
			break;
		gRasterNames.clear();
		for(gTxdSlot = 0; gTxdSlot < TXDSTORESIZE; gTxdSlot++){
			TxdDef *def = CTxdStore::GetSlot(gTxdSlot);
			if(def && def->texDict)
				RwTexDictionaryForAllTextures(def->texDict, AddRasterName, nil);
		}
		std::sort(gRasterNames.begin(), gRasterNames.end());
		gRasterNamesNew = true;
	}
	char name[64]; // not from a texture dictionary, for example a copy of the screen
	snprintf(name, sizeof(name), "%dx%dx%d", RwRasterGetWidth(raster), RwRasterGetHeight(raster), RwRasterGetDepth(raster));
	return name;
}

static void
HashDrawState(Hasher &hash, char kind)
{
	static const int32 states[] = {
		rw::TEXTUREADDRESSU, rw::TEXTUREADDRESSV, rw::TEXTUREFILTER, rw::VERTEXALPHA, rw::SRCBLEND, rw::DESTBLEND,
		rw::ZTESTENABLE, rw::ZWRITEENABLE, rw::FOGENABLE, rw::FOGCOLOR, rw::CULLMODE, rw::STENCILENABLE,
		rw::ALPHATESTFUNC, rw::ALPHATESTREF
	};
	std::string name = NameOfRaster((RwRaster*)gRealDevice.getRenderState(rw::TEXTURERASTER));
	hash.Bytes(name.c_str(), name.size() + 1);
	if(gDetail)
		fprintf(gDetail, "%d T%c %d %s", gFrame, kind, gCallsState, name.c_str());
	for(int32 i = 0; i < ARRAY_SIZE(states); i++){
		uint32 value = (uint32)(uintptr)gRealDevice.getRenderState(states[i]);
		hash.U32(value);
		if(gDetail)
			fprintf(gDetail, " %x", value);
	}
	if(gDetail)
		fputc('\n', gDetail);
	gCallsState++;
}

static void
Draw2DLine(void *verts, int32 n, int32 a, int32 b)
{
	HashDrawState(gState2D, '2');
	gRealDevice.im2DRenderLine(verts, n, a, b);
}

static void
Draw2DTriangle(void *verts, int32 n, int32 a, int32 b, int32 c)
{
	HashDrawState(gState2D, '2');
	gRealDevice.im2DRenderTriangle(verts, n, a, b, c);
}

static void
Draw2DPrimitive(rw::PrimitiveType type, void *verts, int32 n)
{
	HashDrawState(gState2D, '2');
	gRealDevice.im2DRenderPrimitive(type, verts, n);
}

static void
Draw2DIndexed(rw::PrimitiveType type, void *verts, int32 n, void *indices, int32 numIndices)
{
	HashDrawState(gState2D, '2');
	gRealDevice.im2DRenderIndexedPrimitive(type, verts, n, indices, numIndices);
}

static void
Transform3D(void *verts, int32 n, rw::Matrix *world, uint32 flags)
{
	gBatch3D = gVerts3D; // counts when it is drawn
	gBatchSize = n;
	gBatch3D.I32(n);
	gBatch3D.U32(flags);
	gBatch3D.Bytes(verts, (size_t)n * sizeof(RwIm3DVertex));
	if(gDetail){
		Hasher one;
		one.Bytes(verts, (size_t)n * sizeof(RwIm3DVertex));
		const RwIm3DVertex *v = (const RwIm3DVertex*)verts;
		fprintf(gDetail, "%d V3 %d n=%d flags=%x hash=%016llx v0=%.4f,%.4f,%.4f col=%08x uv=%.4f,%.4f\n", gFrame, gCallsState, n, flags,
			(unsigned long long)one.h, v->position.x, v->position.y, v->position.z, v->color, v->u, v->v);
	}
	if(world){
		gBatch3D.Bytes(&world->right, sizeof(world->right));
		gBatch3D.Bytes(&world->up, sizeof(world->up));
		gBatch3D.Bytes(&world->at, sizeof(world->at));
		gBatch3D.Bytes(&world->pos, sizeof(world->pos));
	}
	gRealDevice.im3DTransform(verts, n, world, flags);
}

// The trail of a bullet (CBulletTraces) that hits nothing ends at a point that the game never sets
// (CWeapon::FireInstantHit), so it differs from run to run: left out.
static bool
IsBulletTrail(int32 numIndices)
{
	return gBatchSize == 6 && numIndices == 12 &&
		NameOfRaster((RwRaster*)gRealDevice.getRenderState(rw::TEXTURERASTER)) == "particle/shad_exp";
}

static void
Draw3DPrimitive(rw::PrimitiveType type)
{
	gCalls3D++;
	gBatch3D.I32(type);
	gVerts3D = gBatch3D;
	HashDrawState(gState3D, '3');
	gRealDevice.im3DRenderPrimitive(type);
}

static void
Draw3DIndexed(rw::PrimitiveType type, void *indices, int32 numIndices)
{
	if(!IsBulletTrail(numIndices)){
		gCalls3D++;
		gBatch3D.I32(type);
		gBatch3D.Bytes(indices, (size_t)numIndices * sizeof(uint16));
		gVerts3D = gBatch3D;
		HashDrawState(gState3D, '3');
	}
	gRealDevice.im3DRenderIndexedPrimitive(type, indices, numIndices);
}
#endif

static void
OpenDraws(void)
{
#ifdef LIBRW
	char path[280];
	snprintf(path, sizeof(path), "%s.draws.csv", gTracePath);
	gDraws = fopen(path, "w");
	if(gDraws)
		fprintf(gDraws, "frame,state2d,state3d,vertices3d,n_draw3d\n");
	rw::Device &device = rw::engine->device;
	gRealDevice = device;
	device.im2DRenderLine = Draw2DLine;
	device.im2DRenderTriangle = Draw2DTriangle;
	device.im2DRenderPrimitive = Draw2DPrimitive;
	device.im2DRenderIndexedPrimitive = Draw2DIndexed;
	device.im3DTransform = Transform3D;
	device.im3DRenderPrimitive = Draw3DPrimitive;
	device.im3DRenderIndexedPrimitive = Draw3DIndexed;
#endif
}

static void
WriteDraws(void)
{
#ifdef LIBRW
	if(gDraws){
		fprintf(gDraws, "%d,%016llx,%016llx,%016llx,%d\n", gFrame, (unsigned long long)gState2D.h,
			(unsigned long long)gState3D.h, (unsigned long long)gVerts3D.h, gCalls3D);
		fflush(gDraws);
	}
	gState2D = gState3D = gVerts3D = Hasher();
	gCalls3D = gCallsState = 0;
	gRasterNames.clear();
	gRasterNamesNew = false;
#endif
}

// <trace>.state.csv (-harness-state): what no column of the trace holds. One hash for each kind of thing
// and frame, so that a difference names its kind. Only entries in use, and never a pointer: a pointer
// counts as the pool and the slot it points to. What is left out, and why, stands in
// tools/replay_harness/README.md. -harness-state=FROM:TO also writes, for these frames, every field by
// its name to <trace>.fields.txt.
static FILE *gState, *gFields;

// Reads what is private in the game's classes without a change to them: access is not checked where a
// template is instantiated explicitly.
template<class Tag, class T, T member> struct Opened { friend T Open(Tag) { return member; } };
#define OPEN(tag, type, member) \
	struct tag { friend type Open(tag); }; \
	template struct Opened<tag, type, member>;

typedef CPlayerPed *PedEntries;		OPEN(PedPoolBase, PedEntries CPedPool::*, &CPedPool::m_entries)
typedef CAutomobile *VehicleEntries;	OPEN(VehiclePoolBase, VehicleEntries CVehiclePool::*, &CVehiclePool::m_entries)
typedef CCutsceneHead *ObjectEntries;	OPEN(ObjectPoolBase, ObjectEntries CObjectPool::*, &CObjectPool::m_entries)
typedef CBuilding *BuildingEntries;	OPEN(BuildingPoolBase, BuildingEntries CBuildingPool::*, &CBuildingPool::m_entries)
typedef CTreadable *TreadableEntries;	OPEN(TreadablePoolBase, TreadableEntries CTreadablePool::*, &CTreadablePool::m_entries)
typedef CDummyPed *DummyEntries;	OPEN(DummyPoolBase, DummyEntries CDummyPool::*, &CDummyPool::m_entries)

typedef CSkidmark (*SkidmarkArray)[NUMSKIDMARKS];	OPEN(SkidmarksOf, SkidmarkArray, &CSkidmarks::aSkidmarks)
typedef COneSheet (*SheetArray)[NUM_RUBBISH_SHEETS];	OPEN(SheetsOf, SheetArray, &CRubbish::aSheets)
OPEN(RubbishInvisible, bool*, &CRubbish::bRubbishInvisible)
OPEN(RubbishVisibility, int*, &CRubbish::RubbishVisibility)
typedef CFallingGlassPane (*PaneArray)[NUM_GLASSPANES];	OPEN(PanesOf, PaneArray, &CGlass::aGlassPanes)
typedef CRegisteredCorona (*CoronaArray)[NUMCORONAS];	OPEN(CoronasOf, CoronaArray, &CCoronas::aCoronas)
typedef CRegisteredMotionBlurStreak (*StreakArray)[NUMMBLURSTREAKS];	OPEN(StreaksOf, StreakArray, &CMotionBlurStreaks::aStreaks)
typedef CBrightLight (*BrightLightArray)[NUMBRIGHTLIGHTS];	OPEN(BrightLightsOf, BrightLightArray, &CBrightLights::aBrightLights)
typedef CShinyText (*ShinyTextArray)[NUMSHINYTEXTS];	OPEN(ShinyTextsOf, ShinyTextArray, &CShinyTexts::aShinyTexts)
typedef CAntenna (*AntennaArray)[NUMANTENNAS];		OPEN(AntennasOf, AntennaArray, &CAntennas::aAntennas)
typedef int32 (*CollectedArray)[NUMCOLLECTEDPICKUPS];	OPEN(CollectedOf, CollectedArray, &CPickups::aPickUpsCollected)
OPEN(CollectedIndex, int16*, &CPickups::CollectedPickUpIndex)
typedef CPacManPickup (*PacManArray)[NUMPACMANPICKUPS];	OPEN(PacMansOf, PacManArray, &CPacManPickups::aPMPickUps)
OPEN(PillsEaten, int*, &CPacManPickups::PillsEatenInRace)
OPEN(PacManActive, bool*, &CPacManPickups::bPMActive)
typedef CAccident (CAccidentManager::*AccidentArray)[NUM_ACCIDENTS];	OPEN(AccidentsOf, AccidentArray, &CAccidentManager::m_aAccidents)
OPEN(FirstFreeEvent, int32*, &CEventList::ms_nFirstFreeSlotIndex)

OPEN(GenModel, int32 CCarGenerator::*, &CCarGenerator::m_nModelIndex)
OPEN(GenPos, CVector CCarGenerator::*, &CCarGenerator::m_vecPos)
OPEN(GenAngle, float CCarGenerator::*, &CCarGenerator::m_fAngle)
OPEN(GenColor1, int16 CCarGenerator::*, &CCarGenerator::m_nColor1)
OPEN(GenColor2, int16 CCarGenerator::*, &CCarGenerator::m_nColor2)
OPEN(GenForce, uint8 CCarGenerator::*, &CCarGenerator::m_bForceSpawn)
OPEN(GenAlarm, uint8 CCarGenerator::*, &CCarGenerator::m_nAlarm)
OPEN(GenDoorlock, uint8 CCarGenerator::*, &CCarGenerator::m_nDoorlock)
OPEN(GenMinDelay, int16 CCarGenerator::*, &CCarGenerator::m_nMinDelay)
OPEN(GenMaxDelay, int16 CCarGenerator::*, &CCarGenerator::m_nMaxDelay)
OPEN(GenTimer, uint32 CCarGenerator::*, &CCarGenerator::m_nTimer)
OPEN(GenHandle, int32 CCarGenerator::*, &CCarGenerator::m_nVehicleHandle)
OPEN(GenUses, uint16 CCarGenerator::*, &CCarGenerator::m_nUsesRemaining)
OPEN(GenBlocking, bool CCarGenerator::*, &CCarGenerator::m_bIsBlocking)

OPEN(BulletWeapon, eWeaponType CBulletInfo::*, &CBulletInfo::m_eWeaponType)
OPEN(BulletSource, CEntity *CBulletInfo::*, &CBulletInfo::m_pSource)
OPEN(BulletTimer, float CBulletInfo::*, &CBulletInfo::m_fTimer)
OPEN(BulletInUse, bool CBulletInfo::*, &CBulletInfo::m_bInUse)
OPEN(BulletPos, CVector CBulletInfo::*, &CBulletInfo::m_vecPosition)
OPEN(BulletSpeed, CVector CBulletInfo::*, &CBulletInfo::m_vecSpeed)
OPEN(BulletDamage, int16 CBulletInfo::*, &CBulletInfo::m_nDamage)

OPEN(BlastType, eExplosionType CExplosion::*, &CExplosion::m_ExplosionType)
OPEN(BlastPos, CVector CExplosion::*, &CExplosion::m_vecPosition)
OPEN(BlastRadius, float CExplosion::*, &CExplosion::m_fRadius)
OPEN(BlastPropagation, float CExplosion::*, &CExplosion::m_fPropagationRate)
OPEN(BlastCreator, CEntity *CExplosion::*, &CExplosion::m_pCreatorEntity)
OPEN(BlastVictim, CEntity *CExplosion::*, &CExplosion::m_pVictimEntity)
OPEN(BlastStop, float CExplosion::*, &CExplosion::m_fStopTime)
OPEN(BlastIteration, uint8 CExplosion::*, &CExplosion::m_nIteration)
OPEN(BlastCounter, uint8 CExplosion::*, &CExplosion::m_nActiveCounter)
OPEN(BlastStart, float CExplosion::*, &CExplosion::m_fStartTime)
OPEN(BlastExpire, uint32 CExplosion::*, &CExplosion::m_nParticlesExpireTime)
OPEN(BlastPower, float CExplosion::*, &CExplosion::m_fPower)
OPEN(BlastIsBoat, bool CExplosion::*, &CExplosion::m_bIsBoat)
OPEN(BlastZshift, float CExplosion::*, &CExplosion::m_fZshift)

OPEN(DarkelTimeLimit, int32*, &CDarkel::TimeLimit)
OPEN(DarkelPreviousTime, int32*, &CDarkel::PreviousTime)
OPEN(DarkelStart, int32*, &CDarkel::TimeOfFrenzyStart)
OPEN(DarkelWeapon, int32*, &CDarkel::WeaponType)
OPEN(DarkelAmmo, int32*, &CDarkel::AmmoInterruptedWeapon)
OPEN(DarkelKillsNeeded, int32*, &CDarkel::KillsNeeded)
OPEN(DarkelInterrupted, int8*, &CDarkel::InterruptedWeapon)
OPEN(DarkelStandard, bool*, &CDarkel::bStandardSoundAndMessages)
OPEN(DarkelHeadShot, bool*, &CDarkel::bNeedHeadShot)
OPEN(DarkelProper, bool*, &CDarkel::bProperKillFrenzy)
OPEN(DarkelStatus, uint16*, &CDarkel::Status)
typedef uint16 (*KillArray)[NUM_DEFAULT_MODELS];	OPEN(DarkelKills, KillArray, &CDarkel::RegisteredKills)
OPEN(DarkelModel, int32*, &CDarkel::ModelToKill)
OPEN(DarkelModel2, int32*, &CDarkel::ModelToKill2)
OPEN(DarkelModel3, int32*, &CDarkel::ModelToKill3)
OPEN(DarkelModel4, int32*, &CDarkel::ModelToKill4)
OPEN(DarkelMessage, wchar**, &CDarkel::pStartMessage)
typedef CGangInfo (*GangArray)[NUM_GANGS];		OPEN(GangsOf, GangArray, &CGangs::Gang)
typedef CZoneInfo (*ZoneInfos)[2*NUMZONES];		OPEN(ZoneInfosOf, ZoneInfos, &CTheZones::ZoneInfoArray)
OPEN(ZoneInfoCount, uint16*, &CTheZones::TotalNumberOfZoneInfos)
typedef CZone (*ZoneArray)[NUMZONES];			OPEN(ZonesOf, ZoneArray, &CTheZones::ZoneArray)
OPEN(ZoneCount, uint16*, &CTheZones::TotalNumberOfZones)
OPEN(PlayersZone, CZone**, &CTheZones::m_pPlayersZone)
OPEN(MoneyTime, uint32 CMoneyMessage::*, &CMoneyMessage::m_nTimeRegistered)
OPEN(MoneyPos, CVector CMoneyMessage::*, &CMoneyMessage::m_vecPosition)
typedef CMoneyMessage (*MoneyArray)[NUMMONEYMESSAGES];	OPEN(MoneyOf, MoneyArray, &CMoneyMessages::aMoneyMessages)

extern CBulletInfo gaBulletInfo[];
extern CShotInfo gaShotInfo[NUMSHOTINFOS];
extern tRainStreak Streaks[NUM_RAIN_STREAKS];

enum eStateKind
{
	STATE_SHADOWS, STATE_SKIDMARKS, STATE_PARTICLES, STATE_RUBBISH, STATE_GLASS, STATE_CORONAS, STATE_LIGHTS, STATE_MARKERS,
	STATE_PICKUPS, STATE_PROJECTILES, STATE_SHOTS, STATE_FIRES, STATE_EXPLOSIONS, STATE_EFFECTS,
	STATE_GARAGES, STATE_CRANES, STATE_CARGENS, STATE_PHONES, STATE_ROADS, STATE_DARKEL, STATE_STATS, STATE_ZONES, STATE_POPULATION,
	STATE_PEDS, STATE_POLICE, STATE_VEHICLES, STATE_OBJECTS, STATE_BUILDINGS, STATE_WEATHER, STATE_COLOURS, STATE_PLAYER,
	STATE_MESSAGES, STATE_CAMERA, STATE_BLIPS, STATE_EVENTS,
	NUM_STATE_KINDS
};
static const char *const gStateNames[NUM_STATE_KINDS] = {
	"shadows", "skidmarks", "particles", "rubbish", "glass", "coronas", "lights", "markers",
	"pickups", "projectiles", "shots", "fires", "explosions", "effects",
	"garages", "cranes", "cargens", "phones", "roads", "darkel", "stats", "zones", "population",
	"peds", "police", "vehicles", "objects", "buildings", "weather", "colours", "player",
	"messages", "camera", "blips", "events"
};

// The hash of one kind. Every value has a name, which only the fields file shows. Eight bytes are mixed at
// once: this reads some hundred kilobytes a frame, and Hasher takes them one by one.
struct StateHasher
{
	uint64 h;
	const char *kind;
	int32 slot;
	bool names;
	StateHasher(const char *k) : h(0xcbf29ce484222325ULL), kind(k), slot(-1) {
		names = gFields && gFrame >= gFieldsFrom && gFrame <= gFieldsTo;
	}
	void Mix(uint64 v) { h = (h ^ v) * 0x9E3779B97F4A7C15ULL; h ^= h >> 32; }
	void Bytes(const char *name, const void *p, size_t n) {
		const uint8 *b = (const uint8*)p;
		uint64 v = 0;
		for(; n >= 8; n -= 8, b += 8){
			memcpy(&v, b, 8);
			Mix(v);
			if(names)
				fprintf(gFields, "%d %s %d %s %016llx\n", gFrame, kind, slot, name, (unsigned long long)v);
		}
		if(n){
			v = 0;
			memcpy(&v, b, n);
			Mix(v);
			if(names)
				fprintf(gFields, "%d %s %d %s %llx\n", gFrame, kind, slot, name, (unsigned long long)v);
		}
	}
	template<class T> void Add(const char *name, T v) {
		static_assert(std::is_arithmetic<T>::value || std::is_enum<T>::value, "not a plain value");
		uint64 bits = 0;
		memcpy(&bits, &v, sizeof(T));
		Mix(bits);
		if(names){
			if(std::is_floating_point<T>::value)
				fprintf(gFields, "%d %s %d %s %.9g\n", gFrame, kind, slot, name, (double)v);
			else
				fprintf(gFields, "%d %s %d %s %lld\n", gFrame, kind, slot, name, (long long)v);
		}
	}
	void Add(const char *name, const CVector &v) { Add(name, v.x); Add(name, v.y); Add(name, v.z); }
	void Add(const char *name, const CVector2D &v) { Add(name, v.x); Add(name, v.y); }
	void Add(const char *name, const CRGBA &c) { Add(name, (uint32)(c.r | c.g << 8 | c.b << 16 | (uint32)c.a << 24)); }
	void Add(const char *name, const CMatrix &m) {
		Add(name, m.GetRight()); Add(name, m.GetForward()); Add(name, m.GetUp()); Add(name, m.GetPosition());
	}
	template<class T, size_t N> void Add(const char *name, T (&v)[N]) { for(size_t i = 0; i < N; i++) Add(name, v[i]); }
	void Slot(int32 i) { slot = i; Mix((uint32)i); }
	void Text(const char *name, const wchar *s) {
		uint32 sum = 0;
		if(s)
			for(int32 i = 0; i < 64 && s[i]; i++)
				sum = sum * 31 + s[i] + 1;
		Add(name, sum);
	}
	void Ref(const char *name, const void *p) { Add(name, SlotOf((uintptr)p, false)); }
	// The game makes numbers for lights, shadows, marks and crimes from the address of a thing, in 32 bits.
	void Id(const char *name, uint32 id) { Add(name, SlotOf(id, true)); }

	static bool InPool(uint64 &ref, uintptr p, bool only32, int32 number, const void *base, size_t size, size_t count) {
		uintptr offset = only32 ? (uint32)((uint32)p - (uint32)(uintptr)base) : p - (uintptr)base;
		if(base == nil || offset >= size * count)
			return false;
		ref = (uint64)number << 48 | (uint64)(offset / size) << 16 | offset % size;
		return true;
	}
	// The address is only compared, never read: it may be of something that is gone.
	static uint64 SlotOf(uintptr p, bool only32) {
		if(p == 0)
			return 0;
		uint64 ref;
#define IN_POOL(number, pool, opened) \
		InPool(ref, p, only32, number, pool->*Open(opened), pool->GetMaxEntrySize(), pool->GetSize())
		// The last 32 bits of an address can lie in two of these by chance, about once in a hundred plays. Then the one
		// whose thing begins closest before the number is meant, because the game adds only small numbers to an address.
		uint64 best = 0;
		bool found = false;
#define TRY(in) if((in) && (!found || (ref & 0xffff) < (best & 0xffff))){ best = ref; found = true; if(!only32) return best; }
		TRY(IN_POOL(1, CPools::GetPedPool(), PedPoolBase()))
		TRY(IN_POOL(2, CPools::GetVehiclePool(), VehiclePoolBase()))
		TRY(IN_POOL(3, CPools::GetObjectPool(), ObjectPoolBase()))
		TRY(IN_POOL(4, CPools::GetBuildingPool(), BuildingPoolBase()))
		TRY(IN_POOL(5, CPools::GetTreadablePool(), TreadablePoolBase()))
		TRY(IN_POOL(6, CPools::GetDummyPool(), DummyPoolBase()))
		TRY(InPool(ref, p, only32, 7, gFireManager.m_aFires, sizeof(CFire), NUM_FIRES))
		TRY(InPool(ref, p, only32, 8, ThePaths.m_pathNodes, sizeof(CPathNode), NUM_PATHNODES))
		if(found)
			return best;
#undef TRY
#undef IN_POOL
		return only32 && p < 0x10000 ? p : ~0ULL; // a number that is no address, or something else
	}
};

#define PUT(from, field) hs.Add(#field, from.field)
#define PUTP(from, field) hs.Add(#field, from->field)
#define PUTREF(from, field) hs.Ref(#field, from->field)
#define PUTS(owner, field) hs.Add(#field, owner::field)

static int32
ShadowTexture(const RwTexture *texture)
{
	const RwTexture *known[] = { gpShadowCarTex, gpShadowPedTex, gpShadowHeliTex, gpShadowExplosionTex, gpShadowHeadLightsTex,
		gpOutline1Tex, gpOutline2Tex, gpOutline3Tex, gpBloodPoolTex, gpReflectionTex, gpGoalMarkerTex, gpWalkDontTex,
		gpCrackedGlassTex, gpPostShadowTex, gpGoalTex };
	for(int32 i = 0; i < ARRAY_SIZE(known); i++)
		if(texture == known[i])
			return texture ? i : -1;
	return -2;
}

// Everything that a shadow, a light or a text has in common with those of the last frame that was drawn is
// still in the array, although the game has set the number of entries back to 0: so all entries count.
static void
StateOfShadows(StateHasher &hs)
{
	for(int32 i = 0; i < MAX_STOREDSHADOWS; i++){
		const CStoredShadow &s = CShadows::asShadowsStored[i];
		if(s.m_ShadowType == SHADOWTYPE_NONE)
			continue;
		hs.Slot(i);
		PUT(s, m_vecPos); PUT(s, m_vecFront); PUT(s, m_vecSide); PUT(s, m_fZDistance); PUT(s, m_fScale); PUT(s, m_nIntensity);
		PUT(s, m_ShadowType); PUT(s, m_nRed); PUT(s, m_nGreen); PUT(s, m_nBlue);
		hs.Add("bDrawOnWater", (uint8)s.m_nFlags.bDrawOnWater);
		hs.Add("m_pTexture", ShadowTexture(s.m_pTexture));
	}
	for(int32 i = 0; i < MAX_STATICSHADOWS; i++){
		const CStaticShadow &s = CShadows::aStaticShadows[i];
		if(s.m_nId == 0)
			continue;
		hs.Slot(100 + i);
		hs.Id("static.m_nId", s.m_nId);
		hs.Add("static.m_nTimeCreated", s.m_nTimeCreated); hs.Add("static.m_vecPosn", s.m_vecPosn);
		hs.Add("static.m_vecFront", s.m_vecFront); hs.Add("static.m_vecSide", s.m_vecSide);
		hs.Add("static.m_fZDistance", s.m_fZDistance); hs.Add("static.m_fScale", s.m_fScale);
		hs.Add("static.m_nType", s.m_nType); hs.Add("static.m_nIntensity", s.m_nIntensity);
		hs.Add("static.m_nRed", s.m_nRed); hs.Add("static.m_nGreen", s.m_nGreen); hs.Add("static.m_nBlue", s.m_nBlue);
		hs.Add("static.m_bJustCreated", s.m_bJustCreated); hs.Add("static.m_bRendered", s.m_bRendered);
		hs.Add("static.m_bTemp", s.m_bTemp);
		hs.Add("static.m_pTexture", ShadowTexture(s.m_pTexture));
	}
	for(int32 i = 0; i < MAX_PERMAMENTSHADOWS; i++){
		const CPermanentShadow &s = CShadows::aPermanentShadows[i];
		if(s.m_nType == SHADOWTYPE_NONE)
			continue;
		hs.Slot(1000 + i);
		hs.Add("permanent.m_vecPos", s.m_vecPos); hs.Add("permanent.m_vecFront", s.m_vecFront);
		hs.Add("permanent.m_vecSide", s.m_vecSide); hs.Add("permanent.m_fZDistance", s.m_fZDistance);
		hs.Add("permanent.m_fScale", s.m_fScale); hs.Add("permanent.m_nIntensity", s.m_nIntensity);
		hs.Add("permanent.m_nType", s.m_nType); hs.Add("permanent.m_nRed", s.m_nRed);
		hs.Add("permanent.m_nGreen", s.m_nGreen); hs.Add("permanent.m_nBlue", s.m_nBlue);
		hs.Add("permanent.m_nTimeCreated", s.m_nTimeCreated); hs.Add("permanent.m_nLifeTime", s.m_nLifeTime);
		hs.Add("permanent.m_pTexture", ShadowTexture(s.m_pTexture));
	}
}

static void
StateOfSkidmarks(StateHasher &hs)
{
	for(int32 i = 0; i < NUMSKIDMARKS; i++){
		const CSkidmark &s = (*Open(SkidmarksOf()))[i];
		if(s.m_state == 0)
			continue;
		hs.Slot(i);
		hs.Id("m_id", (uint32)s.m_id);
		PUT(s, m_state); PUT(s, m_wasUpdated); PUT(s, m_isBloody); PUT(s, m_isMuddy); PUT(s, m_last); PUT(s, m_lastUpdate);
		if(s.m_state == 2){
			PUT(s, m_fadeStart);
			PUT(s, m_fadeEnd);
		}
		for(int32 j = 0; j <= s.m_last && j < SKIDMARK_LENGTH; j++){
			hs.Add("m_pos", s.m_pos[j]);
			if(j > 0)
				hs.Add("m_side", s.m_side[j]);
		}
	}
}

static void
StateOfParticles(StateHasher &hs)
{
	for(int32 i = 0; i < MAX_PARTICLES; i++)
		for(const CParticle *p = mod_ParticleSystemManager.m_aParticles[i].m_pParticles; p; p = p->m_pNext){
			hs.Slot(i);
			PUTP(p, m_vecPosition); PUTP(p, m_vecVelocity); PUTP(p, m_nTimeWhenWillBeDestroyed);
			PUTP(p, m_nTimeWhenColorWillBeChanged); PUTP(p, m_fZGround); PUTP(p, m_vecParticleMovementOffset);
			PUTP(p, m_nCurrentZRotation); PUTP(p, m_nZRotationTimer); PUTP(p, m_fCurrentZRadius); PUTP(p, m_nZRadiusTimer);
			PUTP(p, m_fSize); PUTP(p, m_fExpansionRate); PUTP(p, m_nFadeToBlackTimer); PUTP(p, m_nFadeAlphaTimer);
			PUTP(p, m_nColorIntensity); PUTP(p, m_nAlpha); PUTP(p, m_nCurrentFrame); PUTP(p, m_nAnimationSpeedTimer);
			PUTP(p, m_nRotationStep); PUTP(p, m_nRotation);
			hs.Bytes("m_Color", &p->m_Color, 4);
		}
}

static void
StateOfRubbish(StateHasher &hs)
{
	hs.Add("bRubbishInvisible", *Open(RubbishInvisible()));
	hs.Add("RubbishVisibility", *Open(RubbishVisibility()));
	for(int32 i = 0; i < NUM_RUBBISH_SHEETS; i++){
		const COneSheet &s = (*Open(SheetsOf()))[i];
		if(s.m_state == 0)
			continue;
		hs.Slot(i);
		PUT(s, m_state); PUT(s, m_basePos); PUT(s, m_angle); PUT(s, m_isVisible);
		if(s.m_state == 2){
			PUT(s, m_animatedPos); PUT(s, m_targetZ); PUT(s, m_animationType); PUT(s, m_moveStart); PUT(s, m_moveDuration);
			PUT(s, m_animHeight); PUT(s, m_xDist); PUT(s, m_yDist); PUT(s, m_targetIsVisible);
		}
	}
}

static void
StateOfGlass(StateHasher &hs)
{
	for(int32 i = 0; i < NUM_GLASSPANES; i++){
		const CFallingGlassPane &g = (*Open(PanesOf()))[i];
		if(!g.m_bActive)
			continue;
		hs.Slot(i);
		hs.Add("matrix", (const CMatrix&)g);
		PUT(g, m_vecMoveSpeed); PUT(g, m_vecTurn); PUT(g, m_nTimer); PUT(g, m_fGroundZ); PUT(g, m_fStep); PUT(g, m_nTriIndex);
		PUT(g, m_bShattered);
	}
}

static void
StateOfCoronas(StateHasher &hs)
{
	PUTS(CCoronas, LightsMult); PUTS(CCoronas, SunScreenX); PUTS(CCoronas, SunScreenY); PUTS(CCoronas, bSmallMoon);
	PUTS(CCoronas, SunBlockedByClouds); PUTS(CCoronas, bChangeBrightnessImmediately);
	for(int32 i = 0; i < NUMCORONAS; i++){
		const CRegisteredCorona &c = (*Open(CoronasOf()))[i];
		if(c.id == 0)
			continue;
		hs.Slot(i);
		hs.Id("id", c.id);
		int32 texture = -1;
		for(int32 t = 0; t < 9; t++)
			if(c.texture == gpCoronaTexture[t])
				texture = t;
		hs.Add("texture", texture);
		PUT(c, lastLOScheck); PUT(c, red); PUT(c, green); PUT(c, blue); PUT(c, alpha); PUT(c, fadeAlpha); PUT(c, coors); PUT(c, size);
		PUT(c, someAngle); PUT(c, registeredThisFrame); PUT(c, drawDist); PUT(c, flareType); PUT(c, reflection);
		PUT(c, renderReflection); PUT(c, heightAboveRoad);
		hs.Add("flags", (uint32)(c.LOScheck | c.offScreen << 1 | c.firstUpdate << 2 | c.drawStreak << 3 | c.sightClear << 4));
		for(int32 j = 0; j < 6; j++)
			if(c.hasValue[j]){
				hs.Add("prevX", c.prevX[j]); hs.Add("prevY", c.prevY[j]);
				hs.Add("prevRed", c.prevRed[j]); hs.Add("prevGreen", c.prevGreen[j]); hs.Add("prevBlue", c.prevBlue[j]);
			}
	}
}

static void
StateOfLights(StateHasher &hs)
{
	for(int32 i = 0; i < NUMPOINTLIGHTS; i++){
		const CRegisteredPointLight &l = CPointLights::aLights[i];
		hs.Slot(i);
		PUT(l, coors); PUT(l, dir); PUT(l, radius); PUT(l, red); PUT(l, green); PUT(l, blue); PUT(l, type); PUT(l, fogType);
		PUT(l, castExtraShadows);
	}
	for(int32 i = 0; i < NUMBRIGHTLIGHTS; i++){
		const CBrightLight &l = (*Open(BrightLightsOf()))[i];
		hs.Slot(100 + i);
		PUT(l, m_pos); PUT(l, m_up); PUT(l, m_side); PUT(l, m_front); PUT(l, m_camDist); PUT(l, m_type); PUT(l, m_red); PUT(l, m_green);
		PUT(l, m_blue);
	}
	for(int32 i = 0; i < NUMSHINYTEXTS; i++){
		const CShinyText &t = (*Open(ShinyTextsOf()))[i];
		hs.Slot(200 + i);
		PUT(t, m_verts); PUT(t, m_texCoords); PUT(t, m_camDist); PUT(t, m_type); PUT(t, m_red); PUT(t, m_green); PUT(t, m_blue);
	}
	for(int32 i = 0; i < NUMMBLURSTREAKS; i++){
		const CRegisteredMotionBlurStreak &s = (*Open(StreaksOf()))[i];
		if(s.m_id == 0)
			continue;
		hs.Slot(300 + i);
		hs.Id("m_id", (uint32)s.m_id);
		PUT(s, m_red); PUT(s, m_green); PUT(s, m_blue); PUT(s, m_isValid);
		for(int32 j = 0; j < 3; j++)
			if(s.m_isValid[j]){
				hs.Add("m_pos1", s.m_pos1[j]);
				hs.Add("m_pos2", s.m_pos2[j]);
			}
	}
	for(int32 i = 0; i < NUMANTENNAS; i++){
		const CAntenna &a = (*Open(AntennasOf()))[i];
		if(!a.active)
			continue;
		hs.Slot(400 + i);
		hs.Id("id", a.id);
		PUT(a, updatedLastFrame); PUT(a, segmentLength); PUT(a, pos); PUT(a, speed);
	}
}

static void
StateOfMarkers(StateHasher &hs)
{
	for(int32 i = 0; i < NUM3DMARKERS; i++){
		const C3dMarker &m = C3dMarkers::m_aMarkerArray[i];
		if(!m.m_bIsUsed)
			continue;
		hs.Slot(i);
		hs.Id("m_nIdentifier", m.m_nIdentifier);
		PUT(m, m_Matrix); PUT(m, m_nType); PUT(m, m_nPulsePeriod); PUT(m, m_nRotateRate); PUT(m, m_nStartTime); PUT(m, m_fPulseFraction);
		PUT(m, m_fStdSize); PUT(m, m_fSize); PUT(m, m_fBrightness); PUT(m, m_fCameraRange);
		hs.Bytes("m_Color", &m.m_Color, 4);
	}
	for(int32 i = 0; i < NUM_WATERCANNONS; i++){
		const CWaterCannon &w = CWaterCannons::aCannons[i];
		if(w.m_nId == 0)
			continue;
		hs.Slot(100 + i);
		hs.Id("cannon.m_nId", w.m_nId);
		PUT(w, m_nCur); PUT(w, m_nTimeCreated); PUT(w, m_abUsed);
		for(int32 j = 0; j < CWaterCannon::NUM_SEGMENTPOINTS; j++)
			if(w.m_abUsed[j]){
				hs.Add("m_avecPos", w.m_avecPos[j]);
				hs.Add("m_avecVelocity", w.m_avecVelocity[j]);
			}
	}
	for(int32 i = 0; i < NUMMONEYMESSAGES; i++){
		const CMoneyMessage &m = (*Open(MoneyOf()))[i];
		if(m.*Open(MoneyTime()) == 0)
			continue;
		hs.Slot(200 + i);
		hs.Add("money.m_nTimeRegistered", m.*Open(MoneyTime()));
		hs.Add("money.m_vecPosition", m.*Open(MoneyPos()));
	}
}

static void
StateOfPickups(StateHasher &hs)
{
	PUTS(CPickups, bPickUpcamActivated); PUTS(CPickups, StaticCamCoors); PUTS(CPickups, StaticCamStartTime);
	hs.Ref("pPlayerVehicle", CPickups::pPlayerVehicle);
	hs.Add("aPickUpsCollected", *Open(CollectedOf()));
	hs.Add("CollectedPickUpIndex", *Open(CollectedIndex()));
	for(int32 i = 0; i < NUMPICKUPS; i++){
		const CPickup &p = CPickups::aPickUps[i];
		if(p.m_eType == PICKUP_NONE)
			continue;
		hs.Slot(i);
		PUT(p, m_eType); PUT(p, m_bRemoved); PUT(p, m_nQuantity); PUT(p, m_nTimer); PUT(p, m_eModelIndex); PUT(p, m_nIndex); PUT(p, m_vecPos);
		hs.Ref("m_pObject", p.m_pObject);
	}
	hs.Add("PillsEatenInRace", *Open(PillsEaten()));
	hs.Add("bPMActive", *Open(PacManActive()));
	for(int32 i = 0; i < NUMPACMANPICKUPS; i++){
		const CPacManPickup &p = (*Open(PacMansOf()))[i];
		if(p.m_eType == 0)
			continue;
		hs.Slot(1000 + i);
		hs.Add("pacman.m_eType", p.m_eType); hs.Add("pacman.m_vecPosn", p.m_vecPosn);
		hs.Ref("pacman.m_pObject", p.m_pObject);
	}
}

static void
StateOfProjectiles(StateHasher &hs)
{
	for(int32 i = 0; i < NUM_PROJECTILES; i++){
		const CProjectileInfo &p = gaProjectileInfo[i];
		if(!p.m_bInUse)
			continue;
		hs.Slot(i);
		PUT(p, m_eWeaponType); PUT(p, m_nExplosionTime); PUT(p, m_vecPos);
		hs.Ref("m_pSource", p.m_pSource);
		hs.Ref("ms_apProjectile", CProjectileInfo::ms_apProjectile[i]);
	}
}

static void
StateOfShots(StateHasher &hs)
{
	for(int32 i = 0; i < CBulletInfo::NUM_BULLETS; i++){
		const CBulletInfo &b = gaBulletInfo[i];
		if(!(b.*Open(BulletInUse())))
			continue;
		hs.Slot(i);
		hs.Add("m_eWeaponType", b.*Open(BulletWeapon())); hs.Ref("m_pSource", b.*Open(BulletSource()));
		hs.Add("m_fTimer", b.*Open(BulletTimer())); hs.Add("m_vecPosition", b.*Open(BulletPos()));
		hs.Add("m_vecSpeed", b.*Open(BulletSpeed())); hs.Add("m_nDamage", b.*Open(BulletDamage()));
	}
	for(int32 i = 0; i < NUMSHOTINFOS; i++){
		const CShotInfo &s = gaShotInfo[i];
		if(!s.m_inUse)
			continue;
		hs.Slot(1000 + i);
		PUT(s, m_weapon); PUT(s, m_startPos); PUT(s, m_areaAffected); PUT(s, m_radius); PUT(s, m_timeout);
		hs.Ref("m_sourceEntity", s.m_sourceEntity);
	}
}

static void
StateOfFires(StateHasher &hs)
{
	hs.Add("m_nTotalFires", gFireManager.m_nTotalFires);
	for(int32 i = 0; i < NUM_FIRES; i++){
		const CFire &f = gFireManager.m_aFires[i];
		if(!f.m_bIsOngoing)
			continue;
		hs.Slot(i);
		PUT(f, m_bIsScriptFire); PUT(f, m_bPropagationFlag); PUT(f, m_bAudioSet); PUT(f, m_vecPos); PUT(f, m_nExtinguishTime);
		PUT(f, m_nStartTime); PUT(f, m_nNextTimeToAddFlames); PUT(f, m_nFiremenPuttingOut); PUT(f, m_fStrength);
		hs.Ref("m_pEntity", f.m_pEntity); hs.Ref("m_pSource", f.m_pSource);
	}
}

static void
StateOfExplosions(StateHasher &hs)
{
	for(int32 i = 0; i < NUM_EXPLOSIONS; i++){
		const CExplosion &e = gaExplosion[i];
		if(e.*Open(BlastIteration()) == 0)
			continue;
		hs.Slot(i);
		hs.Add("m_ExplosionType", e.*Open(BlastType())); hs.Add("m_vecPosition", e.*Open(BlastPos()));
		hs.Add("m_fRadius", e.*Open(BlastRadius())); hs.Add("m_fPropagationRate", e.*Open(BlastPropagation()));
		hs.Ref("m_pCreatorEntity", e.*Open(BlastCreator())); hs.Ref("m_pVictimEntity", e.*Open(BlastVictim()));
		hs.Add("m_fStopTime", e.*Open(BlastStop())); hs.Add("m_nIteration", e.*Open(BlastIteration()));
		hs.Add("m_nActiveCounter", e.*Open(BlastCounter())); hs.Add("m_fStartTime", e.*Open(BlastStart()));
		hs.Add("m_nParticlesExpireTime", e.*Open(BlastExpire())); hs.Add("m_fPower", e.*Open(BlastPower()));
		hs.Add("m_bIsBoat", e.*Open(BlastIsBoat())); hs.Add("m_fZshift", e.*Open(BlastZshift()));
	}
}

static void
StateOfEffects(StateHasher &hs)
{
	CParticleObject *lists[] = { CParticleObject::pCloseListHead, CParticleObject::pFarListHead };
	for(int32 l = 0; l < 2; l++)
		for(CParticleObject *o = lists[l]; o; o = o->m_pNext){
			hs.Slot(l * 1000 + (int32)(o - gPObjectArray));
			hs.Add("matrix", o->GetMatrix());
			PUTP(o, m_nRemoveTimer); PUTP(o, m_Type); PUTP(o, m_ParticleType); PUTP(o, m_nNumEffectCycles); PUTP(o, m_nSkipFrames);
			PUTP(o, m_nFrameCounter); PUTP(o, m_nState); PUTP(o, m_vecTarget); PUTP(o, m_fRandVal); PUTP(o, m_fSize); PUTP(o, m_Color);
			PUTP(o, m_bRemove); PUTP(o, m_nCreationChance);
		}
}

static void
StateOfGarages(StateHasher &hs)
{
	PUTS(CGarages, BankVansCollected); PUTS(CGarages, BombsAreFree); PUTS(CGarages, RespraysAreFree); PUTS(CGarages, CarsCollected);
	PUTS(CGarages, CarTypesCollected); PUTS(CGarages, CrushedCarId); PUTS(CGarages, LastTimeHelpMessage);
	PUTS(CGarages, MessageNumberInString); PUTS(CGarages, MessageNumberInString2); PUTS(CGarages, MessageIDString);
	PUTS(CGarages, MessageStartTime); PUTS(CGarages, MessageEndTime); PUTS(CGarages, NumGarages); PUTS(CGarages, PlayerInGarage);
	PUTS(CGarages, PoliceCarsCollected); PUTS(CGarages, bCamShouldBeOutisde);
	static_assert(sizeof(CStoredCar) == 40, "the last two bytes are padding");
	for(int32 i = 0; i < NUM_GARAGE_STORED_CARS; i++){
		hs.Slot(1000 + i);
		hs.Bytes("aCarsInSafeHouse1", &CGarages::aCarsInSafeHouse1[i], 38);
		hs.Bytes("aCarsInSafeHouse2", &CGarages::aCarsInSafeHouse2[i], 38);
		hs.Bytes("aCarsInSafeHouse3", &CGarages::aCarsInSafeHouse3[i], 38);
	}
	for(uint32 i = 0; i < CGarages::NumGarages; i++){
		const CGarage &g = CGarages::aGarages[i];
		hs.Slot(i);
		PUT(g, m_eGarageType); PUT(g, m_eGarageState); PUT(g, m_bClosingWithoutTargetCar); PUT(g, m_bDeactivated); PUT(g, m_bResprayHappened);
		PUT(g, m_nTargetModelIndex); PUT(g, m_bDoor1PoolIndex); PUT(g, m_bDoor2PoolIndex); PUT(g, m_bDoor1IsDummy); PUT(g, m_bDoor2IsDummy);
		PUT(g, m_bRecreateDoorOnNextRefresh); PUT(g, m_bRotatedDoor); PUT(g, m_bCameraFollowsPlayer); PUT(g, m_fX1); PUT(g, m_fX2);
		PUT(g, m_fY1); PUT(g, m_fY2); PUT(g, m_fZ1); PUT(g, m_fZ2); PUT(g, m_fDoorPos); PUT(g, m_fDoorHeight); PUT(g, m_fDoor1X); PUT(g, m_fDoor1Y);
		PUT(g, m_fDoor2X); PUT(g, m_fDoor2Y); PUT(g, m_fDoor1Z); PUT(g, m_fDoor2Z); PUT(g, m_nTimeToStartAction); PUT(g, m_bCollectedCarsState);
		hs.Ref("m_pDoor1", g.m_pDoor1); hs.Ref("m_pDoor2", g.m_pDoor2); hs.Ref("m_pTarget", g.m_pTarget);
	}
}

static void
StateOfCranes(StateHasher &hs)
{
	PUTS(CCranes, CarsCollectedMilitaryCrane); PUTS(CCranes, NumCranes);
	for(int32 i = 0; i < CCranes::NumCranes; i++){
		const CCrane &c = CCranes::aCranes[i];
		hs.Slot(i);
		hs.Ref("m_pCraneEntity", c.m_pCraneEntity); hs.Ref("m_pHook", c.m_pHook); hs.Ref("m_pVehiclePickedUp", c.m_pVehiclePickedUp);
		PUT(c, m_nAudioEntity); PUT(c, m_fPickupX1); PUT(c, m_fPickupX2); PUT(c, m_fPickupY1); PUT(c, m_fPickupY2); PUT(c, m_vecDropoffTarget);
		PUT(c, m_fDropoffHeading); PUT(c, m_fPickupAngle); PUT(c, m_fDropoffAngle); PUT(c, m_fPickupDistance); PUT(c, m_fDropoffDistance);
		PUT(c, m_fPickupHeight); PUT(c, m_fDropoffHeight); PUT(c, m_fHookAngle); PUT(c, m_fHookOffset); PUT(c, m_fHookHeight);
		PUT(c, m_vecHookInitPos); PUT(c, m_vecHookCurPos); PUT(c, m_vecHookVelocity); PUT(c, m_nTimeForNextCheck); PUT(c, m_nCraneStatus);
		PUT(c, m_nCraneState); PUT(c, m_nVehiclesCollected); PUT(c, m_bIsCrusher); PUT(c, m_bIsMilitaryCrane); PUT(c, m_bWasMilitaryCrane);
		PUT(c, m_bIsTop);
	}
}

static void
StateOfCarGens(StateHasher &hs)
{
	PUTS(CTheCarGenerators, ProcessCounter); PUTS(CTheCarGenerators, NumOfCarGenerators); PUTS(CTheCarGenerators, CurrentActiveCount);
	PUTS(CTheCarGenerators, GenerateEvenIfPlayerIsCloseCounter);
	for(uint32 i = 0; i < CTheCarGenerators::NumOfCarGenerators; i++){
		const CCarGenerator &g = CTheCarGenerators::CarGeneratorArray[i];
		hs.Slot(i);
		hs.Add("m_nModelIndex", g.*Open(GenModel())); hs.Add("m_vecPos", g.*Open(GenPos())); hs.Add("m_fAngle", g.*Open(GenAngle()));
		hs.Add("m_nColor1", g.*Open(GenColor1())); hs.Add("m_nColor2", g.*Open(GenColor2())); hs.Add("m_bForceSpawn", g.*Open(GenForce()));
		hs.Add("m_nAlarm", g.*Open(GenAlarm())); hs.Add("m_nDoorlock", g.*Open(GenDoorlock()));
		hs.Add("m_nMinDelay", g.*Open(GenMinDelay())); hs.Add("m_nMaxDelay", g.*Open(GenMaxDelay())); hs.Add("m_nTimer", g.*Open(GenTimer()));
		hs.Add("m_nVehicleHandle", g.*Open(GenHandle())); hs.Add("m_nUsesRemaining", g.*Open(GenUses()));
		hs.Add("m_bIsBlocking", g.*Open(GenBlocking()));
	}
}

static void
StateOfPhones(StateHasher &hs)
{
	PUTS(CPhoneInfo, bDisplayingPhoneMessage); PUTS(CPhoneInfo, PhoneEnableControlsTimer); PUTS(CPhoneInfo, bPickingUpPhone);
	hs.Add("pPhoneDisplayingMessages", CPhoneInfo::pPhoneDisplayingMessages ? (int32)(CPhoneInfo::pPhoneDisplayingMessages - gPhoneInfo.m_aPhones) : -1);
	hs.Ref("pCallBackPed", CPhoneInfo::pCallBackPed);
	hs.Add("m_nMax", gPhoneInfo.m_nMax); hs.Add("m_nScriptPhonesMax", gPhoneInfo.m_nScriptPhonesMax);
	for(int32 i = 0; i < gPhoneInfo.m_nMax; i++){
		const CPhone &p = gPhoneInfo.m_aPhones[i];
		hs.Slot(i);
		PUT(p, m_vecPos); PUT(p, m_repeatedMessagePickupStart); PUT(p, m_nState); PUT(p, m_visibleToCam);
		hs.Ref("m_pEntity", p.m_pEntity);
		for(int32 j = 0; j < 6; j++)
			hs.Text("m_apMessages", p.m_apMessages[j]);
	}
}

static void
StateOfRoads(StateHasher &hs)
{
	PUTS(CRoadBlocks, NumRoadBlocks);
	for(int32 i = 0; i < CRoadBlocks::NumRoadBlocks; i++){
		hs.Add("RoadBlockObjects", CRoadBlocks::RoadBlockObjects[i]);
		hs.Add("InOrOut", CRoadBlocks::InOrOut[i]);
	}
	PUTS(CBridge, State); PUTS(CBridge, OldState); PUTS(CBridge, OldLift); PUTS(CBridge, TimeOfBridgeBecomingOperational);
	uint64 bits = 0;
	for(int32 i = 0; i < ThePaths.m_numPathNodes; i++){
		const CPathNode &n = ThePaths.m_pathNodes[i];
		bits = bits << 2 | (uint64)(n.bDisabled | n.bBetweenLevels << 1);
		if(i % 32 == 31 || i == ThePaths.m_numPathNodes - 1){
			hs.slot = i;
			hs.Add("node.bDisabled,bBetweenLevels", bits);
			bits = 0;
		}
	}
}

static void
StateOfDarkel(StateHasher &hs)
{
	hs.Add("TimeLimit", *Open(DarkelTimeLimit())); hs.Add("PreviousTime", *Open(DarkelPreviousTime()));
	hs.Add("TimeOfFrenzyStart", *Open(DarkelStart())); hs.Add("WeaponType", *Open(DarkelWeapon()));
	hs.Add("AmmoInterruptedWeapon", *Open(DarkelAmmo())); hs.Add("KillsNeeded", *Open(DarkelKillsNeeded()));
	hs.Add("InterruptedWeapon", *Open(DarkelInterrupted())); hs.Add("bStandardSoundAndMessages", *Open(DarkelStandard()));
	hs.Add("bNeedHeadShot", *Open(DarkelHeadShot())); hs.Add("bProperKillFrenzy", *Open(DarkelProper()));
	hs.Add("Status", *Open(DarkelStatus())); hs.Add("RegisteredKills", *Open(DarkelKills()));
	hs.Add("ModelToKill", *Open(DarkelModel())); hs.Add("ModelToKill2", *Open(DarkelModel2()));
	hs.Add("ModelToKill3", *Open(DarkelModel3())); hs.Add("ModelToKill4", *Open(DarkelModel4()));
	hs.Text("pStartMessage", *Open(DarkelMessage()));
}

static void
StateOfStats(StateHasher &hs)
{
#define S(field) PUTS(CStats, field);
	S(DaysPassed) S(HeadsPopped) S(CommercialPassed) S(IndustrialPassed) S(SuburbanPassed) S(NumberKillFrenziesPassed)
	S(PeopleKilledByOthers) S(HelisDestroyed) S(PedsKilledOfThisType) S(TimesDied) S(TimesArrested) S(KillsSinceLastCheckpoint)
	S(DistanceTravelledInVehicle) S(DistanceTravelledOnFoot) S(CarsExploded) S(PeopleKilledByPlayer) S(ProgressMade)
	S(TotalProgressInGame) S(MaximumJumpDistance) S(MaximumJumpHeight) S(MaximumJumpFlips) S(MaximumJumpSpins) S(BestStuntJump)
	S(NumberOfUniqueJumpsFound) S(TotalNumberOfUniqueJumps) S(PassengersDroppedOffWithTaxi) S(MoneyMadeWithTaxi) S(MissionsGiven)
	S(MissionsPassed) S(LastMissionPassedName) S(TotalLegitimateKills) S(ElBurroTime) S(Record4x4One) S(Record4x4Two) S(Record4x4Three)
	S(Record4x4Mayhem) S(LivesSavedWithAmbulance) S(CriminalsCaught) S(HighestLevelAmbulanceMission) S(FiresExtinguished)
	S(LongestFlightInDodo) S(TimeTakenDefuseMission) S(TotalNumberKillFrenzies) S(TotalNumberMissions) S(RoundsFiredByPlayer)
	S(KgsOfExplosivesUsed) S(InstantHitsFiredByPlayer) S(InstantHitsHitByPlayer) S(BestTimeBombDefusal) S(mmRain) S(CarsCrushed)
	S(FastestTimes) S(HighestScores)
#undef S
}

static void
StateOfZones(StateHasher &hs)
{
	const CZone *first = *Open(ZonesOf()), *current = *Open(PlayersZone());
	hs.Add("m_pPlayersZone", current >= first && current < first + NUMZONES ? (int32)(current - first) : -1);
	PUTS(CTheZones, m_CurrLevel);
	for(int32 i = 0; i < *Open(ZoneCount()); i++){
		hs.Slot(i);
		hs.Add("zoneinfoDay", first[i].zoneinfoDay);
		hs.Add("zoneinfoNight", first[i].zoneinfoNight);
	}
	for(int32 i = 0; i < *Open(ZoneInfoCount()); i++){
		const CZoneInfo &z = (*Open(ZoneInfosOf()))[i];
		hs.Slot(i);
		PUT(z, carDensity); PUT(z, carThreshold); PUT(z, copThreshold); PUT(z, gangThreshold); PUT(z, pedDensity); PUT(z, copDensity);
		PUT(z, gangDensity); PUT(z, pedGroup);
	}
	for(int32 i = 0; i < NUM_GANGS; i++){
		const CGangInfo &g = (*Open(GangsOf()))[i];
		hs.Slot(i);
		PUT(g, m_nVehicleMI); PUT(g, m_nPedModelOverride); PUT(g, m_Weapon1); PUT(g, m_Weapon2);
	}
}

static void
StateOfPopulation(StateHasher &hs)
{
#define S(field) PUTS(CPopulation, field);
	S(ms_bGivePedsWeapons) S(m_AllRandomPedsThisType) S(PedDensityMultiplier) S(ms_nTotalMissionPeds) S(MaxNumberOfPedsInUse)
	S(ms_nNumCivMale) S(ms_nNumCivFemale) S(ms_nNumCop) S(bZoneChangeHasHappened) S(ms_nNumEmergency) S(m_CountDownToPedsAtStart)
	S(ms_nNumGang1) S(ms_nNumGang2) S(ms_nTotalPeds) S(ms_nNumGang3) S(ms_nTotalGangPeds) S(ms_nNumGang4) S(ms_nTotalCivPeds)
	S(ms_nNumGang5) S(ms_nNumDummy) S(ms_nNumGang6) S(ms_nNumGang9) S(ms_nNumGang7) S(ms_nNumGang8)
	S(RegenerationPoint_a) S(RegenerationPoint_b) S(RegenerationFront)
#undef S
#define S(field) PUTS(CCarCtrl, field);
	S(NumLawEnforcerCars) S(NumAmbulancesOnDuty) S(NumFiretrucksOnDuty) S(NumRandomCars) S(NumMissionCars) S(NumParkedCars)
	S(NumPermanentCars) S(bCarsGeneratedAroundCamera) S(CarDensityMultiplier) S(CountDownToCarsAtStart) S(MaxNumberOfCarsInUse)
	S(LastTimeLawEnforcerCreated) S(LastTimeFireTruckCreated) S(LastTimeAmbulanceCreated) S(TotalNumOfCarsOfRating) S(NextCarOfRating)
#undef S
	for(int32 i = 0; i < MAX_CARS_TO_KEEP; i++)
		hs.Ref("apCarsToKeep", apCarsToKeep[i]);
}

// What the trace's columns leave out of a thing that moves
static void
StateOfPhysical(StateHasher &hs, CPhysical *e)
{
	hs.Add("entity flags 1", (uint32)(e->bUsesCollision | e->bCollisionProcessed << 1 | e->bIsStatic << 2 | e->bHasContacted << 3 |
		e->bPedPhysics << 4 | e->bIsStuck << 5 | e->bIsInSafePosition << 6 | e->bUseCollisionRecords << 7 | e->bWasPostponed << 8 |
		e->bExplosionProof << 9 | e->bIsVisible << 10 | e->bHasCollided << 11 | e->bRenderScorched << 12 | e->bHasBlip << 13 |
		e->bIsBIGBuilding << 14 | e->bRenderDamaged << 15));
	hs.Add("entity flags 2", (uint32)(e->bBulletProof | e->bFireProof << 1 | e->bCollisionProof << 2 | e->bMeleeProof << 3 |
		e->bOnlyDamagedByPlayer << 4 | e->bStreamingDontDelete << 5 | e->bZoneCulled << 6 | e->bZoneCulled2 << 7 |
		e->bRemoveFromWorld << 8 | e->bHasHitWall << 9 | e->bImBeingRendered << 10 | e->bTouchingWater << 11 | e->bIsSubway << 12 |
		e->bDrawLast << 13 | e->bNoBrightHeadLights << 14 | e->bDoNotRender << 15 | e->bDistanceFade << 16));
	hs.Add("physical flags", (uint32)(e->bIsHeavy | e->bAffectedByGravity << 1 | e->bInfiniteMass << 2 | e->bIsInWater << 3 |
		e->bHitByTrain << 4 | e->bSkipLineCol << 5));
	PUTP(e, m_randomSeed); PUTP(e, m_audioEntityId); PUTP(e, m_nLastTimeCollided); PUTP(e, m_vecMoveFriction);
	PUTP(e, m_vecTurnFriction); PUTP(e, m_vecMoveSpeedAvg); PUTP(e, m_vecTurnSpeedAvg); PUTP(e, m_fMass); PUTP(e, m_fTurnMass);
	PUTP(e, m_fForceMultiplier); PUTP(e, m_fAirResistance); PUTP(e, m_fElasticity); PUTP(e, m_vecCentreOfMass);
	PUTP(e, m_nStaticFrames); PUTP(e, m_nCollisionRecords); PUTP(e, m_bIsVehicleBeingShifted); PUTP(e, m_fDistanceTravelled);
	PUTP(e, m_fDamageImpulse); PUTP(e, m_vecDamageNormal); PUTP(e, m_nDamagePieceType); PUTP(e, m_nSurfaceTouched); PUTP(e, m_nZoneLevel);
	PUTREF(e, m_pDamageEntity);
	if(!e->IsPed())
		PUTP(e, m_fBuoyancy);
	if(e->IsObject())
		PUTP(e, m_level);
	for(int32 i = 0; i < e->m_nCollisionRecords && i < PHYSICAL_MAX_COLLISIONRECORDS; i++)
		hs.Ref("m_aCollisionRecords", e->m_aCollisionRecords[i]);
}

static void
StateOfCollPoly(StateHasher &hs, const char *name, const CStoredCollPoly &poly)
{
	hs.Add("poly.valid", poly.valid);
	if(poly.valid)
		for(int32 i = 0; i < 3; i++)
			hs.Add(name, (const CVector&)poly.verts[i]);
}

static int32
AccidentIndex(const CAccident *accident)
{
	const CAccident *first = gAccidentManager.*Open(AccidentsOf());
	return accident == nil ? -1 : accident >= first && accident < first + NUM_ACCIDENTS ? (int32)(accident - first) : -2;
}

static uint32
PedFlags(CPed *p, int32 part)
{
	uint32 f = 0;
#define B(flag) f = f << 1 | p->flag;
	if(part == 0){
		B(bIsStanding) B(bWasStanding) B(bIsAttacking) B(bIsPointingGunAt) B(bKeepTryingToLook) B(bIsRestoringLook) B(bIsAimingGun)
		B(bIsRestoringGun) B(bCanPointGunAtTarget) B(bIsTalking) B(bIsInTheAir) B(bIsLanding) B(bIsRunning) B(bHitSomethingLastFrame)
		B(bVehEnterDoorIsBlocked) B(bCanPedEnterSeekedCar) B(bRespondsToThreats) B(bRenderPedInCar) B(bChangedSeat)
		B(bUpdateAnimHeading) B(bBodyPartJustCameOff) B(bIsShooting) B(bFindNewNodeAfterStateRestore) B(bHasACamera)
		B(bGonnaInvestigateEvent) B(bPedIsBleeding) B(bStopAndShoot) B(bIsPedDieAnimPlaying) B(bUsePedNodeSeek)
		B(bObjectiveCompleted) B(bScriptObjectiveCompleted)
	}else if(part == 1){
		B(bKindaStayInSamePlace) B(bBeingChasedByPolice) B(bNotAllowedToDuck) B(bCrouchWhenShooting) B(bIsDucking)
		B(bGetUpAnimStarted) B(bDoBloodyFootprints) B(bFleeAfterExitingCar) B(bWanderPathAfterExitingCar) B(bIsLeader)
		B(bDontDragMeOutCar) B(m_ped_flagF8) B(bWillBeQuickJacked) B(bCancelEnteringCar) B(bObstacleShowedUpDuringKillObjective)
		B(bDuckAndCover) B(bStillOnValidPoly) B(bAllowMedicsToReviveMe) B(bResetWalkAnims) B(bStartWanderPathOnFoot) B(bOnBoat)
		B(bBusJacked) B(bGonnaKillTheCarJacker) B(bFadeOut) B(bKnockedUpIntoAir) B(bHitSteepSlope) B(bCullExtraFarAway)
		B(bClearObjective) B(bTryingToReachDryLand) B(bCollidedWithMyVehicle) B(bRichFromMugging)
	}else{
		B(bChrisCriminal) B(bShakeFist) B(bNoCriticalHits) B(bVehExitWillBeInstant) B(bHasAlreadyBeenRecorded) B(bFallenDown)
		B(bDontAcceptIKLookAts) B(m_ped_flagI80)
	}
#undef B
	return f;
}

static void
StateOfPeds(StateHasher &hs)
{
	CPedPool *pool = CPools::GetPedPool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CPed *p = pool->GetSlot(i);
		if(p == nil)
			continue;
		hs.Slot(i);
		StateOfPhysical(hs, p);
		StateOfCollPoly(hs, "m_collPoly", p->m_collPoly);
		hs.Add("ped flags 1", PedFlags(p, 0)); hs.Add("ped flags 2", PedFlags(p, 1)); hs.Add("ped flags 3", PedFlags(p, 2));
		PUTP(p, m_fCollisionSpeed); PUTP(p, CharCreatedBy); PUTP(p, m_prevObjective); PUTREF(p, m_pedInObjective);
		PUTREF(p, m_carInObjective); PUTP(p, m_nextRoutePointPos); PUTREF(p, m_leader); PUTP(p, m_pedFormation); PUTP(p, m_fearFlags);
		PUTREF(p, m_threatEntity); PUTP(p, m_eventOrThreat); PUTP(p, m_eventType); PUTREF(p, m_pEventEntity); PUTP(p, m_fAngleToEvent);
		hs.Add("m_pWeaponModel", p->m_pWeaponModel != nil); hs.Add("m_pVehicleAnim", p->m_pVehicleAnim != nil);
		PUTP(p, m_vecAnimMoveDelta); PUTP(p, m_vecOffsetSeek);
		const CPedIK &ik = p->m_pedIK;
		hs.Add("m_pedIK.m_headOrient", ik.m_headOrient.yaw); hs.Add("m_pedIK.m_headOrient", ik.m_headOrient.pitch);
		hs.Add("m_pedIK.m_torsoOrient", ik.m_torsoOrient.yaw); hs.Add("m_pedIK.m_torsoOrient", ik.m_torsoOrient.pitch);
		hs.Add("m_pedIK.m_upperArmOrient", ik.m_upperArmOrient.yaw); hs.Add("m_pedIK.m_upperArmOrient", ik.m_upperArmOrient.pitch);
		hs.Add("m_pedIK.m_lowerArmOrient", ik.m_lowerArmOrient.yaw); hs.Add("m_pedIK.m_lowerArmOrient", ik.m_lowerArmOrient.pitch);
		hs.Add("m_pedIK.m_flags", ik.m_flags);
		PUTP(p, m_actionX); PUTP(p, m_actionY); PUTP(p, m_nPedStateTimer); PUTP(p, m_nLastPedState); PUTP(p, m_nStoredMoveState);
		PUTP(p, m_nPrevMoveState); PUTP(p, m_nWaitState); PUTP(p, m_nWaitTimer); PUTP(p, m_nPathNodes); PUTP(p, m_nCurPathNode); PUTP(p, m_nPathDir);
		for(int32 j = 0; j < p->m_nPathNodes && j < 10; j++)
			hs.Add("m_stPathNodeStates", p->m_stPathNodeStates[j]);
		PUTREF(p, m_pLastPathNode); PUTREF(p, m_pNextPathNode);
		PUTP(p, m_routeLastPoint); PUTP(p, m_routeStartPoint); PUTP(p, m_routePointsPassed); PUTP(p, m_routeType); PUTP(p, m_routePointsBeingPassed);
		PUTP(p, m_moved); PUTP(p, m_headingRate); PUTP(p, m_vehDoor); PUTP(p, m_walkAroundType); PUTREF(p, m_pCurrentPhysSurface);
		PUTP(p, m_vecOffsetFromPhysSurface); PUTREF(p, m_pCurSurface); PUTP(p, m_distanceToCountSeekDone); PUTP(p, bRunningToPhone);
		PUTP(p, m_phoneId);
		PUTP(p, m_phoneTalkTimer); hs.Add("m_lastAccident", AccidentIndex(p->m_lastAccident)); PUTP(p, m_nPedType);
		hs.Add("m_pedStats", p->m_pedStats ? (int32)p->m_pedStats->m_type : -1);
		PUTP(p, m_fleeFromPosX); PUTP(p, m_fleeFromPosY); PUTREF(p, m_fleeFrom); PUTP(p, m_fleeTimer); PUTREF(p, m_collidingEntityWhileFleeing);
		PUTP(p, m_collidingThingTimer); PUTREF(p, m_pCollidingEntity);
		for(int32 w = 0; w < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; w++){
			const CWeapon &weapon = p->m_weapons[w];
			hs.Add("m_weapons.m_eWeaponType", weapon.m_eWeaponType); hs.Add("m_weapons.m_eWeaponState", weapon.m_eWeaponState);
			hs.Add("m_weapons.m_nAmmoInClip", weapon.m_nAmmoInClip); hs.Add("m_weapons.m_nAmmoTotal", weapon.m_nAmmoTotal);
			hs.Add("m_weapons.m_nTimer", weapon.m_nTimer); hs.Add("m_weapons.m_bAddRotOffset", weapon.m_bAddRotOffset);
		}
		PUTP(p, m_storedWeapon); PUTP(p, m_currentWeapon); PUTP(p, m_maxWeaponTypeAllowed); PUTP(p, m_wepSkills); PUTP(p, m_wepAccuracy);
		PUTREF(p, m_pPointGunAt); PUTP(p, m_vecHitLastPos); PUTP(p, m_curFightMove); PUTP(p, m_fightButtonPressure); PUTP(p, m_fightState);
		PUTP(p, m_takeAStepAfterAttack); PUTREF(p, m_pFire); PUTP(p, m_wepModelID); PUTP(p, m_leaveCarTimer); PUTP(p, m_getUpTimer);
		PUTP(p, m_lookTimer); PUTP(p, m_chatTimer); PUTP(p, m_attackTimer); PUTP(p, m_shootTimer); PUTP(p, m_carJackTimer);
		PUTP(p, m_objectiveTimer); PUTP(p, m_duckTimer); PUTP(p, m_duckAndCoverTimer); PUTP(p, m_bloodyFootprintCountOrDeathTime);
		PUTP(p, m_panicCounter); PUTP(p, m_deadBleeding); PUTP(p, m_bodyPartBleeding); PUTP(p, m_numNearPeds);
		for(int32 j = 0; j < p->m_numNearPeds && j < 10; j++)
			hs.Ref("m_nearPeds", p->m_nearPeds[j]);
		PUTP(p, m_lastWepDam); PUTP(p, m_lastSoundStart); PUTP(p, m_soundStart); PUTP(p, m_lastQueuedSound); PUTP(p, m_queuedSound);
		PUTP(p, m_vecSeekPosEx); PUTP(p, m_distanceToCountSeekDoneEx);

		if(p->IsPlayer()){
			CPlayerPed *q = (CPlayerPed*)p;
			PUTREF(q, m_pArrestingCop); PUTP(q, m_fMoveSpeed); PUTP(q, m_fCurrentStamina); PUTP(q, m_fMaxStamina); PUTP(q, m_fStaminaProgress);
			PUTP(q, m_nSelectedWepSlot); PUTP(q, m_bSpeedTimerFlag); PUTP(q, m_nEvadeAmount); PUTP(q, m_nSpeedTimer); PUTP(q, m_nHitAnimDelayTimer);
			PUTP(q, m_fAttackButtonCounter); PUTP(q, m_bHaveTargetSelected); PUTREF(q, m_pEvadingFrom); PUTP(q, m_nTargettableObjects);
			PUTP(q, m_bAdrenalineActive); PUTP(q, m_bHasLockOnTarget); PUTP(q, m_nAdrenalineTime); PUTP(q, m_bCanBeDamaged); PUTP(q, m_vecSafePos);
			for(int32 j = 0; j < 6; j++)
				hs.Ref("m_pPedAtSafePos", q->m_pPedAtSafePos[j]);
			PUTP(q, m_fWalkAngle); PUTP(q, m_fFPSMoveHeading);
		}else if(p->m_nPedType == PEDTYPE_COP){
			CCopPed *q = (CCopPed*)p;
			PUTP(q, m_nRoadblockNode); PUTP(q, m_fDistanceToTarget); PUTP(q, m_bIsInPursuit); PUTP(q, m_bIsDisabledCop); PUTP(q, m_bBeatingSuspect);
			PUTP(q, m_bStopAndShootDisabledZone); PUTP(q, m_bZoneDisabled); PUTP(q, m_nCopType);
		}else if(p->m_nPedType == PEDTYPE_EMERGENCY || p->m_nPedType == PEDTYPE_FIREMAN){
			CEmergencyPed *q = (CEmergencyPed*)p;
			PUTREF(q, m_pRevivedPed); PUTP(q, m_nEmergencyPedState); hs.Add("m_pAttendedAccident", AccidentIndex(q->m_pAttendedAccident));
			PUTREF(q, m_pAttendedFire); PUTP(q, m_bStartedToCPR);
		}
	}
}

static void
StateOfWanted(StateHasher &hs, const CWanted &w)
{
	PUT(w, m_nLastUpdateTime); PUT(w, m_nLastWantedLevelChange); PUT(w, m_fCrimeSensitivity); PUT(w, m_CurrentCops); PUT(w, m_MaxCops);
	PUT(w, m_MaximumLawEnforcerVehicles); PUT(w, m_CopsBeatingSuspect); PUT(w, m_RoadblockDensity);
	hs.Add("wanted flags", (uint32)(w.m_bIgnoredByCops | w.m_bIgnoredByEveryone << 1 | w.m_bSwatRequired << 2 | w.m_bFbiRequired << 3 |
		w.m_bArmyRequired << 4));
	for(int32 i = 0; i < 16; i++){
		const CCrimeBeingQd &c = w.m_aCrimes[i];
		if(c.m_nType == CRIME_NONE)
			continue;
		hs.Slot(i);
		hs.Add("m_aCrimes.m_nType", c.m_nType); hs.Id("m_aCrimes.m_nId", (uint32)c.m_nId); hs.Add("m_aCrimes.m_nTime", c.m_nTime);
		hs.Add("m_aCrimes.m_vecPosn", c.m_vecPosn); hs.Add("m_aCrimes.m_bReported", c.m_bReported);
		hs.Add("m_aCrimes.m_bPoliceDoesntCare", c.m_bPoliceDoesntCare);
	}
	for(int32 i = 0; i < 10; i++)
		hs.Ref("m_pCops", w.m_pCops[i]);
}

static void
StateOfPolice(StateHasher &hs)
{
	PUTS(CWanted, MaximumWantedLevel); PUTS(CWanted, nMaximumWantedLevel);
	CPlayerPed *player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	if(player && player->m_pWanted)
		StateOfWanted(hs, *player->m_pWanted);
}

static void
StateOfDoor(StateHasher &hs, const CDoor &d)
{
	hs.Add("Doors.m_fMaxAngle", d.m_fMaxAngle); hs.Add("Doors.m_fMinAngle", d.m_fMinAngle); hs.Add("Doors.m_nDirn", d.m_nDirn);
	hs.Add("Doors.m_nAxis", d.m_nAxis); hs.Add("Doors.m_nDoorState", d.m_nDoorState); hs.Add("Doors.m_fPrevAngle", d.m_fPrevAngle);
	hs.Add("Doors.m_fAngVel", d.m_fAngVel); hs.Add("Doors.m_vecSpeed", d.m_vecSpeed);
}

static void
StateOfCar(StateHasher &hs, CAutomobile *c)
{
	const CDamageManager &d = c->Damage;
	hs.Add("Damage.m_fWheelDamageEffect", d.m_fWheelDamageEffect); hs.Add("Damage.m_engineStatus", d.m_engineStatus);
	hs.Add("Damage.m_wheelStatus", d.m_wheelStatus); hs.Add("Damage.m_doorStatus", d.m_doorStatus);
	hs.Add("Damage.m_lightStatus", d.m_lightStatus); hs.Add("Damage.m_panelStatus", d.m_panelStatus);
	for(int32 i = 0; i < 6; i++)
		StateOfDoor(hs, c->Doors[i]);
	PUTP(c, m_aSuspensionSpringRatioPrev); PUTP(c, m_aWheelTimer); PUTP(c, m_aWheelSkidmarkMuddy); PUTP(c, m_aWheelSkidmarkBloody);
	PUTP(c, m_aWheelPosition);
	hs.Add("car kind", (uint32)(c->bIsVan | c->bIsBus << 1 | c->bIsBig << 2 | c->bLowVehicle << 3));
	hs.Add("car flags", (uint32)(c->m_bombType | c->bTaxiLight << 3 | c->bDriverLastFrame << 4 | c->bFixedColour << 5 |
		c->bBigWheels << 6 | c->bWaterTight << 7 | c->bNotDamagedUpsideDown << 8 | c->bMoreResistantToDamage << 9));
	PUTREF(c, m_pBombRigger); PUTP(c, m_hydraulicState); PUTP(c, m_nBusDoorTimerEnd); PUTP(c, m_nBusDoorTimerStart);
	PUTP(c, m_aSuspensionSpringLength); PUTP(c, m_aSuspensionLineLength); PUTP(c, m_fHeightAboveRoad); PUTP(c, m_fTraction);
	PUTP(c, m_fVelocityChangeForAudio); PUTP(c, m_randomValues); PUTP(c, m_fFireBlowUpTimer);
	for(int32 i = 0; i < 4; i++)
		hs.Ref("m_aGroundPhysical", c->m_aGroundPhysical[i]);
	PUTP(c, m_aGroundOffset); PUTREF(c, m_pSetOnFireEntity); PUTP(c, m_weaponDoorTimerLeft); PUTP(c, m_weaponDoorTimerRight);
	PUTP(c, m_fCarGunLR); PUTP(c, m_fCarGunUD); PUTP(c, m_fPropellerRotation); PUTP(c, m_nWheelsOnGround); PUTP(c, m_nDriveWheelsOnGround);
	PUTP(c, m_nDriveWheelsOnGroundPrev); PUTP(c, m_fGasPedalAudio); PUTP(c, m_aWheelState);
}

static void
StateOfBoat(StateHasher &hs, CBoat *b)
{
	PUTP(b, m_fThrustZ); PUTP(b, m_fThrustY); PUTP(b, m_vecMoveRes); PUTP(b, m_vecTurnRes); PUTP(b, m_fMovingRotation);
	hs.Add("boat flags", (uint32)(b->bBoatInWater | b->bPropellerInWater << 1)); PUTP(b, m_bIsAnchored); PUTP(b, m_fOrientation);
	PUTP(b, m_fDamage); PUTREF(b, m_pSetOnFireEntity); PUTP(b, m_fAccelerate); PUTP(b, m_fBrake); PUTP(b, m_fSteeringLeftRight);
	PUTP(b, m_nPadID); PUTP(b, m_fVolumeUnderWater); PUTP(b, m_vecBuoyancePoint); PUTP(b, m_fPrevVolumeUnderWater);
	PUTP(b, m_nDeltaVolumeUnderWater); PUTP(b, m_nNumWakePoints);
	for(int32 i = 0; i < b->m_nNumWakePoints && i < 32; i++){
		hs.Add("m_avec2dWakePoints", b->m_avec2dWakePoints[i]);
		hs.Add("m_afWakePointLifeTime", b->m_afWakePointLifeTime[i]);
	}
}

static void
StateOfVehicles(StateHasher &hs)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *v = pool->GetSlot(i);
		if(v == nil)
			continue;
		hs.Slot(i);
		StateOfPhysical(hs, v);
		const CAutoPilot &a = v->AutoPilot;
		PUT(a, m_nTimeEnteredCurve); PUT(a, m_nTimeToSpendOnCurrentCurve); PUT(a, m_nCurrentPathNodeInfo); PUT(a, m_nNextPathNodeInfo);
		PUT(a, m_nPreviousPathNodeInfo); PUT(a, m_nAntiReverseTimer); PUT(a, m_nTimeToStartMission); PUT(a, m_nPreviousDirection);
		PUT(a, m_nCurrentDirection); PUT(a, m_nNextDirection); PUT(a, m_nTempAction); PUT(a, m_nTimeTempAction);
		hs.Add("AutoPilot flags", (uint32)(a.m_bSlowedDownBecauseOfCars | a.m_bSlowedDownBecauseOfPeds << 1 | a.m_bStayInCurrentLevel << 2 |
			a.m_bStayInFastLane << 3 | a.m_bIgnorePathfinding << 4));
		PUT(a, m_vecDestinationCoors); PUT(a, m_nPathFindNodesCount); hs.Ref("m_pTargetCar", a.m_pTargetCar);
		for(int32 j = 0; j < a.m_nPathFindNodesCount && j < NUM_PATH_NODES_IN_AUTOPILOT; j++)
			hs.Ref("m_aPathFindNodesInfo", a.m_aPathFindNodesInfo[j]);
		PUTP(v, m_currentColour1); PUTP(v, m_currentColour2); PUTP(v, m_aExtras); PUTP(v, m_nAlarmState);
		PUTREF(v, pDriver); PUTP(v, m_nNumPassengers); PUTP(v, m_nNumGettingIn); PUTP(v, m_nGettingInFlags); PUTP(v, m_nGettingOutFlags);
		PUTP(v, m_nNumMaxPassengers);
		for(int32 j = 0; j < 8; j++)
			hs.Ref("pPassengers", v->pPassengers[j]);
		PUTREF(v, m_pCurGroundEntity); PUTREF(v, m_pCarFire); PUTP(v, VehicleCreatedBy);
		hs.Add("vehicle flags", (uint32)(v->bIsLawEnforcer | v->bIsAmbulanceOnDuty << 1 | v->bIsFireTruckOnDuty << 2 | v->bIsLocked << 3 |
			v->bEngineOn << 4 | v->bIsHandbrakeOn << 5 | v->bLightsOn << 6 | v->bFreebies << 7 | v->bComedyControls << 12 | v->bWarnedPeds << 13 | v->bCraneMessageDone << 14 |
			v->bExtendedRange << 15 | v->bTakeLessDamage << 16 | v->bIsDamaged << 17 | v->bHasBeenOwnedByPlayer << 18 | v->bFadeOut << 19 |
			v->bIsBeingCarJacked << 20 | v->bCreateRoadBlockPeds << 21 | v->bCanBeDamaged << 22 | v->bUsingSpecialColModel << 23 |
			v->bOccupantsHaveBeenGenerated << 24 | v->bGunSwitchedOff << 25 | v->bVehicleColProcessed << 26 | v->bIsCarParkVehicle << 27 |
			v->bHasAlreadyBeenRecorded << 28));
		PUTP(v, m_numPedsUseItAsCover); PUTP(v, m_nAmmoInClip); PUTP(v, m_nPacManPickupsCarried); PUTP(v, m_nRoadblockType);
		PUTP(v, m_nRoadblockNode); PUTP(v, m_fChangeGearTime); PUTP(v, m_nGunFiringTime); PUTP(v, m_nTimeOfDeath); PUTP(v, m_nTimeBlocked);
		PUTP(v, m_nBombTimer); PUTREF(v, m_pBlowUpEntity); PUTP(v, m_fMapObjectHeightAhead); PUTP(v, m_fMapObjectHeightBehind);
		PUTP(v, m_nDoorLock); PUTP(v, m_nLastWeaponDamage); PUTP(v, m_nRadioStation); PUTP(v, m_bRainAudioCounter); PUTP(v, m_bRainSamplesCounter);
		PUTP(v, m_nCarHornTimer); PUTP(v, m_nCarHornPattern); PUTP(v, m_bSirenOrAlarm); PUTP(v, m_comedyControlState); PUTP(v, m_fSteerInput);
		PUTP(v, m_vehType);
		StateOfCollPoly(hs, "m_aCollPolys", v->m_aCollPolys[0]);
		StateOfCollPoly(hs, "m_aCollPolys", v->m_aCollPolys[1]);
		if(v->IsCar())
			StateOfCar(hs, (CAutomobile*)v);
		else if(v->IsBoat())
			StateOfBoat(hs, (CBoat*)v);
		else if(v->IsHeli()){
			CHeli *q = (CHeli*)v;
			PUTP(q, m_heliStatus); PUTP(q, m_fSearchLightX); PUTP(q, m_fSearchLightY); PUTP(q, m_nExplosionTimer); PUTP(q, m_fRotation);
			PUTP(q, m_fAngularSpeed); PUTP(q, m_fTargetZ); PUTP(q, m_fSearchLightIntensity); PUTP(q, m_nHeliId); PUTP(q, m_heliType);
			PUTP(q, m_pathState); PUTP(q, m_aSearchLightHistoryX); PUTP(q, m_aSearchLightHistoryY); PUTP(q, m_nSearchLightTimer);
			PUTP(q, m_nShootTimer); PUTP(q, m_nLastShotTime); PUTP(q, m_nBulletDamage); PUTP(q, m_fRotorRotation); PUTP(q, m_fHeliDustZ);
			PUTP(q, m_nPoliceShoutTimer); PUTP(q, m_fTargetOffset); PUTP(q, m_bTestRight);
		}else if(v->IsPlane()){
			CPlane *q = (CPlane*)v;
			PUTP(q, m_nPlaneId); PUTP(q, m_isFarAway); PUTP(q, m_nCurPathNode); PUTP(q, m_fSpeed); PUTP(q, m_nFrameWhenHit); PUTP(q, m_bHasBeenHit);
			PUTP(q, m_bIsDrugRunCesna); PUTP(q, m_bIsDropOffCesna);
		}else if(v->IsTrain()){
			CTrain *q = (CTrain*)v;
			PUTP(q, m_fWagonPosition); PUTP(q, m_nWagonId); PUTP(q, m_isFarAway); PUTP(q, m_nCurTrackNode); PUTP(q, m_nWagonGroup); PUTP(q, m_fSpeed);
			PUTP(q, m_bProcessDoor); PUTP(q, m_bTrainStopping); PUTP(q, m_bIsFirstWagon); PUTP(q, m_bIsLastWagon); PUTP(q, m_nTrackId);
			PUTP(q, m_nDoorTimer); PUTP(q, m_nDoorState);
			for(int32 j = 0; j < 2; j++){
				const CTrainDoor &d = q->Doors[j];
				hs.Add("train door", d.m_fClosedPosn); hs.Add("train door", d.m_fOpenPosn); hs.Add("train door", d.m_nDirn);
				hs.Add("train door", d.m_nDoorState); hs.Add("train door", d.m_nAxis); hs.Add("train door", d.m_fPosn);
				hs.Add("train door", d.m_fPrevPosn);
			}
		}
	}
}

static void
StateOfObjects(StateHasher &hs)
{
	PUTS(CObject, nNoTempObjects);
	CObjectPool *pool = CPools::GetObjectPool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CObject *o = pool->GetSlot(i);
		if(o == nil)
			continue;
		hs.Slot(i);
		StateOfPhysical(hs, o);
		PUTP(o, m_objectMatrix); PUTP(o, m_fUprootLimit); PUTP(o, ObjectCreatedBy);
		hs.Add("object flags", (uint32)((o->bIsPickup & 1) | (o->bPickupObjWithMessage & 1) << 1 | (o->bOutOfStock & 1) << 2 |
			(o->bGlassCracked & 1) << 3 | (o->bGlassBroken & 1) << 4 | (o->bHasBeenDamaged & 1) << 5 | (o->bUseVehicleColours & 1) << 6));
		PUTP(o, m_nBonusValue); PUTP(o, m_fCollisionDamageMultiplier); PUTP(o, m_nCollisionDamageEffect);
		PUTP(o, m_nSpecialCollisionResponseCases); PUTP(o, m_bCameraToAvoidThisObject); PUTP(o, m_nEndOfLifeTime); PUTP(o, m_nRefModelIndex);
		PUTREF(o, m_pCurSurface); PUTREF(o, m_pCollidingEntity); PUTP(o, m_colour1); PUTP(o, m_colour2);
	}
}

template<class Pool> static void
StateOfFixed(StateHasher &hs, Pool *pool, int32 from)
{
	uint64 bits = 0;
	for(int32 i = 0; i < pool->GetSize(); i++){
		CEntity *e = pool->GetSlot(i);
		bits = bits << 16 | (e ? (uint16)(e->GetModelIndex() << 4 | e->bUsesCollision << 3 | e->bIsVisible << 2 | e->bRenderDamaged << 1 | 1) : 0);
		if(i % 4 == 3 || i == pool->GetSize() - 1){
			hs.slot = from + i;
			hs.Add("model,bUsesCollision,bIsVisible,bRenderDamaged", bits);
			bits = 0;
		}
	}
}

static void
StateOfBuildings(StateHasher &hs)
{
	StateOfFixed(hs, CPools::GetBuildingPool(), 0);
	StateOfFixed(hs, CPools::GetTreadablePool(), 10000);
	StateOfFixed(hs, CPools::GetDummyPool(), 20000);
}

static void
StateOfWeather(StateHasher &hs)
{
#define S(field) PUTS(CWeather, field);
	S(WeatherTypeInList) S(ForcedWeatherType) S(LightningFlash) S(LightningBurst) S(LightningStart) S(LightningFlashLastChange)
	S(WhenToPlayLightningSound) S(LightningDuration) S(Foggyness) S(CloudCoverage) S(Rain) S(WetRoads) S(Rainbow) S(bScriptsForceRain)
	S(Stored_StateStored) S(Stored_InterpolationValue) S(Stored_OldWeatherType) S(Stored_NewWeatherType) S(Stored_Rain)
#undef S
	for(int32 i = 0; i < NUM_RAIN_STREAKS; i++){
		const tRainStreak &s = Streaks[i];
		if(s.timer == 0)
			continue;
		hs.Slot(i);
		PUT(s, position); PUT(s, direction); PUT(s, timer);
	}
	PUTS(CClock, ms_Stored_nGameClockHours); PUTS(CClock, ms_Stored_nGameClockMinutes); PUTS(CClock, ms_Stored_nGameClockSeconds);
	PUTS(CClock, ms_nMillisecondsPerGameMinute); PUTS(CClock, ms_nLastClockTick); PUTS(CClock, ms_bClockHasBeenStored);
}

static void
StateOfColours(StateHasher &hs)
{
#define S(get) hs.Add(#get, CTimeCycle::Get##get());
	S(AmbientRed) S(AmbientGreen) S(AmbientBlue) S(DirectionalRed) S(DirectionalGreen) S(DirectionalBlue) S(SkyTopRed) S(SkyTopGreen)
	S(SkyTopBlue) S(SkyBottomRed) S(SkyBottomGreen) S(SkyBottomBlue) S(SunCoreRed) S(SunCoreGreen) S(SunCoreBlue) S(SunCoronaRed)
	S(SunCoronaGreen) S(SunCoronaBlue) S(SunSize) S(SpriteBrightness) S(SpriteSize) S(ShadowStrength) S(LightShadowStrength)
	S(LightOnGroundBrightness) S(FarClip) S(FogStart) S(LowCloudsRed) S(LowCloudsGreen) S(LowCloudsBlue) S(FluffyCloudsTopRed)
	S(FluffyCloudsTopGreen) S(FluffyCloudsTopBlue) S(FluffyCloudsBottomRed) S(FluffyCloudsBottomGreen) S(FluffyCloudsBottomBlue)
	S(FogRed) S(FogGreen) S(FogBlue) S(FogReduction) S(SunDirection) S(ShadowFrontX) S(ShadowFrontY) S(ShadowSideX) S(ShadowSideY)
	S(ShadowDisplacementX) S(ShadowDisplacementY)
#undef S
}

static void
StateOfPlayer(StateHasher &hs)
{
	const CPlayerInfo &p = CWorld::Players[CWorld::PlayerInFocus];
	hs.Ref("m_pPed", p.m_pPed); hs.Ref("m_pRemoteVehicle", p.m_pRemoteVehicle); hs.Ref("m_pVehicleEx", p.m_pVehicleEx);
	hs.Ref("m_pHooker", p.m_pHooker);
	PUT(p, m_nVisibleMoney); PUT(p, m_nCollectedPackages); PUT(p, m_nTotalPackages); PUT(p, m_nLastBumpPlayerCarTimer); PUT(p, m_nUnusedTaxiTimer);
	PUT(p, m_bUnusedTaxiThing); PUT(p, m_nNextSexFrequencyUpdateTime); PUT(p, m_nNextSexMoneyUpdateTime); PUT(p, m_nSexFrequency);
	PUT(p, m_WBState); PUT(p, m_nWBTime); PUT(p, m_bInRemoteMode); PUT(p, m_nTimeLostRemoteCar); PUT(p, m_nTimeLastHealthLoss);
	PUT(p, m_nTimeLastArmourLoss); PUT(p, m_nTimeTankShotGun); PUT(p, m_nUpsideDownCounter); PUT(p, m_nTrafficMultiplier); PUT(p, m_fRoadDensity);
	PUT(p, m_nPreviousTimeRewardedForExplosion); PUT(p, m_nExplosionsSinceLastReward); PUT(p, m_bInfiniteSprint); PUT(p, m_bFastReload);
	PUT(p, m_bGetOutOfJailFree); PUT(p, m_bGetOutOfHospitalFree);
#define S(field) PUTS(CRestart, field);
	S(OverrideHospitalLevel) S(OverridePoliceStationLevel) S(bFadeInAfterNextArrest) S(bFadeInAfterNextDeath) S(bOverrideRestart)
	S(OverridePosition) S(OverrideHeading) S(HospitalRestartPoints) S(HospitalRestartHeadings) S(NumberOfHospitalRestarts)
	S(PoliceRestartPoints) S(PoliceRestartHeadings) S(NumberOfPoliceRestarts)
#undef S
}

static void
StateOfMessage(StateHasher &hs, const tMessage &m)
{
	hs.Text("m_pText", m.m_pText);
	if(m.m_pText == nil)
		return;
	PUT(m, m_nFlag); PUT(m, m_nTime); PUT(m, m_nStartTime); PUT(m, m_nNumber);
	hs.Text("m_pString", m.m_pString);
}

static void
StateOfMessages(StateHasher &hs)
{
	for(int32 i = 0; i < NUMBRIEFMESSAGES; i++){
		hs.Slot(i);
		StateOfMessage(hs, CMessages::BriefMessages[i]);
	}
	for(int32 i = 0; i < NUMBIGMESSAGES; i++)
		for(int32 j = 0; j < 4; j++){
			hs.Slot(100 + i*10 + j);
			StateOfMessage(hs, CMessages::BIGMessages[i].m_Stack[j]);
		}
	for(int32 i = 0; i < NUMPREVIOUSBRIEFS; i++){
		const tPreviousBrief &b = CMessages::PreviousBriefs[i];
		hs.Slot(200 + i);
		hs.Text("brief.m_pText", b.m_pText);
		if(b.m_pText){
			hs.Add("brief.m_nNumber", b.m_nNumber);
			hs.Text("brief.m_pString", b.m_pString);
		}
	}
}

static void
StateOfCamera(StateHasher &hs)
{
	const CCamera &c = TheCamera;
#define S(field) PUT(c, field);
	S(m_bCamDirectlyBehind) S(m_bCamDirectlyInFront) S(m_bCameraJustRestored) S(m_bcutsceneFinished) S(m_bCullZoneChecksOn)
	S(m_bFirstPersonBeingUsed) S(m_bIdleOn) S(m_bInATunnelAndABigVehicle) S(m_bPlayerIsInGarage) S(m_bJustCameOutOfGarage)
	S(m_bJust_Switched) S(m_bLookingAtPlayer) S(m_bLookingAtVector) S(m_bMoveCamToAvoidGeom) S(m_bObbeCinematicPedCamOn)
	S(m_bObbeCinematicCarCamOn) S(m_bRestoreByJumpCut) S(m_bUseNearClipScript) S(m_bStartInterScript) S(m_bStartingSpline)
	S(m_bTargetJustBeenOnTrain) S(m_bTargetJustCameOffTrain) S(m_bUseTransitionBeta) S(m_bUseScriptZoomValuePed)
	S(m_bUseScriptZoomValueCar) S(m_bWaitForInterpolToFinish) S(m_bItsOkToLookJustAtThePlayer) S(m_bWantsToSwitchWidescreenOff)
	S(m_WideScreenOn) S(m_1rstPersonRunCloseToAWall) S(m_uiCamShakeStart) S(m_uiTransitionState) S(m_uiTimeTransitionStart)
	S(m_uiTransitionDuration) S(m_BlurType) S(m_motionBlur) S(WhoIsInControlOfTheCamera) S(CarZoomIndicator) S(CarZoomValue)
	S(CarZoomValueSmooth) S(LODDistMultiplier) S(GenerationDistMultiplier) S(m_fCamShakeForce) S(m_fCarZoomValueScript) S(m_fPedZoomValue)
	S(m_fPedZoomValueScript) S(m_fPedZoomValueSmooth) S(PedZoomIndicator) S(m_ScreenReductionPercentage) S(m_bFading) S(m_fFLOATingFade)
	S(m_iFadingDirection) S(m_iModeToGoTo) S(m_iTypeOfSwitch) S(m_vecFixedModeSource) S(m_vecFixedModeVector) S(m_vecGameCamPos)
#undef S
	hs.Ref("pTargetEntity", c.pTargetEntity);
	hs.Add("m_PlayerMode.Mode", c.m_PlayerMode.Mode); hs.Add("m_PlayerMode.Duration", c.m_PlayerMode.Duration);
	hs.Add("PlayerWeaponMode.Mode", c.PlayerWeaponMode.Mode); hs.Add("PlayerWeaponMode.Duration", c.PlayerWeaponMode.Duration);
	for(int32 i = 0; i < 3; i++){
		const CCam &cam = c.Cams[i];
		hs.Slot(i);
		PUT(cam, Mode); PUT(cam, DirectionWasLooking); PUT(cam, LookingBehind); PUT(cam, LookingLeft); PUT(cam, LookingRight);
		PUT(cam, ResetStatics); PUT(cam, m_bCollisionChecksOn); PUT(cam, m_cvecCamFixedModeVector); PUT(cam, m_cvecCamFixedModeSource);
		hs.Ref("CamTargetEntity", cam.CamTargetEntity);
	}
}

static void
StateOfBlips(StateHasher &hs)
{
	for(int32 i = 0; i < NUMRADARBLIPS; i++){
		const sRadarTrace &b = CRadar::ms_RadarTrace[i];
		if(!b.m_bInUse)
			continue;
		hs.Slot(i);
		PUT(b, m_nColor); PUT(b, m_eBlipType); PUT(b, m_nEntityHandle); PUT(b, m_vec2DPos); PUT(b, m_vecPos); PUT(b, m_BlipIndex); PUT(b, m_bDim);
		PUT(b, m_Radius); PUT(b, m_wScale); PUT(b, m_eBlipDisplay); PUT(b, m_eRadarSprite);
	}
}

static void
StateOfEvents(StateHasher &hs)
{
	hs.Add("ms_nFirstFreeSlotIndex", *Open(FirstFreeEvent()));
	for(int32 i = 0; i < NUMEVENTS; i++){
		const CEvent &e = gaEvent[i];
		if(e.type == EVENT_NULL)
			continue;
		hs.Slot(i);
		PUT(e, type); PUT(e, entityType); PUT(e, entityRef); PUT(e, posn); PUT(e, timeout); PUT(e, state);
		hs.Ref("criminal", e.criminal);
	}
	const CAccident *accidents = gAccidentManager.*Open(AccidentsOf());
	for(int32 i = 0; i < NUM_ACCIDENTS; i++){
		const CAccident &a = accidents[i];
		if(a.m_pVictim == nil)
			continue;
		hs.Slot(100 + i);
		hs.Ref("m_pVictim", a.m_pVictim); PUT(a, m_nMedicsAttending); PUT(a, m_nMedicsPerformingCPR);
	}
}

static void (*const gStateOf[NUM_STATE_KINDS])(StateHasher &hs) = {
	StateOfShadows, StateOfSkidmarks, StateOfParticles, StateOfRubbish, StateOfGlass, StateOfCoronas, StateOfLights, StateOfMarkers,
	StateOfPickups, StateOfProjectiles, StateOfShots, StateOfFires, StateOfExplosions, StateOfEffects,
	StateOfGarages, StateOfCranes, StateOfCarGens, StateOfPhones, StateOfRoads, StateOfDarkel, StateOfStats, StateOfZones, StateOfPopulation,
	StateOfPeds, StateOfPolice, StateOfVehicles, StateOfObjects, StateOfBuildings, StateOfWeather, StateOfColours, StateOfPlayer,
	StateOfMessages, StateOfCamera, StateOfBlips, StateOfEvents
};

// "commands": use it with "freeroam". As "opcodes", but other commands: those for the health, the eyes, the orders and
// the looks of people, for cars, garages, phones, texts and frenzies. After each one all that a command may change goes
// into the hash. A line without a command prepares something: "look" makes people look at something, "touch" lets them
// touch the object, "random L5" gives a car back to the traffic, "crane" writes down where a crane is, "phone" where a free phone is, "nasty" makes the game show
// blood until the round ends, and "play" goes on after a failed mission. "=8" stands before what happens only in round 8.
enum { COMMANDS_A_FRAME = 8, NO_COMMAND = -1 };
static const struct { int32 command; const char *args; } aMoreCalls[] = {
	{ COMMAND_GET_PLAYER_CHAR, "P >L4" },
	{ COMMAND_SET_PLAYER_HEALTH, "P 77" },
	{ COMMAND_GET_PLAYER_HEALTH, "P >L4" },
	{ COMMAND_SET_CHAR_HEALTH, "p 55" },
	{ COMMAND_GET_CHAR_HEALTH, "p >L4" },
	{ COMMAND_SET_CAR_HEALTH, "v 650" },
	{ COMMAND_GET_CAR_HEALTH, "v >L4" },
	{ COMMAND_TURN_CHAR_TO_FACE_CHAR, "p q" },
	{ COMMAND_TURN_CHAR_TO_FACE_CHAR, "q p" },
	{ COMMAND_TURN_CHAR_TO_FACE_PLAYER, "q P" },
	{ COMMAND_TURN_CHAR_TO_FACE_PLAYER, "p P" },
	{ COMMAND_TURN_PLAYER_TO_FACE_CHAR, "P q" },
	{ COMMAND_TURN_PLAYER_TO_FACE_CHAR, "P p" },
	{ COMMAND_CHAR_LOOK_AT_CHAR_ALWAYS, "p q" },
	{ COMMAND_CHAR_LOOK_AT_PLAYER_ALWAYS, "q P" },
	{ COMMAND_PLAYER_LOOK_AT_CHAR_ALWAYS, "P q" },
	{ NO_COMMAND, "/2 look" },
	{ COMMAND_STOP_CHAR_LOOKING, "p" },
	{ COMMAND_STOP_CHAR_LOOKING, "q" },
	{ COMMAND_STOP_PLAYER_LOOKING, "P" },
	{ NO_COMMAND, "look" },
	{ COMMAND_STOP_CHAR_LOOKING, "p" },
	{ COMMAND_STOP_CHAR_LOOKING, "q" },
	{ COMMAND_STOP_PLAYER_LOOKING, "P" },
	{ COMMAND_SET_CHAR_OBJ_GOTO_COORD_ON_FOOT, "q @xy" },
	{ COMMAND_SET_CHAR_OBJ_RUN_TO_COORD, "q @3xy" },
	{ COMMAND_SET_CHAR_OBJ_GOTO_COORD_ON_FOOT, "p @fxy" },
	{ COMMAND_SET_CHAR_OBJ_RUN_TO_COORD, "p @xy" },
	{ COMMAND_SET_CHAR_OBJ_RUN_TO_AREA, "q @A" },
	{ COMMAND_SET_CHAR_OBJ_RUN_TO_AREA, "p @R" },
	{ COMMAND_SET_CHAR_OBJ_STEAL_ANY_CAR, "q" },
	{ COMMAND_IS_PLAYER_TOUCHING_OBJECT_ON_FOOT, "P o" },
	{ COMMAND_IS_CHAR_TOUCHING_OBJECT_ON_FOOT, "p o" },
	{ NO_COMMAND, "touch" },
	{ COMMAND_IS_PLAYER_TOUCHING_OBJECT_ON_FOOT, "P o" },
	{ COMMAND_IS_CHAR_TOUCHING_OBJECT_ON_FOOT, "p o" },
	{ COMMAND_IS_CHAR_TOUCHING_OBJECT_ON_FOOT, "q o" },
	{ COMMAND_SET_POLICE_IGNORE_PLAYER, "P 1" },
	{ COMMAND_SET_POLICE_IGNORE_PLAYER, "P 0" },
	{ COMMAND_SET_CHAR_PERSONALITY, "q 5" },
	{ COMMAND_SET_ANIM_GROUP_FOR_CHAR, "q 2" },
	{ COMMAND_SET_ANIM_GROUP_FOR_PLAYER, "P 2" },
	{ COMMAND_SET_ANIM_GROUP_FOR_PLAYER, "P 0" },
	{ COMMAND_ADD_ARMOUR_TO_PLAYER, "P 30" },
	{ COMMAND_ADD_ARMOUR_TO_CHAR, "p 45" },
	{ COMMAND_ADD_ARMOUR_TO_CHAR, "p -200" },
	{ COMMAND_SET_PLAYER_NEVER_GETS_TIRED, "P 1" },
	{ COMMAND_SET_PLAYER_NEVER_GETS_TIRED, "P 0" },
	{ COMMAND_SET_PLAYER_FAST_RELOAD, "P 1" },
	{ COMMAND_SET_PLAYER_FAST_RELOAD, "P 0" },
	{ COMMAND_SET_PLAYER_VISIBLE, "P 0" },
	{ COMMAND_SET_PLAYER_VISIBLE, "P 1" },
	{ COMMAND_SET_CHAR_VISIBLE, "p 0" },
	{ COMMAND_SET_CHAR_VISIBLE, "p 1" },
	{ COMMAND_SET_CAR_VISIBLE, "v 0" },
	{ COMMAND_SET_CAR_VISIBLE, "v 1" },
	{ COMMAND_SET_CHAR_BLEEDING, "q 1" },
	{ COMMAND_SET_CHAR_BLEEDING, "q 0" },
	{ COMMAND_SET_CHAR_STAY_IN_SAME_PLACE, "q 1" },
	{ COMMAND_SET_CHAR_STAY_IN_SAME_PLACE, "q 0" },
	{ COMMAND_SET_CHAR_WAIT_STATE, "q 1 500" },
	{ COMMAND_SET_CHAR_WAIT_STATE, "q 3 700" },
	{ COMMAND_SET_CHAR_WAIT_STATE, "q 13 -1" },
	{ COMMAND_SET_CHAR_WAIT_STATE, "q 0 -1" },
	{ COMMAND_SET_CHAR_OBJ_HAIL_TAXI, "q" },
	{ COMMAND_SAVE_PLAYER_FROM_FIRES, "P" },
	{ COMMAND_IS_NASTY_GAME, "" },
	{ COMMAND_FLASH_CHAR, "p 1" },
	{ COMMAND_FLASH_CAR, "v 1" },
	{ COMMAND_FLASH_OBJECT, "o 1" },
	{ COMMAND_FLASH_CHAR, "p 0" },
	{ COMMAND_IS_PLAYER_IN_REMOTE_MODE, "P" },
	{ COMMAND_IS_PLAYER_PLAYING, "P" },
	{ COMMAND_SET_PLAYER_AS_LEADER, "q P" },
	{ COMMAND_IS_CHAR_IN_PLAYERS_GROUP, "q P" },
	{ COMMAND_IS_CHAR_IN_PLAYERS_GROUP, "p P" },
	{ COMMAND_LEAVE_GROUP, "q" },
	{ COMMAND_HAS_CHAR_SPOTTED_CHAR, "p q" },
	{ COMMAND_HAS_CHAR_SPOTTED_CHAR, "q p" },
	{ COMMAND_LOAD_SPECIAL_CHARACTER, "/2 1 'FRANKIE" },
	{ COMMAND_LOAD_SPECIAL_CHARACTER, "1 'MISTY" },
	{ COMMAND_HAS_SPECIAL_CHARACTER_LOADED, "1" },
	{ COMMAND_LOAD_ALL_MODELS_NOW, "" },
	{ COMMAND_HAS_SPECIAL_CHARACTER_LOADED, "1" },
	{ COMMAND_HAS_SPECIAL_CHARACTER_LOADED, "2" },
	{ COMMAND_CREATE_CHAR, "21 'Z @3 >L8" },
	{ COMMAND_UNDRESS_CHAR, "L8 'MARIA" },
	{ COMMAND_LOAD_ALL_MODELS_NOW, "" },
	{ COMMAND_DRESS_CHAR, "L8" },
	{ COMMAND_DELETE_CHAR, "L8" },
	{ COMMAND_CREATE_RANDOM_CHAR, "@2 >L4" },
	{ COMMAND_DELETE_CHAR, "L4" },
	{ COMMAND_CREATE_CAR, "'V @2 >L5" },
	{ COMMAND_CREATE_CHAR_INSIDE_CAR, "L5 4 'M >L4" },
	{ COMMAND_CREATE_CHAR_AS_PASSENGER, "L5 4 'M 0 >L6" },
	{ COMMAND_WARP_CHAR_FROM_CAR_TO_COORD, "L6 @3" },
	{ COMMAND_WARP_CHAR_FROM_CAR_TO_COORD, "L4 @1xy -100.0" },
	{ COMMAND_REMOVE_CHAR_ELEGANTLY, "L6" },
	{ COMMAND_WARP_CHAR_INTO_CAR, "L4 L5" },
	{ COMMAND_CREATE_CHAR_AS_PASSENGER, "L5 4 'M 1 >L6" },
	{ COMMAND_REMOVE_CHAR_ELEGANTLY, "L6" },
	{ COMMAND_REMOVE_CHAR_ELEGANTLY, "L4" },
	{ NO_COMMAND, "random L5" },
	{ COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_AREA, "@R 'B >L4" },
	{ COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_AREA, "@R 'V >L4" },
	{ NO_COMMAND, "random L5" },
	{ COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_AREA, "@R -1 >L4" },
	{ NO_COMMAND, "random L5" },
	{ COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_ZONE, "'IND_ZON 'V >L4" },
	{ COMMAND_DELETE_CAR, "L5" },
	{ COMMAND_CREATE_CAR, "'W @3 >L5" },
	{ COMMAND_IS_ICECREAM_JINGLE_ON, "L5" },
	{ NO_COMMAND, "/2 alarm L5" },
	{ COMMAND_IS_ICECREAM_JINGLE_ON, "L5" },
	{ COMMAND_DELETE_CAR, "L5" },
	{ COMMAND_CHANGE_CAR_COLOUR, "v 5 9" },
	{ COMMAND_IS_CAR_ARMED_WITH_ANY_BOMB, "v" },
	{ COMMAND_ARM_CAR_WITH_BOMB, "v 2" },
	{ COMMAND_IS_CAR_ARMED_WITH_ANY_BOMB, "v" },
	{ COMMAND_IS_CAR_ARMED_WITH_BOMB, "v 2" },
	{ COMMAND_IS_CAR_ARMED_WITH_BOMB, "v 1" },
	{ COMMAND_ARM_CAR_WITH_BOMB, "v 0" },
	{ COMMAND_SET_TAXI_LIGHTS, "v 1" },
	{ COMMAND_SET_TAXI_LIGHTS, "v 0" },
	{ COMMAND_SET_ALL_TAXI_LIGHTS, "1" },
	{ COMMAND_SET_ALL_TAXI_LIGHTS, "0" },
	{ COMMAND_IS_CAR_UPRIGHT, "v" },
	{ COMMAND_IS_CAR_UPSIDEDOWN, "v" },
	{ COMMAND_LOCK_CAR_DOORS, "v 2" },
	{ COMMAND_LOCK_CAR_DOORS, "v 1" },
	{ COMMAND_SET_CAR_BIG_WHEELS, "v 1" },
	{ COMMAND_SET_CAR_BIG_WHEELS, "v 0" },
	{ COMMAND_SET_CAR_RAM_CAR, "v w" },
	{ COMMAND_SET_CAR_BLOCK_CAR, "v w" },
	{ COMMAND_APPLY_BRAKES_TO_PLAYERS_CAR, "0 1" },
	{ COMMAND_APPLY_BRAKES_TO_PLAYERS_CAR, "0 0" },
	{ COMMAND_SWITCH_PED_ROADS_OFF, "@b" },
	{ COMMAND_SWITCH_PED_ROADS_ON, "@b" },
	{ COMMAND_SET_GANG_CAR_MODEL, "2 'V" },
	{ COMMAND_SET_GANG_WEAPONS, "2 2 1" },
	{ COMMAND_SET_ZONE_GROUP, "'PORT_E 0 5" },
	{ COMMAND_SET_ZONE_GROUP, "'PORT_E 1 7" },
	{ COMMAND_SET_ZONE_GROUP, "/9 'NOTHERE 1 7" },
	{ NO_COMMAND, "phone" },
	{ COMMAND_GRAB_PHONE, "=0 L6 L7 >L11" },
	{ COMMAND_SET_PHONE_MESSAGE, "L11 'MONEY" },
	{ COMMAND_HAS_PHONE_DISPLAYED_MESSAGE, "L11" },
	{ COMMAND_SET_REPEATED_PHONE_MESSAGE, "L11 'BUSTED" },
	{ COMMAND_TURN_PHONE_OFF, "L11" },
	{ COMMAND_HAS_PHONE_DISPLAYED_MESSAGE, "L11" },
	{ COMMAND_SET_3_PHONE_MESSAGES, "L11 'MONEY 'BUSTED 'WASTED" },
	{ COMMAND_SET_3_REPEATED_PHONE_MESSAGES, "L11 'BUSTED 'WASTED 'MONEY" },
	{ COMMAND_SET_4_PHONE_MESSAGES, "L11 'WASTED 'MONEY 'BUSTED 'HELLO" },
	{ COMMAND_SET_4_REPEATED_PHONE_MESSAGES, "L11 'MONEY 'WASTED 'HELLO 'BUSTED" },
	{ COMMAND_SET_2_PHONE_MESSAGES, "L11 'HELLO 'MONEY" },
	{ COMMAND_SET_2_REPEATED_PHONE_MESSAGES, "L11 'BUSTED 'WASTED" },
	{ COMMAND_TURN_PHONE_OFF, "L11" },
	{ COMMAND_ADD_PAGER_MESSAGE_WITH_NUMBER, "'MONEY 7 1000 1 1" },
	{ COMMAND_PRINT_BIG_Q, "'MONEY 1000 1" },
	{ COMMAND_PRINT_WITH_NUMBER_BIG_Q, "'MONEY 7 1500 2" },
	{ COMMAND_PRINT_WITH_2_NUMBERS_BIG, "'MONEY 7 8 1000 1" },
	{ COMMAND_PRINT_WITH_3_NUMBERS_BIG, "'MONEY 7 8 9 1000 2" },
	{ COMMAND_PRINT_WITH_4_NUMBERS_BIG, "'MONEY 7 8 9 10 1000 1" },
	{ COMMAND_PRINT_WITH_5_NUMBERS_BIG, "'MONEY 7 8 9 10 11 1000 2" },
	{ COMMAND_PRINT_WITH_6_NUMBERS_BIG, "'MONEY 7 8 9 10 11 12 1000 1" },
	{ COMMAND_PRINT_STRING_IN_STRING, "'MONEY 'BUSTED 1000 1" },
	{ COMMAND_SET_TEXT_SCALE, "0.5 1.5" },
	{ COMMAND_SET_TEXT_COLOUR, "10 20 30 200" },
	{ COMMAND_SET_TEXT_JUSTIFY, "1" },
	{ COMMAND_SET_TEXT_CENTRE, "1" },
	{ COMMAND_SET_TEXT_WRAPX, "300.0" },
	{ COMMAND_SET_TEXT_CENTRE_SIZE, "250.0" },
	{ COMMAND_SET_TEXT_BACKGROUND, "1" },
	{ COMMAND_SET_TEXT_BACKGROUND_COLOUR, "40 50 60 128" },
	{ COMMAND_SET_TEXT_BACKGROUND_ONLY_TEXT, "1" },
	{ COMMAND_SET_TEXT_PROPORTIONAL, "1" },
	{ COMMAND_SET_TEXT_FONT, "2" },
	{ COMMAND_SET_TEXT_JUSTIFY, "0" },
	{ COMMAND_SET_TEXT_CENTRE, "0" },
	{ COMMAND_SET_TEXT_BACKGROUND, "0" },
	{ COMMAND_SET_TEXT_BACKGROUND_ONLY_TEXT, "0" },
	{ COMMAND_SET_TEXT_PROPORTIONAL, "0" },
	{ COMMAND_DISPLAY_TEXT, "100.0 120.0 'MONEY" },
	{ COMMAND_DRAW_CORONA, "@2 2.5 3 1 200 100 50" },
	{ COMMAND_DRAW_CORONA, "@3xy -100.0 1.5 0 0 20 200 50" },
	{ COMMAND_DRAW_LIGHT, "@3 200 100 50" },
	{ COMMAND_SQRT, "6.25 >L4" },
	{ COMMAND_GENERATE_RANDOM_FLOAT_IN_RANGE, "1.5 9.0 >L4" },
	{ COMMAND_GENERATE_RANDOM_INT_IN_RANGE, "3 90 >L4" },
	{ COMMAND_CREATE_PICKUP, "'K 3 @3 >L9" },
	{ COMMAND_HAS_PICKUP_BEEN_COLLECTED, "L9" },
	{ COMMAND_REMOVE_PICKUP, "L9" },
	{ COMMAND_CREATE_PICKUP, "'K 3 @2xy -100.0 >L9" },
	{ COMMAND_REMOVE_PICKUP, "L9" },
	{ COMMAND_CREATE_PICKUP_WITH_AMMO, "'K 4 12 @2xy -100.0 >L9" },
	{ COMMAND_REMOVE_PICKUP, "L9" },
	{ COMMAND_CREATE_PICKUP_WITH_AMMO, "'K 4 30 @3 >L9" },
	{ COMMAND_REMOVE_PICKUP, "L9" },
	{ COMMAND_CREATE_FLOATING_PACKAGE, "@3 >L9" },
	{ COMMAND_REMOVE_PICKUP, "L9" },
	{ COMMAND_CREATE_FLOATING_PACKAGE, "@2xy -100.0 >L9" },
	{ COMMAND_REMOVE_PICKUP, "L9" },
	{ COMMAND_SET_CAMERA_BEHIND_PLAYER, "" },
	{ COMMAND_SET_MOTION_BLUR, "2" },
	{ COMMAND_SET_MOTION_BLUR, "0" },
	{ COMMAND_SET_CAMERA_ZOOM, "1" },
	{ COMMAND_SET_CAMERA_ZOOM, "3" },
	{ COMMAND_SET_CAMERA_ZOOM, "2" },
	{ COMMAND_STORE_WEATHER, "" },
	{ COMMAND_STORE_CLOCK, "" },
	{ COMMAND_RESTORE_WEATHER, "" },
	{ COMMAND_RESTORE_CLOCK, "" },
	{ COMMAND_IS_AREA_OCCUPIED, "@b 0 1 1 1 0" },
	{ COMMAND_IS_AREA_OCCUPIED, "@far 0 0 0 1 0" },
	{ COMMAND_IS_SNIPER_BULLET_IN_AREA, "@b" },
	{ COMMAND_IS_EXPLOSION_IN_AREA, "1 @far" },
	{ COMMAND_PLACE_OBJECT_RELATIVE_TO_CAR, "o v 0.0 4.0 1.0" },
	{ COMMAND_MAKE_OBJECT_TARGETTABLE, "o" },
	{ COMMAND_HAS_OBJECT_BEEN_DAMAGED, "o" },
	{ COMMAND_SET_OBJECT_COLLISION, "o 0" },
	{ COMMAND_SET_OBJECT_COLLISION, "o 1" },
	{ COMMAND_ROTATE_OBJECT, "o 90.0 10.0 1" },
	{ COMMAND_ROTATE_OBJECT, "o 270.0 10.0 0" },
	{ COMMAND_ROTATE_OBJECT, "o 90.0 360.0 0" },
	{ COMMAND_ROTATE_OBJECT, "o 90.0 360.0 0" },
	{ COMMAND_SLIDE_OBJECT, "o @1 0.5 0.25 0.125 1" },
	{ COMMAND_SLIDE_OBJECT, "o @3 0.5 0.25 0.125 0" },
	{ COMMAND_SLIDE_OBJECT, "o @2 90.0 90.0 900.0 0" },
	{ COMMAND_SLIDE_OBJECT, "o @2 90.0 90.0 900.0 0" },
	{ COMMAND_SLIDE_OBJECT, "o @2 90.0 90.0 900.0 0" },
	{ COMMAND_SLIDE_OBJECT, "o @3xy 90.0 0.5 0.25 0.125 0" },
	{ COMMAND_SLIDE_OBJECT, "o @3xy -50.0 0.5 0.25 0.125 0" },
	{ COMMAND_SET_OBJECT_VELOCITY, "o 1.0 2.0 3.0" },
	{ COMMAND_SET_VISIBILITY_OF_CLOSEST_OBJECT_OF_TYPE, "@2 30.0 'O 0" },
	{ COMMAND_HAS_OBJECT_BEEN_DAMAGED, "o" },
	{ COMMAND_SET_VISIBILITY_OF_CLOSEST_OBJECT_OF_TYPE, "@2 30.0 'O 1" },
	{ NO_COMMAND, "crane" },
	{ COMMAND_ACTIVATE_MILITARY_CRANE, "!4 L12 L13 @A 100.0 50.0 5.0 90.0" },
	{ COMMAND_SET_GARAGE, "!1 @far 1 >L10" },
	{ COMMAND_SET_GARAGE_WITH_CAR_MODEL, "=1 @far 1 'V >L10" },
	{ COMMAND_SET_TARGET_CAR_FOR_MISSION_GARAGE, "L10 v" },
	{ COMMAND_IS_CAR_IN_MISSION_GARAGE, "L10" },
	{ COMMAND_SET_TARGET_CAR_FOR_MISSION_GARAGE, "L10 -1" },
	{ COMMAND_OPEN_GARAGE, "L10" },
	{ COMMAND_CLOSE_GARAGE, "L10" },
	{ COMMAND_HAS_RESPRAY_HAPPENED, "L10" },
	{ COMMAND_SET_FREE_RESPRAYS, "1" },
	{ COMMAND_SET_FREE_RESPRAYS, "0" },
	{ COMMAND_SET_FREE_BOMBS, "1" },
	{ COMMAND_SET_FREE_BOMBS, "0" },
	{ COMMAND_READ_KILL_FRENZY_STATUS, ">L4" },
	{ COMMAND_START_KILL_FRENZY, "=6 'MONEY 3 4000 2 4 'M 5 6 1" },
	{ COMMAND_START_KILL_FRENZY, "=13 'BUSTED 2 3000 1 -1 -1 -1 -1 0" },
	{ COMMAND_START_KILL_FRENZY_HEADSHOT, "=20 'MONEY 3 3000 2 -1 -1 -1 -1 1" },
	{ COMMAND_READ_KILL_FRENZY_STATUS, ">L4" },
	{ COMMAND_RESTART_CRITICAL_MISSION, "=9 @2 90.0" },
	{ COMMAND_RESTART_CRITICAL_MISSION, "=11 @2xy -100.0 45.0" },
	{ COMMAND_IS_PLAYER_PLAYING, "P" },
	{ NO_COMMAND, "play" },
	{ COMMAND_CANCEL_OVERRIDE_RESTART, "" },
	{ COMMAND_START_CAR_FIRE, "/4 v >L4" },
	{ COMMAND_REMOVE_SCRIPT_FIRE, "/4 L4" },
	{ COMMAND_START_CHAR_FIRE, "/6 q >L4" },
	{ COMMAND_REMOVE_SCRIPT_FIRE, "/6 L4" },
	{ NO_COMMAND, "/2 nasty" },
	{ COMMAND_EXPLODE_CHAR_HEAD, "/3 p" },
	{ COMMAND_SET_CHAR_HEALTH, "/5 q 0" },
	{ COMMAND_SET_CHAR_HEALTH, "/7 p 0" },
	{ COMMAND_EXPLODE_CHAR_HEAD, "/9 q" },
	{ COMMAND_EXPLODE_CAR, "=17 w" },
	{ COMMAND_EXPLODE_PLAYER_HEAD, "=24 P" },
	{ COMMAND_EXPLODE_PLAYER_HEAD, "=60 P" },
};

static void
PrepareForCommands(const char *what)
{
	CPlayerPed *player = FindPlayerPed();
	CPed *peds[] = { OpPed(0), OpPed(1), player };
	CEntity *object = CPools::GetObjectPool()->GetAt(gOpHandles[4]);
	int32 *locals = gOpScript.m_anLocalVariables;
	CVehicle *car = CPools::GetVehiclePool()->GetAt(locals[5]);
	if(strcmp(what, "look") == 0){
		for(int32 i = 0; i < ARRAY_SIZE(peds); i++)
			if(peds[i] && !peds[i]->bInVehicle && peds[i]->CanSetPedState()){
				peds[i]->SetStoredState();
				peds[i]->SetPedState((i == 1) == OpBit(1) ? PED_LOOK_HEADING : PED_LOOK_ENTITY);
				peds[i]->bScriptObjectiveCompleted = true;
			}
	}else if(strcmp(what, "touch") == 0){
		for(int32 i = 0; i < ARRAY_SIZE(peds) && object; i++)
			if(peds[i] && OpBit(i))
				peds[i]->AddCollisionRecord(object);
	}else if(strcmp(what, "random L5") == 0 && car && car->VehicleCreatedBy == MISSION_VEHICLE){
		car->VehicleCreatedBy = RANDOM_VEHICLE;
		--CCarCtrl::NumMissionCars;
		++CCarCtrl::NumRandomCars;
	}else if(strcmp(what, "alarm L5") == 0 && car)
		car->m_bSirenOrAlarm = true;
	else if(strcmp(what, "crane") == 0 && CCranes::NumCranes > 0){
		CVector pos = CCranes::aCranes[0].m_pCraneEntity->GetPosition();
		memcpy(&locals[12], &pos.x, sizeof(float));
		memcpy(&locals[13], &pos.y, sizeof(float));
	}else if(strcmp(what, "phone") == 0){
		for(int32 i = gPhoneInfo.m_nMax - 1; i >= gPhoneInfo.m_nScriptPhonesMax; i--){
			CVector pos = gPhoneInfo.m_aPhones[i].m_vecPos;
			if(CTheZones::GetLevelFromPosition(&pos) == CGame::currLevel)
				memcpy(&locals[6], &pos, 2*sizeof(float));
		}
	}else if(strcmp(what, "nasty") == 0)
		CGame::nastyGame = true;
	else if(strcmp(what, "play") == 0)
		CWorld::Players[CWorld::PlayerInFocus].m_WBState = WBSTATE_PLAYING;
}

// what these commands may change
static void
HashCommandEffects(void)
{
	static const eStateKind kinds[] = { STATE_CORONAS, STATE_LIGHTS, STATE_PICKUPS, STATE_FIRES, STATE_EXPLOSIONS, STATE_GARAGES,
		STATE_CRANES, STATE_PHONES, STATE_DARKEL, STATE_ZONES, STATE_POPULATION, STATE_PEDS, STATE_POLICE, STATE_VEHICLES,
		STATE_OBJECTS, STATE_WEATHER, STATE_PLAYER, STATE_MESSAGES, STATE_CAMERA };
	CPlayerPed *player = FindPlayerPed();
	for(int32 i = 0; i < ARRAY_SIZE(kinds); i++){
		StateHasher hs(gStateNames[kinds[i]]);
		hs.names = false;
		gStateOf[kinds[i]](hs);
		gOpHash.U64(hs.h);
	}
	for(int32 i = 0; i < CPools::GetPedPool()->GetSize(); i++){ // is it in the world?
		CPed *ped = CPools::GetPedPool()->GetSlot(i);
		gOpHash.I32(ped && ped->m_entryInfoList.first);
	}
	gOpHash.F(player->m_fHealth);
	gOpHash.I32(CPad::GetPad(0)->bApplyBrakes);
	gOpHash.I32(CGarages::BombsAreFree);
	gOpHash.I32(CRestart::bOverrideRestart);
	gOpHash.F(CRestart::OverridePosition.x);
	gOpHash.F(CRestart::OverridePosition.z);
	gOpHash.F(CRestart::OverrideHeading);
	gOpHash.I32(CClock::ms_Stored_nGameClockHours*60 + CClock::ms_Stored_nGameClockMinutes);
	const intro_text_line &line = CTheScripts::IntroTextLines[0];
	gOpHash.F(line.m_fAtX);
	gOpHash.F(line.m_fAtY);
	gOpHash.Bytes(line.m_Text, sizeof(line.m_Text));
	const intro_text_line &next = CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame];
	const float sizes[] = { next.m_fScaleX, next.m_fScaleY, next.m_fWrapX, next.m_fCenterSize };
	const int32 looks[] = { next.m_sColor.r, next.m_sColor.g, next.m_sColor.b, next.m_sColor.a, next.m_sBackgroundColor.r,
		next.m_sBackgroundColor.g, next.m_sBackgroundColor.b, next.m_sBackgroundColor.a, next.m_bJustify, next.m_bCentered,
		next.m_bBackground, next.m_bBackgroundOnly, next.m_bTextProportional, next.m_nFont };
	gOpHash.Bytes(sizes, sizeof(sizes));
	gOpHash.Bytes(looks, sizeof(looks));
	gOpHash.I32(player->bIsVisible);
	gOpHash.F(player->m_fArmour);
	gOpHash.I32(CGarages::RespraysAreFree);
	for(int32 i = ThePaths.m_numCarPathNodes; i < ThePaths.m_numPathNodes; i++)
		if(ThePaths.m_pathNodes[i].bDisabled)
			gOpHash.I32(i);
}

static void
UpdateCommands(void)
{
	enum { ROUND_FRAMES = ARRAY_SIZE(aMoreCalls)/COMMANDS_A_FRAME + 2 };
	static const int32 models[] = { MI_MRWHOOP, MI_FLOATPACKAGE1, MI_AK47 };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil || player->DyingOrDead())
		return;
	static const bool nastyBefore = CGame::nastyGame;
	int32 step = frame % ROUND_FRAMES;
	player->m_fHealth = 100.0f;
	if(step == 0){
		CGame::nastyGame = nastyBefore;
		if(gTrace)
			fprintf(gTrace, "# commands %d at frame %d: %d left out, %d moved the script otherwise, %d garages\n", frame / ROUND_FRAMES, gFrame,
				gOpSkipped, gOpWrong, CGarages::NumGarages);
		for(int32 i = 0; i < ARRAY_SIZE(models); i++)
			CStreaming::RequestModel(models[i], STREAMFLAGS_DONT_REMOVE);
		// the car goes away, so the player's hand must leave its door
		for(CAnimBlendAssociation *anim = RpAnimBlendClumpGetFirstAssociation(player->GetClump()); anim; anim = RpAnimBlendGetNextAssociation(anim))
			if(anim->animId == ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS || anim->animId == ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS)
				anim->callbackType = CAnimBlendAssociation::CB_NONE;
		StartOpRound(player, frame / ROUND_FRAMES);
		return;
	}
	gOpBase = player->GetPosition();
	for(int32 i = (step - 1)*COMMANDS_A_FRAME; i < step*COMMANDS_A_FRAME && i < ARRAY_SIZE(aMoreCalls); i++){
		const char *args = aMoreCalls[i].args;
		if(aMoreCalls[i].command != NO_COMMAND)
			RunOpcode(aMoreCalls[i].command, args, i);
		else if(args[0] != '/')
			PrepareForCommands(args);
		else if(IsOpWanted(args))
			PrepareForCommands(strchr(args, ' ') + 1);
		HashCommandEffects();
	}
}

// "buttons": what each question about the pad answers, in all four modes of the controller, for each button that is held,
// has just been pressed or just let go, alone and with others, and for each stick on both sides, weaker and stronger than
// the cross of the same direction. The pad of the game is put back afterwards, so nothing else in the run changes.
enum { PAD_BUTTONS = 17, PAD_STICKS = 4, PADS_A_FRAME = 40 };
static uint32 gPadDice = 12345;

static int32
RollPadDice(int32 sides)
{
	gPadDice = gPadDice*1664525 + 1013904223;
	return (gPadDice >> 16) % sides;
}

static void
HashPadAnswers(CPad *pad)
{
	const int32 answers[] = {
		pad->GetSteeringLeftRight(), pad->GetSteeringUpDown(), pad->GetCarGunUpDown(), pad->GetCarGunLeftRight(),
		pad->GetPedWalkLeftRight(), pad->GetPedWalkUpDown(), pad->GetAnalogueUpDown(), pad->GetLookLeft(), pad->GetLookRight(),
		pad->GetLookBehindForCar(), pad->GetLookBehindForPed(), pad->GetHorn(), pad->HornJustDown(), pad->GetCarGunFired(),
		pad->CarGunJustDown(), pad->GetHandBrake(), pad->GetBrake(), pad->GetExitVehicle(), pad->ExitVehicleJustDown(),
		pad->GetWeapon(), pad->WeaponJustDown(), pad->GetAccelerate(), pad->CycleCameraModeUpJustDown(),
		pad->CycleCameraModeDownJustDown(), pad->ChangeStationJustDown(), pad->CycleWeaponLeftJustDown(),
		pad->CycleWeaponRightJustDown(), pad->GetTarget(), pad->TargetJustDown(), pad->JumpJustDown(), pad->GetSprint(),
		pad->ShiftTargetLeftJustDown(), pad->ShiftTargetRightJustDown(), pad->ForceCameraBehindPlayer(), pad->SniperZoomIn(),
		pad->SniperZoomOut(), pad->SniperModeLookLeftRight(), pad->SniperModeLookUpDown(), pad->LookAroundLeftRight(),
		pad->LookAroundUpDown()
	};
	for(int32 i = 0; i < ARRAY_SIZE(answers); i++)
		gButtonHash.I32(answers[i]);
}

static void
PressButtons(CControllerState &state, int32 held)
{
	static int16 CControllerState::*const buttons[PAD_BUTTONS] = { &CControllerState::LeftShoulder1, &CControllerState::LeftShoulder2,
		&CControllerState::RightShoulder1, &CControllerState::RightShoulder2, &CControllerState::DPadUp, &CControllerState::DPadDown,
		&CControllerState::DPadLeft, &CControllerState::DPadRight, &CControllerState::Start, &CControllerState::Select,
		&CControllerState::Square, &CControllerState::Triangle, &CControllerState::Cross, &CControllerState::Circle,
		&CControllerState::LeftShock, &CControllerState::RightShock, &CControllerState::NetworkTalk };
	for(int32 i = 0; i < PAD_BUTTONS; i++)
		state.*buttons[i] = held >> i & 1 ? 255 : 0;
}

static void
MoveSticks(CControllerState &state, int32 turn)
{
	static int16 CControllerState::*const sticks[PAD_STICKS] = { &CControllerState::LeftStickX, &CControllerState::LeftStickY,
		&CControllerState::RightStickX, &CControllerState::RightStickY };
	static const int16 ways[] = { 0, 60, -60, 128, -128, 100, -100, 20, -20 };
	for(int32 i = 0; i < PAD_STICKS; i++)
		state.*sticks[i] = ways[turn < 0 ? RollPadDice(ARRAY_SIZE(ways)) : turn % PAD_STICKS == i ? turn / PAD_STICKS % ARRAY_SIZE(ways) : 0];
}

static void
UpdateButtons(void)
{
	int32 frame = ViewFrame();
	if(frame < 0)
		return;
	CPad *pad = CPad::GetPad(0);
	CPad before = *pad;
	bool byController = CPad::IsAffectedByController;
	pad->Mode = frame % 4;
	CPad::IsAffectedByController = frame / 4 % 8 != 7;
	for(int32 i = 0; i < PADS_A_FRAME; i++){
		int32 turn = frame / 4 * PADS_A_FRAME + i;
		int32 one = 1 << i % PAD_BUTTONS, some = one | 1 << RollPadDice(PAD_BUTTONS) | 1 << RollPadDice(PAD_BUTTONS);
		int32 what = turn / PAD_BUTTONS % 5;
		PressButtons(pad->NewState, what == 0 || what == 1 ? one : what == 2 ? 0 : some);
		PressButtons(pad->OldState, what == 1 || what == 2 ? one : what == 4 ? 1 << RollPadDice(PAD_BUTTONS) : 0);
		MoveSticks(pad->NewState, i & 1 ? -1 : turn / 2);
		pad->DisablePlayerControls = i % 20 == 19 ? PLAYERCONTROL_PHONE : PLAYERCONTROL_ENABLED;
		HashPadAnswers(pad);
	}
	if(gTrace && frame % 200 < 4)
		fprintf(gTrace, "# buttons at frame %d: mode %d, %d ways to hold the pad\n", gFrame, pad->Mode, PADS_A_FRAME);
	*pad = before;
	CPad::IsAffectedByController = byController;
}

static void
OpenState(void)
{
	if(!gWantState)
		return;
	char path[280];
	snprintf(path, sizeof(path), "%s.state.csv", gTracePath);
	gState = fopen(path, "w");
	if(gState){
		fputs("frame", gState);
		for(int32 i = 0; i < NUM_STATE_KINDS; i++)
			fprintf(gState, ",%s", gStateNames[i]);
		fputc('\n', gState);
	}
	if(gFieldsTo >= gFieldsFrom){
		snprintf(path, sizeof(path), "%s.fields.txt", gTracePath);
		gFields = fopen(path, "w");
	}
}

static void
WriteState(void)
{
	if(gState == nil)
		return;
	fprintf(gState, "%d", gFrame);
	for(int32 i = 0; i < NUM_STATE_KINDS; i++){
		StateHasher hs(gStateNames[i]);
		gStateOf[i](hs);
		fprintf(gState, ",%08x", (uint32)(hs.h ^ hs.h >> 32));
	}
	fputc('\n', gState);
	fflush(gState); // readable up to the last frame if the game crashes, as the trace
}

bool
CHarness::PrepareStart(void)
{
	// "Start new game" or "Load game" in the menu restarts through here: keep the run
	// (trace, frame count, input generator) going and honour a menu load request.
	static bool started;
	if(started)
		return FrontEndMenuManager.m_bWantToLoad;
	started = true;
	if(gExpectPath[0])
		LoadExpect();

	gFrame = 0;
	gGen.s = 0x9E3779B97F4A7C15ULL ^ ((uint64)gSeed * 0xBF58476D1CE4E5B9ULL);
	if(gGen.s == 0)
		gGen.s = 1;
	gGen.remaining = 0;

	gTrace = fopen(gTracePath, "w");
	if(gTrace){
		fprintf(gTrace, "# re3 replay harness sha=%s seed=%u frames=%d load=%d idle=%d scenario=%s@%d\n",
			g_GIT_SHA1, gSeed, gMaxFrames, gLoadSlot, gIdle ? 1 : 0, gScenario[0] ? gScenario : "none", gScenarioFrame);
#ifdef _WIN32
		// The tools start the game with ALSOFT_DRIVERS=null (OpenAL's no-output backend):
		// traces made with a real sound device are not comparable with them.
		char drivers[32] = "";
		GetEnvironmentVariableA("ALSOFT_DRIVERS", drivers, sizeof(drivers));
		if(strcmp(drivers, "null") != 0)
			fprintf(gTrace, "# warning: real audio device (ALSOFT_DRIVERS is not null)\n");
#endif
		fprintf(gTrace, "frame,time_ms,rng,peds,vehicles,objects,player,script,camera,world,audio,draw2d,n_peds,n_vehicles,n_objects,n_audio,n_draw2d,px,py,pz\n");
	}

	OpenDraws();
	OpenState();

	if(gWantDetail){
		char detailPath[280];
		sprintf(detailPath, "%s.detail.txt", gTracePath);
		gDetail = fopen(detailPath, "w");
	}

	if(gLoadSlot > 0 && CheckSlotDataValid(gLoadSlot - 1)){
		FrontEndMenuManager.m_nCurrSaveSlot = gLoadSlot - 1;
		FrontEndMenuManager.m_bWantToLoad = true;
		return true;
	}
	if(gLoadSlot > 0)
		debug("harness: save slot %d is not valid, starting a new game\n", gLoadSlot);
	return false;
}

void
CHarness::OnGameInitialise(void)
{
	mysrand(gSeed);
#ifdef USE_DEBUG_SCRIPT_LOADER
	CTheScripts::ScriptToLoad = gFreeroam ? 1 : 0; // 1 = data/main_freeroam.scm, no missions
#endif
}

// What this file last gave to the game as the mouse.
static CMouseControllerState gOldMouseSet, gNewMouseSet;

static bool
SameMouse(const CMouseControllerState &a, const CMouseControllerState &b)
{
	return a.LMB == b.LMB && a.RMB == b.RMB && a.MMB == b.MMB && a.WHEELUP == b.WHEELUP && a.WHEELDN == b.WHEELDN &&
		a.MXB1 == b.MXB1 && a.MXB2 == b.MXB2 && a.x == b.x && a.y == b.y;
}

// The game's mouse of the frame before. If its window is in the foreground, CPad::UpdateMouse has just
// moved that to the old state and put the computer's real mouse in its place, which must not get into
// a run (seen 2026-12-24: somebody clicked). If nothing was touched, it is still the new state.
static CMouseControllerState
MouseBefore(void)
{
	if(SameMouse(CPad::OldMouseControllerState, gOldMouseSet) && SameMouse(CPad::NewMouseControllerState, gNewMouseSet))
		return CPad::NewMouseControllerState;
	return CPad::OldMouseControllerState;
}

#ifdef TEST_REAL_MOUSE
// As if the window were in the foreground in some frames, with a hand on the mouse.
static void
FakeRealMouse(void)
{
	uint32 r = gFrame * 2654435761u >> 7;
	if(r % 3 == 0)
		return;
	CMouseControllerState real;
	real.LMB = r & 8; real.RMB = r & 16; real.MMB = r & 32; real.WHEELUP = r & 64; real.WHEELDN = r & 128;
	real.x = (float)(r >> 9 & 31) - 15.0f;
	real.y = (float)(r >> 14 & 31) - 15.0f;
	CPad::OldMouseControllerState = CPad::NewMouseControllerState;
	CPad::NewMouseControllerState = CPad::PCTempMouseControllerState = real;
}
#endif

void
CHarness::InjectInput(void)
{
	CPad *pad = CPad::GetPad(0);
	CControllerState genPad;
	CMouseControllerState genMouse;
	GenFrame(genPad, genMouse);

	pad->PCTempKeyState = genPad;
	pad->PCTempJoyState.Clear();
	pad->PCTempMouseState.Clear();
#ifdef TEST_REAL_MOUSE
	FakeRealMouse();
#endif
	CPad::OldMouseControllerState = MouseBefore();
	CPad::NewMouseControllerState = genMouse;
	gOldMouseSet = CPad::OldMouseControllerState;
	gNewMouseSet = genMouse;
	CPad::PCTempMouseControllerState = genMouse;
	memset(&CPad::OldKeyState, 0, sizeof(CPad::OldKeyState));
	memset(&CPad::NewKeyState, 0, sizeof(CPad::NewKeyState));
	memset(&CPad::TempKeyState, 0, sizeof(CPad::TempKeyState));
	if(gUseKeys){
		CPad::OldKeyState = gKeysBefore;
		CPad::NewKeyState = gKeysBefore = gKeys;
		if(gKeyWalk){ // as CPad::UpdatePads does for the real keyboard and mouse
			ControlsManager.ClearSimButtonPressCheckers();
			ControlsManager.AffectPadFromKeyBoard();
			ControlsManager.AffectPadFromMouse();
		}
		CPad::TempKeyState = gKeys;
	}
	CPad::IsAffectedByController = gPadMode > 0;
	if(gProbe)
		ProbeKeys();
	Jitter();
}

void
CHarness::AfterStreamingUpdate(void)
{
	if(gScene)
		UpdateScene();
	Jitter();
	CStreaming::LoadAllRequestedModels(false);
	Jitter();
}

void
CHarness::EndFrame(void)
{
	Jitter();
	if(gScenario[0] && gFrame == gScenarioFrame)
		ApplyScenario();
	else{
		if(gRemote)
			UpdateRemote();
		if(gPeds && (gFrame % 200 == 0 || gGen.action == ACT_AIM && gGen.age == 40))
			AddPedsInFront();
		if(gFollowers || gGang)
			UpdateGroup();
		if(gTrain)
			UpdateTrain();
		if(gEscort)
			UpdateEscort();
		if(gChase)
			UpdateChase();
		if(gWallSide != 0.0f && gFrame % 50 == 0)
			StandBesideWall();
		if(gHold)
			HoldWeapon();
		if(gIslands >= 0 && gFrame > gScenarioFrame && gFrame % 300 == 0)
			GoToNextIsland();
		if(gRoute && gFrame % 200 == 0)
			WalkRoute();
		if(gFate)
			UpdateFate();
		if(gViews)
			UpdateViews();
		if(gRoofs)
			UpdateRoofs();
		if(gInGarages)
			UpdateGarages();
		if(gAmbulance)
			UpdateAmbulance();
		if(gZones)
			UpdateZones();
		if(gCubes)
			UpdateCubes();
		if(gPlanes)
			UpdatePlaneTime();
		if(gHelis)
			UpdateHelis();
		if(gMemory)
			UpdateMemory();
		if(gFloor)
			UpdateFloor();
		if(gSeats)
			UpdateSeats();
		if(gPhones)
			UpdatePhones();
		if(gFiremen)
			UpdateFiremen();
		if(gCredits)
			UpdateCredits();
		if(gObbe)
			UpdateObbe();
		if(gCams)
			UpdateCams();
		HashWatchedPed();
		if(gRollDoor)
			UpdateRollDoor();
		if(gOpenDoors)
			UpdateOpenDoors();
		if(gShots)
			UpdateShots();
		if(gRub)
			UpdateRub();
		if(gOnlook)
			UpdateOnlook();
		if(gFollow)
			UpdateFollow();
		if(gScrape)
			UpdateScrape();
		if(gAttack)
			UpdateAttack();
		if(gDents)
			UpdateDents();
		if(gWounds)
			UpdateWounds();
		if(gDeliver)
			UpdateDeliveries();
		if(gNudge)
			UpdateNudges();
		if(gLamps)
			UpdateLamps();
		if(gRamming)
			UpdateRams();
		if(gBeside)
			UpdateBeside();
		if(gPill)
			UpdatePill();
		if(gBoxes)
			UpdateBoxes();
		if(gAlight)
			UpdateAlight();
		if(gDrift)
			UpdateDrift();
		if(gWords)
			UpdateWords();
		if(gOpcodes)
			UpdateOpcodes();
		if(gCommands)
			UpdateCommands();
		if(gButtons)
			UpdateButtons();
		if(gVoices)
			UpdateVoices();
		if(gPlaces)
			UpdatePlaces();
		if(gErrand)
			UpdateErrand();
		if(gEffects)
			UpdateEffects();
		if(gGlass)
			UpdateGlass();
		if(gSigns)
			UpdateSigns();
		if(gMeet)
			UpdateMeet();
		if(gStrikes)
			UpdateStrikes();
		if(gBrawl)
			UpdateBrawl();
		if(gRunOver)
			UpdateRunOver();
		if(gSmash)
			UpdateSmash();
		if(gBullets)
			UpdateBullets();
		if(gRoadBlocks)
			UpdateRoadBlocks();
		if(gBlasts && gFrame % 40 == 0)
			NextBlast();
		if(gActs && gFrame % 150 == 0)
			NextAct();
		if(gCheats)
			TypeCheats();
		if(gHud)
			NextHud();
		if(gIcons)
			NextIcons();
		if(gSaves)
			NextSave();
	}

	int32 nPeds, nVehicles, nObjects;
	uint64 peds = HashPeds(nPeds);
	uint64 vehicles = HashVehicles(nVehicles);
	uint64 objects = HashObjects(nObjects);
	uint64 player = HashPlayer();
	if(gProbe)
		player ^= gAnswers;
	player ^= gSavesHash;
	uint64 script = HashScript();
	uint64 camera = HashCamera();
	uint64 world = HashWorld();
	CVector pos(0.0f, 0.0f, 0.0f);
	if(FindPlayerPed())
		pos = FindPlayerPed()->GetPosition();

	char line[512];
	snprintf(line, sizeof(line), "%d,%u,%016llx,%016llx,%016llx,%016llx,%016llx,%016llx,%016llx,%016llx,%016llx,%016llx,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f\n",
		gFrame, CTimer::GetTimeInMilliseconds(), (unsigned long long)myrand_seed,
		(unsigned long long)peds, (unsigned long long)vehicles, (unsigned long long)objects,
		(unsigned long long)player, (unsigned long long)script, (unsigned long long)camera,
		(unsigned long long)world, (unsigned long long)gAudioHash.h, (unsigned long long)gDrawHash.h,
		nPeds, nVehicles, nObjects, gAudioRequests, gDrawCalls, pos.x, pos.y, pos.z);
	if(gTrace){
		fputs(line, gTrace);
		fflush(gTrace); // keep the trace readable up to the last frame if the game crashes
	}
	if(gExpectLoaded && (gFrame >= (int32)gExpect.size() || strcmp(line, gExpect[gFrame].c_str()) != 0)){
		// -harness-expect: stop at the first frame that differs from the baseline trace
		if(gTrace)
			fprintf(gTrace, "# diverged at frame %d\n", gFrame);
		Shutdown();
		RsGlobal.quit = TRUE;
		gFrame++;
		return;
	}
	gAudioHash = Hasher();
	gAudioRequests = 0;
	gDrawHash = Hasher();
	gDrawCalls = 0;
	WriteDraws();
	WriteState();
	WriteScriptDetail();

	gFrame++;
	if(gFrame >= gMaxFrames){
		Shutdown();
		RsGlobal.quit = TRUE;
	}else if(RsGlobal.quit && gTrace){
		// the game quit by itself (the menu's Quit): a legitimate, comparable end
		fprintf(gTrace, "# game quit at frame %d\n", gFrame);
		Shutdown();
	}
}

const char *
CHarness::GetUserFilesFolder(void)
{
	static char folder[260];
	if(folder[0] == '\0'){
#ifdef _WIN32
		// absolute, from the start-up directory: re3 changes the working directory later
		char base[280];
		snprintf(base, sizeof(base), "%s\\harness_userfiles", gStartDir);
		if(gUserFilesArg[0] && (gUserFilesArg[1] == ':' || gUserFilesArg[0] == '\\' || gUserFilesArg[0] == '/'))
			snprintf(folder, sizeof(folder), "%s", gUserFilesArg);
		else if(gUserFilesArg[0])
			snprintf(folder, sizeof(folder), "%s\\%s", gStartDir, gUserFilesArg);
		else{
			CreateDirectoryA(base, nil);
			snprintf(folder, sizeof(folder), "%s\\p%lu", base, (unsigned long)GetCurrentProcessId());
		}
#else
		strcpy(folder, gUserFilesArg[0] ? gUserFilesArg : "harness_userfiles");
#endif
#ifdef _WIN32
		CreateDirectoryA(folder, nil);
#endif
	}
	return folder;
}

void
CHarness::Shutdown(void)
{
	RemoveSaves();
	if(gTrace){
		// the process exit code at shutdown is not reliable; compare.py checks this marker
		fprintf(gTrace, "# end frames=%d\n", gFrame);
		fclose(gTrace);
		gTrace = nil;
	}
	if(gDraws){
		fclose(gDraws);
		gDraws = nil;
	}
	if(gDetail){
		fclose(gDetail);
		gDetail = nil;
	}
	if(gState){
		fclose(gState);
		gState = nil;
	}
	if(gFields){
		fclose(gFields);
		gFields = nil;
	}
}

#endif
