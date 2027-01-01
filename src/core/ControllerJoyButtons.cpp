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
#include "ValueTable.h"

#ifdef GTA_PC_CONTROLS
#ifdef RW_GL3
static const ValueRow<int, int> ButtonsForMapIds[] = {
	{ GLFW_GAMEPAD_BUTTON_A, 2 },
	// Cross
	{ GLFW_GAMEPAD_BUTTON_B, 1 },
	// Circle
	{ GLFW_GAMEPAD_BUTTON_X, 3 },
	// Square
	{ GLFW_GAMEPAD_BUTTON_Y, 4 },
	// Triangle
	{ GLFW_GAMEPAD_BUTTON_LEFT_BUMPER, 7 },
	{ GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER, 8 },
	{ GLFW_GAMEPAD_BUTTON_BACK, 9 },
	{ GLFW_GAMEPAD_BUTTON_START, 12 },
	{ GLFW_GAMEPAD_BUTTON_LEFT_THUMB, 10 },
	{ GLFW_GAMEPAD_BUTTON_RIGHT_THUMB, 11 },
	{ GLFW_GAMEPAD_BUTTON_DPAD_UP, 13 },
	{ GLFW_GAMEPAD_BUTTON_DPAD_RIGHT, 14 },
	{ GLFW_GAMEPAD_BUTTON_DPAD_DOWN, 15 },
	{ GLFW_GAMEPAD_BUTTON_DPAD_LEFT, 16 },
	// GLFW sends those as axes, so I added them here manually.
	{ 15, 5 },
	// Left trigger
	{ 16, 6 },
	// Right trigger
};

int MapIdToButtonId(int mapId) {
	return FindValue<int, int>(ButtonsForMapIds, mapId, 0);
}
#endif
#endif

#ifdef GTA_PC_CONTROLS
#ifdef __DINPUT_INCLUDED__
static bool
IsJoyButtonJustDown(CControllerConfigManager *self, int32 i)
{
	return self->m_NewState.rgbButtons[i] & 0x80 && !(self->m_OldState.rgbButtons[i] & 0x80);
}
#endif
#endif

#ifdef GTA_PC_CONTROLS
#if !defined __DINPUT_INCLUDED__ && defined RW_GL3
static int32
FindGamepadButtonJustDown(CControllerConfigManager *self)
{
	for (int32 i = 0; i < MAX_BUTTONS; i++) {
		if (self->m_NewState.mappedButtons[i] && !(self->m_OldState.mappedButtons[i]))
			return MapIdToButtonId(i);
	}
	return 0;
}
#endif

int32 CControllerConfigManager::GetJoyButtonJustDown()
{
#ifdef __DINPUT_INCLUDED__
#ifdef FIX_BUGS
	for (int32 i = 0; i < MAX_BUTTONS; i++)
#else
	for (int32 i = 0; i < JOY_BUTTONS; i++)
#endif
	{
		if (IsJoyButtonJustDown(this, i))
			return i + 1;
	}
#elif defined RW_GL3
	if (m_NewState.isGamepad) {
		return FindGamepadButtonJustDown(this);
	} else {
		for (int32 i = 0; i < Min(m_NewState.numButtons, MAX_BUTTONS); i++) {
			if (m_NewState.buttons[i] && !(m_OldState.buttons[i]))
				return i + 1;
		}
	}
#endif
	return 0;
}
#endif
