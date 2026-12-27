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

void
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

void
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

void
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

void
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

void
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

// "escort": a boat with a driver follows the player's boat, as BOAT_GOTO_COORDS makes it.
bool gEscort;
static CBoat *gEscortBoat;

void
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

} // namespace harness

#endif
