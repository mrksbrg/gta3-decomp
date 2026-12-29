#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "phone": every 420 frames another phone of the map rings, as scripts let it: once, again and again, or without a
// message. The player stands beside it, then on its wrong side, then goes to it and picks it up; once the player sits in a car. The time until
// a message comes again is a minute, so its start is put back. At the end of one call the player has stopped talking.
enum { PHONE_ROUND = 420, PHONE_BEHIND = 60, PHONE_PICKUP = 90, PHONE_AGAIN = 300 };
enum { RING_ONCE, RING_AGAIN, RING_ONLY, RING_CAR, RING_REMOVED, NUM_RINGS };
static int32 gPhoneRound = -1, gPhoneId = -1, gPhoneCalls;

void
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
LeaveCar(CPlayerPed *player)
{
	player->m_pMyVehicle->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	player->SetObjective(OBJECTIVE_LEAVE_CAR, player->m_pMyVehicle);
}

static void
StartPhoneRound(CPlayerPed *player)
{
	int32 kind = (gPhoneRound + 1) % NUM_RINGS;
	if(player->bInVehicle){
		LeaveCar(player);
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

static bool
IsPlayerCalling(void)
{
	return CPhoneInfo::bPickingUpPhone || CPhoneInfo::bDisplayingPhoneMessage;
}

static void
NoteCall(void)
{
	static bool wasPicking;
	bool begins = CPhoneInfo::bPickingUpPhone && !wasPicking;
	if(begins && gTrace)
		fprintf(gTrace, "# phone: call %d in frame %d\n", ++gPhoneCalls, gFrame);
	wasPicking = CPhoneInfo::bPickingUpPhone;
}

static void
GoToRingingPhone(CPlayerPed *player, int32 age)
{
	const CPhone &phone = gPhoneInfo.m_aPhones[gPhoneId];
	bool rings = phone.m_nState >= PHONE_STATE_ONETIME_MESSAGE_SET && phone.m_nState <= PHONE_STATE_REPEATED_MESSAGE_SHOWN_ONCE;
	if(age < PHONE_BEHIND || !rings)
		return;
	if(!player->bInVehicle && player->IsPedInControl())
		PutPlayerAtPhone(player, phone, age < PHONE_PICKUP ? -0.7f : 0.6f + 0.1f*(gPhoneRound % 3));
}

static void
ShortenPhoneWait(void)
{
	for(int32 i = 0; i < gPhoneInfo.m_nScriptPhonesMax; i++)
		if(gPhoneInfo.m_aPhones[i].m_nState == PHONE_STATE_REPEATED_MESSAGE_STARTED)
			gPhoneInfo.m_aPhones[i].m_repeatedMessagePickupStart -= 1000;
}

static void
StopTalking(CPlayerPed *player)
{
	CAnimBlendAssociation *talk = RpAnimBlendClumpGetAssociation(player->GetClump(), ANIM_STD_PHONE_TALK);
	if(talk == nil || gPhoneRound != RING_ONCE)
		return;
	if(CTimer::GetTimeInMilliseconds() + 400 > CPhoneInfo::PhoneEnableControlsTimer){
		talk->blendDelta = -8.0f;
		talk->flags |= ASSOC_DELETEFADEDOUT;
	}
}

static void
GoOnWithPhone(CPlayerPed *player, int32 age)
{
	bool calling = IsPlayerCalling();
	if(!calling)
		GoToRingingPhone(player, age);
	if(age >= PHONE_AGAIN && !calling)
		ShortenPhoneWait();
	StopTalking(player);
}

void
UpdatePhones(void)
{
	static int32 start = -PHONE_ROUND;
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->DyingOrDead())
		return;
	NoteCall();
	if(gFrame >= start + PHONE_ROUND && !IsPlayerCalling()){
		int32 before = gPhoneRound;
		StartPhoneRound(player);
		if(gPhoneRound != before)
			start = gFrame;
	}else if(gPhoneId >= 0)
		GoOnWithPhone(player, gFrame - start);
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
HashFires(Hasher &hs)
{
	for(int32 i = 0; i < NUM_FIRES; i++){
		const CFire &fire = gFireManager.m_aFires[i];
		hs.U32(fire.m_bIsOngoing);
		hs.U32(fire.m_nFiremenPuttingOut);
		hs.U32(fire.m_nExtinguishTime);
	}
}

void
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
	HashFires(hs);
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

static CVector gFirePlace;
static int32 gFireRound;
static int32 gFiremenRunning; // how many times one was seen running in this round

// false if there is no room for the truck
static bool
StartFireRound(CPlayerPed *player, float angle)
{
	LoadModel(MI_FIREMAN);
	CVector truckPos = PlaceAround(player, 14.0f, angle);
	CVehicle *truck = SpawnParkedCar(MI_FIRETRUCK, truckPos);
	if(truck == nil)
		return false;
	CCarAI::AddFiretruckOccupants(truck);
	CCarAI::TellOccupantsToLeaveCar(truck);
	gFirePlace = truck->GetPosition() + CVector(0.0f, 14.0f, 0.0f);
	StartFireAt(gFirePlace);
	if(gFireRound % 4 != 3)
		StartFireAt(gFirePlace + CVector(4.0f, 0.0f, 0.0f));
	gFiremenRunning = 0;
	gFireRound++;
	return true;
}

static void
ChangeFireFor(CEmergencyPed *man)
{
	bool runs = man->m_nEmergencyPedState == EMERGENCY_PED_DETERMINE_NEXT_STATE && man->m_nPedState == PED_SEEK_POS;
	if(!runs || ++gFiremenRunning != FIRE_CHANGE)
		return;
	if(gFireRound % 3 == 0)
		gFireManager.ExtinguishPoint(gFirePlace, 10.0f);
	else if(gFireRound % 3 == 2)
		StartFireAt(man->GetPosition() + CVector(6.0f, 0.0f, 0.0f));
}

// the states they are in
static uint32
WatchFiremen(void)
{
	uint32 seen = 0;
	for(int32 i = 0; i < CPools::GetPedPool()->GetSize(); i++){
		CEmergencyPed *man = GetFireman(i);
		if(man == nil)
			continue;
		seen |= man->m_nEmergencyPedState;
		ChangeFireFor(man);
	}
	return seen;
}

void
UpdateFiremen(void)
{
	static int32 next = 50;
	static uint32 seen;
	CPlayerPed *player = FindPlayerPed();
	if(player == nil)
		return;
	if(gFrame >= next){
		if(!StartFireRound(player, 0.5f*(gFrame - next)))
			return; // another place in the next frame
		next = gFrame + FIRE_ROUND;
		if(gTrace)
			fprintf(gTrace, "# firemen: frame %d fire %d, states seen %x\n", gFrame, gFireRound, seen);
		seen = 0;
	}
	seen |= WatchFiremen();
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
		LoadModel(MI_POLICE);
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

enum { OBBE_MODES = 14, OBBE_FRAMES = 60 };

static void
StartObbeMode(CVehicle *veh, int32 mode, bool belowGround)
{
	enum { COPCAR = 7, COPCAR_WHEEL = 8 };
	if(mode == COPCAR || mode == COPCAR_WHEEL)
		PlaceObbePoliceCar(veh);
	// Every other time from below the ground, where the game looks for a roof instead.
	CVector pos = veh->GetPosition();
	if(belowGround)
		veh->SetPosition(pos - CVector(0.0f, 0.0f, 9.0f));
	bool started = TheCamera.TryToStartNewCamMode(mode);
	veh->SetPosition(pos);
	gObbeHash.I32(started);
	gObbeHash.I32(TheCamera.WhoIsInControlOfTheCamera);
	gObbeHash.Vec(TheCamera.m_vecFixedModeSource);
	if(gTrace)
		fprintf(gTrace, "# obbe: frame %d, position %d: %s\n", gFrame, mode, started ? "yes" : "no");
}

static void
MoveObbeCamera(CVehicle *veh, int32 step)
{
	enum { FAR_BEHIND = 40, TOO_CLOSE = 45, BELOW = 50 };
	switch(step){
	case FAR_BEHIND:
		veh->SetMoveSpeed(0.4f*veh->GetForward());
		TheCamera.m_vecFixedModeSource = veh->GetPosition() - 32.0f*veh->GetForward() + CVector(0.0f, 0.0f, 4.0f);
		break;
	case TOO_CLOSE:
		TheCamera.m_vecFixedModeSource = veh->GetPosition() + CVector(0.0f, 0.0f, 1.0f);
		break;
	case BELOW:
		TheCamera.m_vecFixedModeSource = veh->GetPosition() - CVector(0.0f, 0.0f, 10.0f);
		break;
	}
}

static void
AskIfObbeIsOver(int32 mode, int32 step)
{
	enum { TIME_UP = 55 };
	int32 now = CTimer::GetTimeInMilliseconds();
	bool over = TheCamera.IsItTimeForNewcam(mode, step >= TIME_UP ? now - 6000 : now);
	gObbeHash.I32(over);
	if(gTrace && step % 5 == 0)
		fprintf(gTrace, "# obbe: frame %d, position %d, step %d: %s\n", gFrame, mode, step, over ? "over" : "goes on");
}

void
UpdateObbe(void)
{
	CPlayerPed *player = FindPlayerPed();
	int32 frame = ViewFrame();
	if(frame < 0 || player == nil)
		return;
	if(!player->bInVehicle)
		return;
	CVehicle *veh = player->m_pMyVehicle;
	int32 mode = frame / OBBE_FRAMES % OBBE_MODES;
	int32 step = frame % OBBE_FRAMES;
	veh->bBulletProof = veh->bFireProof = veh->bCollisionProof = veh->bMeleeProof = veh->bExplosionProof = true;
	veh->m_nDoorLock = CARLOCK_LOCKED_PLAYER_INSIDE;
	if(step == 0){
		StartObbeMode(veh, mode, frame / (OBBE_FRAMES*OBBE_MODES) & 1);
		return;
	}
	MoveObbeCamera(veh, step);
	AskIfObbeIsOver(mode, step);
}

static void
LoadRoadBlockModels(void)
{
	static const int32 models[] = { MI_ENFORCER, MI_SWAT, MI_FBICAR, MI_FBI, MI_BARRACKS, MI_ARMY };
	for(int32 i = 0; i < ARRAY_SIZE(models); i++)
		CStreaming::RequestModel(models[i], STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
}

void
UpdateRoadBlocks(void)
{
	enum { BLOCK_FRAMES = 60, BLOCK_STEP = 7 };
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || !player->bInVehicle)
		return;
	if(CRoadBlocks::NumRoadBlocks == 0 || gFrame % BLOCK_FRAMES != 0)
		return;
	static const int32 wanted[] = { 3, 4, 5, 6 };
	LoadRoadBlockModels();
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
	bool canFail = s->m_bDeatharrestEnabled && s->m_nStackPointer != 0;
	if(!canFail || !PlayerIsFree())
		return;
	s->m_nStackPointer = 0;
	s->m_nIp = s->m_anStack[0];
	s->m_nWakeTime = 0;
	s->m_bDeatharrestExecuted = true;
	*(int32*)&CTheScripts::ScriptSpace[CTheScripts::OnAMissionFlag] = 0;
	if(gTrace)
		fprintf(gTrace, "# ambulance: %.8s ends in frame %d\n", s->m_abScriptName, gFrame);
}

static CPed*
WaitingPatient(CVehicle *veh, const sRadarTrace &blip)
{
	if(blip.m_eBlipType != BLIP_CHAR || veh->m_nNumPassengers >= veh->m_nNumMaxPassengers)
		return nil;
	CPed *patient = CPools::GetPedPool()->GetAt(blip.m_nEntityHandle);
	return patient && !patient->bInVehicle ? patient : nil;
}

static bool
IsHospital(const sRadarTrace &blip)
{
	return blip.m_eBlipType == BLIP_COORD && blip.m_eRadarSprite == RADAR_SPRITE_NONE;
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
		CPed *patient = WaitingPatient(veh, blip);
		if(patient){
			pos = patient->GetPosition();
			return true;
		}
		if(IsHospital(blip)){
			pos = blip.m_vecPos;
			found = true;
		}
	}
	return found;
}

static void
StartCalls(void)
{
	gOnCall = true;
	gCallAge = 0;
	if(gTrace)
		fprintf(gTrace, "# ambulance: starts in frame %d\n", gFrame);
}

// At once: the clean-up leaves the player on foot at the place where the story mission starts again.
static void
GiveAmbulance(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(!player->bInVehicle && !player->DyingOrDead())
		ScenarioCar("ambulan");
}

static void
AskForAmbulanceMission(void)
{
	CRunningScript *mission = RunningMission();
	gAskForCall = mission == nil && FindPlayerVehicle();
	if(mission == nil)
		GiveAmbulance();
	else if(strcmp(mission->m_abScriptName, "ambulan") == 0)
		StartCalls();
	else if(mission->m_bDeatharrestExecuted)
		GiveAmbulance();
	else if(gFrame % 10 == 0)
		FailMission(mission);
}

static void
DriveToNextCall(CVehicle *veh)
{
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

static void
EndCalls(void)
{
	gOnCall = false;
	if(gTrace)
		fprintf(gTrace, "# ambulance: over in frame %d\n", gFrame);
}

void
UpdateAmbulance(void)
{
	CVehicle *veh = FindPlayerVehicle();
	if(!gOnCall){
		AskForAmbulanceMission();
		return;
	}
	gAskForCall = false;
	if(RunningMission() == nil || veh == nil)
		EndCalls();
	else if(++gCallAge >= AMBULANCE_WAIT + AMBULANCE_DRIVE)
		DriveToNextCall(veh);
}

// "escort": a boat with a driver follows the player's boat, as BOAT_GOTO_COORDS makes it.
bool gEscort;
static CBoat *gEscortBoat;

static bool
MakeEscortBoat(const CVector &place)
{
	CVector spot;
	if(!LoadModel(MI_PREDATOR) || !FindDeepWater(place, spot))
		return false;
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
	return true;
}

void
UpdateEscort(void)
{
	CVehicle *own = FindPlayerVehicle();
	if(own == nil || !own->IsBoat())
		return;
	if(gEscortBoat == nil && !MakeEscortBoat(own->GetPosition() + CVector(40.0f, 0.0f, 0.0f)))
		return;
	gEscortBoat->AutoPilot.m_vecDestinationCoors = own->GetPosition();
}

} // namespace harness

#endif
