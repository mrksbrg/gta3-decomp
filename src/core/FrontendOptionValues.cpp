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

extern int GetOptionCount(int screen);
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

static bool
IsLeftJustPressed(void)
{
	return CPad::GetPad(0)->GetLeftJustDown() || CPad::GetPad(0)->GetAnaloguePadLeft() || CPad::GetPad(0)->GetDPadLeftJustDown();
}

static void
KeepRadioStationInRange(CMenuManager *menu, int lastStation)
{
	if (menu->m_PrefsRadioStation < HEAD_RADIO)
		menu->m_PrefsRadioStation = lastStation;
	if (menu->m_PrefsRadioStation > lastStation)
		menu->m_PrefsRadioStation = HEAD_RADIO;
}

static void
ChangeRadioStation(CMenuManager *menu, int changeValueBy)
{
	menu->m_PrefsRadioStation += changeValueBy;
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
	if (DMAudio.IsMP3RadioChannelAvailable()) {
		KeepRadioStationInRange(menu, USERTRACK);
	} else {
		KeepRadioStationInRange(menu, CHATTERBOX);
	}
	menu->SaveSettings();
	DMAudio.SetRadioInCar(menu->m_PrefsRadioStation);
	DMAudio.PlayFrontEndTrack(menu->m_PrefsRadioStation, TRUE);
	OutputDebugString("FRONTEND RADIO STATION CHANGED");
}

static void
GoToNextVideoMode(CMenuManager *menu, RwChar **videoMods)
{
	do {
		++menu->m_nDisplayVideoMode;

		if (menu->m_nDisplayVideoMode >= _psGetNumVideModes())
			menu->m_nDisplayVideoMode = 0;
	} while (!videoMods[menu->m_nDisplayVideoMode]);
}

static void
ChangeVideoMode(CMenuManager *menu, int changeValueBy)
{
	RwChar** videoMods = _psGetVideoModeList();
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
	if (changeValueBy > 0) {
		GoToNextVideoMode(menu, videoMods);
	} else {
		do {
			--menu->m_nDisplayVideoMode;

			if (menu->m_nDisplayVideoMode < 0)
				menu->m_nDisplayVideoMode = _psGetNumVideModes() - 1;
		} while (!videoMods[menu->m_nDisplayVideoMode]);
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
IsLeftHeld(void)
{
	return CPad::GetPad(0)->GetLeft() || CPad::GetPad(0)->GetPedWalkLeftRight() < 0 || CPad::GetPad(0)->GetDPadLeft();
}

static bool
IsRightHeld(void)
{
	return CPad::GetPad(0)->GetRight() || CPad::GetPad(0)->GetPedWalkLeftRight() > 0 || CPad::GetPad(0)->GetDPadRight();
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

#ifdef ASPECT_RATIO_SCALE
static void
GoToNextAspectRatio(CMenuManager *menu)
{
	menu->m_PrefsUseWideScreen++;
	if (menu->m_PrefsUseWideScreen > AR_MAX-1)
		menu->m_PrefsUseWideScreen = 0;
}

static void
ChangeAspectRatio(CMenuManager *menu, int changeValueBy)
{
	if (changeValueBy > 0) {
		GoToNextAspectRatio(menu);
	} else {
		menu->m_PrefsUseWideScreen--;
		if (menu->m_PrefsUseWideScreen < 0)
			menu->m_PrefsUseWideScreen = AR_MAX-1;
	}
}
#endif

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
GoToNextShownValue(CMenuScreenCustom::CMenuEntry &option)
{
	option.m_CFOSelect->displayedValue++;
	if (option.m_CFOSelect->displayedValue >= option.m_CFOSelect->numRightTexts)
		option.m_CFOSelect->displayedValue = 0;
}

static void
ChangeShownValue(CMenuScreenCustom::CMenuEntry &option, int changeValueBy)
{
	if (changeValueBy > 0) {
		GoToNextShownValue(option);
	} else {
		option.m_CFOSelect->displayedValue--;
		if (option.m_CFOSelect->displayedValue < 0)
			option.m_CFOSelect->displayedValue = option.m_CFOSelect->numRightTexts - 1;
	}
}
#endif

static void
MoveSliderInTime(CMenuManager *menu, int value, uint32 &lastMovement)
{
	if (CTimer::GetTimeInMillisecondsPauseMode() - lastMovement > 150) {
		menu->CheckSliderMovement(value);
		lastMovement = CTimer::GetTimeInMillisecondsPauseMode();
	}
}

static void
MoveSliderWithKeys(CMenuManager *menu)
{
	if (IsLeftHeld()) {
		static uint32 lastSliderDecrease = 0;
		MoveSliderInTime(menu, -1, lastSliderDecrease);
	} else if (IsRightHeld()) {
		static uint32 lastSliderIncrease = 0;
		MoveSliderInTime(menu, 1, lastSliderIncrease);
	}
}

static bool
IsWheelDownOnOptions(CMenuManager *menu)
{
	return CPad::GetPad(0)->GetMouseWheelDownJustDown() && menu->m_nCurrScreen != MENUPAGE_KEYBOARD_CONTROLS;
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
		IsWheelDownOnOptions(this)) {
		decrease = true;
		CheckSliderMovement(-1);
		m_bShowMouse = true;
	}
}

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
SaveShownValue(CMenuManager *menu, CMenuScreenCustom::CMenuEntry &option)
{
	int8 oldValue = *(int8*)option.m_CFO->value;

	*(int8*)option.m_CFO->value = option.m_CFOSelect->lastSavedValue = option.m_CFOSelect->displayedValue;

	// Now everything is saved in .ini, and LOAD_INI_SETTINGS is fundamental for CFO
	// if (option.m_CFOSelect->save)
		menu->SaveSettings();

	if (option.m_CFOSelect->displayedValue != oldValue && option.m_CFOSelect->changeFunc)
		option.m_CFOSelect->changeFunc(oldValue, option.m_CFOSelect->displayedValue);
}
#endif

#ifdef CUSTOM_FRONTEND_OPTIONS
static bool
ChangeCustomOption(CMenuManager *menu, CMenuScreenCustom::CMenuEntry &option, int changeValueBy)
{
	if (option.m_Action == MENUACTION_CFO_SELECT) {
		if (option.m_CFOSelect->disableIfGameLoaded && !menu->m_bGameNotLoaded)
			return false;
		
		ChangeShownValue(option, changeValueBy);
		if (!option.m_CFOSelect->onlyApplyOnEnter) {
			SaveShownValue(menu, option);
		}
	} else if (option.m_Action == MENUACTION_CFO_DYNAMIC && option.m_CFODynamic->buttonPressFunc) {
		option.m_CFODynamic->buttonPressFunc(changeValueBy > 0 ? FEOPTION_ACTION_RIGHT : FEOPTION_ACTION_LEFT);
	}
	return true;
}
#endif

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
ChangeChosenCustomOption(CMenuManager *menu, int changeValueBy)
{
	CMenuScreenCustom::CMenuEntry &option = aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption];
	if (!ChangeCustomOption(menu, option, changeValueBy))
		return;
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);

}
#endif

static void
ChangeValueOfControls(CMenuManager *menu, int changeValueBy)
{
	switch (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action) {
#ifdef FIX_BUGS
		case MENUACTION_CTRLCONFIG:
			ChangeControllerConfig(menu, changeValueBy);
			menu->SaveSettings();
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
			break;
#endif
		case MENUACTION_CTRLMETHOD:
			menu->m_ControlMethod = !menu->m_ControlMethod;
			CCamera::m_bUseMouse3rdPerson = !menu->m_ControlMethod;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
			menu->SaveSettings();
			break;
	}
}

static void
ChangeValueOfSound(CMenuManager *menu, int changeValueBy)
{
	switch (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action) {
		case MENUACTION_RADIO:
			ChangeRadioStation(menu, changeValueBy);
			break;
		case MENUACTION_AUDIOHW:
			ChangeAudioHardware(menu, changeValueBy);
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			break;
		case MENUACTION_SPEAKERCONF:
			ChangeSpeakers(menu, changeValueBy);
			break;
		default:
			ChangeValueOfControls(menu, changeValueBy);
			break;
	}
}

static void
ChangeValueOfOption(CMenuManager *menu, int changeValueBy)
{
	switch (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action) {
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
#ifdef CUSTOM_FRONTEND_OPTIONS
		case MENUACTION_CFO_SELECT:
		case MENUACTION_CFO_DYNAMIC:
			ChangeChosenCustomOption(menu, changeValueBy);
			break;
#endif
		default:
			ChangeValueOfSound(menu, changeValueBy);
			break;
	}
	menu->ProcessOnOffMenuOptions();
	if (menu->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
		ChangeControlsColumn(menu, changeValueBy);
	}
}

void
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

#endif
