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

extern uint32 TimeToStopPadShaking;
extern int32 *pControlEdit;
extern bool DisplayComboButtonErrMsg;
extern int32 MouseButtonJustClicked;
extern int32 JoyButtonJustClicked;

static bool
IsBindableKey(int32 key)
{
	return key != rsF1 && key != rsF2 && key != rsF3 && key != rsF9 &&
	       key != rsLWIN && key != rsRWIN && key != rsRALT;
}

static void
DeleteMatchingInitiators(int typeOfControl, e_ControllerAction action)
{
	if (typeOfControl == KEYBOARD) {
		ControlsManager.DeleteMatchingActionInitiators(action, *pControlEdit, KEYBOARD);
		ControlsManager.DeleteMatchingActionInitiators(action, *pControlEdit, OPTIONAL_EXTRA);
	} else {
		if (typeOfControl == MOUSE) {
			ControlsManager.DeleteMatchingActionInitiators(action, MouseButtonJustClicked, MOUSE);
		} else if (typeOfControl == JOYSTICK) {
			ControlsManager.DeleteMatchingActionInitiators(action, JoyButtonJustClicked, JOYSTICK);
		}
	}
}

static void
SetKeyForAction(int typeOfControl, e_ControllerAction action, eControllerType typeToSave)
{
	if (typeOfControl == KEYBOARD) {
		ControlsManager.SetControllerKeyAssociatedWithAction(action, *pControlEdit, typeToSave);

	} else if (typeOfControl == MOUSE) {
		ControlsManager.SetControllerKeyAssociatedWithAction(action, MouseButtonJustClicked, typeToSave);
	} else {
		if (typeOfControl == JOYSTICK) {
			ControlsManager.SetControllerKeyAssociatedWithAction(action, JoyButtonJustClicked, typeToSave);
		}
	}
}

static bool
HasOtherKey(const e_ControllerAction &action)
{
	return ControlsManager.GetControllerKeyAssociatedWithAction(action, KEYBOARD) != rsNULL &&
		*pControlEdit != ControlsManager.GetControllerKeyAssociatedWithAction(action, KEYBOARD);
}

static void
CheckKeyForControls(const e_ControllerAction &action, bool &escPressed, bool &invalidKey, eControllerType &typeToSave)
{
	if (*pControlEdit == rsESC) {
		escPressed = true;
	} else if (IsBindableKey(*pControlEdit)) {
		typeToSave = KEYBOARD;
		if (HasOtherKey(action)) {
			typeToSave = OPTIONAL_EXTRA;
		}
	} else {
		invalidKey = true;
	}
}

static void
EndKeyBinding(CMenuManager *menu)
{
	pControlEdit = nil;
	menu->m_bWaitingForNewKeyBind = false;
	menu->m_KeyPressedCode = -1;
	menu->m_bStartWaitingForKeyBind = false;
#ifdef LOAD_INI_SETTINGS
	SaveINIControllerSettings();
#else
	menu->SaveSettings();
#endif
}

static void
CheckButtonForControls(const e_ControllerAction &action, eControllerType &typeToSave)
{
	typeToSave = JOYSTICK;
	if (ControlsManager.GetIsActionAButtonCombo(action))
		DisplayComboButtonErrMsg = true;
}

static void
ClearKeysOfAction(const e_ControllerAction &action, const eControllerType &typeToSave, const bool &escPressed, const bool &invalidKey)
{
#ifdef FIX_BUGS
	if(!escPressed && !invalidKey)
#endif
		ControlsManager.ClearSettingsAssociatedWithAction(action, typeToSave);
}

void
CMenuManager::CheckCodesForControls(int typeOfControl)
{
	DisplayComboButtonErrMsg = false;
	bool invalidKey = false;
	bool escPressed = false;
	eControllerType typeToSave;
	// GetStartOptionsCntrlConfigScreens();
	e_ControllerAction action = (e_ControllerAction) m_CurrCntrlAction;

	if (typeOfControl == KEYBOARD) {
		CheckKeyForControls(action, escPressed, invalidKey, typeToSave);
	} else if (typeOfControl == MOUSE) {
		typeToSave = MOUSE;
	} else if (typeOfControl == JOYSTICK) {
		CheckButtonForControls(action, typeToSave);
	}

	ClearKeysOfAction(action, typeToSave, escPressed, invalidKey);
	if (!DisplayComboButtonErrMsg && !escPressed && !invalidKey) {
		DeleteMatchingInitiators(typeOfControl, action);
		SetKeyForAction(typeOfControl, action, typeToSave);
		EndKeyBinding(this);
	}

	if (escPressed) {
		EndKeyBinding(this);
	}
}

bool
CMenuManager::CheckHover(int x1, int x2, int y1, int y2)
{
	return m_nMousePosX > x1 && m_nMousePosX < x2 &&
	       m_nMousePosY > y1 && m_nMousePosY < y2;
}

static void
ChangeDrawDistance(CMenuManager *menu, int value)
{
	if(value > 0)
		menu->m_PrefsLOD += ((1.8f - 0.8f) / MENUSLIDER_LOGICAL_BARS);
	else
		menu->m_PrefsLOD -= ((1.8f - 0.8f) / MENUSLIDER_LOGICAL_BARS);
	menu->m_PrefsLOD = Clamp(menu->m_PrefsLOD, 0.8f, 1.8f);
	CRenderer::ms_lodDistScale = menu->m_PrefsLOD;
}

static void
ChangeMouseSpeed(int value)
{
	TheCamera.m_fMouseAccelHorzntl += value * 1.0f/200.0f/15.0f;	// probably because diving it to 15 instead of 16(MENUSLIDER_LOGICAL_BARS) had more accurate steps
	TheCamera.m_fMouseAccelHorzntl = Clamp(TheCamera.m_fMouseAccelHorzntl, 1.0f/3200.0f, 1.0f/200.0f);
#ifdef FIX_BUGS
	TheCamera.m_fMouseAccelVertical = TheCamera.m_fMouseAccelHorzntl + 0.0005f;
#else
	TheCamera.m_fMouseAccelVertical = TheCamera.m_fMouseAccelHorzntl;
#endif
}

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
MoveCustomSlider(CMenuScreenCustom::CMenuEntry &option, int value)
{
	float oldValue = *(float*)option.m_CFOSlider->value;
	*(float*)option.m_CFOSlider->value += value * ((option.m_CFOSlider->max - option.m_CFOSlider->min) / MENUSLIDER_LOGICAL_BARS);
	*(float*)option.m_CFOSlider->value = Clamp(*(float*)option.m_CFOSlider->value, option.m_CFOSlider->min, option.m_CFOSlider->max);

	if (*(float*)option.m_CFOSlider->value != oldValue && option.m_CFOSlider->changeFunc)
		option.m_CFOSlider->changeFunc(oldValue, *(float*)option.m_CFOSlider->value);
}
#endif

void
CMenuManager::CheckSliderMovement(int value)
{
	switch (aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_Action) {
	case MENUACTION_BRIGHTNESS:
		m_PrefsBrightness += value * (512/MENUSLIDER_LOGICAL_BARS);
		m_PrefsBrightness = Clamp(m_PrefsBrightness, 0, 511);
		break;
	case MENUACTION_DRAWDIST:
		ChangeDrawDistance(this, value);
		break;
	case MENUACTION_MUSICVOLUME:
		m_PrefsMusicVolume += value * (128/MENUSLIDER_LOGICAL_BARS);
		m_PrefsMusicVolume = Clamp(m_PrefsMusicVolume, 0, 127);
		DMAudio.SetMusicMasterVolume(m_PrefsMusicVolume);
		break;
	case MENUACTION_SFXVOLUME:
		m_PrefsSfxVolume += value * (128/MENUSLIDER_LOGICAL_BARS);
		m_PrefsSfxVolume = Clamp(m_PrefsSfxVolume, 0, 127);
		DMAudio.SetEffectsMasterVolume(m_PrefsSfxVolume);
		break;
	case MENUACTION_MOUSESENS:
		ChangeMouseSpeed(value);
		break;
#ifdef CUSTOM_FRONTEND_OPTIONS
	case MENUACTION_CFO_SLIDER:
	{
		CMenuScreenCustom::CMenuEntry &option = aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption];
		MoveCustomSlider(option, value);
		break;
	}
#endif
	default:
		return;
	}
	SaveSettings();
}

static void
ToggleVibration(void)
{
	CMenuManager::m_PrefsUseVibration = !CMenuManager::m_PrefsUseVibration;

	if (CMenuManager::m_PrefsUseVibration) {
		CPad::GetPad(0)->StartShake(350, 150);
		TimeToStopPadShaking = CTimer::GetTimeInMillisecondsPauseMode() + 500;
	}
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
}

static void
ToggleTrails(CMenuManager *menu)
{
	CMBlur::BlurOn = !CMBlur::BlurOn;
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
	menu->SaveSettings();
	if (CMBlur::BlurOn)
		CMBlur::MotionBlurOpen(Scene.camera);
	else
		CMBlur::MotionBlurClose();
}

static void
SwitchDebugOption(CMenuManager *menu)
{
	switch (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action) {
	case MENUACTION_SETDBGFLAG:
		CTheScripts::InvertDebugFlag();
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		break;
	case MENUACTION_SWITCHBIGWHITEDEBUGLIGHT:
		gbBigWhiteDebugLightSwitchedOn = !gbBigWhiteDebugLightSwitchedOn;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		break;
	case MENUACTION_PEDROADGROUPS:
		gbShowPedRoadGroups = !gbShowPedRoadGroups;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		break;
	case MENUACTION_CARROADGROUPS:
		gbShowCarRoadGroups = !gbShowCarRoadGroups;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		break;
	case MENUACTION_COLLISIONPOLYS:
		gbShowCollisionPolys = !gbShowCollisionPolys;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		break;
	}
}

static void
SwitchPlayerOption(CMenuManager *menu)
{
	switch (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action) {
	case MENUACTION_MP_PLAYERCOLOR:
		menu->PickNewPlayerColour();
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		menu->SaveSettings();
		break;
	case MENUACTION_SHOWHEADBOB:
		TheCamera.m_bHeadBob = !TheCamera.m_bHeadBob;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		menu->SaveSettings();
		break;
	case MENUACTION_INVVERT:
		MousePointerStateHelper.bInvertVertically = !MousePointerStateHelper.bInvertVertically;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		menu->SaveSettings();
		break;
	case MENUACTION_MOUSESTEER:
		CVehicle::m_bDisableMouseSteering = !CVehicle::m_bDisableMouseSteering;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		menu->SaveSettings();
		break;
	default:
		SwitchDebugOption(menu);
		break;
	}
}

static void
SwitchControllerOption(CMenuManager *menu)
{
	switch (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action) {
	case MENUACTION_CTRLVIBRATION:
		ToggleVibration();
#ifdef FIX_BUGS
		menu->SaveSettings();
#endif // !FIX_BUGS
		break;
#ifndef FIX_BUGS
	case MENUACTION_CTRLCONFIG:
		CPad::GetPad(0)->Mode++;
		if (CPad::GetPad(0)->Mode > 3)
			CPad::GetPad(0)->Mode = 0;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		break;
#endif // !FIX_BUGS
	case MENUACTION_CTRLDISPLAY:
		menu->m_DisplayControllerOnFoot = !menu->m_DisplayControllerOnFoot;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		break;
	default:
		SwitchPlayerOption(menu);
		break;
	}
}

void
CMenuManager::ProcessOnOffMenuOptions()
{
	switch (aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_Action) {
	case MENUACTION_FRAMESYNC:
		m_PrefsVsyncDisp = !m_PrefsVsyncDisp;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		SaveSettings();
		break;
	case MENUACTION_FRAMELIMIT:
		m_PrefsFrameLimiter = !m_PrefsFrameLimiter;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		SaveSettings();
		break;
	case MENUACTION_TRAILS:
		ToggleTrails(this);
		break;
	case MENUACTION_SUBTITLES:
		m_PrefsShowSubtitles = !m_PrefsShowSubtitles;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		SaveSettings();
		break;
#ifndef ASPECT_RATIO_SCALE
	case MENUACTION_WIDESCREEN:
		m_PrefsUseWideScreen = !m_PrefsUseWideScreen;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		SaveSettings();
		break;
#endif
	case MENUACTION_DYNAMICACOUSTIC:
		m_PrefsDMA = !m_PrefsDMA;
		DMAudio.SetDynamicAcousticModelingStatus(m_PrefsDMA);
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
		SaveSettings();
		break;
	default:
		SwitchControllerOption(this);
		break;
	}
}

#endif
