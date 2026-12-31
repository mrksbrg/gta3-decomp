#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "MusicManager.h"
#include "sampman.h"

namespace harness {

// "outlines": use it with "opcodes". Each command of a script runs with the scripts' debug switch on, so it draws the lines around
// the place that it asks about. Not after round 20: in round 23 a corner has no ground below it, and then the game draws from a height
// that it never set.
bool gOutlines;

bool
IsPlaceOutlined(void)
{
	return gStrays || gOutlines && gOpRound < 20;
}

// "strays": use it with "freeroam". Commands of scripts and functions of the game that no other scenario comes across. One
// after the other; the number before each says how many frames to wait after it.
bool gStrays;

struct Stray
{
	int32 frames;
	int32 command;
	const char *args;
	void (*run)(void);
};

static void
HashStrays(void)
{
	gOpHash.I32(CStats::IndustrialPassed + 2*CStats::CommercialPassed + 4*CStats::SuburbanPassed);
	gOpHash.F(CTimer::GetTimeInMilliseconds());
	CWeapon &weapon = FindPlayerPed()->m_weapons[WEAPONTYPE_DETONATOR];
	gOpHash.I32(weapon.m_eWeaponType);
	gOpHash.I32(weapon.m_nAmmoTotal);
	gOpHash.I32(MusicManager.m_nAnnouncement);
	gOpHash.I32(MusicManager.m_nNextTrack);
	gOpHash.I32(SampleManager.IsStreamPlaying());
}

static void
HashChaser(int32 i)
{
	CVehicle *car = CPools::GetVehiclePool()->GetAt(gOpHandles[2 + i]);
	if(car == nil)
		return;
	gOpHash.I32(car->AutoPilot.m_nTimeTempAction);
	gOpHash.F(car->GetMoveSpeed().x);
	gOpHash.F(car->GetMoveSpeed().y);
}

static void
LetCarChase(int32 i)
{
	static const uint8 missions[] = { MISSION_RAMPLAYER_FARAWAY, MISSION_RAMPLAYER_CLOSE, MISSION_BLOCKPLAYER_FARAWAY, MISSION_BLOCKPLAYER_CLOSE, MISSION_CRUISE };
	CVehicle *car = CPools::GetVehiclePool()->GetAt(gOpHandles[2 + i]);
	if(car == nil)
		return;
	car->bIsLawEnforcer = true;
	car->AutoPilot.m_nCarMission = missions[(gOpRound + i) % ARRAY_SIZE(missions)];
	car->SetMoveSpeed(i ? 0.1f : -0.1f, OpBit(0) ? 0.1f : -0.1f, 0.0f);
}

static void
LetPedChase(int32 i)
{
	CPed *ped = OpPed(i);
	if(ped == nil)
		return;
	ped->SetObjective(OpBit(i) ? OBJECTIVE_KILL_CHAR_ON_FOOT : OBJECTIVE_KILL_CHAR_ANY_MEANS, FindPlayerPed());
	ped->m_prevObjective = OBJECTIVE_WAIT_ON_FOOT;
}

static void
HashPedInChase(int32 i)
{
	CPed *ped = OpPed(i);
	if(ped == nil)
		return;
	gOpHash.I32(ped->m_objective);
	gOpHash.I32(ped->m_prevObjective);
	gOpHash.I32(ped->m_nPedState);
}

// The two cars and people stand around this place, all in it, some in it, or so that only the edge of the first car is in it.
static void
CallOffChaseAround(void)
{
	static const float places[][2] = { { -30.0f, 30.0f }, { -7.0f, 7.0f }, { 1.0f, 20.0f }, { -20.0f, -1.0f } };
	const float *place = places[gOpRound % ARRAY_SIZE(places)];
	CVehicle *car = CPools::GetVehiclePool()->GetAt(gOpHandles[2]);
	CVector pos = car ? car->GetPosition() : gOpBase;
	CWorld::CallOffChaseForArea(pos.x + place[0], pos.y - 20.0f, pos.x + place[1], pos.y + 20.0f);
}

// two police cars and two people are after the player, and in a part of the place, or all of it, they have to stop
static void
CallOffChase(void)
{
	for(int32 i = 0; i < 2; i++){
		LetCarChase(i);
		LetPedChase(i);
	}
	CallOffChaseAround();
	for(int32 i = 0; i < 2; i++){
		HashChaser(i);
		HashPedInChase(i);
	}
}

// what CText holds, since the game never sets another encoding than 'e'
struct TextLook
{
	CKeyArray keyArray;
	CData data;
	char encoding;
};

static void
WriteUpperCase(void)
{
	static const char encodings[] = { 'e', 'f', 'g', 'i', 's', 'x' };
	char &encoding = ((TextLook*)&TheText)->encoding;
	char before = encoding;
	for(uint32 i = 0; i < ARRAY_SIZE(encodings); i++){
		encoding = encodings[i];
		for(wchar c = 1; c < 260; c++)
			gOpHash.I32(TheText.GetUpperCase(c));
		wchar word[] = { 'a', 'Z', 151, 160, '1', 0 };
		TheText.UpperCase(word);
		for(int32 k = 0; k < 5; k++)
			gOpHash.I32(word[k]);
	}
	encoding = before;
}

static void
CountPickups(void)
{
	for(int32 i = 0; i < NUMPICKUPS; i++){
		gOpHash.I32(CPickups::aPickUps[i].m_eType);
		gOpHash.I32(CPickups::aPickUps[i].m_pObject != nil);
	}
}

static void
RemoveFloatingPackages(void)
{
	bool floats = false;
	for(int32 i = 0; i < NUMPICKUPS; i++){
		if(CPickups::aPickUps[i].m_eType != PICKUP_FLOATINGPACKAGE)
			continue;
		if(floats)
			CPickups::aPickUps[i].m_eType = PICKUP_FLOATINGPACKAGE_FLOATING;
		floats = !floats;
	}
	CountPickups();
	CPickups::RemoveAllFloatingPickups();
	CountPickups();
}

static void ShowCollisions(void) { gbShowCollisionLines = true; }
static void HideCollisions(void) { gbShowCollisionLines = false; }
static void StartCutsceneMusic(void) { DMAudio.ChangeMusicMode(MUSICMODE_CUTSCENE); }
static void EndCutsceneMusic(void) { DMAudio.ChangeMusicMode(MUSICMODE_GAME); }

static const Stray aStrays[] = {
	{ 2, 0, nil, ShowCollisions },
	{ 1, 0, nil, HideCollisions },
	{ 4, COMMAND_LOAD_MISSION_AUDIO, "/2 'K1_A" },
	{ 4, COMMAND_LOAD_MISSION_AUDIO, "'J6_D" },
	{ 1, COMMAND_HAS_MISSION_AUDIO_LOADED, "" },
	{ 30, COMMAND_PLAY_MISSION_AUDIO, "" },
	{ 1, COMMAND_HAS_MISSION_AUDIO_FINISHED, "" },
	{ 2, COMMAND_CREATE_FLOATING_PACKAGE, "@3 >L9" },
	{ 2, COMMAND_CREATE_FLOATING_PACKAGE, "@2xy -100.0 >L8" },
	{ 1, 0, nil, RemoveFloatingPackages },
	{ 1, 0, nil, WriteUpperCase },
	{ 6, 0, nil, CallOffChase },
	{ 1, COMMAND_SET_CAR_FUNNY_SUSPENSION, "v 1" },
	{ 12, COMMAND_SET_CHAR_OBJ_CATCH_TRAIN, "q" },
	{ 1, COMMAND_LOCATE_PLAYER_ANY_MEANS_2D, "P @xy 6.0 3.0 m" },
	{ 1, COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_2D, "P q 6.0 3.0 m" },
	{ 1, COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_2D, "P w 6.0 3.0 m" },
	{ 1, COMMAND_LOCATE_CHAR_ANY_MEANS_2D, "p @xy 6.0 3.0 m" },
	{ 1, COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_2D, "p q 6.0 3.0 m" },
	{ 1, COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_2D, "p w 6.0 3.0 m" },
	{ 1, COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_2D, "p o 6.0 3.0 m" },
	{ 1, COMMAND_LOCATE_STOPPED_CAR_2D, "v @xy 6.0 3.0 m" },
	{ 1, COMMAND_LOCATE_CAR_2D, "v @xy 6.0 3.0 m" },
	{ 1, COMMAND_GIVE_PLAYER_DETONATOR, "" },
	{ 1, COMMAND_CREATE_CAR, "'B @f >L5" },
	{ 3, COMMAND_ANCHOR_BOAT, "L5 1" },
	{ 3, COMMAND_ANCHOR_BOAT, "L5 0" },
	{ 1, COMMAND_DELETE_CAR, "L5" },
	{ 1, COMMAND_START_DRUG_RUN, "" },
	{ 1, COMMAND_START_DRUG_DROP_OFF, "" },
	{ 20, COMMAND_SWITCH_HELICOPTER, "1" },
	{ 1, COMMAND_FIND_DRUG_PLANE_COORDINATES, ">L4 >L5 >L6" },
	{ 1, COMMAND_FIND_DROP_OFF_PLANE_COORDINATES, ">L4 >L5 >L6" },
	{ 1, COMMAND_HAS_DRUG_PLANE_BEEN_SHOT_DOWN, "" },
	{ 1, COMMAND_HAS_DROP_OFF_PLANE_BEEN_SHOT_DOWN, "" },
	{ 1, COMMAND_HAS_DRUG_RUN_BEEN_COMPLETED, "" },
	{ 1, COMMAND_SWITCH_HELICOPTER, "0" },
	{ 8, COMMAND_INDUSTRIAL_PASSED, "" },
	{ 8, COMMAND_COMMERCIAL_PASSED, "" },
	{ 1, COMMAND_SUBURBAN_PASSED, "" },
	{ 10, COMMAND_ADD_EXPLOSION, "@f 0" },
	{ 10, COMMAND_ADD_EXPLOSION, "@f 1" },
	{ 10, COMMAND_ADD_EXPLOSION, "@f 5" },
	{ 1, 0, nil, StartCutsceneMusic },
	{ 3, COMMAND_LOAD_END_OF_GAME_TUNE, "/3" },
	{ 20, COMMAND_PLAY_END_OF_GAME_TUNE, "/3" },
	{ 2, COMMAND_STOP_END_OF_GAME_TUNE, "/3" },
	{ 1, 0, nil, EndCutsceneMusic },
	{ 60, COMMAND_GIVE_REMOTE_CONTROLLED_CAR_TO_PLAYER, "P @3 90.0" },
	{ 30, COMMAND_BLOW_UP_RC_BUGGY, "" },
	{ 2, COMMAND_CLEAR_MISSION_AUDIO, "" }
};

static int32 gNextStray, gStrayFrame;

static void
RunStray(const Stray &stray)
{
	MusicManager.m_bAnnouncementInProgress = false;
	MusicManager.m_nAnnouncement = 0;
	if(stray.run)
		stray.run();
	else
		RunOpcode(stray.command, stray.args, gNextStray);
	HashStrays();
}

static void
StartStrayRound(CPlayerPed *player)
{
	static int32 round;
	gNextStray = 0;
	CStreaming::RequestModel(MI_RCBANDIT, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_FLOATPACKAGE1, STREAMFLAGS_DONT_REMOVE);
	StartOpRound(player, round++);
	if(gTrace)
		fprintf(gTrace, "# strays %d at frame %d: %d left out, %d moved the script otherwise\n", round, gFrame, gOpSkipped, gOpWrong);
}

void
UpdateStrays(void)
{
	CPlayerPed *player = LivingPlayer();
	if(player == nil)
		return;
	player->m_fHealth = 100.0f;
	int32 frame = ViewFrame();
	if(frame < gStrayFrame)
		return;
	if(frame == 0 || gNextStray == ARRAY_SIZE(aStrays)){
		StartStrayRound(player);
		return;
	}
	gOpBase = player->GetPosition();
	RunStray(aStrays[gNextStray]);
	gStrayFrame = frame + aStrays[gNextStray++].frames;
}

} // namespace harness

#endif
