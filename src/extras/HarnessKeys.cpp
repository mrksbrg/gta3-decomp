#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

int32 aActionWeights[NUM_ACTIONS] = { 1, 4, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0 };

GenState gGen;

static uint32
GenNext(void)
{
	gGen.s ^= gGen.s >> 12;
	gGen.s ^= gGen.s << 25;
	gGen.s ^= gGen.s >> 27;
	return (uint32)((gGen.s * 0x2545F4914F6CDD1DULL) >> 32);
}

int32
GenRange(int32 lo, int32 hi)
{
	return lo + (int32)(GenNext() % (uint32)(hi - lo + 1));
}

static void
GenNewSegment(void)
{
	int32 total = 0;
	for(int32 i = 0; i < NUM_ACTIONS; i++)
		total += aActionWeights[i];
	int32 r = GenRange(0, total - 1);
	gGen.action = 0;
	while(r >= aActionWeights[gGen.action]){
		r -= aActionWeights[gGen.action];
		gGen.action++;
	}
	gGen.remaining = GenRange(10, 120);
	gGen.age = 0;
	gGen.stickX = (int16)GenRange(-128, 128);
	gGen.stickY = (int16)GenRange(-128, 0);
	gGen.mouseX = (float)GenRange(-15, 15);
	gGen.mouseY = (float)GenRange(-3, 3);
}

// Menu mode ("menu" scenario modifier): single taps of the buttons the menu reads,
// each followed by a few idle frames so it sees a press and a release.
bool gMenuMode;

enum eHarnessMenuAction
{
	MACT_IDLE, MACT_UP, MACT_DOWN, MACT_LEFT, MACT_RIGHT, MACT_SELECT, MACT_BACK, MACT_BACK2, MACT_START,
	NUM_MENU_ACTIONS
};
static const int32 aMenuActionWeights[NUM_MENU_ACTIONS] = { 2, 3, 3, 2, 2, 3, 2, 1, 1 };

static void
GenMenuFrame(CControllerState &pad)
{
	if(gGen.remaining <= 0){
		int32 total = 0;
		for(int32 i = 0; i < NUM_MENU_ACTIONS; i++)
			total += aMenuActionWeights[i];
		int32 r = GenRange(0, total - 1);
		gGen.action = 0;
		while(r >= aMenuActionWeights[gGen.action]){
			r -= aMenuActionWeights[gGen.action];
			gGen.action++;
		}
		gGen.remaining = GenRange(3, 20);
		gGen.age = 0;
	}
	gGen.remaining--;
	bool tap = gGen.age < 1;
	gGen.age++;
	if(!tap)
		return;
	switch(gGen.action){
	case MACT_UP: pad.DPadUp = 255; break;
	case MACT_DOWN: pad.DPadDown = 255; break;
	case MACT_LEFT: pad.DPadLeft = 255; break;
	case MACT_RIGHT: pad.DPadRight = 255; break;
	case MACT_SELECT: pad.Cross = 255; break;
	case MACT_BACK: pad.Triangle = 255; break;
	case MACT_BACK2: pad.Circle = 255; break;
	case MACT_START: pad.Start = 255; break;
	}
}

// "menu=tour": every page of the menu that can be opened without a memory card or another player,
// each for a while with random buttons, keys, mouse positions and clicks. Nothing is chosen on
// the pages that would end the game or start another one; the settings are never written, and the
// saves go to the run's own folder.
bool gTour;
CKeyboardState gKeys, gKeysBefore; // what InjectInput gives to the game as the keyboard
bool gUseKeys;
static const int16 aTourPages[] = {
	MENUPAGE_PAUSE_MENU, MENUPAGE_STATS, MENUPAGE_BRIEFS, MENUPAGE_MAP, MENUPAGE_OPTIONS,
	MENUPAGE_KEYBOARD_CONTROLS, MENUPAGE_SKIN_SELECT, MENUPAGE_SOUND_SETTINGS, MENUPAGE_DISPLAY_SETTINGS,
	MENUPAGE_GRAPHICS_SETTINGS, MENUPAGE_CONTROLLER_PC, MENUPAGE_CONTROLLER_SETTINGS, MENUPAGE_MOUSE_CONTROLS,
	MENUPAGE_DETECT_JOYSTICK, MENUPAGE_LANGUAGE_SETTINGS, MENUPAGE_NEW_GAME, MENUPAGE_CHOOSE_LOAD_SLOT,
	MENUPAGE_CHOOSE_DELETE_SLOT, MENUPAGE_MISSION_RETRY, MENUPAGE_SAVE_FAILED, MENUPAGE_LOAD_FAILED,
	MENUPAGE_DELETE_FAILED, MENUPAGE_KEYBOARD_CONTROLS, MENUPAGE_SKIN_SELECT
};
enum { TOUR_FRAMES = 110 }; // on each page

static void
OpenTourPage(int32 page)
{
	CMenuManager &menu = FrontEndMenuManager;
	pControlEdit = nil;
	pEditString = nil;
	menu.m_bWaitingForNewKeyBind = false;
	menu.m_bStartWaitingForKeyBind = false;
	menu.ThingsToDoBeforeGoingBack();
	if(page == MENUPAGE_SKIN_SELECT){ // as the menu's own entry does
		CPlayerSkin::BeginFrontendSkinEdit();
		menu.m_bSkinsEnumerated = false;
	}
	menu.m_nPrevScreen = menu.m_nCurrScreen;
	menu.m_nCurrScreen = page;
	menu.m_nCurrOption = 0;
	menu.m_nSelectedListRow = 0;
	menu.m_nFirstVisibleRowOnList = 0;
	menu.m_nScrollbarTopMargin = 0;
	menu.m_nTotalListRow = 0;
	while(menu.m_nTotalListRow < NUM_MENUROWS && aScreens[page].m_aEntries[menu.m_nTotalListRow].m_Action != MENUACTION_NOTHING)
		menu.m_nTotalListRow++;
	menu.m_nCurrExLayer = HOVEROPTION_LIST;
	menu.m_nMenuFadeAlpha = 0;
}

static void
GenTourFrame(CControllerState &pad, CMouseControllerState &mouse)
{
	CMenuManager &menu = FrontEndMenuManager;
	gKeys.Clear();
	int32 frame = gFrame - gScenarioFrame - 20; // the menu needs some frames to open
	if(frame < 0)
		return;
	if(!menu.m_bMenuActive){
		if(frame % 10 == 0)
			menu.RequestFrontEndStartUp();
		return;
	}
	if(frame % TOUR_FRAMES == 0){
		OpenTourPage(aTourPages[(frame / TOUR_FRAMES) % ARRAY_SIZE(aTourPages)]);
		return;
	}
	if(frame % 4 != 0)
		return; // a press needs a release
	int32 page = menu.m_nCurrScreen;
	bool choose = page != MENUPAGE_EXIT && page != MENUPAGE_NEW_GAME_RELOAD && page != MENUPAGE_MISSION_RETRY &&
		page != MENUPAGE_START_MENU && page != MENUPAGE_LOADING_IN_PROGRESS;
	int32 what = GenRange(0, 23);
	if(menu.m_bWaitingForNewKeyBind && what < 12)
		what = 12 + what / 2;
	switch(what){
	case 0: case 1: case 2: pad.DPadDown = 255; break;
	case 3: pad.DPadUp = 255; break;
	case 4: case 5: pad.DPadRight = 255; break;
	case 6: pad.DPadLeft = 255; break;
	case 7: case 8: if(choose) pad.Cross = 255; break;
	case 9: gKeys.TAB = 255; break;
	case 10: gKeys.PGDN = 255; break;
	case 11: gKeys.PGUP = 255; break;
	case 12: if(choose) gKeys.ENTER = 255; break;
	case 13: gKeys.BACKSP = 255; break;
	case 14: gKeys.VK_KEYS['A' + GenRange(0, 25)] = 255; break;
	case 15: { // not F12: it saves a picture in the game's folder
		int32 f = GenRange(0, 11);
		if(f != 11)
			gKeys.F[f] = 255;
		break;
	}
	case 16: gKeys.NUM5 = 255; break;
	case 17: mouse.WHEELDN = true; break;
	case 18: mouse.WHEELUP = true; break;
	case 19: mouse.RMB = true; break;
	default:
		// the mouse moves first and clicks the next time
		if(GenRange(0, 2) == 0 && choose)
			mouse.LMB = true;
		else{
			menu.m_nMouseTempPosX = GenRange(0, RsGlobal.maximumWidth - 1);
			menu.m_nMouseTempPosY = GenRange(0, RsGlobal.maximumHeight - 1);
		}
		break;
	}
}

// "menu=rare": first the pages that nobody can open any more, or only for a moment, then two pages with rows that
// show every value of the settings, also the values that cannot be chosen here. On the first pages only the choice moves.
bool gMenuRare;
struct tRareRow
{
	int32 action;
	const char *name;
	int32 target;
};
static const tRareRow aRareRows[][NUM_MENUROWS - 1] = {
	{
		{ MENUACTION_CHANGEMENU, "FEM_SL1", MENUPAGE_MULTIPLAYER_MAP },
		{ MENUACTION_CHANGEMENU, "FEM_SL2", MENUPAGE_MULTIPLAYER_MODE },
		{ MENUACTION_WIDESCREEN, "FED_WIS", MENUPAGE_NONE },
		{ MENUACTION_RADIO, "FEA_RSS", MENUPAGE_NONE },
		{ MENUACTION_CTRLVIBRATION, "FEC_VIB", MENUPAGE_NONE },
		{ MENUACTION_CTRLCONFIG, "FEC_CCF", MENUPAGE_NONE },
		{ MENUACTION_CTRLDISPLAY, "FEC_CDP", MENUPAGE_NONE },
		{ MENUACTION_CTRLMETHOD, "FET_CME", MENUPAGE_NONE },
	},
	{
		{ MENUACTION_SPEAKERCONF, "FEA_SPK", MENUPAGE_NONE },
		{ MENUACTION_AUDIOHW, "FEA_3DH", MENUPAGE_NONE },
		{ MENUACTION_DYNAMICACOUSTIC, "FET_DAM", MENUPAGE_NONE },
		{ MENUACTION_FRAMESYNC, "FEM_VSC", MENUPAGE_NONE },
		{ MENUACTION_FRAMELIMIT, "FEM_FRM", MENUPAGE_NONE },
		{ MENUACTION_TRAILS, "FED_TRA", MENUPAGE_NONE },
		{ MENUACTION_SUBTITLES, "FED_SUB", MENUPAGE_NONE },
		{ MENUACTION_INVVERT, "FEC_IVV", MENUPAGE_NONE },
		{ MENUACTION_MOUSESTEER, "FET_MST", MENUPAGE_NONE },
		{ MENUACTION_SCREENRES, "FED_RES", MENUPAGE_NONE },
	},
	{
		{ MENUACTION_SETDBGFLAG, "FED_DFL", MENUPAGE_NONE },
		{ MENUACTION_SWITCHBIGWHITEDEBUGLIGHT, "FED_DLS", MENUPAGE_NONE },
		{ MENUACTION_PEDROADGROUPS, "FED_SPR", MENUPAGE_NONE },
		{ MENUACTION_CARROADGROUPS, "FED_SCR", MENUPAGE_NONE },
		{ MENUACTION_COLLISIONPOLYS, "FED_SCP", MENUPAGE_NONE },
		{ MENUACTION_SHOWCULL, "FED_SCZ", MENUPAGE_NONE },
		{ MENUACTION_SHOWHEADBOB, "FEC_GSL", MENUPAGE_NONE },
	},
};
static const int16 aRarePages[] = { // without the pages that save, load or delete as soon as they open
	MENUPAGE_LOAD_SLOT_CONFIRM, MENUPAGE_SAVE_OVERWRITE_CONFIRM, MENUPAGE_EXIT, MENUPAGE_START_MENU,
	MENUPAGE_DELETE_SLOT_CONFIRM, MENUPAGE_NEW_GAME_RELOAD, MENUPAGE_DELETING_IN_PROGRESS, MENUPAGE_DEBUG_MENU,
	MENUPAGE_MEMORY_CARD_DEBUG, MENUPAGE_MULTIPLAYER_MAIN, MENUPAGE_SAVE, MENUPAGE_NO_MEMORY_CARD_2,
	MENUPAGE_CHOOSE_SAVE_SLOT, MENUPAGE_MULTIPLAYER_MAP, MENUPAGE_MULTIPLAYER_CONNECTION,
	MENUPAGE_MULTIPLAYER_FIND_GAME, MENUPAGE_MULTIPLAYER_MODE, MENUPAGE_MULTIPLAYER_CREATE,
	MENUPAGE_MULTIPLAYER_START, MENUPAGE_SKIN_SELECT_OLD, MENUPAGE_CONTROLLER_PC_OLD1, MENUPAGE_CONTROLLER_PC_OLD2,
	MENUPAGE_CONTROLLER_PC_OLD3, MENUPAGE_CONTROLLER_PC_OLD4, MENUPAGE_CONTROLLER_DEBUG, MENUPAGE_SAVE_SUCCESSFUL,
	MENUPAGE_DELETE_SUCCESS, MENUPAGE_LOAD_FAILED_2, MENUPAGE_CHOOSE_MODE, MENUPAGE_OPTIONS
};
enum {
	RARE_PAGE_FRAMES = 24, RARE_ROWS_FRAMES = 260, RARE_VALUE_FRAMES = 100,
	RARE_PAGES_END = RARE_PAGE_FRAMES * 2 * (int32)ARRAY_SIZE(aRarePages), // once in the game, once as before a game
	RARE_ROWS_PAGE = MENUPAGE_MULTIPLAYER_CREATE // has no rows of its own
};

static void
OpenRareRows(int32 set)
{
	for(int32 i = 0; i < NUM_MENUROWS; i++){
		CMenuScreenCustom::CMenuEntry &entry = aScreens[RARE_ROWS_PAGE].m_aEntries[i];
		memset(&entry, 0, sizeof(entry));
		if(i >= NUM_MENUROWS - 1 || aRareRows[set][i].name == nil)
			continue;
		entry.m_Action = aRareRows[set][i].action;
		strcpy(entry.m_EntryName, aRareRows[set][i].name);
		entry.m_TargetMenu = aRareRows[set][i].target;
	}
	OpenTourPage(RARE_ROWS_PAGE);
}

static void
SetRareValues(int32 n)
{
	CMenuManager &menu = FrontEndMenuManager;
	CMenuManager::m_SelectedMap = n % 9; // 8 and more have no name
	CMenuManager::m_SelectedGameType = (n + 4) % 9;
	CMenuManager::m_PrefsUseWideScreen = n % AR_MAX;
	CMenuManager::m_PrefsRadioStation = n % (USERTRACK + 2);
	CMenuManager::m_PrefsSpeakers = n % 4;
	CMenuManager::m_PrefsUseVibration = n & 1;
	CMenuManager::m_DisplayControllerOnFoot = n >> 1 & 1;
	CMenuManager::m_PrefsVsyncDisp = n & 1;
	CMenuManager::m_PrefsShowSubtitles = n >> 1 & 1;
	CMenuManager::m_ControlMethod = n >> 2 & 1;
	menu.m_nPrefsAudio3DProviderIndex = n % 3 == 0 ? -1 : 0;
	menu.m_nCurrOption = n % 7;
}

static void
GenRareFrame(CControllerState &pad)
{
	CMenuManager &menu = FrontEndMenuManager;
	int32 frame = gFrame - gScenarioFrame - 20; // the menu needs some frames to open
	if(frame < 0)
		return;
	if(!menu.m_bMenuActive){
		if(frame % 10 == 0)
			menu.RequestFrontEndStartUp();
		return;
	}
	if(frame < RARE_PAGES_END){
		int32 page = aRarePages[frame / RARE_PAGE_FRAMES % ARRAY_SIZE(aRarePages)];
		if(frame % RARE_PAGE_FRAMES == 0){
			OpenTourPage(page);
			menu.m_bGameNotLoaded = frame >= RARE_PAGES_END / 2;
			menu.m_nCurrSaveSlot = 0;
			if(page == MENUPAGE_SAVE_OVERWRITE_CONFIRM)
				PcSaveHelper.PopulateSlotInfo(); // as the menu's own entry does
		}else if(frame % 6 == 3)
			pad.DPadDown = 255;
		// as while a key is awaited, but none is read
		if(page >= MENUPAGE_CONTROLLER_PC_OLD1 && page <= MENUPAGE_CONTROLLER_DEBUG && frame % RARE_PAGE_FRAMES >= 12)
			menu.m_bWaitingForNewKeyBind = menu.m_bStartWaitingForKeyBind = true;
		return;
	}
	menu.m_bGameNotLoaded = false;
	frame -= RARE_PAGES_END;
	if(frame % RARE_ROWS_FRAMES == 0 || menu.m_nCurrScreen != RARE_ROWS_PAGE){
		OpenRareRows(frame / RARE_ROWS_FRAMES % ARRAY_SIZE(aRareRows));
		return;
	}
	// first the values are set, then every row gets left, right and cross
	frame %= RARE_ROWS_FRAMES;
	if(frame < RARE_VALUE_FRAMES){
		if(frame % 5 == 0)
			SetRareValues(frame / 5);
		return;
	}
	frame -= RARE_VALUE_FRAMES;
	int32 row = frame / 16;
	if(aScreens[RARE_ROWS_PAGE].m_aEntries[row].m_Action == MENUACTION_NOTHING)
		return;
	menu.m_nCurrOption = row;
	int32 action = aScreens[RARE_ROWS_PAGE].m_aEntries[row].m_Action;
	switch(frame % 16){
	case 2: // from the first value to the last
		CMenuManager::m_PrefsRadioStation = HEAD_RADIO;
		CMenuManager::m_PrefsUseWideScreen = AR_AUTO;
		break;
	case 4: pad.DPadLeft = 255; break;
	case 6: // and back
		CMenuManager::m_PrefsRadioStation = USERTRACK;
		CMenuManager::m_PrefsUseWideScreen = AR_MAX - 1;
		break;
	case 8: pad.DPadRight = 255; break;
	case 12: // the resolution stays, and the pages of the first rows are empty
		if(action != MENUACTION_CHANGEMENU && action != MENUACTION_SCREENRES)
			pad.Cross = 255;
		break;
	}
}

// "menu=keys": binds every key and every mouse button in turn on the keyboard page.
// "input=keys": plays with the keyboard and the mouse instead of the pad; every key and button in
// turn is bound to an action and held for some frames.
bool gMenuKeys, gKeyWalk;

// Key K of the walk is down: number I of the keys with a name of their own, some letters, digits and
// signs, and the mouse buttons. Returns its code, and whether it is a button.
enum { NAMED_KEYS = rsNULL - rsESC, WALK_CHARS = 16, WALK_KEYS = NAMED_KEYS + WALK_CHARS + 7 };

static int32
WalkKey(int32 i, bool &button)
{
	static const char aChars[] = "ADSWQE129 ,./;[]";
	i %= WALK_KEYS;
	button = i >= NAMED_KEYS + WALK_CHARS;
	if(button)
		return i - NAMED_KEYS - WALK_CHARS + rsMOUSELEFTBUTTON;
	return i >= NAMED_KEYS ? aChars[i - NAMED_KEYS] : rsESC + i;
}

static void
HoldKey(int32 key, bool button, CMouseControllerState &mouse)
{
	CKeyboardState &k = gKeys;
	if(button){
		switch(key){
		case rsMOUSELEFTBUTTON: mouse.LMB = true; break;
		case rsMOUSMIDDLEBUTTON: mouse.MMB = true; break;
		case rsMOUSERIGHTBUTTON: mouse.RMB = true; break;
		case rsMOUSEWHEELUPBUTTON: mouse.WHEELUP = true; break;
		case rsMOUSEWHEELDOWNBUTTON: mouse.WHEELDN = true; break;
		case rsMOUSEX1BUTTON: mouse.MXB1 = true; break;
		case rsMOUSEX2BUTTON: mouse.MXB2 = true; break;
		}
		return;
	}
	if(key < 255){
		k.VK_KEYS[key] = 255;
		return;
	}
	if(key >= rsF1 && key <= rsF12){
		if(key != rsF12) // it saves a picture in the game's folder
			k.F[key - rsF1] = 255;
		return;
	}
	const struct { int32 key; int16 *state; } named[] = {
		{ rsESC, &k.ESC }, { rsINS, &k.INS }, { rsDEL, &k.DEL }, { rsHOME, &k.HOME }, { rsEND, &k.END },
		{ rsPGUP, &k.PGUP }, { rsPGDN, &k.PGDN }, { rsUP, &k.UP }, { rsDOWN, &k.DOWN }, { rsLEFT, &k.LEFT },
		{ rsRIGHT, &k.RIGHT }, { rsDIVIDE, &k.DIV }, { rsTIMES, &k.MUL }, { rsPLUS, &k.ADD }, { rsMINUS, &k.SUB },
		{ rsPADDEL, &k.DECIMAL }, { rsPADEND, &k.NUM1 }, { rsPADDOWN, &k.NUM2 }, { rsPADPGDN, &k.NUM3 },
		{ rsPADLEFT, &k.NUM4 }, { rsPAD5, &k.NUM5 }, { rsNUMLOCK, &k.NUMLOCK }, { rsPADRIGHT, &k.NUM6 },
		{ rsPADHOME, &k.NUM7 }, { rsPADUP, &k.NUM8 }, { rsPADPGUP, &k.NUM9 }, { rsPADINS, &k.NUM0 },
		{ rsPADENTER, &k.EXTENTER }, { rsSCROLL, &k.SCROLLLOCK }, { rsPAUSE, &k.PAUSE }, { rsBACKSP, &k.BACKSP },
		{ rsTAB, &k.TAB }, { rsCAPSLK, &k.CAPSLOCK }, { rsENTER, &k.ENTER }, { rsLSHIFT, &k.LSHIFT },
		{ rsRSHIFT, &k.RSHIFT }, { rsSHIFT, &k.SHIFT }, { rsLCTRL, &k.LCTRL }, { rsRCTRL, &k.RCTRL },
		{ rsLALT, &k.LALT }, { rsRALT, &k.RALT }, { rsLWIN, &k.LWIN }, { rsRWIN, &k.RWIN }, { rsAPPS, &k.APPS }
	};
	for(int32 i = 0; i < ARRAY_SIZE(named); i++)
		if(named[i].key == key)
			*named[i].state = 255;
}

// "probe": asks in every frame for every key and mouse button whether it is down and whether it has just
// been pressed. The game itself asks for a few only. The answers become part of the player's hash.
bool gProbe;
uint64 gAnswers;

void
ProbeKeys(void)
{
	gAnswers = 1469598103934665603ULL;
	for(int32 key = 0; key <= rsNULL; key++){
		if(key == 256)
			key = rsESC;
		int32 answer = (int32)ControlsManager.GetIsKeyboardKeyDown((RsKeyCodes)key) | ControlsManager.GetIsKeyboardKeyJustDown((RsKeyCodes)key) << 1;
		if(key <= rsMOUSEX2BUTTON)
			answer |= ControlsManager.GetIsMouseButtonDown((RsKeyCodes)key) << 2 | ControlsManager.GetIsMouseButtonUp((RsKeyCodes)key) << 3;
		gAnswers = (gAnswers ^ (uint64)(answer + key*16)) * 1099511628211ULL;
	}
}

static void
GenMenuKeysFrame(CControllerState &pad, CMouseControllerState &mouse)
{
	CMenuManager &menu = FrontEndMenuManager;
	gKeys.Clear();
	int32 frame = gFrame - gScenarioFrame - 20;
	if(frame < 0)
		return;
	if(!menu.m_bMenuActive){
		if(frame % 10 == 0)
			menu.RequestFrontEndStartUp();
		return;
	}
	int32 t = frame % 12, i = frame / 12;
	bool button;
	if(t == 0){
		OpenTourPage(MENUPAGE_KEYBOARD_CONTROLS);
		menu.m_nSelectedListRow = i % 25;
		menu.m_nFirstVisibleRowOnList = 0;
	}else if(t == 2)
		pad.Cross = 255;
	else if(t == 6){
		int32 key = WalkKey(i, button);
		HoldKey(key, button, mouse);
	}
}

static void
GenKeyWalkFrame(CMouseControllerState &mouse)
{
	gKeys.Clear();
	int32 frame = gFrame - gScenarioFrame - 1;
	if(frame < 0)
		return;
	if(FrontEndMenuManager.m_bMenuActive){ // Esc opened it
		if(frame % 8 == 0)
			FrontEndMenuManager.RequestFrontEndShutDown();
		return;
	}
	int32 t = frame % 8, i = frame / 8;
	bool button;
	int32 key = WalkKey(i, button);
	int32 action = i * 7 % MAX_CONTROLLERACTIONS;
	if(action == TAKE_SCREEN_SHOT)
		action = PED_FIREWEAPON; // no pictures on the disk
	if(t == 0)
		ControlsManager.SetControllerKeyAssociatedWithAction((e_ControllerAction)action, key,
			button ? MOUSE : i & 1 ? OPTIONAL_EXTRA : KEYBOARD);
	else if(t < 7)
		HoldKey(key, button, mouse);
}

// "cheats": types the cheats of the PC version,
// one every 40 frames, the harmless ones first.
bool gCheats;

void
TypeCheats(void)
{
	static const char *const aCheats[] = {
		"GUNSGUNSGUNS", "IFIWEREARICHMAN", "GESUNDHEIT", "MOREPOLICEPLEASE", "NOPOLICEPLEASE", "TORTOISE",
		"TURTOISE", "SKINCANCERFORME", "ILIKESCOTLAND", "ILOVESCOTLAND", "PEASOUP", "MADWEATHER", "BOOOOORING", "TIMEFLIESWHENYOU",
		"CORNERSLIKEMAD", "ANICESETOFWHEELS", "CHITTYCHITTYBB", "ILIKEDRESSINGUP", "ITSALLGOINGMAAAD", "NOBODYLIKESME",
		"WEAPONSFORALL", "NASTYLIMBSCHEAT", "KANGAROO", "IWANTTOMASTERDODO", "CARSAREHELI", "GIVEUSATANK", "BANGBANGBANG"
	};
	int32 t = gFrame - gScenarioFrame;
	const char *cheat = aCheats[t / 40 % ARRAY_SIZE(aCheats)];
	if(t % 40 < (int32)strlen(cheat))
		CPad::GetPad(0)->AddToPCCheatString(cheat[t % 40]);
}

// The camera reads the right stick beyond 85 of 128: 0 for the middle third, else beyond it.
static int16
FarOut(int16 stick)
{
	if(Abs(stick) < 22)
		return 0;
	return stick > 0 ? 86 + stick / 4 : -86 + stick / 4;
}

bool gViews;

int32
ViewFrame(void)
{
	return gFrame - gScenarioFrame - 1;
}

static void
HoldLookBehind(CControllerState &pad, CMouseControllerState &mouse)
{
	int32 frame = ViewFrame() % VIEW_CYCLE;
	if(!gViews || frame < 0 || frame >= VIEW_LOOKS*VIEW_LOOK_FRAMES)
		return;
	pad.Clear();
	mouse.Clear();
	if(frame % VIEW_LOOK_FRAMES < 8)
		return;
	pad.LeftShoulder2 = 255; // in a car
	pad.RightShoulder2 = 255;
	pad.RightShock = 255; // on foot
}

bool gAmbulance, gAskForCall, gOnCall;
int32 gCallAge;

static void
HoldAmbulance(CControllerState &pad, CMouseControllerState &mouse)
{
	if(!gAskForCall && !gOnCall)
		return;
	pad.RightShock = 0; // starts the mission, and ends it
	pad.Triangle = 0; // gets out
	if(gOnCall && gCallAge >= AMBULANCE_WAIT)
		return;
	pad.Clear();
	mouse.Clear();
	pad.RightShoulder1 = 255; // handbrake
	if(gAskForCall && gFrame % 30 < 5)
		pad.RightShock = 255;
}

bool gRollDoor, gStrikes;

static void
HoldForDoorOrStrike(CControllerState &pad, CMouseControllerState &mouse)
{
	bool waits = gRollDoor && gFrame % ROLL_CYCLE < ROLL_WAIT;
	if(!waits && !gStrikes && !gBrawl)
		return;
	pad.Clear();
	mouse.Clear();
	if(gStrikes)
		pad.Circle = gFrame % 20 < 3 ? 255 : 0;
}

static void
HoldForPill(CControllerState &pad, CMouseControllerState &mouse)
{
	int32 frame = ViewFrame(), part = frame / PILL_CYCLE % PILL_PARTS;
	if(!gPill || frame < 0)
		return;
	pad.Clear();
	mouse.Clear();
	if(part == PILL_BAT)
		return;
	pad.LeftStickX = frame / PILL_CYCLE % 3 * 30 - 30;
	pad.LeftStickY = part == PILL_WALK ? -40 : -128;
	if(part == PILL_SPRINT)
		pad.Cross = 255;
}

void
GenFrame(CControllerState &pad, CMouseControllerState &mouse)
{
	pad.Clear();
	mouse.Clear();
	if(gIdle || gScene)
		return;
	if(gMenuMode){
		GenMenuFrame(pad);
		return;
	}
	if(gMenuKeys){
		GenMenuKeysFrame(pad, mouse);
		return;
	}
	if(gKeyWalk){
		GenKeyWalkFrame(mouse);
		return;
	}
	if(gMessages)
		return;
	if(gDebugMenu){
		GenDebugMenuFrame(mouse);
		return;
	}
	if(gSky || gGarageKinds)
		return;
	if(gMishaps){
		SteerMishap(pad);
		return;
	}
	if(gTour){
		GenTourFrame(pad, mouse);
		return;
	}
	if(gMenuRare){
		GenRareFrame(pad);
		return;
	}

	if(gGen.remaining <= 0)
		GenNewSegment();
	gGen.remaining--;
	bool tap = gGen.age < 2;
	gGen.age++;

	switch(gGen.action){
	case ACT_IDLE:
		break;
	case ACT_MOVE:
		pad.LeftStickX = gGen.stickX;
		pad.LeftStickY = gGen.stickY;
		break;
	case ACT_SPRINT:
		pad.LeftStickX = gGen.stickX / 4;
		pad.LeftStickY = -128;
		pad.Cross = 255;
		break;
	case ACT_CAMERA:
		mouse.x = gGen.mouseX;
		mouse.y = gGen.mouseY;
		break;
	case ACT_ENTER_EXIT:
		if(tap)
			pad.Triangle = 255;
		break;
	case ACT_FIRE:
		pad.LeftStickX = gGen.stickX / 2;
		pad.Circle = 255;
		mouse.LMB = true;
		break;
	case ACT_JUMP_BRAKE:
		pad.LeftStickY = gGen.stickY;
		pad.Square = tap ? 255 : 0;
		break;
	case ACT_TARGET:
		pad.RightShoulder1 = 255;
		pad.Circle = (gGen.age & 8) ? 255 : 0;
		break;
	case ACT_REVERSE:
		pad.LeftStickX = gGen.stickX;
		pad.LeftStickY = 128;
		pad.Square = 255;
		break;
	case ACT_WEAPON:
		if(tap)
			mouse.WHEELUP = true;
		break;
	case ACT_CAMERA_MODE:
		pad.LeftStickX = gGen.stickX;
		pad.LeftStickY = gGen.stickY;
		if(tap)
			pad.Select = 255;
		break;
	case ACT_LOOK:
		// the stick value picks the variant, so it stays fixed for the whole segment
		pad.LeftStickY = gGen.stickY;
		if(gGen.stickX < -64)
			pad.LeftShoulder2 = 255;
		else if(gGen.stickX < 0)
			pad.RightShoulder2 = 255;
		else if(gGen.stickX < 64){
			pad.LeftShoulder2 = 255;
			pad.RightShoulder2 = 255;
		}else
			pad.LeftShock = 255;
		break;
	case ACT_LOOK_BEHIND:
		pad.LeftStickX = gGen.stickX / 2;
		pad.LeftStickY = gGen.stickY;
		pad.RightShock = 255;
		break;
	case ACT_AIM:
		pad.RightShoulder1 = gGen.age % 48 < 44 ? 255 : 0; // the game looks for a target when it is pressed
		pad.LeftShoulder2 = gGen.age % 48 == 20 ? 255 : 0; // next target to the left, right
		pad.RightShoulder2 = gGen.age % 48 == 36 ? 255 : 0;
		mouse.x = gGen.mouseX / 2.0f;
		mouse.y = gGen.mouseY;
		pad.Square = (gGen.age / 16) % 4 == 1 ? 255 : 0; // zoom in
		pad.Cross = (gGen.age / 16) % 4 == 3 ? 255 : 0; // zoom out
		pad.Circle = (gGen.age & 31) == 30 ? 255 : 0;
		break;
	case ACT_STICK:
		pad.RightStickX = FarOut(gGen.stickX);
		pad.RightStickY = FarOut(gGen.stickY + 64);
		break;
	case ACT_DRIVEBY:
		pad.LeftStickX = gGen.stickX / 4;
		pad.Cross = 255;
		if((gGen.age / 25 + (gGen.stickX < 0)) & 1)
			pad.LeftShoulder2 = 255;
		else
			pad.RightShoulder2 = 255;
		pad.Circle = gGen.age % 25 > 4 ? 255 : 0;
		break;
	}
	HoldLookBehind(pad, mouse);
	HoldAmbulance(pad, mouse);
	HoldForDoorOrStrike(pad, mouse);
	HoldForPill(pad, mouse);
}

} // namespace harness

#endif
