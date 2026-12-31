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
FindLargerInput(int16 axis, int16 dpad)
{
	return Abs(axis) > Abs(dpad) ? axis : dpad;
}

static int16
WalkWith(int16 mode, int16 stick, int16 pad)
{
	switch (mode)
	{
		case 0:
		case 2:
		{
			int16 axis = stick;
			int16 dpad = pad;

			return FindLargerInput(axis, dpad);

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

int16 CPad::GetPedWalkLeftRight(void)
{
	if ( ArePlayerControlsDisabled() )
		return 0;

	return WalkWith(CURMODE, NewState.LeftStickX, (NewState.DPadRight - NewState.DPadLeft) / 2);
}

int16 CPad::GetPedWalkUpDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return 0;

	return WalkWith(CURMODE, NewState.LeftStickY, (NewState.DPadDown - NewState.DPadUp) / 2);
}

int16 CPad::GetAnalogueUpDown(void)
{
	return WalkWith(CURMODE, NewState.LeftStickY, (NewState.DPadDown - NewState.DPadUp) / 2);
}

bool CPad::GetLookBehindForPed(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return !!NewState.RightShock;
}

int32 CPad::GetWeapon(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return PickByMode(CURMODE, { NewState.Circle, NewState.Circle, NewState.Cross, NewState.RightShoulder1 });
}

bool CPad::WeaponJustDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		{
			return IsJustDown(NewState.Circle, OldState.Circle);

			break;
		}

		case 2:
		{
			return IsJustDown(NewState.Cross, OldState.Cross);

			break;
		}

		case 3:
		{
			return IsJustDown(NewState.RightShoulder1, OldState.RightShoulder1);

			break;
		}
	}

	return false;
}

bool CPad::CycleWeaponLeftJustDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsJustDown(NewState.LeftShoulder2, OldState.LeftShoulder2);
}

bool CPad::CycleWeaponRightJustDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsJustDown(NewState.RightShoulder2, OldState.RightShoulder2);
}

bool CPad::GetTarget(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 2:
		{
			return !!NewState.RightShoulder1;

			break;
		}

		case 3:
		{
			return !!NewState.LeftShoulder1;

			break;
		}
	}

	return false;
}

bool CPad::TargetJustDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 2:
		{
			return IsJustDown(NewState.RightShoulder1, OldState.RightShoulder1);

			break;
		}

		case 3:
		{
			return IsJustDown(NewState.LeftShoulder1, OldState.LeftShoulder1);

			break;
		}
	}

	return false;
}

bool CPad::JumpJustDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsJustDown(NewState.Square, OldState.Square);
}

bool CPad::GetSprint(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 3:
		{
			return !!NewState.Cross;

			break;
		}

		case 2:
		{
			return !!NewState.Circle;

			break;
		}
	}

	return false;
}

bool CPad::ShiftTargetLeftJustDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsJustDown(NewState.LeftShoulder2, OldState.LeftShoulder2);
}

bool CPad::ShiftTargetRightJustDown(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsJustDown(NewState.RightShoulder2, OldState.RightShoulder2);
}

#undef CURMODE

void CPad::ResetAverageWeapon(void)
{
	AverageWeapon = GetWeapon();
	AverageEntries = 1;
}
