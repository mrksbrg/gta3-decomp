#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "AnimBlendAssociation.h"
#include "HarnessShared.h"

bool CHarness::bActive;

namespace harness {

static uint32 gSeed = 1;
static int32 gMaxFrames = 3000;
char gTracePath[260] = "harness_trace.csv";
static int32 gLoadSlot = 0; // 1-based, 0 = new game
bool gIdle;
static bool gWantDetail;
bool gWantState;
int32 gFieldsFrom = 0, gFieldsTo = -1;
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

char gStartDir[260]; // working directory at start-up (the game folder)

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
} // namespace harness

void *
operator new(size_t size)
{
	void *p = malloc(size ? size : 1);
	if(p == nil)
		abort();
	memset(p, gFill, size);
	return p;
}

// CPed::SetExitCar of the original writes to an animation that was deleted before. What had got its memory
// since then went wrong or crashed, in one play of some fifty. So the memory of animations is not used again.
void
operator delete(void *p) noexcept
{
#ifdef _WIN32
	if(p && _msize(p) == sizeof(CAnimBlendAssociation))
		return;
#endif
	free(p);
}

namespace harness {

// Scenario: start conditions applied once, at gScenarioFrame (after the start-up
// scripts have settled). Modifiers are comma separated, see harness.h.
char gScenario[256];
int32 gScenarioFrame = 30;
static bool gFreeroam;
// "islands=medium|high": how the game loads the three islands. In memory only, from the start on.
int8 gIslands = -1;

FILE *gTrace;
int32 gFrame;

static bool
ArgHarness(const char*)
{
	CHarness::bActive = true;
#ifdef _WIN32
	GetCurrentDirectoryA(sizeof(gStartDir), gStartDir);
#endif
#ifdef LIBRW
	gHarnessDraw2DHook = [](int type, const void *vertices, int numVertices, int vertexSize, const void *indices, int numIndices) {
		HarnessDraw2D({ type, vertices, numVertices, vertexSize, indices, numIndices });
	};
#endif
#ifdef _WIN32
	SetUnhandledExceptionFilter(HarnessCrashFilter);
	HookMessageBox();
	SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#endif
	// The settings file was already read when the command line is parsed.
	CHarness::ApplySettingsOverrides();
	return true;
}

static bool
ArgSeed(const char *value)
{
	gSeed = (uint32)strtoul(value, nil, 10);
	return true;
}

template<size_t N> static void
CopyText(char (&to)[N], const char *text)
{
	strncpy(to, text, N - 1);
	to[N - 1] = '\0';
}

static bool
ArgTrace(const char *path)
{
	CopyText(gTracePath, path);
	return true;
}

static bool
ArgScenario(const char *words)
{
	CopyText(gScenario, words);
	gFreeroam = strstr(gScenario, "freeroam") != nil;
	if(strstr(gScenario, "ini=empty"))
		ReadEmptyIni();
#ifdef NO_ISLAND_LOADING
	if(strstr(gScenario, "islands=medium"))
		gIslands = CMenuManager::ISLAND_LOADING_MEDIUM;
	else if(strstr(gScenario, "islands=high"))
		gIslands = CMenuManager::ISLAND_LOADING_HIGH;
	if(gIslands >= 0)
		CHarness::ApplySettingsOverrides();
#endif
	return true;
}

static bool
ArgExpect(const char *path)
{
	CopyText(gExpectPath, path);
	return true;
}

static bool
ArgUserFiles(const char *folder)
{
	CopyText(gUserFilesArg, folder);
	return true;
}

static bool
ArgStackDraw(const char *place)
{
	sscanf(place, "%d:%d", &gStackDrawFrame, &gStackDrawCall);
	return true;
}

static bool
ArgStateFields(const char *fields)
{
	gWantState = true;
	sscanf(fields, "%d:%d", &gFieldsFrom, &gFieldsTo);
	return true;
}

// Those with "=" go on with a value; a number or a switch needs no function.
struct HarnessArg
{ const char *name; bool (*take)(const char *value); int32 *number; bool *on; };

static const HarnessArg aArgs[] = {
	{ "-harness", ArgHarness },
	{ "-harness-seed=", ArgSeed },
	{ "-harness-frames=", nil, &gMaxFrames },
	{ "-harness-trace=", ArgTrace },
	{ "-harness-load=", nil, &gLoadSlot },
	{ "-harness-idle", nil, nil, &gIdle },
	{ "-harness-scenario=", ArgScenario },
	{ "-harness-scenario-frame=", nil, &gScenarioFrame },
	{ "-harness-expect=", ArgExpect },
	{ "-harness-userfiles=", ArgUserFiles },
	{ "-harness-stack-draw=", ArgStackDraw },
	{ "-harness-jitter=", nil, &gJitterMaxMs },
	{ "-harness-fill=", nil, &gFill },
	{ "-harness-state", nil, nil, &gWantState },
	{ "-harness-state=", ArgStateFields },
	{ "-harness-detail", nil, nil, &gWantDetail }
};

static bool
IsArg(const char *arg, const char *name)
{
	size_t length = strlen(name);
	return name[length - 1] == '=' ? strncmp(arg, name, length) == 0 : strcmp(arg, name) == 0;
}

static bool
TakeArg(const HarnessArg &arg, const char *value)
{
	if(arg.take)
		return arg.take(value);
	if(arg.number)
		*arg.number = atoi(value);
	else
		*arg.on = true;
	return true;
}
} // namespace harness

bool
CHarness::ParseArg(const char *arg)
{
	for(int32 i = 0; i < ARRAY_SIZE(aArgs); i++)
		if(IsArg(arg, aArgs[i].name))
			return TakeArg(aArgs[i], arg + strlen(aArgs[i].name));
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

namespace harness {

static void
StartGenerator(void)
{
	gGen.s = 0x9E3779B97F4A7C15ULL ^ ((uint64)gSeed * 0xBF58476D1CE4E5B9ULL);
	if(gGen.s == 0)
		gGen.s = 1;
	gGen.remaining = 0;
}

static void
OpenTrace(void)
{
	gTrace = fopen(gTracePath, "w");
	if(gTrace == nil)
		return;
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

static void
OpenDetail(void)
{
	char detailPath[280];
	sprintf(detailPath, "%s.detail.txt", gTracePath);
	gDetail = fopen(detailPath, "w");
}

// true if a saved game is loaded at the start
static bool
WantToLoad(void)
{
	if(gLoadSlot <= 0)
		return false;
	if(!CheckSlotDataValid(gLoadSlot - 1)){
		debug("harness: save slot %d is not valid, starting a new game\n", gLoadSlot);
		return false;
	}
	FrontEndMenuManager.m_nCurrSaveSlot = gLoadSlot - 1;
	FrontEndMenuManager.m_bWantToLoad = true;
	return true;
}
} // namespace harness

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
	StartGenerator();
	OpenTrace();
	OpenDraws();
	OpenState();
	if(gWantDetail)
		OpenDetail();
	return WantToLoad();
}

void
CHarness::OnGameInitialise(void)
{
	mysrand(gSeed);
#ifdef USE_DEBUG_SCRIPT_LOADER
	CTheScripts::ScriptToLoad = gFreeroam ? 1 : 0; // 1 = data/main_freeroam.scm, no missions
#endif
}

namespace harness {

// What this file last gave to the game as the mouse.
static CMouseControllerState gOldMouseSet, gNewMouseSet;

static bool
SameButtons(const CMouseControllerState &a, const CMouseControllerState &b)
{
	return a.LMB == b.LMB && a.RMB == b.RMB && a.MMB == b.MMB && a.MXB1 == b.MXB1 && a.MXB2 == b.MXB2;
}

static bool
SameMouse(const CMouseControllerState &a, const CMouseControllerState &b)
{
	return SameButtons(a, b) && a.WHEELUP == b.WHEELUP && a.WHEELDN == b.WHEELDN && a.x == b.x && a.y == b.y;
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

static void
InjectKeys(void)
{
	CPad::OldKeyState = gKeysBefore;
	CPad::NewKeyState = gKeysBefore = gKeys;
	if(gKeyWalk || gMessages){ // as CPad::UpdatePads does for the real keyboard and mouse
		ControlsManager.ClearSimButtonPressCheckers();
		ControlsManager.AffectPadFromKeyBoard();
		ControlsManager.AffectPadFromMouse();
	}
	CPad::TempKeyState = gKeys;
}

// CPad counts the shaking of a pad down only while a real controller is connected, and has just asked for one.
// A run must not depend on that, so each frame starts with what the last one left.
struct Shaking
{
	int16 dur;
	uint8 freq;
};
static Shaking gShaking[2];

static void
KeepShaking(void)
{
	for(int32 i = 0; i < ARRAY_SIZE(gShaking); i++)
		gShaking[i] = { CPad::GetPad(i)->ShakeDur, CPad::GetPad(i)->ShakeFreq };
}

static void
PutBackShaking(void)
{
	for(int32 i = 0; i < ARRAY_SIZE(gShaking); i++){
		CPad::GetPad(i)->ShakeDur = gShaking[i].dur;
		CPad::GetPad(i)->ShakeFreq = gShaking[i].freq;
	}
}
} // namespace harness

void
CHarness::InjectInput(void)
{
	PutBackShaking();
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
	if(gMessages)
		SendMessages();
	if(gUseKeys)
		InjectKeys();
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

namespace harness {

static void
AddPedsAtTimes(void)
{
	bool aims = gGen.action == ACT_AIM && gGen.age == 40;
	bool isTime = gFrame % 200 == 0 || aims;
	if(gPeds && isTime)
		AddPedsInFront();
}

static void
UpdateFollowersOrGang(void)
{
	if(gFollowers || gGang)
		UpdateGroup();
}

static void
StandBesideWallAtTimes(void)
{
	if(gWallSide != 0.0f && gFrame % 50 == 0)
		StandBesideWall();
}

static void
ChangeIslandAtTimes(void)
{
	bool isTime = gFrame > gScenarioFrame && gFrame % 300 == 0;
	if(gIslands >= 0 && isTime)
		GoToNextIsland();
}

static void
WalkRouteAtTimes(void)
{
	if(gFrame % 200 == 0)
		WalkRoute();
}

static void
BlastAtTimes(void)
{
	if(gFrame % 40 == 0)
		NextBlast();
}

static void
ActAtTimes(void)
{
	if(gActs && gFrame % 150 == 0)
		NextAct();
}

// What the words of a scenario do in every frame, in this order. Without a flag the function looks for itself.
static const struct { const bool *flag; void (*update)(void); } aUpdates[] = {
	{ &gRemote, UpdateRemote },
	{ nil, AddPedsAtTimes },
	{ nil, UpdateFollowersOrGang },
	{ &gTrain, UpdateTrain },
	{ &gEscort, UpdateEscort },
	{ &gChase, UpdateChase },
	{ nil, StandBesideWallAtTimes },
	{ &gHold, HoldWeapon },
	{ nil, ChangeIslandAtTimes },
	{ &gRoute, WalkRouteAtTimes },
	{ &gFate, UpdateFate },
	{ &gViews, UpdateViews },
	{ &gRoofs, UpdateRoofs },
	{ &gInGarages, UpdateGarages },
	{ &gAmbulance, UpdateAmbulance },
	{ &gZones, UpdateZones },
	{ &gCubes, UpdateCubes },
	{ &gPlanes, UpdatePlaneTime },
	{ &gHelis, UpdateHelis },
	{ &gMemory, UpdateMemory },
	{ &gFloor, UpdateFloor },
	{ &gSeats, UpdateSeats },
	{ &gPhones, UpdatePhones },
	{ &gFiremen, UpdateFiremen },
	{ &gCredits, UpdateCredits },
	{ &gObbe, UpdateObbe },
	{ &gCams, UpdateCams },
	{ &gSights, UpdateSights },
	{ nil, HashWatchedPed },
	{ &gRollDoor, UpdateRollDoor },
	{ &gOpenDoors, UpdateOpenDoors },
	{ &gShots, UpdateShots },
	{ &gRub, UpdateRub },
	{ &gOnlook, UpdateOnlook },
	{ &gFollow, UpdateFollow },
	{ &gScrape, UpdateScrape },
	{ &gAttack, UpdateAttack },
	{ &gDents, UpdateDents },
	{ &gWounds, UpdateWounds },
	{ &gDeliver, UpdateDeliveries },
	{ &gNudge, UpdateNudges },
	{ &gLamps, UpdateLamps },
	{ &gRamming, UpdateRams },
	{ &gBeside, UpdateBeside },
	{ &gPill, UpdatePill },
	{ &gBoxes, UpdateBoxes },
	{ &gCranes, UpdateCraneJobs },
	{ &gFinds, UpdateFinds },
	{ &gPursuit, UpdatePursuit },
	{ &gGarageKinds, UpdateGarageKinds },
	{ &gSky, UpdateSky },
	{ &gMishaps, UpdateMishaps },
	{ &gRampages, UpdateRampages },
	{ &gCompany, UpdateCompany },
	{ &gFigures, UpdateFigures },
	{ &gMedics, UpdateMedics },
	{ &gAlight, UpdateAlight },
	{ &gDrift, UpdateDrift },
	{ &gWords, UpdateWords },
	{ &gOpcodes, UpdateOpcodes },
	{ &gCommands, UpdateCommands },
	{ &gStrays, UpdateStrays },
	{ &gSongs, UpdateSongs },
	{ &gButtons, UpdateButtons },
	{ &gVoices, UpdateVoices },
	{ &gPlaces, UpdatePlaces },
	{ &gErrand, UpdateErrand },
	{ &gEffects, UpdateEffects },
	{ &gGlass, UpdateGlass },
	{ &gSigns, UpdateSigns },
	{ &gMeet, UpdateMeet },
	{ &gStrikes, UpdateStrikes },
	{ &gBrawl, UpdateBrawl },
	{ &gRunOver, UpdateRunOver },
	{ &gSmash, UpdateSmash },
	{ &gBullets, UpdateBullets },
	{ &gRoadBlocks, UpdateRoadBlocks },
	{ &gBlasts, BlastAtTimes },
	{ nil, ActAtTimes },
	{ &gCheats, TypeCheats },
	{ &gHud, NextHud },
	{ &gIcons, NextIcons },
	{ &gSaves, NextSave }
};

static void
RunUpdates(void)
{
	for(int32 i = 0; i < ARRAY_SIZE(aUpdates); i++)
		if(aUpdates[i].flag == nil || *aUpdates[i].flag)
			aUpdates[i].update();
}

// what some scenarios ask the game goes into the hash of the player
static uint64
HashAnswers(void)
{
	static const struct { const bool *flag; void (*ask)(void); } asks[] = {
		{ &gDebugMenu, HashNumbers },
		{ &gEchoes, MixEchoes },
		{ &gWidgets, UpdateWidgets },
		{ &gTexts, UpdateTexts },
		{ &gQuestions, AskQuestions }
	};
	bool asked = gProbe || gMessages;
	for(int32 i = 0; i < ARRAY_SIZE(asks); i++)
		if(*asks[i].flag){
			asks[i].ask();
			asked = true;
		}
	return asked ? gAnswers : 0;
}

static CVector
PlaceOfPlayer(void)
{
	return FindPlayerPed() ? FindPlayerPed()->GetPosition() : CVector(0.0f, 0.0f, 0.0f);
}

static bool
IsAsExpected(const char *line)
{
	if(!gExpectLoaded)
		return true;
	return gFrame < (int32)gExpect.size() && strcmp(line, gExpect[gFrame].c_str()) == 0;
}

static void
EndRun(void)
{
	CHarness::Shutdown();
	RsGlobal.quit = TRUE;
}

// the game quit by itself (the menu's Quit): a legitimate, comparable end
static void
EndIfGameQuit(void)
{
	if(RsGlobal.quit && gTrace){
		fprintf(gTrace, "# game quit at frame %d\n", gFrame);
		CHarness::Shutdown();
	}
}
} // namespace harness

void
CHarness::EndFrame(void)
{
	Jitter();
	if(gScenario[0] && gFrame == gScenarioFrame)
		ApplyScenario();
	else
		RunUpdates();

	int32 nPeds, nVehicles, nObjects;
	uint64 peds = HashPeds(nPeds);
	uint64 vehicles = HashVehicles(nVehicles);
	uint64 objects = HashObjects(nObjects);
	uint64 player = HashPlayer();
	player ^= HashAnswers();
	player ^= gSavesHash;
	uint64 script = HashScript();
	uint64 camera = HashCamera();
	uint64 world = HashWorld();
	CVector pos = PlaceOfPlayer();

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
	if(!IsAsExpected(line)){
		// -harness-expect: stop at the first frame that differs from the baseline trace
		if(gTrace)
			fprintf(gTrace, "# diverged at frame %d\n", gFrame);
		EndRun();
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
	KeepShaking();

	gFrame++;
	if(gFrame >= gMaxFrames)
		EndRun();
	else
		EndIfGameQuit();
}

namespace harness {

#ifdef _WIN32
static bool
IsWholePath(const char *path)
{
	return path[0] == '\\' || path[0] == '/' || path[0] && path[1] == ':';
}

// absolute, from the start-up directory: re3 changes the working directory later
static void
MakeUserFilesFolder(char *folder, size_t size)
{
	char base[280];
	snprintf(base, sizeof(base), "%s\\harness_userfiles", gStartDir);
	if(IsWholePath(gUserFilesArg))
		snprintf(folder, size, "%s", gUserFilesArg);
	else if(gUserFilesArg[0])
		snprintf(folder, size, "%s\\%s", gStartDir, gUserFilesArg);
	else{
		CreateDirectoryA(base, nil);
		snprintf(folder, size, "%s\\p%lu", base, (unsigned long)GetCurrentProcessId());
	}
	CreateDirectoryA(folder, nil);
}
#else
static void
MakeUserFilesFolder(char *folder, size_t)
{
	strcpy(folder, gUserFilesArg[0] ? gUserFilesArg : "harness_userfiles");
}
#endif

static void
Close(FILE *&file)
{
	if(file)
		fclose(file);
	file = nil;
}
} // namespace harness

const char *
CHarness::GetUserFilesFolder(void)
{
	static char folder[260];
	if(folder[0] == '\0')
		MakeUserFilesFolder(folder, sizeof(folder));
	return folder;
}

void
CHarness::Shutdown(void)
{
	RemoveSaves();
	if(gTrace){
		// the process exit code at shutdown is not reliable; compare.py checks this marker
		fprintf(gTrace, "# end frames=%d\n", gFrame);
	}
	Close(gTrace);
	Close(gDraws);
	Close(gDetail);
	Close(gState);
	Close(gFields);
}

#endif
