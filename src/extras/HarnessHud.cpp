#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "HarnessForms.h"

namespace harness {

// "hud": everything that scripts put on the screen and on the radar: markers for a person, a car, an
// object, places and shops, near, beyond the edge, above and below, in all colours; messages of all
// kinds, the pager, a timer and a counter as number and bar, car names, texts and rectangles of the
// intro, low health and armour. One step every 50 frames.
bool gHud;
static int32 gBlips[NUMRADARBLIPS], gNumBlips;
enum { HUD_STEP = 50 };
// The last two script variables: the game asserts that timers and counters are among these.
#define HUD_TIMER ((CTheScripts::GetSizeOfVariableSpace() & ~3) - 8)
#define HUD_COUNTER ((CTheScripts::GetSizeOfVariableSpace() & ~3) - 4)

// A text that stays where it is: messages keep the pointer.
wchar*
HudText(int32 i)
{
	static const char *const texts[] = {
		"A plain message", "Message with numbers ~1~ and ~1~ and ~1~", "Message with ~a~ inside",
		"~r~Red ~g~green ~b~blue ~y~yellow ~p~purple ~l~black ~h~bright ~w~white", "Press ~k~~PED_FIREWEAPON~ to fire, ~k~~VEHICLE_HORN~ to sound the horn",
		"A long message that needs more than one line on the screen because it goes on and on with many words until it ends here",
		"MISSION PASSED! $~1~", "WASTED!", "Pager message: come and see me, there is work for you", "Pager says ~1~ of ~1~",
		"SECOND NAME", "FIRST NAME", "the string", "Line one~n~line two", "ODD JOB ~1~", "Help for the player: look here"
	};
	static wchar wide[ARRAY_SIZE(texts)][256];
	if(wide[i][0] == 0)
		AsciiToUnicode(texts[i], wide[i]);
	return wide[i];
}

static void
AddBlip(int32 blip, int32 k)
{
	if(blip == -1 || gNumBlips == ARRAY_SIZE(gBlips))
		return;
	CRadar::ChangeBlipScale(blip, 1 + k % 4);
	CRadar::ChangeBlipBrightness(blip, k / 2 % 2);
	gBlips[gNumBlips++] = blip;
}

static void
ClearBlips(void)
{
	for(int32 i = 0; i < gNumBlips; i++)
		CRadar::ClearBlip(gBlips[i]);
	gNumBlips = 0;
}

// `k`: the colour, the size and the brightness
static void
MarkEntity(eBlipType type, int32 handle, int32 k, eBlipDisplay shown)
{
	AddBlip(CRadar::SetEntityBlip(type, handle, k % 7, shown), k);
}

static CPed*
AddMarkedPed(CPlayerPed *player)
{
	CPed *ped = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 8.0f, 0.4f));
	if(ped)
		ped->CharCreatedBy = MISSION_CHAR; // stays
	return ped;
}

static CVehicle*
AddMarkedCar(CPlayerPed *player, float dist, int32 k, eBlipDisplay shown)
{
	CVehicle *car = SpawnParkedCar(MI_IDAHO, PlaceAround(player, dist, -0.5f));
	if(car){
		car->VehicleCreatedBy = MISSION_VEHICLE; // stays
		MarkEntity(BLIP_CAR, CPools::GetVehiclePool()->GetIndex(car), k, shown);
	}
	return car;
}

static void
MarkFirstObject(int32 k, eBlipDisplay shown)
{
	CObjectPool *pool = CPools::GetObjectPool();
	for(int32 i = 0; i < pool->GetSize(); i++)
		if(CObject *object = pool->GetSlot(i)){
			MarkEntity(BLIP_OBJECT, pool->GetIndex(object), k, shown);
			return;
		}
}

// one of nine places, near, further and far away, and above and below
static void
MarkPlace(CPlayerPed *player, int32 i, int32 round, eBlipDisplay shown)
{
	const float dist[] = { 15.0f, 60.0f, 400.0f };
	CVector pos = PlaceAround(player, dist[i % 3], i*0.7f) + CVector(0.0f, 0.0f, (i / 3 - 1)*20.0f);
	int32 blip = CRadar::SetCoordBlip(i % 2 ? BLIP_COORD : BLIP_CONTACT_POINT, pos, i == 8 ? 0x80FF40FF : i % 7, shown);
	AddBlip(blip, i);
	if(i % 3 == round % 3) // shops and the people who give missions
		CRadar::SetBlipSprite(blip, 1 + (round*3 + i) % (RADAR_SPRITE_WEAPON));
	if(blip != -1 && i == 4)
		CRadar::ChangeBlipColour(blip, (round + 3) % 7);
}

static const eBlipDisplay aShown[] = { BLIP_DISPLAY_BOTH, BLIP_DISPLAY_BLIP_ONLY, BLIP_DISPLAY_MARKER_ONLY };

static void
SetBlips(int32 round)
{
	CPlayerPed *player = FindPlayerPed();
	ClearBlips();
	eBlipDisplay shown = aShown[round % 3];
	CPed *ped = AddMarkedPed(player);
	if(ped)
		MarkEntity(BLIP_CHAR, CPools::GetPedPool()->GetIndex(ped), round, shown);
	AddMarkedCar(player, 14.0f, round + 1, shown);
	MarkFirstObject(round + 2, shown);
	for(int32 i = 0; i < 9; i++)
		MarkPlace(player, i, round, shown);
}

static void
SetIntroLine(int32 i, int32 step)
{
	intro_text_line &line = CTheScripts::IntroTextLines[i];
	line.m_fScaleX = 0.5f;
	line.m_fScaleY = 1.0f;
	line.m_fWrapX = 600.0f; // a text that starts beyond its edge never ends
	line.m_bTextBeforeFade = (step + i) % 2 == 0;
	line.m_bJustify = step % 3 == 0;
	line.m_bRightJustify = step % 3 == 1;
	line.m_bCentered = step % 3 == 2;
	line.m_bBackground = step % 2 == 0;
	line.m_bBackgroundOnly = step % 4 == 0;
	line.m_bTextProportional = step % 4 != 1;
	line.m_sBackgroundColor = CRGBA(20, 40, 60, 128);
	line.m_nFont = step % 3;
	line.m_fAtX = 200.0f;
	line.m_fAtY = 100.0f + 100.0f*i;
	CMessages::WideStringCopy(line.m_Text, HudText(i ? 13 : 5), 200);
}

static void
SetIntroRectangle(int32 i, int32 step)
{
	intro_script_rectangle &rect = CTheScripts::IntroRectangles[i];
	rect.m_bIsUsed = true;
	rect.m_bBeforeFade = (step + i) % 2 == 0;
	rect.m_nTextureId = -1;
	rect.m_sRect = CRect(50.0f + 60*i, 90.0f, 100.0f + 60*i, 50.0f);
	rect.m_sColor = CRGBA(200, 100, 50, 200);
}

struct HudStep
{
	int32 step;
	uint16 flag;
};
static char gKills[] = "KILLS", gNoName[] = "";

static int32&
ScriptVariable(int32 offset)
{
	return *(int32*)&CTheScripts::ScriptSpace[offset];
}

// one of these every HUD_STEP frames
static void (*const aHudActs[])(const HudStep &hud) = {
	[](const HudStep &hud) {
		CMessages::AddMessage(HudText(0), 1000, hud.flag);
		CMessages::AddMessage(HudText(3), 1000, hud.flag);
		ScriptVariable(HUD_TIMER) = 4000;
		CUserDisplay::OnscnTimer.AddClock(HUD_TIMER, hud.step % 48 ? gNoName : gKills);
	},
	[](const HudStep &hud) {
		Say<CMessages>(NumberedMessage{ HudText(1), 800, hud.flag, { 1, 22, 333 } }, 0);
		CMessages::AddMessageSoon(HudText(5), 900, hud.flag);
		SaySoon<CMessages>(NumberedMessage{ HudText(1), 900, hud.flag, { 5, 6, 7 } }, 0);
	},
	[](const HudStep &hud) { SayAtOnce<CMessages>(NumberedMessage{ HudText(1), 700, hud.flag, { 4, 5, 6 } }, 0); },
	[](const HudStep &hud) { CMessages::AddMessageWithString(HudText(2), 700, hud.flag, HudText(12)); },
	[](const HudStep &hud) {
		CMessages::AddMessageJumpQWithString(HudText(2), 700, hud.flag, HudText(12));
		CUserDisplay::OnscnTimer.AddCounter(HUD_COUNTER, COUNTER_DISPLAY_NUMBER, gKills);
	},
	[](const HudStep &hud) { CMessages::AddMessageJumpQ(HudText(4), 900, hud.flag); },
	[](const HudStep &) { SayBig<CMessages>(NumberedMessage{ HudText(6), 1500, 0, { 5000, -1, -1 } }, 0); },
	[](const HudStep &) {
		CMessages::ClearThisPrint(HudText(4));
		CMessages::ClearThisPrint(HudText(0));
		CUserDisplay::OnscnTimer.ClearCounter(HUD_COUNTER);
	},
	[](const HudStep &) { CMessages::AddBigMessage(HudText(7), 1200, 2); },
	[](const HudStep &hud) {
		CUserDisplay::Pager.AddMessage(HudText(8), 120, 1, 0);
		PageNumbers<CPager>(NumberedPage{ HudText(9), { 3, 9 }, 120, 2, 0 }, 0);
		CUserDisplay::OnscnTimer.AddCounter(HUD_COUNTER, COUNTER_DISPLAY_BAR, hud.step % 48 < 24 ? gKills : gNoName);
	},
	[](const HudStep &) { CHud::SetHelpMessage(HudText(15), false); },
	[](const HudStep &) { CHud::SetHelpMessage(HudText(4), true); },
	[](const HudStep &) { CMessages::AddBigMessage(HudText(13), 1200, 1); },
	[](const HudStep &) {
		CMessages::AddBigMessageQ(HudText(0), 500, 1);
		SayBigLater<CMessages>(NumberedMessage{ HudText(14), 500, 1, { 3, -1, -1 } }, 0);
	},
	[](const HudStep &) { CMessages::AddBigMessage(HudText(14), 900, 3); },
	[](const HudStep &) { CMessages::AddBigMessage(HudText(0), 900, 4); },
	[](const HudStep &) { SayBig<CMessages>(NumberedMessage{ HudText(14), 900, 5, { 12, -1, -1 } }, 0); },
	[](const HudStep &) {
		CMessages::ClearThisBigPrint(HudText(14));
		CMessages::ClearThisBigPrint(HudText(0));
	},
	[](const HudStep &) { CUserDisplay::Pager.AddMessage(HudText(0), 60, 0, 0); },
	[](const HudStep &) {
		ScriptVariable(HUD_TIMER) = 90000;
		CUserDisplay::OnscnTimer.AddClock(HUD_TIMER, gKills);
	},
	[](const HudStep &) { StartFrenzy<CDarkel>(NewFrenzy{ WEAPONTYPE_UZI, 8000, 3, { -1, -1, -1, -1 }, HudText(0), true, false }, 0); },
	[](const HudStep &) {
		CUserDisplay::OnscnTimer.ClearClock(HUD_TIMER);
		CUserDisplay::OnscnTimer.ClearCounter(HUD_COUNTER);
	},
	[](const HudStep &) { CMessages::ClearMessages(); },
	[](const HudStep &) {
		CDarkel::ResetOnPlayerDeath();
		CMessages::ClearAllMessagesDisplayedByGame();
	},
};

static void
ShowIntro(int32 step)
{
	for(int32 i = 0; i < 2; i++){
		SetIntroLine(i, step);
		SetIntroRectangle(i, step);
	}
}

static void
StartHudStep(CPlayerPed *player, int32 step)
{
	if(step % 6 == 0)
		SetBlips(step / 6);
	CHud::m_ItemToFlash = step % 10;
	player->m_fHealth = step % 4 == 3 ? 7.0f : 90.0f;
	player->m_fArmour = step % 3 == 0 ? 0.0f : 55.0f;
	ScriptVariable(HUD_COUNTER) = step * 7 % 120;
	aHudActs[step % ARRAY_SIZE(aHudActs)]({ step, (uint16)(step % 3) });
}

void
NextHud(void)
{
	int32 t = ViewFrame(), step = t / HUD_STEP;
	CPlayerPed *player = FindPlayerPed();
	if(t < 0 || player == nil)
		return;
	// a name again and again, as CCurrentVehicle does, and the lines and rectangles of the intro
	if(step % 6 < 4)
		CHud::SetVehicleName(HudText(step % 6 < 2 ? 11 : 10));
	if(step % 5 == 1 || step % 5 == 2)
		ShowIntro(step);
	if(t % HUD_STEP == 0)
		StartHudStep(player, step);
}

// "icons": a car, a person (on foot or in the car) and an object, each marked on the radar with the
// icon of a bomb shop, a save place, a spray shop and a weapon shop in turn; also with the scripts'
// debug switch on, which draws the markers in the world. And drops of rain on the screen.
bool gIcons;
enum { ICON_STEP = 60 };

static void
SetIcons(int32 round)
{
	static const int32 aIcons[] = { RADAR_SPRITE_BOMB, RADAR_SPRITE_SAVE, RADAR_SPRITE_SPRAY, RADAR_SPRITE_WEAPON };
	CPlayerPed *player = FindPlayerPed();
	ClearBlips();
	CTheScripts::DbgFlag = round % 2 == 1;
	eBlipDisplay shown = aShown[round / 2 % 3];
	CVehicle *car = AddMarkedCar(player, 14.0f + round % 3 * 40.0f, round, shown);
	if(CPed *ped = AddMarkedPed(player)){
		if(car && round % 3 == 1)
			ped->WarpPedIntoCar(car);
		MarkEntity(BLIP_CHAR, CPools::GetPedPool()->GetIndex(ped), round + 1, shown);
	}
	MarkFirstObject(round + 2, shown);
	AddBlip(CRadar::SetCoordBlip(BLIP_COORD, PlaceAround(player, 30.0f, 1.0f), (round + 3) % 7, shown), round + 3);
	if(round % 9 == 8)
		return; // and without an icon
	for(int32 i = 0; i < gNumBlips; i++)
		CRadar::SetBlipSprite(gBlips[i], aIcons[(round + i) % ARRAY_SIZE(aIcons)]);
}

void
NextIcons(void)
{
	int32 t = ViewFrame();
	if(t < 0 || FindPlayerPed() == nil)
		return;
	if(t % ICON_STEP == 0)
		SetIcons(t / ICON_STEP);
	if(t % 5 == 0)
		CParticle::AddParticle(PARTICLE_RAINDROP_2D, CVector(40.0f + t * 7 % 500, 30.0f + t * 11 % 350, 0.0f), CVector(0.0f, 0.0f, 0.0f), nil,
			0.7f, 0, t % 10 == 0 ? 0 : t % 360, 0, 200);
}

static void
AddRoute(int16 route, CVector pos)
{
	static bool added;
	if(added)
		return;
	added = true;
	for(int32 i = 0; i < 4; i++)
		CRouteNode::AddRoutePoint(route, pos + CVector(i & 1 ? 8.0f : 0.0f, i & 2 ? 8.0f : 0.0f, 0.0f));
}

struct Act
{
	eObjective objective;
	CPed *ped;
	CPlayerPed *player;
};

static void
ActWithCar(const Act &act)
{
	bool iceCream = act.objective == OBJECTIVE_BUY_ICE_CREAM;
	CVehicle *car = SpawnParkedCar(iceCream ? MI_MRWHOOP : MI_IDAHO, PlaceAround(act.player, 12.0f, 0.3f));
	if(car == nil)
		return;
	if(iceCream || act.objective == OBJECTIVE_SOLICIT_VEHICLE)
		car->SetUpDriver();
	act.ped->SetObjective(act.objective, car);
}

static void
ActInArea(const Act &act)
{
	act.ped->SetObjective(act.objective, PlaceAround(act.player, 15.0f, 0.3f), 2.0f);
}

static void
ActNearCar(const Act &act)
{
	SpawnParkedCar(act.objective == OBJECTIVE_HAIL_TAXI ? MI_TAXI : MI_IDAHO, PlaceAround(act.player, 12.0f, -0.3f));
	act.ped->SetObjective(act.objective);
}

static void
ActWithVictim(const Act &act)
{
	CPed *victim = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(act.player, 10.0f, 0.0f));
	if(victim)
		act.ped->SetObjective(act.objective, victim);
}

static void
ActOnSpot(const Act &act)
{
	act.ped->SetObjective(act.objective, act.ped->GetPosition(), 5.0f);
}

static void
ActOnRoute(const Act &act)
{
	AddRoute(1, act.player->GetPosition());
	act.ped->SetObjective(act.objective, 1, PEDROUTE_GO_TO_START_WHEN_DONE);
}

static void
StartAct(const Act &act)
{
	static const struct { eObjective objective; void (*start)(const Act &act); } starts[] = {
		{ OBJECTIVE_STEAL_ANY_CAR, ActNearCar }, { OBJECTIVE_HAIL_TAXI, ActNearCar },
		{ OBJECTIVE_MUG_CHAR, ActWithVictim }, { OBJECTIVE_GUARD_SPOT, ActOnSpot },
		{ OBJECTIVE_GOTO_AREA_ON_FOOT, ActInArea }, { OBJECTIVE_RUN_TO_AREA, ActInArea }, { OBJECTIVE_GOTO_AREA_ANY_MEANS, ActInArea },
		{ OBJECTIVE_FOLLOW_ROUTE, ActOnRoute },
		{ OBJECTIVE_ENTER_CAR_AS_DRIVER, ActWithCar }, { OBJECTIVE_ENTER_CAR_AS_PASSENGER, ActWithCar }, { OBJECTIVE_BUY_ICE_CREAM, ActWithCar },
		{ OBJECTIVE_SOLICIT_VEHICLE, ActWithCar }, { OBJECTIVE_DESTROY_CAR, ActWithCar }, { OBJECTIVE_FLEE_CAR, ActWithCar }
	};
	for(const auto &s : starts)
		if(s.objective == act.objective){
			s.start(act);
			return;
		}
	act.ped->SetObjective(act.objective, act.player);
}

void
NextAct(void)
{
	CPlayerPed *player = PlayerOnFoot();
	if(player == nil)
		return;
	eObjective act = gActs[gActNo % gNumActs];
	bool criminal = act == OBJECTIVE_STEAL_ANY_CAR || act == OBJECTIVE_MUG_CHAR;
	CPed *ped = SpawnPed(criminal ? PEDTYPE_CRIMINAL : PEDTYPE_CIVMALE, criminal ? MI_CRIMINAL01 : MI_MALE01,
		PlaceAround(player, 6.0f, (gActNo % 3 - 1)*0.6f));
	if(ped == nil)
		return; // no room: the same one again next time
	gActNo++;
	StartAct({ act, ped, player });
}

// "words": every 375 frames, in turn as in the English, French, German, Spanish and Italian game: the result of a mission
// that stays until it fades out, a picture of a script, the names of a place and a car while no message is there, the
// words for a dead player, and the sight of the gun in a car. In between a hydrant is hit twice.
static void
SetWordsLanguage(int32 lang)
{
	enum { NUM_LANGUAGES = 5 };
	static const int32 languages[NUM_LANGUAGES] = { CMenuManager::LANGUAGE_AMERICAN, CMenuManager::LANGUAGE_FRENCH, CMenuManager::LANGUAGE_GERMAN,
		CMenuManager::LANGUAGE_SPANISH, CMenuManager::LANGUAGE_ITALIAN };
	// only what the display asks for; the texts stay as they are
	lang %= NUM_LANGUAGES;
	CGame::frenchGame = lang == 1;
	CGame::germanGame = lang == 2;
	FrontEndMenuManager.m_PrefsLanguage = languages[lang];
}

static void
SetWordsPicture(int32 round, int32 step)
{
	intro_script_rectangle &rect = CTheScripts::IntroRectangles[0];
	rect.m_bIsUsed = step >= 20 && step < 60;
	rect.m_bBeforeFade = true;
	rect.m_nTextureId = round & 1 ? 0 : -1;
	rect.m_sRect = CRect(50.0f + step, 90.0f, 100.0f + 2*step, 50.0f);
	rect.m_sColor = CRGBA(200, 100, 50, 200);
	DebugCamMode = step >= 330 && step < 370 ? CCam::MODE_1STPERSON_RUNABOUT : CCam::MODE_NONE;
}

static void
ShowWords(int32 round, int32 step)
{
	static const int32 names[] = { 5, 7, 10, 11, 12 };
	switch(step){
	case 0:
		CMessages::ClearAllMessagesDisplayedByGame();
		CMessages::AddBigMessage(HudText(7), 7000, 0);
		break;
	case 150: HitHydrantTwice(FindPlayerPed()); break;
	case 280: CMessages::ClearAllMessagesDisplayedByGame(); break;
	case 285:
		CHud::SetZoneName(HudText(names[round % ARRAY_SIZE(names)]));
		CHud::SetVehicleName(HudText(names[(round + 1) % ARRAY_SIZE(names)]));
		break;
	case 320: CMessages::AddBigMessage(HudText(7), 1500, 2); break;
	default: break;
	}
}

void
UpdateWords(void)
{
	enum { WORDS_FRAMES = 375 };
	int32 frame = ViewFrame();
	if(frame < 0 || FindPlayerPed() == nil)
		return;
	int32 round = frame / WORDS_FRAMES, step = frame % WORDS_FRAMES;
	SetWordsLanguage(round);
	SetWordsPicture(round, step);
	ShowWords(round, step);
	bool told = step == 0 || step == 275;
	if(gTrace && told)
		fprintf(gTrace, "# words %d %d at frame %d: result %d\n", round, step, gFrame, CHud::m_BigMessage[0][0] != 0);
}

// "voices": use it with "freeroam". What every kind of ped says to every event: each frame asks the audio code for the
// samples of one ped model, or of one of the special characters, by the name of the model. The player and a ped nearby
// make the same sounds in turn, so that the comments also go through the queue.
enum { NUM_VOICE_MODELS = MI_LAST_PED - MI_COP + 1 };
static const char *const aSpecialVoices[] = { "eight", "eight2", "frankie", "misty", "ojg", "ojg_p", "cat", "bomber", "s_guard", "chunky", "asuka", "maria", "tony" };

static void
AskVoices(CPed *ped, int32 model, const char *name)
{
	CBaseModelInfo *info = CModelInfo::GetModelInfo(model);
	if(info == nil)
		return;
	char nameBefore[MAX_MODEL_NAME];
	int16 modelBefore = ped->m_modelIndex;
	int32 entityBefore = AudioManager.m_sQueueSample.m_nEntityIndex;
	memcpy(nameBefore, info->GetModelName(), sizeof(nameBefore));
	if(name)
		info->SetModelName(name);
	ped->m_modelIndex = model;
	AudioManager.m_sQueueSample.m_nEntityIndex = gFrame & 3; // picks one of the random numbers
	for(int32 sound = SOUND_PED_DEATH; sound <= SOUND_INJURED_PED_MALE_PRISON; sound++)
		gVoiceHash.I32(AudioManager.GetPedCommentSfx(ped, sound));
	AudioManager.m_sQueueSample.m_nEntityIndex = entityBefore;
	ped->m_modelIndex = modelBefore;
	memcpy(info->GetModelName(), nameBefore, sizeof(nameBefore));
}

static bool
CanSpeak(CPed *ped, CPlayerPed *player)
{
	return ped && !ped->IsPlayer() && !((ped->GetPosition() - player->GetPosition()).Magnitude() > 40.0f);
}

static CPed*
FindSpeaker(CPlayerPed *player)
{
	CPedPool *pool = CPools::GetPedPool();
	for(int32 i = pool->GetSize() - 1; i >= 0; i--)
		if(CanSpeak(pool->GetSlot(i), player))
			return pool->GetSlot(i);
	return nil;
}

static void
AskVoicesOfStep(CPed *ped, int32 step)
{
	if(step < NUM_VOICE_MODELS)
		AskVoices(ped, MI_COP + step, nil);
	else
		AskVoices(ped, MI_SPECIAL01 + step % 4, aSpecialVoices[step - NUM_VOICE_MODELS]);
}

static void
MakePedSound(CPed *ped, int32 no)
{
	static const uint16 sounds[] = { SOUND_PED_DEATH, SOUND_PED_DAMAGE, SOUND_PED_HIT, SOUND_PED_LAND, SOUND_PED_BULLET_HIT, SOUND_PED_BURNING,
		SOUND_PED_HANDS_UP, SOUND_PED_CHAT, SOUND_PED_FLEE_SPRINT, SOUND_AMMUNATION_WELCOME_1, SOUND_AMMUNATION_WELCOME_2, SOUND_AMMUNATION_WELCOME_3,
		SOUND_FALL_LAND, SOUND_FALL_COLLAPSE, SOUND_WEAPON_HIT_PED, SOUND_WEAPON_BAT_ATTACK, SOUND_SPLASH, SOUND_FIGHT_PUNCH_33,
		SOUND_WEAPON_AK47_BULLET_ECHO, SOUND_WEAPON_FLAMETHROWER_FIRE };
	DMAudio.PlayOneShot(ped->m_audioEntityId, sounds[no % ARRAY_SIZE(sounds)], 60.0f);
}

static void
WriteSpeaker(int32 round, CPed *ped)
{
	if(gTrace)
		fprintf(gTrace, "# voices %d at frame %d: %s\n", round, gFrame, ped ? "a ped speaks" : "nobody there");
}

void
UpdateVoices(void)
{
	enum { VOICE_FRAMES = NUM_VOICE_MODELS + ARRAY_SIZE(aSpecialVoices) };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil)
		return;
	CPed *ped = FindSpeaker(player);
	int32 step = frame % VOICE_FRAMES;
	if(step == 0)
		WriteSpeaker(frame / VOICE_FRAMES, ped);
	if(ped == nil)
		return;
	AskVoicesOfStep(ped, step);
	if(frame % 8 == 0)
		MakePedSound(frame % 16 ? (CPed*)player : ped, frame / 8);
}

} // namespace harness

#endif
