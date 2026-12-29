#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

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

void
operator delete(void *p) noexcept
{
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
} // namespace harness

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

namespace harness {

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
} // namespace harness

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
	if(gMessages)
		SendMessages();
	if(gUseKeys){
		CPad::OldKeyState = gKeysBefore;
		CPad::NewKeyState = gKeysBefore = gKeys;
		if(gKeyWalk || gMessages){ // as CPad::UpdatePads does for the real keyboard and mouse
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
		if(gCranes)
			UpdateCraneJobs();
		if(gFinds)
			UpdateFinds();
		if(gPursuit)
			UpdatePursuit();
		if(gGarageKinds)
			UpdateGarageKinds();
		if(gSky)
			UpdateSky();
		if(gMishaps)
			UpdateMishaps();
		if(gFigures)
			UpdateFigures();
		if(gMedics)
			UpdateMedics();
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
	if(gDebugMenu)
		HashNumbers();
	if(gEchoes)
		MixEchoes();
	if(gWidgets)
		UpdateWidgets();
	if(gQuestions)
		AskQuestions();
	if(gProbe || gMessages || gDebugMenu || gEchoes || gWidgets || gQuestions)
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
