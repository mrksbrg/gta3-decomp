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

extern int GetOptionCount(int screen);
extern int32 *pControlEdit;
#define SCROLLABLE_PAGES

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
StartWaitingForKey(CMenuManager *menu)
{
	menu->m_bWaitingForNewKeyBind = true;
	menu->m_bStartWaitingForKeyBind = true;
	pControlEdit = &menu->m_KeyPressedCode;
}

static void
PutOnChosenSkin(CMenuManager *menu)
{
	strcpy(menu->m_PrefsSkinFile, menu->m_aSkinName);
	CWorld::Players[0].SetPlayerSkin(menu->m_PrefsSkinFile);
	menu->m_nCurrExLayer = HOVEROPTION_BACK;
	menu->SaveSettings();
}

// What a chosen option asks the menu to do next
struct WishOfOption
{
	bool goBack;
	bool assumeIncrease;
};

static void
PickInListScreen(CMenuManager *menu, WishOfOption &wish)
{
	switch (menu->m_nCurrExLayer) {
		default:
			wish.goBack = true;
			break;
		case HOVEROPTION_LIST:
			if (menu->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
				StartWaitingForKey(menu);
			}
			if (menu->m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
				PutOnChosenSkin(menu);
			}
			menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
			break;
		case HOVEROPTION_USESKIN:
			menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
			PutOnChosenSkin(menu);
			break;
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
TellOfAudioHardware(CMenuManager *menu, int selectedProvider)
{
	if (selectedProvider == menu->m_nPrefsAudio3DProviderIndex) {
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		menu->SetHelperText(0);
	} else {
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_FAIL, 0);
		menu->SetHelperText(4);
	}
}

static void
SelectAudioHardware(CMenuManager *menu)
{
	int selectedProvider = menu->m_nPrefsAudio3DProviderIndex;
	if (selectedProvider != -1) {
		menu->m_nPrefsAudio3DProviderIndex = DMAudio.SetCurrent3DProvider(menu->m_nPrefsAudio3DProviderIndex);
		TellOfAudioHardware(menu, selectedProvider);
		menu->SaveSettings();
	}
}

static void
WaitForNewKey(CMenuManager *menu)
{
	menu->m_CurrCntrlAction = menu->GetStartOptionsCntrlConfigScreens() + menu->m_nCurrOption;
	menu->m_bKeyIsOK = true;
	StartWaitingForKey(menu);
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

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
ShowNextValue(CMenuManager *menu, CMenuScreenCustom::CMenuEntry &option)
{
	option.m_CFOSelect->displayedValue++;
	if (option.m_CFOSelect->displayedValue >= option.m_CFOSelect->numRightTexts || option.m_CFOSelect->displayedValue < 0)
		option.m_CFOSelect->displayedValue = 0;
}
#endif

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

static void
SelectSkin(CMenuManager *menu, WishOfOption &wish)
{
	if (menu->m_nSkinsTotal > 0) {
		menu->m_pSelectedSkin = menu->m_pSkinListHead.nextSkin;
		strcpy(menu->m_PrefsSkinFile, menu->m_aSkinName);
		CWorld::Players[0].SetPlayerSkin(menu->m_PrefsSkinFile);
		menu->SaveSettings();
	} else {
		wish.goBack = true;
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

static bool
IsChosenSlotEmpty(CMenuManager *menu)
{
	return Slots[menu->m_nCurrSaveSlot + 1] == SLOT_EMPTY;
}

static bool
HasUsableSlot(CMenuManager *menu)
{
	bool changeMenu = true;
	int saveSlot = aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_SaveSlot;

	// This should be unused.
	if (saveSlot >= 2 && saveSlot <= 9) {
		menu->m_nCurrSaveSlot = saveSlot - 2;
		switch (menu->m_nCurrScreen) {
		case MENUPAGE_CHOOSE_LOAD_SLOT:
			if (!IsChosenSlotEmpty(menu))
				changeMenu = false;

			break;
		case MENUPAGE_CHOOSE_DELETE_SLOT:
			if (IsChosenSlotEmpty(menu))
				changeMenu = false;

			break;
		}
	}
	return changeMenu;
}

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
ConfirmCustomOption(CMenuManager *menu, CMenuScreenCustom::CMenuEntry &option)
{
	if (option.m_Action == MENUACTION_CFO_SELECT) {
		if (option.m_CFOSelect->disableIfGameLoaded && !menu->m_bGameNotLoaded)
			return;

		SelectCustomOption(menu, option);

	} else if (option.m_Action == MENUACTION_CFO_DYNAMIC && option.m_CFODynamic->buttonPressFunc) {
		option.m_CFODynamic->buttonPressFunc(FEOPTION_ACTION_SELECT);
	}
}
#endif

static bool
ChangeSettings(CMenuManager *menu, int option)
{
	switch (option) {
		case MENUACTION_GETKEY:
			WaitForNewKey(menu);
			break;
		case MENUACTION_SCREENRES:
			ApplyVideoMode(menu);
		    break;
		case MENUACTION_AUDIOHW:
		{
			SelectAudioHardware(menu);
			break;
		}
		case MENUACTION_RESTOREDEF:
			RestoreDefaultSettings(menu);
			menu->SetHelperText(2);
			break;
#ifdef CUSTOM_FRONTEND_OPTIONS
		case MENUACTION_CFO_SELECT:
		case MENUACTION_CFO_DYNAMIC:
			CMenuScreenCustom::CMenuEntry &option = aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption];
			ConfirmCustomOption(menu, option);

			break;
#endif
	}
	return false;
}

static bool
StartOrStopGame(CMenuManager *menu, int option)
{
	switch (option) {
		case MENUACTION_CHECKSAVE:
		{
			int saveSlot = aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_SaveSlot;

			menu->OpenSaveSlot(saveSlot);
			break;
		}
		case MENUACTION_NEWGAME:
			menu->DoSettingsBeforeStartingAGame();
			break;
		case MENUACTION_RESUME_FROM_SAVEZONE:
			menu->RequestFrontEndShutDown();
			break;
		case MENUACTION_CANCELGAME:
			DMAudio.Service();
			RsEventHandler(rsQUITAPP, nil);
			break;
#ifdef MISSION_REPLAY
		case MENUACTION_REJECT_RETRY:
			doingMissionRetry = false;
			AllowMissionReplay = 0;
			menu->RequestFrontEndShutDown();
			break;
		case MENUACTION_UNK114:
			doingMissionRetry = false;
			menu->RequestFrontEndShutDown();
			RetryMission(MISSION_RETRY_TYPE_BEGIN_RESTARTING);
			return true;
#endif
		default:
			return ChangeSettings(menu, option);
	}
	return false;
}

static bool
ReloadOrShowPlaces(CMenuManager *menu, int option)
{
	switch (option) {
		case MENUACTION_RELOADIDE:
			CFileLoader::ReloadObjectTypes("GTA3.IDE");
			break;
		case MENUACTION_RELOADIPL:
			CGame::ReloadIPLs();
			break;
		case MENUACTION_SHOWCULL:
			gbShowCullZoneDebugStuff = !gbShowCullZoneDebugStuff;
			break;
		default:
			return StartOrStopGame(menu, option);
	}
	return false;
}

void
CMenuManager::OpenTargetPage(WishOfOption &wish)
{
	if (HasUsableSlot(this)) {
		if (strcmp(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_EntryName, "FEDS_TB") == 0) {
			wish.goBack = true;
		} else {
			ChangeScreen(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_TargetMenu, 0, true, true);
		}
	}
}

// The options that choose a map
struct tMapOption
{
	int option;
};

static const tMapOption aMapOptions[] = {
	{ MENUACTION_MPMAP_LIBERTY },
	{ MENUACTION_MPMAP_REDLIGHT },
	{ MENUACTION_MPMAP_CHINATOWN },
	{ MENUACTION_MPMAP_TOWER },
	{ MENUACTION_MPMAP_SEWER },
	{ MENUACTION_MPMAP_INDUSTPARK },
	{ MENUACTION_MPMAP_DOCKS },
	{ MENUACTION_MPMAP_STAUNTON },
};

// The options that choose a type of game
struct tGameTypeOption
{
	int option;
};

static const tGameTypeOption aGameTypeOptions[] = {
	{ MENUACTION_MPMAP_DEATHMATCH1 },
	{ MENUACTION_MPMAP_DEATHMATCH2 },
	{ MENUACTION_MPMAP_TEAMDEATH1 },
	{ MENUACTION_MPMAP_TEAMDEATH2 },
	{ MENUACTION_MPMAP_STASH },
	{ MENUACTION_MPMAP_CAPTURE },
	{ MENUACTION_MPMAP_RATRACE },
	{ MENUACTION_MPMAP_DOMINATION },
};

static bool
ChooseLanguage(CMenuManager *menu, int option)
{
	switch (option) {
		case MENUACTION_LANG_ENG:
			ChangeLanguage(menu, CMenuManager::LANGUAGE_AMERICAN);
			break;
		case MENUACTION_LANG_FRE:
			ChangeLanguage(menu, CMenuManager::LANGUAGE_FRENCH);
			break;
		case MENUACTION_LANG_GER:
			ChangeLanguage(menu, CMenuManager::LANGUAGE_GERMAN);
			break;
		case MENUACTION_LANG_ITA:
			ChangeLanguage(menu, CMenuManager::LANGUAGE_ITALIAN);
			break;
		case MENUACTION_LANG_SPA:
			ChangeLanguage(menu, CMenuManager::LANGUAGE_SPANISH);
			break;
		default:
			return ReloadOrShowPlaces(menu, option);
	}
	return false;
}

bool
CMenuManager::ShowPageOfOption(int option)
{
	switch (option) {
		case MENUACTION_KEYBOARDCTRLS:
			ChangeScreen(MENUPAGE_KEYBOARD_CONTROLS, 0, true, true);
			m_nSelectedListRow = 0;
			m_nCurrExLayer = HOVEROPTION_LIST;
			break;
		case MENUACTION_DONTCANCEL:
			ChangeScreen(!m_bGameNotLoaded ? aScreens[m_nCurrScreen].m_PreviousPage[1] : aScreens[m_nCurrScreen].m_PreviousPage[0],
				GetPreviousPageOption(), true, true);
			break;
		case MENUACTION_PLAYERSETUP:
			CPlayerSkin::BeginFrontendSkinEdit();
			ChangeScreen(MENUPAGE_SKIN_SELECT, 0, true, true);
			m_nCurrExLayer = HOVEROPTION_LIST;
			m_bSkinsEnumerated = false;
			break;
		case MENUACTION_LOADRADIO:
			ChangeScreen(MENUPAGE_SOUND_SETTINGS, 0, true, true);
			DMAudio.PlayFrontEndTrack(m_PrefsRadioStation, TRUE);
			OutputDebugString("STARTED PLAYING FRONTEND AUDIO TRACK");
			break;
		default:
			return ChooseLanguage(this, option);
	}
	return false;
}

static bool
OpenOrLeavePage(CMenuManager *menu, int option, WishOfOption &wish)
{
	switch (option) {
		case MENUACTION_POPULATESLOTS_CHANGEMENU:
			PcSaveHelper.PopulateSlotInfo();
			menu->OpenTargetPage(wish);
			break;
		case MENUACTION_CHANGEMENU:
		{
			menu->OpenTargetPage(wish);
			break;
		}
		case MENUACTION_RESUME:
			wish.goBack = true;
			break;
		default:
			return menu->ShowPageOfOption(option);
	}
	return false;
}

bool
CMenuManager::ChooseMap(int option)
{
	for (const tMapOption &map : aMapOptions)
		if (map.option == option) {
			m_SelectedMap = option - MENUACTION_MPMAP_LIBERTY;
			SaveSettings();
			ChangeScreen(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_TargetMenu, 0, true, true);
			return true;
		}

	return false;
}

bool
CMenuManager::ChooseGameType(int option)
{
	for (const tGameTypeOption &gameType : aGameTypeOptions)
		if (gameType.option == option) {
			m_SelectedGameType = option - MENUACTION_MPMAP_DEATHMATCH1;
			SaveSettings();
			ChangeScreen(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_TargetMenu, 0, true, true);
			return true;
		}

	return false;
}

bool
CMenuManager::DoActionOfOption(int option, WishOfOption &wish)
{
	if (ChooseMap(option))
		return false;

	if (ChooseGameType(option))
		return false;

	switch (option) {
		case MENUACTION_RADIO:
			wish.assumeIncrease = true;
			break;
		case MENUACTION_MEMCARDSAVECONFIRM:
			return true;
		case MENUACTION_SPEAKERCONF:
			wish.assumeIncrease = true;
			break;
		case MENUACTION_CTRLMETHOD:
			wish.assumeIncrease = true;
			break;
		default:
			return OpenOrLeavePage(this, option, wish);
	}
	return false;
}

bool
SelectOptionOfScreen(CMenuManager *menu, int option, bool &goBack, bool &assumeIncrease)
{
	WishOfOption wish = { goBack, assumeIncrease };
	bool leave = false;
	if ((menu->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) || (menu->m_nCurrScreen == MENUPAGE_SKIN_SELECT)) {
		PickInListScreen(menu, wish);
	} else if (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_TargetMenu == MENUPAGE_NEW_GAME_RELOAD && menu->m_bGameNotLoaded) {
		menu->DoSettingsBeforeStartingAGame();
/*		} else if (m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
		// .. either empty or there was some outer if. :shrug: pointless anyway, keyboard_controls is handled in first if.
*/
	} else if (menu->m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
		SelectSkin(menu, wish);
	} else if (menu->m_nCurrScreen != MENUPAGE_MULTIPLAYER_FIND_GAME) {
		option = aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action;
		leave = menu->DoActionOfOption(option, wish);
	}
	goBack = wish.goBack;
	assumeIncrease = wish.assumeIncrease;
	return leave;
}

#endif
