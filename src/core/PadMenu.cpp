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
RememberStick(bool pushed, int16 stick, int16 &oldStick)
{
	if ( pushed )
	{
		oldStick = stick;
		return true;
	}
	else
	{
		oldStick = stick;
		return false;
	}
}

#ifdef FIX_BUGS
static bool
IsJustPushedBelow(int16 stick, int16 &oldStick)
{
	return RememberStick(stick < -15 && oldStick >= -5, stick, oldStick);
}

static bool
IsJustPushedAbove(int16 stick, int16 &oldStick)
{
	return RememberStick(stick > 15 && oldStick <= 5, stick, oldStick);
}

// FIX: fixes from VC for the bug of double switching the controller setup
bool CPad::GetAnaloguePadUp(void)
{
	static int16 oldfStickY = 0;

	int16 leftStickY = CPad::GetPad(0)->GetLeftStickY();

	return IsJustPushedBelow(leftStickY, oldfStickY);
}

bool CPad::GetAnaloguePadDown(void)
{
	static int16 oldfStickY = 0;

	int16 leftStickY = CPad::GetPad(0)->GetLeftStickY();

	return IsJustPushedAbove(leftStickY, oldfStickY);
}

bool CPad::GetAnaloguePadLeft(void)
{
	static int16 oldfStickX = 0;

	int16 leftStickX = CPad::GetPad(0)->GetLeftStickX();

	return IsJustPushedBelow(leftStickX, oldfStickX);
}

bool CPad::GetAnaloguePadRight(void)
{
	static int16 oldfStickX = 0;

	int16 leftStickX = CPad::GetPad(0)->GetLeftStickX();

	return IsJustPushedAbove(leftStickX, oldfStickX);
}
#else

static bool
IsJustPushedNegative(int16 stick, int16 &oldStick)
{
	return RememberStick(stick < 0 && oldStick >= 0, stick, oldStick);
}

static bool
IsJustPushedPositive(int16 stick, int16 &oldStick)
{
	return RememberStick(stick > 0 && oldStick <= 0, stick, oldStick);
}

bool CPad::GetAnaloguePadUp(void)
{
	static int16 oldfStickY = 0;

	int16 Y = CPad::GetPad(0)->GetAnalogueUpDown();

	return IsJustPushedNegative(Y, oldfStickY);
}

bool CPad::GetAnaloguePadDown(void)
{
	static int16 oldfStickY = 0;

	int16 Y = CPad::GetPad(0)->GetAnalogueUpDown();

	return IsJustPushedPositive(Y, oldfStickY);
}

bool CPad::GetAnaloguePadLeft(void)
{
	static int16 oldfStickX = 0;

	int16 X = CPad::GetPad(0)->GetPedWalkLeftRight();

	return IsJustPushedNegative(X, oldfStickX);
}

bool CPad::GetAnaloguePadRight(void)
{
	static int16 oldfStickX = 0;

	int16 X = CPad::GetPad(0)->GetPedWalkLeftRight();

	return IsJustPushedPositive(X, oldfStickX);
}
#endif

static bool
IsStickReleased(int16 X, bool wasTilted, int16 &oldfStickX)
{
	if ( X == 0 && wasTilted )
	{
		oldfStickX = 0;

		return true;
	}
	else
	{
		oldfStickX = X;

		return false;
	}
}

bool CPad::GetAnaloguePadLeftJustUp(void)
{
	static int16 oldfStickX = 0;

	int16 X = GetPad(0)->GetPedWalkLeftRight();

	return IsStickReleased(X, oldfStickX < 0, oldfStickX);
}

bool CPad::GetAnaloguePadRightJustUp(void)
{
	static int16 oldfStickX = 0;

	int16 X = GetPad(0)->GetPedWalkLeftRight();

	if ( X == 0 && oldfStickX > 0 )
	{
		oldfStickX = 0;

		return true;
	}
	else
	{
		oldfStickX = X;

		return false;
	}
}

