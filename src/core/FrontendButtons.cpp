#define FORCE_PC_SCALING
#define WITHWINDOWS
#define WITHDINPUT
#include "common.h"
#include "harness.h"
#ifndef PS2_MENU
#include "crossplatform.h"
#include "platform.h"
#include "Frontend.h"
#include "Font.h"
#include "Pad.h"
#include "Text.h"
#include "main.h"
#include "RwHelper.h"
#include "Timer.h"
#include "Game.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "General.h"
#include "GenericGameStorage.h"
#include "Script.h"
#include "Camera.h"
#include "ControllerConfig.h"
#include "Vehicle.h"
#include "MBlur.h"
#include "PlayerSkin.h"
#include "PlayerInfo.h"
#include "World.h"
#include "Renderer.h"
#include "CdStream.h"
#include "Radar.h"
#include "Stats.h"
#include "Messages.h"
#include "FileLoader.h"
#include "frontendoption.h"
#include "FrontendOptionValues.h"
#include "FrontendOptionActions.h"
#include "OneOf.h"

extern int GetOptionCount(int screen);
extern char *pEditString;
extern int32 *pControlEdit;
#ifdef CUSTOM_FRONTEND_OPTIONS
extern bool ScreenHasOption(int screen, const char* gxtKey);
#endif
#ifdef PS2_LIKE_MENU
extern BottomBarOption bbNames[8];
extern int bbTabCount;
extern bool bottomBarActive;
extern int curBottomBarOption;
extern int hoveredBottomBarOption;
#endif

#define TIDY_UP_PBP // ProcessButtonPresses
#define SCROLLABLE_PAGES

#ifdef SCROLLABLE_STATS_PAGE
#define isPlainTextScreen(screen) (screen == MENUPAGE_BRIEFS)
#else
#define isPlainTextScreen(screen) (screen == MENUPAGE_BRIEFS || screen == MENUPAGE_STATS)
#endif

#define hasNativeList(screen) (screen == MENUPAGE_MULTIPLAYER_FIND_GAME || screen == MENUPAGE_SKIN_SELECT \
		|| screen == MENUPAGE_KEYBOARD_CONTROLS)

#ifdef SCROLLABLE_PAGES
#define MAX_VISIBLE_OPTION 12
#define SCREEN_HAS_AUTO_SCROLLBAR (m_nTotalListRow > MAX_VISIBLE_OPTION && !hasNativeList(m_nCurrScreen))

#define SETUP_SCROLLING(screen) \
		if (!hasNativeList(screen)) { \
			m_nTotalListRow = GetOptionCount(screen); \
			if (m_nTotalListRow > MAX_VISIBLE_OPTION) { \
				m_nSelectedListRow = 0; \
				m_nFirstVisibleRowOnList = 0; \
				m_nScrollbarTopMargin = 0; \
			} \
		}
#else
#define SETUP_SCROLLING(screen)
#endif

#ifdef TRIANGLE_BACK_BUTTON
#define GetBackJustUp GetTriangleJustUp
#define GetBackJustDown GetTriangleJustDown
#elif defined(CIRCLE_BACK_BUTTON)
#define GetBackJustUp GetCircleJustUp
#define GetBackJustDown GetCircleJustDown
#else
#define GetBackJustUp GetSquareJustUp
#define GetBackJustDown GetSquareJustDown
#endif

#define ChangeScreen(screen, option, updateDelay, clearAlpha) \
	do { \
		m_nPrevScreen = m_nCurrScreen; \
		int newOpt = option; \
		SETUP_SCROLLING(screen) \
		m_nCurrScreen = screen; \
		m_nCurrOption = newOpt; \
		if(updateDelay) \
			m_nScreenChangeDelayTimer = CTimer::GetTimeInMillisecondsPauseMode(); \
		if(clearAlpha) \
			m_nMenuFadeAlpha = 0; \
	} while(0)

#ifdef CUSTOM_FRONTEND_OPTIONS
static bool
HasUnappliedChoice(const CMenuScreenCustom::CMenuEntry &option)
{
	return option.m_Action == MENUACTION_CFO_SELECT && option.m_CFOSelect->onlyApplyOnEnter && option.m_CFOSelect->lastSavedValue != option.m_CFOSelect->displayedValue;
}

static void
LeaveCustomOption(CMenuScreenCustom::CMenuEntry &option)
{
	if (option.m_Action == MENUACTION_CFO_DYNAMIC)
		if(option.m_CFODynamic->buttonPressFunc)
			option.m_CFODynamic->buttonPressFunc(FEOPTION_ACTION_FOCUSLOSS);

	if (HasUnappliedChoice(option))
		option.m_CFOSelect->displayedValue = *(int8*)option.m_CFO->value = option.m_CFOSelect->lastSavedValue;
}
#endif

static void
RestoreUnsavedSettings(CMenuManager *menu)
{
	if ((menu->m_nCurrScreen == MENUPAGE_SKIN_SELECT) && strcmp(menu->m_aSkinName, menu->m_PrefsSkinFile) != 0) {
		CWorld::Players[0].SetPlayerSkin(menu->m_PrefsSkinFile);
#ifdef CUSTOM_FRONTEND_OPTIONS
	} else if (ScreenHasOption(menu->m_nCurrScreen, "FEA_RSS")) {
#else
	} else if (menu->m_nCurrScreen == MENUPAGE_SOUND_SETTINGS) {
#endif
		if (menu->m_nPrefsAudio3DProviderIndex != -1)
			menu->m_nPrefsAudio3DProviderIndex = DMAudio.GetCurrent3DProviderIndex();
#ifdef TIDY_UP_PBP
		DMAudio.StopFrontEndTrack();
		OutputDebugString("FRONTEND AUDIO TRACK STOPPED");
#endif

#ifdef CUSTOM_FRONTEND_OPTIONS
	} else if (ScreenHasOption(menu->m_nCurrScreen, "FED_RES")) {
#else
	} else if (menu->m_nCurrScreen == MENUPAGE_DISPLAY_SETTINGS) {
#endif
		menu->m_nDisplayVideoMode = menu->m_nPrefsVideoMode;
	}
}

static bool
IsOnPageWithList(CMenuManager *menu)
{
	return (menu->m_nCurrScreen == MENUPAGE_SKIN_SELECT) || (menu->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS);
}

void
CMenuManager::ThingsToDoBeforeGoingBack()
{
	RestoreUnsavedSettings(this);

	if (m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
		CPlayerSkin::EndFrontendSkinEdit();
	}

	if (IsOnPageWithList(this)) {
		m_nTotalListRow = 0;
	}

#ifdef SCROLLABLE_PAGES
	if (SCREEN_HAS_AUTO_SCROLLBAR) {
		m_nSelectedListRow = 0;
		m_nFirstVisibleRowOnList = 0;
		m_nScrollbarTopMargin = 0;
	}
#endif

#ifdef CUSTOM_FRONTEND_OPTIONS
	CMenuScreenCustom::CMenuEntry &option = aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption];

	LeaveCustomOption(option);

	if (aScreens[m_nCurrScreen].returnPrevPageFunc) {
		aScreens[m_nCurrScreen].returnPrevPageFunc();
	}
#endif
}

#ifdef CUSTOM_FRONTEND_OPTIONS
static int
GetFirstPage(CMenuManager *menu)
{
	return !menu->m_bGameNotLoaded ? MENUPAGE_PAUSE_MENU : MENUPAGE_START_MENU;
}
#endif

int8
CMenuManager::GetPreviousPageOption()
{
#ifndef CUSTOM_FRONTEND_OPTIONS
	return !m_bGameNotLoaded ? aScreens[m_nCurrScreen].m_ParentEntry[1] : aScreens[m_nCurrScreen].m_ParentEntry[0];
#else
	int8 prevPage = !m_bGameNotLoaded ? aScreens[m_nCurrScreen].m_PreviousPage[1] : aScreens[m_nCurrScreen].m_PreviousPage[0];

	if (prevPage == -1) // Game also does same
		return 0;

	prevPage = prevPage == MENUPAGE_NONE ? GetFirstPage(this) : prevPage;

	for (int i = 0; i < NUM_MENUROWS; i++) {
		if (aScreens[prevPage].m_aEntries[i].m_Action >= MENUACTION_NOTHING) { // CFO check
			if (aScreens[prevPage].m_aEntries[i].m_TargetMenu == m_nCurrScreen) {
				return i;
			}
		}
	}
	
	// This shouldn't happen
	return 0;
#endif
}

void
CMenuManager::DoSettingsBeforeStartingAGame()
{
#ifdef PC_PLAYER_CONTROLS
	CCamera::m_bUseMouse3rdPerson = m_ControlMethod == CONTROL_STANDARD;
#endif
	if (m_PrefsVsyncDisp != m_PrefsVsync)
		m_PrefsVsync = m_PrefsVsyncDisp;

	DMAudio.Service();
	m_bWantToRestart = true;

	ShutdownJustMenu();
	UnloadTextures();
	DMAudio.SetEffectsFadeVol(0);
	DMAudio.SetMusicFadeVol(0);
	DMAudio.ResetTimers(CTimer::GetTimeInMilliseconds());
}

void
CMenuManager::PickNewPlayerColour()
{
	m_PrefsPlayerRed = 0;
	m_PrefsPlayerGreen = 0;
	m_PrefsPlayerBlue = 0;
	while (true) {
		int sum = m_PrefsPlayerRed + m_PrefsPlayerGreen + m_PrefsPlayerBlue;
		if (sum >= 100 && sum <= 650)
			break;
		m_PrefsPlayerRed = CGeneral::GetRandomNumber();
		m_PrefsPlayerGreen = CGeneral::GetRandomNumber();
		m_PrefsPlayerBlue = CGeneral::GetRandomNumber();
	}
}

static bool
IsMouseWheelMoved(void)
{
	return CPad::GetPad(0)->GetMouseWheelUpJustDown() || CPad::GetPad(0)->GetMouseWheelDownJustDown();
}

static bool
IsChangeInputReleased(void)
{
	return CPad::GetPad(0)->GetLeftMouseJustUp() || CPad::GetPad(0)->GetLeftJustUp() || CPad::GetPad(0)->GetRightJustUp()
	       || CPad::GetPad(0)->GetDPadLeftJustUp() || CPad::GetPad(0)->GetDPadRightJustUp()
	       || CPad::GetPad(0)->GetAnaloguePadLeftJustUp() || CPad::GetPad(0)->GetAnaloguePadRightJustUp()
	       || IsMouseWheelMoved();
}

static bool
IsDownJustPressed(void)
{
	return CPad::GetPad(0)->GetDownJustDown() || CPad::GetPad(0)->GetAnaloguePadDown() || CPad::GetPad(0)->GetDPadDownJustDown();
}

static bool
IsUpJustPressed(void)
{
	return CPad::GetPad(0)->GetUpJustDown() || CPad::GetPad(0)->GetAnaloguePadUp() || CPad::GetPad(0)->GetDPadUpJustDown();
}

static bool
IsRightJustPressed(void)
{
	return CPad::GetPad(0)->GetRightJustDown() || CPad::GetPad(0)->GetAnaloguePadRight() || CPad::GetPad(0)->GetDPadRightJustDown();
}

static bool
HasMouseLeftOldPos(CMenuManager *menu)
{
	return menu->m_nMouseOldPosX != menu->m_nMousePosX || menu->m_nMouseOldPosY != menu->m_nMousePosY;
}

static void
UpdateMousePosition(CMenuManager *menu)
{
	if (!menu->m_bShowMouse && (HasMouseLeftOldPos(menu))) {
		menu->m_bShowMouse = true;
	}

	menu->m_nMouseOldPosX = menu->m_nMousePosX;
	menu->m_nMouseOldPosY = menu->m_nMousePosY;
	menu->m_nMousePosX = menu->m_nMouseTempPosX;
	menu->m_nMousePosY = menu->m_nMouseTempPosY;

	if (menu->m_nMousePosX < 0) menu->m_nMousePosX = 0;
	if (menu->m_nMousePosX > SCREEN_WIDTH) menu->m_nMousePosX = SCREEN_WIDTH;
	if (menu->m_nMousePosY < 0) menu->m_nMousePosY = 0;
	if (menu->m_nMousePosY > SCREEN_HEIGHT) menu->m_nMousePosY = SCREEN_HEIGHT;
}

static void
CheckUpAndDown(CMenuManager *menu, bool &goUp, bool &goDown)
{
	if (IsDownJustPressed()) {
		menu->m_bShowMouse = false;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
		goDown = true;
	} else if (IsUpJustPressed()) {
		menu->m_bShowMouse = false;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
		goUp = true;
	}
}

static void
SelectRadioUnderMouse(CMenuManager *menu)
{
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
	menu->m_PrefsRadioStation = menu->m_nHoverOption - HOVEROPTION_RADIO_0;
	menu->SaveSettings();
	DMAudio.SetRadioInCar(menu->m_PrefsRadioStation);
	DMAudio.PlayFrontEndTrack(menu->m_PrefsRadioStation, TRUE);
	OutputDebugString("FRONTEND RADIO STATION CHANGED");
}

static void
MoveDown(CMenuManager *menu, bool goDown)
{
	if (goDown && (menu->m_nCurrScreen != MENUPAGE_MULTIPLAYER_FIND_GAME)) {
		menu->m_nCurrOption++;
		if (menu->m_nCurrOption == NUM_MENUROWS || (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action == MENUACTION_NOTHING)) {
			menu->m_nCurrOption = 0;
		}
	}
}

static void
MoveUp(CMenuManager *menu)
{
	if (menu->m_nCurrOption == (aScreens[menu->m_nCurrScreen].m_aEntries[0].m_Action == MENUACTION_LABEL)) {
		while (menu->m_nCurrOption != NUM_MENUROWS - 1
			&& aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption + 1].m_Action != MENUACTION_NOTHING) {
			menu->m_nCurrOption++;
		}
	} else {
		menu->m_nCurrOption--;
	}
}

static void
PlaySoundOfSaveCheck(CMenuManager *menu)
{
	if (Slots[aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_SaveSlot - 1] == SLOT_EMPTY) {
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_FAIL, 0);
	} else {
		if (menu->m_nCurrScreen != MENUPAGE_NEW_GAME_RELOAD) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		}
	}
}

static bool
HasPlainOptionSound(int option)
{
	return !IsOneOf(option, MENUACTION_CHANGEMENU, MENUACTION_BRIGHTNESS, MENUACTION_DRAWDIST,
		MENUACTION_MUSICVOLUME, MENUACTION_SFXVOLUME, MENUACTION_CHECKSAVE, MENUACTION_UNK24,
		MENUACTION_MOUSESENS, MENUACTION_SCREENRES)
#ifdef CUSTOM_FRONTEND_OPTIONS
	       && option != MENUACTION_CFO_SLIDER
#endif
	       ;
}

static bool
IsWheelUpOnOptions(CMenuManager *menu)
{
	return CPad::GetPad(0)->GetMouseWheelUpJustDown() && menu->m_nCurrScreen != MENUPAGE_KEYBOARD_CONTROLS;
}

void
CMenuManager::CheckIncrease(bool &increase)
{
	if (IsRightJustPressed()) {
		m_bShowMouse = false;
		increase = true;
	} else if (
#ifdef SCROLLABLE_PAGES
		!SCREEN_HAS_AUTO_SCROLLBAR &&
#endif
		IsWheelUpOnOptions(this)) {
		increase = true;
		CheckSliderMovement(1);
		m_bShowMouse = true;
	}
}

static void
PlaySoundOfMenuChange(CMenuManager *menu)
{
	if (strcmp(aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_EntryName, "FEDS_TB") != 0 &&
		strcmp(aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_EntryName, "FESZ_CA") != 0) {

		if (menu->m_nCurrScreen == MENUPAGE_CHOOSE_DELETE_SLOT) {
			if (Slots[aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_SaveSlot - 1] == SLOT_EMPTY)
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_FAIL, 0);
			else
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		} else
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NEW_PAGE, 0);
	} else {
		// This is duplicate, back button already processed below
	}
}

static bool
CanLeavePauseMenu(CMenuManager *menu)
{
	return !menu->m_bGameNotLoaded && !menu->m_bMenuStateChanged;
}

static void
LeavePauseMenu(CMenuManager *menu)
{
	if (CanLeavePauseMenu(menu)) {
		if (menu->m_PrefsVsyncDisp != menu->m_PrefsVsync) {
			menu->m_PrefsVsync = menu->m_PrefsVsyncDisp;
		}
		menu->RequestFrontEndShutDown();
	}
}

static bool
IsUsableSaveSlot(int slot)
{
	return Slots[slot + 1] != SLOT_EMPTY && Slots[slot + 1] != SLOT_CORRUPTED;
}

void
CMenuManager::OpenSaveSlot(int saveSlot)
{
	if (saveSlot >= 2 && saveSlot <= 9) {
		m_nCurrSaveSlot = saveSlot - 2;
		if (IsUsableSaveSlot(m_nCurrSaveSlot)) {
			ChangeScreen(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_TargetMenu, 0, true, true);
		}
	}
}

#ifdef SCROLLABLE_PAGES
static bool
IsWheelScrolling(CMenuManager *menu)
{
	return menu->m_nTotalListRow > MAX_VISIBLE_OPTION && (CPad::GetPad(0)->GetMouseWheelUpJustDown() || CPad::GetPad(0)->GetMouseWheelDownJustDown());
}
#endif

static bool
IsConfirmJustPressed(void)
{
	return CPad::GetPad(0)->GetEnterJustDown() || CPad::GetPad(0)->GetCrossJustDown();
}

static bool
IsMenuLeft(int screen)
{
	return CPad::GetPad(0)->GetEscapeJustDown() || (screen != MENUPAGE_PAUSE_MENU && CPad::GetPad(0)->GetBackJustDown());
}

static bool
IsConfirmJustReleased(void)
{
	return CPad::GetPad(0)->GetEnterJustUp() || CPad::GetPad(0)->GetCrossJustUp();
}

static bool
IsMouseOnRadio(CMenuManager *menu)
{
	return menu->m_nHoverOption >= HOVEROPTION_RADIO_0 && menu->m_nHoverOption <= HOVEROPTION_RADIO_9;
}

static void
PressOption(CMenuManager *menu, bool &optionSelected)
{
	if (IsMouseOnRadio(menu)) {
		SelectRadioUnderMouse(menu);
	} else if (menu->m_nHoverOption == HOVEROPTION_RANDOM_ITEM
		&& aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action != MENUACTION_RESUME) {
		menu->m_nCurrOption = menu->m_nOptionMouseHovering;
		optionSelected = true;
	}
}

static void
ClickOption(CMenuManager *menu, bool &optionSelected)
{
	if (CPad::GetPad(0)->GetLeftMouseJustUp()) {
		if (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action == MENUACTION_RESUME &&
			(menu->m_nHoverOption == HOVEROPTION_RANDOM_ITEM)) {
			menu->m_nCurrOption = menu->m_nOptionMouseHovering;
			optionSelected = true;
		}
	} else if (CPad::GetPad(0)->GetLeftMouseJustDown()) {
		PressOption(menu, optionSelected);
	}
}

static void
DragSliderDown(CMenuManager *menu)
{
	switch (menu->m_nHoverOption) {
		case HOVEROPTION_DECREASE_BRIGHTNESS:
		case HOVEROPTION_DECREASE_DRAWDIST:
		case HOVEROPTION_DECREASE_MUSICVOLUME:
		case HOVEROPTION_DECREASE_SFXVOLUME:
		case HOVEROPTION_DECREASE_MOUSESENS:
#ifdef CUSTOM_FRONTEND_OPTIONS
		case HOVEROPTION_DECREASE_CFO_SLIDER:
#endif
			menu->CheckSliderMovement(-1);
			break;
	}
}

static void
DragSlider(CMenuManager *menu)
{
	switch (menu->m_nHoverOption) {
		case HOVEROPTION_INCREASE_BRIGHTNESS:
		case HOVEROPTION_INCREASE_DRAWDIST:
		case HOVEROPTION_INCREASE_MUSICVOLUME:
		case HOVEROPTION_INCREASE_SFXVOLUME:
		case HOVEROPTION_INCREASE_MOUSESENS:
#ifdef CUSTOM_FRONTEND_OPTIONS
		case HOVEROPTION_INCREASE_CFO_SLIDER:
#endif
			menu->CheckSliderMovement(1);
			break;
		default:
			DragSliderDown(menu);
			break;
	}
}

#ifdef SCROLLABLE_PAGES
static void
ScrollLongPage(CMenuManager *menu, bool &goUp, bool &goDown)
{
	if (menu->m_nTotalListRow > MAX_VISIBLE_OPTION) {
		bool temp = false;
		
		menu->m_nSelectedListRow = menu->m_nCurrOption;
		
		// ignore detected back/select states, it's our screen's job
		menu->ProcessList(temp, temp);
		
		// and ignore our screen's goUp/Down, now it's ProcessList's job
		goUp = false;
		goDown = false;
		menu->m_nCurrOption = menu->m_nSelectedListRow;
	}
}
#endif

static bool
IsPictureSlider(int option)
{
	return option == MENUACTION_BRIGHTNESS || option == MENUACTION_DRAWDIST
#ifdef CUSTOM_FRONTEND_OPTIONS
		|| option == MENUACTION_CFO_SLIDER
#endif
		;
}

static void
PlaySoundOfSlider(CMenuManager *menu)
{
	int option = aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action;
	if (IsPictureSlider(option))
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
	else if (option == MENUACTION_SFXVOLUME)
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_AUDIO_TEST, 0);
	else if (option == MENUACTION_MOUSESENS)
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
}

static bool
IsConfirmedOnPress(CMenuManager *menu)
{
	return IsConfirmJustPressed() ||
		(isPlainTextScreen(menu->m_nCurrScreen) && CPad::GetPad(0)->GetLeftMouseJustDown());
}

static void
ConfirmOption(CMenuManager *menu, bool &optionSelected)
{
	if (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action != MENUACTION_RESUME) {
		if (IsConfirmedOnPress(menu)) {

			if (!isPlainTextScreen(menu->m_nCurrScreen))
				menu->m_bShowMouse = false;

			optionSelected = true;
		}
	} else if (IsConfirmJustReleased()) {
		menu->m_bShowMouse = false;
		optionSelected = true;
	}
}

static bool
IsTextPageLeft(void)
{
	return CPad::GetPad(0)->GetEscapeJustDown() || CPad::GetPad(0)->GetBackJustUp();
}

static void
LeaveMenuPage(CMenuManager *menu, bool &goBack)
{
	if (menu->m_nCurrScreen == MENUPAGE_START_MENU)
		return;

	if (isPlainTextScreen(menu->m_nCurrScreen)) {
		if (IsTextPageLeft()) {
			goBack = true;
		}
	} else if (IsMenuLeft(menu->m_nCurrScreen)) {
		menu->m_bShowMouse = false;
		goBack = true;
	}
}

#ifdef USE_DEBUG_SCRIPT_LOADER
static bool
IsBeforeNewGame(CMenuManager *menu)
{
	return menu->m_nCurrScreen == MENUPAGE_START_MENU || menu->m_nCurrScreen == MENUPAGE_NEW_GAME || menu->m_nCurrScreen == MENUPAGE_NEW_GAME_RELOAD;
}

static bool
StartDebugScript(CMenuManager *menu)
{
	if (IsBeforeNewGame(menu)) {
		if (CPad::GetPad(0)->GetChar('R')) {
			CTheScripts::ScriptToLoad = 1;
			menu->DoSettingsBeforeStartingAGame();
			return true;
		}
		if (CPad::GetPad(0)->GetChar('D')) {
			CTheScripts::ScriptToLoad = 2;
			menu->DoSettingsBeforeStartingAGame();
			return true;
		}
	}
	return false;
}
#endif

static void
PlaySoundOfOption(CMenuManager *menu, int option)
{
	if ((option == MENUACTION_CHANGEMENU) || (option == MENUACTION_POPULATESLOTS_CHANGEMENU)) {
		PlaySoundOfMenuChange(menu);
	} else if (option == MENUACTION_CHECKSAVE) {
		PlaySoundOfSaveCheck(menu);
	} else if (HasPlainOptionSound(option)) {
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
	}
}

static void
ProcessMouseOnOptions(CMenuManager *menu, bool &goUp, bool &goDown, bool &optionSelected)
{
	CheckUpAndDown(menu, goUp, goDown);


	ClickOption(menu, optionSelected);

	if (CPad::GetPad(0)->GetLeftMouse()) {
		DragSlider(menu);
	}
	
#ifdef SCROLLABLE_PAGES
	ScrollLongPage(menu, goUp, goDown);
	
	// Prevent sound on scroll. Mouse wheel is now belongs to us!
	if (!IsWheelScrolling(menu))
#endif

	if (IsChangeInputReleased()) {
		PlaySoundOfSlider(menu);

	}
}

#ifdef PS2_LIKE_MENU
static bool
IsOnHiddenBackButton(CMenuManager *menu)
{
	return menu->m_nCurrScreen != MENUPAGE_MULTIPLAYER_FIND_GAME && strcmp(aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_EntryName, "FEDS_TB") == 0;
}
#endif

#ifdef PS2_LIKE_MENU
static bool
IsPreviousTabPressed(void)
{
	return CPad::GetPad(0)->GetLeftJustDown() || CPad::GetPad(0)->GetAnaloguePadLeft() || CPad::GetPad(0)->GetDPadLeftJustDown()
		|| CPad::GetPad(0)->GetUpJustDown() || CPad::GetPad(0)->GetAnaloguePadUp() || CPad::GetPad(0)->GetDPadUpJustDown();
}
#endif

#ifdef PS2_LIKE_MENU
static bool
IsNextTabPressed(void)
{
	return CPad::GetPad(0)->GetRightJustDown() || CPad::GetPad(0)->GetAnaloguePadRight() || CPad::GetPad(0)->GetDPadRightJustDown()
		|| CPad::GetPad(0)->GetDownJustDown() || CPad::GetPad(0)->GetAnaloguePadDown() || CPad::GetPad(0)->GetDPadDownJustDown();
}
#endif

#ifdef PS2_LIKE_MENU
static bool
IsBackAtTabs(int screen)
{
	return !bottomBarActive &&
		(screen == MENUPAGE_NONE || screen == MENUPAGE_OPTIONS);
}
#endif

void
CMenuManager::ReturnToScreen(int oldScreen, int oldOption)
{
#ifdef PS2_LIKE_MENU
	if (IsBackAtTabs(oldScreen)) {
		bottomBarActive = true;
	} else
#endif
	{
		ChangeScreen(oldScreen, oldOption, true, true);
	}
}

static bool
IsGoingBackToGame(CMenuManager *menu)
{
#ifdef PS2_LIKE_MENU
	return menu->m_nCurrScreen == MENUPAGE_PAUSE_MENU || bottomBarActive;
#else
	return menu->m_nCurrScreen == MENUPAGE_PAUSE_MENU;
#endif
}

static bool
IsOnFirstSavePage(CMenuManager *menu)
{
#ifdef PS2_SAVE_DIALOG
	return menu->m_nCurrScreen == MENUPAGE_CHOOSE_SAVE_SLOT || menu->m_nCurrScreen == MENUPAGE_SAVE;
#else
	return menu->m_nCurrScreen == MENUPAGE_CHOOSE_SAVE_SLOT;
#endif
}

static int
GetPreviousPage(CMenuManager *menu)
{
	return !menu->m_bGameNotLoaded ? aScreens[menu->m_nCurrScreen].m_PreviousPage[1] : aScreens[menu->m_nCurrScreen].m_PreviousPage[0];
}

#ifdef PS2_LIKE_MENU
static int
GetOptionAfterHiddenBackButton(CMenuManager *menu, bool goUp)
{
	return goUp ? menu->m_nCurrOption - 1 : (aScreens[menu->m_nCurrScreen].m_aEntries[0].m_Action == MENUACTION_LABEL);
}
#endif

// returns true when nothing is left to process
static bool
GoBackToPreviousPage(CMenuManager *menu)
{
	menu->ResetHelperText();
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_BACK, 0);
	if (IsGoingBackToGame(menu)) {
		LeavePauseMenu(menu);

		// We're already resuming, we don't need further processing.
#if defined(FIX_BUGS) || defined(PS2_LIKE_MENU)
		return true;
#endif
	}
	else if (IsOnFirstSavePage(menu)) {
		menu->RequestFrontEndShutDown();
	}
	// It's now in ThingsToDoBeforeGoingBack()

	int oldScreen = GetPreviousPage(menu);
	int oldOption = menu->GetPreviousPageOption();

	if (oldScreen != -1) {
		menu->ThingsToDoBeforeGoingBack();

		menu->ReturnToScreen(oldScreen, oldOption);

		// We will go back for sure at this point, why process other things?!
#ifdef FIX_BUGS
		return true;
#endif
	}
	return false;
}

static bool
ChooseOption(CMenuManager *menu, bool &goBack, bool &assumeIncrease)
{
	int option = aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action;
	PlaySoundOfOption(menu, option);
	if (SelectOptionOfScreen(menu, option, goBack, assumeIncrease))
		return true;
	menu->ProcessOnOffMenuOptions();
	return false;
}

static bool
IsNothingDone(bool goUp, bool goDown, bool optionSelected)
{
	return !goDown && !goUp && !optionSelected;
}

static bool
CanMoveUp(CMenuManager *menu, bool goUp)
{
	return goUp && (menu->m_nCurrScreen != MENUPAGE_MULTIPLAYER_FIND_GAME);
}

#ifdef PS2_LIKE_MENU
static bool
HasMovedToHiddenBackButton(CMenuManager *menu, bool goUp, bool goDown)
{
	return (goUp || goDown) && IsOnHiddenBackButton(menu);
}
#endif

static void
MoveUpOrDown(CMenuManager *menu, bool &goUp, bool &goDown)
{
	MoveDown(menu, goDown);
	if (CanMoveUp(menu, goUp)) {
		MoveUp(menu);
	}

	// Hide back button
#ifdef PS2_LIKE_MENU
	if (HasMovedToHiddenBackButton(menu, goUp, goDown))
		menu->m_nCurrOption = GetOptionAfterHiddenBackButton(menu, goUp);
#endif
}

static void
ChooseOrGoBack(CMenuManager *menu, bool &optionSelected, bool &goBack, bool &assumeIncrease)
{
	if (optionSelected && ChooseOption(menu, goBack, assumeIncrease))
		return;

	if (goBack && GoBackToPreviousPage(menu))
		return;

#ifdef PS2_LIKE_MENU
	if (bottomBarActive)
		return;
#endif

	ChangeOptionWithKeys(menu, assumeIncrease);
}

#ifdef PS2_LIKE_MENU
static void
PlayRadioOnSoundPage(CMenuManager *menuManager)
{
	if (bbNames[curBottomBarOption].screenId == MENUPAGE_SOUND_SETTINGS)
		DMAudio.PlayFrontEndTrack(menuManager->m_PrefsRadioStation, TRUE);
}
#endif

static bool
IsEditingText(void)
{
	return pEditString || pControlEdit;
}

#ifdef PS2_LIKE_MENU
bool
CMenuManager::ProcessBottomBar(bool &optionSelected, bool &goUp, bool &goDown)
{
	if (CPad::GetPad(0)->GetLeftMouseJustDown() && hoveredBottomBarOption != -1) {
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
		bottomBarActive = false;
		curBottomBarOption = hoveredBottomBarOption;
		ChangeScreen(bbNames[curBottomBarOption].screenId, 0, true, false);
		PlayRadioOnSoundPage(this);
		return true;
	} else if (bottomBarActive) {
		if (CPad::GetPad(0)->GetEnterJustDown() || CPad::GetPad(0)->GetCrossJustDown()) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			bottomBarActive = false;

			PlayRadioOnSoundPage(this);

			return true;
		} else if (IsPreviousTabPressed()) {

			m_bShowMouse = false;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			curBottomBarOption = ((curBottomBarOption + bbTabCount) - 1) % bbTabCount;
			ChangeScreen(bbNames[curBottomBarOption].screenId, 0, true, true);
			return true;
		} else if (IsNextTabPressed()) {

			m_bShowMouse = false;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			curBottomBarOption = ((curBottomBarOption + bbTabCount) + 1) % bbTabCount;
			ChangeScreen(bbNames[curBottomBarOption].screenId, 0, true, true);
			return true;
		}
		optionSelected = false;
		goDown = false;
		goUp = false;
	}
	return false;
}
#endif

void
CMenuManager::ProcessButtonPresses(void)
{
	if (IsEditingText())
		return;

	bool goBack = false;
	bool optionSelected = false;
	bool goUp = false;
	bool goDown = false;
	bool assumeIncrease = false;

#ifdef USE_DEBUG_SCRIPT_LOADER
	if (StartDebugScript(this))
		return;
#endif

	UpdateMousePosition(this);

	if (hasNativeList(m_nCurrScreen)) {
		// Not split to seperate function in III as in VC, but we need it for scrollable pages :)
		ProcessList(goBack, optionSelected);

	} else if (isPlainTextScreen(m_nCurrScreen)) {
	} else {
		ProcessMouseOnOptions(this, goUp, goDown, optionSelected);
		
	}

	// Centralized enter/back (except some conditions)
	ConfirmOption(this, optionSelected);

	if (IsNothingDone(goUp, goDown, optionSelected)) {
		LeaveMenuPage(this, goBack);
	}

#ifdef PS2_LIKE_MENU
	if (ProcessBottomBar(optionSelected, goUp, goDown))
		return;
#endif

	int prevOption = m_nCurrOption;
	MoveUpOrDown(this, goUp, goDown);

	ChooseOrGoBack(this, optionSelected, goBack, assumeIncrease);
}

#undef GetBackJustUp
#undef GetBackJustDown
#undef ChangeScreen

#endif
