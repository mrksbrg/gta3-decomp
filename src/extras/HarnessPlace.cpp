#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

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
	if(strcmp(tok, "input=messages") == 0){
		gMessages = gUseKeys = true;
		return true;
	}
	if(strcmp(tok, "input=debugmenu") == 0){
		StartDebugMenu();
		return true;
	}
	if(strcmp(tok, "questions") == 0){
		gQuestions = true;
		return true;
	}
	if(strcmp(tok, "widgets") == 0){
		gWidgets = true;
		return true;
	}
	if(strcmp(tok, "echoes") == 0){
		gEchoes = true;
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
	if(strcmp(tok, "figures") == 0 || strcmp(tok, "medics") == 0){
		(tok[0] == 'f' ? gFigures : gMedics) = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "garagekinds") == 0){
		gGarageKinds = true;
		return true;
	}
	if(strcmp(tok, "sky") == 0){
		gSky = true;
		return true;
	}
	if(strcmp(tok, "mishaps") == 0){
		gMishaps = true;
		return true;
	}
	if(strcmp(tok, "pursuit") == 0){
		gPursuit = true;
		aActionWeights[ACT_ENTER_EXIT] = 0;
		return true;
	}
	if(strcmp(tok, "cranes") == 0 || strcmp(tok, "finds") == 0){
		(tok[0] == 'c' ? gCranes : gFinds) = true;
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

#endif
