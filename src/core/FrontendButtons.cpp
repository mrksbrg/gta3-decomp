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

void
CMenuManager::ThingsToDoBeforeGoingBack()
{
	if ((m_nCurrScreen == MENUPAGE_SKIN_SELECT) && strcmp(m_aSkinName, m_PrefsSkinFile) != 0) {
		CWorld::Players[0].SetPlayerSkin(m_PrefsSkinFile);
#ifdef CUSTOM_FRONTEND_OPTIONS
	} else if (ScreenHasOption(m_nCurrScreen, "FEA_RSS")) {
#else
	} else if (m_nCurrScreen == MENUPAGE_SOUND_SETTINGS) {
#endif
		if (m_nPrefsAudio3DProviderIndex != -1)
			m_nPrefsAudio3DProviderIndex = DMAudio.GetCurrent3DProviderIndex();
#ifdef TIDY_UP_PBP
		DMAudio.StopFrontEndTrack();
		OutputDebugString("FRONTEND AUDIO TRACK STOPPED");
#endif

#ifdef CUSTOM_FRONTEND_OPTIONS
	} else if (ScreenHasOption(m_nCurrScreen, "FED_RES")) {
#else
	} else if (m_nCurrScreen == MENUPAGE_DISPLAY_SETTINGS) {
#endif
		m_nDisplayVideoMode = m_nPrefsVideoMode;
	}

	if (m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
		CPlayerSkin::EndFrontendSkinEdit();
	}

	if ((m_nCurrScreen == MENUPAGE_SKIN_SELECT) || (m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS)) {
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

	if (option.m_Action == MENUACTION_CFO_DYNAMIC)
		if(option.m_CFODynamic->buttonPressFunc)
			option.m_CFODynamic->buttonPressFunc(FEOPTION_ACTION_FOCUSLOSS);

	if (option.m_Action == MENUACTION_CFO_SELECT && option.m_CFOSelect->onlyApplyOnEnter && option.m_CFOSelect->lastSavedValue != option.m_CFOSelect->displayedValue)
		option.m_CFOSelect->displayedValue = *(int8*)option.m_CFO->value = option.m_CFOSelect->lastSavedValue;

	if (aScreens[m_nCurrScreen].returnPrevPageFunc) {
		aScreens[m_nCurrScreen].returnPrevPageFunc();
	}
#endif
}

int8
CMenuManager::GetPreviousPageOption()
{
#ifndef CUSTOM_FRONTEND_OPTIONS
	return !m_bGameNotLoaded ? aScreens[m_nCurrScreen].m_ParentEntry[1] : aScreens[m_nCurrScreen].m_ParentEntry[0];
#else
	int8 prevPage = !m_bGameNotLoaded ? aScreens[m_nCurrScreen].m_PreviousPage[1] : aScreens[m_nCurrScreen].m_PreviousPage[0];

	if (prevPage == -1) // Game also does same
		return 0;

	prevPage = prevPage == MENUPAGE_NONE ? (!m_bGameNotLoaded ? MENUPAGE_PAUSE_MENU : MENUPAGE_START_MENU) : prevPage;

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
IsChangeInputReleased(void)
{
	return CPad::GetPad(0)->GetLeftMouseJustUp() || CPad::GetPad(0)->GetLeftJustUp() || CPad::GetPad(0)->GetRightJustUp()
	       || CPad::GetPad(0)->GetDPadLeftJustUp() || CPad::GetPad(0)->GetDPadRightJustUp()
	       || CPad::GetPad(0)->GetAnaloguePadLeftJustUp() || CPad::GetPad(0)->GetAnaloguePadRightJustUp()
	       || CPad::GetPad(0)->GetMouseWheelUpJustDown() || CPad::GetPad(0)->GetMouseWheelDownJustDown();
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
IsLeftJustPressed(void)
{
	return CPad::GetPad(0)->GetLeftJustDown() || CPad::GetPad(0)->GetAnaloguePadLeft() || CPad::GetPad(0)->GetDPadLeftJustDown();
}

static void
RestoreSoundSettings(CMenuManager *menu)
{
	menu->m_PrefsSfxVolume = 102;
	menu->m_PrefsSpeakers = 0;
	menu->m_PrefsMusicVolume = 102;
	menu->m_PrefsStereoMono = 0;
	menu->m_PrefsRadioStation = HEAD_RADIO;
	DMAudio.SetMusicMasterVolume(102);
	DMAudio.SetEffectsMasterVolume(menu->m_PrefsSfxVolume);
	DMAudio.SetRadioInCar(menu->m_PrefsRadioStation);
	DMAudio.PlayFrontEndTrack(menu->m_PrefsRadioStation, TRUE);
	menu->SaveSettings();
}

static void
PickInListScreen(CMenuManager *menu, bool &goBack)
{
	switch (menu->m_nCurrExLayer) {
		default:
			goBack = true;
			break;
		case HOVEROPTION_LIST:
			if (menu->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
				menu->m_bWaitingForNewKeyBind = true;
				menu->m_bStartWaitingForKeyBind = true;
				pControlEdit = &menu->m_KeyPressedCode;
			}
			if (menu->m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
				strcpy(menu->m_PrefsSkinFile, menu->m_aSkinName);
				CWorld::Players[0].SetPlayerSkin(menu->m_PrefsSkinFile);
				menu->m_nCurrExLayer = HOVEROPTION_BACK;
				menu->SaveSettings();
			}
			menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
			break;
		case HOVEROPTION_USESKIN:
			menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
			strcpy(menu->m_PrefsSkinFile, menu->m_aSkinName);
			CWorld::Players[0].SetPlayerSkin(menu->m_PrefsSkinFile);
			menu->m_nCurrExLayer = HOVEROPTION_BACK;
			menu->SaveSettings();
			break;
	}
}

static void
ChangeRadioStation(CMenuManager *menu, int changeValueBy)
{
	menu->m_PrefsRadioStation += changeValueBy;
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
	if (DMAudio.IsMP3RadioChannelAvailable()) {
		if (menu->m_PrefsRadioStation < HEAD_RADIO)
			menu->m_PrefsRadioStation = USERTRACK;
		if (menu->m_PrefsRadioStation > USERTRACK)
			menu->m_PrefsRadioStation = HEAD_RADIO;
	} else {
		if (menu->m_PrefsRadioStation < HEAD_RADIO)
			menu->m_PrefsRadioStation = CHATTERBOX;
		if (menu->m_PrefsRadioStation > CHATTERBOX)
			menu->m_PrefsRadioStation = HEAD_RADIO;
	}
	menu->SaveSettings();
	DMAudio.SetRadioInCar(menu->m_PrefsRadioStation);
	DMAudio.PlayFrontEndTrack(menu->m_PrefsRadioStation, TRUE);
	OutputDebugString("FRONTEND RADIO STATION CHANGED");
}

static void
ChangeVideoMode(CMenuManager *menu, int changeValueBy)
{
	RwChar** videoMods = _psGetVideoModeList();
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
	if (changeValueBy > 0) {
		do {
			++menu->m_nDisplayVideoMode;

			if (menu->m_nDisplayVideoMode >= _psGetNumVideModes())
				menu->m_nDisplayVideoMode = 0;
		} while (!videoMods[menu->m_nDisplayVideoMode]);
	} else {
		do {
			--menu->m_nDisplayVideoMode;

			if (menu->m_nDisplayVideoMode < 0)
				menu->m_nDisplayVideoMode = _psGetNumVideModes() - 1;
		} while (!videoMods[menu->m_nDisplayVideoMode]);
	}
}

static void
ChangeLanguage(CMenuManager *menu, int32 language)
{
	menu->m_PrefsLanguage = language;
	menu->m_bFrontEnd_ReloadObrTxtGxt = true;
	menu->InitialiseChangedLanguageSettings();
	menu->SaveSettings();
}

static void
UpdateMousePosition(CMenuManager *menu)
{
	if (!menu->m_bShowMouse && (menu->m_nMouseOldPosX != menu->m_nMousePosX || menu->m_nMouseOldPosY != menu->m_nMousePosY)) {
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
SelectAudioHardware(CMenuManager *menu)
{
	int selectedProvider = menu->m_nPrefsAudio3DProviderIndex;
	if (selectedProvider != -1) {
		menu->m_nPrefsAudio3DProviderIndex = DMAudio.SetCurrent3DProvider(menu->m_nPrefsAudio3DProviderIndex);
		if (selectedProvider == menu->m_nPrefsAudio3DProviderIndex) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
			menu->SetHelperText(0);
		} else {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_FAIL, 0);
			menu->SetHelperText(4);
		}
		menu->SaveSettings();
	}
}

static void
ChangeAudioHardware(CMenuManager *menu, int changeValueBy)
{
	if (menu->m_nPrefsAudio3DProviderIndex != -1) {
		menu->m_nPrefsAudio3DProviderIndex += changeValueBy;
		menu->m_nPrefsAudio3DProviderIndex = Clamp(menu->m_nPrefsAudio3DProviderIndex, 0, DMAudio.GetNum3DProvidersAvailable() - 1);
	}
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

static void
WaitForNewKey(CMenuManager *menu)
{
	menu->m_CurrCntrlAction = menu->GetStartOptionsCntrlConfigScreens() + menu->m_nCurrOption;
	menu->m_bKeyIsOK = true;
	menu->m_bWaitingForNewKeyBind = true;
	menu->m_bStartWaitingForKeyBind = true;
	pControlEdit = &menu->m_KeyPressedCode;
}

static void
ApplyVideoMode(CMenuManager *menu)
{
	if (menu->m_nDisplayVideoMode != menu->m_nPrefsVideoMode) {
		menu->m_nPrefsVideoMode = menu->m_nDisplayVideoMode;
		_psSelectScreenVM(menu->m_nPrefsVideoMode);
		menu->SetHelperText(0);
		menu->SaveSettings();
	}
}

static void
ChangeSpeakers(CMenuManager *menu, int changeValueBy)
{
	if (menu->m_nPrefsAudio3DProviderIndex != -1) {
		menu->m_PrefsSpeakers -= changeValueBy;
		menu->m_PrefsSpeakers = Clamp(menu->m_PrefsSpeakers, 0, 2);
		DMAudio.SetSpeakerConfig(menu->m_PrefsSpeakers);
		menu->SaveSettings();
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
	}
}

static bool
HasPlainOptionSound(int option)
{
	return option != MENUACTION_CHANGEMENU && option != MENUACTION_BRIGHTNESS && option != MENUACTION_DRAWDIST
	       && option != MENUACTION_MUSICVOLUME && option != MENUACTION_SFXVOLUME
	       && option != MENUACTION_CHECKSAVE && option != MENUACTION_UNK24
	       && option != MENUACTION_MOUSESENS && option != MENUACTION_SCREENRES
#ifdef CUSTOM_FRONTEND_OPTIONS
	       && option != MENUACTION_CFO_SLIDER
#endif
	       ;
}

static bool
IsLeftHeld(void)
{
	return CPad::GetPad(0)->GetLeft() || CPad::GetPad(0)->GetPedWalkLeftRight() < 0 || CPad::GetPad(0)->GetDPadLeft();
}

static bool
IsRightHeld(void)
{
	return CPad::GetPad(0)->GetRight() || CPad::GetPad(0)->GetPedWalkLeftRight() > 0 || CPad::GetPad(0)->GetDPadRight();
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
		CPad::GetPad(0)->GetMouseWheelUpJustDown() && m_nCurrScreen != MENUPAGE_KEYBOARD_CONTROLS) {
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

static void
ChangeControlsColumn(CMenuManager *menu, int changeValueBy)
{
	if (changeValueBy < 1) {
		menu->m_nSelectedContSetupColumn = CONTSETUP_PED_COLUMN;
	} else {
		menu->m_nSelectedContSetupColumn = CONTSETUP_VEHICLE_COLUMN;
	}
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
}

#ifdef FIX_BUGS
static void
ChangeControllerConfig(CMenuManager *menu, int changeValueBy)
{
	CPad::GetPad(0)->Mode += changeValueBy;
	if (CPad::GetPad(0)->Mode > 3)
		CPad::GetPad(0)->Mode = 0;
	else if (CPad::GetPad(0)->Mode < 0)
		CPad::GetPad(0)->Mode = 3;
}
#endif

static void
LeavePauseMenu(CMenuManager *menu)
{
	if (!menu->m_bGameNotLoaded && !menu->m_bMenuStateChanged) {
		if (menu->m_PrefsVsyncDisp != menu->m_PrefsVsync) {
			menu->m_PrefsVsync = menu->m_PrefsVsyncDisp;
		}
		menu->RequestFrontEndShutDown();
	}
}

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
ShowNextValue(CMenuManager *menu, CMenuScreenCustom::CMenuEntry &option)
{
	option.m_CFOSelect->displayedValue++;
	if (option.m_CFOSelect->displayedValue >= option.m_CFOSelect->numRightTexts || option.m_CFOSelect->displayedValue < 0)
		option.m_CFOSelect->displayedValue = 0;
}
#endif

void
CMenuManager::OpenSaveSlot(int saveSlot)
{
	if (saveSlot >= 2 && saveSlot <= 9) {
		m_nCurrSaveSlot = saveSlot - 2;
		if (Slots[m_nCurrSaveSlot + 1] != SLOT_EMPTY && Slots[m_nCurrSaveSlot + 1] != SLOT_CORRUPTED) {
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
		if (menu->m_nHoverOption >= HOVEROPTION_RADIO_0 && menu->m_nHoverOption <= HOVEROPTION_RADIO_9) {
			SelectRadioUnderMouse(menu);
		} else if (menu->m_nHoverOption == HOVEROPTION_RANDOM_ITEM
			&& aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action != MENUACTION_RESUME) {
			menu->m_nCurrOption = menu->m_nOptionMouseHovering;
			optionSelected = true;
		}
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

static void
PlaySoundOfSlider(CMenuManager *menu)
{
	int option = aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action;
	if (option == MENUACTION_BRIGHTNESS || option == MENUACTION_DRAWDIST
#ifdef CUSTOM_FRONTEND_OPTIONS
		|| option == MENUACTION_CFO_SLIDER
#endif
		)
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
	else if (option == MENUACTION_SFXVOLUME)
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_AUDIO_TEST, 0);
	else if (option == MENUACTION_MOUSESENS)
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
}

static void
ConfirmOption(CMenuManager *menu, bool &optionSelected)
{
	if (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action != MENUACTION_RESUME) {
		if (IsConfirmJustPressed() ||
			(isPlainTextScreen(menu->m_nCurrScreen) && CPad::GetPad(0)->GetLeftMouseJustDown())) {

			if (!isPlainTextScreen(menu->m_nCurrScreen))
				menu->m_bShowMouse = false;

			optionSelected = true;
		}
	} else {
		if (IsConfirmJustReleased()) {
			menu->m_bShowMouse = false;
			optionSelected = true;
		}
	}
}

static void
RestoreDisplaySettings(CMenuManager *menu)
{
	menu->m_PrefsFrameLimiter = true;
	menu->m_PrefsBrightness = 256;
	menu->m_PrefsVsyncDisp = true;
	menu->m_PrefsLOD = 1.2f;
	menu->m_PrefsVsync = true;
	CRenderer::ms_lodDistScale = 1.2f;
#ifdef ASPECT_RATIO_SCALE
	menu->m_PrefsUseWideScreen = AR_AUTO;
#else
	menu->m_PrefsUseWideScreen = false;
#endif
	menu->m_PrefsShowSubtitles = true;
	menu->m_nDisplayVideoMode = menu->m_nPrefsVideoMode;
#if GTA_VERSION >= GTA3_PC_11
	if (_dwOperatingSystemVersion == OS_WIN98) {
		CMBlur::BlurOn = false;
		CMBlur::MotionBlurClose();
	} else {
		CMBlur::BlurOn = true;
		CMBlur::MotionBlurOpen(Scene.camera);
	}
#else
	CMBlur::BlurOn = true;
#endif
#ifdef CUSTOM_FRONTEND_OPTIONS
	extern void RestoreDefGraphics(int8);
	extern void RestoreDefDisplay(int8);

	RestoreDefGraphics(FEOPTION_ACTION_SELECT);
	RestoreDefDisplay(FEOPTION_ACTION_SELECT);
#endif
	menu->SaveSettings();
}

static void
RestoreControls(CMenuManager *menu)
{
	ControlsManager.MakeControllerActionsBlank();
	ControlsManager.InitDefaultControlConfiguration();
	ControlsManager.InitDefaultControlConfigMouse(MousePointerStateHelper.GetMouseSetUp());
#if !defined RW_GL3
	if (AllValidWinJoys.m_aJoys[JOYSTICK1].m_bInitialised) {
		DIDEVCAPS devCaps;
		devCaps.dwSize = sizeof(DIDEVCAPS);
		PSGLOBAL(joy1)->GetCapabilities(&devCaps);
		ControlsManager.InitDefaultControlConfigJoyPad(devCaps.dwButtons);
	}
#else
	if (PSGLOBAL(joy1id) != -1 && glfwJoystickPresent(PSGLOBAL(joy1id))) {
		int count;
		glfwGetJoystickButtons(PSGLOBAL(joy1id), &count);
		ControlsManager.InitDefaultControlConfigJoyPad(count);
	}
#endif
	menu->m_ControlMethod = CONTROL_STANDARD;
#ifdef FIX_BUGS
	MousePointerStateHelper.bInvertVertically = true;
	TheCamera.m_fMouseAccelVertical = 0.003f;
#else
	MousePointerStateHelper.bInvertVertically = false;
#endif
	TheCamera.m_fMouseAccelHorzntl = 0.0025f;
	CVehicle::m_bDisableMouseSteering = true;
	TheCamera.m_bHeadBob = false;
	menu->SaveSettings();
#ifdef LOAD_INI_SETTINGS
	SaveINIControllerSettings();
#endif
}

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
SelectCustomOption(CMenuManager *menu, CMenuScreenCustom::CMenuEntry &option)
{
	if (!option.m_CFOSelect->onlyApplyOnEnter) {
		ShowNextValue(menu, option);
	}
	int8 oldValue = *(int8*)option.m_CFO->value;

	*(int8*)option.m_CFO->value = option.m_CFOSelect->lastSavedValue = option.m_CFOSelect->displayedValue;

	// Now everything is saved in .ini, and LOAD_INI_SETTINGS is fundamental for CFO
	// if (option.m_CFOSelect->save)
		menu->SaveSettings();

	if (option.m_CFOSelect->displayedValue != oldValue && option.m_CFOSelect->changeFunc)
		option.m_CFOSelect->changeFunc(oldValue, option.m_CFOSelect->displayedValue);
}
#endif

#ifdef ASPECT_RATIO_SCALE
static void
ChangeAspectRatio(CMenuManager *menu, int changeValueBy)
{
	if (changeValueBy > 0) {
		menu->m_PrefsUseWideScreen++;
		if (menu->m_PrefsUseWideScreen > AR_MAX-1)
			menu->m_PrefsUseWideScreen = 0;
	} else {
		menu->m_PrefsUseWideScreen--;
		if (menu->m_PrefsUseWideScreen < 0)
			menu->m_PrefsUseWideScreen = AR_MAX-1;
	}
}
#endif

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
ChangeShownValue(CMenuScreenCustom::CMenuEntry &option, int changeValueBy)
{
	if (changeValueBy > 0) {
		option.m_CFOSelect->displayedValue++;
		if (option.m_CFOSelect->displayedValue >= option.m_CFOSelect->numRightTexts)
			option.m_CFOSelect->displayedValue = 0;
	} else {
		option.m_CFOSelect->displayedValue--;
		if (option.m_CFOSelect->displayedValue < 0)
			option.m_CFOSelect->displayedValue = option.m_CFOSelect->numRightTexts - 1;
	}
}
#endif

static void
MoveSliderWithKeys(CMenuManager *menu)
{
	if (IsLeftHeld()) {
		static uint32 lastSliderDecrease = 0;
		if (CTimer::GetTimeInMillisecondsPauseMode() - lastSliderDecrease > 150) {
			menu->CheckSliderMovement(-1);
			lastSliderDecrease = CTimer::GetTimeInMillisecondsPauseMode();
		}
	} else if (IsRightHeld()) {
		static uint32 lastSliderIncrease = 0;
		if (CTimer::GetTimeInMillisecondsPauseMode() - lastSliderIncrease > 150) {
			menu->CheckSliderMovement(1);
			lastSliderIncrease = CTimer::GetTimeInMillisecondsPauseMode();
		}
	}
}

void
CMenuManager::CheckDecrease(bool &decrease)
{
	if (IsLeftJustPressed()) {
		m_bShowMouse = false;
		decrease = true;
	} else if (
#ifdef SCROLLABLE_PAGES
		!SCREEN_HAS_AUTO_SCROLLBAR &&
#endif
		CPad::GetPad(0)->GetMouseWheelDownJustDown() && m_nCurrScreen != MENUPAGE_KEYBOARD_CONTROLS) {
		decrease = true;
		CheckSliderMovement(-1);
		m_bShowMouse = true;
	}
}

static void
LeaveMenuPage(CMenuManager *menu, bool &goBack)
{
	if (menu->m_nCurrScreen != MENUPAGE_START_MENU) {
		if (isPlainTextScreen(menu->m_nCurrScreen)) {
			if (CPad::GetPad(0)->GetEscapeJustDown() || CPad::GetPad(0)->GetBackJustUp()) {
				goBack = true;
			}
		} else {
			if (IsMenuLeft(menu->m_nCurrScreen)) {
				menu->m_bShowMouse = false;
				goBack = true;
			}
		}
	}
}

static void
SelectSkin(CMenuManager *menu, bool &goBack)
{
	if (menu->m_nSkinsTotal > 0) {
		menu->m_pSelectedSkin = menu->m_pSkinListHead.nextSkin;
		strcpy(menu->m_PrefsSkinFile, menu->m_aSkinName);
		CWorld::Players[0].SetPlayerSkin(menu->m_PrefsSkinFile);
		menu->SaveSettings();
	} else {
		goBack = true;
	}
}

#ifdef USE_DEBUG_SCRIPT_LOADER
static bool
StartDebugScript(CMenuManager *menu)
{
	if (menu->m_nCurrScreen == MENUPAGE_START_MENU || menu->m_nCurrScreen == MENUPAGE_NEW_GAME || menu->m_nCurrScreen == MENUPAGE_NEW_GAME_RELOAD) {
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
ChangeValueOfOption(CMenuManager *menu, int changeValueBy)
{
	switch (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action) {
#ifdef FIX_BUGS
		case MENUACTION_CTRLCONFIG:
			ChangeControllerConfig(menu, changeValueBy);
			menu->SaveSettings();
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
			break;
#endif
		case MENUACTION_RADIO:
			ChangeRadioStation(menu, changeValueBy);
			break;
#ifdef ASPECT_RATIO_SCALE
		case MENUACTION_WIDESCREEN:
			ChangeAspectRatio(menu, changeValueBy);
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
			menu->SaveSettings();
			break;
#endif
		case MENUACTION_SCREENRES:
			if (menu->m_bGameNotLoaded) {
				ChangeVideoMode(menu, changeValueBy);
			}
			break;
		case MENUACTION_AUDIOHW:
			ChangeAudioHardware(menu, changeValueBy);
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			break;
		case MENUACTION_SPEAKERCONF:
			ChangeSpeakers(menu, changeValueBy);
			break;
		case MENUACTION_CTRLMETHOD:
			menu->m_ControlMethod = !menu->m_ControlMethod;
			CCamera::m_bUseMouse3rdPerson = !menu->m_ControlMethod;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
			menu->SaveSettings();
			break;
#ifdef CUSTOM_FRONTEND_OPTIONS
		case MENUACTION_CFO_SELECT:
		case MENUACTION_CFO_DYNAMIC:
			CMenuScreenCustom::CMenuEntry &option = aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption];
			if (option.m_Action == MENUACTION_CFO_SELECT) {
				if (option.m_CFOSelect->disableIfGameLoaded && !menu->m_bGameNotLoaded)
					break;
				
				ChangeShownValue(option, changeValueBy);
				if (!option.m_CFOSelect->onlyApplyOnEnter) {
					int8 oldValue = *(int8*)option.m_CFO->value;

					*(int8*)option.m_CFO->value = option.m_CFOSelect->lastSavedValue = option.m_CFOSelect->displayedValue;

					// Now everything is saved in .ini, and LOAD_INI_SETTINGS is fundamental for CFO
					// if (option.m_CFOSelect->save)
						menu->SaveSettings();

					if (option.m_CFOSelect->displayedValue != oldValue && option.m_CFOSelect->changeFunc)
						option.m_CFOSelect->changeFunc(oldValue, option.m_CFOSelect->displayedValue);
				}
			} else if (option.m_Action == MENUACTION_CFO_DYNAMIC && option.m_CFODynamic->buttonPressFunc) {
				option.m_CFODynamic->buttonPressFunc(changeValueBy > 0 ? FEOPTION_ACTION_RIGHT : FEOPTION_ACTION_LEFT);
			}
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);

			break;
#endif
	}
	menu->ProcessOnOffMenuOptions();
	if (menu->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
		ChangeControlsColumn(menu, changeValueBy);
	}
}

static void
ChangeOptionWithKeys(CMenuManager *menu, bool assumeIncrease)
{
	int changeValueBy = 0;
	bool decrease = false;
	bool increase = assumeIncrease;
	MoveSliderWithKeys(menu);

	menu->CheckIncrease(increase);

	menu->CheckDecrease(decrease);

	if (increase)
		changeValueBy++;
	else if (decrease)
		changeValueBy--;

	if (changeValueBy != 0) {
		ChangeValueOfOption(menu, changeValueBy);
	}
}

static void
RestoreDefaultSettings(CMenuManager *menu)
{
	if (menu->m_nCurrScreen == MENUPAGE_SOUND_SETTINGS) {
		RestoreSoundSettings(menu);
	} else if (menu->m_nCurrScreen == MENUPAGE_DISPLAY_SETTINGS) {
		RestoreDisplaySettings(menu);
	} else if ((menu->m_nCurrScreen != MENUPAGE_SKIN_SELECT_OLD) && (menu->m_nCurrScreen == MENUPAGE_CONTROLLER_PC)) {
		RestoreControls(menu);
	}
}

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

void
CMenuManager::ProcessButtonPresses(void)
{
	if (pEditString || pControlEdit)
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
		CheckUpAndDown(this, goUp, goDown);


		ClickOption(this, optionSelected);

		if (CPad::GetPad(0)->GetLeftMouse()) {
			DragSlider(this);
		}
		
#ifdef SCROLLABLE_PAGES
		ScrollLongPage(this, goUp, goDown);
		
		// Prevent sound on scroll. Mouse wheel is now belongs to us!
		if (!IsWheelScrolling(this))
#endif

		if (IsChangeInputReleased()) {
			PlaySoundOfSlider(this);

		}
		
	}

	// Centralized enter/back (except some conditions)
	ConfirmOption(this, optionSelected);

	if (!goDown && !goUp && !optionSelected) {
		LeaveMenuPage(this, goBack);
	}

#ifdef PS2_LIKE_MENU
	if (CPad::GetPad(0)->GetLeftMouseJustDown() && hoveredBottomBarOption != -1) {
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
		bottomBarActive = false;
		curBottomBarOption = hoveredBottomBarOption;
		ChangeScreen(bbNames[curBottomBarOption].screenId, 0, true, false);
		if (bbNames[curBottomBarOption].screenId == MENUPAGE_SOUND_SETTINGS)
			DMAudio.PlayFrontEndTrack(m_PrefsRadioStation, TRUE);
		return;
	} else if (bottomBarActive) {
		if (CPad::GetPad(0)->GetEnterJustDown() || CPad::GetPad(0)->GetCrossJustDown()) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			bottomBarActive = false;

			if (bbNames[curBottomBarOption].screenId == MENUPAGE_SOUND_SETTINGS)
				DMAudio.PlayFrontEndTrack(m_PrefsRadioStation, TRUE);

			return;
		} else if (CPad::GetPad(0)->GetLeftJustDown() || CPad::GetPad(0)->GetAnaloguePadLeft() || CPad::GetPad(0)->GetDPadLeftJustDown()
			|| CPad::GetPad(0)->GetUpJustDown() || CPad::GetPad(0)->GetAnaloguePadUp() || CPad::GetPad(0)->GetDPadUpJustDown()) {

			m_bShowMouse = false;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			curBottomBarOption = ((curBottomBarOption + bbTabCount) - 1) % bbTabCount;
			ChangeScreen(bbNames[curBottomBarOption].screenId, 0, true, true);
			return;
		} else if (CPad::GetPad(0)->GetRightJustDown() || CPad::GetPad(0)->GetAnaloguePadRight() || CPad::GetPad(0)->GetDPadRightJustDown()
			|| CPad::GetPad(0)->GetDownJustDown() || CPad::GetPad(0)->GetAnaloguePadDown() || CPad::GetPad(0)->GetDPadDownJustDown()) {

			m_bShowMouse = false;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			curBottomBarOption = ((curBottomBarOption + bbTabCount) + 1) % bbTabCount;
			ChangeScreen(bbNames[curBottomBarOption].screenId, 0, true, true);
			return;
		}
		optionSelected = false;
		goDown = false;
		goUp = false;
	}
#endif

	int prevOption = m_nCurrOption;
	MoveDown(this, goDown);
	if (goUp && (m_nCurrScreen != MENUPAGE_MULTIPLAYER_FIND_GAME)) {
		MoveUp(this);
	}

	// Hide back button
#ifdef PS2_LIKE_MENU
	if ((goUp || goDown) && m_nCurrScreen != MENUPAGE_MULTIPLAYER_FIND_GAME && strcmp(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_EntryName, "FEDS_TB") == 0)
		m_nCurrOption = goUp ? m_nCurrOption - 1 : (aScreens[m_nCurrScreen].m_aEntries[0].m_Action == MENUACTION_LABEL);
#endif

	if (optionSelected) {
		int option = aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_Action;
		PlaySoundOfOption(this, option);

		if ((m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) || (m_nCurrScreen == MENUPAGE_SKIN_SELECT)) {
			PickInListScreen(this, goBack);
		} else if (aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_TargetMenu == MENUPAGE_NEW_GAME_RELOAD && m_bGameNotLoaded) {
			DoSettingsBeforeStartingAGame();
/*		} else if (m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
			// .. either empty or there was some outer if. :shrug: pointless anyway, keyboard_controls is handled in first if.
*/
		} else if (m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
			SelectSkin(this, goBack);
		} else if (m_nCurrScreen != MENUPAGE_MULTIPLAYER_FIND_GAME) {
			option = aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_Action;
			switch (option) {
				case MENUACTION_RADIO:
					assumeIncrease = true;
					break;
				case MENUACTION_LANG_ENG:
					ChangeLanguage(this, LANGUAGE_AMERICAN);
					break;
				case MENUACTION_LANG_FRE:
					ChangeLanguage(this, LANGUAGE_FRENCH);
					break;
				case MENUACTION_LANG_GER:
					ChangeLanguage(this, LANGUAGE_GERMAN);
					break;
				case MENUACTION_LANG_ITA:
					ChangeLanguage(this, LANGUAGE_ITALIAN);
					break;
				case MENUACTION_LANG_SPA:
					ChangeLanguage(this, LANGUAGE_SPANISH);
					break;
				case MENUACTION_POPULATESLOTS_CHANGEMENU:
					PcSaveHelper.PopulateSlotInfo();

					// fall through
				case MENUACTION_CHANGEMENU:
				{
					bool changeMenu = true;
					int saveSlot = aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_SaveSlot;

					// This should be unused.
					if (saveSlot >= 2 && saveSlot <= 9) {
						m_nCurrSaveSlot = saveSlot - 2;
						switch (m_nCurrScreen) {
						case MENUPAGE_CHOOSE_LOAD_SLOT:
							if (Slots[m_nCurrSaveSlot + 1] != SLOT_EMPTY)
								changeMenu = false;

							break;
						case MENUPAGE_CHOOSE_DELETE_SLOT:
							if (Slots[m_nCurrSaveSlot + 1] == SLOT_EMPTY)
								changeMenu = false;

							break;
						}
					}
					if (changeMenu) {
						if (strcmp(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_EntryName, "FEDS_TB") == 0) {
							goBack = true;
							break;
						} else {
							ChangeScreen(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_TargetMenu, 0, true, true);
						}
					}
					break;
				}
				case MENUACTION_CHECKSAVE:
				{
					int saveSlot = aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_SaveSlot;

					OpenSaveSlot(saveSlot);
					break;
				}
				case MENUACTION_NEWGAME:
					DoSettingsBeforeStartingAGame();
					break;
				case MENUACTION_RELOADIDE:
					CFileLoader::ReloadObjectTypes("GTA3.IDE");
					break;
				case MENUACTION_RELOADIPL:
					CGame::ReloadIPLs();
					break;
				case MENUACTION_SHOWCULL:
					gbShowCullZoneDebugStuff = !gbShowCullZoneDebugStuff;
					break;
				case MENUACTION_MEMCARDSAVECONFIRM:
					return;
				case MENUACTION_RESUME_FROM_SAVEZONE:
					RequestFrontEndShutDown();
					break;
				case MENUACTION_MPMAP_LIBERTY:
				case MENUACTION_MPMAP_REDLIGHT:
				case MENUACTION_MPMAP_CHINATOWN:
				case MENUACTION_MPMAP_TOWER:
				case MENUACTION_MPMAP_SEWER:
				case MENUACTION_MPMAP_INDUSTPARK:
				case MENUACTION_MPMAP_DOCKS:
				case MENUACTION_MPMAP_STAUNTON:
					m_SelectedMap = option - MENUACTION_MPMAP_LIBERTY;
					SaveSettings();
					ChangeScreen(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_TargetMenu, 0, true, true);
					break;
				case MENUACTION_MPMAP_DEATHMATCH1:
				case MENUACTION_MPMAP_DEATHMATCH2:
				case MENUACTION_MPMAP_TEAMDEATH1:
				case MENUACTION_MPMAP_TEAMDEATH2:
				case MENUACTION_MPMAP_STASH:
				case MENUACTION_MPMAP_CAPTURE:
				case MENUACTION_MPMAP_RATRACE:
				case MENUACTION_MPMAP_DOMINATION:
					m_SelectedGameType = option - MENUACTION_MPMAP_DEATHMATCH1;
					SaveSettings();
					ChangeScreen(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_TargetMenu, 0, true, true);
					break;
				case MENUACTION_KEYBOARDCTRLS:
					ChangeScreen(MENUPAGE_KEYBOARD_CONTROLS, 0, true, true);
					m_nSelectedListRow = 0;
					m_nCurrExLayer = HOVEROPTION_LIST;
					break;
				case MENUACTION_GETKEY:
					WaitForNewKey(this);
					break;
				case MENUACTION_CANCELGAME:
					DMAudio.Service();
					RsEventHandler(rsQUITAPP, nil);
					break;
				case MENUACTION_RESUME:
					goBack = true;
					break;
				case MENUACTION_DONTCANCEL:
					ChangeScreen(!m_bGameNotLoaded ? aScreens[m_nCurrScreen].m_PreviousPage[1] : aScreens[m_nCurrScreen].m_PreviousPage[0],
						GetPreviousPageOption(), true, true);
					break;
				case MENUACTION_SCREENRES:
					ApplyVideoMode(this);
				    break;
				case MENUACTION_AUDIOHW:
				{
					SelectAudioHardware(this);
					break;
				}
				case MENUACTION_SPEAKERCONF:
					assumeIncrease = true;
					break;
				case MENUACTION_PLAYERSETUP:
					CPlayerSkin::BeginFrontendSkinEdit();
					ChangeScreen(MENUPAGE_SKIN_SELECT, 0, true, true);
					m_nCurrExLayer = HOVEROPTION_LIST;
					m_bSkinsEnumerated = false;
					break;
				case MENUACTION_RESTOREDEF:
					RestoreDefaultSettings(this);
					SetHelperText(2);
					break;
				case MENUACTION_CTRLMETHOD:
					assumeIncrease = true;
					break;
				case MENUACTION_LOADRADIO:
					ChangeScreen(MENUPAGE_SOUND_SETTINGS, 0, true, true);
					DMAudio.PlayFrontEndTrack(m_PrefsRadioStation, TRUE);
					OutputDebugString("STARTED PLAYING FRONTEND AUDIO TRACK");
					break;
#ifdef MISSION_REPLAY
				case MENUACTION_REJECT_RETRY:
					doingMissionRetry = false;
					AllowMissionReplay = 0;
					RequestFrontEndShutDown();
					break;
				case MENUACTION_UNK114:
					doingMissionRetry = false;
					RequestFrontEndShutDown();
					RetryMission(MISSION_RETRY_TYPE_BEGIN_RESTARTING);
					return;
#endif
#ifdef CUSTOM_FRONTEND_OPTIONS
				case MENUACTION_CFO_SELECT:
				case MENUACTION_CFO_DYNAMIC:
					CMenuScreenCustom::CMenuEntry &option = aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption];
					if (option.m_Action == MENUACTION_CFO_SELECT) {
						if (option.m_CFOSelect->disableIfGameLoaded && !m_bGameNotLoaded)
							break;

						SelectCustomOption(this, option);

					} else if (option.m_Action == MENUACTION_CFO_DYNAMIC) {
						if (option.m_CFODynamic->buttonPressFunc)
							option.m_CFODynamic->buttonPressFunc(FEOPTION_ACTION_SELECT);
					}

					break;
#endif
			}
		}
		ProcessOnOffMenuOptions();
	}

	if (goBack) {
		ResetHelperText();
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_BACK, 0);
#ifdef PS2_LIKE_MENU
		if (m_nCurrScreen == MENUPAGE_PAUSE_MENU || bottomBarActive) {
#else
		if (m_nCurrScreen == MENUPAGE_PAUSE_MENU) {
#endif
			LeavePauseMenu(this);

			// We're already resuming, we don't need further processing.
#if defined(FIX_BUGS) || defined(PS2_LIKE_MENU)
			return;
#endif
		}
#ifdef PS2_SAVE_DIALOG
		else if (m_nCurrScreen == MENUPAGE_CHOOSE_SAVE_SLOT || m_nCurrScreen == MENUPAGE_SAVE) {
#else
		else if (m_nCurrScreen == MENUPAGE_CHOOSE_SAVE_SLOT) {
#endif
			RequestFrontEndShutDown();
		}
		// It's now in ThingsToDoBeforeGoingBack()

		int oldScreen = !m_bGameNotLoaded ? aScreens[m_nCurrScreen].m_PreviousPage[1] : aScreens[m_nCurrScreen].m_PreviousPage[0];
		int oldOption = GetPreviousPageOption();

		if (oldScreen != -1) {
			ThingsToDoBeforeGoingBack();

#ifdef PS2_LIKE_MENU
			if (!bottomBarActive &&
				(oldScreen == MENUPAGE_NONE || oldScreen == MENUPAGE_OPTIONS)) {
				bottomBarActive = true;
			} else
#endif
			{
				ChangeScreen(oldScreen, oldOption, true, true);
			}

			// We will go back for sure at this point, why process other things?!
#ifdef FIX_BUGS
			return;
#endif
		}
	}

#ifdef PS2_LIKE_MENU
	if (bottomBarActive)
		return;
#endif

	ChangeOptionWithKeys(this, assumeIncrease);
}

#undef GetBackJustUp
#undef GetBackJustDown
#undef ChangeScreen

#endif
