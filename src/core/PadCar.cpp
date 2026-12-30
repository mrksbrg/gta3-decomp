#define WITHDINPUT
#include "common.h"
#include "harness.h"
#include "crossplatform.h"
#include "platform.h"
#ifdef XINPUT
#include <xinput.h>
#if !defined(PSAPI_VERSION) || (PSAPI_VERSION > 1)
#pragma comment( lib, "Xinput9_1_0.lib" )
#else
#pragma comment( lib, "Xinput.lib" )
#endif
#endif

#include "Pad.h"
#include "ControllerConfig.h"
#include "Timer.h"
#include "Frontend.h"
#include "Camera.h"
#include "Game.h"
#include "CutsceneMgr.h"
#include "Font.h"
#include "Hud.h"
#include "Text.h"
#include "Timer.h"
#include "Record.h"
#include "World.h"
#include "Vehicle.h"
#include "Ped.h"
#include "Population.h"
#include "Record.h"
#include "Replay.h"
#include "Weather.h"
#include "Streaming.h"
#include "PathFind.h"
#include "Wanted.h"
#include "General.h"

#ifdef GTA_PS2
#include "eetypes.h"
#include "libpad.h"
#endif

static bool
IsJustDown(int16 now, int16 before)
{
	return !!(now && !before);
}

// The value that belongs to the way in which the pad is set up; for any other way it is 0
static int16
PickByMode(int16 mode, const int16 (&values)[4])
{
	return mode >= 0 && mode < ARRAY_SIZE(values) ? values[mode] : 0;
}

#ifdef DETECT_PAD_INPUT_SWITCH
#define CURMODE (IsAffectedByController ? Mode : 0)
#else
#define CURMODE (Mode)
#endif

static int16
SteerWith(int16 mode, int16 stick, int16 pad)
{
	switch (mode)
	{
		case 0:
		case 2:
		{
			int16 axis = stick;
			int16 dpad = pad;

			if ( Abs(axis) > Abs(dpad) )
				return axis;
			else
				return dpad;

			break;
		}

		case 1:
		case 3:
		{
			return stick;

			break;
		}
	}

	return 0;
}

int16 CPad::GetSteeringLeftRight(void)
{
	if ( ArePlayerControlsDisabled() )
		return 0;

	return SteerWith(CURMODE, NewState.LeftStickX, (NewState.DPadRight - NewState.DPadLeft) / 2);
}

int16 CPad::GetSteeringUpDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return 0;

	return SteerWith(CURMODE, NewState.LeftStickY, (NewState.DPadUp - NewState.DPadDown) / 2);
}

static int16
TurnGunWith(int16 mode, int16 stick, int16 dpad)
{
	return PickByMode(mode, { stick, stick, stick, dpad });
}

int16 CPad::GetCarGunUpDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return 0;

	return TurnGunWith(CURMODE, NewState.RightStickY, (NewState.DPadUp - NewState.DPadDown) / 2);
}

int16 CPad::GetCarGunLeftRight(void)
{
	if ( ArePlayerControlsDisabled() )
		return 0;

	return TurnGunWith(CURMODE, NewState.RightStickX, (NewState.DPadRight - NewState.DPadLeft) / 2);
}

bool CPad::GetLookLeft(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return !!(NewState.LeftShoulder2 && !NewState.RightShoulder2);
}

bool CPad::GetLookRight(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return !!(NewState.RightShoulder2 && !NewState.LeftShoulder2);
}

bool CPad::GetLookBehindForCar(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return !!(NewState.RightShoulder2 && NewState.LeftShoulder2);
}

bool CPad::GetHorn(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	switch (CURMODE)
	{
		case 0:
		{
			return !!NewState.LeftShock;

			break;
		}

		case 1:
		{
			return !!NewState.LeftShoulder1;

			break;
		}

		case 2:
		{
			return !!NewState.RightShoulder1;

			break;
		}

		case 3:
		{
			return !!NewState.LeftShock;

			break;
		}
	}

	return false;
}

bool CPad::HornJustDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	switch (CURMODE)
	{
		case 0:
		{
			return IsJustDown(NewState.LeftShock, OldState.LeftShock);

			break;
		}

		case 1:
		{
			return IsJustDown(NewState.LeftShoulder1, OldState.LeftShoulder1);

			break;
		}

		case 2:
		{
			return IsJustDown(NewState.RightShoulder1, OldState.RightShoulder1);

			break;
		}

		case 3:
		{
			return IsJustDown(NewState.LeftShock, OldState.LeftShock);

			break;
		}
	}

	return false;
}

static bool
IsGunButton(int16 mode, bool circle, bool rightShoulder)
{
	switch (mode)
	{
		case 0:
		case 1:
		case 2:
		{
			return circle;

			break;
		}

		case 3:
		{
			return rightShoulder;

			break;
		}
	}

	return false;
}

bool CPad::GetCarGunFired(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsGunButton(CURMODE, !!NewState.Circle, !!NewState.RightShoulder1);
}

bool CPad::CarGunJustDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsGunButton(CURMODE, IsJustDown(NewState.Circle, OldState.Circle), IsJustDown(NewState.RightShoulder1, OldState.RightShoulder1));
}

int16 CPad::GetHandBrake(void)
{
	if ( ArePlayerControlsDisabled() )
		return 0;

	switch (CURMODE)
	{
		case 0:
		case 1:
		{
			return NewState.RightShoulder1;

			break;
		}

		case 2:
		{
			return NewState.Triangle;

			break;
		}

		case 3:
		{
			return NewState.LeftShoulder1;

			break;
		}
	}

	return 0;
}

static int16
PressPedal(int16 mode, int16 button, int16 stick)
{
	switch (mode)
	{
		case 0:
		case 2:
		{
			return button;

			break;
		}

		case 1:
		{
			return button;

			break;
		}

		case 3:
		{
			int16 axis = stick;

			if ( axis < 0 )
				return 0;
			else
				return axis;

			break;
		}
	}

	return 0;
}

int16 CPad::GetBrake(void)
{
	if ( ArePlayerControlsDisabled() )
		return 0;

	return PressPedal(CURMODE, NewState.Square, 2 * NewState.RightStickY);
}

static bool
IsExitButton(int16 mode, bool triangle, bool leftShoulder)
{
	switch (mode)
	{
		case 0:
		case 1:
		case 3:
		{
			return triangle;

			break;
		}

		case 2:
		{
			return leftShoulder;

			break;
		}
	}

	return false;
}

bool CPad::GetExitVehicle(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsExitButton(CURMODE, !!NewState.Triangle, !!NewState.LeftShoulder1);
}

bool CPad::ExitVehicleJustDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsExitButton(CURMODE, IsJustDown(NewState.Triangle, OldState.Triangle), IsJustDown(NewState.LeftShoulder1, OldState.LeftShoulder1));
}

int16 CPad::GetAccelerate(void)
{
	if ( ArePlayerControlsDisabled() )
		return 0;

	return PressPedal(CURMODE, NewState.Cross, -2 * NewState.RightStickY);
}

bool CPad::ChangeStationJustDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	switch (CURMODE)
	{
		case 0:
		{
			return IsJustDown(NewState.LeftShoulder1, OldState.LeftShoulder1);

			break;
		}

		case 1:
		{
			return IsJustDown(NewState.Select, OldState.Select);

			break;
		}

		case 2:
		{
			return IsJustDown(NewState.LeftShock, OldState.LeftShock);

			break;
		}

		case 3:
		{
			return IsJustDown(NewState.Circle, OldState.Circle);

			break;
		}
	}

	return false;
}

#undef CURMODE
