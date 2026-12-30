#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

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

static CPed *OpPedOrPlayer(int32 i) { return i < 2 ? OpPed(i) : FindPlayerPed(); }
static CVehicle *CarOfVariable5(void) { return CPools::GetVehiclePool()->GetAt(gOpScript.m_anLocalVariables[5]); }

static bool
CanLook(CPed *ped)
{
	return ped && !ped->bInVehicle && ped->CanSetPedState();
}

static void
LetPedsLook(void)
{
	for(int32 i = 0; i < 3; i++){
		CPed *ped = OpPedOrPlayer(i);
		if(!CanLook(ped))
			continue;
		ped->SetStoredState();
		ped->SetPedState((i == 1) == OpBit(1) ? PED_LOOK_HEADING : PED_LOOK_ENTITY);
		ped->bScriptObjectiveCompleted = true;
	}
}

static void
LetPedsTouch(void)
{
	CEntity *object = CPools::GetObjectPool()->GetAt(gOpHandles[4]);
	if(object == nil)
		return;
	for(int32 i = 0; i < 3; i++)
		if(OpPedOrPlayer(i) && OpBit(i))
			OpPedOrPlayer(i)->AddCollisionRecord(object);
}

static void
MakeCarRandom(void)
{
	CVehicle *car = CarOfVariable5();
	if(car == nil || car->VehicleCreatedBy != MISSION_VEHICLE)
		return;
	car->VehicleCreatedBy = RANDOM_VEHICLE;
	--CCarCtrl::NumMissionCars;
	++CCarCtrl::NumRandomCars;
}

static void
SoundAlarm(void)
{
	CVehicle *car = CarOfVariable5();
	if(car)
		car->m_bSirenOrAlarm = true;
}

static void
FindCraneForScript(void)
{
	if(CCranes::NumCranes <= 0)
		return;
	CVector pos = CCranes::aCranes[0].m_pCraneEntity->GetPosition();
	memcpy(&gOpScript.m_anLocalVariables[12], &pos.x, sizeof(float));
	memcpy(&gOpScript.m_anLocalVariables[13], &pos.y, sizeof(float));
}

static void
FindPhoneForScript(void)
{
	for(int32 i = gPhoneInfo.m_nMax - 1; i >= gPhoneInfo.m_nScriptPhonesMax; i--){
		CVector pos = gPhoneInfo.m_aPhones[i].m_vecPos;
		if(CTheZones::GetLevelFromPosition(&pos) == CGame::currLevel)
			memcpy(&gOpScript.m_anLocalVariables[6], &pos, 2*sizeof(float));
	}
}

static void
PrepareForCommands(const char *what)
{
	static const struct { const char *what; void (*prepare)(void); } things[] = {
		{ "look", LetPedsLook }, { "touch", LetPedsTouch }, { "random L5", MakeCarRandom }, { "alarm L5", SoundAlarm },
		{ "crane", FindCraneForScript }, { "phone", FindPhoneForScript },
		{ "nasty", []() { CGame::nastyGame = true; } },
		{ "play", []() { CWorld::Players[CWorld::PlayerInFocus].m_WBState = WBSTATE_PLAYING; } }
	};
	for(const auto &thing : things)
		if(strcmp(what, thing.what) == 0)
			thing.prepare();
}

// the car goes away, so the player's hand must leave its door
static void
LeaveCarDoor(CPlayerPed *player)
{
	CAnimBlendAssociation *anim = RpAnimBlendClumpGetFirstAssociation(player->GetClump());
	for(; anim; anim = RpAnimBlendGetNextAssociation(anim))
		if(anim->animId == ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS || anim->animId == ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS)
			anim->callbackType = CAnimBlendAssociation::CB_NONE;
}

static void
StartCommandRound(CPlayerPed *player, int32 round)
{
	static const int32 models[] = { MI_MRWHOOP, MI_FLOATPACKAGE1, MI_AK47 };
	if(gTrace)
		fprintf(gTrace, "# commands %d at frame %d: %d left out, %d moved the script otherwise, %d garages\n", round, gFrame,
			gOpSkipped, gOpWrong, CGarages::NumGarages);
	for(int32 i = 0; i < ARRAY_SIZE(models); i++)
		CStreaming::RequestModel(models[i], STREAMFLAGS_DONT_REMOVE);
	LeaveCarDoor(player);
	StartOpRound(player, round);
}

static void
RunMoreCall(int32 i)
{
	const char *args = aMoreCalls[i].args;
	if(aMoreCalls[i].command != NO_COMMAND)
		RunOpcode(aMoreCalls[i].command, args, i);
	else if(args[0] != '/')
		PrepareForCommands(args);
	else if(IsOpWanted(args))
		PrepareForCommands(strchr(args, ' ') + 1);
}

void
UpdateCommands(void)
{
	enum { ROUND_FRAMES = ARRAY_SIZE(aMoreCalls)/COMMANDS_A_FRAME + 2 };
	CPlayerPed *player = LivingPlayer();
	if(player == nil)
		return;
	static const bool nastyBefore = CGame::nastyGame;
	int32 step = ViewFrame() % ROUND_FRAMES;
	player->m_fHealth = 100.0f;
	if(step == 0){
		CGame::nastyGame = nastyBefore;
		StartCommandRound(player, ViewFrame() / ROUND_FRAMES);
		return;
	}
	gOpBase = player->GetPosition();
	int32 end = Min(step*COMMANDS_A_FRAME, (int32)ARRAY_SIZE(aMoreCalls));
	for(int32 i = (step - 1)*COMMANDS_A_FRAME; i < end; i++){
		RunMoreCall(i);
		HashCommandEffects();
	}
}

} // namespace harness

#endif
