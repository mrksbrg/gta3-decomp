#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "HarnessForms.h"

namespace harness {

// ---------------------------------------------------------------------------
// Scenarios: built from the same calls the debug menu (re3.cpp) and the
// WARP_PLAYER_INTO_CAR / GIVE_WEAPON_TO_PLAYER script commands use.
// ---------------------------------------------------------------------------

bool
ScenarioTeleport(CVector target)
{
	// snap to the nearest car path node so the player lands on a road
	int32 node = FindNodeNear(target, 0, 400.0f);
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
		int32 node = FindNodeNear(pos, 0, 100.0f);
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
static bool
SelectWeapon(CPlayerPed *player, eWeaponType type)
{
	for(int32 i = 0; i < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; i++)
		if(player->m_weapons[i].m_eWeaponType == type){
			player->m_nSelectedWepSlot = i;
			return true;
		}
	return false; // not owned: put "armed" first
}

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
	for(int32 n = 0; n < ARRAY_SIZE(names); n++)
		if(strcmp(name, names[n].name) == 0)
			return SelectWeapon(player, names[n].type);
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

static void
FillCars(CPlayerPed *player, int32 round)
{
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
}

static void
FillPickups(CPlayerPed *player, int32 round)
{
	CPickups::GenerateNewOne_WeaponType(PlaceAround(player, 12.0f, 3.0f), WEAPONTYPE_UZI, PICKUP_ON_STREET, 30);
	CPickups::GenerateNewOne(PlaceAround(player, 16.0f, 3.5f), MI_PICKUP_HEALTH, PICKUP_ONCE, 0);
	CPickups::GenerateNewOne(PlaceAround(player, 9.0f, 4.2f), MI_MONEY, PICKUP_MONEY, 250);
	CPickups::AddToCollectedPickupsArray(7 + round);
}

static void
FillGangsAndPhones(int32 round)
{
	for(int16 gang = 0; gang < NUM_GANGS; gang++)
		CGangs::SetGangWeapons(gang, (gang + round) % 2 ? WEAPONTYPE_COLT45 : WEAPONTYPE_UZI, WEAPONTYPE_BASEBALLBAT);
	CGangs::SetGangPedModelOverride(1, round % 2);
	if(gPhoneInfo.m_nMax > 1){
		wchar *text = TheText.Get("PAGEB1");
		RingOnce<CPhoneInfo>(PhoneCall{ 0, { text, text } }, 0);
		RingAgain<CPhoneInfo>(PhoneCall{ 1, { text, nil } }, 0);
	}
}

static void
FillRadar(CPlayerPed *player)
{
	for(int32 i = 0; i < 6; i++){ // places only: a mark on a person is saved, but the person is not
		int32 blip = CRadar::SetCoordBlip(i % 2 ? BLIP_COORD : BLIP_CONTACT_POINT, PlaceAround(player, 20.0f + 15.0f*i, i*1.1f), i % 7, BLIP_DISPLAY_BOTH);
		CRadar::ChangeBlipScale(blip, 1 + i % 3);
		if(i > 3)
			CRadar::SetBlipSprite(blip, i);
	}
}

// Something of every kind that a save holds.
void
FillWorld(int32 round)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil)
		return;
	FillCars(player, round);
	FillPickups(player, round);
	const CVector &here = player->GetPosition();
	AddCarGenerator<CTheCarGenerators>(NewCarGenerator{ CVector(here.x + 30.0f, here.y + 5.0f, here.z), 90.0f, MI_BANSHEE, 1, 2, 1, 20, 10, 100, 2000 }, 0);
	CVector steam = PlaceAround(player, 7.0f, 5.0f);
	CParticleObject::AddObject(POBJECT_PAVEMENT_STEAM, steam, false);
	CParticleObject::AddObject(POBJECT_SMALL_FIRE, steam + CVector(2.0f, 0.0f, 0.0f), false);
	CRestart::AddHospitalRestartPoint(PlaceAround(player, 40.0f, 1.0f), 45.0f);
	CRestart::AddPoliceRestartPoint(PlaceAround(player, 40.0f, 2.0f), 90.0f);
	CRestart::OverrideNextRestart(player->GetPosition(), 180.0f);
	FillGangsAndPhones(round);
	FillRadar(player);
	CWorld::Players[CWorld::PlayerInFocus].m_nMoney += 1234;
	player->GiveWeapon(WEAPONTYPE_SHOTGUN, 40);
	player->SetWantedLevel(1);
}

// ---------------------------------------------------------------------------
// The words of a scenario
// ---------------------------------------------------------------------------

// What only turns something on. With `stays` the input neither gets into cars nor out of them.
struct FlagWord
{ const char *name; bool *flag; bool stays; };

static const FlagWord aFlagWords[] = {
	{ "questions", &gQuestions, false },
	{ "widgets", &gWidgets, false },
	{ "texts", &gTexts, false },
	{ "echoes", &gEchoes, false },
	{ "icons", &gIcons, false },
	{ "probe", &gProbe, false },
	{ "hud", &gHud, false },
	{ "cheats", &gCheats, false },
	{ "peds", &gPeds, false },
	{ "followers", &gFollowers, false },
	{ "gang", &gGang, false },
	{ "blasts", &gBlasts, false },
	{ "escort", &gEscort, false },
	{ "train", &gTrain, false },
	{ "chase", &gChase, true },
	{ "phone", &gPhones, false },
	{ "firemen", &gFiremen, false },
	{ "fate", &gFate, false },
	{ "route", &gRoute, false },
	{ "views", &gViews, false },
	{ "roofs", &gRoofs, false },
	{ "garage", &gInGarages, false },
	{ "zones", &gZones, false },
	{ "cubes", &gCubes, false },
	{ "seats", &gSeats, false },
	{ "credits", &gCredits, false },
	{ "scene", &gScene, false },
	{ "memory", &gMemory, false },
	{ "floor", &gFloor, false },
	{ "cams", &gCams, false },
	{ "sights", &gSights, true },
	{ "strays", &gStrays, true },
	{ "songs", &gSongs, true },
	{ "outlines", &gOutlines, false },
	{ "brawl", &gBrawl, false },
	{ "signs", &gSigns, false },
	{ "scrape", &gScrape, true },
	{ "errand", &gErrand, true },
	{ "attack", &gAttack, true },
	{ "dents", &gDents, true },
	{ "wounds", &gWounds, true },
	{ "ram", &gRamming, true },
	{ "buttons", &gButtons, false },
	{ "opcodes", &gOpcodes, true },
	{ "commands", &gCommands, true },
	{ "voices", &gVoices, true },
	{ "places", &gPlaces, true },
	{ "words", &gWords, true },
	{ "drift", &gDrift, true },
	{ "beside", &gBeside, true },
	{ "alight", &gAlight, true },
	{ "figures", &gFigures, true },
	{ "medics", &gMedics, true },
	{ "garagekinds", &gGarageKinds, false },
	{ "sky", &gSky, false },
	{ "mishaps", &gMishaps, false },
	{ "rampages", &gRampages, true },
	{ "company", &gCompany, true },
	{ "pursuit", &gPursuit, true },
	{ "cranes", &gCranes, true },
	{ "finds", &gFinds, true },
	{ "boxes", &gBoxes, true },
	{ "pill", &gPill, true },
	{ "lamps", &gLamps, true },
	{ "nudge", &gNudge, true },
	{ "deliver", &gDeliver, true },
	{ "onlook", &gOnlook, true },
	{ "follow", &gFollow, true },
	{ "effects", &gEffects, false },
	{ "glass", &gGlass, true },
	{ "rolldoor", &gRollDoor, true },
	{ "opendoors", &gOpenDoors, true },
	{ "shots", &gShots, true },
	{ "rub", &gRub, true },
	{ "meet", &gMeet, true },
	{ "adrenaline", &gStrikes, true },
	{ "runover", &gRunOver, true },
	{ "smash", &gSmash, true },
	{ "bullets", &gBullets, true },
	{ "roadblocks", &gRoadBlocks, true },
	{ "obbe", &gObbe, false },
	{ "helis", &gHelis, false },
	{ "planes", &gPlanes, false },
	{ "ambulance", &gAmbulance, false },
	{ "colpolys", &gbShowCollisionPolys, false } // the collision shapes instead of the models, as in the debug menu
};

static bool
ApplyFlagWord(const char *tok)
{
	for(int32 i = 0; i < ARRAY_SIZE(aFlagWords); i++){
		const FlagWord &word = aFlagWords[i];
		if(strcmp(tok, word.name) != 0)
			continue;
		*word.flag = true;
		if(word.stays)
			aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	return false;
}

static bool
OpenMenu(bool &how)
{
	how = true;
	FrontEndMenuManager.RequestFrontEndStartUp();
	return true;
}

static bool
WordMenu(void)
{
	return OpenMenu(gMenuMode);
}

static bool
WordMenuTour(void)
{
	gUseKeys = true;
	return OpenMenu(gTour);
}

static bool
WordMenuRare(void)
{
	return OpenMenu(gMenuRare);
}

static bool
WordMenuKeys(void)
{
	gUseKeys = true;
	return OpenMenu(gMenuKeys);
}

static bool
WordInputKeys(void)
{
	gKeyWalk = gUseKeys = true;
	return true;
}

static bool
WordInputMessages(void)
{
	gMessages = gUseKeys = true;
	return true;
}

static bool
WordInputDebugMenu(void)
{
	StartDebugMenu();
	return true;
}

static bool
WordInputLook(void)
{
	aActionWeights[ACT_LOOK] = 6;
	aActionWeights[ACT_LOOK_BEHIND] = 4;
	return true;
}

static bool
WordInputAim(void)
{
	aActionWeights[ACT_AIM] = 12;
	return true;
}

static bool
WordInputStick(void)
{
	aActionWeights[ACT_STICK] = 10;
	return true;
}

static bool
WordInputDriveby(void)
{
	aActionWeights[ACT_DRIVEBY] = 12;
	aActionWeights[ACT_ENTER_EXIT] = 0;
	return true;
}

static bool
WordArmed(void)
{
	ScenarioArm();
	return FindPlayerPed() != nil;
}

// classic (pad-style) controls: the camera follows without the mouse
static bool
WordClassicControls(void)
{
	CMenuManager::m_ControlMethod = CONTROL_CLASSIC;
	TheCamera.m_bUseMouse3rdPerson = false;
	return true;
}

#ifdef FREE_CAM
// re3's rotatable camera (the San Andreas style follow cameras)
static bool
WordFreeCam(void)
{
	TheCamera.bFreeCam = true;
	return true;
}
#endif

static bool
StartRemote(int32 back)
{
	gRemote = true;
	gRemoteBack = back;
	gRemoteSince = gFrame;
	return GiveRemoteCar();
}

static bool
WordRemote(void)
{
	return StartRemote(0);
}

static bool
WordRemoteBack(void)
{
	return StartRemote(250);
}

// the plane of the script command START_DRUG_RUN
static bool
WordCesna(void)
{
	CPlane::CreateIncomingCesna();
	return true;
}

// and of START_DRUG_DROP_OFF
static bool
WordCesnaDrop(void)
{
	CPlane::CreateDropOffCesna();
	return true;
}

static bool
WordAtTheStart(void)
{
	return true; // applied at CGame::Initialise, or before
}

static bool
WordIslands(void)
{
	return gIslands >= 0; // set at the start
}

static bool
WordHold(void)
{
	if(FindPlayerPed() == nil)
		return false;
	gHold = true;
	gHoldSlot = FindPlayerPed()->m_nSelectedWepSlot;
	return true;
}

static bool
WordFatePassenger(void)
{
	gFate = gFatePassenger = true;
	return true;
}

static bool
WordWallLeft(void)
{
	gWallSide = 1.0f;
	return true;
}

static bool
WordWallRight(void)
{
	gWallSide = -1.0f;
	return true;
}

static bool
WordPortland(void)
{
	return ScenarioTeleport(CVector(905.0f, -686.0f, 20.0f));
}

static bool
WordStaunton(void)
{
	return ScenarioTeleport(CVector(400.0f, -700.0f, 20.0f));
}

static bool
WordShoreside(void)
{
	return ScenarioTeleport(CVector(-1110.0f, -88.0f, 20.0f));
}

static bool
WordActs(const char *name)
{
	static const struct { const char *name; const eObjective *acts; int32 num; } acts[] = {
		{ "crime", aCrimeActs, ARRAY_SIZE(aCrimeActs) },
		{ "walk", aWalkActs, ARRAY_SIZE(aWalkActs) },
		{ "car", aCarActs, ARRAY_SIZE(aCarActs) }
	};
	for(int32 i = 0; i < ARRAY_SIZE(acts); i++)
		if(strcmp(name, acts[i].name) == 0){
			gActs = acts[i].acts;
			gNumActs = acts[i].num;
			return true;
		}
	return false;
}

static bool
WordPad(const char *mode)
{
	gPadMode = atoi(mode);
	CPad::GetPad(0)->Mode = gPadMode;
	return gPadMode > 0 && gPadMode < 4;
}

struct NumberWord
{ const char *name; int32 value; };

static bool
FindNumber(const NumberWord *words, int32 num, const char *name, int32 &value)
{
	for(int32 i = 0; i < num; i++)
		if(strcmp(name, words[i].name) == 0){
			value = words[i].value;
			return true;
		}
	return false;
}

static bool
WordCarView(const char *name)
{
	static const NumberWord views[] = { { "cinema", CAM_ZOOM_CINEMATIC }, { "far", CAM_ZOOM_3 }, { "top", CAM_ZOOM_TOPDOWN } };
	int32 view;
	if(!FindNumber(views, ARRAY_SIZE(views), name, view))
		return false;
	TheCamera.CarZoomIndicator = view;
	return true;
}

static bool
WordWeather(const char *name)
{
	static const NumberWord weathers[] = { { "sunny", WEATHER_SUNNY }, { "cloudy", WEATHER_CLOUDY }, { "rain", WEATHER_RAINY }, { "fog", WEATHER_FOGGY } };
	int32 type;
	if(!FindNumber(weathers, ARRAY_SIZE(weathers), name, type))
		return false;
	CWeather::ForceWeatherNow((int16)type);
	return true;
}

static bool
WordWanted(const char *level)
{
	if(FindPlayerPed() == nil)
		return false;
	FindPlayerPed()->SetWantedLevel(atoi(level));
	return true;
}

static bool
WordHour(const char *hour)
{
	CClock::SetGameClock(atoi(hour), 0);
	return true;
}

static bool
WordAt(const char *place)
{
	float x, y;
	return sscanf(place, "%f:%f", &x, &y) == 2 && ScenarioTeleport(CVector(x, y, 20.0f));
}

// what needs a function
struct ScenarioWord
{ const char *name; bool (*apply)(void); };

static const ScenarioWord aWords[] = {
	{ "freeroam", WordAtTheStart },
	{ "ini=empty", WordAtTheStart },
	{ "islands=medium", WordIslands },
	{ "islands=high", WordIslands },
	{ "menu", WordMenu },
	{ "menu=tour", WordMenuTour },
	{ "menu=rare", WordMenuRare },
	{ "menu=keys", WordMenuKeys },
	{ "input=keys", WordInputKeys },
	{ "input=messages", WordInputMessages },
	{ "input=debugmenu", WordInputDebugMenu },
	{ "input=look", WordInputLook },
	{ "input=aim", WordInputAim },
	{ "input=stick", WordInputStick },
	{ "input=driveby", WordInputDriveby },
	{ "saves", StartSaves },
	{ "armed", WordArmed },
	{ "inwater", ScenarioInWater },
	{ "flip", ScenarioFlip },
	{ "controls=classic", WordClassicControls },
#ifdef FREE_CAM
	{ "freecam", WordFreeCam },
#endif
	{ "remote", WordRemote },
	{ "remote=back", WordRemoteBack },
	{ "cesna", WordCesna },
	{ "cesna=drop", WordCesnaDrop },
	{ "hold", WordHold },
	{ "fate=passenger", WordFatePassenger },
	{ "wall=left", WordWallLeft },
	{ "wall=right", WordWallRight },
	{ "at=portland", WordPortland },
	{ "at=staunton", WordStaunton },
	{ "at=shoreside", WordShoreside }
};

// words that go on: the function gets the rest
struct ScenarioBeginning
{ const char *name; bool (*apply)(const char *rest); };

static const ScenarioBeginning aBeginnings[] = {
	{ "weapon=", ScenarioWeapon },
	{ "acts=", WordActs },
	{ "pad=", WordPad },
	{ "carview=", WordCarView },
	{ "wanted=", WordWanted },
	{ "car=", ScenarioCar },
	{ "boat=", ScenarioBoat },
	{ "hour=", WordHour },
	{ "weather=", WordWeather },
	{ "at=", WordAt }
};

static bool
ApplyBeginning(const char *tok)
{
	for(int32 i = 0; i < ARRAY_SIZE(aBeginnings); i++){
		size_t length = strlen(aBeginnings[i].name);
		if(strncmp(tok, aBeginnings[i].name, length) == 0)
			return aBeginnings[i].apply(tok + length);
	}
	return false;
}

static bool
ApplyModifier(const char *tok)
{
	if(ApplyFlagWord(tok))
		return true;
	for(int32 i = 0; i < ARRAY_SIZE(aWords); i++)
		if(strcmp(tok, aWords[i].name) == 0)
			return aWords[i].apply();
	return ApplyBeginning(tok);
}

static int32
SplitScenario(char *text, char **toks, int32 max)
{
	int32 n = 0;
	for(char *tok = strtok(text, ","); tok && n < max; tok = strtok(nil, ","))
		toks[n++] = tok;
	return n;
}

static void
ApplyWords(char **toks, int32 n, bool teleports)
{
	for(int32 i = 0; i < n; i++){
		bool isTeleport = strncmp(toks[i], "at=", 3) == 0;
		if(isTeleport != teleports)
			continue;
		bool ok = ApplyModifier(toks[i]);
		if(gTrace)
			fprintf(gTrace, "# scenario frame %d: %s %s\n", gFrame, toks[i], ok ? "ok" : "FAILED");
	}
}

void
ApplyScenario(void)
{
	char buf[256];
	strcpy(buf, gScenario);
	char *toks[16];
	int32 n = SplitScenario(buf, toks, ARRAY_SIZE(toks));
	// teleport first, so the car is spawned and the weapons given at the destination
	ApplyWords(toks, n, true);
	ApplyWords(toks, n, false);
	if(gTrace){
		CVector pos = FindPlayerCoors();
		fprintf(gTrace, "# scenario frame %d: player at %.1f,%.1f,%.1f level %d in vehicle %d\n", gFrame,
			pos.x, pos.y, pos.z, (int)CGame::currLevel, FindPlayerVehicle() ? 1 : 0);
	}
}

} // namespace harness

#endif
