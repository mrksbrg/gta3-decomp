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
IsTurretStickRight(CControllerConfigManager *self, const CControllerState &state, eControllerType type)
{
	return state.RightStickX == 128 || self->m_aSimCheckers[SIM_X2][type];
}

static void
PressCarButtons(CControllerConfigManager *self, int32 button, CControllerState &state, eControllerType type)
{
	if (button == self->GetControllerKeyAssociatedWithAction(VEHICLE_ACCELERATE, type))
		state.Cross = 255;
	if (button == self->GetControllerKeyAssociatedWithAction(VEHICLE_CHANGE_RADIO_STATION, type))
		state.LeftShoulder1 = 255;
	if (button == self->GetControllerKeyAssociatedWithAction(VEHICLE_BRAKE, type))
		state.Square = 255;
	if (button == self->GetControllerKeyAssociatedWithAction(TOGGLE_SUBMISSIONS, type))
		state.RightShock = 255;
	
	if (button == self->GetControllerKeyAssociatedWithAction(VEHICLE_TURRETLEFT, type))
	{
		if (IsTurretStickRight(self, state, type))
		{
			state.RightStickX = 0;
			self->m_aSimCheckers[SIM_X2][type] = true;
		}
		else
		{
			state.RightStickX = -128;
		}
	}
}
#endif

#ifdef GTA_PC_CONTROLS
static bool
IsDodoStickPushed(CControllerConfigManager *self, const CControllerState &state, eControllerType type)
{
	return state.LeftStickY == -128 || self->m_aSimCheckers[SIM_Y1][type]; // BUG: should be SIM_Y2. SIM_Y1 it's DPAD
}

static bool
IsTurretStickPushed(CControllerConfigManager *self, const CControllerState &state, eControllerType type)
{
	return state.RightStickY == -128 || self->m_aSimCheckers[SIM_Y2][type];
}

static void
TurnTurretDown(CControllerConfigManager *self, bool isDodo, CControllerState &state, eControllerType type)
{
	if (isDodo == true)
	{
		if (IsDodoStickPushed(self, state, type))
		{
			state.LeftStickY = 0;
			self->m_aSimCheckers[SIM_Y2][type] = true;
		}
		else
			state.LeftStickY = 128;
	}

	else if (IsTurretStickPushed(self, state, type))
	{
		state.RightStickY = 0;
		self->m_aSimCheckers[SIM_Y2][type] = true;
	}
	else
	{
		state.RightStickY = 128;
	}
}
#endif

#ifdef GTA_PC_CONTROLS
static bool
IsTurretStickLeft(CControllerConfigManager *self, const CControllerState &state, eControllerType type)
{
	return state.RightStickX == -128 || self->m_aSimCheckers[SIM_X2][type];
}

static void
PressCarAndTurretButtons(CControllerConfigManager *self, int32 button, CControllerState &state, eControllerType type)
{
	if (button == self->GetControllerKeyAssociatedWithAction(VEHICLE_HORN, type))
		state.LeftShock = 255;
	if (button == self->GetControllerKeyAssociatedWithAction(VEHICLE_HANDBRAKE, type))
		state.RightShoulder1 = 255;
	PressCarButtons(self, button, state, type);

	if (button == self->GetControllerKeyAssociatedWithAction(VEHICLE_TURRETRIGHT, type))
	{
		if (IsTurretStickLeft(self, state, type))
		{
			state.RightStickX = 0;
			self->m_aSimCheckers[SIM_X2][type] = true;
		}
		else
			state.RightStickX = 128;
	}
}
#endif

#ifdef GTA_PC_CONTROLS
static void
PressCarLookButtons(CControllerConfigManager *self, int32 button, CControllerState &state, eControllerType type)
{
	if (button == self->GetControllerKeyAssociatedWithAction(VEHICLE_LOOKBEHIND, type))
	{
		state.LeftShoulder2 = 255;
		state.RightShoulder2 = 255;
	}

	if (button == self->GetControllerKeyAssociatedWithAction(VEHICLE_LOOKLEFT, type))
		state.LeftShoulder2 = 255;
	if (button == self->GetControllerKeyAssociatedWithAction(VEHICLE_LOOKRIGHT, type))
		state.RightShoulder2 = 255;
}
#endif

#ifdef GTA_PC_CONTROLS
static bool
IsPlayerInFlyingCar(void)
{
	return FindPlayerVehicle() && (FindPlayerVehicle()->IsVehicle() && (
	       FindPlayerVehicle()->GetModelIndex() == MI_DODO
#ifdef FIX_BUGS
	       || CVehicle::bAllDodosCheat
#ifdef ALLCARSHELI_CHEAT
	       || bAllCarCheat
#endif
#endif
	       ));
}
#endif

#ifdef GTA_PC_CONTROLS
static bool
IsDodoStickPulled(CControllerConfigManager *self, const CControllerState &state, eControllerType type)
{
	return state.LeftStickY == 128 || self->m_aSimCheckers[SIM_Y1][type]; // BUG: should be SIM_Y2. SIM_Y1 it's DPAD
}

static bool
IsTurretStickPulled(CControllerConfigManager *self, const CControllerState &state, eControllerType type)
{
	return state.RightStickY == 128 || self->m_aSimCheckers[SIM_Y2][type];
}

void CControllerConfigManager::AffectControllerStateOn_ButtonDown_Driving(int32 button, eControllerType type, CControllerState &state)
{
#ifdef BIND_VEHICLE_FIREWEAPON
	if (button == GetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON, type))
		state.Circle = 255;
#endif
	PressCarLookButtons(this, button, state, type);
	PressCarAndTurretButtons(this, button, state, type);
	
	bool isDodo = false;
	if (IsPlayerInFlyingCar())
	{
		isDodo = true;
	}

	
	if (button == GetControllerKeyAssociatedWithAction(VEHICLE_TURRETUP, type))
	{
		TurnTurretDown(this, isDodo, state, type);
	}
	
	if (button == GetControllerKeyAssociatedWithAction(VEHICLE_TURRETDOWN, type))
	{
		if (isDodo == true)
		{
			if (IsDodoStickPulled(this, state, type))
			{
				state.LeftStickY = 0;
				m_aSimCheckers[SIM_Y2][type] = true;
			}
			else
				state.LeftStickY = -128;
		}

		else if (IsTurretStickPulled(this, state, type))
		{
			state.RightStickY = 0;
			m_aSimCheckers[SIM_Y2][type] = true;
		}
		else
			state.RightStickY = -128;
	}
}
#endif
