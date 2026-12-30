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
IsWheelOrSideButtonDown(RsKeyCodes keycode)
{
	switch (keycode)
	{
	case rsMOUSEWHEELUPBUTTON:
		return CPad::GetPad(PAD1)->GetMouseWheelUp();
	case rsMOUSEWHEELDOWNBUTTON:
		return CPad::GetPad(PAD1)->GetMouseWheelDown();
	case rsMOUSEX1BUTTON:
		return CPad::GetPad(PAD1)->GetMouseX1();
	case rsMOUSEX2BUTTON:
		return CPad::GetPad(PAD1)->GetMouseX2();
	default: break;
	}

	return false;
}

bool CControllerConfigManager::GetIsMouseButtonDown(RsKeyCodes keycode)
{
	switch (keycode)
	{
	case rsMOUSELEFTBUTTON:
		return CPad::GetPad(PAD1)->GetLeftMouse();
	case rsMOUSMIDDLEBUTTON:
		return CPad::GetPad(PAD1)->GetMiddleMouse();
	case rsMOUSERIGHTBUTTON:
		return CPad::GetPad(PAD1)->GetRightMouse();
	default:
		return IsWheelOrSideButtonDown(keycode);
	}

	return false;
}

static bool
IsWheelOrSideButtonUp(RsKeyCodes keycode)
{
	switch (keycode)
	{
	case rsMOUSEWHEELUPBUTTON:
		return CPad::GetPad(PAD1)->GetMouseWheelUpUp();
	case rsMOUSEWHEELDOWNBUTTON:
		return CPad::GetPad(PAD1)->GetMouseWheelDownUp();
	case rsMOUSEX1BUTTON:
		return CPad::GetPad(PAD1)->GetMouseX1Up();
	case rsMOUSEX2BUTTON:
		return CPad::GetPad(PAD1)->GetMouseX2Up();
	default: break;
	}

	return false;
}

bool CControllerConfigManager::GetIsMouseButtonUp(RsKeyCodes keycode)
{
	switch (keycode)
	{
	case rsMOUSELEFTBUTTON:
		return CPad::GetPad(PAD1)->GetLeftMouseUp();
	case rsMOUSMIDDLEBUTTON:
		return CPad::GetPad(PAD1)->GetMiddleMouseUp();
	case rsMOUSERIGHTBUTTON:
		return CPad::GetPad(PAD1)->GetRightMouseUp();
	default:
		return IsWheelOrSideButtonUp(keycode);
	}

	return false;
}

#endif
