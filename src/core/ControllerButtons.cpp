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

#ifdef GTA_PC_CONTROLS

static bool
IsPlayerDriving(void)
{
	bool playerDriving = false;

	if (FindPlayerVehicle() != NULL)
	{
		CPlayerPed *plr = FindPlayerPed();
		if (plr != NULL)
		{
			if (plr->m_nPedState == PED_DRIVING)
				playerDriving = true;
		}
	}
	return playerDriving;
}

static bool
IsScopeMode(int16 mode)
{
	return mode == CCam::MODE_SNIPER
		|| mode == CCam::MODE_ROCKETLAUNCHER
		|| mode == CCam::MODE_M16_1STPERSON;
}

static bool
IsFirstPersonMode(int16 mode)
{
	return mode == CCam::MODE_1STPERSON
		|| IsScopeMode(mode);
}

static bool
IsKeyboard(eControllerType type)
{
	return type == KEYBOARD || type == OPTIONAL_EXTRA;
}

static CControllerState *
FindStateOfPad(eControllerType type)
{
	CControllerState *state;

	switch (type)
	{
	case KEYBOARD:
	case OPTIONAL_EXTRA:
		state = &CPad::GetPad(PAD1)->PCTempKeyState;
		break;
	case MOUSE:
		state = &CPad::GetPad(PAD1)->PCTempMouseState;
		break;
	case JOYSTICK:
		state = &CPad::GetPad(PAD1)->PCTempJoyState;
		break;
	default: break;
	}
	return state;
}

static bool
IsButtonGiven(int32 button, eControllerType type)
{
	bool process = true;
	
	if ((IsKeyboard(type)) && button == rsNULL)
		process = false;
	if (type == JOYSTICK && button == 0)
		process = false;
	if (type == MOUSE && button == 0)
		process = false;
	return process;
}

void CControllerConfigManager::AffectControllerStateOn_ButtonDown(int32 button, eControllerType type)
{
	bool process = IsButtonGiven(button, type);

	if(!process)
		return;
	CPad *pad = CPad::GetPad(PAD1);

	bool firstPerson = false;
	bool playerDriving = IsPlayerDriving();

	int16 mode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
	if (IsFirstPersonMode(mode))
	{
		firstPerson = true;
	}

	CControllerState *state = FindStateOfPad(type);

	if(pad == NULL)
		return;
	if (playerDriving)
	{
		AffectControllerStateOn_ButtonDown_Driving(button, type, *state);
		AffectControllerStateOn_ButtonDown_VehicleAndThirdPersonOnly(button, type, *state);
	}
	else
	{
		AffectControllerStateOn_ButtonDown_FirstAndThirdPersonOnly(button, type, *state);
		if (firstPerson)
			AffectControllerStateOn_ButtonDown_FirstPersonOnly(button, type, *state);
		else
		{
			AffectControllerStateOn_ButtonDown_ThirdPersonOnly(button, type, *state);
			AffectControllerStateOn_ButtonDown_VehicleAndThirdPersonOnly(button, type, *state);
		}
	}

	AffectControllerStateOn_ButtonDown_AllStates(button, type, *state);

#ifdef REGISTER_START_BUTTON
	if (button == 12)
		state->Start = 255;
#endif
}

void CControllerConfigManager::AffectControllerStateOn_ButtonDown_FirstPersonOnly(int32 button, eControllerType type, CControllerState &state)
{
	if (button == GetControllerKeyAssociatedWithAction(PED_SNIPER_ZOOM_IN, type))
		state.Square = 255;
	if (button == GetControllerKeyAssociatedWithAction(PED_SNIPER_ZOOM_OUT, type))
		state.Cross = 255;
}

static void
PressTargetButtons(CControllerConfigManager *self, int32 button, CControllerState &state, eControllerType type)
{
	if (button == self->GetControllerKeyAssociatedWithAction(PED_CYCLE_TARGET_LEFT, type))
		state.LeftShoulder2 = 255;
	if (button == self->GetControllerKeyAssociatedWithAction(PED_CYCLE_TARGET_RIGHT, type))
		state.RightShoulder2 = 255;
	if (button == self->GetControllerKeyAssociatedWithAction(PED_CENTER_CAMERA_BEHIND_PLAYER, type))
		state.LeftShoulder1 = 255;
}

static void
PressWeaponAndTargetButtons(CControllerConfigManager *self, int32 button, CControllerState &state, eControllerType type)
{
	if (button == self->GetControllerKeyAssociatedWithAction(PED_CYCLE_WEAPON_LEFT, type))
		state.LeftShoulder2 = 255;
	if (button == self->GetControllerKeyAssociatedWithAction(PED_CYCLE_WEAPON_RIGHT, type))
		state.RightShoulder2 = 255;
	if (button == self->GetControllerKeyAssociatedWithAction(PED_SPRINT, type))
		state.Cross = 255;
	
	if (CMenuManager::m_ControlMethod == CONTROL_CLASSIC)
	{
		PressTargetButtons(self, button, state, type);
	}
}

void CControllerConfigManager::AffectControllerStateOn_ButtonDown_ThirdPersonOnly(int32 button, eControllerType type, CControllerState &state)
{
	if (button == GetControllerKeyAssociatedWithAction(PED_LOOKBEHIND, type))
		state.RightShock = 255;
	if (button == GetControllerKeyAssociatedWithAction(PED_JUMPING, type))
		state.Square = 255;
	PressWeaponAndTargetButtons(this, button, state, type);
}

static void
PressLockAndForwardButtons(int32 button, CControllerConfigManager *self, CControllerState &state, eControllerType type)
{
	if (button == self->GetControllerKeyAssociatedWithAction(PED_LOCK_TARGET, type))
		state.RightShoulder1 = 255;

	if (button == self->GetControllerKeyAssociatedWithAction(GO_FORWARD, type))
	{
		if (state.DPadDown || self->m_aSimCheckers[SIM_Y1][type])
		{
			self->m_aSimCheckers[SIM_Y1][type] = true;
			state.DPadDown = 0;
			state.DPadUp = 0;
		}
		else
			state.DPadUp = 255;
	}
}

static void
PressLockAndMoveButtons(CControllerConfigManager *self, int32 button, CControllerState &state, eControllerType type)
{
	PressLockAndForwardButtons(button, self, state, type);

	if (button == self->GetControllerKeyAssociatedWithAction(GO_BACK, type))
	{
		if (state.DPadUp || self->m_aSimCheckers[SIM_Y1][type])
		{
			self->m_aSimCheckers[SIM_Y1][type] = true;
			state.DPadDown = 0;
			state.DPadUp = 0;
		}
		else
			state.DPadDown = 255;
	}
}

static void
PressLookUpButton(int32 button, CControllerConfigManager *self, CControllerState &state, eControllerType type)
{
	if (button == self->GetControllerKeyAssociatedWithAction(PED_1RST_PERSON_LOOK_UP, type))
	{
		if (state.RightStickY == -128 || self->m_aSimCheckers[SIM_Y2][type])
		{
			state.RightStickY = 0;
			self->m_aSimCheckers[SIM_Y2][type] = true;
		}
		else
			state.RightStickY = 128;
	}
}

static void
PressLookUpAndDownButtons(CControllerConfigManager *self, int32 button, CControllerState &state, eControllerType type)
{
	if (CMenuManager::m_ControlMethod == CONTROL_CLASSIC)
	{
		PressLookUpButton(button, self, state, type);

		if (button == self->GetControllerKeyAssociatedWithAction(PED_1RST_PERSON_LOOK_DOWN, type))
		{
			if (state.RightStickY == 128 || self->m_aSimCheckers[SIM_Y2][type])
			{
				state.RightStickY = 0;
				self->m_aSimCheckers[SIM_Y2][type] = true;
			}
			else
				state.RightStickY = -128;
		}
	}
}

static void
LookLeft(CControllerConfigManager *self, CControllerState &state, eControllerType type)
{
	if (state.RightStickX == 128 || self->m_aSimCheckers[SIM_X2][type])
	{
		state.RightStickX = 0;
		self->m_aSimCheckers[SIM_X2][type] = true;
	}
	else
	{
		state.RightStickX = -128;
	}
}

void CControllerConfigManager::AffectControllerStateOn_ButtonDown_FirstAndThirdPersonOnly(int32 button, eControllerType type, CControllerState &state)
{
	CPad *pad = CPad::GetPad(PAD1);

#ifdef BIND_VEHICLE_FIREWEAPON
	if (button == GetControllerKeyAssociatedWithAction(PED_FIREWEAPON, type))
		state.Circle = 255;
#endif
	PressLockAndMoveButtons(this, button, state, type);

	if (button == GetControllerKeyAssociatedWithAction(PED_1RST_PERSON_LOOK_LEFT, type))
	{
		LookLeft(this, state, type);
	}

	if (button == GetControllerKeyAssociatedWithAction(PED_1RST_PERSON_LOOK_RIGHT, type))
	{
		if (state.RightStickX == -128 || m_aSimCheckers[SIM_X2][type])
		{
			state.RightStickX = 0;
			m_aSimCheckers[SIM_X2][type] = true;
		}
		else
			state.RightStickX = 128;
	}

	PressLookUpAndDownButtons(this, button, state, type);
}

static void
PressRightAndTalkButtons(CControllerConfigManager *self, int32 button, CControllerState &state, eControllerType type)
{
	if (button == self->GetControllerKeyAssociatedWithAction(GO_RIGHT, type))
	{
		if (state.DPadLeft || self->m_aSimCheckers[SIM_X1][type])
		{
			self->m_aSimCheckers[SIM_X1][type] = true;
			state.DPadLeft = 0;
			state.DPadRight = 0;
		}
		else
			state.DPadRight = 255;
	}

	if (button == self->GetControllerKeyAssociatedWithAction(NETWORK_TALK, type))
		state.NetworkTalk = 255;
}

void CControllerConfigManager::AffectControllerStateOn_ButtonDown_AllStates(int32 button, eControllerType type, CControllerState &state)
{
	if (button == GetControllerKeyAssociatedWithAction(CAMERA_CHANGE_VIEW_ALL_SITUATIONS, type))
		state.Select = 255;

#ifndef BIND_VEHICLE_FIREWEAPON
	if (button == GetControllerKeyAssociatedWithAction(PED_FIREWEAPON, type))
		state.Circle = 255;
#endif

	if (button == GetControllerKeyAssociatedWithAction(GO_LEFT, type))
	{
		if (state.DPadRight || m_aSimCheckers[SIM_X1][type])
		{
			m_aSimCheckers[SIM_X1][type] = true;
			state.DPadLeft = 0;
			state.DPadRight = 0;
		}
		else
			state.DPadLeft = 255;
	}

	PressRightAndTalkButtons(this, button, state, type);
}

void CControllerConfigManager::AffectControllerStateOn_ButtonDown_VehicleAndThirdPersonOnly(int32 button, eControllerType type, CControllerState &state)
{
	if (button == GetControllerKeyAssociatedWithAction(VEHICLE_ENTER_EXIT, type))
		state.Triangle = 255;
}

void CControllerConfigManager::AffectControllerStateOn_ButtonUp(int32 button, eControllerType type)
{
	bool process = IsButtonGiven(button, type);
	CControllerState *state = FindStateOfPad(type);

	if (process)
	{
		CPad *pad = CPad::GetPad(PAD1);
		
		if (pad != NULL)
		{
			if (FrontEndMenuManager.GetIsMenuActive())
				AffectControllerStateOn_ButtonUp_All_Player_States(button, type, *state);

#ifdef REGISTER_START_BUTTON
			if (button == 12)
				state->Start = 0;
#endif
		}
	}
}

void CControllerConfigManager::AffectControllerStateOn_ButtonUp_All_Player_States(int32 button, eControllerType type, CControllerState &state)
{
	if (button == GetControllerKeyAssociatedWithAction(NETWORK_TALK, type))
		state.NetworkTalk = 0;
}

static bool
ShouldProcessKeyDown(void)
{
	bool processdown = false;
	if (!CPad::m_bMapPadOneToPadTwo && !FrontEndMenuManager.GetIsMenuActive())
		processdown = true;
	return processdown;
}

static void
ReleaseKeys(CControllerConfigManager *self, int32 key, int32 extrakey)
{
	if (!self->GetIsKeyboardKeyDown((RsKeyCodes)key))
		self->AffectControllerStateOn_ButtonUp(key, KEYBOARD);
	else if ( !self->GetIsKeyboardKeyDown((RsKeyCodes)extrakey))
		self->AffectControllerStateOn_ButtonUp(key, OPTIONAL_EXTRA);
}

static void
PressKeyIfDown(CControllerConfigManager *self, int32 key, eControllerType type, bool processdown)
{
	if (self->GetIsKeyboardKeyDown((RsKeyCodes)key) && processdown)
		self->AffectControllerStateOn_ButtonDown(key, type);
}

void CControllerConfigManager::AffectPadFromKeyBoard()
{
	RsKeyCodes kc;
	_InputTranslateShiftKeyUpDown(&kc);

	bool processdown = ShouldProcessKeyDown();
	
	for (int32 i = 0; i < MAX_CONTROLLERACTIONS; i++)
	{
		int32 key = GetControllerKeyAssociatedWithAction((e_ControllerAction)i, KEYBOARD);
		PressKeyIfDown(this, key, KEYBOARD, processdown);

		int32 extrakey = GetControllerKeyAssociatedWithAction((e_ControllerAction)i, OPTIONAL_EXTRA);
		PressKeyIfDown(this, extrakey, OPTIONAL_EXTRA, processdown);

		ReleaseKeys(this, key, extrakey);
	}
}

void CControllerConfigManager::AffectPadFromMouse()
{
	bool processdown = ShouldProcessKeyDown();
	
	for (int32 i = 0; i < MAX_CONTROLLERACTIONS; i++)
	{
		int32 button = GetControllerKeyAssociatedWithAction((e_ControllerAction)i, MOUSE);
		if (GetIsMouseButtonDown((RsKeyCodes)button) && processdown)
			AffectControllerStateOn_ButtonDown(button, MOUSE);
		if (GetIsMouseButtonUp((RsKeyCodes)button))
			AffectControllerStateOn_ButtonUp(button, MOUSE);
	}
}

void CControllerConfigManager::ClearSimButtonPressCheckers()
{
	for (int32 i = 0; i < MAX_SIMS; i++)
	{
		m_aSimCheckers[i][KEYBOARD]       = false;
		m_aSimCheckers[i][OPTIONAL_EXTRA] = false;
		m_aSimCheckers[i][MOUSE]          = false;
		m_aSimCheckers[i][JOYSTICK]       = false;
	}
}

#endif
