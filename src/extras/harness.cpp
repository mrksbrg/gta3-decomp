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

// ---------------------------------------------------------------------------
// Scenarios: built from the same calls the debug menu (re3.cpp) and the
// WARP_PLAYER_INTO_CAR / GIVE_WEAPON_TO_PLAYER script commands use.
// ---------------------------------------------------------------------------

bool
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

bool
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
bool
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
bool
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

// Something of every kind that a save holds.
void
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

void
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
