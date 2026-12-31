#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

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
int32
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
static bool
HasAnims(RwObject *obj)
{
	return obj && RwObjectGetType(obj) == rpCLUMP && RpAnimBlendClumpIsInitialized((RpClump*)obj);
}

static void
HashAnims(Hasher &hs, RwObject *obj)
{
	if(!HasAnims(obj))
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

uint64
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

static void
HashDriving(Hasher &hs, CVehicle *veh)
{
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

static void
HashCarParts(Hasher &hs, CAutomobile *car)
{
	// wheels, suspension and doors: state the body position does not show
	for(int32 w = 0; w < 4; w++){
		hs.F(car->m_aSuspensionSpringRatio[w]);
		hs.F(car->m_aWheelRotation[w]);
		hs.F(car->m_aWheelSpeed[w]);
	}
	for(int32 d = 0; d < 6; d++)
		hs.F(car->Doors[d].m_fAngle);
}

uint64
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
		if(veh->IsCar() || veh->IsBoat())
			HashDriving(hs, veh);
		if(veh->IsCar())
			HashCarParts(hs, (CAutomobile*)veh);
	}
	return hs.h;
}

uint64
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

uint64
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

uint64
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
FILE *gDetail;
static uint8 *gPrevScriptSpace;

static void
WriteScripts(void)
{
	for(CRunningScript *s = CTheScripts::pActiveScripts; s; s = s->next){
		Hasher locals;
		locals.Bytes(s->m_anLocalVariables, sizeof(s->m_anLocalVariables));
		fprintf(gDetail, "%d S %.8s ip=%u wake=%u sp=%u cond=%d locals=%016llx\n", gFrame, s->m_abScriptName,
			s->m_nIp, s->m_nWakeTime, (uint32)s->m_nStackPointer, s->m_bCondResult ? 1 : 0, (unsigned long long)locals.h);
	}
}

static void
WriteVehicle(int32 i, CVehicle *veh)
{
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

static long long
PathNodeNumber(const CPathNode *node) // an index into ThePaths.m_pathNodes (out of range = not a node)
{
	return node ? (long long)(node - ThePaths.m_pathNodes) : -999999LL;
}

static void
WritePed(int32 i, CPed *ped)
{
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
	fprintf(gDetail, "%d PN %d next=%lld last=%lld\n", gFrame, i, PathNodeNumber(ped->m_pNextPathNode), PathNodeNumber(ped->m_pLastPathNode));
}

static void
WriteCop(int32 i, CCopPed *cop)
{
	fprintf(gDetail, "%d C %d dist=%a pursuit=%d roadblock=%d beating=%d type=%d\n", gFrame, i,
		cop->m_fDistanceToTarget, cop->m_bIsInPursuit ? 1 : 0, (int)cop->m_nRoadblockNode,
		cop->m_bBeatingSuspect ? 1 : 0, (int)cop->m_nCopType);
}

static void
WritePeds(void)
{
	CPedPool *pool = CPools::GetPedPool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CPed *ped = pool->GetSlot(i);
		if(ped == nil)
			continue;
		WritePed(i, ped);
		if(ped->m_nPedType == PEDTYPE_COP)
			WriteCop(i, (CCopPed*)ped);
	}
}

static void
WriteChangedVariables(void)
{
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

void
WriteScriptDetail(void)
{
	if(gDetail == nil)
		return;
	WriteScripts();
	fprintf(gDetail, "%d M active=%d screen=%d option=%d prev=%d showmouse=%d\n", gFrame,
		FrontEndMenuManager.m_bMenuActive ? 1 : 0, FrontEndMenuManager.m_nCurrScreen, FrontEndMenuManager.m_nCurrOption,
		FrontEndMenuManager.m_nPrevScreen, FrontEndMenuManager.m_bShowMouse ? 1 : 0);
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = 0; i < pool->GetSize(); i++)
		if(CVehicle *veh = pool->GetSlot(i))
			WriteVehicle(i, veh);
	WritePeds();
	WriteChangedVariables();
}

// Audio: every sound request the audio code makes in a frame, in order.
Hasher gAudioHash;

// 2D draws (HUD, radar, text, fades, menus): every immediate-mode 2D primitive, via the
// gHarnessDraw2DHook in src/fakerw/fake.cpp. Draws happen while rendering, after the
// frame's trace line, so each line carries the previous frame's draws.
Hasher gDrawHash;
int32 gDrawCalls;
int32 gStackDrawFrame = -1, gStackDrawCall = -1; // -harness-stack-draw=FRAME:CALL

#ifdef LIBRW

static void
WriteDraw2D(const Draw2D &draw, uint64 hash)
{
	// first vertex position and colour make the draw recognisable on screen
	const float *v = (const float*)draw.vertices;
	const uint32 *colours = (const uint32*)draw.vertices;
	const bool hasVertex = draw.numVertices > 0;
	fprintf(gDetail, "%d D %d prim=%d verts=%d idx=%d hash=%016llx v0=%.1f,%.1f col=%08x\n", gFrame, gDrawCalls,
		draw.primType, draw.numVertices, draw.numIndices, (unsigned long long)hash,
		hasVertex ? v[0] : 0.0f, hasVertex ? v[1] : 0.0f, hasVertex ? colours[4] : 0u);
}

void
HarnessDraw2D(const Draw2D &draw)
{
	Hasher one;
	one.I32(draw.primType);
	one.I32(draw.numVertices);
	one.Bytes(draw.vertices, (size_t)draw.numVertices * draw.vertexSize);
	one.I32(draw.numIndices);
	if(draw.indices && draw.numIndices > 0)
		one.Bytes(draw.indices, (size_t)draw.numIndices * sizeof(uint16));
	gDrawHash.U64(one.h);
	if(gDetail)
		WriteDraw2D(draw, one.h);
	if(gFrame == gStackDrawFrame && gDrawCalls == gStackDrawCall)
		CHarness::ReportStack("draw2d call requested by -harness-stack-draw");
	gDrawCalls++;
}

#endif
int32 gAudioRequests;
} // namespace harness

void
CHarness::AddAudioRequest(const void *data, size_t size)
{
	gAudioHash.Bytes(data, size);
	gAudioRequests++;
}

namespace harness {

uint64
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
Hasher gZoneHash;
bool gZones;

// "cubes": what the searches in cubes find
Hasher gCubeHash;
bool gCubes;

// "seats": which passengers change seats
Hasher gSeatHash;
bool gSeats;

// "scene": the scene editor of the debug menu
bool gScene;

// "credits": those at the end of the game
bool gCredits;

// "phone": what the phones of scripts do
bool gPhones;

// "firemen": what firemen do at a fire
bool gFiremen;

// "fate=passenger": who sits where
bool gFatePassenger;

// "obbe": what the cinematic camera answers
Hasher gObbeHash;
bool gObbe;

// The animations of the ped that a run watches. Of a dead ped nothing else in the trace says how it lies and moves,
// and of one that looks at something or follows somebody nothing else says what it does with its body.
CPed *gWatchedPed;
bool gDents;
Hasher gDentHash;
bool gWounds;
Hasher gWoundHash;
bool gDeliver;
Hasher gDeliverHash;
bool gNudge;
Hasher gNudgeHash;
bool gLamps;
Hasher gLampHash;
bool gRamming;
Hasher gRamHash;
bool gBeside;
Hasher gBesideHash;
bool gPill;
Hasher gPillHash;
bool gBoxes;
Hasher gBoxHash;
bool gAlight;
Hasher gAlightHash;
bool gDrift;
Hasher gDriftHash;
Hasher gWordsHash;
Hasher gOpHash;
bool gOpcodes, gCommands, gButtons;
Hasher gButtonHash;
Hasher gVoiceHash;
bool gVoices;
bool gPlaces;
const char *gOpNow; // the command that runs now
int32 gOpNowCommand;
bool gWords;
static bool gWatching; // from the first watched ped on
static Hasher gAnimHash;
bool gRunOver, gBullets, gShots, gBrawl;

void
WatchPed(CPed *ped)
{
	gWatchedPed = ped;
	gWatching = true;
	if(ped)
		ped->RegisterReference((CEntity**)&gWatchedPed);
}

void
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
Hasher gCamsHash;
bool gCams;

// What the modifiers add to the hash of the world, if one of them is on. The order is part of the trace.
struct ModifierHash
{
	const bool *on[10];
	const Hasher *hash;
};
static const ModifierHash aModifierHashes[] = {
	{ { &gObbe }, &gObbeHash },
	{ { &gRunOver, &gBullets, &gShots, &gBrawl, &gWatching }, &gAnimHash },
	{ { &gDents }, &gDentHash },
	{ { &gWounds }, &gWoundHash },
	{ { &gDeliver }, &gDeliverHash },
	{ { &gNudge }, &gNudgeHash },
	{ { &gLamps }, &gLampHash },
	{ { &gRamming }, &gRamHash },
	{ { &gBeside }, &gBesideHash },
	{ { &gPill }, &gPillHash },
	{ { &gBoxes }, &gBoxHash },
	{ { &gCranes, &gFinds, &gPursuit, &gMishaps, &gGarageKinds, &gSky, &gFigures, &gMedics, &gRampages, &gCompany }, &gYardHash },
	{ { &gAlight }, &gAlightHash },
	{ { &gDrift }, &gDriftHash },
	{ { &gWords }, &gWordsHash },
	{ { &gButtons }, &gButtonHash },
	{ { &gOpcodes, &gCommands, &gStrays, &gSongs }, &gOpHash },
	{ { &gVoices }, &gVoiceHash },
	{ { &gCams, &gSights }, &gCamsHash },
	{ { &gZones }, &gZoneHash },
	{ { &gCubes }, &gCubeHash },
	{ { &gSeats }, &gSeatHash },
};

static void
HashCredits(Hasher &hs)
{
	hs.I32(CCredits::AreCreditsDone());
}

struct ModifierState
{
	const bool *on;
	void (*hash)(Hasher &hs);
};
static const ModifierState aModifierStates[] = {
	{ &gPhones, HashPhones },
	{ &gFiremen, HashFiremen },
	{ &gFatePassenger, HashSeats },
	{ &gScene, HashScene },
	{ &gCredits, HashCredits },
};

static bool
IsAnyOn(const ModifierHash &modifier)
{
	for(const bool *on : modifier.on)
		if(on && *on)
			return true;
	return false;
}

static void
HashModifiers(Hasher &hs)
{
	for(const ModifierHash &modifier : aModifierHashes)
		if(IsAnyOn(modifier))
			hs.U64(modifier.hash->h);
}

uint64
HashWorld(void)
{
	Hasher hs;
	HashModifiers(hs);
	for(const ModifierState &modifier : aModifierStates)
		if(*modifier.on)
			modifier.hash(hs);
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

} // namespace harness

#endif
