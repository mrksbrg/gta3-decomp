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
extern uint32 TimeToStopPadShaking;
extern char *pEditString;
extern int32 *pControlEdit;
extern bool DisplayComboButtonErrMsg;
extern int32 MouseButtonJustClicked;
extern int32 JoyButtonJustClicked;
#ifdef PS2_LIKE_MENU
extern bool bottomBarActive;
#endif

#define SCROLLABLE_PAGES

#define hasNativeList(screen) (screen == MENUPAGE_MULTIPLAYER_FIND_GAME || screen == MENUPAGE_SKIN_SELECT \
		|| screen == MENUPAGE_KEYBOARD_CONTROLS)

#ifdef SCROLLABLE_PAGES
#define MAX_VISIBLE_OPTION 12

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
LoadChosenGame(CMenuManager *menu)
{
	if (CMenuManager::m_PrefsVsyncDisp != CMenuManager::m_PrefsVsync)
		CMenuManager::m_PrefsVsync = CMenuManager::m_PrefsVsyncDisp;
	DMAudio.Service();
	menu->m_bWantToRestart = true;
	CMenuManager::RequestFrontEndShutDown();
	menu->m_bWantToLoad = true;
	b_FoundRecentSavedGameWantToLoad = true;
	DMAudio.SetEffectsFadeVol(0);
	DMAudio.SetMusicFadeVol(0);
	DMAudio.ResetTimers(CTimer::GetTimeInMilliseconds());
}

static void
StopWaitingForKey(CMenuManager *menu)
{
	pControlEdit = nil;
	menu->m_bWaitingForNewKeyBind = false;
	menu->m_KeyPressedCode = -1;
	menu->m_bStartWaitingForKeyBind = false;
}

static void
FindClickedMouseButton()
{
	if (CPad::GetPad(0)->GetLeftMouseJustDown())
		MouseButtonJustClicked = rsMOUSELEFTBUTTON;
	else if (CPad::GetPad(0)->GetRightMouseJustUp())
		MouseButtonJustClicked = rsMOUSERIGHTBUTTON;
	else if (CPad::GetPad(0)->GetMiddleMouseJustUp())
		MouseButtonJustClicked = rsMOUSMIDDLEBUTTON;
	else if (CPad::GetPad(0)->GetMouseWheelUpJustUp())
		MouseButtonJustClicked = rsMOUSEWHEELUPBUTTON;
	else if (CPad::GetPad(0)->GetMouseWheelDownJustUp())
		MouseButtonJustClicked = rsMOUSEWHEELDOWNBUTTON;
	else if (CPad::GetPad(0)->GetMouseX1JustUp())
		MouseButtonJustClicked = rsMOUSEX1BUTTON;
	else if (CPad::GetPad(0)->GetMouseX2JustUp())
		MouseButtonJustClicked = rsMOUSEX2BUTTON;
}

static void
FinishEditingName(CMenuManager *menu)
{
	if (*pEditString == 0)
		strcpy(pEditString, "NoName");
	pEditString = nil;
	menu->SaveSettings();
}

static void
StopShakingInTime()
{
	if (TimeToStopPadShaking && TimeToStopPadShaking < CTimer::GetTimeInMillisecondsPauseMode()) {
		CPad::StopPadsShaking();
		TimeToStopPadShaking = 0;
	}
}

static void
ClearChangedKey(CMenuManager *menu)
{
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
	for (int i = 0; i < 4; i++)
		ControlsManager.ClearSettingsAssociatedWithAction((e_ControllerAction)menu->m_CurrCntrlAction, (eControllerType)i);
	menu->m_bKeyIsOK = false;
	menu->m_bKeyChangeNotProcessed = false;
	StopWaitingForKey(menu);
}

static int32
FindTypeOfControl()
{
	int32 TypeOfControl = KEYBOARD;
	if (JoyButtonJustClicked)
		TypeOfControl = JOYSTICK;
	if (MouseButtonJustClicked)
		TypeOfControl = MOUSE;
	if (*pControlEdit != rsNULL)
		TypeOfControl = KEYBOARD;
	return TypeOfControl;
}

static bool
IsAnyNewKeyPressed(void)
{
	return *pControlEdit != rsNULL || MouseButtonJustClicked || JoyButtonJustClicked;
}

static void
UseNewKey(CMenuManager *menu, int32 TypeOfControl)
{
	if (!menu->m_bKeyIsOK) {
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_FAIL, 0);
		StopWaitingForKey(menu);
	} else if (!menu->m_bKeyChangeNotProcessed) {
		if (IsAnyNewKeyPressed())
			menu->CheckCodesForControls(TypeOfControl);

		menu->field_535 = true;
	} else {
		ClearChangedKey(menu);
	}
}

static void
ServiceAudioWithoutGame(CMenuManager *menu)
{
	if (!menu->m_bWantToRestart) {
		if (menu->m_bGameNotLoaded)
			DMAudio.Service();
	}
}

static void
WaitForNewKey(CMenuManager *menu)
{
	if (menu->m_bStartWaitingForKeyBind)
		menu->m_bStartWaitingForKeyBind = false;
	else {
		pControlEdit = CPad::EditCodesForControls(pControlEdit, 1);
		JoyButtonJustClicked = false;
		MouseButtonJustClicked = false;

		FindClickedMouseButton();

		JoyButtonJustClicked = ControlsManager.GetJoyButtonJustDown();

		int32 TypeOfControl = FindTypeOfControl();

		UseNewKey(menu, TypeOfControl);
	}
}

static void
LoadGameOfSlot(CMenuManager *menuManager)
{
	if (menuManager->m_nCurrScreen == MENUPAGE_LOADING_IN_PROGRESS) {
#ifdef MISSION_REPLAY
		if (doingMissionRetry) {
			RetryMission(MISSION_RETRY_TYPE_BEGIN_RESTARTING);
			menuManager->m_nCurrSaveSlot = SLOT_COUNT;
			doingMissionRetry = false;
		}
#endif
		if (CheckSlotDataValid(menuManager->m_nCurrSaveSlot)) {
#ifdef USE_DEBUG_SCRIPT_LOADER
			CTheScripts::ScriptToLoad = 0;
#endif
#ifdef PC_PLAYER_CONTROLS
			TheCamera.m_bUseMouse3rdPerson = CMenuManager::m_ControlMethod == CONTROL_STANDARD;
#endif
			LoadChosenGame(menuManager);
		} else
			menuManager->SaveLoadFileError_SetUpErrorScreen();
	}
}

static void
ReadNamesAndKeys(CMenuManager *menuManager)
{
	if (pEditString && CPad::EditString(pEditString, 0) == nil) {
		FinishEditingName(menuManager);
	}

	if (menuManager->m_bWaitingForNewKeyBind) {
		WaitForNewKey(menuManager);
	}
}

static bool
HasShownErrorLongEnough(CMenuManager *menu)
{
	return (menu->m_nCurrScreen == MENUPAGE_NO_MEMORY_CARD || menu->m_nCurrScreen == MENUPAGE_PS2_LOAD_FAILED) && CTimer::GetTimeInMillisecondsPauseMode() > menu->field_558;
}

void
CMenuManager::DeleteGameOfSlot()
{
	if (m_nCurrScreen == MENUPAGE_DELETING) {
		bool SlotPopulated = false;

		if (PcSaveHelper.DeleteSlot(m_nCurrSaveSlot)) {
			PcSaveHelper.PopulateSlotInfo();
			SlotPopulated = true;
		}

		if (SlotPopulated) 
			ChangeScreen(MENUPAGE_DELETE_SUCCESS, 0, true, false);
		else
			SaveLoadFileError_SetUpErrorScreen();
	}
}

void
CMenuManager::SaveGameOfSlot()
{
	if (m_nCurrScreen == MENUPAGE_SAVING_IN_PROGRESS) {
		int8 SaveSlot = PcSaveHelper.SaveSlot(m_nCurrSaveSlot);
		PcSaveHelper.PopulateSlotInfo();
		if (SaveSlot)
			ChangeScreen(MENUPAGE_SAVE_SUCCESSFUL, 0, true, false);
		else
			SaveLoadFileError_SetUpErrorScreen();
	}
}

void
CMenuManager::Process(void)
{
	m_bMenuStateChanged = false;

	if (!m_bSaveMenuActive && TheCamera.GetScreenFadeStatus() != FADE_0)
		return;

	m_bWantToRestart = false;
	InitialiseChangedLanguageSettings();

	// Just a hack by R* to not make game continuously resume/pause. But we it seems we can live with it.
	if (CPad::GetPad(0)->GetEscapeJustDown())
		RequestFrontEndStartUp();

	SwitchMenuOnAndOff();

	// Be able to re-open menu correctly.
	if (m_bMenuActive) {

		// Load frontend textures.
		LoadAllTextures();

		// Set save/delete game pages.
		DeleteGameOfSlot();
		SaveGameOfSlot();
		LoadGameOfSlot(this);

		ProcessButtonPresses();

		// Set binding keys.
		ReadNamesAndKeys(this);

		if (HasShownErrorLongEnough(this)) {
			m_nCurrScreen = m_nPrevScreen;
			m_nCurrOption = 0;
		}

		// Reset pad shaking.
		StopShakingInTime();

	} else {
		UnloadTextures();
		m_bRenderGameInMenu = false;
		// byte_5F33E4 = 1;	// unused
		ChangeScreen(MENUPAGE_NONE, 0, false, false);
		pEditString = nil;
		m_bWaitingForNewKeyBind = false;
	}

	ServiceAudioWithoutGame(this);
}

void
CMenuManager::RequestFrontEndShutDown()
{
	m_bShutDownFrontEndRequested = true;
	DMAudio.ChangeMusicMode(MUSICMODE_GAME);
}

void
CMenuManager::RequestFrontEndStartUp()
{
	m_bStartUpFrontEndRequested = true;
}

struct tErrorScreen
{
	eSaveStatus errorCode;
	int32 page;
};

static const tErrorScreen aErrorScreens[] = {
	{ SAVESTATUS_ERR_SAVE_CREATE, MENUPAGE_SAVE_FAILED },
	{ SAVESTATUS_ERR_SAVE_WRITE, MENUPAGE_SAVE_FAILED },
	{ SAVESTATUS_ERR_SAVE_CLOSE, MENUPAGE_SAVE_FAILED },
	{ SAVESTATUS_ERR_LOAD_OPEN, MENUPAGE_LOAD_FAILED },
	{ SAVESTATUS_ERR_LOAD_READ, MENUPAGE_LOAD_FAILED },
	{ SAVESTATUS_ERR_LOAD_CLOSE, MENUPAGE_LOAD_FAILED },
	{ SAVESTATUS_ERR_DATA_INVALID, MENUPAGE_LOAD_FAILED_2 },
	{ SAVESTATUS_DELETEFAILED8, MENUPAGE_DELETE_FAILED },
	{ SAVESTATUS_DELETEFAILED9, MENUPAGE_DELETE_FAILED },
	{ SAVESTATUS_DELETEFAILED10, MENUPAGE_DELETE_FAILED },
};

void
CMenuManager::SaveLoadFileError_SetUpErrorScreen()
{
	for (const tErrorScreen &screen : aErrorScreens)
		if (screen.errorCode == PcSaveHelper.nErrorCode) {
			ChangeScreen(screen.page, 0, true, false);
			break;
		}
}

void
CMenuManager::ShutdownJustMenu()
{
	// In case we're windowed, keep mouse centered while in game. Done in main.cpp in other conditions.
#if defined(RW_GL3) && defined(IMPROVED_VIDEOMODE)
	glfwSetInputMode(PSGLOBAL(window), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
#endif
	m_bMenuActive = false;
	CTimer::EndUserPause();
}

static void
OpenOrCloseAsRequested(CMenuManager *menu)
{
	if (CMenuManager::m_bShutDownFrontEndRequested)
		menu->m_bMenuActive = false;
	if (CMenuManager::m_bStartUpFrontEndRequested)
		menu->m_bMenuActive = true;
}

static void
CloseMenu(CMenuManager *menu)
{
#ifdef PS2_LIKE_MENU
	bottomBarActive = false;
#endif
#ifdef FIX_BUGS
	menu->ThingsToDoBeforeGoingBack();
#endif
	menu->ShutdownJustMenu();
	menu->SaveSettings();
#ifdef LOAD_INI_SETTINGS
	SaveINIControllerSettings();
#endif
	menu->m_bStartUpFrontEndRequested = false;
	pControlEdit = nil;
	menu->m_bShutDownFrontEndRequested = false;
	DisplayComboButtonErrMsg = false;

#ifdef REGISTER_START_BUTTON
	int16 start1 = CPad::GetPad(0)->PCTempJoyState.Start, start2 = CPad::GetPad(0)->PCTempKeyState.Start,
		start3 = CPad::GetPad(0)->OldState.Start, start4 = CPad::GetPad(0)->NewState.Start;
#endif
	CPad::GetPad(0)->Clear(false);
	CPad::GetPad(1)->Clear(false);
#ifdef REGISTER_START_BUTTON
	CPad::GetPad(0)->PCTempJoyState.Start = start1;
	CPad::GetPad(0)->PCTempKeyState.Start = start2;
	CPad::GetPad(0)->OldState.Start = start3;
	CPad::GetPad(0)->NewState.Start = start4;
#endif
	menu->m_nCurrScreen = MENUPAGE_NONE;
}

static void
OpenSaveMenu(CMenuManager *menu)
{
	if (menu->m_bSaveMenuActive && !menu->m_bQuitGameNoCD) {
		menu->m_bSaveMenuActive = false;
		menu->m_bMenuActive = true;
		CTimer::StartUserPause();
#ifdef PS2_SAVE_DIALOG
		menu->m_nCurrScreen = MENUPAGE_SAVE;
		menu->m_bRenderGameInMenu = true;
#else
		menu->m_nCurrScreen = MENUPAGE_CHOOSE_SAVE_SLOT;
#endif
		PcSaveHelper.PopulateSlotInfo();
		menu->m_nCurrOption = 0;
	}
}

static bool
IsMenuSwitchRequested(CMenuManager *menu)
{
	return CPad::GetPad(0)->GetStartJustDown() 
#ifdef FIX_BUGS
		&& !menu->m_bGameNotLoaded
#endif
		|| menu->m_bShutDownFrontEndRequested || menu->m_bStartUpFrontEndRequested;
}

void
CMenuManager::SwitchMenuOnAndOff()
{
	bool menuWasActive = GetIsMenuActive();

	// Reminder: You need REGISTER_START_BUTTON defined to make it work.
	if (IsMenuSwitchRequested(this)) {

		m_bMenuActive = !m_bMenuActive;
#ifdef FIX_BUGS
		CPad::StopPadsShaking();
#endif

		OpenOrCloseAsRequested(this);

		if (m_bMenuActive) {
			CTimer::StartUserPause();
		} else {
			CloseMenu(this);
		}
	}

	// Just entered the save/safe zone
	OpenSaveMenu(this);
/*	// PS2 leftover
	if (m_nCurrScreen != MENUPAGE_SOUND_SETTINGS && gMusicPlaying)
	{
		DMAudio.StopFrontEndTrack();
		OutputDebugString("FRONTEND AUDIO TRACK STOPPED");
		gMusicPlaying = 0;
	}
*/
	if (m_bMenuActive != menuWasActive) {
		m_bMenuStateChanged = true;
		
		// In case we're windowed, keep mouse centered while in game. Done in main.cpp in other conditions.
#if defined(RW_GL3) && defined(IMPROVED_VIDEOMODE)
		glfwSetInputMode(PSGLOBAL(window), GLFW_CURSOR, m_bMenuActive && m_nPrefsWindowed ? GLFW_CURSOR_HIDDEN : GLFW_CURSOR_DISABLED);
#endif
	}

	m_bStartUpFrontEndRequested = false;
	m_bShutDownFrontEndRequested = false;
}

#if (!(defined RANDOMSPLASH) && GTA_VERSION < GTA3_PC_11)
static bool
IsCensoredGame(void)
{
	return CGame::frenchGame || CGame::germanGame || !CGame::nastyGame;
}
#endif

void
CMenuManager::WaitForUserCD()
{
	CSprite2d *splash;
	char *splashscreen = nil;

#if (!(defined RANDOMSPLASH) && GTA_VERSION < GTA3_PC_11)
	if (IsCensoredGame())
		splashscreen = "mainsc2";
	else
		splashscreen = "mainsc1";
#endif

	splash = LoadSplash(splashscreen);

	if (RsGlobal.quit)
		return;

	HandleExit();
	CPad::UpdatePads();
	MessageScreen("NO_PCCD");

	if (CPad::GetPad(0)->GetEscapeJustDown()) {
		m_bQuitGameNoCD = true;
		RsEventHandler(rsQUITAPP, nil);
	}
}

#undef ChangeScreen

#endif
