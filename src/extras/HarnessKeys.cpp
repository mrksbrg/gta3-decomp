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

// one of the actions, the more often the more it weighs
static int32
GenAction(const int32 *weights, int32 num)
{
	int32 total = 0;
	for(int32 i = 0; i < num; i++)
		total += weights[i];
	int32 r = GenRange(0, total - 1);
	int32 action = 0;
	while(r >= weights[action]){
		r -= weights[action];
		action++;
	}
	return action;
}

static void
GenNewSegment(void)
{
	gGen.action = GenAction(aActionWeights, NUM_ACTIONS);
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
PressMenuButton(CControllerState &pad, int32 action)
{
	switch(action){
	case MACT_UP: pad.DPadUp = 255; break;
	case MACT_DOWN: pad.DPadDown = 255; break;
	case MACT_LEFT: pad.DPadLeft = 255; break;
	case MACT_RIGHT: pad.DPadRight = 255; break;
	case MACT_SELECT: pad.Cross = 255; break;
	case MACT_BACK: pad.Triangle = 255; break;
	case MACT_BACK2: pad.Circle = 255; break;
	}
}

static void
GenMenuFrame(CControllerState &pad)
{
	if(gGen.remaining <= 0){
		gGen.action = GenAction(aMenuActionWeights, NUM_MENU_ACTIONS);
		gGen.remaining = GenRange(3, 20);
		gGen.age = 0;
	}
	gGen.remaining--;
	bool tap = gGen.age < 1;
	gGen.age++;
	if(!tap)
		return;
	if(gGen.action == MACT_START)
		pad.Start = 255;
	else
		PressMenuButton(pad, gGen.action);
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
enum { TOUR_KEYS = 9, TOUR_KEYS_AFTER_BIND = 12, TOUR_NUM5 = 16, TOUR_MOUSE = 17 }; // the first number of each kind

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

// the menu needs some frames to open; if it is closed, it is asked for again
static bool
IsMenuOpen(int32 frame)
{
	if(frame < 0)
		return false;
	if(FrontEndMenuManager.m_bMenuActive)
		return true;
	if(frame % 10 == 0)
		FrontEndMenuManager.RequestFrontEndStartUp();
	return false;
}

// not on the pages that would end the game or start another one
static bool
MayChooseOn(int32 page)
{
	static const int32 pages[] = { MENUPAGE_EXIT, MENUPAGE_NEW_GAME_RELOAD, MENUPAGE_MISSION_RETRY, MENUPAGE_START_MENU, MENUPAGE_LOADING_IN_PROGRESS };
	for(int32 i = 0; i < ARRAY_SIZE(pages); i++)
		if(page == pages[i])
			return false;
	return true;
}

static void
PressTourButton(CControllerState &pad, int32 what, bool choose)
{
	static int16 CControllerState::*const buttons[TOUR_KEYS] = { &CControllerState::DPadDown, &CControllerState::DPadDown, &CControllerState::DPadDown,
		&CControllerState::DPadUp, &CControllerState::DPadRight, &CControllerState::DPadRight, &CControllerState::DPadLeft,
		&CControllerState::Cross, &CControllerState::Cross };
	if(buttons[what] != &CControllerState::Cross || choose)
		pad.*buttons[what] = 255;
}

static void
PressFunctionKey(void)
{
	int32 f = GenRange(0, 11);
	if(f != 11) // not F12: it saves a picture in the game's folder
		gKeys.F[f] = 255;
}

static void
PressEnter(bool choose)
{
	if(choose)
		gKeys.ENTER = 255;
}

static void
PressTourKey(int32 what, bool choose)
{
	switch(what){
	case 9: gKeys.TAB = 255; break;
	case 10: gKeys.PGDN = 255; break;
	case 11: gKeys.PGUP = 255; break;
	case 12: PressEnter(choose); break;
	case 13: gKeys.BACKSP = 255; break;
	case 14: gKeys.VK_KEYS['A' + GenRange(0, 25)] = 255; break;
	case 15: PressFunctionKey(); break;
	}
}

// the mouse moves first and clicks the next time
static void
ClickOrMove(CMouseControllerState &mouse, bool choose)
{
	if(GenRange(0, 2) == 0 && choose){
		mouse.LMB = true;
		return;
	}
	FrontEndMenuManager.m_nMouseTempPosX = GenRange(0, RsGlobal.maximumWidth - 1);
	FrontEndMenuManager.m_nMouseTempPosY = GenRange(0, RsGlobal.maximumHeight - 1);
}

static void
UseTourMouse(CMouseControllerState &mouse, int32 what, bool choose)
{
	switch(what){
	case 17: mouse.WHEELDN = true; break;
	case 18: mouse.WHEELUP = true; break;
	case 19: mouse.RMB = true; break;
	default: ClickOrMove(mouse, choose); break;
	}
}

static void
TourPage(CControllerState &pad, CMouseControllerState &mouse)
{
	bool choose = MayChooseOn(FrontEndMenuManager.m_nCurrScreen);
	int32 what = GenRange(0, 23);
	if(FrontEndMenuManager.m_bWaitingForNewKeyBind && what < TOUR_KEYS_AFTER_BIND)
		what = TOUR_KEYS_AFTER_BIND + what / 2;
	if(what < TOUR_KEYS)
		PressTourButton(pad, what, choose);
	else if(what < TOUR_NUM5)
		PressTourKey(what, choose);
	else if(what < TOUR_MOUSE)
		gKeys.NUM5 = 255;
	else
		UseTourMouse(mouse, what, choose);
}

static void
GenTourFrame(CControllerState &pad, CMouseControllerState &mouse)
{
	gKeys.Clear();
	int32 frame = gFrame - gScenarioFrame - 20;
	if(!IsMenuOpen(frame))
		return;
	if(frame % TOUR_FRAMES == 0)
		OpenTourPage(aTourPages[(frame / TOUR_FRAMES) % ARRAY_SIZE(aTourPages)]);
	else if(frame % 4 == 0) // a press needs a release
		TourPage(pad, mouse);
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
OpenRarePage(int32 page, bool beforeGame)
{
	OpenTourPage(page);
	FrontEndMenuManager.m_bGameNotLoaded = beforeGame;
	FrontEndMenuManager.m_nCurrSaveSlot = 0;
	if(page == MENUPAGE_SAVE_OVERWRITE_CONFIRM)
		PcSaveHelper.PopulateSlotInfo(); // as the menu's own entry does
}

static void
ShowRarePage(CControllerState &pad, int32 frame)
{
	int32 page = aRarePages[frame / RARE_PAGE_FRAMES % ARRAY_SIZE(aRarePages)];
	int32 step = frame % RARE_PAGE_FRAMES;
	if(step == 0)
		OpenRarePage(page, frame >= RARE_PAGES_END / 2);
	else if(frame % 6 == 3)
		pad.DPadDown = 255;
	// as while a key is awaited, but none is read
	bool ofController = page >= MENUPAGE_CONTROLLER_PC_OLD1 && page <= MENUPAGE_CONTROLLER_DEBUG;
	if(ofController && step >= 12)
		FrontEndMenuManager.m_bWaitingForNewKeyBind = FrontEndMenuManager.m_bStartWaitingForKeyBind = true;
}

static bool
MayCrossRareRow(int32 action) // the resolution stays, and the pages of the first rows are empty
{
	return action != MENUACTION_CHANGEMENU && action != MENUACTION_SCREENRES;
}

static void
UseRareRow(CControllerState &pad, int32 step, int32 action)
{
	switch(step){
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
	case 12:
		if(MayCrossRareRow(action))
			pad.Cross = 255;
		break;
	}
}

// first the values are set, then every row gets left, right and cross
static void
UseRareRows(CControllerState &pad, int32 frame)
{
	if(frame < RARE_VALUE_FRAMES){
		if(frame % 5 == 0)
			SetRareValues(frame / 5);
		return;
	}
	frame -= RARE_VALUE_FRAMES;
	int32 row = frame / 16;
	int32 action = aScreens[RARE_ROWS_PAGE].m_aEntries[row].m_Action;
	if(action == MENUACTION_NOTHING)
		return;
	FrontEndMenuManager.m_nCurrOption = row;
	UseRareRow(pad, frame % 16, action);
}

static void
GenRareFrame(CControllerState &pad)
{
	CMenuManager &menu = FrontEndMenuManager;
	int32 frame = gFrame - gScenarioFrame - 20;
	if(!IsMenuOpen(frame))
		return;
	if(frame < RARE_PAGES_END){
		ShowRarePage(pad, frame);
		return;
	}
	menu.m_bGameNotLoaded = false;
	frame -= RARE_PAGES_END;
	if(frame % RARE_ROWS_FRAMES == 0 || menu.m_nCurrScreen != RARE_ROWS_PAGE)
		OpenRareRows(frame / RARE_ROWS_FRAMES % ARRAY_SIZE(aRareRows));
	else
		UseRareRows(pad, frame % RARE_ROWS_FRAMES);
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
HoldMouseButton(int32 key, CMouseControllerState &mouse)
{
	switch(key){
	case rsMOUSELEFTBUTTON: mouse.LMB = true; break;
	case rsMOUSMIDDLEBUTTON: mouse.MMB = true; break;
	case rsMOUSERIGHTBUTTON: mouse.RMB = true; break;
	case rsMOUSEWHEELUPBUTTON: mouse.WHEELUP = true; break;
	case rsMOUSEWHEELDOWNBUTTON: mouse.WHEELDN = true; break;
	case rsMOUSEX1BUTTON: mouse.MXB1 = true; break;
	case rsMOUSEX2BUTTON: mouse.MXB2 = true; break;
	}
}

static void
HoldNamedKey(int32 key)
{
	CKeyboardState &k = gKeys;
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

static void
HoldKey(int32 key, bool button, CMouseControllerState &mouse)
{
	if(button)
		HoldMouseButton(key, mouse);
	else if(key < 255)
		gKeys.VK_KEYS[key] = 255;
	else if(key >= rsF1 && key < rsF12)
		gKeys.F[key - rsF1] = 255;
	else if(key != rsF12) // it saves a picture in the game's folder
		HoldNamedKey(key);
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
	if(!IsMenuOpen(frame))
		return;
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
BindWalkKey(int32 i, int32 key, bool button)
{
	int32 action = i * 7 % MAX_CONTROLLERACTIONS;
	if(action == TAKE_SCREEN_SHOT)
		action = PED_FIREWEAPON; // no pictures on the disk
	ControlsManager.SetControllerKeyAssociatedWithAction((e_ControllerAction)action, key,
		button ? MOUSE : i & 1 ? OPTIONAL_EXTRA : KEYBOARD);
}

static void
GenKeyWalkFrame(CMouseControllerState &mouse)
{
	gKeys.Clear();
	int32 frame = gFrame - gScenarioFrame - 1;
	if(frame < 0)
		return;
	int32 t = frame % 8, i = frame / 8;
	if(FrontEndMenuManager.m_bMenuActive){ // Esc opened it
		if(t == 0)
			FrontEndMenuManager.RequestFrontEndShutDown();
		return;
	}
	bool button;
	int32 key = WalkKey(i, button);
	if(t == 0)
		BindWalkKey(i, key, button);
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
	bool looks = frame >= 0 && frame < VIEW_LOOKS*VIEW_LOOK_FRAMES;
	if(!gViews || !looks)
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
	bool fights = gStrikes || gBrawl;
	if(!waits && !fights)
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

static bool
IsTap(void) // the first two frames of an action
{
	return gGen.age <= 2;
}

static void
ActIdle(CControllerState&, CMouseControllerState&)
{
}

static void
ActMove(CControllerState &pad, CMouseControllerState &)
{
	pad.LeftStickX = gGen.stickX;
	pad.LeftStickY = gGen.stickY;
}

static void
ActSprint(CControllerState &pad, CMouseControllerState &)
{
	pad.LeftStickX = gGen.stickX / 4;
	pad.LeftStickY = -128;
	pad.Cross = 255;
}

static void
ActCamera(CControllerState &, CMouseControllerState &mouse)
{
	mouse.x = gGen.mouseX;
	mouse.y = gGen.mouseY;
}

static void
ActEnterExit(CControllerState &pad, CMouseControllerState &)
{
	if(IsTap())
		pad.Triangle = 255;
}

static void
ActFire(CControllerState &pad, CMouseControllerState &mouse)
{
	pad.LeftStickX = gGen.stickX / 2;
	pad.Circle = 255;
	mouse.LMB = true;
}

static void
ActJumpBrake(CControllerState &pad, CMouseControllerState &)
{
	pad.LeftStickY = gGen.stickY;
	pad.Square = IsTap() ? 255 : 0;
}

static void
ActTarget(CControllerState &pad, CMouseControllerState &)
{
	pad.RightShoulder1 = 255;
	pad.Circle = (gGen.age & 8) ? 255 : 0;
}

static void
ActReverse(CControllerState &pad, CMouseControllerState &)
{
	pad.LeftStickX = gGen.stickX;
	pad.LeftStickY = 128;
	pad.Square = 255;
}

static void
ActWeapon(CControllerState &, CMouseControllerState &mouse)
{
	if(IsTap())
		mouse.WHEELUP = true;
}

static void
ActCameraMode(CControllerState &pad, CMouseControllerState &)
{
	pad.LeftStickX = gGen.stickX;
	pad.LeftStickY = gGen.stickY;
	if(IsTap())
		pad.Select = 255;
}

static void
ActLook(CControllerState &pad, CMouseControllerState &)
{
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
}

static void
ActLookBehind(CControllerState &pad, CMouseControllerState &)
{
	pad.LeftStickX = gGen.stickX / 2;
	pad.LeftStickY = gGen.stickY;
	pad.RightShock = 255;
}

static void
ActAim(CControllerState &pad, CMouseControllerState &mouse)
{
	pad.RightShoulder1 = gGen.age % 48 < 44 ? 255 : 0; // the game looks for a target when it is pressed
	pad.LeftShoulder2 = gGen.age % 48 == 20 ? 255 : 0; // next target to the left, right
	pad.RightShoulder2 = gGen.age % 48 == 36 ? 255 : 0;
	mouse.x = gGen.mouseX / 2.0f;
	mouse.y = gGen.mouseY;
	pad.Square = (gGen.age / 16) % 4 == 1 ? 255 : 0; // zoom in
	pad.Cross = (gGen.age / 16) % 4 == 3 ? 255 : 0; // zoom out
	pad.Circle = (gGen.age & 31) == 30 ? 255 : 0;
}

static void
ActStick(CControllerState &pad, CMouseControllerState &)
{
	pad.RightStickX = FarOut(gGen.stickX);
	pad.RightStickY = FarOut(gGen.stickY + 64);
}

static void
ActDriveBy(CControllerState &pad, CMouseControllerState &)
{
	pad.LeftStickX = gGen.stickX / 4;
	pad.Cross = 255;
	if((gGen.age / 25 + (gGen.stickX < 0)) & 1)
		pad.LeftShoulder2 = 255;
	else
		pad.RightShoulder2 = 255;
	pad.Circle = gGen.age % 25 > 4 ? 255 : 0;
}

// in the order of ACT_IDLE and so on
typedef void (*InputFunction)(CControllerState &pad, CMouseControllerState &mouse);
static const InputFunction aActions[NUM_ACTIONS] = { ActIdle, ActMove, ActSprint, ActCamera, ActEnterExit, ActFire, ActJumpBrake, ActTarget, ActReverse, ActWeapon, ActCameraMode,
	ActLook, ActLookBehind, ActAim, ActStick, ActDriveBy };

static void
GenNothing(CControllerState&, CMouseControllerState&)
{
}

static void
GenMishapFrame(CControllerState &pad, CMouseControllerState&)
{
	SteerMishap(pad);
}

static void
GenWalkFrame(CControllerState&, CMouseControllerState &mouse)
{
	GenKeyWalkFrame(mouse);
}

static void
GenDebugFrame(CControllerState&, CMouseControllerState &mouse)
{
	GenDebugMenuFrame(mouse);
}

static void
GenOnlyMenuFrame(CControllerState &pad, CMouseControllerState&)
{
	GenMenuFrame(pad);
}

static void
GenRarePagesFrame(CControllerState &pad, CMouseControllerState&)
{
	GenRareFrame(pad);
}

// what the words of a scenario put in the place of the random actions
static InputFunction
FindOtherInput(void)
{
	static const struct { const bool *flag; InputFunction input; } others[] = {
		{ &gIdle, GenNothing },
		{ &gScene, GenNothing },
		{ &gMenuMode, GenOnlyMenuFrame },
		{ &gMenuKeys, GenMenuKeysFrame },
		{ &gKeyWalk, GenWalkFrame },
		{ &gMessages, GenNothing },
		{ &gDebugMenu, GenDebugFrame },
		{ &gSky, GenNothing },
		{ &gGarageKinds, GenNothing },
		{ &gMishaps, GenMishapFrame },
		{ &gSights, GenSightsFrame },
		{ &gRampages, GenNothing },
		{ &gTour, GenTourFrame },
		{ &gMenuRare, GenRarePagesFrame }
	};
	for(int32 i = 0; i < ARRAY_SIZE(others); i++)
		if(*others[i].flag)
			return others[i].input;
	return nil;
}

void
GenFrame(CControllerState &pad, CMouseControllerState &mouse)
{
	pad.Clear();
	mouse.Clear();
	InputFunction other = FindOtherInput();
	if(other){
		other(pad, mouse);
		return;
	}

	if(gGen.remaining <= 0)
		GenNewSegment();
	gGen.remaining--;
	gGen.age++;
	aActions[gGen.action](pad, mouse);
	HoldLookBehind(pad, mouse);
	HoldAmbulance(pad, mouse);
	HoldForDoorOrStrike(pad, mouse);
	HoldForPill(pad, mouse);
}

} // namespace harness

#endif
