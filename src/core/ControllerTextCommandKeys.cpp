#define WITHDINPUT
#include "common.h"
#include "platform.h"
#include "crossplatform.h"
#include "ControllerConfig.h"
#include "Pad.h"
#include "FileMgr.h"
#include "Text.h"
#include "Font.h"
#include "Messages.h"
#include "Frontend.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Vehicle.h"
#include "World.h"
#include "ModelIndices.h"
#include "Camera.h"
#include "GenericGameStorage.h"
#include "ControllerTextKeys.h"

#ifdef GTA_PC_CONTROLS
extern const char *XboxButtons_noIcons[][MAX_CONTROLLERACTIONS];
extern const char *PlayStationButtons_noIcons[][MAX_CONTROLLERACTIONS];
extern const char *NintendoSwitchButtons_noIcons[][MAX_CONTROLLERACTIONS];
#ifdef BUTTON_ICONS
extern const char *XboxButtons[][MAX_CONTROLLERACTIONS];
extern const char *PlayStationButtons[][MAX_CONTROLLERACTIONS];
extern const char *NintendoSwitchButtons[][MAX_CONTROLLERACTIONS];
#endif

#ifdef DETECT_PAD_INPUT_SWITCH
static void
ChooseButtonNames(const char* (*&Buttons)[MAX_CONTROLLERACTIONS])
{
#ifdef BUTTON_ICONS
	#ifdef GAMEPAD_MENU
	switch (FrontEndMenuManager.m_PrefsControllerType)
	{
	case CMenuManager::CONTROLLER_DUALSHOCK2:
	case CMenuManager::CONTROLLER_DUALSHOCK3:
	case CMenuManager::CONTROLLER_DUALSHOCK4:
		Buttons = CFont::ButtonsSlot != -1 ? PlayStationButtons : PlayStationButtons_noIcons;
		break;
	case CMenuManager::CONTROLLER_NINTENDO_SWITCH:
		Buttons = CFont::ButtonsSlot != -1 ? NintendoSwitchButtons : NintendoSwitchButtons_noIcons;
		break;
	default:
	#endif
		Buttons = CFont::ButtonsSlot != -1 ? XboxButtons : XboxButtons_noIcons;
	#ifdef GAMEPAD_MENU
		break;
	}
	#endif
#else
	switch (FrontEndMenuManager.m_PrefsControllerType)
	{
	case CMenuManager::CONTROLLER_DUALSHOCK2:
	case CMenuManager::CONTROLLER_DUALSHOCK3:
	case CMenuManager::CONTROLLER_DUALSHOCK4:
		Buttons = PlayStationButtons_noIcons;
		break;
	case CMenuManager::CONTROLLER_NINTENDO_SWITCH:
		Buttons = NintendoSwitchButtons_noIcons;
		break;
	default:
		Buttons = XboxButtons_noIcons;
		break;
	}
#endif
}
#endif

void CControllerConfigManager::GetWideStringOfCommandKeys(uint16 action, wchar *text, uint16 leight)
{
#ifdef DETECT_PAD_INPUT_SWITCH
	if (CPad::GetPad(0)->IsAffectedByController) {
		wchar wstr[16];

		const char* (*Buttons)[MAX_CONTROLLERACTIONS];

		ChooseButtonNames(Buttons);

		assert(Buttons[CPad::GetPad(0)->Mode][action] != nil); // we cannot use these
		AsciiToUnicode(Buttons[CPad::GetPad(0)->Mode][action], wstr);

		CMessages::WideStringCopy(text, wstr, leight);
		return;
	}
#endif

	AppendKeysOfAction(this, action, text, leight);
}
#endif
